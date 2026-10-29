# ToxAlert TN — Hardware Bill of Materials (BOM) & Cost Breakdown

**Project:** ToxAlert TN — Tactical Toxic Gas Early-Warning IoT System  
**Deployment Region:** Gabès Industrial Complex & Chott Esselem Buffer Zone (Tunisia)  
**Event:** IEEE TSYP14 NEXUS Competition  
**Currency Conversion:** 1 USD ≈ 3.10 TND (Tunisian Dinars)

---

## 1. Network Overview

The full ToxAlert TN perimeter grid consists of **8 field nodes**:
* **6× Sentinel Nodes** (High-speed screening, ultra-low cost, fence-line & perimeter).
* **2× Reference Nodes** (High-precision electrochemical verification, OLED telemetry display, high-intensity strobe, acoustic siren).

```
Total High-Risk Area Covered: ~4.0 km²
Target Alert Latency: < 120 seconds (R2/R3 Standard)
Total Hardware Investment: ~$164 USD (~508 TND)
```

---

## 2. Unit Cost Breakdown: Sentinel Node (×6 Units)

The **Sentinel Node** is designed for mass deployment along industrial boundaries and neighborhood perimeters.

| # | Component | Technical Specification | Qty | Unit Cost (USD) | Unit Cost (TND) |
|---|---|---|---|---|---|
| 1 | **Main MCU** | ESP32 DevKit V1 (Dual-Core 240MHz, 2.4GHz Wi-Fi + BLE, 36 GPIOs) | 1 | $4.20 | 13.00 DT |
| 2 | **Gas Screening Sensor** | MQ-135 Semiconductor Gas Sensor (detects SO₂, NH₃, Benzene, CO₂, Smoke) | 1 | $2.10 | 6.50 DT |
| 3 | **Visual Status LEDs** | 3× 5mm High-Efficiency LEDs (Green = SAFE, Yellow = WATCH, Red = ALARM) | 3 | $0.30 | 0.90 DT |
| 4 | **Acoustic Transducer** | 5V Active Piezo Buzzer (950 Hz continuous warning tone, 85 dB @ 10cm) | 1 | $0.60 | 1.85 DT |
| 5 | **Power Storage** | 3.2V LiFePO4 18650 Battery Cell (1500 mAh, high thermal stability up to 60°C) | 1 | $2.80 | 8.70 DT |
| 6 | **Power Management** | TP5000 1A LiFePO4 Dedicated Solar Charger & Protection Circuit | 1 | $0.90 | 2.80 DT |
| 7 | **Solar Energy Harvesting** | 5V / 2W Monocrystalline Mini Solar Panel (110×80 mm) | 1 | $2.20 | 6.80 DT |
| 8 | **Enclosure & Hardware** | IP65 Weatherproof ABS Junction Box + Cable Glands + PCB Prototype Board | 1 | $2.50 | 7.75 DT |
| **—** | **Total per Sentinel Node** | | | **$15.60** | **~48.30 DT** |

> **Sentinel Fleet Subtotal (6 Nodes):** **$93.60 USD (~289.80 TND)**

---

## 3. Unit Cost Breakdown: Reference Node (×2 Units)

The **Reference Node** validates Sentinel detections using electrochemical specificity, hosts an OLED maintenance screen, and acts as the local visual/acoustic warning hub.

| # | Component | Technical Specification | Qty | Unit Cost (USD) | Unit Cost (TND) |
|---|---|---|---|---|---|
| 1 | **Main Processing Unit** | ESP32-WROOM-32U (External Antenna IPEX Connector for extended range) | 1 | $4.80 | 14.90 DT |
| 2 | **Precision Gas Sensor** | Electrochemical Specific Sensor (SO₂ or H₂S Precision Transducer with I2C/Analog DAC) | 1 | $14.50 | 45.00 DT |
| 3 | **Local Field Display** | 0.96" SSD1306 Monochrome OLED (128×64 pixels, I2C Bus, SDA:21, SCL:22) | 1 | $2.40 | 7.45 DT |
| 4 | **High-Intensity Strobe** | 12V High-Lumen Amber/Red LED Warning Strobe | 1 | $3.50 | 10.85 DT |
| 5 | **High-Output Buzzer** | 12V 105 dB High-Output Emergency Industrial Buzzer | 1 | $1.80 | 5.60 DT |
| 6 | **Cellular Backhaul** | SIM800L GPRS/GSM Quad-Band Micro SIM Module (SMS Fallback) | 1 | $4.50 | 13.95 DT |
| 7 | **Power Supply & Storage** | 3.2V LiFePO4 Pack (3000 mAh dual-cell) + 5V/12V Boost Regulator | 1 | $5.50 | 17.05 DT |
| 8 | **Solar Generation** | 6V / 5W Heavy-Duty Monocrystalline Solar Panel | 1 | $4.80 | 14.90 DT |
| 9 | **Industrial Enclosure** | IP66 UV-Stabilized Polycarbonate Casing with Mounting Brackets | 1 | $3.90 | 12.10 DT |
| **—** | **Total per Reference Node** | | | **$45.70** | **~141.80 DT** |

> **Reference Fleet Subtotal (2 Nodes):** **$91.40 USD (~283.60 TND)**

---

## 4. Total Project Cost Summary

| Subsystem | Description | Units | Subtotal (USD) | Subtotal (TND) |
|---|---|:---:|:---:|:---:|
| **Sentinel Fleet** | Fence-line & residential buffer screening nodes | 6 | $93.60 | 289.80 DT |
| **Reference Fleet** | Precision validation & high-intensity alarm hubs | 2 | $91.40 | 283.60 DT |
| **Cloud Broker Infrastructure** | HiveMQ Public IoT Cloud (MQTT over WebSockets) | 1 | **$0.00** *(Free Tier)* | **0.00 DT** |
| **GIS Mapping Tile Provider** | Esri World Imagery & ArcGIS Street REST API | 1 | **$0.00** *(Open Access)* | **0.00 DT** |
| **Tactical Dashboard** | Web-based Tactical GIS Dashboard (Zero software license) | 1 | **$0.00** *(Custom Built)* | **0.00 DT** |
| **Simulated Lab Hardware** | Wokwi ESP32 Virtual Prototyping Platform | 1 | **$0.00** *(Free Education)* | **0.00 DT** |
| **GRAND TOTAL** | **Complete 8-Node Field IoT Early-Warning Grid** | **8** | **~$185.00 USD** | **~573.40 TND** |

---

## 5. Key Financial Advantages for Competition Presentation

1. **Ultra-Low Capital Expenditure (CAPEX):**
   * Traditional industrial optical monitoring stations cost upwards of **$25,000 to $50,000 USD** per station.
   * ToxAlert TN delivers complete 4 km² multi-point spatial monitoring for **less than $190 USD total**.
2. **Zero Recurring Software License Fees:**
   * All software, MQTT streaming, and GIS mapping run on open web standards without expensive vendor subscriptions.
3. **Low Maintenance (OPEX):**
   * Off-grid solar + LiFePO4 battery chemistry offers over **3,000 charge cycles** (~8 to 10 years of lifespan), with no reliance on external power lines during municipal outages.
