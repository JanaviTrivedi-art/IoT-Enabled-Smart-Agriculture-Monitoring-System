# MQTT Cloud Configuration

> [!WARNING]
> **Security Disclaimer (Demonstration Only):** `broker.hivemq.com:1883` is a **public, unencrypted MQTT broker with no authentication or ACLs**. Anyone can read or publish to `farm/node1/#`. **Do NOT use this configuration for production agriculture deployments or sensitive data.**

## Broker Settings

| Parameter | Value | Notes |
|---|---|---|
| **Broker Host** | `broker.hivemq.com` | HiveMQ Public MQTT Broker |
| **TCP Port (ESP32)** | `1883` | Unencrypted MQTT v3.1.1 |
| **WebSocket Port (Browser)** | `8000` (WS) / `8884` (WSS) | WSS (`wss://broker.hivemq.com:8884/mqtt`) used by the HTML dashboard |
| **Client ID** | `SmartAgri-node1-<MAC6>` | Dynamically generated from ESP32 eFuse MAC to avoid collisions |
| **Keep-Alive** | `30` seconds | Matches `PubSubClient` keep-alive |
| **Buffer Size** | `512` bytes | Supports full JSON payloads cleanly |
| **Publish Interval** | `5` seconds | Sensor read every `2.5 s`, telemetry publish every `5 s` |
| **QoS** | `0` (At most once) | Supported by `PubSubClient` publish |
| **Last Will & Testament (LWT)** | Topic: `farm/node1/status`, Retained: `true` | Payload: `{"node":"node1","online":false,"pump":"OFF","reason":"lwt_disconnect"}` |

## Reconnection Strategy

- Non-blocking reconnection inside `loop()` ensures **local smart irrigation automation continues uninterrupted** even when Wi-Fi or MQTT is offline.
- **Wi-Fi retry interval:** every `10 s`.
- **MQTT retry backoff:** starts at `5 s`, doubles on each failure (`5 s → 10 s → 20 s → 30 s` cap), resets to `5 s` on successful connection.
- On reconnect, the ESP32 immediately publishes an online status message (`online: true`) to `farm/node1/status`.

## Production Hardening Recommendations

1. Switch to **MQTTS (TLS)** on port `8883` using `WiFiClientSecure` and pinned CA certificates.
2. Enable **username/password** or **X.509 client certificate authentication**.
3. Configure **broker ACLs** restricting each node to its own topic prefix (`farm/<nodeId>/#`).
4. Use a **unique namespace** (e.g. `myorg/farm-prod-01/node1/...`) or a private broker (HiveMQ Cloud, EMQX, AWS IoT Core, Azure IoT Hub, or self-hosted Mosquitto).
5. Enable **QoS 1** with persistent sessions for critical irrigation state/alert topics.

## Quick Verification Commands

### Using Mosquitto CLI
```bash
mosquitto_sub -h broker.hivemq.com -p 1883 -t "farm/node1/#" -v
```

### Using Python (`paho-mqtt`)
```python
import paho.mqtt.client as mqtt

def on_message(client, userdata, msg):
    print(f"{msg.topic}: {msg.payload.decode()}")

c = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
c.on_message = on_message
c.connect("broker.hivemq.com", 1883, 30)
c.subscribe("farm/node1/#")
c.loop_forever()
```

### Using HiveMQ WebSocket Client
Open `https://www.hivemq.com/demos/websocket-client/`, connect to `broker.hivemq.com:8884` (SSL), and subscribe to `farm/node1/#`.
