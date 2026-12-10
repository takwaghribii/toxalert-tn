# ToxAlert TN — System, Sensor & Communication Architecture

**Event:** IEEE TSYP14 Technical Challenge — NEXUS Track  
**Target Sector:** Gabès Industrial Complex & Chott Esselem Buffer Zone (Tunisia)

---

## 1. End-to-End Architecture Overview

ToxAlert TN bridges the four failure links in industrial emergency response (**Detect → Communicate → Coordinate → Enable Response**) through a two-tier offline-first architecture:

```mermaid
flowchart LR
  subgraph S["1. Two-Tier Sensing & Edge"]
    SN["Sentinel Nodes (x6)<br/>ESP32 + MQ-135 + 16x2 LCD<br/>Median Filter + EMA + FSM"]
    RN["Reference Nodes (x2)<br/>ESP32 + SO2/NO2/CO + BME280<br/>OLED + Strobe + 105 dB Siren"]
  end

  subgraph C["2. Resilient Comms & Voting"]
    LINK["LoRaWAN EU868 (1-3 km)<br/>or Wi-Fi MQTT (Prototype)"]
    GW["Edge Voting Coordinator<br/>2 Sentinels OR 1 Reference (60s)<br/>30-Day Flash + SIM800L GSM"]
  end

  subgraph R["3. Coordination & Public Alert"]
    DASH["ONPC Tactical GIS Dashboard<br/>Esri Satellite Map + 360 Radar<br/>Speedometer + SLA Stopwatch"]
    SMS["Trilingual Alerts (&lt; 60s)<br/>AR / FR / EN SMS &amp; Voice<br/>Schools, Clinics &amp; Residents"]
  end

  SN --> LINK
  RN --> LINK
  LINK --> GW
  GW --> DASH
  GW --> SMS
```

Visual diagram files ready for slides and documentation:
- [System & Communication Architecture SVG](diagrams/system_architecture.svg)
- [Physical ESP32 + MQ-135 + 16x2 I2C LCD Circuit SVG](diagrams/esp32_lcd_circuit.svg)

---

## 2. Two-Tier Sensor Layer & Edge DSP

| Tier | Hardware | Role | Sampling & Edge Logic |
|---|---|---|---|
| **Sentinel Nodes (×6)** | ESP32 DevKit V1, MQ-135 (`10k/20k` divider $\rightarrow$ `GPIO 34`), LCD 1602 I2C, 3× LEDs (`GPIO 25/26/27`), Buzzer (`GPIO 19`) | Dense low-cost fence-line & neighborhood screening | 5-sample insertion-sort median filter, adaptive EMA baseline (`0.998 * base + 0.002 * raw` only in `NORMAL`), hysteresis recovery (3 cycles) |
| **Reference Nodes (×2)** | ESP32-WROOM, Electrochemical SO₂/NO₂/CO, PM2.5/PM10, BME280, OLED SSD1306, Strobe, 105 dB Siren | High-specificity confirmation near source & housing | Temperature/humidity compensation, 30 s fast sampling, local audiovisual warning |

### Edge Finite State Machine (FSM)
1. **`NORMAL` (`0x01 Standby`)**: `excess <= THRESHOLD_WATCH` (default `250` ADC). Adaptive EMA tracks slow ambient drift. Cyan radar on GIS dashboard; green LED (`GPIO 25`) + LCD `STATE: SAFE`.
2. **`WATCH` (`0x02 Pre-Alert`)**: `excess > 250` ADC. Freezes baseline adaptation so the leak does not get absorbed as "normal". Amber radar + amber caution zone plume (`450 m`) on GIS map; yellow LED (`GPIO 26`) + LCD `STATE: WATCH`.
3. **`ALARM` (`0x03 Critical`)**: `excess > 700` ADC (or confirmed via Two-Node rule). Red radar + red hazard plume + red LED (`GPIO 27`) + LCD `STATE: DANGER!` + `2.7/3.1 kHz` piezo buzzer (`GPIO 19`) + dashboard siren + trilingual SMS (`< 60 s`).

---

## 3. Physical ESP32 + LCD 1602 I2C Wiring (`real_sentinel_lcd.ino`)

| Component | Module Pin | ESP32 GPIO | Notes |
|---|---|---|---|
| **MQ-135 Gas Module** | `VCC` | `VIN (5V)` | Internal sensor heater requires 5V |
| | `GND` | `GND` | Common GND rail |
| | `AO` | `GPIO 34` | Via voltage divider (`R1 = 10 kΩ` from `AO` to `GPIO 34`, `R2 = 20 kΩ` from `GPIO 34` to `GND`) capping 5V analog signal safely to `3.33V` max |
| **LCD 1602 I2C (Afficheur)** | `GND` | `GND` | Common GND rail |
| | `VCC` | `VIN (5V)` | Backlight & I2C module supply |
| | `SDA` | `GPIO 21` | Default ESP32 I2C Data |
| | `SCL` | `GPIO 22` | Default ESP32 I2C Clock (auto-detects `0x27` / `0x3F`) |
| **Status LEDs (+ 220 Ω each)** | Green (`SAFE`) | `GPIO 25` | Cathode (-) to common `GND` rail |
| | Yellow (`WATCH`) | `GPIO 26` | Cathode (-) to common `GND` rail |
| | Red (`DANGER!`) | `GPIO 27` | Cathode (-) to common `GND` rail |
| **Acoustic Buzzer** | `+` Signal / `-` | `GPIO 19` / `GND` | High-frequency `2.7/3.1 kHz` resonant alarm siren in `DANGER!` |

---

## 4. Communication Layer & Payload Schema

- **Field Long-Range Transport (Deployment):** LoRaWAN Class A, EU868, AES-128 encryption, compact 12–16 byte uplink frames, local gateway rules + SIM800L GSM SMS fallback when internet backhaul drops.
- **Prototype Real-Time Transport:** Wi-Fi MQTT (`broker.hivemq.com:1883` from ESP32 $\rightarrow$ WebSockets port `8884` on the GIS dashboard).
- **Topic:** `toxalert/tunisia/sector_b`
- **Telemetry JSON Packet:**
```json
{
  "node": "SENTINEL_01",
  "lat": 33.9145,
  "lon": 10.0880,
  "state": "ALARM",
  "raw": 2850,
  "baseline": 480.0,
  "excess": 2370
}
```

---

## 5. Power & Autonomy Design (72-Hour Target)

- **Sentinel Average Power:** $\approx 128\text{ mW}$ (duty-cycled MQ heaters $20\text{ s} / 5\text{ min}$, $100\text{ mW}$ avg). Daily draw $\approx 3.1\text{ Wh/day}$, or $9.2\text{ Wh}$ over $72\text{ h}$.
- **Battery Sizing:** Single $3.2\text{ V}, 6\text{ Ah}$ LiFePO4 cell ($19.2\text{ Wh}$) handles $72\text{ h}$ autonomy with $\sim 40\%$ safety margin even after $80\%$ DoD and $85\%$ converter efficiency ($13.6\text{ Wh}$ usable needed).
- **Solar Recharge:** $6\text{ W}$ monocrystalline panel ($\approx 12.6\text{ Wh/day}$ winter) recovers full charge in $\sim 1.5\text{ days}$.
