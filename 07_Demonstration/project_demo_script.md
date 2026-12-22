# College Project Demonstration Script (5–7 Minutes)

## Before You Begin (Checklist)
1. Have your updated Wokwi project open in Browser Tab 1 (Serial Monitor visible at 115200 baud).
2. Have `04_Dashboard/web_dashboard/index.html` open in Browser Tab 2 (or Node-RED `http://127.0.0.1:1880/ui`).
3. Have `06_Presentation/Smart_Agriculture_Presentation.pptx` open for the opening overview.
4. Keep `08_Project_Report/Complete_Project_Report.pdf` ready for faculty Q&A.

---

## Step-by-Step Demo Walkthrough

### Minute 0:00 – 1:00 | Introduction & Problem Fixed
- State the project goal: automated monitoring of **soil moisture, temperature, humidity, and light** with **hysteresis-controlled smart irrigation** and **cloud MQTT visualization**.
- Highlight the engineering diagnosis performed on the original prototype:
  - Moved the **10 kΩ pull-up resistor** (`r1`) from `pot2:VCC` to **`dht3:SDA` ↔ `3V3`** (fixing both the DHT22 reading error and the halved potentiometer voltage!).
  - Added the missing **220 Ω current-limiting resistor** (`r2`) in series with the pump LED on GPIO 25.
  - Added **2-second DHT22 stabilization delay**, non-blocking `millis()` sampling (`2.5 s`), and explicit `getStatusString()` error diagnostics.

### Minute 1:00 – 2:30 | Live Wokwi Simulation & Sensor Verification
- Click **Start the Simulation** in Wokwi.
- Point to the Serial Monitor:
  - Clean boot banner showing pin mapping (`GPIO 34, 4, 35, 25`), thresholds (`ON < 35% | OFF >= 55%`), and Wi-Fi/MQTT status.
  - Valid DHT22 reading (`28.5 °C`, `62.0 %`, `DHT22 Status: OK`).
  - Soil moisture starts around `29.3%` → blue Pump LED is **ON**.

### Minute 2:30 – 4:00 | Automatic Irrigation Hysteresis Demo
- Slowly turn the **potentiometer (`pot2`)** up to **~45%**:
  - Explain: *“Notice the pump stays ON inside the 35%–55% hysteresis band — this prevents relay chatter and extends real pump motor lifespan.”*
- Turn **`pot2`** to **≥ 55%** (e.g., `65%`):
  - Point to the blue LED turning **OFF** immediately and Serial printing `PUMP OFF`.
- Turn **`pot2`** back down to **~45%**:
  - Pump remains **OFF** until soil drops below `35%`.
- Turn **`pot2`** below **35%**:
  - Pump turns back **ON**!

### Minute 4:00 – 5:00 | Environmental Sensor Response
- Adjust the **DHT22** slider (e.g., `34 °C`, `48% RH`) and **LDR** light slider (dark → bright).
- Show how lux values and categories update dynamically (`Dark` → `Bright Daylight`).

### Minute 5:00 – 6:30 | Cloud MQTT & Live Dashboard
- Switch to Tab 2 (**Smart Agriculture Monitoring System** web dashboard or Node-RED).
- Click **Connect Live MQTT** (or show already streaming telemetry from `broker.hivemq.com`).
- Point out:
  - Green & white responsive UI with live gauges, rolling charts, pump ON/OFF pill, node connection badge, and last-received timestamp.
  - Mention the **Last Will & Testament (LWT)** feature (`online: false` when disconnected).
  - Click **Test DHT22 Error** (in Demo mode) to show fault transparency: the system never fakes sensor readings!

### Minute 6:30 – 7:00 | Security Note & Wrap-Up
- Explicitly state: *“We use HiveMQ's public broker (`broker.hivemq.com:1883`) strictly for demonstration; in real agricultural deployments we would upgrade to MQTTS/TLS on port 8883 with authentication, ACLs, a capacitive moisture sensor, and a relay/MOSFET pump driver.”*
- Invite questions.
