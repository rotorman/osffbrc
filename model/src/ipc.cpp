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
 * @file ipc.cpp
 * @brief Instantiation and initialization of shared FreeRTOS queues, task handles, and status flags.
 */

#include "ipc.hpp"
#include "types.hpp"

// Queue handles
QueueHandle_t xRCtoServoQueue   = nullptr;
QueueHandle_t xSerialToLogQueue = nullptr;
QueueHandle_t xADCtoCRSFQueue   = nullptr;
QueueHandle_t xLogRecordQueue   = nullptr;
QueueHandle_t xRCtoLEDQueue     = nullptr;

// Task handles
TaskHandle_t xADCTaskHandle     = nullptr;
TaskHandle_t xServoTaskHandle   = nullptr;
TaskHandle_t xSDLogTaskHandle   = nullptr;
TaskHandle_t xMjxLedTaskHandle  = nullptr;

// Shared state flags
volatile bool g_elrsArmed       = false;
volatile bool g_sdLoggingActive = false;
volatile bool g_telemetryDue    = false;

#if DEBUG_SERIAL
volatile uint32_t g_crsfRxCount = 0;
#endif

bool ipcInit() {
    // Create single-element mailbox queues (updated via xQueueOverwrite) and the 1024-deep log FIFO
    xRCtoServoQueue   = xQueueCreate(1, sizeof(RcCommand_t));
    xSerialToLogQueue = xQueueCreate(1, sizeof(InfoPacket_t));
    xADCtoCRSFQueue   = xQueueCreate(1, sizeof(uint16_t));
    xLogRecordQueue   = xQueueCreate(LOG_QUEUE_LENGTH, sizeof(LogRecord_t));
    xRCtoLEDQueue     = xQueueCreate(1, sizeof(uint16_t));

    if (!xRCtoServoQueue || !xSerialToLogQueue || !xADCtoCRSFQueue || !xLogRecordQueue || !xRCtoLEDQueue) {
        return false;
    }

    // Seed mailbox queues with safe defaults so consumers never read uninitialized data before first packet
    RcCommand_t initRc = {CRSF_FAILSAFE_STEERING, CRSF_FAILSAFE_THROTTLE};
    xQueueOverwrite(xRCtoServoQueue, &initRc);

    InfoPacket_t initPacket = {0, 0, CRSF_FAILSAFE_STEERING, CRSF_FAILSAFE_THROTTLE, 0};
    xQueueOverwrite(xSerialToLogQueue, &initPacket);

    uint16_t initLed = CRSF_FAILSAFE_LED;
    xQueueOverwrite(xRCtoLEDQueue, &initLed);

    uint16_t initAdc = 2047; // Midpoint (0 N) of 12-bit bipolar force sensor
    xQueueOverwrite(xADCtoCRSFQueue, &initAdc);

    return true;
}
