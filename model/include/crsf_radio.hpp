/**
 * @file crsf_radio.hpp
 * @brief ExpressLRS / CRSF protocol interface on Serial7 with a 4 kHz hardware
 *        IntervalTimer for low-latency RX parsing and 500 Hz force telemetry TX.
 */

#pragma once

#include <Arduino.h>

/**
 * @brief Initializes Serial7 buffers, starts CRSFforArduino, and launches the 4 kHz PIT poll timer.
 * @return true if CRSF and hardware timer initialized successfully, false otherwise.
 */
bool crsfRadioInit();
