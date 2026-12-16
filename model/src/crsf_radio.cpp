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
 * @file crsf_radio.cpp
 * @brief ExpressLRS CRSF receiver parsing and 500 Hz Force Feedback telemetry transmission.
 *
 * Architecture Note:
 *  CRSF parsing and telemetry dispatch run inside a 4 kHz hardware IntervalTimer ISR (`crsfPollISR`)
 *  rather than a standard FreeRTOS task. This guarantees sub-250 us latency for incoming 1000 Hz
 *  RC packets and locks outgoing 0x24 Force telemetry frames to the ELRS 1:2 downlink slot without
 *  being delayed by half-duplex servo UART transactions.
 */

#include "crsf_radio.hpp"
#include "config.hpp"
#include "types.hpp"
#include "ipc.hpp"
#include "CRSFforArduino.hpp"

// Module-private CRSF library instance and 4 kHz hardware PIT timer
static CRSFforArduino *s_crsf = nullptr;
static IntervalTimer   s_crsfTimer;

// Extra DMA/IRQ ring buffer memory for Serial7 to prevent byte drops at 921,600 baud
static uint8_t s_serial7RxBuf[512];
static uint8_t s_serial7TxBuf[256];

/**
 * @brief Callback invoked automatically by `s_crsf->update()` whenever a valid RC channels frame arrives.
 * @note Executes inside `crsfPollISR` interrupt context; must remain fast and non-blocking.
 */
static void onReceiveRcChannels(serialReceiverLayer::rcChannels_t *rcChannels) {
#if DEBUG_SERIAL
    g_crsfRxCount++;
#endif

    // Apply failsafe defaults if the receiver reports link loss (automatically stops logging)
    RcCommand_t rcCmd = {CRSF_FAILSAFE_STEERING, CRSF_FAILSAFE_THROTTLE};
    uint16_t    ledCh = CRSF_FAILSAFE_LED;
    uint16_t    armCh = CRSF_FAILSAFE_ARM;

    if (!rcChannels->failsafe) {
        rcCmd.steering = s_crsf->rcToUs(s_crsf->getChannel(1));
        rcCmd.throttle = s_crsf->rcToUs(s_crsf->getChannel(2));
        ledCh          = s_crsf->rcToUs(s_crsf->getChannel(4));
        armCh          = s_crsf->rcToUs(s_crsf->getChannel(5));
    }

    // Update global ELRS arming state for SDLoggingTask
    g_elrsArmed = (armCh > CRSF_ARM_THRESHOLD_US);

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    // Publish latest RC command for ServoControlTask
    xQueueOverwriteFromISR(xRCtoServoQueue, &rcCmd, &xHigherPriorityTaskWoken);

    // Publish latest RC LED command immediately for MjxLedControlTask
    xQueueOverwriteFromISR(xRCtoLEDQueue, &ledCh, &xHigherPriorityTaskWoken);

    // Schedule custom CRSF 0x24 force telemetry on every 2nd RC packet (1000 Hz / 2 = 500 Hz)
    static uint8_t rxFrameDivider = 0;
    if (++rxFrameDivider >= CRSF_TELEM_DIVIDER) {
        rxFrameDivider = 0;
        g_telemetryDue = true;
    }

    // Request immediate FreeRTOS context switch if a higher-priority task was unblocked
    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

/**
 * @brief 4 kHz Hardware Timer ISR for draining Serial7 RX bytes and sending scheduled telemetry.
 */
static void crsfPollISR() {
    // Bound reads per ISR invocation to prevent ISR starvation on burst traffic
    uint8_t maxReads = 64;
    while (Serial7.available() > 0 && maxReads-- > 0) {
        s_crsf->update();
    }

    if (g_telemetryDue) {
        g_telemetryDue = false;
        int16_t forceTelemetryValue = 0;        

#if (CRSF_FORCE_TELEMETRY_SOURCE == TELEM_SOURCE_LOAD_CELL)
        // Peek latest 12-bit load-cell sample (0..4095) and center around 0 (-2047..+2048)
        uint16_t adcRaw = 2047;
        xQueuePeekFromISR(xADCtoCRSFQueue, &adcRaw);
        forceTelemetryValue = static_cast<int16_t>(adcRaw) - 2047;

#elif (CRSF_FORCE_TELEMETRY_SOURCE == TELEM_SOURCE_SERVO_CURRENT)
        // Peek latest servo telemetry packet and apply motor load direction to unsigned current
        InfoPacket_t latestServo = {0, 0, CRSF_FAILSAFE_STEERING, CRSF_FAILSAFE_THROTTLE, 0};
        xQueuePeekFromISR(xSerialToLogQueue, &latestServo);

        forceTelemetryValue = static_cast<int16_t>(latestServo.current);
        // Apply sign from Feetech/WaveShare load register to unsigned current reading:
        if (latestServo.load < 0) {
            forceTelemetryValue = -forceTelemetryValue;
        }
#endif

        // Send custom CRSF 0x24 force telemetry frame
        s_crsf->telemetryWriteForce(forceTelemetryValue);
    }
}

bool crsfRadioInit() {
    Serial7.addMemoryForRead(s_serial7RxBuf, sizeof(s_serial7RxBuf));
    Serial7.addMemoryForWrite(s_serial7TxBuf, sizeof(s_serial7TxBuf));

    s_crsf = new CRSFforArduino(&Serial7);
    if (s_crsf == nullptr) {
        DBG_PRINTLN("crsfRadioInit(): Failed to allocate CRSFforArduino instance!");
        return false;
    }

    DBG_PRINTF("crsfRadioInit(): Starting CRSFforArduino at [%lu ms]...\n", millis());
    if (!s_crsf->begin(CRSF_BAUDRATE)) {
        s_crsf->end();
        delete s_crsf;
        s_crsf = nullptr;
        DBG_PRINTLN("crsfRadioInit(): CRSF library initialization failed!");
        return false;
    }

    s_crsf->setRcChannelsCallback(onReceiveRcChannels);

    // Drain any partial/corrupted bytes buffered during boot before starting ISR
    while (Serial7.available() > 0) {
        Serial7.read();
    }

    // Start 4 kHz hardware PIT timer to service CRSF UART
    if (!s_crsfTimer.begin(crsfPollISR, CRSF_POLL_INTERVAL_US)) {
        DBG_PRINTLN("crsfRadioInit(): Failed to allocate hardware timer for CRSF!");
        return false;
    }

    // Keep PIT timer IRQ priority >= configMAX_SYSCALL_INTERRUPT_PRIORITY so FreeRTOS FromISR calls are safe
    s_crsfTimer.priority(CRSF_IRQ_PRIORITY);

    return true;
}
