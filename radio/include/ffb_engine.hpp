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
