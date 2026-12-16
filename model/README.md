[← Back to main README](../README.md)

# Model-Side Setup

There are various options for measuring the forces acting on a model's control surfaces, such as placing a load-cell force sensor or a force-sensitive resistor (FSR) between the actuator (usually an RC servo) and the control surface (e.g., the steered wheels of an RC car or the control surfaces of an aerial model). An even simpler approach is to use a smart servo that internally reports the force or torque it generates to hold or reach the target position.

Typical RC servos (usually equipped with a 3-pin Futaba or JR connector) do not provide any feedback. Although they all use internal closed-loop controllers to hold the target position, none of that internal telemetry is sent back to the receiver or flight controller. DroneCAN servos usually also do not provide force, torque, or load telemetry.

But luckily, Feetech/Waveshare STS/ST-series serial bus servos offer load output via their serial protocol. Their API exposes two values useful for FFB: a bidirectional load value and an unsigned (positive-only) current value. The load value reflects the internal PWM duty cycle driving the servo motor, ranging from `-1000` to `+1000` (`-100.0%` to `+100.0%`, with the sign encoded in bit 10). Even more useful is the current value, which is physically measured across a 0.01 Ω shunt, amplified, and digitized. Because the shunt sits upstream of the output-stage MOSFETs, the reading is always positive regardless of motor direction, with a resolution of 6.5 mA per step. Combining the sign from the load value with the magnitude of the current reading provides a direct digital estimate of motor torque from Feetech/Waveshare STS/ST-series serial servos. These servos are controlled via a 3.3 V logic level, half-duplex TTL serial interface at 1,000,000 baud. The protocol is well documented in the <a href="https://ftservo.github.io/ftservo-wiki/en/reference/protocol/">Feetech Bus Protocol Wiki</a>, and ready-to-use libraries for various microcontrollers are available on <a href="https://github.com/ftservo/FTServo_Arduino/">Feetech GitHub</a>.

During initial testing, I evaluated both the Waveshare SC and ST series serial bus servos and found an important difference in how they report motor load. Although the SC series API exposes load and current registers, those values appear to be only internally estimated rather than physically measured, making them unsuitable for accurate force feedback. In contrast, the ST series servos actually measure motor current directly via an onboard shunt resistor. Within the ST lineup, I chose the ST3020 for further experiments, because it is the most compact model in the series while still offering the torque, speed, and voltage ratings needed for a 1:10 scale RC car I planned to use for initial experiments.

<a href="/docs/assets/images/model_wiring.jpg"><img src="/docs/assets/images/model_wiring.jpg" height="800"></a>

## Contents

