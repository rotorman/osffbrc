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
 * @file config.hpp
 * @brief System-wide hardware pinouts, timing constants, FreeRTOS task parameters,
 *        and debug logging macros for the Teensy 4.1 Model-Side Force Feedback board.
 *
 * Hardware:
 *  - Target MCU: Teensy 4.1 @ 600 MHz
 *  - Servo: Feetech/WaveShare STS/ST series serial protocol servo (ID 1) on Serial8 (1 Mbps)
 *
 * ExpressLRS Channel Mapping & Telemetry Setup:
 *  - CH1: Steering (sent to Feetech/WaveShare STS/ST series serial protocol servo ID 1 at 500 Hz; remains active when disarmed)
 *  - CH2: Throttle (wired directly from ER8 PWM output to ESC; logged via CRSF)
 *  - CH4: MJX LED mode selector (< 1500 us = 5 ms pulse / Trigger 1, >= 1500 us = 6 ms pulse / Trigger 2)
 *  - CH5: Arm switch (> 1500 us = Armed -> starts SD CSV logging; <= 1500 us or failsafe = Disarmed -> flushes & closes CSV)
 *  - ELRS Lua Script: 1000 Hz packet rate (F1000 for SX128x, K1000 for LR1121) with 1:2 telemetry ratio (500 Hz)
 *    and 921,600 baud serial speed configured in the ELRS receiver WebUI.
 * 
 *  - Notes regarding ExpressLRS:
 *    * Default ELRS receiver serial baud is 420,000; change to 921,600 via ELRS WebUI Serial tab.
 *    * Only 2.4 GHz ELRS systems support 1000 Hz packet rates.
 *    * SX128x (use F1000 / FLRC) and LR1121 (use K1000 / FSK) cannot interoperate at 1000 Hz.
 *    * ESP82xx receivers are too slow for 500 Hz telemetry; use ESP32-based RX (e.g., RM ER6/8, ER3 Pro).
 */

#pragma once

#include <Arduino.h>
#include "arduino_freertos.h"

// ============================================================================
// Build & Diagnostics Configuration
// ============================================================================
// Default to 0 (clean field runs) unless overridden via -DDEBUG_SERIAL=1 in platformio.ini
#ifndef DEBUG_SERIAL
#define DEBUG_SERIAL 0
#endif

#if (DEBUG_SERIAL != 0) && (DEBUG_SERIAL != 1)
#error "Invalid DEBUG_SERIAL value! Use 0 (disabled) or 1 (enabled)."
#endif

#if DEBUG_SERIAL
  #define DBG_PRINT(...)    do { if (::Serial) ::Serial.print(__VA_ARGS__); } while (0)
  #define DBG_PRINTLN(...)  do { if (::Serial) ::Serial.println(__VA_ARGS__); } while (0)
  #define DBG_PRINTF(...)   do { if (::Serial) ::Serial.printf(__VA_ARGS__); } while (0)
#else
  #define DBG_PRINT(...)    ((void)0)
  #define DBG_PRINTLN(...)  ((void)0)
  #define DBG_PRINTF(...)   ((void)0)
#endif

// Suppress SdFat warning regarding Arduino FS.h File type conflict
#ifndef DISABLE_FS_H_WARNING
#define DISABLE_FS_H_WARNING
#endif

// Verify FreeRTOS stack overflow detection is active in FreeRTOSConfig.h
#if (configCHECK_FOR_STACK_OVERFLOW == 0)
#warning "configCHECK_FOR_STACK_OVERFLOW is disabled in FreeRTOSConfig.h!"
#endif

// ============================================================================
// Hardware Pin Assignments (Teensy 4.1)
// ============================================================================
constexpr uint8_t PIN_FORCE_SENSOR_ADC = A0;  ///< Pin 14: [0..+3.3V] analog signal (idle +1.65V), Daysensor DYZ-100 +/-100N + INA333 (G=500)
constexpr uint8_t PIN_MJXLED           = 23;  ///< Pin 23: MJX LED control signal output (optional)
// Serial7 (CRSF RX): Pin 28 (RX7 -> ELRS TX), Pin 29 (TX7 -> ELRS RX)
// Serial8 (Servo):   Pin 34 (RX8 -> Servo TX), Pin 35 (TX8 -> Servo RX)
// Pin 13 (LED_BUILTIN): OFF = Normal operation & SD logging active; ON = Error state

// ============================================================================
// CRSF & ExpressLRS Radio Configuration
// ============================================================================
constexpr uint32_t CRSF_BAUDRATE          = 921600UL; ///< Must match ELRS RX WebUI setting (default is 416666/420000)
constexpr uint16_t CRSF_FAILSAFE_STEERING = 1500;     ///< Center steering pulse width [us]
constexpr uint16_t CRSF_FAILSAFE_THROTTLE = 1500;     ///< Neutral throttle pulse width [us]
constexpr uint16_t CRSF_FAILSAFE_LED      = 1000;     ///< Default LED off/mode-1 pulse width [us]
constexpr uint16_t CRSF_FAILSAFE_ARM      = 1000;     ///< Disarmed pulse width [us] on failsafe
constexpr uint16_t CRSF_ARM_THRESHOLD_US  = 1500;     ///< CH5 > 1500 us = Armed, <= 1500 us = Disarmed
constexpr uint8_t  CRSF_TELEM_DIVIDER     = 2;        ///< 1000 Hz RC / 2 = 500 Hz telemetry (matches ELRS 1:2 ratio)

