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
 * @file diagnostics.hpp
 * @brief Optional bench diagnostic task for monitoring FreeRTOS stack high-water marks
 *        and CRSF packet reception rates over USB Serial.
 */

#pragma once

#include "config.hpp"

#if DEBUG_SERIAL
/**
 * @brief FreeRTOS task function: prints stack headroom and CRSF frame counters every 5 seconds.
 * @param pvParameters Unused FreeRTOS task parameter.
 */
void StackMonitorTask(void *pvParameters);
#endif