* [Waveshare ST3020 Serial Bus Servo](#waveshare-st3020-serial-bus-servo)
* [Load-Cell Reference Sensor](#load-cell-reference-sensor)
* [RC Car for Testing](#rc-car-for-testing)
* [Electronics Enclosure & Receiver Mounts](#electronics-enclosure--receiver-mounts)
  * [Assembly Details](#assembly-details)
  * [3D-Printable Files (3MF)](#3d-printable-files-3mf)
* [Controller Board Firmware](#controller-board-firmware)
* [Model-Side Electronics & Wiring](#model-side-electronics--wiring)
* [Model-Side Firmware Architecture](#model-side-firmware-architecture)
* [PlatformIO Build Environments](#platformio-build-environments)

---

## Waveshare ST3020 Serial Bus Servo

Below are some pictures of the internals of the <a href="https://www.waveshare.com/st3020-servo.htm">Waveshare ST3020 serial bus servo</a>:

<a href="/docs/assets/images/ST3020_01.jpg"><img src="/docs/assets/images/ST3020_01.jpg" height="200"></a> 
<a href="/docs/assets/images/ST3020_02.jpg"><img src="/docs/assets/images/ST3020_02.jpg" height="200"></a> 
<a href="/docs/assets/images/ST3020_03.jpg"><img src="/docs/assets/images/ST3020_03.jpg" height="200"></a>

<a href="/docs/assets/images/ST3020_04.jpg"><img src="/docs/assets/images/ST3020_04.jpg" height="200"></a> 
<a href="/docs/assets/images/ST3020_05.jpg"><img src="/docs/assets/images/ST3020_05.jpg" height="200"></a>

As you can see, the Waveshare ST3020 uses a <a href="https://www.gigadevice.com/product/mcu/entry-level-mcus/gd32f1x0-series/gd32f130">GigaDevice GD32F130</a> as its main MCU. The brushed DC motor is driven via dual <a href="https://semic-boutique.com/wp-content/uploads/2021/01/EG2104.pdf">EG2104</a> half-bridge gate drivers paired with <a href="https://www.fetek.com.tw/datasheet/FKBA3202.pdf">FETek FKBA3202</a> dual N-channel MOSFETs. A <a href="https://uploadcdn.oneyac.com/attachments/files/brand_pdf/gainsil/GS8592-MR.pdf">Gainsil GS8591</a> rail-to-rail op-amp (U6) amplifies the 0.01 Ω motor H-bridge shunt voltage. You can also see a 6V 78L06 linear voltage regulator and (possibly, not 100% sure) a <a href="https://product.torexsemi.com/system/files/series/xc6115.pdf">Torex XC6115C229MR</a> voltage detector (U5).

Power filtering (100µF/25V capacitor) and power/serial-bus pass-through board:

<a href="/docs/assets/images/ST3020_06.jpg"><img src="/docs/assets/images/ST3020_06.jpg" height="200"></a>
<a href="/docs/assets/images/ST3020_10.jpg"><img src="/docs/assets/images/ST3020_10.jpg" height="200"></a>

Infineon/ams 12-bit <a href="https://www.infineon.com/assets/row/public/documents/30/49/infineon-as5600-datasheet-en.pdf">AS5600</a> magnetic position sensor:

<a href="/docs/assets/images/ST3020_07.jpg"><img src="/docs/assets/images/ST3020_07.jpg" height="200"></a>
<a href="/docs/assets/images/ST3020_08.jpg"><img src="/docs/assets/images/ST3020_08.jpg" height="200"></a>
<a href="/docs/assets/images/ST3020_09.jpg"><img src="/docs/assets/images/ST3020_09.jpg" height="200"></a>

## Load-Cell Reference Sensor

A reference sensor is needed to verify whether the load and current telemetry from the Feetech/Waveshare serial bus servos is accurate enough for force-feedback applications. For clean, high-bandwidth signal quality, a strain-gauge load cell is an ideal choice. After some consideration, I picked the <a href="https://www.7sensor.com/DYZ-100-DAYSENSOR-High-precision-Mini-small-size-Tension-Compression-pressure-Force-sensor-miniature-Button-column-type-load-cell-pd513485868.html">Daysensor DYZ-100</a>, a tiny 15 mm diameter, ±100 N tension/compression (push-pull) sensor puck. I designed and turned custom mounts for M2.5 ball-link rod ends out of stainless steel (technical drawing and assembled hardware below):

<a href="/docs/assets/images/BallLinkAdapter.png"><img src="/docs/assets/images/BallLinkAdapter.png" height="200"></a> 
<a href="/docs/assets/images/servo_and_forcesensor.jpg"><img src="/docs/assets/images/servo_and_forcesensor.jpg" height="200"></a>

The DYZ-100 Wheatstone bridge is connected to a simple <a href="https://de.aliexpress.com/item/1005006230563668.html">INA333</a>-based instrumentation amplifier, initially using a basic dual-resistor voltage divider to bias the reference voltage. This setup provides a clean 0 to 3.3 V analog output centered at 1.65 V under zero load.

## RC Car for Testing

In comparison to more complex models, such as gliders or planes, a typical RC car — as also used by the original author `Indeterminate Design` — is a good test bed for FFB, as only a single steering servo FFB channel is required. After evaluating a wide range of RC car options, I picked an <a href="http://www.mjxrc.net/goodshow/10210-hyper-go-10210.html">MJX 10210 buggy</a>, as it has a decent size (1:10 scale), originally comes with a steering servo similar in size and specifications to the Waveshare ST3020, and runs on a 3S battery by default — which perfectly matches the voltage requirements of the ST3020.

To mount the load-cell reference sensor inline with the steering control rod, I had to slightly modify the body and rearrange some components. Ultimately, I was able to find a clean fit with only a few millimeters of clearance on all sides. Here are some pictures of the assembly:

<a href="/docs/assets/images/car_01.jpg"><img src="/docs/assets/images/car_01.jpg" height="200"></a>
<a href="/docs/assets/images/car_02.jpg"><img src="/docs/assets/images/car_02.jpg" height="200"></a>
<a href="/docs/assets/images/car_03.jpg"><img src="/docs/assets/images/car_03.jpg" height="200"></a>

Note the <a href="https://de.aliexpress.com/item/1005006230563668.html">INA333-based load-cell instrumentation amplifier board</a> (in violet) slotted into a side rail of the 3D-printed housing:

<a href="/docs/assets/images/car_04.jpg"><img src="/docs/assets/images/car_04.jpg" height="200"></a>

You can find the 3D-printable ST3020 servo mount in 3MF format here: <a href="https://www.printables.com/model/1965543-waveshare-st3020-servo-mount-for-mjx-10210-rc-car">ST3020_mount.3mf</a>

The MJX 10210 buggy came with a proprietary RC controller and receiver. Because that system is closed-source and lacks documented internals, I replaced it with the open-source ExpressLRS RF link. Using ExpressLRS also provides a very high telemetry update rate, which is ideal for sending sampled force values back to the transmitter. I remember reading a while ago that for human tele-haptics, latency should ideally stay around a millisecond (though I can no longer find the exact reference). At the highest ExpressLRS packet rate (`F1000` or `K1000` modes), telemetry is transmitted at up to 500 packets per second. Given the open-source nature of the project, this rate could even be pushed higher with some firmware modifications.

Currently, the ExpressLRS codebase does not natively support communicating with Feetech/Waveshare serial bus servos. To bridge this gap, I built a man-in-the-middle controller around a <a href="https://www.pjrc.com/store/teensy41.html">Teensy 4.1</a> that samples the reference load cell, communicates bidirectionally with the ExpressLRS receiver via the CRSF protocol, communicates bidirectionally with the ST3020 servo via the Feetech serial bus protocol, and logs sampled data at approximately 1 kHz to the onboard microSD card for later analysis. As an interface between the Teensy 4.1 and ST3020, I use a <a href="https://www.waveshare.com/bus-servo-adapter-a.htm">Waveshare Serial Bus Servo Driver Board</a>. This board converts the Teensy's full-duplex UART stream into a half-duplex serial bus signal while also serving as a 5 V BEC to power both the Teensy and the load-cell circuit.

## Electronics Enclosure & Receiver Mounts

To mount the onboard electronics cleanly to the chassis, I designed and 3D-printed a custom enclosure (in black PETG) for the **Teensy 4.1** and the **Waveshare serial bus servo driver board**, along with a flexible receiver mount (in black TPU) that attaches directly to the center brace bar:

<a href="/docs/assets/images/car_05.jpg"><img src="/docs/assets/images/car_05.jpg" height="200"></a>
<a href="/docs/assets/images/car_06.jpg"><img src="/docs/assets/images/car_06.jpg" height="200"></a>

### Assembly Details
The enclosure consists of two halves:
1. **Bottom Half:** Slides directly onto the center brace bar.
2. **Top Cap:** Secures the assembly with an **M4x10 screw**, clamping both electronics boards firmly in place.

> **Hardware Tip:** While threading an M4 screw directly into PETG works reasonably well, I installed a [CNC Kitchen M4x8.1 heat-set insert](https://cnckitchen.store/de/products/heat-set-insert-m4-x-8-1-50-pieces) to ensure long-term durability against repeated assembly and vibration.

### 3D-Printable Files (3MF)

**Electronics Center-Bar Enclosure:**
* [CenterBraceElectronicsClampBottom.3mf and CenterBraceElectronicsClampTop.3mf](https://www.printables.com/model/1965489-teensy-41-and-waveshare-serial-bus-servo-driver-bo)

**Receiver Center-Bar Mounts:**
* [RM_ER8_CenterBraceMount.3mf and RM_ER3Pro_CenterBraceMount.3mf](https://www.printables.com/model/1965520-radiomaster-er8-and-er3-pro-receiver-mounts-for-mj)

## Controller Board Firmware

Under `/model` you can find a <a href="https://code.visualstudio.com/">Visual Studio Code</a> + <a href="https://platformio.org/">PlatformIO</a> project for the Teensy 4.1. Internally, it runs <a href="https://www.freertos.org/">FreeRTOS</a> and splits the workload across several dedicated tasks - such as communicating with the serial bus servo, sampling the analog reference load cell, and logging data to the microSD card. Communication with the ExpressLRS receiver, however, is handled entirely inside a 4 kHz hardware `IntervalTimer` ISR rather than a standard FreeRTOS task, allowing CRSF frames to be processed faster than FreeRTOS's typical 1 kHz tick rate.

Because the <a href="https://github.com/tbs-fpv/tbs-crsf-spec/">CRSF protocol</a> (<a href="https://github.com/tbs-fpv/tbs-crsf-spec/blob/main/crsf.md">CRSFv3</a>) does not yet define a dedicated force-feedback frame, I created a custom CRSF `0x24` frame purely for testing purposes, using a single signed 16-bit integer (`int16_t`) payload to carry force data. I added support for this custom `0x24` force frame to my <a href="https://github.com/rotorman/CRSFforArduino/">CRSFforArduino fork</a> as well as to the transmitter firmware in my <a href="https://github.com/rotorman/edgetx/tree/crsf_force">EdgeTX fork</a>. Carrying only a single force-feedback value - as in this initial RC car testbed - allows the data to fit inside a single ExpressLRS Over-The-Air (OTA) telemetry slot. At the maximum packet rate (`F1000` or `K1000`) and a `1:2` telemetry ratio, force telemetry can reach nearly 500 packets per second, assuming minimal competing telemetry traffic (such as link statistics or battery frames).

A sample log and a basic analysis are available in `/data/recordings/model`.

## Model-Side Electronics & Wiring

On the vehicle, a <a href="https://www.pjrc.com/store/teensy41.html">Teensy 4.1</a> serves as the intermediary controller between the ExpressLRS receiver, the steering servo, the analog force-sensor front end, and the onboard microSD card. Teensy 4.1 provides a native 4-bit SDIO microSD socket capable of high-throughput, low-latency logging without blocking real-time control loops.

Teensy 4.1 electrical connections:

| Teensy 4.1 Pin | Signal / Direction | Connected Peripheral | Notes |
| :--- | :--- | :--- | :--- |
| **Pin 14 (`A0`)** | Analog In (`0–3.3 V`) | INA333 (`Gain = 500`) + Daysensor DYZ-100 | 12-bit ADC (`0..4095`, `~2047` idle center), Schmitt trigger disabled |
| **Pin 23** | Digital Out | MJX Chassis LED Module (optional) | Hardware-timer-driven `40 Hz` pulse-train trigger |
| **Pin 28 (`RX7`)** | UART In (`921,600` baud) | ExpressLRS Receiver `TX` | Receives `F1000/K1000` CRSF RC frames |
| **Pin 29 (`TX7`)** | UART Out (`921,600` baud) | ExpressLRS Receiver `RX` | Sends `500 Hz` custom CRSF `0x24` Force telemetry frames |
| **Pin 34 (`RX8`)** | UART In (`1,000,000` baud) | Waveshare ST3020 Servo `TX` | Half-duplex serial bus feedback (`Load` & `Current`) |
| **Pin 35 (`TX8`)** | UART Out (`1,000,000` baud) | Waveshare ST3020 Servo `RX` | Half-duplex serial bus position commands (`500 Hz`) |
| **Built-in SDIO** | 4-bit SDIO | microSD Card | Logs `1 kHz` CSV telemetry (`ffb_0000.csv` .. `ffb_9999.csv`) |
| **Pin 13 (`LED`)** | Digital Out | Built-in Status LED | **OFF** = normal / logging active; **ON** = init or SD error |

> **ExpressLRS Receiver Configuration:** To achieve `500 Hz` force telemetry over a `1000 Hz` control link (`F1000` on SX128x or `K1000` on LR1121 with a `1:2` telemetry ratio), use an ESP32-based receiver (such as the RadioMaster ER6/ER8 or ER3 Pro) and change the serial baud rate from the `420,000` (default) to **`921,600` baud** in the ExpressLRS WebUI.

## Model-Side Firmware Architecture

The `/model` PlatformIO project is built on <a href="https://github.com/tsandmann/freertos-teensy">freertos-teensy</a> (`tsandmann/platform-teensy`), <a href="https://github.com/PaulStoffregen/SdFat.git">SdFat</a>, <a href="https://github.com/ftservo/FTServo_Arduino">FTServo</a>, and my custom <a href="https://github.com/rotorman/CRSFforArduino/">CRSFforArduino fork</a>. Execution is partitioned across a `4 kHz` hardware interrupt service routine and prioritized FreeRTOS tasks communicating through non-blocking single-slot mailbox queues (`xQueueOverwrite`) and a `1024`-entry logging FIFO:

* **CRSF Link & Telemetry ISR (`crsf_radio.hpp` / `crsf_radio.cpp`):** Runs inside a `4 kHz` hardware PIT `IntervalTimer` ISR (`crsfPollISR`) on `Serial7` (`921,600` baud) rather than a FreeRTOS task, ensuring sub-`250 µs` parsing of incoming `1000 Hz` RC frames (`CH1` steering, `CH2` throttle, `CH4` LED mode, `CH5` arm switch). On every second RC frame (`500 Hz`), the ISR dispatches a custom CRSF `0x24` Force telemetry packet back to the transmitter.
* **1 kHz Reference Force Sampling (`adc_sensor.hpp` / `adc_sensor.cpp`, Priority 5):** Disables the digital Schmitt trigger on `A0` to minimize input leakage and samples the INA333 load-cell amplifier at `1 kHz` (`12-bit` resolution with `32`-sample hardware averaging). Each sample is immediately published to the CRSF ISR mailbox and, when armed, paired with the latest servo snapshot and queued for SD logging.
* **500 Hz Serial Servo Control (`servo_control.hpp` / `servo_control.cpp`, Priority 4):** Drives the Waveshare ST3020 servo over `1 Mbps` half-duplex UART (`Serial8`). On startup, it performs a one-time idempotent check on EEPROM register `8` (`Response Status Level = 0`) so `WritePosEx()` suppresses redundant status replies—saving `~150–250 µs` per cycle—before executing a targeted 11-byte SRAM read (`0x3C..0x46`) to capture motor PWM load and current (`6.5 mA` resolution).
* **Optional 40 Hz MJX LED Driver (`mjx_led.hpp` / `mjx_led.cpp`, Priority 3):** Generates the proprietary `40 Hz` pulse-train waveform (`5 ms` or `6 ms` initial pulse selected by `CH4`, followed by `1 ms` low / `3 ms` high pulses) via chained one-shot `IntervalTimer` interrupts without blocking any tasks.
* **Channel 5 (ELRS arming) Controlled SDIO CSV Logger (`sd_logger.hpp` / `sd_logger.cpp`, Priority 2):** Uses Teensy 4.1's native 4-bit SDIO bus (`FIFO_SDIO`), contiguous 10-minute file pre-allocation (`~24 MB` per file), and a 512-byte sector-aligned `RingBuf` to prevent FAT cluster allocation stalls at `1 kHz`:
  * **Disarmed (`CH5 ≤ 1500 µs` or failsafe):** Remains in idle standby with no file open, while steering, throttle, LEDs, and `500 Hz` force telemetry stay active.
  * **Armed (`CH5 > 1500 µs`):** Opens the next sequential `ffb_XXXX.csv` file, logs timestamped ADC, servo current/load, and RC channel values at `1 kHz`, and rolls over automatically every 10 minutes.
  * **Disarming transition:** Drains the remaining queue, flushes `RingBuf`, truncates unused pre-allocated clusters, and closes the file cleanly so power can be removed safely.
* **Bench Diagnostics (`diagnostics.hpp` / `diagnostics.cpp`, Priority 1):** Optional task enabled in `debug` builds (`DEBUG_SERIAL=1`) that prints FreeRTOS stack high-water marks and CRSF packet counters over USB Serial every `5 seconds`.

## PlatformIO Build Environments

The `platformio.ini` configuration provides four build targets to switch between the external reference load cell and the servo's internal current sensor as the live CRSF `0x24` force telemetry source (note that the SD logger records *both* sensors simultaneously regardless of the active telemetry source):

| Environment | Telemetry Source (`CRSF 0x24`) | USB Serial Diagnostics | Intended Use |
| :--- | :--- | :--- | :--- |
| `teensy41_load_cell` *(default)* | External DYZ-100 load cell (`A0`) | Disabled (`DEBUG_SERIAL=0`) | Field runs with load-cell force feedback |
| `teensy41_servo_current` | Signed ST3020 motor current | Disabled (`DEBUG_SERIAL=0`) | Sensorless force feedback using servo current |
| `teensy41_load_cell_debug` | External DYZ-100 load cell (`A0`) | Enabled (`921600` baud) | Bench testing & stack monitoring (load cell) |
| `teensy41_servo_current_debug` | Signed ST3020 motor current | Enabled (`921600` baud) | Bench testing & stack monitoring (servo current) |
