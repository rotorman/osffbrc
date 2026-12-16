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
 * @file adc_sensor.cpp
 * @brief High-priority 1 kHz ADC sampling of the reference force sensor (INA333 + DYZ-100 load cell).
 */

#include "adc_sensor.hpp"
#include "config.hpp"
#include "types.hpp"
#include "ipc.hpp"

void adcSensorInit() {
    // Disable digital Schmitt trigger input buffer on A0 to reduce analog noise and leakage
    ::pinMode(PIN_FORCE_SENSOR_ADC, arduino::INPUT_DISABLE);
    analogReadResolution(12);
    analogReadAveraging(32);
}

void ADCSamplingTask(void *pvParameters) {
    (void)pvParameters;

    TickType_t   xLastWakeTime   = xTaskGetTickCount();
    InfoPacket_t latestServoData = {0, 0, CRSF_FAILSAFE_STEERING, CRSF_FAILSAFE_THROTTLE, 0};
    LogRecord_t  record;

    while (true) {
        // Sample 12-bit reference force sensor (0..4095, ~2047 = 0 N)
        uint16_t adc1 = analogRead(PIN_FORCE_SENSOR_ADC);

        // Publish latest sample to CRSF ISR for 500 Hz force telemetry downlink
        xQueueOverwrite(xADCtoCRSFQueue, &adc1);

        // Non-blocking peek at most recent servo feedback and RC commands
        xQueuePeek(xSerialToLogQueue, &latestServoData, 0);

        // Enqueue timestamped record only while ELRS is armed and SD file is ready
        if (g_elrsArmed && g_sdLoggingActive) {
            record.timestampMs = millis();
            record.adcRaw      = adc1;
            record.servoInfo   = latestServoData;

            // Non-blocking send; 1024-entry queue absorbs ~1 second of SD file rollovers
            xQueueSend(xLogRecordQueue, &record, 0);
        }

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(LOG_INTERVAL_USEC / 1000));
    }
}
