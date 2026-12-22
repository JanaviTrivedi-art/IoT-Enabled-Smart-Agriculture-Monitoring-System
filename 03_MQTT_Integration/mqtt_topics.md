# MQTT Topic Schema & JSON Payloads

All topics use the prefix `farm/node1/`. Payloads are UTF-8 encoded JSON objects designed for easy parsing in Node-RED, web dashboards, and Python/cloud pipelines.

## Topic Overview

| Topic | Direction | Interval | Retained | Description |
|---|---|---|---|---|
| `farm/node1/temperature` | ESP32 → Broker | 5 s | `false` | Ambient temperature (°C) and DHT22 validity |
| `farm/node1/humidity` | ESP32 → Broker | 5 s | `false` | Relative humidity (%) and DHT22 validity |
| `farm/node1/moisture` | ESP32 → Broker | 5 s | `false` | Soil moisture (%), raw 12-bit ADC, and pump state |
| `farm/node1/light` | ESP32 → Broker | 5 s | `false` | Light intensity (lux, %, category, raw ADC, voltage) |
| `farm/node1/status` | ESP32 → Broker | 5 s + state change + LWT | `true` | Node online state, pump state, thresholds, RSSI, uptime |

## Exact JSON Payload Examples

### 1. `farm/node1/temperature`
```json
{
  "node": "node1",
  "value": 28.5,
  "unit": "C",
  "valid": true,
  "status": "OK",
  "uptime_s": 42
}
```
When DHT22 read fails (`valid: false`, no fake data generated):
```json
{
  "node": "node1",
  "value": null,
  "unit": "C",
  "valid": false,
  "status": "TIMEOUT",
  "uptime_s": 45
}
```

### 2. `farm/node1/humidity`
```json
{
  "node": "node1",
  "value": 62.0,
  "unit": "%",
  "valid": true,
  "status": "OK",
  "uptime_s": 42
}
```

### 3. `farm/node1/moisture`
```json
{
  "node": "node1",
  "value": 29.3,
  "unit": "%",
  "raw_adc": 1200,
  "valid": true,
  "pump": "ON",
  "uptime_s": 42
}
```

### 4. `farm/node1/light`
```json
{
  "node": "node1",
  "value": 428.5,
  "unit": "lux",
  "percent": 68.4,
  "level": "Moderate",
  "raw_adc": 2801,
  "voltage": 2.26,
  "valid": true,
  "uptime_s": 42
}
```

### 5. `farm/node1/status` (Retained + Last Will)
Normal online payload:
```json
{
  "node": "node1",
  "online": true,
  "pump": "ON",
  "pump_active": true,
  "mode": "AUTO",
  "dht_ok": true,
  "dht_status": "OK",
  "threshold_on": 35,
  "threshold_off": 55,
  "uptime_s": 42,
  "rssi": -55,
  "seq": 17
}
```
Last Will and Testament (LWT) payload published automatically by broker on unexpected disconnect:
```json
{
  "node": "node1",
  "online": false,
  "pump": "OFF",
  "reason": "lwt_disconnect"
}
```
