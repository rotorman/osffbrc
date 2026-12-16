/***********************************************************************************
 * Copyright (C) Risto Kõiva
 *
 * Based on examples from:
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
*/

#pragma once

#include <Arduino.h>
#include <SimpleFOC.h>

namespace Config {

// Sensor & FOC Calibration
// Set RUN_FOC_CALIBRATION to true on a new hardware setup to detect values,
// then copy the printed values below and set RUN_FOC_CALIBRATION back to false.
constexpr bool      RUN_FOC_CALIBRATION   = false;
constexpr Direction SENSOR_DIRECTION      = Direction::CW;
constexpr float     ZERO_ELECTRIC_ANGLE   = 5.10f;

// Hardware Pins
constexpr int PWM_IN1_PIN   = 4;
constexpr int PWM_IN2_PIN   = 5;
constexpr int PWM_IN3_PIN   = 6;
constexpr int DRIVER_EN_PIN = 7;
constexpr int ENCODER_CS    = 10;
constexpr int VIN_SENSE_PIN = A3; // Samples supply voltage (divided with 11)

// Motor & Driver Constants
constexpr int   MOTOR_POLE_PAIRS   = 11;      // iFlight iMotor GM3506 (22 poles, 11 pole pairs)
constexpr float PWM_FREQUENCY_HZ   = 25000.0f;
constexpr float HOMING_VEL_LIMIT   = 6.3f;    // Gentle homing speed (rad/s)
constexpr uint32_t HOMING_TIME_MS  = 1000;    // Limit centering movement to 1 second

// Force Feedback Constants (in Volts — direct voltage torque mode)
constexpr float MAX_ANGLE_RAD      = 50.0f * (PI / 180.0f); // +/-50° = ~0.87 rad
constexpr float MAX_VOLTAGE        = 6.0f;    // ~1.1A on 5.6 Ohm GM3506
constexpr float WALL_STIFFNESS     = 45.0f;   // Volts per radian past limit
constexpr float WALL_DAMPING       = 0.40f;   // Volts per rad/s at the wall
constexpr float WHEEL_DAMPING      = 0.08f;   // Continuous viscous "weight" (Volts per rad/s)
constexpr float CENTER_SPRING      = 1.2f;    // Subtle return-to-center spring (Volts per rad)

// Soft stiction-overcoming boost near center (smoothly ramps to +/-0.25V within ~6 deg)
constexpr float CENTER_BOOST       = 0.25f;   // Volts to overcome static cogging near 0°
constexpr float CENTER_BOOST_GAIN  = 15.0f;   // Steepness around 0 rad

// Power / Battery Monitoring
// Voltage divider scaling: 3.3V ADC ref / 1023 counts (10-bit ADC) * 11 (Vin/11 divider)
constexpr float    VIN_SCALE           = (3.3f / 1023.0f) * 11.0f;
constexpr float    INITIAL_VIN_VOLTS   = 7.4f;  // Nominal 2S LiPo voltage
constexpr float    LOW_BATT_VOLTS      = 6.6f;  // 2S LiPo low-voltage warning threshold
constexpr uint32_t VIN_SAMPLE_MS       = 100;   // Sample & filter interval
constexpr uint32_t LOW_BATT_WARN_MS    = 2000;  // Serial warning interval

// CRSF Telemetry Config (Serial1 / Pin 0 RX1)
constexpr uint32_t CRSF_BAUD           = 1875000; // Tapping directly onto ExpressLRS module's TX pin
constexpr float    MAX_FFB_VOLTAGE     = 3.5f;    // Max steering force from car telemetry (Volts)
constexpr float    FFB_POLARITY        = 1.0f;    // Set to -1.0f to invert the force direction
constexpr uint32_t TELEM_TIMEOUT_MS    = 150;     // Timeout to zero out telemetry force, if signal loss > 150 ms

// S.BUS Trainer Output Config (Serial2 / Pin 8 TX2 -> MT12 AUX1 RX)
constexpr uint32_t SBUS_BAUD           = 100000;
constexpr uint32_t SBUS_INTERVAL_MS    = 7;       // ~143 Hz trainer update rate
constexpr float    STEER_POLARITY      = -1.0f;   // Remove negation to invert steering direction

} // namespace Config
