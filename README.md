# ToxAlert TN: Next-Generation Early Warning & Toxic Gas Detection System

[![TSYP14 Technical Challenge](https://img.shields.io/badge/TSYP14-NEXUS%20Technical%20Challenge-blue.svg)](https://tsyp.ieee.tn/)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](https://opensource.org/licenses/MIT)
[![Target: Gabès](https://img.shields.io/badge/Deployment-Gabès%2C%20Tunisia-red.svg)](#)
[![Simulation: Wokwi](https://img.shields.io/badge/Simulation-Wokwi%20ESP32-green.svg)](https://wokwi.com)

> **ToxAlert TN** is an offline-first, low-cost early-warning network for toxic industrial gas leaks ($SO_2$, $NO_2$, $CO$, and particulate smoke). Designed specifically for industrial hot-spots in Tunisia (e.g., Gabès, Sfax, Bizerte), the system provides sub-minute edge hazard detection, autonomous acoustic sirens, and trilingual SMS/voice evacuation alerts to civil protection authorities and vulnerable communities.

---

## 🌟 System Architecture

```
[ Two-Tier Sensor Grid ]
   ├── Sentinel Nodes (Dense low-cost screening: MQ-135, BME280, 3-color LEDs, Siren)
   └── Reference Nodes (Electrochemical SO2/NO2 confirmation, OLED, Strobe)
              │
              ▼ [LoRaWAN 868 MHz / MQTT Telemetry]
   ┌────────────────────────────────────────────────────────┐
   │             Edge Gateway & Voting Coordinator          │
   │  - Two-Node Rule: 2 Sentinels OR 1 Reference = ALARM   │
   │  - Autonomous GSM Fallback: SMS sent even without net  │
   └──────────────────────────┬─────────────────────────────┘
                              │
              ┌───────────────┴───────────────┐
              ▼                               ▼
 [ Live Tactical GIS Dashboard ]     [ Citizen SMS / Voice Call ]
  - Leaflet GPS satellite map         - Arabic, French & English
  - Dynamic yellow & red plume        - Priority school & clinic
  - ONPC Duty Officer Acknowledge       automated calls
```

---

## 📁 Repository Structure

```
toxalert/
├── firmware/
│   ├── sentinel_node/          # Low-cost screening node
│   │   ├── sentinel_node.ino   # Edge FSM, median filter, adaptive baseline
│   │   ├── diagram.json        # Wokwi circuit definition
│   │   └── libraries.txt       # Dependencies
│   └── reference_node/         # High-precision confirmation station
│       ├── reference_node.ino  # OLED screen renderer, strobe light, siren
│       ├── diagram.json        # Wokwi OLED circuit wiring
│       └── libraries.txt       # Adafruit SSD1306, PubSubClient
├── dashboard/
│   └── index.html              # Standalone GIS Command Dashboard (Leaflet + MQTT)
├── docs/
│   └── architecture.md         # Detailed hardware & power autonomy calculations
└── README.md
```

---

## 🚀 Quick Start & Simulation

### 1. Run the Sentinel Node in Wokwi
1. Open [Wokwi ESP32 Simulator](https://wokwi.com).
2. Copy `firmware/sentinel_node/diagram.json` into the `diagram.json` tab.
3. Paste `firmware/sentinel_node/sentinel_node.ino` into `sketch.ino`.
4. Add `PubSubClient` to the Library Manager and click **Play ▶**.

### 2. Launch the Civil Protection Dashboard
1. Open `dashboard/index.html` in any modern web browser (Chrome, Edge, Firefox).
2. The dashboard connects via WebSockets to `broker.hivemq.com` on topic `toxalert/tunisia/sector_b`.
3. Switch between **☀️ Bright Mode** and **🌙 Dark Tactical Mode**.
4. Toggle between English, Français, and العربية.
5. Turn the potentiometer in Wokwi $\rightarrow$ Watch the yellow caution zone and red danger plume appear over the satellite map of Gabès in real time!

---

## 🔬 Edge Processing Highlights
* **Median Noise Rejection:** 5-sample insertion-sort filter eliminates transient ADC electrical spikes.
* **Slow Adaptive Baseline:** Exponential Moving Average ($EMA$) tracks temperature and humidity baseline drift while freezing during gas release events.
* **Hysteresis Recovery:** Requires 3 consecutive safe cycles below threshold before clearing an alarm to prevent relay/alarm flickering.
* **Dynamic Duty-Cycle Reporting:** Normal screening every 2.5s, accelerating to 800ms during emergencies.

---

## 🤝 NEXUS TSYP14 Technical Challenge
Developed for the **IEEE TSYP14 Technical Challenge - NEXUS Track (Public Health & Emergency Monitoring)**.
* **Target Autonomous Runtime:** $\ge 72\text{ hours}$ without sun ($3.2\text{V}, 6\text{Ah LiFePO4}$).
* **Detection Latency:** $\le 1\text{ minute}$ (Reference) / $\le 5\text{ minutes}$ (Sentinel).
* **Delivery SLA:** $\le 60\text{ seconds}$ to registered recipients.

---

## 📄 License
* Software: [MIT License](LICENSE)
* Hardware Designs: CERN-OHL-P v2
