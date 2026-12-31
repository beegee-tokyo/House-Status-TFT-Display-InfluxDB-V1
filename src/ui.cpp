/**
 * @file ui.cpp
 * @brief Screen layout for the house status display (320 x 240, landscape)
 */
#include "ui.h"

namespace
{
	// RGB888 colors (uint32_t selects 24 bit color in LovyanGFX)
	const uint32_t C_BG = 0x000000;
	const uint32_t C_TEXT = 0xFFFFFF;
	const uint32_t C_LABEL = 0x9AA5B1;
	const uint32_t C_STALE = 0x6B6B6B;
	const uint32_t C_LINE = 0x3A4450;
	const uint32_t C_DATE = 0x7FD4FF;
	const uint32_t C_EMPTY = 0x1C232B;
	const uint32_t C_RED = 0xE53935;
	const uint32_t C_ORANGE = 0xF57C00;
	const uint32_t C_BLUE = 0x1565C0;
	const uint32_t C_PIPE = 0x7D8793;

	// Value colors, brighter than the water colors to be readable on black
	const uint32_t V_RED = 0xFF5252;
	const uint32_t V_ORANGE = 0xFF9800;
	const uint32_t V_YELLOW = 0xFFEB3B;
	const uint32_t V_GREEN = 0x66BB6A;
	const uint32_t V_BLUE = 0x42A5F5;

	const int DIVIDER_X = 128;

	/**
	 * < 0.3 m red, < 0.5 m orange, 0.5 .. 1.1 m blue, >= 1.1 m red
	 */
	uint32_t tankColor(double level)
	{
		if (level < 0.3)
			return C_RED;
		if (level < 0.5)
			return C_ORANGE;
		if (level < TANK_FULL_M)
			return C_BLUE;
		return C_RED;
	}

	/** Color of a value on the right side, depending on its thresholds */
	uint32_t valueColor(int index, double v)
	{
		switch (index)
		{
		case V_SOLAR_NOW: // W
			return v < 1000 ? V_RED : v < 1800 ? V_YELLOW : v <= 2000 ? V_GREEN : V_BLUE;
		case V_SOLAR_TODAY: // Wh
			return v < 10000 ? V_RED : v < 11000 ? V_YELLOW : v <= 13000 ? V_GREEN : V_BLUE;
		case V_SUN: // W/m2
			return v < 250 ? V_RED : v < 500 ? V_ORANGE : v < 750 ? V_YELLOW : v <= 990 ? V_GREEN : V_BLUE;
		case V_TEMP: // deg C
			return v < 28 ? V_GREEN : v <= 35 ? V_YELLOW : V_RED;
		case V_HUMID: // %RH
			return v < 35 ? V_GREEN : v <= 70 ? V_YELLOW : V_RED;
		default: // no thresholds for the barometer
			return C_TEXT;
		}
	}

	/** Format a value, "--" if nothing was received yet */
	void formatValue(char *out, size_t len, double value, int decimals)
	{
		if (isnan(value))
			snprintf(out, len, "--");
		else
			snprintf(out, len, "%.*f", decimals, value);
	}

	/** WiFi symbol: green = OK, orange = no WiFi, red = no InfluxDB */
	void drawStatusIcon(lgfx::LovyanGFX &gfx, int cx, int cy, LinkState link, bool connecting)
	{
		uint32_t color = link == LINK_OK ? V_GREEN : link == LINK_NO_WIFI ? V_ORANGE : V_RED;
		if (connecting)
			color = C_TEXT; // white while trying to connect
		// Angles are clockwise from 3 o'clock, 270 is straight up
		gfx.fillArc(cx, cy, 15, 18, 225, 315, color);
		gfx.fillArc(cx, cy, 8, 11, 225, 315, color);
		gfx.fillCircle(cx, cy - 1, 3, color);
		if (link != LINK_OK && !connecting)
		{
			gfx.drawWideLine(cx - 11, cy - 18, cx + 11, cy + 2, 3.5f, C_BG);
			gfx.drawWideLine(cx - 11, cy - 16, cx + 11, cy + 4, 1.5f, color);
		}
	}

