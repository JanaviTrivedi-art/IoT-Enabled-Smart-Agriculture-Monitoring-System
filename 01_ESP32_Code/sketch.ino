/*
 * ============================================================================
 *  IoT-Enabled Smart Agriculture Monitoring System (ESP32 + Wokwi + MQTT)
 * ============================================================================
 *  Hardware / Pin Configuration (ESP32 DevKitC v4):
 *    - Soil Moisture (Potentiometer / Capacitive Sensor) : GPIO 34 (ADC1_CH6)
 *    - DHT22 Temperature & Humidity Sensor (DATA / SDA)  : GPIO 4  (10k pull-up to 3.3V)
 *    - LDR Light Sensor Module (AO pin)                  : GPIO 35 (ADC1_CH7)
 *    - Water Pump Indicator LED (via 220 ohm resistor)   : GPIO 25 (Digital Output)
 *
 *  Key Fixes Applied (vs. original Wokwi prototype):
 *    1. Wiring fix in diagram.json: moved 10k ohm pull-up resistor (r1) from
 *       pot2:VCC to dht3:SDA <-> esp:3V3 so DHT22 has a proper pull-up and the
 *       soil moisture potentiometer receives full 3.3V (0..4095 ADC swing).
 *    2. Added missing 220 ohm current-limiting resistor (r2) in series with
 *       the pump LED on GPIO 25.
 *    3. Added 2-second DHT22 power-on stabilization delay in setup() and
 *       strict >=2500 ms sampling interval using non-blocking millis().
 *    4. Added explicit DHTesp status diagnostics (getStatusString()) and
 *       validation without fabricating fake readings on sensor errors.
 *    5. Configured ESP32 Arduino Core 3.x compatible 12-bit ADC attenuation
 *       and multi-sample averaging on ADC1 pins (safe alongside Wi-Fi).
 *
 *  SECURITY NOTICE:
 *    Uses public MQTT broker broker.hivemq.com:1883 (unencrypted, no auth)
 *    STRICTLY FOR DEMONSTRATION AND EDUCATIONAL PURPOSES.
 *    For production deployments, use TLS (port 8883), broker authentication,
 *    ACLs, and device-specific credentials.
 * ============================================================================
 */

#include <WiFi.h>
#include <PubSubClient.h>
#include <DHTesp.h>
#include <ArduinoJson.h>
#include <math.h>

// ------------------------- Pin Definitions ----------------------------------
constexpr uint8_t SOIL_MOISTURE_PIN = 34;  // ADC1_CH6 (input-only, Wi-Fi safe)
constexpr uint8_t DHT_PIN           = 4;   // Bidirectional GPIO (10k pull-up to 3.3V)
constexpr uint8_t LDR_PIN           = 35;  // ADC1_CH7 (input-only, Wi-Fi safe)
constexpr uint8_t PUMP_PIN          = 25;  // Digital output -> 220 ohm -> LED -> GND

// ------------------------- Pump Logic Configuration -------------------------
constexpr bool PUMP_ACTIVE_HIGH = true;    // true for LED / active-HIGH relay

// Hysteresis thresholds prevent rapid pump ON/OFF chatter near the setpoint
constexpr float MOISTURE_ON_THRESHOLD  = 35.0f;  // Pump turns ON  when < 35.0%
constexpr float MOISTURE_OFF_THRESHOLD = 55.0f;  // Pump turns OFF when >= 55.0%

// ------------------------- Sensor Calibration -------------------------------
// Wokwi potentiometer swings across full 12-bit ADC range (0..4095).
// For a REAL capacitive soil sensor, calibrate in dry air and water, e.g.:
//   SOIL_ADC_DRY = 3200, SOIL_ADC_WET = 1300 (note: inverted polarity!)
constexpr int SOIL_ADC_DRY = 0;      // Raw ADC value corresponding to 0% moisture
constexpr int SOIL_ADC_WET = 4095;   // Raw ADC value corresponding to 100% moisture

