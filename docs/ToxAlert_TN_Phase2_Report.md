# ToxAlert TN — Phase 2 Technical Report & Prototype Documentation

**Track:** IEEE TSYP14 Technical Challenge — NEXUS (Public Health & Emergency Monitoring)  
**Submission Phase:** Phase 2: Final Presentation & Prototype (December 2026)  
**Target Deployment:** Gabès Industrial Complex & Chott Esselem Buffer Zone, Tunisia  

---

## Abstract

ToxAlert TN is an offline-first, low-cost toxic gas early-warning system engineered for Tunisian communities living near heavy industrial zones (such as Gabès, Sfax, and Bizerte). The system closes the four failure links in industrial incident response—**Detect, Communicate, Coordinate, and Enable Response**—by combining a two-tier ESP32 sensor grid, edge signal processing with two-node confirmation voting, resilient LoRaWAN/MQTT/GSM communications, and a trilingual (**Arabic, French, English**) tactical GIS command dashboard for Civil Protection (ONPC). In Phase 2, we transitioned from the Phase 1 design into a working physical ESP32 + MQ-135 + 16×2 I2C LCD hardware prototype, dual Wokwi simulation nodes, and a real-time cloud-synchronized GIS dashboard with dynamic 360° radar state indicators, automated alert dispatch, and an embedded voice/text safety assistant.

---

## 1. Problem Statement & Objectives

In industrial cities like Gabès (~400,000 inhabitants), residential neighborhoods, primary schools, and clinics sit immediately adjacent to chemical facilities. Existing monitoring systems rely on sparse, expensive stations ($25,000–$50,000 USD) whose readings rarely reach vulnerable citizens in real time.

ToxAlert TN targets five concrete Phase 2 engineering objectives:
1. **Reliable Edge Detection:** Reject electrical spikes and ambient temperature/humidity drift without false alarms.
2. **Two-Node Confirmation Voting:** Require 2 Sentinel nodes (or 1 Reference node) within 60 seconds before issuing city-wide evacuation sirens.
3. **Resilient Multi-Channel Telemetry:** Maintain local acoustic/visual warnings + SMS fallback even when internet or grid power drops.
4. **Actionable Command View:** Deliver sub-minute situational awareness on a live satellite GIS dashboard for ONPC officers.
5. **Accessible Citizen Response:** Broadcast calm, clear instructions in Arabic, French, and English across SMS, voice calls, and local sirens.

---

## 2. Sensor & Communication Architecture

![System Architecture](diagrams/system_architecture.svg)

### 2.1 Four Functional Layers
1. **Sensing Layer (Two-Tier Grid):**
   - **Sentinel Nodes (×6 per zone):** Low-cost ESP32 DevKit + MQ-135 gas screening sensor (protected by a `10 kΩ / 20 kΩ` voltage divider on `GPIO 34`) + LCD 1602 I2C (`PCF8574` on `GPIO 21/22`) + 3 status LEDs (`GPIO 25/26/27` via `220 Ω`) + high-frequency `2.7/3.1 kHz` buzzer (`GPIO 19`). Designed for dense fence-line and residential coverage (~48.30 TND / $15.60 USD per node in prototype BOM).
   - **Reference Nodes (×2 per zone):** ESP32-WROOM + precision electrochemical cells (SO₂ / NO₂ / CO) + optical PM2.5/PM10 + BME280 (T/RH compensation) + 0.96" OLED (`SSD1306`) + high-lumen strobe + 105 dB siren (~141.80 TND / $45.70 USD per node in prototype BOM).
2. **Edge Processing Layer:**
   - **5-Sample Median Filter:** Insertion sort on GPIO 34 (12-bit ADC, `0–4095`) eliminates transient sensor spikes.
   - **Adaptive EMA Baseline:** `baseline = 0.998 * baseline + 0.002 * raw` updates continuously only in `NORMAL` state and freezes during gas events.
   - **Hysteresis Finite State Machine (FSM):** Transitions smoothly across `NORMAL` (`0x01`), `WATCH` (`0x02`), and `ALARM` (`0x03`), requiring 3 consecutive safe cycles before clearing an alert.