// ============================================================================
// Force Telemetry Source Selection (CRSF Frame 0x24)
// ============================================================================
#define TELEM_SOURCE_LOAD_CELL     1  // External analog force sensor on A0 (-2047 .. +2048)
#define TELEM_SOURCE_SERVO_CURRENT 2  // Signed WaveShare/Feetech STS/ST series serial protocol servo motor current (in 6.5 mA units)

// Default to load cell unless overridden via build_flags in platformio.ini
#ifndef CRSF_FORCE_TELEMETRY_SOURCE
#define CRSF_FORCE_TELEMETRY_SOURCE TELEM_SOURCE_LOAD_CELL
#endif

#if (CRSF_FORCE_TELEMETRY_SOURCE == TELEM_SOURCE_LOAD_CELL)
  #define CRSF_FORCE_TELEMETRY_SOURCE_NAME "Load Cell (ADC A0)"
#elif (CRSF_FORCE_TELEMETRY_SOURCE == TELEM_SOURCE_SERVO_CURRENT)
  #define CRSF_FORCE_TELEMETRY_SOURCE_NAME "Serial Servo Motor Current"
#else
  #error "Invalid CRSF_FORCE_TELEMETRY_SOURCE! Use 1 (TELEM_SOURCE_LOAD_CELL) or 2 (TELEM_SOURCE_SERVO_CURRENT)."
#endif

// ============================================================================
// Serial Servo Configuration (WaveShare / Feetech STS/ST series serial protocol servo)
// ============================================================================
constexpr uint8_t  SERVO_ID               = 1;        ///< Bus ID of the steering servo
constexpr uint32_t SERVO_BAUDRATE         = 1000000UL;///< 1 Mbps half-duplex UART
constexpr uint32_t SERVO_UART_TIMEOUT_MS  = 2;        ///< Max wait for servo feedback response [ms]
constexpr int16_t  SERVO_CENTER_OFFSET    = 547;      ///< Converts CRSF center (1500 us) to serial protocol servo center (2047 steps)

// ============================================================================
// Loop Rates & Hardware Timer Intervals
// ============================================================================
constexpr uint32_t LOG_INTERVAL_USEC      = 1000;                          ///< 1 kHz ADC sampling & SD logging interval [us]
constexpr uint32_t SAMPLES_PER_SECOND     = 1000000UL / LOG_INTERVAL_USEC; ///< 1000 samples/sec
constexpr uint32_t SERVO_LOOP_PERIOD_MS   = 2;                             ///< 500 Hz servo control & feedback loop [ms]
constexpr uint32_t CRSF_POLL_INTERVAL_US  = 250;                           ///< 4 kHz PIT timer poll for 1000 Hz CRSF UART [us]
constexpr uint8_t  CRSF_IRQ_PRIORITY      = 64;                            ///< >= configMAX_SYSCALL_INTERRUPT_PRIORITY for safe FromISR calls

// ============================================================================
// SD Card & Ring Buffer Configuration
// ============================================================================
#define SD_CONFIG SdioConfig(FIFO_SDIO)

// RingBuf space for ~1 second of ~48-byte CSV lines rounded up to 512-byte SD sectors
constexpr size_t   RING_BUF_SECTORS       = ((48 * SAMPLES_PER_SECOND) + 511) / 512;

// Pre-allocate 10 minutes per file (~24 MB at 40 bytes/sample * 1000 Hz) to avoid FAT cluster allocation stalls
constexpr uint64_t LOG_FILE_SIZE          = 40ULL * SAMPLES_PER_SECOND * 600ULL;
constexpr char     LOG_FILE_PREFIX[]      = "ffb_";
constexpr char     LOG_FILE_EXT[]         = ".csv";
constexpr uint16_t MAX_LOG_FILES          = 10000;    // ffb_0000.csv .. ffb_9999.csv

// ============================================================================
// MJX LED Protocol Timing
// ============================================================================
constexpr uint32_t MJXLED_PULSE_FIRST_OPT1_US = 5000; // Mode 1 initial high pulse: 5 ms
constexpr uint32_t MJXLED_PULSE_FIRST_OPT2_US = 6000; // Mode 2 initial high pulse: 6 ms
constexpr uint32_t MJXLED_PULSE_LOW_GAP_US    = 1000; // Inter-pulse low gap: 1 ms
constexpr uint32_t MJXLED_PULSE_HIGH_FIXED_US = 3000; // Fixed subsequent high pulse: 3 ms
constexpr uint32_t MJXLED_FRAME_PERIOD_MS     = 25;   // 40 Hz frame repetition period [ms]

// ============================================================================
// FreeRTOS Queue Lengths, Stack Sizes (in 32-bit words), and Task Priorities
// ============================================================================
constexpr UBaseType_t LOG_QUEUE_LENGTH        = 1024; // Absorbs ~1 second of samples during SD file rollovers

constexpr uint32_t STACK_WORDS_ADC            = 512;
constexpr uint32_t STACK_WORDS_SERVO          = 1024;
constexpr uint32_t STACK_WORDS_MJX_LED        = 512;
constexpr uint32_t STACK_WORDS_SD_LOG         = 2048;
constexpr uint32_t STACK_WORDS_MONITOR        = 512;

constexpr UBaseType_t PRIO_ADC_TASK           = 5;    // Highest task priority: deterministic 1 kHz sampling
constexpr UBaseType_t PRIO_SERVO_TASK         = 4;    // Deterministic 500 Hz UART servo control
constexpr UBaseType_t PRIO_MJX_LED_TASK       = 3;    // 40 Hz LED frame trigger
constexpr UBaseType_t PRIO_SD_LOG_TASK        = 2;    // Background SDIO block writes
constexpr UBaseType_t PRIO_MONITOR_TASK       = 1;    // Lowest priority: USB serial stack diagnostics
