/**
 * @file servo_control.hpp
 * @brief Deterministic 500 Hz half-duplex serial bus control and feedback polling
 *        for the WaveShare/Feetech STS/ST series serial protocol servo on Serial8.
 */

#pragma once

/**
 * @brief Initializes Serial8 UART parameters for the Feetech SMS/STS servo bus.
 */
void servoControlInit();

/**
 * @brief FreeRTOS task function: writes target steering position and polls load/current feedback at 500 Hz.
 * @param pvParameters Unused FreeRTOS task parameter.
 */
void ServoControlTask(void *pvParameters);
