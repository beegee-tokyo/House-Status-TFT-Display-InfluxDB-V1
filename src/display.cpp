/**
 * @file display.cpp
 * @brief RAK14014 (ST7789, 240 x 320, SPI) on RAK3312 + RAK19007 IO slot
 */
#include <Arduino.h>
#include "display.h"
#include "alarm.h"
#include "buzzer.h"

// Switched 3V3_S rail of the base board. IO2 of the RAK3312 is GPIO14
#define PIN_3V3_S 14

class LGFX_RAK14014 : public lgfx::LGFX_Device
{
	lgfx::Panel_ST7789 _panel;
	lgfx::Bus_SPI _bus;
	lgfx::Light_PWM _light;
	lgfx::Touch_FT5x06 _touch;

public:
	LGFX_RAK14014(void)
	{
		auto bus = _bus.config();
		bus.spi_host = SPI3_HOST; // SPI2 is left for other use
		bus.spi_mode = 0;
		bus.freq_write = 40000000;
		bus.freq_read = 16000000;
		bus.pin_sclk = 13;
		bus.pin_mosi = 11;
		bus.pin_miso = 10;
		bus.pin_dc = 42; // WB_IO4
		_bus.config(bus);
		_panel.setBus(&_bus);

		auto panel = _panel.config();
		panel.pin_cs = 12; // SPI_CS
		panel.pin_rst = -1;
		panel.pin_busy = -1;
		panel.panel_width = 240;
		panel.panel_height = 320;
		panel.invert = true; // IPS panel
		panel.rgb_order = false;
		panel.readable = false;
		panel.bus_shared = false;
		_panel.config(panel);

		auto light = _light.config();
		light.pin_bl = 41; // WB_IO3
		light.freq = 12000;
		light.pwm_channel = 7;
		_light.config(light);
		_panel.setLight(&_light);

		auto touch = _touch.config();
		touch.x_min = 0;
		touch.x_max = 239;
		touch.y_min = 0;
		touch.y_max = 319;
		touch.pin_int = -1; // poll the controller
		touch.pin_rst = -1;
		touch.bus_shared = false;
		touch.offset_rotation = 2;
		touch.i2c_port = 0;
		touch.i2c_addr = 0x38;
		touch.pin_sda = 9;
		touch.pin_scl = 40;
		touch.freq = 100000;
		_touch.config(touch);
		_panel.setTouch(&_touch);

		setPanel(&_panel);
	}
};

static LGFX_RAK14014 tft;
static LGFX_Sprite canvas(&tft);
static bool useCanvas = false;

// Latest values from loop(), protected by a spinlock
static portMUX_TYPE dataMux = portMUX_INITIALIZER_UNLOCKED;
static DisplayData latest;
static bool newData = false;
static volatile bool reconnectRequest = false;

/** Hose animation speed: one step of 2 pixel per frame */
#define FLOW_FRAME_MS 80

/** Test mode ends by itself after this time */
#define TEST_TIMEOUT_MS (2 * 60 * 1000UL)
/** Hold the date this long to start the next test */
#define TEST_HOLD_MS 2000

// Simulated values, the real readings are not changed
struct TestCase
{
	const char *name;
	int index;	  // V_TANK or V_PRESSURE
	double value; // simulated reading
};
static const TestCase testCases[] = {
	{"TEST LOW", V_TANK, 0.20},
	{"TEST HIGH", V_TANK, 1.20},
	{"TEST PRESS", V_PRESSURE, 0.05},
};
static const int TEST_COUNT = sizeof(testCases) / sizeof(testCases[0]);

static Alarm realAlarm;
static Alarm testAlarm;
static int testStep = -1; // -1 = test mode off
static uint32_t testStart = 0;

/** Start the next test, after the last one switch test mode off */
static void nextTest(void)
{
	if (testStep < 0 && realAlarm.active())
		return; // never hide a real alarm
	testStep = (testStep + 1 < TEST_COUNT) ? testStep + 1 : -1;
	testAlarm = Alarm();
	testStart = millis();
	Serial.println(testStep < 0 ? "Test off" : testCases[testStep].name);
}

/**
 * @brief Check for a new touch and act on it
 */
static void handleTouch(void)
{
	static bool touched = false;
	static uint32_t lastContact = 0;
	static uint32_t touchStart = 0;
	static bool onDate = false; // waiting for a long press on the date
	int32_t x, y;

	if (tft.getTouch(&x, &y))
	{
		lastContact = millis();
		if (touched)
		{
			// only react once per touch
			if (onDate && millis() - touchStart >= TEST_HOLD_MS)
			{
				onDate = false;
				nextTest();
			}
			return;
		}
		touched = true;
		touchStart = millis();
		onDate = (y < 52 && x > 180);
		Serial.printf("Touch at %d, %d\n", (int)x, (int)y);

		if (y < 52 && x >= 115 && x <= 178) // WiFi icon
		{
			reconnectRequest = true;
		}
		else if (y >= 52 && x < 128) // water tank
		{
			realAlarm.cancel();
			testAlarm.cancel();
		}
	}
	else if (millis() - lastContact > 150)
	{
		touched = false;
	}
}

