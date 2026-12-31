/**
 * @file display.h
 * @brief RAK14014 driver setup and screen refresh
 */
#pragma once
#include "ui.h"

/** Power up and initialize the RAK14014 */
void initDisplay(void);

/**
 * @brief Hand new values to the display task
 *
 * The task adds the time and the blink phase and redraws when needed, so the
 * clock and the blinking dot keep running while loop() is busy.
 */
void refreshDisplay(const DisplayData &data);

/** @return true once after the WiFi icon was touched */
bool takeReconnectRequest(void);