	/** 5 segment signal strength bar, centered on cx */
	void drawSignalBars(lgfx::LovyanGFX &gfx, int cx, int bottom, int bars)
	{
		const int width = 4, gap = 2;
		int x = cx - (5 * width + 4 * gap) / 2;
		for (int i = 0; i < 5; i++)
		{
			int height = 3 + i * 3; // 3 .. 15 pixel
			gfx.fillRect(x + i * (width + gap), bottom - height, width, height, i < bars ? C_TEXT : C_LINE);
		}
	}

	void drawHeader(lgfx::LovyanGFX &gfx, const DisplayData &d)
	{
		char timeText[8] = "--:--";
		char dateText[24] = "no time yet";
		if (d.timeValid)
		{
			strftime(timeText, sizeof(timeText), "%H:%M", &d.now);
			strftime(dateText, sizeof(dateText), "%a %d %b", &d.now);
		}

		gfx.setFont(&fonts::FreeSansBold24pt7b);
		gfx.setTextColor(C_DATE);
		gfx.setTextDatum(textdatum_t::middle_left);
		gfx.drawString(timeText, 6, 25);

		gfx.setFont(&fonts::FreeSansBold12pt7b);
		gfx.setTextColor(d.testName ? V_ORANGE : C_DATE);
		gfx.setTextDatum(textdatum_t::middle_right);
		gfx.drawString(d.testName ? d.testName : dateText, 315, 25);

		drawStatusIcon(gfx, 145, 24, d.link, d.connecting);
		drawSignalBars(gfx, 145, 46, d.wifiBars);

		gfx.drawFastHLine(0, 49, 320, C_LINE);
		gfx.drawFastVLine(DIVIDER_X, 50, 190, C_LINE);
	}

	void drawTank(lgfx::LovyanGFX &gfx, const DisplayData &d)
	{
		const int x = 18, y = 108, w = 92, h = 122, r = 18;
		const int cx = x + w / 2;
		double level = d.value[V_TANK];

		// Inlet pipe from the left edge, elbow down into the tank
		const int pipeY = 84, pipeW = 10;
		gfx.fillRect(0, pipeY, cx - pipeW / 2, pipeW, C_PIPE);
		gfx.fillRoundRect(cx - 14, pipeY, 14 + pipeW / 2, pipeW, 4, C_PIPE);
		gfx.fillRect(cx - pipeW / 2, pipeY + 4, pipeW, y - pipeY - 4, C_PIPE);

		// Inlet flange and feet
		gfx.fillRoundRect(cx - 14, y - 7, 28, 9, 2, C_LABEL);
		gfx.fillRect(x + 14, y + h - 2, 12, 8, C_LABEL);
		gfx.fillRect(x + w - 26, y + h - 2, 12, 8, C_LABEL);

		// Empty tank body
		gfx.fillRoundRect(x, y, w, h, r, C_EMPTY);

		// Water: same shape, clipped at the water line
		if (!isnan(level) && level > 0)
		{
			double ratio = level / TANK_FULL_M;
			if (ratio > 1.0)
				ratio = 1.0;
			int waterHeight = (int)(ratio * h + 0.5);
			if (waterHeight > 0)
			{
				gfx.setClipRect(x, y + h - waterHeight, w, waterHeight);
				gfx.fillRoundRect(x, y, w, h, r, d.fresh[V_TANK] ? tankColor(level) : C_STALE);
				gfx.clearClipRect();
			}
		}

		// Outline, 3 pixel wide
		for (int i = 0; i < 3; i++)
		{
			// Blinks red while the alarm is running, tap the tank to stop it
			gfx.drawRoundRect(x - i, y - i, w + 2 * i, h + 2 * i, r + i, d.alarm && d.blinkOn ? V_RED : C_LABEL);
		}

		// Level in meter, with shadow so it stays readable across the water line
		char text[16];
		formatValue(text, sizeof(text), level, 2);
		if (!isnan(level))
			strncat(text, " m", sizeof(text) - strlen(text) - 1);
		gfx.setFont(&fonts::FreeSansBold12pt7b);
		gfx.setTextDatum(textdatum_t::middle_center);
		gfx.setTextColor(C_BG);
		gfx.drawString(text, cx + 2, y + h / 2 + 2);
		gfx.setTextColor(C_TEXT);
		gfx.drawString(text, cx, y + h / 2);

		// Water pressure above the inlet pipe
		double pressure = d.value[V_PRESSURE];
		if (!isnan(pressure) && pressure < PRESSURE_MIN_BAR)
		{
			if (d.blinkOn)
				gfx.fillCircle(cx, 67, 10, V_RED);
		}
		else
		{
			formatValue(text, sizeof(text), pressure, 2);
			strncat(text, " bar", sizeof(text) - strlen(text) - 1);
			gfx.setTextColor(d.fresh[V_PRESSURE] ? C_TEXT : C_STALE);
			gfx.drawString(text, cx, 67);
		}
	}

