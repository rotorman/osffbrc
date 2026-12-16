#pragma once

namespace MotorCtrl {

// Initializes sensor, driver, motor, calibration, startup homing, and Commander
bool init(float initial_supply_voltage);

// Updates driver voltage limits when battery voltage changes
void updateSupplyVoltage(float supply_voltage);

// Runs the core FOC algorithm (call as fast as possible in loop)
void runFOC();

// Commands target torque voltage (Volts)
void setTargetVoltage(float voltage);

// Runs SimpleFOC monitoring and Commander serial interface
void serviceDiagnostics();

// Current mechanical shaft angle (rad) and filtered angular velocity (rad/s)
float getShaftAngle();
float getShaftVelocity();

} // namespace MotorCtrl
