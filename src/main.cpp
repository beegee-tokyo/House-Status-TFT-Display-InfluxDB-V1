/**
 * @file main.cpp
 * @author Bernd Giesecke (bernd@giesecke.tk)
 * @brief WisBlock application template for LoRaWAN using Basics Modem WisBlockLoRaWAN library
 * @version 0.1
 * @date 2026-10-12
 *
 * @copyright Copyright (c) 2026
 *
 */
#include "main.h"
#include "display.h"
#include <esp_sleep.h>

// Declare WiFi instance
WiFiMulti wifiMulti;

// Declare InfluxDB client instance with preconfigured InfluxCloud certificate
InfluxDBClient client; // no brackets, "client()" declares a function

// Declare Data point
Point sensor("wifi_status");

// Water tank level
double tankLevel;
double waterPressure;
double solarNow;
double solarToday;
double sunNow;
double temperatureOutside;
double humidityOutside;
double barometricOutside;

/** How often the values are read from InfluxDB */
#define QUERY_INTERVAL_MS 30000
/** The first retries after a failure are fast, set QUICK_RETRIES to 0 to disable */
#define QUICK_RETRIES 3
#define QUICK_RETRY_MS 15000
/** Retry interval if WiFi or InfluxDB is still disconnected */
#define RECONNECT_INTERVAL_MS (5 * 60 * 1000)
/** Max time for one WiFi connection attempt */
#define WIFI_TIMEOUT_MS 10000
/** WiFi connection attempts at startup */
#define BOOT_WIFI_ATTEMPTS 3

int failedConnects = 0;

uint32_t lastQuery = 0;
uint32_t lastRetry = 0;

/** Everything shown on the screen */
DisplayData screen;

/**
 * @brief Send the latest values to the display
 */
void updateScreen(void)
{
	screen.value[V_TANK] = tankLevel;
	screen.value[V_PRESSURE] = waterPressure;
	screen.value[V_SOLAR_NOW] = solarNow;
	screen.value[V_SOLAR_TODAY] = solarToday;
	screen.value[V_SUN] = sunNow;
	screen.value[V_TEMP] = temperatureOutside;
	screen.value[V_HUMID] = humidityOutside;
	screen.value[V_BARO] = barometricOutside;

	refreshDisplay(screen);
}

/**
 * @brief Time to wait before the next connection attempt
 */
uint32_t retryInterval(void)
{
	return failedConnects <= QUICK_RETRIES ? QUICK_RETRY_MS : RECONNECT_INTERVAL_MS;
}

/**
 * @brief Convert the RSSI into 0 .. 5 bars
 */
int signalBars(void)
{
	if (WiFi.status() != WL_CONNECTED)
	{
		return 0;
	}
	int rssi = WiFi.RSSI();
	return rssi >= -55 ? 5 : rssi >= -65 ? 4 : rssi >= -72 ? 3 : rssi >= -80 ? 2 : 1;
}

/**
 * @brief Mark the connection as lost and schedule the next retry
 */
void goOffline(LinkState state, const char *reason)
{
	failedConnects++;
	Serial.printf("%s, retry in %lu s\n", reason, (unsigned long)(retryInterval() / 1000));
	screen.link = state;
	screen.connecting = false;
	screen.wifiBars = signalBars();
	for (int i = 0; i < V_COUNT; i++)
	{
		screen.fresh[i] = false; // old values are shown grey
	}
	lastRetry = millis();
	updateScreen();
}

/**
 * @brief Query one value
 *
 * @return false if the connection is lost
 */
bool readValue(int index, const String &query, double &target, float divider, const char *format)
{
	screen.fresh[index] = doQuery(client, query, target, divider);
	if (WiFi.status() != WL_CONNECTED)
	{
		goOffline(LINK_NO_WIFI, "WiFi connection lost");
		return false;
	}
	if (screen.fresh[index])
	{
		Serial.printf(format, target);
		Serial.println();
	}
	else if (g_query_error && !checkInflux(client)) // second check, ignores a single glitch
	{
		goOffline(WiFi.status() == WL_CONNECTED ? LINK_NO_INFLUX : LINK_NO_WIFI, "InfluxDB connection lost");
		return false;
	}
	else
	{
		Serial.println("No data");
	}
	updateScreen(); // show each value as soon as it arrives
	return true;
}

/**
 * @brief Read all values, stops as soon as the connection is lost
 */
