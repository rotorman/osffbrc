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
 * @file sd_logger.hpp
 * @brief Channel 5 / ELRS arming controlled, high-throughput SDIO CSV data logger using
 *        SdFat contiguous file pre-allocation and a 512-byte sector-aligned RingBuf.
 *
 * Logging Lifecycle:
 *  1. Mounts the microSD card via Teensy 4.1 native 4-bit SDIO (`FIFO_SDIO`) at boot.
 *  2. Waits in low-overhead standby while `g_elrsArmed` is false (CH5 <= 1500 us or failsafe).
 *  3. On arming (`g_elrsArmed == true`), resets stale queue entries, opens the next unused
 *     `ffb_XXXX.csv` file, pre-allocates 10 minutes of contiguous space (~24 MB), and writes
 *     the CSV header.
 *  4. Streams 1 kHz `LogRecord_t` packets from `xLogRecordQueue` into `RingBuf` and commits
 *     512-byte sectors whenever the SDIO DMA bus is idle.
 *  5. On disarming (`g_elrsArmed == false`), drains any remaining queued samples, syncs `RingBuf`,
 *     truncates unused pre-allocated clusters, closes the file cleanly, and returns to standby.
 */

#pragma once

/**
 * @brief FreeRTOS task function: mounts SD card, pre-allocates contiguous CSV files,
 *        drains xLogRecordQueue via RingBuf, and handles seamless 10-minute file rollovers.
 * @param pvParameters Unused FreeRTOS task parameter.
 */
void SDLoggingTask(void *pvParameters);
