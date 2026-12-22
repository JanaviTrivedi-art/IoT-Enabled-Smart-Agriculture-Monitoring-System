# IoT-Enabled Smart Agriculture Monitoring System

[![ESP32](https://img.shields.io/badge/Hardware-ESP32%20DevKitC%20v4-166534?style=flat-square&logo=espressif&logoColor=white)](https://docs.espressif.com/projects/arduino-esp32/)
[![Wokwi](https://img.shields.io/badge/Simulation-Wokwi%20Live-16a34a?style=flat-square)](https://wokwi.com/projects/484122371184537601)
[![MQTT](https://img.shields.io/badge/Telemetry-HiveMQ%20MQTT-f59e0b?style=flat-square&logo=mqtt&logoColor=white)](https://www.hivemq.com/mqtt/public-mqtt-broker/)
[![Node-RED](https://img.shields.io/badge/Dashboard-Node--RED%20%2B%20Web%20UI-8f0000?style=flat-square&logo=nodered&logoColor=white)](04_Dashboard/)
[![License: MIT](https://img.shields.io/badge/License-MIT-0284c7?style=flat-square)](LICENSE)

> **An end-to-end ESP32-based Smart Agriculture Monitoring & Automatic Irrigation System** featuring verified Wokwi hardware simulation, dual-threshold hysteresis pump automation, HiveMQ MQTT cloud telemetry, a responsive green-and-white Web Dashboard, an importable Node-RED flow, full engineering documentation, project report (DOCX/PDF), and a 15-slide presentation.

### Quick Access Links

| Resource | Link |
|---|---|
| **Working Wokwi Simulation** | [wokwi.com/projects/484122371184537601](https://wokwi.com/projects/484122371184537601) |
| **Live Web Dashboard (GitHub Pages)** | [janavitrivedi-art.github.io/IoT-Enabled-Smart-Agriculture-Monitoring-System/04_Dashboard/web_dashboard/](https://janavitrivedi-art.github.io/IoT-Enabled-Smart-Agriculture-Monitoring-System/04_Dashboard/web_dashboard/) *(requires GitHub Pages enabled on `main`)* |
| **MQTT Broker (ESP32 TCP)** | `broker.hivemq.com` — Port `1883` *(public demo only)* |
| **MQTT WebSocket (Dashboard WSS)** | `wss://broker.hivemq.com:8884/mqtt` |
| **Complete Project Report (PDF)** | [`08_Project_Report/Complete_Project_Report.pdf`](08_Project_Report/Complete_Project_Report.pdf) |
| **Project Presentation (15 Slides)** | [`06_Presentation/Smart_Agriculture_Presentation.pptx`](06_Presentation/Smart_Agriculture_Presentation.pptx) |

> **Important Demonstration Disclaimers:**
> - In the Wokwi simulation, the **water pump is represented by a blue LED** driven through a `220 Ω` current-limiting resistor on `GPIO 25`, and soil moisture is simulated via a potentiometer on `GPIO 34`.
> - **`broker.hivemq.com:1883` is a public, unencrypted MQTT broker** with no authentication or ACLs — intended **strictly for educational demonstrations**, not production security.

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Problem Statement](#2-problem-statement)
3. [Project Objectives](#3-project-objectives)
4. [Hardware Components](#4-hardware-components)
5. [Software and Technologies Used](#5-software-and-technologies-used)
6. [System Architecture](#6-system-architecture)
7. [Circuit Connections & GPIO Pin Mapping](#7-circuit-connections--gpio-pin-mapping)
8. [Working Principle](#8-working-principle)
9. [Automatic Irrigation Logic & Hysteresis](#9-automatic-irrigation-logic--hysteresis)
10. [MQTT Communication & Topic Structure](#10-mqtt-communication--topic-structure)
11. [Dashboard Features](#11-dashboard-features)
12. [Installation & Setup Instructions](#12-installation--setup-instructions)
13. [Simulation Instructions](#13-simulation-instructions)
14. [Testing & Verification Results](#14-testing--verification-results)
15. [Screenshots](#15-screenshots)
16. [Repository Structure](#16-repository-structure)
17. [Limitations](#17-limitations)
18. [Future Improvements](#18-future-improvements)
19. [Author & Acknowledgements](#19-author--acknowledgements)

---

## 1. Project Overview

Modern precision agriculture depends on timely soil and micro-climate awareness to reduce freshwater waste and protect crop yield. This system continuously reads **ambient temperature (°C)**, **relative humidity (%)**, **soil moisture (%)**, and **ambient light intensity (lux)** using an **ESP32 DevKitC v4**, makes autonomous **local irrigation decisions** using hysteresis control, streams structured JSON telemetry over **MQTT (HiveMQ)**, and visualizes everything live on both a **responsive Web Dashboard** and a **Node-RED Dashboard**.

All hardware defects from the original prototype (miswired DHT22 pull-up resistor, halved potentiometer voltage, missing LED current-limiting resistor, and Wokwi `DHTesp` `TIMEOUT` failure) were diagnosed, repaired, compiled cleanly on ESP32 Arduino Core `3.3.10`, and verified live end-to-end.

---

## 2. Problem Statement

Traditional manual irrigation causes frequent over-watering (wasting freshwater, leaching nutrients, and risking root disease) or under-watering (crop stress and reduced yield). Early IoT prototypes often suffer from:
- Missing or miswired pull-up and current-limiting resistors causing sensor failures (`DHT22 TIMEOUT`).
- Analog pin conflicts when reading ESP32 `ADC2` pins alongside Wi-Fi.
- Relay/pump chatter from single-threshold switching near noisy moisture readings.
- Lack of structured cloud telemetry, disconnect detection (LWT), and operator-friendly dashboards.

This project delivers a complete, fault-transparent, professionally documented IoT solution that resolves every one of these engineering issues.

---

## 3. Project Objectives

- Diagnose and fix all DHT22 wiring, pull-up, initialization, and reading failures in Wokwi.
- Continuously acquire validated temperature, humidity, soil moisture, and light intensity readings using Wi-Fi-safe `ADC1` channels.
- Implement autonomous hysteresis-based irrigation control (**Pump ON `< 35%`**, **Pump OFF `≥ 55%`**) that continues operating even during Wi-Fi/MQTT outages.
- Publish structured JSON telemetry across five `farm/node1/*` MQTT topics with Last Will & Testament (LWT) disconnect reporting and backoff reconnection.
- Provide dual green-and-white monitoring dashboards: a zero-install **Web Dashboard** (WSS + offline Demo mode) and an importable **Node-RED flow** (`flows.json`).
- Supply complete academic documentation, engineering report (DOCX & PDF), presentation (PPTX), troubleshooting guide, and verified screenshots.

---

## 4. Hardware Components

| Component | Qty | Wokwi Model | Purpose / Real-World Upgrade |
|---|---|---|---|
| ESP32 DevKitC v4 | 1 | `board-esp32-devkit-c-v4` | Dual-core 3.3 V MCU with Wi-Fi and 12-bit `ADC1` |
| DHT22 Sensor (4-pin) | 1 | `wokwi-dht22` | Temperature (`−40` to `+80 °C`) & Relative Humidity (`0–100%`) |
| Potentiometer | 1 | `wokwi-potentiometer` | Simulates analog soil moisture (`0–100%`); upgrade to capacitive probe |
| LDR Sensor Module | 1 | `wokwi-photoresistor-sensor` | Onboard LDR + `10 kΩ` divider + LM393; `AO` measures light intensity |
| `10 kΩ` Resistor (`r1`) | 1 | `wokwi-resistor` (`10000 Ω`) | External pull-up resistor between `dht3:SDA` and `3.3 V` |
| `220 Ω` Resistor (`r2`) | 1 | `wokwi-resistor` (`220 Ω`) | Current-limiting series resistor protecting pump LED & `GPIO 25` |
| Blue Indicator LED | 1 | `wokwi-led` (`blue`) | Simulates water pump ON/OFF; upgrade to optocoupled relay/MOSFET |

---

## 5. Software and Technologies Used

- **Simulation:** Wokwi ESP32 Simulator
- **Embedded Toolchain:** Arduino IDE / `arduino-cli` (`esp32:esp32:esp32` Core `3.3.10`)
- **ESP32 Libraries:** `DHT sensor library for ESPx` (`DHTesp`), `PubSubClient` (`v2.8.0`), `ArduinoJson` (`v7.4.3`), `WiFi`
- **Cloud Messaging:** HiveMQ Public MQTT Broker (`broker.hivemq.com`, TCP `1883` / WSS `8884`)
- **Dashboards:** Standalone HTML5/CSS3/Canvas Web Dashboard (`mqtt.js` WSS) & Node-RED (`node-red-dashboard`)
- **Testing & Docs:** Python 3 (`paho-mqtt`, `matplotlib`, `python-docx`, `python-pptx`)

---

## 6. System Architecture

The system follows a four-layer IoT architecture ensuring local irrigation safety independent of internet connectivity.

![Four-Layer System Architecture](assets/system_architecture.png)

1. **Sensing & Actuation Layer:** DHT22, Soil Moisture sensor, LDR module, and Pump indicator LED (`r2` `220 Ω`).
2. **Edge Layer (ESP32):** 12-bit `ADC1` 10-sample averaging, datasheet-exact 40-bit DHT22 edge-capture decoder with 8-bit checksum validation, hysteresis pump controller, Serial diagnostics (`115200` baud).
3. **Cloud Broker Layer (MQTT):** HiveMQ broker routing `farm/node1/*` JSON payloads with retained status and LWT.
4. **Application Layer:** Live Web Dashboard (WSS) and Node-RED Dashboard (TCP `1883`).

---

## 7. Circuit Connections & GPIO Pin Mapping

![Fixed ESP32 Circuit Diagram](assets/circuit_diagram.png)

| Component Pin | ESP32 Pin / Net | Wire Color | Function / Fix Applied |
|---|---|---|---|
| `dht3:VCC` | `esp:3V3` | Red | 3.3 V power supply |
| `dht3:SDA` | `esp:4` + `r1:1` | Green | Bidirectional data line with external `10 kΩ` pull-up |
| `r1:2` (`10 kΩ`) | `esp:3V3` | Red | **Fixed:** moved off `pot2:VCC` to pull up DHT22 data line |
| `dht3:NC` | Unconnected | — | Pin 3 intentionally left floating |
| `dht3:GND` | `esp:GND.3` | Black | Common ground |
| `pot2:VCC` | `esp:3V3` | Red | **Fixed:** direct 3.3 V restores full `0–4095` ADC swing |
| `pot2:SIG` | `esp:34` | Orange | Soil moisture input (`ADC1_CH6`, Wi-Fi safe) |
| `pot2:GND` | `esp:GND.1` | Black | Common ground |
| `ldr1:VCC` | `esp:3V3` | Red | Powers onboard LDR + `10 kΩ` voltage divider |
| `ldr1:AO` | `esp:35` | Purple | Light intensity input (`ADC1_CH7`, Wi-Fi safe) |
| `ldr1:GND` | `esp:GND.2` | Black | Common ground |
| `esp:25` | `r2:1` (`220 Ω`) | Blue | Digital pump control output (`active HIGH`) |
| `r2:2` (`220 Ω`) | `led2:A` (Anode) | Blue | **Added:** current-limiting resistor (~5–6 mA) |
| `led2:C` (Cathode) | `esp:GND.1` | Black | Common ground |

---

## 8. Working Principle

1. **Startup Stabilization:** ESP32 sets `GPIO 25` safely `LOW`, configures 12-bit `ADC1` (`ADC_11db`), enables `INPUT_PULLUP` on `GPIO 4`, waits `2000 ms` for DHT22 power-on stabilization, and connects to `Wokwi-GUEST` (channel `6`) and `broker.hivemq.com:1883`.
2. **Sensor Acquisition (every `2.5 s`, non-blocking `millis()`):**
   - **Soil Moisture (`GPIO 34`):** Averages 10 ADC readings and maps `0–4095` → `0–100%` (supports inverted polarity for real capacitive sensors).
   - **Light Intensity (`GPIO 35`):** Averages 10 ADC readings, computes `V_AO` and `R_LDR` from the `10 kΩ` divider, converts to **lux** (`RL10 = 50 kΩ`, `γ = 0.7`), and classifies (`Dark`, `Dim / Shade`, `Moderate`, `Bright Daylight`).
   - **Temperature & Humidity (`GPIO 4`):** Reads the genuine 40-bit AM2302/DHT22 bitstream via `gpio_get_level()` edge capture with strict **8-bit checksum verification** — eliminating Wokwi's `DHTesp` `UNIMPLEMENTED @400d2fab 5b0100` `TIMEOUT` bug. Invalid reads emit `NAN` / `valid: false` (never fabricated values!).
3. **Edge Automation & Telemetry:** Evaluates hysteresis irrigation rules immediately, logs full diagnostics to Serial (`115200` baud), and publishes structured JSON to HiveMQ every `5 s` (plus immediate status publish on pump state change).

---

## 9. Automatic Irrigation Logic & Hysteresis

![Automatic Irrigation Hysteresis Flowchart](assets/irrigation_flowchart.png)

| Soil Moisture Condition | Previous Pump State | Action / New State | Purpose |
|---|---|---|---|
| **`< 35.0%`** | `OFF` or `ON` | **`ON`** (`GPIO 25 HIGH`) | Trigger irrigation when soil is dry |
| **`35.0%` to `54.9%`** | `ON` | **`ON` (HOLD)** | Continue watering to safe target |
| **`35.0%` to `54.9%`** | `OFF` | **`OFF` (HOLD)** | Dead-band prevents rapid relay/pump chatter |
| **`≥ 55.0%`** | `ON` or `OFF` | **`OFF`** (`GPIO 25 LOW`) | Stop pump once safe threshold is reached |

---

## 10. MQTT Communication & Topic Structure

![MQTT Topic and Data Flow](assets/mqtt_data_flow.png)

- **Broker:** `broker.hivemq.com`
- **TCP Port (ESP32):** `1883` | **WebSocket TLS Port (Web Dashboard):** `8884` (`wss://broker.hivemq.com:8884/mqtt`)
- **Client ID:** `SmartAgri-node1-<MAC6>` (unique per chip to prevent disconnects)
- **Reconnect:** Non-blocking exponential backoff (`5 s → 10 s → 20 s → 30 s`)
- **Last Will & Testament (LWT):** Retained `{"node":"node1","online":false,"pump":"OFF","reason":"lwt_disconnect"}` on `farm/node1/status`

| Topic | Retained | Sample Verified JSON Payload |
|---|---|---|
| `farm/node1/temperature` | `false` | `{"node":"node1","value":25.4,"unit":"C","valid":true,"status":"OK","uptime_s":205}` |
| `farm/node1/humidity` | `false` | `{"node":"node1","value":29,"unit":"%","valid":true,"status":"OK","uptime_s":205}` |
| `farm/node1/moisture` | `false` | `{"node":"node1","value":93.4,"unit":"%","raw_adc":3823,"valid":true,"pump":"OFF","uptime_s":205}` |
| `farm/node1/light` | `false` | `{"node":"node1","value":238.1,"unit":"lux","percent":64.8,"level":"Moderate","raw_adc":2653,"voltage":2.14,"valid":true}` |
| `farm/node1/status` | `true` (+LWT) | `{"node":"node1","online":true,"pump":"OFF","pump_active":false,"mode":"AUTO","dht_ok":true,"dht_status":"OK","threshold_on":35,"threshold_off":55}` |

---

## 11. Dashboard Features

Two green-and-white monitoring dashboards are provided in [`04_Dashboard/`](04_Dashboard/):

1. **Standalone Web Dashboard ([`04_Dashboard/web_dashboard/index.html`](04_Dashboard/web_dashboard/index.html)):**
   - Zero-install static web app connecting over **TLS WebSockets** (`wss://broker.hivemq.com:8884/mqtt`) — fully compatible with **GitHub Pages HTTPS hosting** (no mixed-content issues).
   - Crisp hollow donut-ring gauges for **Temperature (°C)**, **Humidity (% RH)**, **Soil Moisture (%)**, and **Light Intensity (lux)**.
   - Prominent **Water Pump ON/OFF** indicator, **AUTO (Hysteresis)** mode & threshold display, **ESP32 Online/Offline (LWT)** badge, **DHT22 Health** indicator, and **Last Data Received** timestamp.
   - Self-contained HiDPI HTML5 Canvas trend charts (with dashed `ON 35%` / `OFF 55%` lines) and a live **MQTT Telemetry Log** panel.
   - Includes **Demo Simulation** mode (clearly labeled `[DEMO]`) and a **Test DHT22 Error** toggle for offline classroom demos.
2. **Node-RED Dashboard ([`04_Dashboard/flows.json`](04_Dashboard/flows.json)):**
   - Importable v3/v4 flow (`32 nodes`) for local Node-RED + `node-red-dashboard` at `http://127.0.0.1:1880/ui`.
   - Setup instructions: [`04_Dashboard/dashboard_instructions.md`](04_Dashboard/dashboard_instructions.md).

---

## 12. Installation & Setup Instructions

### Option A: Run Directly in Browser (Fastest)
1. Open the live Wokwi simulation: **https://wokwi.com/projects/484122371184537601**
2. Click **Start the Simulation**.
3. Open the Web Dashboard (GitHub Pages URL once enabled, or open `04_Dashboard/web_dashboard/index.html` locally) and click **Connect Live MQTT**.

### Option B: Compile Locally with `arduino-cli`
```bash
arduino-cli lib install "DHT sensor library for ESPx" "PubSubClient" "ArduinoJson"
arduino-cli compile --fqbn esp32:esp32:esp32 01_ESP32_Code/
```

### Option C: Run Node-RED Dashboard Locally
```bash
npm install -g --unsafe-perm node-red
cd ~/.node-red && npm install node-red-dashboard
node-red
# Import 04_Dashboard/flows.json -> Deploy -> open http://127.0.0.1:1880/ui
```

### Option D: Optional Python MQTT Test Publisher
```bash
pip install paho-mqtt
python 03_MQTT_Integration/test_mqtt_publisher.py
```

---

## 13. Simulation Instructions

1. Open **[https://wokwi.com/projects/484122371184537601](https://wokwi.com/projects/484122371184537601)** and press **Play**.
2. Observe Serial Monitor (`115200` baud) confirm:
   - `[WIFI] Connected! IP: 10.10.0.2 | Channel: 6`
   - `[MQTT] Connected to HiveMQ public broker!`
   - `DHT22 Status: OK (OK)` with valid temperature & humidity.
3. Click the **Potentiometer (`pot2`)**:
   - Below **`35%`** → **Pump LED turns ON** (blue) and dashboard shows `WATER PUMP: ON`.
   - Between **`35%–54%`** → **Hysteresis HOLD** (retains previous pump state).
   - At or above **`55%`** → **Pump LED turns OFF** and dashboard shows `WATER PUMP: OFF`.
4. Click the **DHT22** and **LDR** sliders to test live environmental updates reflected on the dashboard.

---

## 14. Testing & Verification Results

| Test Case | Result | Verified Evidence |
|---|---|---|
| **ESP32 Firmware Compilation** | **PASS** | `arduino-cli` (`esp32:esp32:esp32` Core `3.3.10`): **0 errors**, `937,060 B (71%)` Flash, `47,016 B (14%)` RAM |
| **`diagram.json` Netlist Audit** | **PASS** | 11/11 checks passed (`r1` pull-up on `dht3:SDA↔3V3`, direct `pot2:VCC`, `r2` `220 Ω` on `led2`) |
| **DHT22 Live Readings** | **PASS** | **30/30 consecutive `OK (OK)`** samples (`28.5 °C / 62.0 %` default; `25.4 °C / 29.0 %` adjusted) |
| **Wi-Fi Connection (`Wokwi-GUEST`)** | **PASS** | `IP: 10.10.0.2 | Channel: 6`, solid Wi-Fi icon |
| **HiveMQ MQTT Publishing** | **PASS** | Live telemetry verified on all 5 `farm/node1/*` topics |
| **Automatic Pump ON (`< 35%`)** | **PASS** | `29.3%` soil moisture → blue LED **ON** (`screenshots/wokwi-wifi-mqtt-pump-on.png`) |
| **Automatic Pump OFF (`≥ 55%`)** | **PASS** | `93.4%` soil moisture → blue LED **OFF** (`screenshots/wokwi-pump-off.png`) |
| **Live Web Dashboard Sync** | **PASS** | Exact match (`25.4 °C`, `29.0%`, `93.4%`, `238 lux`, `WATER PUMP: OFF`, `ONLINE (ESP32)`) |
| **MQTT Last Will (LWT)** | **PASS** | Stopping simulation published `online: false` and updated dashboard to `OFFLINE` |
| **Node-RED `flows.json`** | **Syntax Verified** | Valid JSON (`32 nodes`); not runtime-tested locally (Node-RED not pre-installed) |

Full verification checklist: [`07_Demonstration/testing_checklist.md`](07_Demonstration/testing_checklist.md).

---

## 15. Screenshots

All screenshots below were **genuinely captured** from the running Wokwi simulation and Web Dashboard.

### Wokwi Simulation — Wi-Fi Connected, MQTT Connected, DHT22 OK & Pump ON (`29.3% < 35%`)
![Wokwi Wi-Fi MQTT Connected and Pump ON](screenshots/wokwi-wifi-mqtt-pump-on.png)

### Wokwi Simulation — Adjusted Sensors & Automatic Pump OFF (`93.4% ≥ 55%`)
![Wokwi Adjusted Sensors and Pump OFF](screenshots/wokwi-pump-off.png)

### Live Web Dashboard — Receiving Real Wokwi ESP32 Telemetry via HiveMQ WSS
![Live Web Dashboard Displaying ESP32 Telemetry](screenshots/dashboard-live-esp32.png)

### Web Dashboard — Historical Trend Charts & MQTT Telemetry Log *(Demo Preview)*
![Web Dashboard Charts and MQTT Log](screenshots/dashboard-charts-mqtt-log.png)

### Web Dashboard — Pump ON State & Hysteresis Hold *(Demo Preview)*
![Web Dashboard Demo Pump ON](screenshots/dashboard-demo-pump-on.png)

---

## 16. Repository Structure

```text
IoT-Enabled-Smart-Agriculture-Monitoring-System/
├── README.md                              # Complete project overview & documentation
├── LICENSE                                # MIT License
├── .gitignore                             # Excludes build/, binaries, secrets & temp files
├── 01_ESP32_Code/
│   ├── sketch.ino                         # Verified ESP32 firmware (DHT22 fix, hysteresis, MQTT)
│   └── libraries.txt                      # Wokwi library dependencies
├── 02_Wokwi_Simulation/
│   ├── diagram.json                       # Corrected Wokwi circuit schematic
│   ├── wokwi.toml                         # Optional VS Code / Wokwi CLI config
│   └── README.md                          # Wokwi setup & fix summary
├── 03_MQTT_Integration/
│   ├── mqtt_configuration.md              # Broker parameters, LWT & security warning
│   ├── mqtt_topics.md                     # Topic schema & JSON payloads
│   └── test_mqtt_publisher.py             # Optional Python MQTT test publisher
├── 04_Dashboard/
│   ├── web_dashboard/
│   │   └── index.html                     # Zero-install live Web Dashboard (GitHub Pages ready)
│   ├── flows.json                         # Importable Node-RED Dashboard flow (32 nodes)
│   └── dashboard_instructions.md          # Dashboard deployment guide
├── 05_Documentation/                      # 11 modular DOCX reports (Abstract -> Conclusion)
├── 06_Presentation/
│   └── Smart_Agriculture_Presentation.pptx # 15-slide widescreen project presentation
├── 07_Demonstration/
│   ├── testing_checklist.md               # Verified vs. pending checklist
│   ├── project_demo_script.md             # 5–7 minute live demo script
│   └── troubleshooting.md                 # Root-cause & diagnostic guide
├── 08_Project_Report/
│   ├── Complete_Project_Report.docx       # Full engineering report (DOCX)
│   └── Complete_Project_Report.pdf        # Full engineering report (PDF)
├── assets/                                # 300 DPI architecture, circuit, flowchart & MQTT diagrams
└── screenshots/                           # Genuine live Wokwi & Dashboard captures
```

---

## 17. Limitations

- **Simulated Hardware:** Soil moisture is modeled by a potentiometer and the water pump by a blue LED + `220 Ω` resistor.
- **Public MQTT Broker Security:** `broker.hivemq.com:1883` is unencrypted and unauthenticated (shared namespace; strictly for demo).
- **Wokwi Gateway Availability:** Wokwi's public `wss://netwi.wokwi.com` bridge occasionally returns transient HTTP `502` responses — restarting the simulation reconnects normally.
- **Single-Node Prototype:** No persistent cloud time-series database or battery/solar power management is included yet.

---

## 18. Future Improvements

- Migrate to **MQTTS (TLS port `8883`)**, device authentication, ACLs, and a private broker (HiveMQ Cloud, EMQX, AWS IoT Core).
- Replace simulated parts with a **capacitive soil moisture sensor**, **DS18B20** soil temperature probe, and an **optocoupled relay / MOSFET pump driver** with dry-run protection.
- Add **InfluxDB + Grafana** time-series storage and SMS/Telegram/email irrigation alerts.
- Integrate **weather-forecast APIs** and evapotranspiration (ET₀) modeling.
- Scale to solar-powered multi-zone **LoRaWAN / ESP-NOW** sensor meshes.

---

## 19. Author & Acknowledgements

- **Author:** [JanaviTrivedi-art](https://github.com/JanaviTrivedi-art)
- **License:** [MIT License](LICENSE)
- **Acknowledgements:** Wokwi Simulator, Espressif Systems (`arduino-esp32`), HiveMQ Public Broker, beegee-tokyo (`DHTesp`), Nick O'Leary (`PubSubClient`), Benoit Blanchon (`ArduinoJson`), and OpenJS Foundation (`Node-RED`).