// Wokwi wokwi-photoresistor-sensor constants (3.3V supply, 10k fixed divider)
constexpr float VCC_VOLTS    = 3.3f;
constexpr float ADC_MAX      = 4095.0f;
constexpr float LDR_R_FIXED  = 10.0f;   // Fixed voltage-divider resistor (kOhm)
constexpr float LDR_RL10     = 50.0f;   // LDR resistance at 10 lux (kOhm)
constexpr float LDR_GAMMA    = 0.7f;    // LDR log-curve slope
constexpr uint8_t ADC_SAMPLES = 10;     // Samples averaged per analog reading

// ------------------------- Timing Intervals ---------------------------------
constexpr unsigned long DHT_WARMUP_MS        = 2000UL;  // Power-on stabilization
constexpr unsigned long SENSOR_INTERVAL_MS   = 2500UL;  // >= 2000 ms for DHT22
constexpr unsigned long PUBLISH_INTERVAL_MS  = 5000UL;  // MQTT publish period
constexpr unsigned long WIFI_CONNECT_WAIT_MS = 10000UL; // Initial boot wait (non-blocking afterward)
constexpr unsigned long WIFI_RETRY_MS        = 20000UL; // Generous retry window (don't abort handshake)
constexpr unsigned long MQTT_RETRY_INIT_MS   = 5000UL;  // Initial MQTT backoff
constexpr unsigned long MQTT_RETRY_MAX_MS    = 30000UL; // Max MQTT backoff

// ------------------------- Wi-Fi & MQTT Settings ----------------------------
// Wokwi virtual Wi-Fi (for physical hardware, replace with your LAN credentials)
const char* WIFI_SSID     = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";
constexpr int32_t WIFI_CHANNEL = 6;  // Explicit int32_t for ESP32 Arduino Core 3.x

// Public HiveMQ demo broker (unencrypted TCP - DEMO ONLY, NOT FOR PRODUCTION)
const char* MQTT_BROKER = "broker.hivemq.com";
constexpr uint16_t MQTT_PORT = 1883;
const char* NODE_ID = "node1";

// Required MQTT Topics
const char* TOPIC_TEMPERATURE = "farm/node1/temperature";
const char* TOPIC_HUMIDITY    = "farm/node1/humidity";
const char* TOPIC_MOISTURE    = "farm/node1/moisture";
const char* TOPIC_LIGHT       = "farm/node1/light";
const char* TOPIC_STATUS      = "farm/node1/status";

// ------------------------- Global Objects & State ---------------------------
DHTesp dht;
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

struct SensorState {
  float temperatureC     = NAN;
  float humidityPct      = NAN;
  bool  dhtValid         = false;
  char  dhtStatus[24]    = "INIT";
  uint32_t dhtErrorCount = 0;

  int   soilRaw          = 0;
  float soilMoisturePct  = 0.0f;

  int   ldrRaw           = 0;
  float ldrVoltage       = 0.0f;
  float lightLux         = 0.0f;
  float lightPct         = 0.0f;
  const char* lightLevel = "Unknown";

  bool  pumpOn           = false;
  unsigned long sampleSeq = 0;
};

SensorState state;

char mqttClientId[40];
unsigned long lastSensorMs      = 0;
unsigned long lastDhtReadMs     = 0;
unsigned long lastPublishMs     = 0;
unsigned long lastWifiAttemptMs = 0;
unsigned long lastMqttAttemptMs = 0;
unsigned long mqttBackoffMs     = MQTT_RETRY_INIT_MS;
uint8_t       wifiRetryCount    = 0;
bool wifiScanDiagDone           = false;
bool firstReadDone              = false;
bool publishImmediatelyOnMqtt   = false;

// ------------------------- Helper Functions ---------------------------------
void setPumpOutput(bool on) {
  state.pumpOn = on;
  const bool pinLevel = PUMP_ACTIVE_HIGH ? on : !on;
  digitalWrite(PUMP_PIN, pinLevel ? HIGH : LOW);
}

int readAveragedADC(uint8_t pin, uint8_t samples) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < samples; i++) {
    sum += analogRead(pin);
    delayMicroseconds(200);
  }
  return static_cast<int>(sum / samples);
}

