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

#include "crsf_telem.hpp"
#include "config.hpp"
#include <SimpleFOC.h>

namespace {
float         g_crsf_ffb_voltage = 0.0f;
elapsedMillis g_last_telem_ms;

// Standard CRSF CRC8 (polynomial 0xD5)
uint8_t crsfCrc8(const uint8_t* data, uint8_t len) {
  uint8_t crc = 0;
  for (uint8_t i = 0; i < len; i++) {
    crc ^= data[i];
    for (uint8_t b = 0; b < 8; b++) {
      crc = (crc & 0x80) ? ((crc << 1) ^ 0xD5) : (crc << 1);
    }
  }
  return crc;
}
} // namespace

namespace CrsfTelem {

void init() {
  Serial1.begin(Config::CRSF_BAUD);
}

void poll() {
  static uint8_t       buf[64];
  static uint8_t       idx          = 0;
  static uint8_t       expected_len = 0;
  static elapsedMicros byte_gap_us;

  while (Serial1.available()) {
    uint8_t b = Serial1.read();

    // Reset parser if gap between bytes exceeds 1.5 ms (prevents mid-frame misalignment)
    if (idx > 0 && byte_gap_us > 1500) {
      idx = 0;
    }
    byte_gap_us = 0;

    if (idx == 0) {
      // CRSF sync/address byte (0xC8 from RX/module, 0xEA from EdgeTX Telem Mirror)
      if (b == 0xC8 || b == 0xEA) {
        buf[idx++] = b;
      }
    } else if (idx == 1) {
      // Frame length byte (type + payload + crc): valid range 2..62
      if (b >= 2 && b <= 62) {
        buf[idx++]   = b;
        expected_len = b + 2; // total frame bytes including sync and length
      } else {
        idx = 0;
      }
    } else {
      buf[idx++] = b;
      if (idx >= expected_len) {
        // Verify CRC8 over [type .. payload] (excludes sync, len, and trailing crc)
        uint8_t crc_calc = crsfCrc8(&buf[2], expected_len - 3);
        uint8_t crc_recv = buf[expected_len - 1];

        if (crc_calc == crc_recv && buf[2] == 0x24 && expected_len >= 4) {
          // Unpack 16-bit big-endian CRSF Force value
          int16_t raw_val = (int16_t)(((uint16_t)buf[3] << 8) | buf[4]);        

          // Convert -2048..2047 to normalized [-1.0 .. +1.0]
          float normalized = (float)raw_val / 2048.0f;
          normalized       = _constrain(normalized, -1.0f, 1.0f);

          g_crsf_ffb_voltage = normalized * Config::MAX_FFB_VOLTAGE * Config::FFB_POLARITY;
          g_last_telem_ms    = 0;
        }
        idx = 0;
      }
    }
  }
}

float getForceVoltage() {
  // Failsafe: stop FFB motor if telemetry packets stop arriving
  return (g_last_telem_ms < Config::TELEM_TIMEOUT_MS) ? g_crsf_ffb_voltage : 0.0f;
}

} // namespace CrsfTelem
