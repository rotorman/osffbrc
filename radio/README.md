[← Back to main README](../README.md)

# Radio-Side Setup

The <a href="https://radiomasterrc.com/products/mt12-surface-radio-controller">RadioMaster MT12</a> pistol-grip transmitter — designed primarily for surface RC models — can be modified to house an <a href="https://iflight-rc.eu/en/products/ipower-gm3506-gimbal-motor-with-encoder">iFlight iPower GM3506 gimbal motor with an AS5048A magnetic encoder</a>.

From left to right, the image below shows the mechanical steering components:
1. **iFlight iPower GM3506** brushless gimbal motor
2. **AS5048A magnetic encoder** mounted to the MT12 steering wheel housing
3. **Custom 3D-printed wheel hub** (printed in silver PETG)
4. **Stock MT12 foam steering wheel grip**

<a href="/docs/assets/images/steering_wheel.jpg"><img src="/docs/assets/images/steering_wheel.jpg" width="720"></a>

<a href="/docs/assets/images/radio_wiring.png"><img src="/docs/assets/images/radio_wiring.png" height="800"></a>

## Contents

* [Mechanical Assembly Stages](#mechanical-assembly-stages)
* [Electronics & Wiring](#electronics--wiring)
  * [Core Hardware](#core-hardware)
  * [Internal Mounting & Power](#internal-mounting--power)
  * [Teensy 4.0 Pinout](#teensy-40-pinout)
* [EdgeTX Configuration](#edgetx-configuration)
* [Radio-Side Firmware Architecture](#radio-side-firmware-architecture)
* [Calibration & Live Serial Tuning](#calibration--live-serial-tuning)
  * [First-Time Sensor Alignment](#first-time-sensor-alignment)
  * [Live Serial Tuning (SimpleFOC Commander)](#live-serial-tuning-simplefoc-commander)

---

## Mechanical Assembly Stages

<a href="/docs/assets/images/mt12_steering_01.jpg"><img src="/docs/assets/images/mt12_steering_01.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_02.jpg"><img src="/docs/assets/images/mt12_steering_02.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_03.jpg"><img src="/docs/assets/images/mt12_steering_03.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_04.jpg"><img src="/docs/assets/images/mt12_steering_04.jpg" height="200"></a>

* **3D-Printable Wheel Hub:** Download the adapter for mounting the MT12 steering grip onto the GM3506 motor in 3MF format: <a href="https://www.printables.com/model/1965556-steering-wheel-hub-for-iflight-gm3506-and-radiomas">GM3506_MT12_steering_wheel_hub.3mf</a>

---

## Electronics & Wiring

### Core Hardware
* **Motor Driver:** <a href="https://www.makerfabs.com/simplefocmini.html">SimpleFOC Mini v2.3</a>. Compared to the <a href="https://docs.simplefoc.com/mini_v1_connect_hardware">SimpleFOC Mini v1.0</a> used in the original setup by `Indeterminate Design`, the v2.3 revision operates down to **5 V** (instead of 8 V). This allows the force-feedback hardware to run directly off the MT12's standard 2S LiPo battery without a step-up converter.
* **Force-Feedback Controller:** <a href="https://www.pjrc.com/store/teensy40.html">Teensy 4.0</a>. It taps directly into the internal ExpressLRS RF module's serial line (`1.875 Mbaud`) to sniff incoming CRSF telemetry frames with minimal latency, while feeding the steering angle from the AS5048A encoder back into the radio via its `AUX1` S.BUS trainer input.

<a href="/docs/assets/images/mt12_steering_05.jpg"><img src="/docs/assets/images/mt12_steering_05.jpg" height="200"></a>

### Internal Mounting & Power
Both the Teensy 4.0 and SimpleFOC Mini v2.3 mount inside the MT12 housing using custom 3D-printed brackets (a three-part model shown in gray below):

<a href="/docs/assets/images/mt12_steering_06.png"><img src="/docs/assets/images/mt12_steering_06.png" height="200"></a>

* **3D-Printable PCB Brackets:** Download the mounting brackets in 3MF format: <a href="https://www.printables.com/model/1965570-teensy-40-and-simplefoc-mini-v23-mount-for-radioma">MT12_PCB_mounts.3mf</a>

**Electronics Installation Stages:**

<a href="/docs/assets/images/mt12_steering_07.jpg"><img src="/docs/assets/images/mt12_steering_07.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_08.jpg"><img src="/docs/assets/images/mt12_steering_08.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_09.jpg"><img src="/docs/assets/images/mt12_steering_09.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_10.jpg"><img src="/docs/assets/images/mt12_steering_10.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_11.jpg"><img src="/docs/assets/images/mt12_steering_11.jpg" height="200"></a>

**Power Tap:** Power for the SimpleFOC driver board is tapped directly from the 2S LiPo positive rail **downstream of the MT12's power-enabling MOSFETs**. This ensures the force-feedback electronics power on and off automatically with the transmitter.

<a href="/docs/assets/images/mt12_steering_12.jpg"><img src="/docs/assets/images/mt12_steering_12.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_13.jpg"><img src="/docs/assets/images/mt12_steering_13.jpg" height="200"></a>
<a href="/docs/assets/images/mt12_steering_14.jpg"><img src="/docs/assets/images/mt12_steering_14.jpg" height="200"></a>

### Teensy 4.0 Pinout

| Teensy 4.0 Pin | Signal / Direction | Connected Peripheral | Notes |
| :--- | :--- | :--- | :--- |
| **Pin 0 (`RX1`)** | UART In (`1,875,000` baud) | Internal ExpressLRS module `TX` | Sniffs incoming CRSF telemetry (`0x24` Force frames) |
| **Pin 4 (`PWM1`)** | PWM Out (`25 kHz`) | SimpleFOC Mini v2.3 `IN1` | Phase A PWM (FlexPWM-aligned) |
| **Pin 5 (`PWM2`)** | PWM Out (`25 kHz`) | SimpleFOC Mini v2.3 `IN2` | Phase B PWM (FlexPWM-aligned) |
| **Pin 6 (`PWM3`)** | PWM Out (`25 kHz`) | SimpleFOC Mini v2.3 `IN3` | Phase C PWM (FlexPWM-aligned) |
| **Pin 7 (`EN`)** | Digital Out | SimpleFOC Mini v2.3 `EN` | Driver enable control |
| **Pin 8 (`TX2`)** | UART Out (`100,000` baud, `8E2`) | RadioMaster MT12 `AUX1 RX` | S.BUS trainer output (`~143 Hz`) |
| **Pin 10 (`CS`)** | SPI Out | AS5048A Encoder `CS` | SPI chip select |
| **Pin 11 (`MOSI`)** | SPI Out | AS5048A Encoder `MOSI` | SPI data out |
| **Pin 12 (`MISO`)** | SPI In | AS5048A Encoder `MISO` | SPI data in |
| **Pin 13 (`SCK`)** | SPI Out | AS5048A Encoder `SCK` | SPI clock |
| **Pin 17 (`A3`)** | Analog In (`0–3.3 V`) | SimpleFOC Mini v2.3 `Vin/11` | Monitors 2S LiPo supply voltage (`1/11` divider) |

**Completed Assembly:**

<a href="/docs/assets/images/mt12_steering_15.jpg"><img src="/docs/assets/images/mt12_steering_15.jpg" height="200"></a>

---

## EdgeTX Configuration

Because the original mechanical steering potentiometer is replaced by the GM3506 motor and AS5048A encoder, the RadioMaster MT12 must be configured to read the steering axis from the `AUX1` S.BUS trainer port.

> **Firmware Versions Tested:** EdgeTX `v3.1-dev` (<a href="https://github.com/rotorman/edgetx/tree/crsf_force">custom fork with CRSF 0x24 "Force" frame support</a>) with the internal ExpressLRS RF module flashed to ExpressLRS `v4.1.0`.

1. Navigate to **SYSTEM → HARDWARE → AUX1** and set the port mode to **`SBUS Trn Inv`**.
2. Navigate to **MODEL → SETUP → Trainer mode** and select **`Master/Serial`**.
3. Navigate to **MODEL → INPUTS → ST (Steering)**, edit the input line, and change **Source** to **`TR1`** (Trainer Channel 1).

---

## Radio-Side Firmware Architecture

Under `/radio`, you will find a <a href="https://code.visualstudio.com/">Visual Studio Code</a> + <a href="https://platformio.org/">PlatformIO</a> project targeting the Teensy 4.0 and built on <a href="https://github.com/simplefoc/Arduino-FOC/">Arduino SimpleFOC v2.4.0</a>. The control pipeline is organized into modular components under `include/` and `src/`:

* **FOC Motor Control (`motor_ctrl.hpp` / `motor_ctrl.cpp`)**
  * Drives the 11-pole-pair GM3506 in direct voltage torque mode (`TorqueControlType::voltage`) at `25 kHz` PWM, using a `10 ms` velocity low-pass filter (`LPF_velocity.Tf = 0.01f`) for smooth damping.
  * Runs a 1-second gentle position-mode homing routine (`MotionControlType::angle`) on startup to center the steering wheel before switching to torque mode.
* **Force-Feedback Engine (`ffb_engine.hpp` / `ffb_engine.cpp`)**
  * **Telemetry force:** Scales incoming CRSF force values up to `±MAX_FFB_VOLTAGE` and suppresses outward torque when the wheel reaches its `±50°` steering limits.
  * **Viscous damping & center spring:** Applies continuous rotational damping for natural wheel inertia, paired with a subtle return-to-center spring and a smooth `tanhf()` boost to overcome static motor cogging near center.
  * **Virtual endstops & current protection:** Enforces firm spring-damper virtual walls beyond `±50°` and clamps total motor voltage to `±6.0 V` (`~1.1 A` across the `5.6 Ω` GM3506 windings) to protect both the motor and driver board.
* **CRSF Telemetry Sniffer (`crsf_telem.hpp` / `crsf_telem.cpp`)**
  * Runs a non-blocking, byte-by-byte parser on `Serial1` (`1.875 Mbaud`) to unpack custom `0x24` Force frames (`int16_t` range `-2048` to `+2047`).
  * Enforces a `150 ms` failsafe timeout that zeroes motor torque if telemetry packets stop arriving.
* **S.BUS Trainer Output (`sbus_out.hpp` / `sbus_out.cpp`)**
  * Maps the normalized `±50°` steering shaft angle to standard 11-bit S.BUS Channel 1 (`172..1811`, centered at `992`).
  * Transmits 25-byte inverted S.BUS (standard UART polarity) frames on `Serial2` every `7 ms` (`~143 Hz`).
* **Battery Protection (`power.hpp` / `power.cpp`)**
  * Samples the `Vin/11` analog divider on `A3` to continuously update the SimpleFOC driver voltage limit.
  * Disables motor output if the 2S LiPo pack drops below `6.6 V` so the transmitter remains safely powered.

---

## Calibration & Live Serial Tuning

### First-Time Sensor Alignment
On a fresh hardware build, set `RUN_FOC_CALIBRATION = true` in `include/config.hpp`. On boot, the firmware will run an automatic sensor alignment and print the detected `SENSOR_DIRECTION` and `ZERO_ELECTRIC_ANGLE` values to the USB serial console. Hardcode these values back into `config.hpp` for instant startup on future power cycles.

### Live Serial Tuning (SimpleFOC Commander)
For real-time haptic tuning without reflashing, connect to the Teensy 4.0 over USB Serial at **`921600` baud** (with **Newline `\n`** line endings):

| Command | Description | Example |
| :--- | :--- | :--- |
| `H` | Print the serial command cheat sheet | `H` |
| `D<val>` | Read or set wheel viscous damping (`V/(rad/s)`) | `D0.08` |
| `S<val>` | Read or set return-to-center spring (`V/rad`) | `S1.2` |
| `W<val>` | Read or set virtual wall stiffness (`V/rad`) | `W45.0` |
| `C` | Run live FOC sensor calibration and re-center the wheel | `C` |
| `M<subcmd>` | Access SimpleFOC motor configuration & monitoring | `MC` (toggle monitor), `MD0` (disable), `MLU4.5` (limit `4.5 V`) |

After you have found optimal values for your setup, remember to hardcode these values back into `config.hpp`!
