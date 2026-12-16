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

#include "sbus_out.hpp"
#include "config.hpp"
#include <SimpleFOC.h> // for _constrain

namespace {

// Pack 16 channels (11-bit each, 172..1811, center 992) into a 25-byte SBUS frame
void sendSbusFrame(uint16_t ch1_steering) {
  static uint16_t ch[16] = {
    992, 992, 992, 992, 992, 992, 992, 992,
    992, 992, 992, 992, 992, 992, 992, 992
  };
  ch[0] = _constrain(ch1_steering, 172, 1811);

  uint8_t pkt[25];
  pkt[0] = 0x0F; // SBUS header

  // Bit-pack 16 x 11-bit channels into bytes 1..22
  pkt[1]  = (uint8_t)((ch[0] & 0x07FF));
  pkt[2]  = (uint8_t)((ch[0] & 0x07FF) >> 8 | (ch[1] & 0x07FF) << 3);
  pkt[3]  = (uint8_t)((ch[1] & 0x07FF) >> 5 | (ch[2] & 0x07FF) << 6);
  pkt[4]  = (uint8_t)((ch[2] & 0x07FF) >> 2);
  pkt[5]  = (uint8_t)((ch[2] & 0x07FF) >> 10 | (ch[3] & 0x07FF) << 1);
  pkt[6]  = (uint8_t)((ch[3] & 0x07FF) >> 7 | (ch[4] & 0x07FF) << 4);
  pkt[7]  = (uint8_t)((ch[4] & 0x07FF) >> 4 | (ch[5] & 0x07FF) << 7);
  pkt[8]  = (uint8_t)((ch[5] & 0x07FF) >> 1);
  pkt[9]  = (uint8_t)((ch[5] & 0x07FF) >> 9 | (ch[6] & 0x07FF) << 2);
  pkt[10] = (uint8_t)((ch[6] & 0x07FF) >> 6 | (ch[7] & 0x07FF) << 5);
  pkt[11] = (uint8_t)((ch[7] & 0x07FF) >> 3);
  pkt[12] = (uint8_t)((ch[8] & 0x07FF));
  pkt[13] = (uint8_t)((ch[8] & 0x07FF) >> 8 | (ch[9] & 0x07FF) << 3);
  pkt[14] = (uint8_t)((ch[9] & 0x07FF) >> 5 | (ch[10] & 0x07FF) << 6);
  pkt[15] = (uint8_t)((ch[10] & 0x07FF) >> 2);
  pkt[16] = (uint8_t)((ch[10] & 0x07FF) >> 10 | (ch[11] & 0x07FF) << 1);
  pkt[17] = (uint8_t)((ch[11] & 0x07FF) >> 7 | (ch[12] & 0x07FF) << 4);
  pkt[18] = (uint8_t)((ch[12] & 0x07FF) >> 4 | (ch[13] & 0x07FF) << 7);
  pkt[19] = (uint8_t)((ch[13] & 0x07FF) >> 1);
  pkt[20] = (uint8_t)((ch[13] & 0x07FF) >> 9 | (ch[14] & 0x07FF) << 2);
  pkt[21] = (uint8_t)((ch[14] & 0x07FF) >> 6 | (ch[15] & 0x07FF) << 5);
  pkt[22] = (uint8_t)((ch[15] & 0x07FF) >> 3);

  pkt[23] = 0x00; // Flags byte (no failsafe, no frame lost)
  pkt[24] = 0x00; // SBUS footer

  Serial2.write(pkt, 25);
}

} // namespace

namespace SbusOut {

void init() {
  Serial2.begin(Config::SBUS_BAUD, SERIAL_8E2);
}

void update(float shaft_angle_rad) {
  static elapsedMillis sbus_timer;
  if (sbus_timer < Config::SBUS_INTERVAL_MS) {
    return;
  }
  sbus_timer = 0;

  // Map [-MAX_ANGLE_RAD .. +MAX_ANGLE_RAD] -> [-1.0 .. +1.0] to SBUS range [172 .. 1811]
  float norm_steer = _constrain(shaft_angle_rad / Config::MAX_ANGLE_RAD, -1.0f, 1.0f)
                     * Config::STEER_POLARITY;
  uint16_t steering_val = (uint16_t)(992.0f + norm_steer * 819.0f);
  sendSbusFrame(steering_val);
}

} // namespace SbusOut