	void drawValues(lgfx::LovyanGFX &gfx, const DisplayData &d)
	{
		struct Row
		{
			const char *label;
			int index;
			int decimals;
			const char *unit;
			bool degree;
		};
		static const Row rows[] = {
			{"Solar now", V_SOLAR_NOW, 0, "W", false},
			{"Solar today", V_SOLAR_TODAY, 0, "Wh", false},
			{"Sun", V_SUN, 0, "W/m2", false},
			{"Temp", V_TEMP, 1, "C", true},
			{"Humidity", V_HUMID, 0, "%", false},
			{"Barometer", V_BARO, 0, "mbar", false},
		};
		const int left = DIVIDER_X + 8, right = 315, top = 51, rowH = 31;

		for (int i = 0; i < 6; i++)
		{
			const Row &row = rows[i];
			int mid = top + i * rowH + rowH / 2;
			bool fresh = d.fresh[row.index];

			gfx.setFont(&fonts::Font2);
			gfx.setTextColor(C_LABEL);
			gfx.setTextDatum(textdatum_t::middle_left);
			gfx.drawString(row.label, left, mid + 1);

			gfx.setTextDatum(textdatum_t::middle_right);
			gfx.drawString(row.unit, right, mid + 1);
			int valueRight = right - gfx.textWidth(row.unit) - 5;
			if (row.degree)
			{
				gfx.drawCircle(valueRight + 1, mid - 4, 2, C_LABEL);
				valueRight -= 6;
			}

			char text[16];
			formatValue(text, sizeof(text), d.value[row.index], row.decimals);
			gfx.setFont(&fonts::FreeSansBold12pt7b);
			gfx.setTextColor(fresh ? valueColor(row.index, d.value[row.index]) : C_STALE);
			gfx.drawString(text, valueRight, mid);

			if (i < 5)
				gfx.drawFastHLine(left, top + (i + 1) * rowH, right - left, C_EMPTY);
		}
	}
} // namespace

bool isFlowing(const DisplayData &d)
{
	// NAN compares false
	return d.fresh[V_PRESSURE] && d.value[V_PRESSURE] >= PRESSURE_MIN_BAR;
}

void drawPipeFlow(lgfx::LovyanGFX &gfx, const DisplayData &d)
{
	const uint32_t water = 0x1E88E5, shine = 0xB3E5FC;
	const int across = 6; // width of the water inside the 10 pixel hose
	const int bendX = 61; // left side of the part going down
	const int horizontal = bendX + across;
	const int vertical = FLOW_H - across;
	const int period = 14, dash = 6;
	bool flowing = isFlowing(d);

	// s runs along the hose, from the left edge to the tank
	for (int s = 0; s < horizontal + vertical; s++)
	{
		uint32_t color = C_EMPTY;
		if (flowing)
		{
			int pos = (s + period - (int)(d.flowStep % period)) % period;
			color = pos < dash ? shine : water;
		}
		if (s < horizontal)
			gfx.fillRect(s, FLOW_Y, 1, across, color);
		else
			gfx.fillRect(bendX, FLOW_Y + across + s - horizontal, across, 1, color);
	}
}

void drawScreen(lgfx::LovyanGFX &gfx, const DisplayData &data)
{
	gfx.fillScreen(C_BG);
	drawHeader(gfx, data);
	drawTank(gfx, data);
	drawPipeFlow(gfx, data);
	drawValues(gfx, data);
}