void readAllValues(void)
{
	lastQuery = millis();
	readValue(V_TANK, water_level, tankLevel, 1, "Level: %.2f meter") &&
		readValue(V_PRESSURE, water_pressure, waterPressure, 10, "Pressure: %.2f bar") &&
		readValue(V_SOLAR_NOW, solar_now, solarNow, 1, "Solar production now: %.0f W") &&
		readValue(V_SOLAR_TODAY, solar_today, solarToday, 0.001, "Solar production today: %.0f Wh") &&
		readValue(V_SUN, sun_now, sunNow, 1, "Sun Exposure now: %.0f W/m2") &&
		readValue(V_TEMP, temperature_outside, temperatureOutside, 1, "Temperature outside: %.1f ^C") &&
		readValue(V_HUMID, hunidity_outside, humidityOutside, 1, "Humidity outside: %.0f %%RH") &&
		readValue(V_BARO, pressure_outside, barometricOutside, 1, "Barometric pressure: %.0f mbar");
}

/**
 * @brief One WiFi connection attempt with a freshly restarted radio
 */
bool connectWiFi(void)
{
	Serial.println("Connecting to WiFi");
	WiFi.disconnect(true);
	WiFi.mode(WIFI_OFF);
	delay(200);
	WiFi.mode(WIFI_STA);
	WiFi.setAutoReconnect(false); // reconnect is handled in loop()
	WiFi.setSleep(false);		  // modem sleep can cause drops and timeouts
	return wifiMulti.run(WIFI_TIMEOUT_MS) == WL_CONNECTED;
}

/**
 * @brief Connect WiFi (if needed) and InfluxDB, then read the values
 */
void connectAll(void)
{
	screen.connecting = true; // white icon
	updateScreen();

	if (WiFi.status() != WL_CONNECTED && !connectWiFi())
	{
		goOffline(LINK_NO_WIFI, "WiFi connection failed");
		return;
	}
	screen.wifiBars = signalBars();

	// Set the clock once, SNTP keeps it updated afterwards
	static bool timeSynced = false;
	if (!timeSynced)
	{
		// We use the NTP servers in your area as provided by: https://www.pool.ntp.org/zone/
		timeSync(TZ_INFO, "pool.ntp.org", "time.nis.gov");
		timeSynced = time(nullptr) > 1700000000;
	}

	if (!checkInflux(client))
	{
		goOffline(WiFi.status() == WL_CONNECTED ? LINK_NO_INFLUX : LINK_NO_WIFI, "InfluxDB connection failed");
		return;
	}

	Serial.print("Connected to InfluxDB: ");
	Serial.println(client.getServerUrl());
	screen.link = LINK_OK;
	screen.connecting = false;
	failedConnects = 0;
	updateScreen();
	readAllValues();
}

void setup()
{
	Serial.begin(115200);

	// Show the empty dashboard while WiFi and time sync are running
	tankLevel = waterPressure = solarNow = solarToday = NAN;
	sunNow = temperatureOutside = humidityOutside = barometricOutside = NAN;
	initDisplay();
	updateScreen();

	// Setup wifi
	WiFi.persistent(false); // do not use or store settings in flash
	wifiMulti.addAP(WIFI_SSID, WIFI_PASSWORD);
	client.setConnectionParamsV1(INFLUXDB_URL, INFLUXDB_BUCKET, INFLUXDB_USER, INFLUXDB_PW);
	client.setHTTPOptions(HTTPOptions().httpReadTimeout(10000));

	// ESP32-S3 can fail to connect after flashing until it is reset
	bool wifiUp = false;
	for (int attempt = 0; attempt < BOOT_WIFI_ATTEMPTS && !wifiUp; attempt++)
	{
		wifiUp = connectWiFi();
	}
	if (!wifiUp && esp_reset_reason() != ESP_RST_DEEPSLEEP)
	{
		// Once only: 1 s deep sleep powers down the radio and restarts the firmware
		Serial.println("No WiFi, restarting");
		Serial.flush();
		esp_sleep_enable_timer_wakeup(1000000ULL);
		esp_deep_sleep_start();
	}

	connectAll();
}

void loop()
{
	static uint32_t lastSignalCheck = 0;

	if (screen.link != LINK_NO_WIFI && WiFi.status() != WL_CONNECTED)
	{
		goOffline(LINK_NO_WIFI, "WiFi connection lost");
	}

	// Manual reconnect by touching the WiFi icon
	if (takeReconnectRequest() && screen.link != LINK_OK)
	{
		connectAll();
		takeReconnectRequest(); // ignore taps during the attempt
	}

	// Update the signal strength bars
	if (millis() - lastSignalCheck >= 2000)
	{
		lastSignalCheck = millis();
		int bars = signalBars();
		if (bars != screen.wifiBars)
		{
			screen.wifiBars = bars;
			updateScreen();
		}
	}

	if (screen.link != LINK_OK)
	{
		if (millis() - lastRetry >= retryInterval())
		{
			connectAll();
		}
	}
	else if (millis() - lastQuery >= QUERY_INTERVAL_MS)
	{
		readAllValues();
	}

	delay(200);
}
