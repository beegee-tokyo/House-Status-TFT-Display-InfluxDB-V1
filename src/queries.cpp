/**
 * @file queries.h
 * @author Bernd Giesecke (bernd@giesecke.tk)
 * @brief InfluxDB queries
 * @version 0.1
 * @date 2026-12-30
 *
 * @copyright Copyright (c) 2026
 *
 */
#include <Arduino.h>
#include <InfluxDbClient.h>
#include "main.h"

String water_level =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_analog_in_1\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard SensorHub\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n"
	// Same calibration as in Grafana: raw sensor value to meter
	"  |> map(fn: (r) => ({r with _value: float(v: r._value) * 0.325 - 1.25}))\n";

String water_pressure =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_barometer_11\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard SensorHub\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n";

String sun_now =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_pyranometer_1\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard SensorHub\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n";

String solar_now =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_power_1\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard Solar Inverter RAK3112\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n";

String solar_today =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_energy_1\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard Solar Inverter RAK3112\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n";

String temperature_outside =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_temperature_23\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard SensorHub\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n";

String hunidity_outside =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_humidity_prec_24\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard SensorHub\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n";

String pressure_outside =
	"from(bucket: \"" INFLUXDB_BUCKET "\")\n"
	"  |> range(start: -1h)\n"
	"  |> filter(fn: (r) => r[\"_measurement\"] == \"device_frmpayload_data_barometer_25\")\n"
	"  |> filter(fn: (r) => r[\"_field\"] == \"value\")\n"
	"  |> filter(fn: (r) => r[\"device_name\"] == \"Frontyard SensorHub\")"
	"  |> group()\n"
	"  |> sort(columns: [\"_time\"])\n"
	"  |> last()\n";

/** Set by doQuery() if the server could not be queried (not the same as "no data") */
bool g_query_error = false;

bool doQuery(InfluxDBClient &client, const String &query, double &level, float divider)
{
	FluxQueryResult result = client.query(query);
	bool found = false;

	while (result.next())
	{
		FluxValue v = result.getValueByName("_value");
		String raw = v.getRawValue(); // text as sent by InfluxDB
		if (raw.length() > 0)
		{
			level = raw.toDouble(); // works for float, int and uint
			level = level / divider;
			found = true;
		}
	}

	g_query_error = result.getError() != "";
	if (g_query_error)
	{
		Serial.println("Query failed: " + result.getError());
		found = false;
	}
	result.close();
	return found;
}

/**
 * @brief Check that InfluxDB is reachable and accepts our login and database
 */
bool checkInflux(InfluxDBClient &client)
{
	if (!client.validateConnection()) // server reachable, does not check the token
	{
		Serial.println("InfluxDB not reachable: " + client.getLastErrorMessage());
		return false;
	}
	// FluxQueryResult result = client.query("from(bucket: \"" INFLUXDB_BUCKET "\") |> range(start: -1m) |> limit(n: 1)");
	FluxQueryResult result = client.query(water_level);
	while (result.next())
	{
	}
	bool ok = result.getError() == "";
	if (!ok)
	{
		Serial.println("InfluxDB query test failed: " + result.getError());
	}
	result.close();
	return ok;
}
