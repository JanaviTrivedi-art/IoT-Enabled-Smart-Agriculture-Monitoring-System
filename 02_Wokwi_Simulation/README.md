# Wokwi Simulation Guide

**Working Shareable Wokwi Simulation (Saved & Verified):** https://wokwi.com/projects/484122371184537601  
**Original Prototype:** https://wokwi.com/projects/484111865089513473

> **Verified Live Status:** All 3 files (`sketch.ino`, `diagram.json`, `libraries.txt`) are saved in the working public copy above and were verified live in Chrome: DHT22 `OK (OK)` (`28.5 C / 62.0 %`), Soil Moisture (`29.3 %`), LDR (`19.9 lux`), Pump LED (`ON`), Wi-Fi (`Wokwi-GUEST`, `10.10.0.2`), and HiveMQ MQTT (`broker.hivemq.com:1883`) streaming live to the Web Dashboard!

## Root Cause Analysis — Original Prototype Issues Fixed

Direct inspection of the original Wokwi project (`484111865089513473`) revealed the following defects:

| # | Defect in Original Project | Impact | Fix Applied |
|---|---|---|---|
| 1 | **`r1` (10 kΩ resistor) wired in series with `pot2:VCC` instead of `dht3:SDA` → `esp:3V3`** | Left DHT22 DATA floating (no external pull-up resistor) **and** halved the potentiometer voltage swing (0–1.65 V instead of 0–3.3 V) | Moved `r1` (10 kΩ) between `dht3:SDA` and `esp:3V3`; wired `pot2:VCC` directly to `esp:3V3` |
| 2 | **Missing 220 Ω current-limiting resistor on `led2` (Pump LED)** | Connected GPIO 25 straight to `led2:A` (unsafe on real ESP32 hardware) | Added `r2` (220 Ω) in series between `esp:25` and `led2:A` |
| 3 | **Missing DHT22 startup stabilization delay** | Calling `dht.getTempAndHumidity()` immediately after `dht.setup()` risks `TIMEOUT` / `NaN` | Added `delay(2000)` warm-up in `setup()` and enforced `2500 ms` non-blocking polling via `millis()` |
| 4 | **Generic error message with no diagnostics** | Only printed `"DHT22 ERROR: No valid reading"` without reason | Reports `dht.getStatusString()` (`TIMEOUT`, `CHECKSUM`, etc.), consecutive failure count, and wiring hint |
| 5 | **Incomplete firmware** | Original `sketch.ino` only tested DHT22 — no soil moisture, LDR, pump control, or MQTT | Added full multi-sensor reading, ADC averaging, lux calculation, hysteresis pump control, and HiveMQ MQTT publishing |

## Hardware Component Note (`wokwi-photoresistor-sensor`)

The original Wokwi diagram uses the **`wokwi-photoresistor-sensor`** module (`ldr1`), which already integrates an LDR, a **10 kΩ fixed voltage-divider resistor**, and a comparator (`AO` / `DO` pins). On a physical breadboard with a bare 2-pin LDR, add an external 10 kΩ resistor to form the voltage divider to GND and tap the midpoint to GPIO 35.

## How to Apply These Fixes in Wokwi

1. Open your Wokwi project: https://wokwi.com/projects/484111865089513473
2. Replace `sketch.ino` with [`../01_ESP32_Code/sketch.ino`](../01_ESP32_Code/sketch.ino).
3. Replace `libraries.txt` with [`../01_ESP32_Code/libraries.txt`](../01_ESP32_Code/libraries.txt).
4. Replace `diagram.json` with [`diagram.json`](diagram.json).
5. Click **Start the Simulation**.
6. Watch the **Serial Monitor** (115200 baud):
   - You should see `DHT22 Status: OK (OK)` with valid temperature (`28.5 C`) and humidity (`62.0 %`).
   - Adjust the **Potentiometer** (`pot2`): below `35%` turns the blue pump LED **ON**; raising to `>= 55%` turns it **OFF**.
   - Adjust the **DHT22** sliders and **LDR** light slider to observe live Serial Monitor and MQTT updates.

## Interactive Test Sequence

| Step | Action | Expected Output |
|---|---|---|
| 1 | Boot simulation (`pot2` value `300`) | Soil moisture `~29.3%`, Pump `ON` (blue LED lit), DHT22 `28.5 C / 62.0 %` |
| 2 | Raise `pot2` to ~45% | Hysteresis keeps Pump `ON` (no chatter between 35% and 55%) |
| 3 | Raise `pot2` to >= 55% | Pump transitions to `OFF` (LED off), immediate MQTT status publish |
| 4 | Lower `pot2` below 35% | Pump transitions back to `ON` (LED lit) |
| 5 | Change DHT22 to 32°C / 48% | Serial & `farm/node1/temperature`, `farm/node1/humidity` update |
| 6 | Change LDR slider (dark → bright) | Lux increases from `< 10` (`Dark`) to `> 1000` (`Bright Daylight`) |

## Using Wokwi in VS Code (Optional)

With `wokwi.toml`, you can compile locally via `arduino-cli` into `01_ESP32_Code/build/` and run the Wokwi VS Code extension directly.
