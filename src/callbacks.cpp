// /**
//  * @file callbacks.cpp
//  * @author Bernd Giesecke (bernd@giesecke.tk)
//  * @brief LoRaWAN, Timer and other callbacks
//  * @version 0.1
//  * @date 2026-10-12
//  * 
//  * @copyright Copyright (c) 2026
//  * 
//  */
// #include "main.h"

// /**
//  * @brief Timer event that wakes up the loop task frequently
//  *
//  * @param unused
//  */
// void periodic_wakeup(TimerHandle_t unused)
// {
// 	if (g_task_sem != NULL)
// 	{
// 		// Switch on LED to show we are awake
// 		digitalWrite(LED_GREEN, HIGH);
// 		taskEventSet(STATUS);
// 		// Wake up task to send initial packet
// 		xSemaphoreGive(g_task_sem);
// 	}
// }