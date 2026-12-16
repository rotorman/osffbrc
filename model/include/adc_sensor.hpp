/**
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