const char* classifyLight(float lux) {
  if (lux < 10.0f)   return "Dark";
  if (lux < 200.0f)  return "Dim / Shade";
  if (lux < 1000.0f) return "Moderate";
  return "Bright Daylight";
}

float calculateMoisturePercent(int rawAdc) {
  // Works for both normal (SOIL_ADC_WET > SOIL_ADC_DRY) and
  // inverted capacitive sensors (SOIL_ADC_DRY > SOIL_ADC_WET).
  if (SOIL_ADC_WET == SOIL_ADC_DRY) {
    return 0.0f;
  }
  float pct = (static_cast<float>(rawAdc - SOIL_ADC_DRY) * 100.0f) /
              static_cast<float>(SOIL_ADC_WET - SOIL_ADC_DRY);
  return constrain(pct, 0.0f, 100.0f);
}

void readSoilAndLight() {
  // Soil Moisture (GPIO 34)
  state.soilRaw = readAveragedADC(SOIL_MOISTURE_PIN, ADC_SAMPLES);
  state.soilMoisturePct = calculateMoisturePercent(state.soilRaw);

  // LDR Light Sensor (GPIO 35)
  state.ldrRaw = readAveragedADC(LDR_PIN, ADC_SAMPLES);
  int safeAdc = constrain(state.ldrRaw, 1, 4094);
  state.ldrVoltage = (static_cast<float>(safeAdc) / ADC_MAX) * VCC_VOLTS;

  // Voltage divider on wokwi-photoresistor-sensor:
  //   V_AO = VCC * R_fixed / (R_ldr + R_fixed)
  //   => R_ldr = R_fixed * (VCC - V_AO) / V_AO
  float resistanceKOhm = LDR_R_FIXED * (VCC_VOLTS - state.ldrVoltage) / state.ldrVoltage;
  if (resistanceKOhm < 0.01f) resistanceKOhm = 0.01f;

  // Lux conversion from LDR characteristic curve (gamma, RL10)
  float lux = powf((LDR_RL10 * powf(10.0f, LDR_GAMMA)) / resistanceKOhm, 1.0f / LDR_GAMMA);
  if (!isfinite(lux) || lux < 0.0f) lux = 0.0f;
  if (lux > 100000.0f) lux = 100000.0f;

  state.lightLux   = lux;
  state.lightPct   = constrain((static_cast<float>(state.ldrRaw) / ADC_MAX) * 100.0f, 0.0f, 100.0f);
  state.lightLevel = classifyLight(lux);
}

