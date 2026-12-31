/**
 * @file alarm.h
 * @brief Buzzer alarm rules for water level and water pressure (no hardware access)
 */
#pragma once
#include <stdint.h>

// Low pressure: 3 beeps, once per event
#define ALARM_PRESSURE_BAR 0.2
#define ALARM_PRESSURE_REARM_BAR 0.25
#define ALARM_PRESSURE_BEEPS 3

// High water (overflow): same pattern as low water
#define ALARM_HIGH_M 1.1
#define ALARM_HIGH_REARM_M 1.05

// Low and high water: bursts of 6 beeps every 30 s, 3 bursts, 5 minutes pause, repeat until cancelled
#define ALARM_LEVEL_M 0.3
#define ALARM_LEVEL_REARM_M 0.35
#define ALARM_LEVEL_BEEPS 6
#define ALARM_BURSTS 3
#define ALARM_BURST_PERIOD_MS 30000UL
#define ALARM_PAUSE_MS (5 * 60 * 1000UL)

// One beep every second, this long
#define ALARM_BEEP_PERIOD_MS 1000UL
#define ALARM_BEEP_ON_MS 400UL

/** One independent set of alarms, the test mode uses its own */
class Alarm
{
public:
	/** Feed the latest readings, call with fresh = false for old or missing values */
	void input(double level, bool levelFresh, double pressure, bool pressureFresh, uint32_t now);

	/** @return true if the buzzer has to sound at this moment */
	bool tick(uint32_t now);

	/** @return true while an alarm is running (including the pauses) */
	bool active(void) const { return pressureRunning || running != NONE; }

	/** Cancel all running alarms */
	void cancel(void);

private:
	enum LevelAlarm
	{
		NONE,
		LOW_WATER,
		HIGH_WATER
	};
	void startLevel(LevelAlarm type, uint32_t now);

	bool pressureArmed = true;
	bool pressureRunning = false;
	uint32_t pressureStart = 0;

	bool lowArmed = true;
	bool highArmed = true;
	LevelAlarm running = NONE;
	uint32_t levelStart = 0;
};
