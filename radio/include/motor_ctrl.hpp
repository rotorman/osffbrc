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
