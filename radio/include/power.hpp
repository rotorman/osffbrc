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
