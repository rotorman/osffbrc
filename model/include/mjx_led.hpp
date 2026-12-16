/**
 * @file mjx_led.hpp
 * @brief Hardware-timer-driven pulse generator for controlling MJX LED modules at 40 Hz.
 */

#pragma once

/**
 * @brief Configures the MJX LED GPIO pin to a safe low output state.
 */
void mjxLedInit();

/**
 * @brief FreeRTOS task function: reads RC channel 4 state and triggers 40 Hz pulse frames via IntervalTimer.
 * @param pvParameters Unused FreeRTOS task parameter.
 */
void MjxLedControlTask(void *pvParameters);