// Datasheet-exact 40-bit AM2302/DHT22 edge-capture reader (fast gpio_get_level).
// Works around Wokwi ESP32 timing glitches while verifying strict 8-bit checksum.
bool readDHT22Direct(uint8_t pin, float& outTempC, float& outHumPct, const char*& outStatus) {
  const gpio_num_t g = static_cast<gpio_num_t>(pin);
  uint16_t lowUs[45]  = {0};
  uint16_t highUs[45] = {0};
  int highCount = 0;
  int lowCount  = 0;

  // Start signal: pull bus LOW for 2 ms, release immediately to pull-up
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  delay(2);
  pinMode(pin, INPUT_PULLUP);

  // Wait for initial LOW response from DHT22 (ACK_LOW ~80 us)
  unsigned long t0 = micros();
  while (gpio_get_level(g) == HIGH) {
    if ((micros() - t0) > 300) {
      outStatus = "TIMEOUT_ACK_LOW";
      return false;
    }
  }

  // Capture alternating LOW/HIGH pulses until bus stays HIGH (>140 us) or buffer full
  for (int pair = 0; pair < 44; pair++) {
    unsigned long ts = micros();
    while (gpio_get_level(g) == LOW) {
      if ((micros() - ts) > 200) break;
    }
    lowUs[lowCount++] = static_cast<uint16_t>(micros() - ts);

    ts = micros();
    bool endedIdle = false;
    while (gpio_get_level(g) == HIGH) {
      if ((micros() - ts) > 150) {
        endedIdle = true;
        break;
      }
    }
    if (endedIdle) break;
    highUs[highCount++] = static_cast<uint16_t>(micros() - ts);
  }

  // Expected: 41 HIGH pulses (1x ACK_HIGH ~80 us + 40x data bits ~26us/'0' or ~70us/'1')
  // Wait: sometimes MCU misses ACK_LOW/ACK_HIGH edge and captures exact 40 data pulses.
  if (highCount < 40) {
    Serial.printf("[DHT22 DBG] Captured lows=%d highs=%d | first highs: %u,%u,%u,%u,%u,%u\n",
                  lowCount, highCount,
                  highUs[0], highUs[1], highUs[2], highUs[3], highUs[4], highUs[5]);
    outStatus = "SHORT_FRAME";
    return false;
  }

  // Take the LAST 40 HIGH pulses (skips ACK_HIGH cleanly even if present!)
  const int startIdx = highCount - 40;
  uint8_t bytes[5] = {0, 0, 0, 0, 0};
  for (int i = 0; i < 40; i++) {
    bytes[i / 8] <<= 1;
    if (highUs[startIdx + i] > 45) {
      bytes[i / 8] |= 1;
    }
  }

  uint8_t sum = static_cast<uint8_t>(bytes[0] + bytes[1] + bytes[2] + bytes[3]);
  if (sum != bytes[4]) {
    Serial.printf("[DHT22 DBG] CHECKSUM highs=%d bytes=%02X %02X %02X %02X %02X (sum=%02X) | h[0..5]=%u,%u,%u,%u,%u,%u\n",
                  highCount, bytes[0], bytes[1], bytes[2], bytes[3], bytes[4], sum,
                  highUs[startIdx], highUs[startIdx+1], highUs[startIdx+2],
                  highUs[startIdx+3], highUs[startIdx+4], highUs[startIdx+5]);
    outStatus = "CHECKSUM";
    return false;
  }

  uint16_t rawHum  = (static_cast<uint16_t>(bytes[0]) << 8) | bytes[1];
  uint16_t rawTemp = (static_cast<uint16_t>(bytes[2]) << 8) | bytes[3];
  float hum  = rawHum * 0.1f;
  float temp = (rawTemp & 0x7FFF) * 0.1f;
  if (rawTemp & 0x8000) temp = -temp;

  if (temp < -40.0f || temp > 80.0f || hum < 0.0f || hum > 100.0f) {
    outStatus = "OUT_OF_RANGE";
    return false;
  }

  outTempC  = temp;
  outHumPct = hum;
  outStatus = "OK";
  return true;
}

void readDHT22() {
  // Enforce strict >= 2000 ms hardware minimum between DHT22 reads
  unsigned long now = millis();
  if (lastDhtReadMs != 0 && (now - lastDhtReadMs < 2000UL)) {
    return;
  }
  lastDhtReadMs = now;

  float tempC = NAN;
  float humPct = NAN;
  const char* statusStr = "UNKNOWN";

  // Read genuine 40-bit DHT22 packet directly (avoids Wokwi DHTesp spinlock bug)
  bool valid = readDHT22Direct(DHT_PIN, tempC, humPct, statusStr);

  strncpy(state.dhtStatus, statusStr ? statusStr : "UNKNOWN", sizeof(state.dhtStatus) - 1);
  state.dhtStatus[sizeof(state.dhtStatus) - 1] = '\0';

  if (valid) {
    state.temperatureC  = tempC;
    state.humidityPct   = humPct;
    state.dhtValid      = true;
    state.dhtErrorCount = 0;
  } else {
    state.temperatureC = NAN;
    state.humidityPct  = NAN;
    state.dhtValid     = false;
    state.dhtErrorCount++;

    int busIdle = digitalRead(DHT_PIN);
    Serial.printf("[DHT22 ERROR] Status: %s | GPIO%u idle level: %s | Consecutive failures: %lu\n",
                  state.dhtStatus, DHT_PIN,
                  busIdle == HIGH ? "HIGH (pull-up OK)" : "LOW (check wiring/pull-up!)",
                  static_cast<unsigned long>(state.dhtErrorCount));
  }
}

