# ToxAlert TN: Next-Generation Early Warning & Toxic Gas Detection System

[![TSYP14 Technical Challenge](https://img.shields.io/badge/TSYP14-NEXUS%20Technical%20Challenge-blue.svg)](https://tsyp.ieee.tn/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Target: Gabès](https://img.shields.io/badge/Deployment-Gab%C3%A8s%2C%20Tunisia-red.svg)](#)
[![Simulation: Wokwi](https://img.shields.io/badge/Simulation-Wokwi%20ESP32-green.svg)](https://wokwi.com)

> **ToxAlert TN** is an offline-first, low-cost early-warning network for toxic industrial gas leaks ($\text{SO}_2$, $\text{NO}_2$, $\text{CO}$, and particulate smoke). Designed for industrial hotspots in Tunisia (e.g., Gabès, Sfax, Bizerte), the system provides sub-minute edge hazard detection, local LCD 1602 I2C + tri-color LED indicators, dashboard sirens, and trilingual SMS/voice evacuation alerts to Civil Protection (ONPC) and vulnerable communities.

---

## System Architecture

![System Architecture](docs/diagrams/system_architecture.svg)

See [docs/architecture.md](docs/architecture.md) for detailed pinouts, communication schemas, and 72-hour solar + LiFePO4 autonomy calculations, and [docs/ToxAlert_TN_Phase2_Report.md](docs/ToxAlert_TN_Phase2_Report.md) for the complete Phase 2 Technical Report.

---

## Repository Structure

```text
toxalert/
├── firmware/
│   ├── real_sentinel_lcd/          # Physical hardware ESP32 + MQ-135 (10k/20k divider) + LCD 1602 I2C + Buzzer
│   │   ├── real_sentinel_lcd.ino   # GPIO 34 ADC, GPIO 25/26/27 LEDs, GPIO 19 Buzzer, GPIO 21/22 LCD, MQTT
│   │   └── libraries.txt           # PubSubClient, LiquidCrystal I2C
│   ├── sentinel_node/              # Wokwi screening node simulation
│   │   ├── sentinel_node.ino       # Edge FSM, median filter, adaptive baseline
│   │   ├── diagram.json            # Wokwi circuit definition
│   │   └── libraries.txt           # PubSubClient
│   └── reference_node/             # Wokwi high-precision confirmation station
│       ├── reference_node.ino      # OLED SSD1306 renderer, strobe light, siren
│       ├── diagram.json            # Wokwi OLED circuit wiring
│       └── libraries.txt           # PubSubClient, Adafruit SSD1306, Adafruit GFX
├── dashboard/
│   ├── index.html                  # Standalone GIS Command Dashboard (Leaflet + MQTT)
│   └── chatbot.html                # Trilingual Voice/Text Safety AI Assistant
├── docs/
│   ├── architecture.md             # Sensor, communication & power architecture
│   ├── ToxAlert_TN_Phase2_Report.md
│   ├── ToxAlert_TN_Phase2_Report.html
│   └── diagrams/
│       ├── system_architecture.svg
│       └── esp32_lcd_circuit.svg
├── hardware_components_and_costs.md
├── hardware_components_and_costs.html
├── dashboard.html                  # Root mirror of tactical GIS dashboard
├── chatbot.html                    # Root mirror of Safety AI Assistant
├── server.js                       # Local HTTP server (port 5000)
├── start_server.bat                # One-click Windows launcher
└── LICENSE
```

---

## Quick Start & Demo Guide

### 1. Physical Hardware Prototype (ESP32 + MQ-135 + 16×2 I2C LCD)
1. Open [firmware/real_sentinel_lcd/real_sentinel_lcd.ino](firmware/real_sentinel_lcd/real_sentinel_lcd.ino) in Arduino IDE.
2. Install **PubSubClient** and **LiquidCrystal I2C** via Library Manager.
3. Update `WIFI_SSID` and `WIFI_PASS` with your Wi-Fi / phone hotspot credentials.
4. Wire your ESP32 as shown in [docs/diagrams/esp32_lcd_circuit.svg](docs/diagrams/esp32_lcd_circuit.svg) and click **Upload**.

### 2. Run in Wokwi Simulation (No Physical Hardware Required)
1. Open [Wokwi ESP32 Simulator](https://wokwi.com).
2. Paste `firmware/sentinel_node/diagram.json` into `diagram.json` and `firmware/sentinel_node/sentinel_node.ino` into `sketch.ino`.
3. Add `PubSubClient` in Library Manager and click **Play**.

### 3. Launch the Civil Protection GIS Dashboard
1. Double-click `start_server.bat` (or run `node server.js` and open `http://localhost:5000/dashboard`).
2. Toggle **Dark Tactical Mode / Bright Mode** and switch between **EN / FR / العربية**.
3. Expose the MQ-135 to safe hand-sanitizer vapor (or slide the Wokwi potentiometer) to see live `NORMAL` (Cyan) $\rightarrow$ `WATCH` (Amber) $\rightarrow$ `ALARM` (Red) telemetry, 360° GIS radar, and trilingual citizen SMS alerts.

---

## NEXUS TSYP14 Technical Challenge Targets
* **Autonomous Runtime:** $\ge 72\text{ hours}$ without sun ($3.2\text{ V}, 6\text{ Ah LiFePO4}$).
* **Detection Latency:** $\le 1\text{ minute}$ (Reference) / $\le 5\text{ minutes}$ (Sentinel).
* **Alert Delivery SLA:** $\le 60\text{ seconds}$ to registered recipients.
* **Prototype Grid BOM:** $\approx \$185\text{ USD}$ ($\sim 573\text{ TND}$) for an 8-node sector grid.
