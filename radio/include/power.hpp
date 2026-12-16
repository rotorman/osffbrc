#pragma once

#include <Arduino.h>

namespace Power {

// Initializes ADC pin and takes an initial unfiltered supply voltage reading
void init();

// Periodically samples, low-pass filters Vin, and updates low-battery state.
// Returns true on ticks when a new measurement was taken.
bool update();

// Returns the latest filtered supply voltage (Volts)
float getSupplyVoltage();

// Returns true if battery is below the configured low-voltage threshold
bool isLowBattery();

} // namespace Power