void updateIrrigationLogic() {
  bool prevPump = state.pumpOn;

  if (!state.pumpOn && state.soilMoisturePct < MOISTURE_ON_THRESHOLD) {
    setPumpOutput(true);
    Serial.printf("[IRRIGATION] Soil moisture %.1f%% < %.1f%% threshold -> PUMP ON\n",
                  state.soilMoisturePct, MOISTURE_ON_THRESHOLD);
  } else if (state.pumpOn && state.soilMoisturePct >= MOISTURE_OFF_THRESHOLD) {
    setPumpOutput(false);
    Serial.printf("[IRRIGATION] Soil moisture %.1f%% >= %.1f%% safe threshold -> PUMP OFF\n",
                  state.soilMoisturePct, MOISTURE_OFF_THRESHOLD);
  }

  // Publish status immediately when pump state changes (if connected)
  if (prevPump != state.pumpOn && mqttClient.connected()) {
    publishStatus();
  }
}

void printSerialReport() {
  Serial.println("------------------------------------------------------------");
  Serial.printf("Sample #%lu | Uptime: %lu s | WiFi: %s | MQTT: %s\n",
                state.sampleSeq,
                millis() / 1000UL,
                WiFi.status() == WL_CONNECTED ? "CONNECTED" : "OFFLINE",
                mqttClient.connected() ? "CONNECTED" : "OFFLINE");

  if (state.dhtValid) {
    Serial.printf("  Temperature   : %.1f C\n", state.temperatureC);
    Serial.printf("  Humidity      : %.1f %%\n", state.humidityPct);
    Serial.printf("  DHT22 Status  : OK (%s)\n", state.dhtStatus);
  } else {
    Serial.printf("  Temperature   : N/A (DHT22 ERROR: %s)\n", state.dhtStatus);
    Serial.printf("  Humidity      : N/A (DHT22 ERROR: %s)\n", state.dhtStatus);
  }

  Serial.printf("  Soil Moisture : %.1f %% (Raw ADC: %d / 4095)\n",
                state.soilMoisturePct, state.soilRaw);
  Serial.printf("  Light Level   : %.1f lux | %.1f %% (%s, Raw ADC: %d, %.2f V)\n",
                state.lightLux, state.lightPct, state.lightLevel,
                state.ldrRaw, state.ldrVoltage);
  Serial.printf("  Pump Status   : %s (ON < %.0f%% | OFF >= %.0f%%)\n",
                state.pumpOn ? "ON" : "OFF",
                MOISTURE_ON_THRESHOLD, MOISTURE_OFF_THRESHOLD);
  Serial.println("------------------------------------------------------------");
}

// ------------------------- Wi-Fi & MQTT Helpers -----------------------------
const char* wifiStatusToString(wl_status_t st) {
  switch (st) {
    case WL_IDLE_STATUS:     return "IDLE";
    case WL_NO_SSID_AVAIL:   return "NO_SSID_AVAIL";
    case WL_SCAN_COMPLETED:  return "SCAN_COMPLETED";
    case WL_CONNECTED:       return "CONNECTED";
    case WL_CONNECT_FAILED:  return "CONNECT_FAILED";
    case WL_CONNECTION_LOST: return "CONNECTION_LOST";
    case WL_DISCONNECTED:    return "DISCONNECTED";
    default:                 return "UNKNOWN";
  }
}

void onWiFiEvent(WiFiEvent_t event, WiFiEventInfo_t info) {
  if (event == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    wifiRetryCount = 0;
    publishImmediatelyOnMqtt = true;
    Serial.print("[WIFI] Connected! IP: ");
    Serial.print(WiFi.localIP());
    Serial.printf(" | RSSI: %d dBm | Channel: %d\n", WiFi.RSSI(), WiFi.channel());
  } else if (event == ARDUINO_EVENT_WIFI_STA_DISCONNECTED) {
    Serial.printf("[WIFI] Disconnected (reason=%u)\n", info.wifi_sta_disconnected.reason);
  }
}

