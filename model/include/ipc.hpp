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
 * @file ipc.h
 * @brief Inter-Process Communication (IPC) declarations: FreeRTOS queues,
 *        task handles for stack monitoring, and shared volatile state flags.
 */

#pragma once

#include "config.hpp"
#include "queue.h"
#include "task.h"

// ============================================================================
// FreeRTOS Queues
// ============================================================================
extern QueueHandle_t xRCtoServoQueue;    ///< Length 1 (Overwrite): CRSF ISR -> ServoControlTask (RcCommand_t)
extern QueueHandle_t xSerialToLogQueue;  ///< Length 1 (Overwrite): ServoControlTask -> ADCSamplingTask (InfoPacket_t)
extern QueueHandle_t xADCtoCRSFQueue;    ///< Length 1 (Overwrite): ADCSamplingTask -> CRSF ISR (uint16_t)
extern QueueHandle_t xLogRecordQueue;    ///< Length 1024 (FIFO):    ADCSamplingTask -> SDLoggingTask (LogRecord_t)
extern QueueHandle_t xRCtoLEDQueue;      ///< Length 1 (Overwrite): CRSF ISR -> MjxLedControlTask (uint16_t)

// ============================================================================
// FreeRTOS Task Handles (used by StackMonitorTask when DEBUG_SERIAL == 1)
// ============================================================================
extern TaskHandle_t xADCTaskHandle;      ///< Handle for ADCSamplingTask (1 kHz)
extern TaskHandle_t xServoTaskHandle;    ///< Handle for ServoControlTask (500 Hz)
extern TaskHandle_t xSDLogTaskHandle;    ///< Handle for SDLoggingTask (background SDIO writer)
extern TaskHandle_t xMjxLedTaskHandle;   ///< Handle for MjxLedControlTask (40 Hz)


// ============================================================================
// Shared ISR / Task Synchronization Flags
// ============================================================================
extern volatile bool g_elrsArmed;        ///< True when ELRS CH5 > 1500 us and link is active (false on disarm/failsafe)
extern volatile bool g_sdLoggingActive;  ///< True while SD card is initialized and accepting log records
extern volatile bool g_telemetryDue;     ///< Set by CRSF RX callback every 2nd frame to trigger 500 Hz telemetry TX

#if DEBUG_SERIAL
extern volatile uint32_t g_crsfRxCount;  ///< Total valid CRSF RC frames received since boot
#endif

/**
 * @brief Creates all FreeRTOS queues and populates initial failsafe values.
 * @return true if all queues were allocated successfully, false on heap exhaustion.
 */
bool ipcInit();
