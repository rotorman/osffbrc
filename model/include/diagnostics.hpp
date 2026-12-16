/**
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