void buildClientId() {
  uint64_t mac = ESP.getEfuseMac();
  snprintf(mqttClientId, sizeof(mqttClientId), "SmartAgri-%s-%06llX",
           NODE_ID, static_cast<unsigned long long>(mac & 0xFFFFFFULL));
}

void startWiFiAttempt(bool useAutoChannelFallback) {
  lastWifiAttemptMs = millis();
  if (useAutoChannelFallback) {
    Serial.printf("[WIFI] Retrying '%s' (auto-channel scan)...\n", WIFI_SSID);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  } else {
    Serial.printf("[WIFI] Connecting to '%s' (channel %ld)...\n",
                  WIFI_SSID, static_cast<long>(WIFI_CHANNEL));
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD, WIFI_CHANNEL);
  }
}

void ensureWiFi(bool blockBriefly) {
  wl_status_t st = WiFi.status();
  if (st == WL_CONNECTED) return;

  unsigned long now = millis();
  if (!blockBriefly && (now - lastWifiAttemptMs < WIFI_RETRY_MS)) return;

  if (!blockBriefly) {
    wifiRetryCount++;
    Serial.printf("[WIFI] Status: %s (retry #%u)\n", wifiStatusToString(st), wifiRetryCount);

    // One-time network scan diagnostic if Wokwi-GUEST hasn't connected yet
    if (!wifiScanDiagDone && wifiRetryCount == 1) {
      wifiScanDiagDone = true;
      Serial.println("[WIFI] Scanning visible networks (one-time diagnostic)...");
      int n = WiFi.scanNetworks(false, false, false, 150);
      if (n <= 0) {
        Serial.println("[WIFI DIAG] 0 networks found! Check Wokwi Wi-Fi gateway (crossed-out icon): disable ad-blocker/VPN/Edge Strict Tracking or refresh tab.");
      } else {
        for (int i = 0; i < n && i < 6; i++) {
          Serial.printf("  - SSID: '%s' | Ch: %d | RSSI: %d dBm\n",
                        WiFi.SSID(i).c_str(), WiFi.channel(i), WiFi.RSSI(i));
        }
      }
      WiFi.scanDelete();
    }
  }

  // Wokwi-official connection pattern (channel 6 first, auto-channel fallback on even retries)
  bool autoScan = (!blockBriefly && (wifiRetryCount % 2 == 0));
  startWiFiAttempt(autoScan);

  if (blockBriefly) {
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED && (millis() - start < WIFI_CONNECT_WAIT_MS)) {
      delay(250);
      Serial.print('.');
    }
    Serial.println();
    if (WiFi.status() == WL_CONNECTED) {
      Serial.printf("[WIFI] Ready! IP: %s\n", WiFi.localIP().toString().c_str());
    } else {
      Serial.printf("[WIFI] Not connected yet (status: %s). Continuing local monitoring; retrying in %lu s.\n",
                    wifiStatusToString(WiFi.status()), WIFI_RETRY_MS / 1000UL);
    }
  }
}

bool publishJson(const char* topic, const JsonDocument& doc, bool retained = false) {
  char payload[256];
  size_t len = serializeJson(doc, payload, sizeof(payload));
  if (len == 0 || len >= sizeof(payload)) {
    Serial.printf("[MQTT] Serialization error for topic %s\n", topic);
    return false;
  }
  bool ok = mqttClient.publish(topic, payload, retained);
  if (!ok) {
    Serial.printf("[MQTT] Publish FAILED -> %s\n", topic);
  }
  return ok;
}

void publishStatus() {
  JsonDocument doc;
  doc["node"]               = NODE_ID;
  doc["online"]             = true;
  doc["pump"]               = state.pumpOn ? "ON" : "OFF";
  doc["pump_active"]        = state.pumpOn;
  doc["mode"]               = "AUTO";
  doc["dht_ok"]             = state.dhtValid;
  doc["dht_status"]         = state.dhtStatus;
  doc["threshold_on"]       = MOISTURE_ON_THRESHOLD;
  doc["threshold_off"]      = MOISTURE_OFF_THRESHOLD;
  doc["uptime_s"]           = millis() / 1000UL;
  doc["rssi"]               = (WiFi.status() == WL_CONNECTED) ? WiFi.RSSI() : 0;
  doc["seq"]                = state.sampleSeq;
  publishJson(TOPIC_STATUS, doc, true);
}

