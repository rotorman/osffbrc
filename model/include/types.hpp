/**
 * @file types.hpp
 * @brief Shared data structures passed between ISRs and FreeRTOS tasks via queues.
 */

#pragma once

#include <stdint.h>

/**
 * @brief Latest RC channel commands extracted from CRSF packets (in microseconds).
 */
typedef struct {
    uint16_t steering;  ///< Channel 1 pulse width [us] (typically 1000..2000, center 1500)
    uint16_t throttle;  ///< Channel 2 pulse width [us] (typically 1000..2000, center 1500)
} RcCommand_t;

/**
 * @brief Combined servo telemetry feedback and active RC command snapshot.
 */
typedef struct {
    int16_t  load;      ///< Internal motor PWM duty cycle: -1000 to +1000 (-100.0% to +100.0%)
    uint16_t current;   ///< Unsigned H-bridge motor current in 6.5 mA units
    uint16_t steering;  ///< Commanded steering pulse width [us]
    uint16_t throttle;  ///< Commanded throttle pulse width [us]
    uint8_t  fbValid;   ///< 1 = fresh servo feedback received, 0 = timeout/error (stale load/current)
} InfoPacket_t;

/**
 * @brief Single 1 kHz timestamped record queued for offline CSV logging to the SD card.
 */
typedef struct {
    uint32_t     timestampMs; ///< Teensy millis() timestamp at ADC sample instant
    uint16_t     adcRaw;      ///< Raw 12-bit ADC reading (0..4095) from load-cell amplifier
    InfoPacket_t servoInfo;   ///< Most recent servo feedback and RC command state
} LogRecord_t;
