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
   Force feedback code for the radio side.

   Tested with SimpleFOC Mini v2.3 board, attached to Teensy 4.0.
   iFlight iMotor GM3506 with iFlight AS5048A SPI encoder.
   RadioMaster MT12 with EdgeTX v2.12.6 and
   internal ExpressLRS RF module (V4.1.0) at 1.87Mbaud.
   
   - Centers the wheel on startup.
   - Provides continuous viscous weight and subtle return-to-center spring.
   - Enforces firm virtual walls.
   - Monitors supply voltage (Vin/11).
   - Parses incoming custom CRSF 0x24 Force frame and drives the steering wheel
     torque with this data. Expects -2048 to +2047 force range with 0 for idle.
     See: https://github.com/rotorman/CRSFforArduino/

   Teensy 4.0 I/O connectivity:
	* (optional) Micro-USB -> PC for serial debug
	* Pin  0 in  (RX1)  - CRSF stream input (tap to TX line from ELRS RF module)
	* Pin  4 out (PWM1) - SimpleFOC Mini v2.3 IN1
	* Pin  5 out (PWM2) - SimpleFOC Mini v2.3 IN2
	* Pin  6 out (PWM3) - SimpleFOC Mini v2.3 IN3
	* Pin  7 out (EN)   - SimpleFOC Mini v2.3 enable pin
	* Pin  8 out (TX2)  - inverted S.BUS trainer signal (connect to MT12 AUX1 RX)
	* Pin 10 out (CS)   - AS5048A encoder CS
	* Pin 11 out (MOSI) - AS5048A encoder MOSI
	* Pin 12 in  (MISO) - AS5048A encoder MISO
	* Pin 13 out (SCK)  - AS5048A encoder SCLK
	* Pin 17 in  (A3)   - SimpleFOC Mini v2.3 Vin/11 (analog)

  If flashing this on a new hw setup, be sure to comment out the two calibration values
  on first run, marked below with "FIRST RUN TODO".

  Steps to setup steering from AS5048A encoder under EdgeTX:
  1) SYSTEM -> HARWARE -> AUX1 -> SBUS Trn Inv.
  2) MODEL -> SETUP -> Trainer mode -> Master/Serial
  3) MODEL -> INPUTS -> ST -> Edit -> Source -> TR1

  For tuning some of the motor control parameters, you can use a
  USB Serial Commander Interface (921600 baud, Line Ending: Newline '\n'):
  Note: Your serial terminal MUST append a newline ('\n') to every command,
  otherwise Commander will buffer characters without executing them.

  Available commands (send the letter alone to read the current value):
     * ?          - List all registered Commander commands
     * M<subcmd>  - SimpleFOC full motor config & monitoring
                    Examples:
                      MC      -> toggle motor monitoring output
                      MD0     -> disable motor output (MD1 to re-enable)
                      MLU4.5  -> set motor voltage limit to 4.5 V
     * D<val>     - Set WHEEL_DAMPING   [V/(rad/s)]  (e.g., D0.08)
     * S<val>     - Set CENTER_SPRING   [V/rad]      (e.g., S1.2)
     * W<val>     - Set WALL_STIFFNESS  [V/rad]      (e.g., W45.0)
     * C          - Run live FOC sensor calibration & re-center wheel
*/

#include <Arduino.h>
#include "config.hpp"
#include "power.hpp"
#include "crsf_telem.hpp"
#include "sbus_out.hpp"
#include "ffb_engine.hpp"
#include "motor_ctrl.hpp"

void setup() {
  Serial.begin(921600);
  CrsfTelem::init();
  SbusOut::init();

  Power::init();
  Serial.print(F("Initial Vin: "));
  Serial.print(Power::getSupplyVoltage(), 2);
  Serial.println(F(" V"));

  if (!MotorCtrl::init(Power::getSupplyVoltage())) {
    // Halt here if driver, motor, or FOC init failed
    while (true) {
      delay(100);
    }
  }
}

void loop() {
  MotorCtrl::runFOC();

  // Poll incoming CRSF telemetry
  CrsfTelem::poll();

  // Periodically sample and low-pass filter Vin
  if (Power::update()) {
    MotorCtrl::updateSupplyVoltage(Power::getSupplyVoltage());
  }

  if (Power::isLowBattery()) {
    // Stop force feedback if battery is low, to keep more important parts still running
    MotorCtrl::setTargetVoltage(0.0f);

    static elapsedMillis status_timer;
    if (status_timer >= Config::LOW_BATT_WARN_MS) {
      status_timer = 0;
      Serial.print(F("Vin: "));
      Serial.print(Power::getSupplyVoltage(), 2);
      Serial.println(F(" V [LOW BATTERY - MOTOR DISABLED]"));
    }
  } else {
    float target_v = FfbEngine::computeTargetVoltage(
      MotorCtrl::getShaftAngle(),
      MotorCtrl::getShaftVelocity(),
      CrsfTelem::getForceVoltage()
    );
    MotorCtrl::setTargetVoltage(target_v);
  }

  // Transmit steering angle to radio trainer port via S.BUS
  SbusOut::update(MotorCtrl::getShaftAngle());

  MotorCtrl::serviceDiagnostics();
}
