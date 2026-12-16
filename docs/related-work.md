[← Back to main README](../README.md)

# Related Work

Below is an overview of existing projects, hardware, and commercial systems exploring similar concepts in RC force feedback, force sensing, and haptic actuation.

## Contents

* [Complete RC Force-Feedback Systems](#complete-rc-force-feedback-systems)
* [Force Sensing & Telemetry Actuators](#force-sensing--telemetry-actuators)
* [Actuated Transmitter Controls & Sim Hardware](#actuated-transmitter-controls--sim-hardware)
  
## Complete RC Force-Feedback Systems

* **[Force-Feedback System for an RC Car](https://hackaday.com/2024/08/06/rc-car-gets-force-feedback-steering/)** by *Indeterminate Design*.  
  Prior to this project, this was the most feature-complete force-feedback system built for RC vehicles to the best of my knowledge. It uses a bi-directional load cell on the car's steering linkage and dual-core ESP32 microcontrollers communicating over ESP-NOW. However, it never materialized into a commercial product, and full design files or schematics were never released for DIY builders to replicate.
* **[Open-Source Force-Feedback RC System Experimentation](https://github.com/kilrah/ossfbrc-experimentation)** by *Kilrah*.  
  Building upon this project as a foundation, this experimental repository explores alternative hardware and protocol extensions for RC force feedback. Specifically, it integrates a Microsoft SideWinder Force Feedback 2 PC joystick on the control side, tests Waveshare SC-series smart servos for actuation and sensing, and extends the CRSF 0x24 Force telemetry frame to carry additional force-feedback data.
  
## Force Sensing & Telemetry Actuators

* **[F-Servos](https://lamat.me/f-servo/fservo.html)** by *Aleksey Zaitsevsky*.  
  Aleksey experimented with various force-sensing principles and documented them extensively on his [YouTube channel](https://www.youtube.com/@ZaitsevskyA). While originally relevant to RC applications, his commercial realization has since pivoted toward industrial automation and robotics.
* **[Force-Feedback Servos (RTMCS2)](https://hackaday.com/2015/12/15/feeling-force-through-a-servo/)** by *WolfTronix*.  
  An early bilateral force-feedback experiment modifying standard hobby servos with a miniature magnet and an analog Hall-effect sensor built into the servo arm/frame to measure external load, allowing two chained servos to mirror each other's positions and forces.
* **[Linkshox](https://linkshox.com/product.php?product_id=2)** *(Serbia)*.  
  A commercially available 2.4 GHz system designed to drive an RC car using a standard PC force-feedback steering wheel. It measures real-time mechanical steering loads via a custom adjustable force sensor installed inline with the car's steering linkage (demonstrated starting at [3:20 in their setup tutorial](https://youtu.be/m4srlfdFNvQ?t=200)).
* **[3D-Printed Hall-Effect Load Cells](https://hackaday.io/project/164194-rc-plane-force-feedback-system)** by *Matt Dombroski*.  
  Building upon WolfTronix's Hall-effect sensing approach for a fixed-wing RC plane force-feedback concept, these custom 3D-printed flexures use an Allegro A1304 Hall-effect sensor and a miniature neodymium magnet to measure structural deflection. Although intended for both the aircraft and transmitter, the author primarily applied them to measure pilot forces on a dual-axis gimbal.
* **[mightyZAP 12Lf Force Control Mini Linear Servo](https://mightyzap.com/en/linear-actuator-intro/12lf-servo-series/)**.  
  A compact commercial linear actuator capable of reporting live current consumption (and thus estimated load) over a TTL or RS-485 bus.
* **[Volz DA 15-N / DA 22 Series Servos](https://www.volz-servos.com/actuators/detail/da-15-n-ht/)**.  
  Industrial-grade brushless UAV actuators capable of reporting real-time current consumption, position, and temperature over DroneCAN or RS-485.
* **[Hacker DITEX TD Series Servos](https://www.hacker-motor.com/daten/kataloge/DITEX-Katalog-Web-10-2018.pdf)**.  
  High-voltage digital RC servos capable of reporting motor current and load telemetry alongside position, voltage, and temperature (not to be confused with the newer Hacker DITEX EL Series, which omits telemetry support). However, their telemetry communication rate is limited to just 57.6 kBaud, which is too slow for high-frequency, real-time haptic and force-feedback loops.
* **[Feetech STS Series Serial Bus Servos](https://www.feetechrc.com/sts_ttl_series%20servo)**.  
  Programmable serial bus servos with magnetic encoders capable of reporting real-time motor current, load, position, speed, voltage, and temperature over a half-duplex TTL bus.
* **[Waveshare ST Series Serial Bus Servos](https://www.waveshare.com/product/robotics/motors-servos/servos.htm)**.  
  Magnetic-encoder serial bus servos (such as the ST3020 used in this project) offering real-time telemetry feedback for current, load, position, speed, voltage, and temperature over a UART serial bus.
* **[Waveshare SC Series Serial Bus Servos](https://www.waveshare.com/product/robotics/motors-servos/servos.htm)**.  
  Budget serial bus servos (such as the SC09 and SC15) that report a load parameter over UART, though they lack internal hardware current sensing and therefore only estimate load rather than measuring physical motor current.
* **[PIT SimBridge V2](https://pitlabsracing.com/pit-simbridge-v2)** by *PITLabs Racing*.  
  An ExpressLRS-based bridge that allows driving hobby-grade RC cars with commercial sim wheels (including a PC-less mode for Logitech and Moza bases). Rather than measuring actual mechanical loads at the steering linkage, its onboard receiver uses an IMU to transmit chassis bumps, slides, and cornering motion back to the wheel—making it a motion-telemetry synthesis system rather than true bilateral force feedback.
																																	
## Actuated Transmitter Controls & Sim Hardware

* **[OS-RC Project](https://www.youtube.com/@OsrcSystem)** by *Demetris Rouslan Zavorotnitsienko*.  
  The only motorized dual-stick RC transmitter development I am aware of. It used piezoelectric motors to actuate the gimbals alongside [HEDS-5120](https://www.aterm.cz/Document/HEDS5120.pdf) optical encoder discs for position feedback. Because those encoders max out at 512 counts per revolution, a typical 60° RC stick throw yields a coarse resolution of roughly ±43 steps (≈85 counts total), and the piezo motors lacked the torque to resist human finger pressure. The project was eventually discontinued.
* **[Milantec RC-Style Force-Feedback Controller](https://milantec.com/dev/)** *(Denmark)*.  
  A portable sim-racing controller concept shaped like a pistol-grip RC transmitter, currently under active development. Alongside a force-feedback steering wheel, it features a dedicated motor on the throttle/brake trigger to simulate variable centering spring preload, ABS brake lock-up pulses, and engine RPM vibrations.
* **[FFB Pistol Grip Game Controller](https://www.youtube.com/watch?v=MwuTVCoU8YM)** by *Jason Winfield*.  
  A DIY 3D-printed pistol-grip sim-racing controller using a quadrature-encoded DC motor and an L298N/MX1508 H-bridge driven by an Arduino Leonardo. It runs on *Miloš Ranković*'s open-source [Arduino-FFB-wheel](https://github.com/ranenbg/Arduino-FFB-wheel) firmware and [Arduino-FFB-gui](https://github.com/ranenbg/Arduino-FFB-gui) configuration tool.
* **[OpenFFBoard](https://github.com/Ultrawipf/OpenFFBoard)** by *Ultrawipf*.  
  An open-source universal force-feedback firmware and STM32/TMC4671 hardware ecosystem originally built for DIY direct-drive sim racing wheels and flight controls, which has also been adapted by community builders for custom pistol-grip, RC-style force-feedback controllers [1](https://www.printables.com/model/1172877-rc-style-openffboard-controller-with-rmd-l5005), [2](https://www.printables.com/model/1074755-rc-style-ffb-controller).
* **Commercial & Open-Source Simulator Force-Feedback Bases**.  
  While designed for PC flight and racing simulation rather than wireless RC telemetry, several desktop FFB platforms provide valuable mechanical and firmware benchmarks—including the [VIRPIL ATLAS](https://eu.virpil-controls.com/products/atlas-ffb-base), [VPforce Rhino](https://vpforce.eu/), [FFBeast](https://ffbeast.github.io/) (open-source), [MOZA Racing AB6 / AB9 / AY210](https://mozaracing.com/), [WinCTRL Cyber Taurus](https://winctrl.com/mobileview/goods-details.html?id=5965), and [Logitech TRUEFORCE](https://www.logitechg.com/de-de/discover/technology/trueforce) wheels.
