/**
 * @file ui.h
 * @brief Screen layout for the house status display (320 x 240, landscape)
 */
#pragma once
#include <LovyanGFX.hpp>
#include <math.h>
#include <time.h>

/** Water level that fills the tank silhouette completely, adjust to your tank */
#define TANK_FULL_M 1.09

/** Below this water pressure (bar) a blinking red dot replaces the value */
#define PRESSURE_MIN_BAR 0.1

/** Index into DisplayData::fresh */
enum
{
	V_TANK,
	V_PRESSURE,
	V_SOLAR_NOW,
	V_SOLAR_TODAY,
	V_SUN,
	V_TEMP,
	V_HUMID,
	V_BARO,
	V_COUNT
};

/** Connection state, shown by the color of the WiFi icon */
enum LinkState
{
	LINK_NO_WIFI,	// orange
	LINK_NO_INFLUX, // red, WiFi is up
	LINK_OK			// green
};

struct DisplayData
{
	double value[V_COUNT]; // NAN = never received
	bool fresh[V_COUNT];   // false = last query returned nothing
	LinkState link;
	int wifiBars;          // signal strength 0 .. 5
	bool connecting;       // connection attempt is running
	bool alarm;            // buzzer alarm is running
	const char *testName;  // shown instead of the date in test mode, else nullptr
	uint32_t flowStep;     // animation position of the water in the hose
	bool blinkOn;          // phase of the blinking low pressure dot
	bool timeValid;
	struct tm now;
};

/** Part of the screen that changes during the hose animation */
#define FLOW_X 0
#define FLOW_Y 86
#define FLOW_W 67
#define FLOW_H 15

/** @return true if water is flowing, i.e. there is pressure on the line */
bool isFlowing(const DisplayData &data);

/** Draw only the water inside the hose */
void drawPipeFlow(lgfx::LovyanGFX &gfx, const DisplayData &data);

/** Draw the complete screen into gfx (sprite or display) */
void drawScreen(lgfx::LovyanGFX &gfx, const DisplayData &data);