3. **Resilient Communication Layer:**
   - **Field Architecture:** LoRaWAN Class A (EU868, AES-128, 1–3 km range) + gateway local rule engine + SIM800L GSM SMS fallback + 30-day flash buffering.
   - **Phase 2 Live Prototype Link:** Wi-Fi MQTT (`broker.hivemq.com:1883`) streaming JSON payloads on topic `toxalert/tunisia/sector_b` to the dashboard via MQTT over Secure WebSockets (`8884`).
4. **Coordination & Public Action Layer:**
   - **ONPC Tactical GIS Dashboard (`dashboard/index.html`):** Live Esri satellite map of Gabès Sector B, animated ADC speedometer dial, telemetry strip, SLA stopwatch, heartbeat offline/crash detector, and integrated Safety AI Assistant (`chatbot.html`).

---

## 3. Hardware Prototype & Circuit Diagram

![Physical ESP32 + LCD Circuit](diagrams/esp32_lcd_circuit.svg)

### 3.1 Physical Prototype Firmware (`firmware/real_sentinel_lcd/real_sentinel_lcd.ino`)
The physical node runs an upgraded, non-blocking ESP32 Arduino sketch designed specifically for real hardware operation:
- **Auto-Detecting LCD 1602 I2C:** Automatically scans `0x27` and `0x3F` on I²C (`SDA=21, SCL=22`), forces 100 kHz ESP32 pins after `lcd.init()`, and displays synchronized state text (`STATE: SAFE`, `STATE: WATCH`, `STATE: DANGER!`), raw 12-bit ADC value, and Wi-Fi/MQTT status (`NET:OK`).
- **3.3V ADC Voltage Protection:** The MQ-135 `5V` analog output (`AO`) passes through an `R1 = 10 kΩ / R2 = 20 kΩ` resistor divider, safely scaling peak voltage to `≤ 3.33V` on `GPIO 34`.
- **High-Frequency Acoustic Alarm:** Drives `GPIO 19` with a non-blocking alternating `2700 / 3100 Hz` resonant piezo siren (matching piezo acoustic peaks instead of resetting low-frequency PWM in the loop) + optional active-buzzer DC mode (`BUZZER_IS_ACTIVE`).
- **8-Second Warm-Up & Baseline Calibration:** Averages 20 clean MQ-135 samples after warm-up before arming thresholds.
- **Offline-First Responsiveness:** Wi-Fi/MQTT reconnection checks run non-blocking every 5 s so local LEDs, LCD, and buzzer never freeze if connectivity drops.

### 3.2 Pin Mapping Reference

| Peripheral | Pin / Interface | ESP32 GPIO | Purpose |
|---|---|---|---|
| MQ-135 Gas Module | `VCC / GND / AO` via `10kΩ / 20kΩ` divider | `VIN (5V) / GND / GPIO 34` | Safe 3.3V-capped analog gas reading (`0–4095`) |
| LCD 1602 I2C | `VCC / GND / SDA / SCL` | `VIN (5V) / GND / GPIO 21 / GPIO 22` | Synchronized local readout (`SAFE` / `WATCH` / `DANGER!`) & `NET:OK` |
| Green / Yellow / Red LEDs | Anode (+) via `220 Ω` | `GPIO 25 / GPIO 26 / GPIO 27` | Instant local visual state (`SAFE` / `WATCH` / `DANGER!`) |
| Piezo Buzzer | Signal `+` / `-` | `GPIO 19` / `GND` | Loud `2.7/3.1 kHz` alternating alarm siren during `DANGER!` |

---

## 4. Phase 2 Dashboard & Implemented Features

1. **Dynamic 360° Tactical Radar on GPS Map:**
   - Centered on `SENTINEL_01` (`33.9145° N, 10.0880° E`) inside Leaflet, clipped cleanly to the map frame, and color-coded by live state: **Cyan** (`NORMAL`), **Amber** (`WATCH` + 450 m caution plume), and **Red** (`ALARM` + hazard dispersion plume).