void publishAllTelemetry() {
  if (!mqttClient.connected()) return;

  bool okAll = true;

  // 1. Temperature
  {
    JsonDocument doc;
    doc["node"]  = NODE_ID;
    if (state.dhtValid) {
      doc["value"] = roundf(state.temperatureC * 10.0f) / 10.0f;
    } else {
      doc["value"] = nullptr;
    }
    doc["unit"]   = "C";
    doc["valid"]  = state.dhtValid;
    doc["status"] = state.dhtStatus;
    doc["uptime_s"] = millis() / 1000UL;
    okAll &= publishJson(TOPIC_TEMPERATURE, doc, false);
  }

  // 2. Humidity
  {
    JsonDocument doc;
    doc["node"]  = NODE_ID;
    if (state.dhtValid) {
      doc["value"] = roundf(state.humidityPct * 10.0f) / 10.0f;
    } else {
      doc["value"] = nullptr;
    }
    doc["unit"]   = "%";
    doc["valid"]  = state.dhtValid;
    doc["status"] = state.dhtStatus;
    doc["uptime_s"] = millis() / 1000UL;
    okAll &= publishJson(TOPIC_HUMIDITY, doc, false);
  }

  // 3. Soil Moisture
  {
    JsonDocument doc;
    doc["node"]     = NODE_ID;
    doc["value"]    = roundf(state.soilMoisturePct * 10.0f) / 10.0f;
    doc["unit"]     = "%";
    doc["raw_adc"]  = state.soilRaw;
    doc["valid"]    = true;
    doc["pump"]     = state.pumpOn ? "ON" : "OFF";
    doc["uptime_s"] = millis() / 1000UL;
    okAll &= publishJson(TOPIC_MOISTURE, doc, false);
  }

  // 4. Light Intensity
  {
    JsonDocument doc;
    doc["node"]     = NODE_ID;
    doc["value"]    = roundf(state.lightLux * 10.0f) / 10.0f;
    doc["unit"]     = "lux";
    doc["percent"]  = roundf(state.lightPct * 10.0f) / 10.0f;
    doc["level"]    = state.lightLevel;
    doc["raw_adc"]  = state.ldrRaw;
    doc["voltage"]  = roundf(state.ldrVoltage * 100.0f) / 100.0f;
    doc["valid"]    = true;
    doc["uptime_s"] = millis() / 1000UL;
    okAll &= publishJson(TOPIC_LIGHT, doc, false);
  }

  // 5. System & Pump Status (retained)
  publishStatus();

  if (okAll) {
    Serial.println("[MQTT] Telemetry published to farm/node1/{temperature,humidity,moisture,light,status}");
  }
}

void ensureMQTT() {
  if (WiFi.status() != WL_CONNECTED) return;
  if (mqttClient.connected()) return;

  unsigned long now = millis();
  if (lastMqttAttemptMs != 0 && (now - lastMqttAttemptMs < mqttBackoffMs)) return;
  lastMqttAttemptMs = now;

  Serial.printf("[MQTT] Connecting to %s:%u as '%s'...\n",
                MQTT_BROKER, MQTT_PORT, mqttClientId);

  const char* lwtPayload = "{\"node\":\"node1\",\"online\":false,\"pump\":\"OFF\",\"reason\":\"lwt_disconnect\"}";
  bool connected = mqttClient.connect(
      mqttClientId,
      nullptr, nullptr,         // Public demo broker (no auth)
      TOPIC_STATUS, 0, true,    // Last Will topic, QoS 0, retained
      lwtPayload
  );

  if (connected) {
    Serial.println("[MQTT] Connected to HiveMQ public broker!");
    mqttBackoffMs = MQTT_RETRY_INIT_MS;
    publishImmediatelyOnMqtt = true;
    publishStatus();
  } else {
    Serial.printf("[MQTT] Connection failed (rc=%d). Retrying in %lu s.\n",
                  mqttClient.state(), mqttBackoffMs / 1000UL);
    mqttBackoffMs = min(mqttBackoffMs * 2UL, MQTT_RETRY_MAX_MS);
  }
}

