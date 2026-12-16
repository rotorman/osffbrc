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

#include "config.hpp"

namespace FfbEngine {
  // Runtime-tunable force feedback parameters (initialized to Config defaults)
  struct Params {
  float wheel_damping  = Config::WHEEL_DAMPING;
  float center_spring  = Config::CENTER_SPRING;
  float wall_stiffness = Config::WALL_STIFFNESS;
};

// Returns a reference to the active runtime parameters (for Commander tuning)
Params& params();

// Computes the total motor torque voltage (Volts) from shaft state and telemetry demand
float computeTargetVoltage(float current_angle, float current_vel, float telemetry_ffb);

} // namespace FfbEngine