2. **Synchronized Two-Node Voting Demonstration:**
   - Single-node elevation raises **WATCH (1/2 Nodes)** without false panic.
   - Simulating a dispersing leak on `Sentinel-02` demonstrates Stage 1 (`WATCH` at `0.0s`) followed by Stage 2 dispersion confirmation at `Sentinel-01` (`ALARM 2/2 Nodes`), swinging the speedometer dial to `2850 ADC` and dispatching trilingual SMS alerts.
3. **Node Heartbeat & Crash Detection:**
   - Monitors node packet timestamps (`NODE_TIMEOUT_MS`) and flags silent/powered-off nodes with an audible/visual offline banner and greyed map marker (`Test Sensor Crash` drill).
4. **Full Localization & Accessibility:**
   - Instant switching across **English**, **Français**, and **العربية (RTL)** plus **🌙 Tactical Dark Mode** and **☀️ High-Contrast Bright Mode**.

---

## 5. Safe Testing & Validation Protocol

| Test Case | Verification Method | Expected Observed Result |
|---|---|---|
| **Safe Gas Surrogate Test** | Place alcohol-based hand sanitizer inside a sealed bag near the MQ-135 sensor | ADC rises cleanly above baseline (`+250` → `WATCH`, `+700` → `DANGER!` / `ALARM`); LCD, LEDs (`25/26/27`), `2.7 kHz` buzzer (`19`), and dashboard radar sync in `< 1 s` |
| **Two-Node Anti-False-Alarm Rule** | Trigger `Simulate Node 2 Leak` on dashboard | Starts in amber `WATCH (1/2 NODES)` before upgrading on second-node dispersion confirmation |
| **Node Crash / Watchdog** | Click `Test Sensor Crash` or unplug ESP32 | Missing heartbeat triggers `NODE OFFLINE: SENTINEL_01` banner and marks node offline on map |
| **Offline Local Continuity** | Disconnect Wi-Fi hotspot while exposing sensor | Local LEDs (`GPIO 25/26/27`) and LCD 1602 I2C continue working without interruption |

---

## 6. Project & Entrepreneurship Methodologies

### 6.1 Engineering & Project Management
- **Agile Iterative Delivery:** Two-week sprints with tracked GitHub backlog, transitioning from Phase 1 architecture & simulation (`Wokwi`) to Phase 2 physical ESP32 hardware and live dashboard integration.
- **Systems Engineering (V-Model / MBSE):** Traceable requirements `R1–R10` (latency $\le 1\text{ min}$ Reference / $< 60\text{ s}$ SMS SLA, $72\text{ h}$ solar+LiFePO4 autonomy, $30\text{ min}$ field swap) verified against prototype tests.
- **Risk Management (FMEA & ISO 31000):** Mitigates missed events (heartbeat watchdog), false alarms (two-node voting + hysteresis), and backhaul loss (GSM fallback + flash buffer).

### 6.2 Entrepreneurship, BOM & Business Model
- **Lean Canvas & Value Proposition:** Replaces $25,000–$50,000 USD proprietary stations with an open, locally maintainable **$185 USD (~573 TND)** 8-node prototype BOM (see [hardware_components_and_costs.md](../hardware_components_and_costs.md)).
- **Revenue Model (B2G & B2B):** Municipal/ONPC zone package at **5,500 TND** initial installation + **1,800 TND/year** service & calibration contract (39% Year-1 gross margin).
- **Market Opportunity (Tunisia):** 6 priority industrial governorates × 5–10 zones = **30–60 addressable zones** (165,000–330,000 TND initial market), reaching financial break-even in **Year 4**.
- **SDG & Ethical Alignment:** Directly advances **SDG 3** (Health), **SDG 11** (Resilient Cities), **SDG 9** (Infrastructure), **SDG 13**, and **SDG 17**, complying with Tunisian **Organic Law 2004-63** for opt-in encrypted citizen alerts.
