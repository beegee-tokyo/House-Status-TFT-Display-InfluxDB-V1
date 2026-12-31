/**
 * @file buzzer.cpp
 * @brief RAK18001 buzzer in sensor slot A, passive, driven by PWM on WB_IO1
 */
#include <Arduino.h>
#include "buzzer.h"

#define BUZZER_PIN WB_IO1
#define BUZZER_FREQ 4000 // resonance frequency of the buzzer, loudest
#define BUZZER_CHANNEL 2 // channel 7 is used by the backlight

void initBuzzer(void)
{
	pinMode(BUZZER_PIN, OUTPUT);
	digitalWrite(BUZZER_PIN, LOW);
#if ESP_ARDUINO_VERSION_MAJOR >= 3
	ledcAttachChannel(BUZZER_PIN, BUZZER_FREQ, 8, BUZZER_CHANNEL);
	ledcWrite(BUZZER_PIN, 0);
#else
	ledcSetup(BUZZER_CHANNEL, BUZZER_FREQ, 8);
	ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
	ledcWrite(BUZZER_CHANNEL, 0);
#endif
}

void setBuzzer(bool on)
{
	static bool isOn = false;
	if (on == isOn)
		return;
	isOn = on;
	// 50% duty cycle for the tone, 0 keeps the pin low and the buzzer cold
#if ESP_ARDUINO_VERSION_MAJOR >= 3
	ledcWrite(BUZZER_PIN, on ? 128 : 0);
#else
	ledcWrite(BUZZER_CHANNEL, on ? 128 : 0);
#endif
}
