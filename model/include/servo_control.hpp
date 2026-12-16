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
 * @file servo_control.hpp
 * @brief Deterministic 500 Hz half-duplex serial bus control and feedback polling
 *        for the WaveShare/Feetech STS/ST series serial protocol servo on Serial8.
 */

#pragma once

/**
 * @brief Initializes Serial8 UART parameters for the Feetech SMS/STS servo bus.
 */
void servoControlInit();

/**
 * @brief FreeRTOS task function: writes target steering position and polls load/current feedback at 500 Hz.
 * @param pvParameters Unused FreeRTOS task parameter.
 */
void ServoControlTask(void *pvParameters);
