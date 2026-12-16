#pragma once

#include <Arduino.h>

namespace CrsfTelem {

// Starts Serial1 at the configured CRSF baud rate
void init();

// Non-blocking byte-by-byte CRSF parser for Serial1 (Teensy 4.0 pin 0, RX1)
void poll();

// Returns the latest force-feedback voltage demand, or 0.0f if telemetry has timed out
float getForceVoltage();

} // namespace CrsfTelem