/**
 * @brief Only this task draws after initDisplay()
 */
static void displayTask(void *unused)
{
	DisplayData data;
	time_t lastMinute = -1;
	bool lastBlink = false;
	bool lastAlarm = false;
	int lastTest = -1;
	uint32_t lastFrame = 0;
	uint32_t flowStep = 0;

	while (true)
	{
		portENTER_CRITICAL(&dataMux);
		data = latest;
		bool redraw = newData;
		newData = false;
		portEXIT_CRITICAL(&dataMux);

		time_t now = time(nullptr);
		data.timeValid = now > 1700000000; // before NTP sync the clock starts at 1970
		localtime_r(&now, &data.now);
		data.blinkOn = (millis() / 500) % 2 == 0;

		// Touch and buzzer are handled here, so they work while loop() is busy
		handleTouch();
		uint32_t ms = millis();
		// The real values are always monitored, also during a test
		bool wasActive = realAlarm.active();
		realAlarm.input(data.value[V_TANK], data.fresh[V_TANK], data.value[V_PRESSURE], data.fresh[V_PRESSURE], ms);
		if (testStep >= 0 && ((!wasActive && realAlarm.active()) || ms - testStart >= TEST_TIMEOUT_MS))
		{
			testStep = -1; // real alarm or timeout ends the test
		}

		data.testName = nullptr;
		if (testStep >= 0)
		{
			const TestCase &test = testCases[testStep];
			data.testName = test.name;
			data.value[test.index] = test.value;
			data.fresh[test.index] = true;
			testAlarm.input(test.value, test.index == V_TANK, test.value, test.index == V_PRESSURE, ms);
		}

		Alarm &alarm = testStep >= 0 ? testAlarm : realAlarm;
		setBuzzer(alarm.tick(ms));
		data.alarm = alarm.active();
		if (testStep != lastTest)
			redraw = true;

		if (now / 60 != lastMinute || data.alarm != lastAlarm)
			redraw = true;
		if (data.alarm && data.blinkOn != lastBlink)
			redraw = true;
		if (data.value[V_PRESSURE] < PRESSURE_MIN_BAR && data.blinkOn != lastBlink)
			redraw = true; // false for NAN

		// Move the water in the hose
		bool newFrame = false;
		if (isFlowing(data) && ms - lastFrame >= FLOW_FRAME_MS)
		{
			lastFrame = ms;
			flowStep += 2;
			newFrame = true;
		}
		data.flowStep = flowStep;

		if (redraw)
		{
			lastMinute = now / 60;
			lastBlink = data.blinkOn;
			lastAlarm = data.alarm;
			lastTest = testStep;
			if (useCanvas)
			{
				drawScreen(canvas, data);
				canvas.pushSprite(0, 0);
			}
			else
			{
				// No buffer available, draw directly (will flicker)
				drawScreen(tft, data);
			}
		}
		else if (newFrame)
		{
			// Only update the hose, a full redraw for each frame would be too slow
			if (useCanvas)
			{
				drawPipeFlow(canvas, data);
				tft.setClipRect(FLOW_X, FLOW_Y, FLOW_W, FLOW_H);
				canvas.pushSprite(0, 0);
				tft.clearClipRect();
			}
			else
			{
				drawPipeFlow(tft, data);
			}
		}
		vTaskDelay(pdMS_TO_TICKS(20));
	}
}

void initDisplay(void)
{
	pinMode(PIN_3V3_S, OUTPUT);
	digitalWrite(PIN_3V3_S, HIGH);
	delay(100);

	tft.init();
	tft.setRotation(1); // Landscape, use 3 if the picture is upside down
	tft.setBrightness(200);
	tft.fillScreen(TFT_BLACK);

	// Full screen buffer (150 kB) in PSRAM
	canvas.setColorDepth(16);
	canvas.setPsram(true);
	useCanvas = (canvas.createSprite(tft.width(), tft.height()) != nullptr);

	initBuzzer();

	for (int i = 0; i < V_COUNT; i++)
	{
		latest.value[i] = NAN;
	}
	// Priority above loop(), so it can interrupt the queries
	xTaskCreatePinnedToCore(displayTask, "display", 8192, nullptr, 2, nullptr, ARDUINO_RUNNING_CORE);
}

void refreshDisplay(const DisplayData &data)
{
	portENTER_CRITICAL(&dataMux);
	latest = data;
	newData = true;
	portEXIT_CRITICAL(&dataMux);
}

bool takeReconnectRequest(void)
{
	bool request = reconnectRequest;
	reconnectRequest = false;
	return request;
}
