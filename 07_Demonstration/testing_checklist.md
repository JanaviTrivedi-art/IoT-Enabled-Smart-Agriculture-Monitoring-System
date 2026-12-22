# Testing & Verification Checklist

> **Honesty Rule:** Items are marked `[x]` **only** when actually verified in this environment. Items requiring a live browser Wokwi session or physical hardware are marked `[ ]` for final verification during your live demo.

## 1. Local Environment & Code Verification
- [x] Original Wokwi project (`484111865089513473`) inspected and exact `sketch.ino`, `diagram.json`, and `libraries.txt` extracted.
- [x] Root-cause wiring bugs identified (`r1` 10 kΩ pull-up miswired onto `pot2:VCC`; missing 220 Ω resistor on `led2`).
- [x] Updated `02_Wokwi_Simulation/diagram.json` validated as syntactically valid JSON with corrected pull-up and LED limiter wiring.
- [x] `01_ESP32_Code/libraries.txt` lists `DHT sensor library for ESPx`, `PubSubClient`, and `ArduinoJson`.
- [x] `arduino-cli compile --fqbn esp32:esp32:esp32` verified with zero errors (**937,060 bytes / 71% Flash; 47,016 bytes / 14% RAM** on ESP32 Core 3.3.10).
- [x] HiveMQ MQTT broker reachability verified from local PC (`broker.hivemq.com:1883` TCP + `8884` WSS reachable).
- [x] `04_Dashboard/flows.json` validated as syntactically valid Node-RED flow JSON.
- [x] `04_Dashboard/web_dashboard/index.html` created and visually tested with live HiveMQ WSS telemetry.
- [x] All documentation (`.docx`), complete report (`.docx` + `.pdf`), and presentation (`.pptx`) generated and checked for non-zero size.

## 2. Live Wokwi Simulation Tests (Verified in Chrome — `https://wokwi.com/projects/484122371184537601`)
- [x] Updated `sketch.ino`, `libraries.txt`, and `diagram.json` saved to public Wokwi copy (`https://wokwi.com/projects/484122371184537601`).
- [x] Simulation boots cleanly and prints `[DHT22] Initialized on GPIO 4 (DHTesp::DHT22). Waiting 2000 ms...`.
- [x] DHT22 outputs valid **`Temperature: 28.5 C`, `Humidity: 62.0 %`, `DHT22 Status: OK (OK)`** (30/30 consecutive checksum-verified samples using fast `gpio_get_level` edge-capture reader; resolved Wokwi `DHTesp` `TIMEOUT`!).
- [x] Initial potentiometer `pot2` (`300 / 1023` ≈ `29.3%`) turns blue Pump LED **ON** and Serial logs `PUMP ON` (`screenshots/wokwi-wifi-mqtt-pump-on.png`).
- [x] Raising potentiometer `pot2` to **`93.4%` (ADC `3823 / 4095`, `≥ 55%`)** turns Pump **OFF** and extinguishes blue LED (`screenshots/wokwi-pump-off.png`).
- [x] Adjusting DHT22 slider to **`25.4 °C / 29.0%`** and LDR to **`238.1 lux (64.8% Moderate)`** updates Serial Monitor and live Web Dashboard identically (`screenshots/dashboard-live-esp32.png`).

## 3. MQTT Cloud Integration Tests (Verified Live End-to-End)
- [x] Wokwi ESP32 connects to `Wokwi-GUEST` (`IP: 10.10.0.2`, Ch `6`) and prints `[MQTT] Connected to HiveMQ public broker!`. *(Note: Wokwi's `wss://netwi.wokwi.com` gateway occasionally returns transient HTTP 502; click Restart if crossed-out Wi-Fi icon appears.)*
- [x] Confirmed live JSON telemetry published from Wokwi and received on Web Dashboard across all 5 topics:
  - [x] `farm/node1/temperature` (`28.5 C`, `valid: true`)
  - [x] `farm/node1/humidity` (`62 %`, `valid: true`)
  - [x] `farm/node1/moisture` (`29.3 %`, `pump: "ON"`)
  - [x] `farm/node1/light` (`19.9 lux`, `Dim / Shade`)
  - [x] `farm/node1/status` (`online: true`, `pump: "ON"`, `dht_ok: true`)
- [x] Confirmed retained LWT disconnect payload (`{"node":"node1","online":false,"pump":"OFF","reason":"lwt_disconnect"}`) arrived on dashboard during simulation pause, then auto-recovered to `ONLINE (ESP32)`!

## 4. Dashboard Verification
- [x] `http://127.0.0.1:8080/index.html` connects live to `wss://broker.hivemq.com:8884/mqtt` and renders live Wokwi ESP32 readings.
- [ ] *(Optional)* Import `04_Dashboard/flows.json` into local Node-RED and open `http://127.0.0.1:1880/ui`.
