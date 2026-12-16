/***********************************************************************************
 * Copyright (C) Risto Kõiva
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 ***********************************************************************************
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
