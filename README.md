# Open-Source Force-Feedback RC

An open-source system that brings real-time, tactile **force-feedback (FFB)** to radio-controlled (RC) models using [ExpressLRS](https://www.expresslrs.org/).

[![Printables Collection](https://shields.io/badge/Printables-3D_Models-FA6831?logo=printables&logoColor=white&style=for-the-badge)](https://www.printables.com/@Risto_5877260/collections/4026070)

## Motivation

This project was inspired by [Indeterminate Design's force-feedback RC car video](https://www.youtube.com/watch?v=758vn4TrJ9U). At the time of writing, no commercial RC systems offer force-feedback, and the original creator did not release their source code or CAD files—prompting the development of this open-source alternative.

While the original prototype relied on a dual-ESP32 setup communicating over ESP-NOW, this project is built around **[ExpressLRS](https://www.expresslrs.org/)**, an open-source, high-speed, low-latency radio control link.

## System Overview

Adding FFB to a standard RC setup requires hardware and software modifications on both ends of the link:

* **Model Side (`/model`):** Uses sensors to measure real-time physical loads on the steering mechanism or control surfaces and sends them back via telemetry.
* **Transmitter Side (`/radio`):** Uses an actuator to recreate those forces at the user's fingertips.

<a href="/docs/assets/images/overview_diagram.jpg"><img src="/docs/assets/images/overview_diagram.jpg" width="800" alt="System Overview Diagram"></a>

## Applications Beyond RC Cars

Although the current examples and documentation focus on an RC car, force-feedback is useful for any RC craft where feeling aerodynamic or hydrodynamic loads improves control:

* **Gliders & Airplanes:** Feeling airspeed, stalls, and control-surface buffet.
* **Sailboats:** Feeling rudder loads and wind pressure.
* **Crawlers & Off-Road Vehicles:** Feeling terrain resistance and traction loss.

## Repository Structure

Detailed hardware description, wiring info, setup guides, and source code are split into two main directories:

* [`/model`](./model) — On-vehicle sensors, telemetry setup, and model-side code.
* [`/radio`](./radio) — Transmitter modifications, motor/actuator control, and radio-side code.
