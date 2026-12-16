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
 * @file servo_control.cpp
 * @brief Half-duplex UART control and telemetry feedback for the Feetech/WaveShare STS/ST series serial protocol servo.
 */

#include "servo_control.hpp"
#include "config.hpp"
#include "types.hpp"
#include "ipc.hpp"
#include <SCServo.h>

// Contiguous SRAM span from Present Load (addr 60) through Present Current (addr 70) = 11 bytes
constexpr uint8_t SERVO_FB_START_ADDR = SMS_STS_PRESENT_LOAD_L;
constexpr uint8_t SERVO_FB_BYTE_COUNT = (SMS_STS_PRESENT_CURRENT_H - SMS_STS_PRESENT_LOAD_L) + 1; // 11 bytes
// Feetech/WaveShare SMS_STS EEPROM Register 8: Response Status Level
// 1 = Reply to all commands (default), 0 = Reply only to PING and READ
constexpr uint8_t SMS_STS_RESPONSE_STATUS_LEVEL = 8;

// Module-private Feetech SMS/STS protocol driver instance
static SMS_STS s_smsSts;

void servoControlInit() {
    Serial8.begin(SERVO_BAUDRATE);
    Serial8.setTimeout(SERVO_UART_TIMEOUT_MS);
    s_smsSts.pSerial   = &Serial8;
    s_smsSts.IOTimeOut = SERVO_UART_TIMEOUT_MS;
}

/**
 * @brief Ensures the servo's EEPROM Response Status Level (addr 8) is set to 0
 *        so WritePosEx() does not transmit a 6-byte status reply on every cycle.
 * @note Reads the current value first so EEPROM is only written once, preventing flash wear.
 */
static void ensureSilentWriteMode() {
    int currentLevel = s_smsSts.readByte(SERVO_ID, SMS_STS_RESPONSE_STATUS_LEVEL);

    if (currentLevel == 1) {
        DBG_PRINTLN("Servo EEPROM addr 8 is 1 -> setting to 0 (silent WritePosEx)...");
        s_smsSts.unLockEprom(SERVO_ID);
        s_smsSts.writeByte(SERVO_ID, SMS_STS_RESPONSE_STATUS_LEVEL, 0);
        vTaskDelay(pdMS_TO_TICKS(10)); // Allow non-volatile EEPROM write cycle to complete
        s_smsSts.LockEprom(SERVO_ID);
    } else if (currentLevel == 0) {
        DBG_PRINTLN("Servo EEPROM addr 8 already 0 (silent WritePosEx active).");
    } else {
        DBG_PRINTF("Warning: Could not read servo EEPROM addr 8 (err=%d).\n", s_smsSts.getLastError());
    }
}

void ServoControlTask(void *pvParameters) {
    (void)pvParameters;

    // Allow serial protocol servo internal MCU to finish power-on reset before enabling torque
    vTaskDelay(pdMS_TO_TICKS(50));

    // One-time check: disable status reply packets on WritePosEx (saves ~150-250 us/cycle)
    ensureSilentWriteMode();

    s_smsSts.EnableTorque(SERVO_ID, 1);

    TickType_t   xLastWakeTime = xTaskGetTickCount();
    RcCommand_t  rcCmd         = {CRSF_FAILSAFE_STEERING, CRSF_FAILSAFE_THROTTLE};
    InfoPacket_t dataToSend    = {0, 0, CRSF_FAILSAFE_STEERING, CRSF_FAILSAFE_THROTTLE, 0};
    uint8_t      fbBuf[SERVO_FB_BYTE_COUNT];

    DBG_PRINTF("ServoControlTask Starting: [%lu ms] ...\n", millis());

    while (true) {
        // Read latest RC command without blocking (retains failsafe until first valid packet)
        xQueuePeek(xRCtoServoQueue, &rcCmd, 0);

        // Convert CRSF pulse width [us] to serial protocol servo position steps:
        // CRSF center (1500 us) + offset (547) = serial protocol servo center (2047 steps).
        // WaveShare ST3020 90-degree travel maps cleanly to +/- 512 steps around center.
        int16_t targetPos = static_cast<int16_t>(rcCmd.steering + SERVO_CENTER_OFFSET);
        s_smsSts.WritePosEx(SERVO_ID, targetPos, 0, 0);

        // Single targeted bus read covering Load (0x3C..0x3D) through Current (0x45..0x46)
        int bytesRead = s_smsSts.Read(SERVO_ID, SERVO_FB_START_ADDR, fbBuf, sizeof(fbBuf));
        if (bytesRead == sizeof(fbBuf) && !s_smsSts.getLastError()) {
            // Decode Load (bytes 0..1): sign is Bit 10 (1 << 10), range -1000..+1000 (0.1% PWM)
            uint16_t rawLoad = (static_cast<uint16_t>(fbBuf[1]) << 8) | fbBuf[0];
            int16_t  load    = static_cast<int16_t>(rawLoad & ~(1U << 10));
            if (rawLoad & (1U << 10)) {
                load = -load;
            }

            // Decode Current (bytes 9..10): sign is Bit 15 (1 << 15), magnitude in 6.5 mA units
            constexpr size_t CUR_OFFSET = SMS_STS_PRESENT_CURRENT_L - SERVO_FB_START_ADDR; // Index 9
            uint16_t rawCurrent = (static_cast<uint16_t>(fbBuf[CUR_OFFSET + 1]) << 8) | fbBuf[CUR_OFFSET];
            uint16_t currentMag = rawCurrent & ~(1U << 15);

            dataToSend.load    = load;
            dataToSend.current = currentMag;
            dataToSend.fbValid = 1;
        } else {
            // Retain previous load/current values on timeout to prevent zero-spikes in live telemetry,
            // while flagging fbValid = 0 so offline CSV analysis can filter stale samples
            dataToSend.fbValid = 0;
        }

        dataToSend.steering = rcCmd.steering;
        dataToSend.throttle = rcCmd.throttle;

        // Publish updated state to ADCSamplingTask
        xQueueOverwrite(xSerialToLogQueue, &dataToSend);

        vTaskDelayUntil(&xLastWakeTime, pdMS_TO_TICKS(SERVO_LOOP_PERIOD_MS));
    }
}
