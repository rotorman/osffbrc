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

#include "power.hpp"
#include "config.hpp"

namespace {
float g_supply_voltage = Config::INITIAL_VIN_VOLTS;
bool  g_low_battery    = false;

float readRawSupplyVoltage() {
  return analogRead(Config::VIN_SENSE_PIN) * Config::VIN_SCALE;
}
} // namespace

namespace Power {

void init() {
  pinMode(Config::VIN_SENSE_PIN, INPUT);
  g_supply_voltage = readRawSupplyVoltage();
  g_low_battery    = (g_supply_voltage <= Config::LOW_BATT_VOLTS);
}

bool update() {
  static elapsedMillis vin_timer;
  if (vin_timer < Config::VIN_SAMPLE_MS) {
    return false;
  }
  vin_timer = 0;

  float measured_v = readRawSupplyVoltage();
  // Exponential low-pass filter
  g_supply_voltage = 0.9f * g_supply_voltage + 0.1f * measured_v;
  g_low_battery    = (measured_v <= Config::LOW_BATT_VOLTS);

  return true;
}

float getSupplyVoltage() {
  return g_supply_voltage;
}

bool isLowBattery() {
  return g_low_battery;
}

} // namespace Power
