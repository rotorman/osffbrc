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
 * @file adc_sensor.hpp
 * @brief Deterministic 1 kHz analog force-sensor sampling on pin A0 (Daysensor DYZ-100 + INA333).
 */

#pragma once

/**
 * @brief Configures pin A0 (disables digital Schmitt trigger) and sets 12-bit ADC resolution/averaging.
 */
void adcSensorInit();

/**
 * @brief FreeRTOS task function: samples A0 at 1 kHz, updates CRSF telemetry queue, and feeds SD logger.
 * @param pvParameters Unused FreeRTOS task parameter.
 */
void ADCSamplingTask(void *pvParameters);
