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

#include "ffb_engine.hpp"
#include <SimpleFOC.h>

namespace {
FfbEngine::Params g_params;
} // namespace

namespace FfbEngine {

  Params& params() {
  return g_params;
}

float computeTargetVoltage(float current_angle, float current_vel, float telemetry_ffb) {
  // Clamp external FFB telemetry from pushing past the +/- angle limits
  if (current_angle >= Config::MAX_ANGLE_RAD && telemetry_ffb > 0.0f) {
    telemetry_ffb = 0.0f;
  } else if (current_angle <= -Config::MAX_ANGLE_RAD && telemetry_ffb < 0.0f) {
    telemetry_ffb = 0.0f;
  }

  // Add continuous virtual "weight" (damping)
  float total_voltage = telemetry_ffb;
  total_voltage -= (g_params.wheel_damping * current_vel);

  // Soft end-stop wall forces past +/- angle limits
  if (current_angle > Config::MAX_ANGLE_RAD) {
    float penetration = current_angle - Config::MAX_ANGLE_RAD;
    total_voltage -= (g_params.wall_stiffness * penetration) + (Config::WALL_DAMPING * current_vel);
  } else if (current_angle < -Config::MAX_ANGLE_RAD) {
    float penetration = current_angle - (-Config::MAX_ANGLE_RAD);
    total_voltage -= (g_params.wall_stiffness * penetration) + (Config::WALL_DAMPING * current_vel);
  }

  // Add centering spring + soft stiction-overcoming boost near center
  float center_force = (g_params.center_spring * current_angle)
                     + (Config::CENTER_BOOST * tanhf(Config::CENTER_BOOST_GAIN * current_angle));
  total_voltage -= center_force;

  // Clamp total voltage/current to protect the GM3506 and SimpleFOC Mini v2.3
  return _constrain(total_voltage, -Config::MAX_VOLTAGE, Config::MAX_VOLTAGE);
}

} // namespace FfbEngine
