# Troubleshooting Guide

## 1. `DHT22 ERROR: No valid reading` / `TIMEOUT` / `CHECKSUM`

| Likely Cause | How to Check | Solution |
|---|---|---|
| **Missing or miswired 10 kΩ pull-up resistor** | Check `diagram.json`: `r1` must connect **`dht3:SDA` ↔ `esp:3V3`** (NOT `pot2:VCC`!) | Move `r1` between `dht3:SDA` and `esp:3V3` as shown in `02_Wokwi_Simulation/diagram.json` |
| **Polling faster than 2 seconds** | Check `SENSOR_INTERVAL_MS` | Keep sampling interval **`>= 2000 ms`** (firmware uses `2500 ms`) |
| **Reading too soon at boot** | Serial fails only on Sample #1 | Keep `delay(2000)` in `setup()` after `dht.setup()` |
| **Wrong pin or sensor model** | Verify `DHT_PIN == 4` and `DHTesp::DHT22` | Match code pin `4` with `dht3:SDA → esp:4` |
| **Using input-only pin (GPIO 34/35)** | DHT22 requires bidirectional I/O | Never move DHT22 to GPIO 34, 35, 36, or 39 |
| **Wi-Fi interrupt jitter on real hardware** | Intermittent `CHECKSUM` under heavy Wi-Fi traffic | Keep non-blocking 2.5 s polling; optionally try `DHT.h` (Adafruit DHT sensor library) as fallback |

### Documented Fallback Library (if a Wokwi build exhibits `DHTesp` glitches)
If `DHTesp` ever throws persistent `TIMEOUT` in a specific browser/core version:
1. Replace `DHT sensor library for ESPx` in `libraries.txt` with `DHT sensor library` + `Adafruit Unified Sensor`.
2. Replace `DHTesp dht;` with `DHT dht(DHT_PIN, DHT22);` and `dht.begin();`.
3. Call `dht.readTemperature()` / `dht.readHumidity()` with the same `2500 ms` interval and `isnan()` check.

## 2. Soil Moisture Reading Stuck at 0%–50%
- **Cause:** Original `diagram.json` placed `r1` (10 kΩ) in series between `pot2:VCC` and `esp:3V3`, forming a voltage divider that halves the potentiometer's top voltage to ~1.65 V.
- **Fix:** Connect `pot2:VCC` **directly** to `esp:3V3`.

## 3. Soil Moisture Reading Inverted on Real Hardware
- **Cause:** Real capacitive soil moisture sensors output **high voltage (~3.0 V) in dry soil** and **low voltage (~1.0 V) in wet soil**, opposite to a potentiometer.
- **Fix:** Update calibration constants at the top of `sketch.ino`:
  ```cpp
  constexpr int SOIL_ADC_DRY = 3200; // measure in dry air
  constexpr int SOIL_ADC_WET = 1300; // measure submerged in water (probe line only)
  ```
  `calculateMoisturePercent()` automatically handles inverted polarity!

## 4. Pump LED Not Lighting or Too Dim / Unsafe
- Check LED orientation: **Anode (`led2:A`, longer leg)** → `r2 (220 Ω)` → `GPIO 25`; **Cathode (`led2:C`, flat edge)** → `GND`.
- On physical hardware, replace the LED with an **optocoupled relay module** or **logic-level MOSFET + flyback diode** to drive a real DC/AC water pump safely.

## 5. MQTT Fails to Connect (`rc=-2` / `rc=-4`)
- In Wokwi, ensure `WIFI_SSID = "Wokwi-GUEST"`, `WIFI_PASSWORD = ""`, `WIFI_CHANNEL = 6`.
- Check that your network/firewall permits outbound **TCP port 1883** (or **WSS 8884** for the web dashboard).
- `broker.hivemq.com` is a shared public broker — occasional rate limiting or transient resets are handled automatically by the firmware's 5 s → 30 s exponential backoff retry.

## 6. ESP32 Compilation Issues on Arduino Core 3.x
- Ensure `DHT sensor library for ESPx >= 1.19.0`, `PubSubClient >= 2.8.0`, and `ArduinoJson >= 7.0.0` are installed.
- Note this firmware uses **ArduinoJson v7 (`JsonDocument`)** and avoids deprecated Core 2.x APIs (`ledcSetup`, `timerBegin`).
