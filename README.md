# ESP32 Object Detection System (7-Segment Display & MQTT Cloud)

Final IoT systems project built with **PlatformIO**, featuring **HC-SR04** ultrasonic object detection, a **common-cathode 7-segment display** counter (`0–9`), and **MQTT JSON** cloud telemetry.

> **Branch Overview:**
> - `main` — **ESP32 Object Detection System** (`HC-SR04` + 7-Segment Display + MQTT JSON Cloud)
> - [`variant/arduino-temp-humidity-lcd`](../../tree/variant/arduino-temp-humidity-lcd) — **Arduino Uno Temperature & Humidity Monitor** (`DHT22` + `16x2 I2C LCD` + Mode Toggle + Serial JSON)

---

## Problem Statement
Design and implement an ESP32-based object detection system that detects the presence of an object within `25 cm` using an **HC-SR04** ultrasonic sensor, displays the detection status and count (`0–9`) on a **7-segment display**, and publishes structured **JSON** detection events to an MQTT cloud topic (`ec435/labfinal/task1/object_detection`).

---

## Hardware Wiring (ESP32 DevKit)
* **HC-SR04 Ultrasonic:** `TRIG -> GPIO 5`, `ECHO -> GPIO 18`
* **Detection Indicator LED:** `GPIO 2` (via `220 Ohm` resistor)
* **Common-Cathode 7-Segment Display:** Segments `a–g` on `GPIO 13, 12, 14, 27, 26, 25, 33` (via `220 Ohm` resistors)

---

## Project Files
- Firmware Source: [`src/main.cpp`](src/main.cpp)
- PlatformIO Config: [`platformio.ini`](platformio.ini)
