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
 * @file diagnostics.cpp
 * @brief Bench diagnostics task printing FreeRTOS stack high-water marks and CRSF RX counts.
 */

#include "diagnostics.hpp"

#if DEBUG_SERIAL

#include "ipc.hpp"

void StackMonitorTask(void *pvParameters) {
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (true) {
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(5000)); // Report every 5 seconds

        if (::Serial) {
            ::Serial.println("\n--- FreeRTOS Stack High-Water Marks (min free bytes) ---");

            auto printTaskStack = [](const char *name, TaskHandle_t handle, uint32_t allocatedWords) {
                if (handle != nullptr) {
                    // Check if task hasn't deleted itself (e.g., SDLoggingTask on missing SD card)
                    if (eTaskGetState(handle) != eDeleted) {
                        UBaseType_t freeWords  = uxTaskGetStackHighWaterMark(handle);
                        uint32_t    freeBytes  = freeWords * sizeof(StackType_t);
                        uint32_t    totalBytes = allocatedWords * sizeof(StackType_t);
                        ::Serial.printf("%-14s: %5lu / %5lu bytes free (%lu words)\n",
                                        name, freeBytes, totalBytes, (uint32_t)freeWords);
                    } else {
                        ::Serial.printf("%-14s: [DELETED]\n", name);
                    }
                }
            };

            printTaskStack("ADC_1kHz",     xADCTaskHandle,    STACK_WORDS_ADC);
            printTaskStack("Servo_500Hz",  xServoTaskHandle,  STACK_WORDS_SERVO);
            printTaskStack("SD_Logging",   xSDLogTaskHandle,  STACK_WORDS_SD_LOG);
            printTaskStack("MJX_LED_Task", xMjxLedTaskHandle, STACK_WORDS_MJX_LED);

            // Monitor this diagnostic task itself (passing nullptr queries the calling task)
            UBaseType_t monFreeWords = uxTaskGetStackHighWaterMark(nullptr);
            ::Serial.printf("%-14s: %5lu / %5lu bytes free (%lu words)\n",
                            "Stack_Mon",
                            monFreeWords * sizeof(StackType_t),
                            STACK_WORDS_MONITOR * sizeof(StackType_t),
                            (uint32_t)monFreeWords);
            ::Serial.println("----------------------------------------------------------");
            ::Serial.printf("onReceiveRcChannels counter: %lu\n", g_crsfRxCount);
        }
    }
}

#endif // DEBUG_SERIAL
