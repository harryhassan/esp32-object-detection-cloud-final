# Arduino Temperature & Humidity Monitor (I2C LCD & Mode Toggle)

> Part of the **ESP32 Object Detection & IoT Final Systems** repository (see `main` for ESP32 object detection).

## Problem Statement
Design an IoT temperature and humidity monitoring system using an **Arduino Uno** and **DHT22** sensor (`D2`), displaying live readings on a **16x2 I2C LCD** (`0x27`) with a push-button mode toggle (`D3`: `NORMAL` 3000 ms vs `ALERT_FAST` 1000 ms polling) and Serial JSON output.

## Project Files
- Firmware Source: [`src/main.cpp`](src/main.cpp)
- PlatformIO Config: [`platformio.ini`](platformio.ini)
