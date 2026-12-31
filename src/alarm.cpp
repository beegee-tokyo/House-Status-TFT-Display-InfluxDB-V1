/**
 * @file alarm.cpp
 * @brief Buzzer alarm rules for water level and water pressure (no hardware access)
 */
#include "alarm.h"

namespace
{
	const uint32_t BURST_LENGTH_MS = ALARM_LEVEL_BEEPS * ALARM_BEEP_PERIOD_MS;
	const uint32_t CYCLE_MS = (ALARM_BURSTS - 1) * ALARM_BURST_PERIOD_MS + BURST_LENGTH_MS + ALARM_PAUSE_MS;

} // namespace

void Alarm::startLevel(LevelAlarm type, uint32_t now)
{
	running = type; // stays on until cancelled, even if the level recovers
	levelStart = now;
}

void Alarm::input(double level, bool levelFresh, double pressure, bool pressureFresh, uint32_t now)
{
	if (pressureFresh)
	{
		if (pressure < ALARM_PRESSURE_BAR && pressureArmed)
		{
			pressureArmed = false;
			pressureRunning = true;
			pressureStart = now;
		}
		else if (pressure >= ALARM_PRESSURE_REARM_BAR)
		{
			pressureArmed = true;
		}
	}

	if (levelFresh)
	{
		if (level < ALARM_LEVEL_M && lowArmed)
		{
			lowArmed = false;
			startLevel(LOW_WATER, now);
		}
		else if (level >= ALARM_LEVEL_REARM_M && running != LOW_WATER)
		{
			lowArmed = true;
		}

		if (level >= ALARM_HIGH_M && highArmed)
		{
			highArmed = false;
			startLevel(HIGH_WATER, now);
		}
		else if (level < ALARM_HIGH_REARM_M && running != HIGH_WATER)
		{
			highArmed = true;
		}
	}
}

bool Alarm::tick(uint32_t now)
{
	if (pressureRunning)
	{
		uint32_t elapsed = now - pressureStart;
		if (elapsed < ALARM_PRESSURE_BEEPS * ALARM_BEEP_PERIOD_MS)
		{
			levelStart = now; // level alarm starts after the pressure beeps
			return elapsed % ALARM_BEEP_PERIOD_MS < ALARM_BEEP_ON_MS;
		}
		pressureRunning = false;
	}

	if (running != NONE)
	{
		uint32_t elapsed = (now - levelStart) % CYCLE_MS;
		uint32_t burst = elapsed / ALARM_BURST_PERIOD_MS;
		uint32_t inBurst = elapsed % ALARM_BURST_PERIOD_MS;
		return burst < ALARM_BURSTS && inBurst < BURST_LENGTH_MS && inBurst % ALARM_BEEP_PERIOD_MS < ALARM_BEEP_ON_MS;
	}
	return false;
}

void Alarm::cancel(void)
{
	pressureRunning = false;
	running = NONE; // not armed again until the level has recovered
}
