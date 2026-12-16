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
*/

#include "motor_ctrl.hpp"
#include "config.hpp"
#include "ffb_engine.hpp"
#include <SimpleFOC.h>

namespace {

// Motor & driver
// Explicitly not specifying further arguments (such as 2.8f line-to-line resistance
// and 135 KV) to keep control value unit in Volts
BLDCMotor motor = BLDCMotor(Config::MOTOR_POLE_PAIRS);

// Note that all 3 PWM outputs (IN1 to IN3) need to be on same FlexPWM on Teensy 4
// https://simplefoc.com
BLDCDriver3PWM driver = BLDCDriver3PWM(
  Config::PWM_IN1_PIN,
  Config::PWM_IN2_PIN,
  Config::PWM_IN3_PIN,
  Config::DRIVER_EN_PIN
);

// AS5048A Magnetic Encoder on SPI (CS = Pin 10)
MagneticSensorSPI sensor = MagneticSensorSPI(AS5048_SPI, Config::ENCODER_CS);

Commander command = Commander(Serial);

void centerWheel() {
  motor.controller     = MotionControlType::angle;
  motor.velocity_limit = Config::HOMING_VEL_LIMIT;

  unsigned long start_time = millis();
  while (millis() - start_time < Config::HOMING_TIME_MS) {
    motor.loopFOC();
    motor.move(0.0f);
  }

  // Switch back to torque mode for force feedback
  motor.controller = MotionControlType::torque;
  motor.target     = 0;
}

bool runCalibration() {
  Serial.println(F("\nRunning FOC sensor calibration... Keep hands off the wheel!"));

  // Clear existing calibration so initFOC() performs a fresh sensor alignment
  motor.sensor_direction    = Direction::UNKNOWN;
  motor.zero_electric_angle = NOT_SET;

  if (!motor.initFOC()) {
    Serial.println(F("FOC calibration failed!"));
    return false;
  }

  const char* dir_str = (motor.sensor_direction == Direction::CW)  ? "Direction::CW"
                      : (motor.sensor_direction == Direction::CCW) ? "Direction::CCW"
                                                                   : "Direction::UNKNOWN";

  Serial.println(F("\n=== FOC Calibration Result (copy to include/config.hpp) ==="));
  Serial.println(F("constexpr bool      RUN_FOC_CALIBRATION = false;"));
  Serial.print(F("constexpr Direction SENSOR_DIRECTION    = "));
  Serial.print(dir_str);
  Serial.println(F(";"));
  Serial.print(F("constexpr float     ZERO_ELECTRIC_ANGLE = "));
  Serial.print(motor.zero_electric_angle, 4);
  Serial.println(F("f;"));
  Serial.println(F("===========================================================\n"));

  return true;
}

void printHelp() {
  Serial.println(F("\n=== Radio FFB Serial Commander (921600 baud, EOL: LF '\\n') ==="));
  Serial.println(F("Send a command letter alone (e.g. 'D') to read its current value:"));
  Serial.println(F("  H         - Print this help cheat sheet"));
  Serial.println(F("  ?         - List all registered SimpleFOC commands"));
  Serial.println(F("  C         - Run live FOC sensor calibration & re-center wheel"));
  Serial.println(F("  M<subcmd> - SimpleFOC motor config & monitoring"));
  Serial.println(F("              MC     -> toggle motor monitoring output"));
  Serial.println(F("              MD0    -> disable motor output (MD1 to re-enable)"));
  Serial.println(F("              MLU4.5 -> set motor voltage limit to 4.5 V"));
  Serial.print(F("  D<val>    - Wheel damping  [V/(rad/s)] (current: "));
  Serial.print(FfbEngine::params().wheel_damping, 3);
  Serial.println(F(")"));
  Serial.print(F("  S<val>    - Center spring  [V/rad]     (current: "));
  Serial.print(FfbEngine::params().center_spring, 3);
  Serial.println(F(")"));
  Serial.print(F("  W<val>    - Wall stiffness [V/rad]     (current: "));
  Serial.print(FfbEngine::params().wall_stiffness, 2);
  Serial.println(F(")"));
  Serial.println(F("===============================================================\n"));
}

void doMotor(char* cmd)   { command.motor(&motor, cmd); }
void doDamping(char* cmd) { command.scalar(&FfbEngine::params().wheel_damping, cmd); }
void doSpring(char* cmd)  { command.scalar(&FfbEngine::params().center_spring, cmd); }
void doWall(char* cmd)    { command.scalar(&FfbEngine::params().wall_stiffness, cmd); }
void doHelp(char* cmd)    { (void)cmd; printHelp(); }

void doCalibrate(char* cmd) {
  (void)cmd;
  motor.move(0.0f);
  if (runCalibration()) {
    centerWheel();
    Serial.println(F("Live calibration complete. Resuming force feedback."));
  }
}

} // namespace

namespace MotorCtrl {

bool init(float initial_supply_voltage) {
  SimpleFOCDebug::enable(&Serial);

  // Initialize AS5048A SPI sensor
  sensor.init();
  motor.linkSensor(&sensor);

  // Driver init
  driver.voltage_power_supply = initial_supply_voltage;
  driver.voltage_limit        = initial_supply_voltage;
  driver.pwm_frequency        = Config::PWM_FREQUENCY_HZ;
  // Only when using current sensing with Teensy 4, would need to limit to 20 kHz:
  // https://simplefoc.com
  if (!driver.init()) {
    Serial.println(F("Driver init failed!"));
    return false;
  }
  motor.linkDriver(&driver);

  // Motor config & init
  motor.torque_controller = TorqueControlType::voltage;
  motor.controller        = MotionControlType::torque;
  motor.voltage_limit     = Config::MAX_VOLTAGE;
  motor.LPF_velocity.Tf   = 0.01f; // Smoothen velocity reading for better damping

  // Monitoring
  motor.useMonitoring(Serial);
  motor.monitor_downsample = 5000;
  motor.monitor_variables  = 0;

  if (!motor.init()) {
    Serial.println(F("Motor init failed!"));
    return false;
  }

  // Calibration & FOC startup
  if (Config::RUN_FOC_CALIBRATION) {
    if (!runCalibration()) {
      return false;
    }
  } else {
    motor.sensor_direction    = Config::SENSOR_DIRECTION;
    motor.zero_electric_angle = Config::ZERO_ELECTRIC_ANGLE;
    if (!motor.initFOC()) {
      Serial.println(F("FOC init failed!"));
      return false;
    }
  }

  // Center the steering wheel
  centerWheel();

  // Register Commander serial commands
  command.add('M', doMotor,     "Motor");
  command.add('D', doDamping,   "Wheel damping (V/(rad/s))");
  command.add('S', doSpring,    "Center spring (V/rad)");
  command.add('W', doWall,      "Wall stiffness (V/rad)");
  command.add('C', doCalibrate, "Run FOC sensor calibration");
  command.add('H', doHelp,      "Help cheat sheet");

  Serial.println(F("Motor ready! Send 'H' for serial command help."));
  return true;
}

void updateSupplyVoltage(float supply_voltage) {
  driver.voltage_power_supply = supply_voltage;
  driver.voltage_limit        = supply_voltage;
}

void runFOC() {
  motor.loopFOC();
}

void setTargetVoltage(float voltage) {
  motor.move(voltage);
}

void serviceDiagnostics() {
  motor.monitor();
  command.run();
}

float getShaftAngle() {
  return motor.shaft_angle;
}

float getShaftVelocity() {
  return motor.shaft_velocity;
}

} // namespace MotorCtrl
