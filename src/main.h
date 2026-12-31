/**
 * @file main.h
 * @author Bernd Giesecke (bernd@giesecke.tk)
 * @brief Defines and includes
 * @version 0.1
 * @date 2026-12-30
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <Arduino.h>
#include <WiFiMulti.h>
#include <InfluxDbClient.h>
#include <InfluxDbCloud.h>

/** Credentials for WiFi and InfluxDB access are stored in the none-public file credentials.h */
#ifdef ITSMINE
#include "credentials.h"
#warning Using my credentials
#else
/** Fill below credentials with your use-case specific values */
#warning Using user set credentials
// WiFi AP SSID
#define WIFI_SSID "Not Of Your Concern"
// WiFi password
#define WIFI_PASSWORD "Not Of Your Concern"

#define INFLUXDB_URL "http://Not Of Your Concern:8086"
// InfluxDB 2.x: requires token and organisation to read values.
#define INFLUXDB_TOKEN "Not Of Your Concern"
#define INFLUXDB_ORG "Not Of Your Concern"
// InfluxDB 1.8 uses username and password
#define INFLUXDB_USER "Not Of Your Concern"
#define INFLUXDB_PW "Not Of Your Concern"
// InfluxDB 1.8: the "bucket" is the database name, as "database/retention-policy"
#define INFLUXDB_BUCKET "Not Of Your Concern" // database "_internal", retention policy "monitor"
#endif
// Time zone info
#define TZ_INFO "PHT-8"

// Forward declarations
bool doQuery(InfluxDBClient &client, const String &query, double &level, float divider);
bool checkInflux(InfluxDBClient &client);
extern bool g_query_error;

// Globals
extern String water_level;
extern String water_pressure;
extern String solar_now;
extern String solar_today;
extern String sun_now;
extern String temperature_outside;
extern String hunidity_outside;
extern String pressure_outside;

// /** Flag for the event type */
// extern volatile uint16_t g_task_event_type;
// /** Semaphore used by events to wake up loop task */
// extern SemaphoreHandle_t g_task_sem;
// /** Timer to wakeup task frequently and send message */
// extern TimerHandle_t g_task_wakeup_timer;

/**
 * The event flags are set from several tasks (LBM task, USB event task,
 * timers) and cleared from loop(), possibly on different cores. A plain
 * "flags |= x" / "flags &= ~x" is a read-modify-write that can lose an event
 * when two of them overlap, so all updates go through these helpers.
 */

// static portMUX_TYPE g_event_mux = portMUX_INITIALIZER_UNLOCKED;
// #define EVENT_LOCK() portENTER_CRITICAL(&g_event_mux)
// #define EVENT_UNLOCK() portEXIT_CRITICAL(&g_event_mux)

/**
 * @brief Set event flags
 *
 * The event flags are set from several tasks (LBM task, USB event task, timers) and cleared from
 * loop(), possibly on different cores. A plain `flags |= x` is a read-modify-write that can lose an
 * event when two of them overlap, so all updates run in a critical section.
 *
 * @param bits Event flag bits to set, e.g. STATUS
 */
// static inline void taskEventSet(uint16_t bits)
// {
// 	EVENT_LOCK();
// 	g_task_event_type |= bits;
// 	EVENT_UNLOCK();
// }

/**
 * @brief Clear event flags
 *
 * Counterpart of taskEventSet(), runs in a critical section as well.
 *
 * @param mask Inverted event mask, e.g. N_USB_DATA (all bits set except the one to clear)
 */
// static inline void taskEventClear(uint16_t mask)
// {
// 	EVENT_LOCK();
// 	g_task_event_type &= mask;
// 	EVENT_UNLOCK();
// }

// Debug
// Debug output set to 0 to disable app debug output
#ifndef MY_DEBUG
#define MY_DEBUG 1
#endif // MY_DEBUG

#if MY_DEBUG > 0
#define MYLOG(tag, ...)                  \
	do                                   \
	{                                    \
		if (tag)                         \
			Serial.printf("[%s] ", tag); \
		Serial.printf(__VA_ARGS__);      \
		Serial.printf("\n");             \
	} while (0);                         \
	delay(100)
#else
#define MYLOG(...)
#endif // MY_DEBUG
