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
 * @file mjx_led.cpp
 * @brief Hardware-timer-driven pulse-train generator for MJX LED lighting modules.
 *
 * Protocol Waveform (repeated every 25 ms / 40 Hz):
 *  [5 ms or 6 ms HIGH] -> [1 ms LOW] -> [3 ms HIGH] -> [1 ms LOW] -> [3 ms HIGH] -> [LOW until next frame]
 *  Initial pulse width selects LED mode based on RC Channel 4 (< 1500 us -> 5 ms, >= 1500 us -> 6 ms).
 */

#include "mjx_led.hpp"
#include "config.hpp"
#include "ipc.hpp"

// Module-private PIT timer and ISR state variables
static IntervalTimer     s_pulseTimer;
static volatile uint8_t  s_pulseStep         = 0;
static volatile uint32_t s_currentFirstPulse = MJXLED_PULSE_FIRST_OPT1_US;

/**
 * @brief One-shot chained IntervalTimer ISR advancing through the 5-edge MJX LED pulse sequence.
 */
static void pulseTimerISR() {
    s_pulseTimer.end();

    switch (s_pulseStep) {
        case 0: // End of first pulse (5 ms or 6 ms) -> Start 1 ms LOW gap
            ::digitalWriteFast(PIN_MJXLED, arduino::LOW);
            s_pulseStep = 1;
            s_pulseTimer.begin(pulseTimerISR, MJXLED_PULSE_LOW_GAP_US);
            break;

        case 1: // End of 1 ms LOW -> Start 3 ms HIGH
            ::digitalWriteFast(PIN_MJXLED, arduino::HIGH);
            s_pulseStep = 2;
            s_pulseTimer.begin(pulseTimerISR, MJXLED_PULSE_HIGH_FIXED_US);
            break;

        case 2: // End of 3 ms HIGH -> Start 1 ms LOW gap
            ::digitalWriteFast(PIN_MJXLED, arduino::LOW);
            s_pulseStep = 3;
            s_pulseTimer.begin(pulseTimerISR, MJXLED_PULSE_LOW_GAP_US);
            break;

        case 3: // End of 1 ms LOW -> Start 3 ms HIGH
            ::digitalWriteFast(PIN_MJXLED, arduino::HIGH);
            s_pulseStep = 4;
            s_pulseTimer.begin(pulseTimerISR, MJXLED_PULSE_HIGH_FIXED_US);
            break;

        case 4: // End of 3 ms HIGH -> Hold LOW for remainder of 25 ms frame
        default:
            ::digitalWriteFast(PIN_MJXLED, arduino::LOW);
            break;
    }
}

void mjxLedInit() {
    ::pinMode(PIN_MJXLED, arduino::OUTPUT);
    ::digitalWriteFast(PIN_MJXLED, arduino::LOW);
}

void MjxLedControlTask(void *pvParameters) {
    (void)pvParameters;

    TickType_t xLastWakeTime = xTaskGetTickCount();

    while (true) {
        uint16_t rcLedControl = CRSF_FAILSAFE_LED;
        xQueuePeek(xRCtoLEDQueue, &rcLedControl, 0);

        s_currentFirstPulse = (rcLedControl < 1500)
                                  ? MJXLED_PULSE_FIRST_OPT1_US
                                  : MJXLED_PULSE_FIRST_OPT2_US;

        // Atomically initiate the rising edge and arm the first hardware timer stage
        noInterrupts();
        s_pulseStep = 0;
        ::digitalWriteFast(PIN_MJXLED, arduino::HIGH);
        s_pulseTimer.begin(pulseTimerISR, s_currentFirstPulse);
        interrupts();

        // Sleep until exact next 25 ms (40 Hz) boundary
        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(MJXLED_FRAME_PERIOD_MS));
    }
}