// ------------------------- Arduino Setup & Loop -----------------------------
void setup() {
  Serial.begin(115200);
  delay(200);

  Serial.println();
  Serial.println("============================================================");
  Serial.println("   IoT-Enabled Smart Agriculture Monitoring System");
  Serial.println("   ESP32 Firmware v2.0 | Wokwi + HiveMQ MQTT Demo");
  Serial.println("============================================================");
  Serial.printf("Pins -> Soil: GPIO%u | DHT22: GPIO%u | LDR: GPIO%u | Pump LED: GPIO%u\n",
                SOIL_MOISTURE_PIN, DHT_PIN, LDR_PIN, PUMP_PIN);
  Serial.printf("Irrigation -> ON < %.0f%% | OFF >= %.0f%% (Hysteresis)\n",
                MOISTURE_ON_THRESHOLD, MOISTURE_OFF_THRESHOLD);
  Serial.printf("MQTT Broker -> %s:%u (PUBLIC DEMO - NOT FOR PRODUCTION)\n",
                MQTT_BROKER, MQTT_PORT);

  // Configure Pump Output (safe default OFF)
  pinMode(PUMP_PIN, OUTPUT);
  setPumpOutput(false);

  // Configure ESP32 12-bit ADC with 11dB attenuation (full ~0..3.3V span)
  analogReadResolution(12);
  analogSetPinAttenuation(SOIL_MOISTURE_PIN, ADC_11db);
  analogSetPinAttenuation(LDR_PIN, ADC_11db);

  // Initialize DHT22 sensor on GPIO 4 (pull-up enabled + 10k external resistor)
  pinMode(DHT_PIN, INPUT_PULLUP);
  dht.setup(DHT_PIN, DHTesp::DHT22);
  Serial.printf("[DHT22] Initialized on GPIO %u (DHTesp::DHT22). Waiting %lu ms for stabilization...\n",
                DHT_PIN, DHT_WARMUP_MS);
  delay(DHT_WARMUP_MS);

  // Configure Wi-Fi STA mode once (Wokwi-official clean pattern)
  WiFi.mode(WIFI_STA);
  WiFi.onEvent(onWiFiEvent);

  // Build unique MQTT client ID and configure broker
  buildClientId();
  mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
  mqttClient.setBufferSize(512);
  mqttClient.setKeepAlive(30);

  // Connect Wi-Fi (bounded wait at startup; non-blocking retry afterward)
  ensureWiFi(true);
  ensureMQTT();

  Serial.println("[SYSTEM] Monitoring loop started.");
}

void loop() {
  unsigned long now = millis();

  // Keep Wi-Fi and MQTT alive (non-blocking)
  ensureWiFi(false);
  if (WiFi.status() == WL_CONNECTED) {
    ensureMQTT();
    if (mqttClient.connected()) {
      mqttClient.loop();
    }
  }

  // Sensor sampling + irrigation automation every 2500 ms (>= 2s DHT22 rule)
  if (!firstReadDone || (now - lastSensorMs >= SENSOR_INTERVAL_MS)) {
    firstReadDone = true;
    lastSensorMs = now;
    state.sampleSeq++;

    readSoilAndLight();
    readDHT22();
    updateIrrigationLogic();
    printSerialReport();
  }

  // MQTT telemetry publishing every 5000 ms (or immediately after reconnect)
  if (mqttClient.connected() &&
      (publishImmediatelyOnMqtt || (now - lastPublishMs >= PUBLISH_INTERVAL_MS))) {
    publishImmediatelyOnMqtt = false;
    lastPublishMs = now;
    publishAllTelemetry();
  }

  delay(20);  // Yield to ESP32 FreeRTOS Wi-Fi/TCP stack
}
