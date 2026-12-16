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

namespace SbusOut {

// Starts Serial2 with 8E2 framing for S.BUS trainer output
void init();

// Periodically maps the steering shaft angle (rad) to SBUS channel 1 and transmits a frame
void update(float shaft_angle_rad);

} // namespace SbusOut
