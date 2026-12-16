/***********************************************************************************
 * Copyright (C) Risto Kõiva
 *
 * Based on examples from:
 * - https://github.com/tsandmann/freertos-teensy/blob/master/example/sdfat/
 * - https://github.com/greiman/SdFat/blob/master/examples/TeensySdioLogger/
 * - https://github.com/ftservo/FTServo_Arduino/blob/main/examples/SMS_STS/FeedBack/
 * - https://github.com/ftservo/FTServo_Arduino/blob/main/examples/SMS_STS/WritePos/
 * - https://github.com/ZZ-Cat/CRSFforArduino/blob/Main-Trunk/examples/platformio/
 * - https://github.com/ZZ-Cat/CRSFforArduino/blob/Main-Trunk/examples/telemetry/
 * - https://docs.simplefoc.com/example_from_scratch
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
 * @file main.cpp
 * @brief Application entry point for the Teensy 4.1 model-side intermediary board to sample
 *        force data and log onto (micro) SD cardfor offline analysis, controlled via
 *        ExpressLRS arming (Channel 5).
 * 
 * System Overview:
 *  1. Initializes status LED, USB Serial (if DEBUG_SERIAL == 1), ADC, MJX LED GPIO, and Servo UART.
 *  2. Creates FreeRTOS IPC queues and seeds them with failsafe defaults.
 *  3. Starts the CRSF/ELRS receiver interface and 4 kHz PIT polling ISR.
 *  4. Spawns deterministic FreeRTOS tasks across 5 priority tiers:
 *       - Priority 5: ADCSamplingTask   (1 kHz load-cell sampling)
 *       - Priority 4: ServoControlTask  (500 Hz Feetech/Waveshare STS/ST series serial protocol servo control & feedback)
 *       - Priority 3: MjxLedControlTask (40 Hz MJX LED pulse-train trigger)
 *       - Priority 2: SDLoggingTask     (Background SDIO CSV RingBuf writer)
 *       - Priority 1: StackMonitorTask  (Optional 0.2 Hz bench diagnostics)
 *  5. Hands control over to the FreeRTOS scheduler.
 * 
 * SD Card Logging Control (ELRS Channel 5 / AUX1):
 *  - Disarmed (CH5 <= 1500 us or RX failsafe):
 *      * SD card remains mounted in idle standby; no file is open or written.
 *      * Steering servo (CH1), throttle ESC (CH2), MJX LEDs (CH4), and 500 Hz CRSF
 *        force telemetry remain fully operational for bench checks and driving.
 *  - Armed (CH5 > 1500 us):
 *      * Automatically opens and pre-allocates the next sequential CSV file (`ffb_0000.csv` .. `ffb_9999.csv`)
 *        and logs synchronized ADC, servo, and RC data at 1 kHz.
 *      * If an armed session exceeds 10 minutes (~24 MB), seamlessly rolls over to the next file.
 *  - Disarming Transition (CH5 drops <= 1500 us or link lost):
 *      * Drains remaining queued samples, flushes the RingBuf, truncates the pre-allocated
 *        file to its exact byte size, and closes it safely so power can be removed without
 *        filesystem corruption. Each arm/disarm cycle produces one self-contained CSV file.
 *
 *  Built-in LED (Pin 13) Status:
 *  - OFF: Normal operation (SD card healthy — either in disarmed standby or actively logging)
 *  - ON:  Error state (boot/queue/CRSF init failure, SD card missing/full, or write error)
 */

#include "config.hpp"
#include "ipc.hpp"
#include "adc_sensor.hpp"
#include "servo_control.hpp"
#include "mjx_led.hpp"
#include "sd_logger.hpp"
#include "crsf_radio.hpp"
#include "diagnostics.hpp"

/**
 * @brief Halts startup and illuminates the built-in LED on fatal initialization errors.
 */
[[noreturn]] static void fatalBootError(const char *msg) {
    ::digitalWriteFast(arduino::LED_BUILTIN, arduino::HIGH);
    DBG_PRINTLN(msg);
    while (true) {
        delay(10);
    }
}

FLASHMEM __attribute__((noinline)) void setup() {
#if DEBUG_SERIAL
    ::Serial.begin(921600);
#endif

    // Configure status LED (OFF = normal operation, ON = error)
    ::pinMode(arduino::LED_BUILTIN, arduino::OUTPUT);
    ::digitalWriteFast(arduino::LED_BUILTIN, arduino::LOW);

    delay(100);
    DBG_PRINTF("Core Clock: %lu MHz | Build: %s %s\n",
               F_CPU_ACTUAL / 1000000UL, __DATE__, __TIME__);
    DBG_PRINTF("CRSF Force Telemetry Source: %s\n",
               CRSF_FORCE_TELEMETRY_SOURCE_NAME);

    // Initialize peripheral hardware modules
    adcSensorInit();
    mjxLedInit();
    servoControlInit();

    // Create FreeRTOS queues and seed failsafe values
    if (!ipcInit()) {
        fatalBootError("setup(): Queue creation failed!");
    }

    // Initialize CRSF receiver and start 4 kHz hardware polling timer
    if (!crsfRadioInit()) {
        fatalBootError("setup(): CRSF radio initialization failed!");
    }

    // Create FreeRTOS application tasks
    if (::xTaskCreate(ADCSamplingTask, "ADC_1kHz", STACK_WORDS_ADC, nullptr, PRIO_ADC_TASK, &xADCTaskHandle) != pdPASS) {
        fatalBootError("setup(): ADC sampling task creation failed!");
    }
    if (::xTaskCreate(ServoControlTask, "Servo_500Hz", STACK_WORDS_SERVO, nullptr, PRIO_SERVO_TASK, &xServoTaskHandle) != pdPASS) {
        fatalBootError("setup(): Servo task creation failed!");
    }
    if (::xTaskCreate(MjxLedControlTask, "MJX_LED_Task", STACK_WORDS_MJX_LED, nullptr, PRIO_MJX_LED_TASK, &xMjxLedTaskHandle) != pdPASS) {
        fatalBootError("setup(): MJX LED task creation failed!");
    }
    if (::xTaskCreate(SDLoggingTask, "SD_Logging", STACK_WORDS_SD_LOG, nullptr, PRIO_SD_LOG_TASK, &xSDLogTaskHandle) != pdPASS) {
        fatalBootError("setup(): Logging task creation failed!");
    }

#if DEBUG_SERIAL
    if (::xTaskCreate(StackMonitorTask, "Stack_Mon", STACK_WORDS_MONITOR, nullptr, PRIO_MONITOR_TASK, nullptr) != pdPASS) {
        fatalBootError("setup(): Stack monitor task creation failed!");
    }
#endif

    DBG_PRINTLN("setup(): starting scheduler...");
#if DEBUG_SERIAL
    ::Serial.flush();
#endif

    ::vTaskStartScheduler();
}

void loop() {
    // Unused: execution is managed entirely by FreeRTOS tasks and hardware ISRs
}
