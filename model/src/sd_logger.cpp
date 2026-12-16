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
 * @file sd_logger.cpp
 * @brief Asynchronous SDIO CSV data logger with contiguous file pre-allocation and rollover.
 *
 * Performance Note:
 *  Uses Teensy 4.1's native 4-bit SDIO interface (`FIFO_SDIO`), contiguous file pre-allocation
 *  (`file.preAllocate`), and a 512-byte sector-aligned `RingBuf` to eliminate FAT allocation
 *  latencies and ensure zero dropped samples at 1 kHz.
 */

#include "sd_logger.hpp"
#include "config.hpp"
#include "types.hpp"
#include "ipc.hpp"
#include "SdFat.h"
#include "RingBuf.h"

// Module-private SdFat filesystem, active file, and sector-aligned RingBuf
static SdFs   s_sd;
static FsFile s_file;
static RingBuf<FsFile, 512 * RING_BUF_SECTORS> s_rb;

/**
 * @brief Finds the next unused sequential filename (`ffb_0000.csv` .. `ffb_9999.csv`),
 *        creates it, and pre-allocates contiguous clusters on the SD card.
 * @param[in,out] fileIndex Starting index to search; incremented past the opened file on success.
 * @return true if a file was successfully opened and pre-allocated, false otherwise.
 */
static bool openNextLogFile(uint16_t &fileIndex) {
    char filename[24];

    while (fileIndex < MAX_LOG_FILES) {
        snprintf(filename, sizeof(filename), "%s%04u%s", LOG_FILE_PREFIX, fileIndex, LOG_FILE_EXT);

        if (!s_sd.exists(filename)) {
            if (!s_file.open(filename, O_RDWR | O_CREAT | O_TRUNC)) {
                return false;
            }
            if (!s_file.preAllocate(LOG_FILE_SIZE)) {
                s_file.close();
                s_sd.remove(filename);
                return false;
            }

            DBG_PRINT("Opened new log file: ");
            DBG_PRINTLN(filename);

            fileIndex++; // Advance index for next rollover
            return true;
        }
        fileIndex++;
    }
    return false;
}

void SDLoggingTask(void *pvParameters) {
    (void)pvParameters;

    // Mount SD card via native SDIO bus at boot
    if (!s_sd.begin(SD_CONFIG)) {
        DBG_PRINTLN("SD init failed - continuing without logging.");
        ::digitalWriteFast(arduino::LED_BUILTIN, arduino::HIGH);
        vTaskDelete(nullptr);
        return;
    }

    uint16_t    nextFileIndex = 0;
    bool        fatalWriteError = false;
    LogRecord_t rec;

    while (!fatalWriteError) {
        // Wait in disarmed standby until ELRS Channel 5 goes high
        while (!g_elrsArmed) {
            vTaskDelay(pdMS_TO_TICKS(10));
        }

        DBG_PRINTLN("ELRS armed - starting SD log session.");
        xQueueReset(xLogRecordQueue);

        // Armed session loop (supports automatic 10-minute file rollovers while armed)
        while (g_elrsArmed && !fatalWriteError) {
            if (!openNextLogFile(nextFileIndex)) {
                DBG_PRINTLN("SD open/preAllocate failed (card full?) - stopping logging.");
                fatalWriteError = true;
                break;
            }

            // Bind RingBuf to the newly opened file and write CSV header
            s_rb.begin(&s_file);
            s_rb.println("Time[ms],RefSensor[12bitADC],Current[6.5mA],Load[0.1Perc],Steering[us],Throttle[us],ServoValid");

            g_sdLoggingActive   = true;
            bool rolloverNeeded = false;

            while (true) {
                // Wait up to 10 ms for a record; timeout allows prompt detection of disarm
                if (xQueueReceive(xLogRecordQueue, &rec, pdMS_TO_TICKS(10)) == pdTRUE) {
                    size_t bytesInBuf = s_rb.bytesUsed();

                    // Check if pre-allocated file is nearly full (leave 512-byte margin)
                    if ((bytesInBuf + s_file.curPosition()) > (LOG_FILE_SIZE - 512)) {
                        DBG_PRINTLN("SD log file full - rolling over to next file.");
                        rolloverNeeded = true;
                        break;
                    }

                    // Write a full 512-byte sector whenever available and SDIO DMA is idle
                    if (bytesInBuf >= 512 && !s_file.isBusy()) {
                        if (s_rb.writeOut(512) != 512) {
                            DBG_PRINTLN("SD writeOut failed.");
                            fatalWriteError = true;
                            break;
                        }
                    }

                    // Format CSV row into RingBuf
                    s_rb.print(rec.timestampMs);
                    s_rb.write(',');
                    s_rb.print(rec.adcRaw);
                    s_rb.write(',');
                    s_rb.print(rec.servoInfo.current);
                    s_rb.write(',');
                    s_rb.print(rec.servoInfo.load);
                    s_rb.write(',');
                    s_rb.print(rec.servoInfo.steering);
                    s_rb.write(',');
                    s_rb.print(rec.servoInfo.throttle);
                    s_rb.write(',');
                    s_rb.println(rec.servoInfo.fbValid);

                    if (s_rb.getWriteError()) {
                        DBG_PRINTLN("SD RingBuf overrun.");
                        fatalWriteError = true;
                        break;
                    }
                } else if (!g_elrsArmed) {
                    // Queue is completely drained and transmitter is disarmed -> close file cleanly
                    DBG_PRINTLN("ELRS disarmed - closing SD log file.");
                    break;
                }
            }

            // Keep g_sdLoggingActive = true only during an active-armed rollover
            if (!rolloverNeeded) {
                g_sdLoggingActive = false;
            }

            // Flush remaining buffered bytes, trim unused pre-allocated tail, and close file
            s_rb.sync();
            s_file.truncate();
            s_file.close();
        }
    }

    g_sdLoggingActive = false;
    ::digitalWriteFast(arduino::LED_BUILTIN, arduino::HIGH);
    vTaskDelete(nullptr);
}
