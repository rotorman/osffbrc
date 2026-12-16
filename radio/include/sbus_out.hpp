#pragma once

#include <Arduino.h>

namespace SbusOut {

// Starts Serial2 with 8E2 framing for S.BUS trainer output
void init();

// Periodically maps the steering shaft angle (rad) to SBUS channel 1 and transmits a frame
void update(float shaft_angle_rad);

} // namespace SbusOut
