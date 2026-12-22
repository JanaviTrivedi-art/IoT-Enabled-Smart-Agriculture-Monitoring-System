"""
Simulated MQTT Telemetry Publisher (DEMO / DASHBOARD VERIFICATION ONLY).
Publishes the EXACT same JSON schema as sketch.ino to broker.hivemq.com:1883
so you can verify live MQTT <-> Web Dashboard / Node-RED end-to-end even
when Wokwi's browser Wi-Fi gateway is offline.

Usage:
  python test_mqtt_publisher.py          # continuous loop (Ctrl+C to stop)
  python test_mqtt_publisher.py --once   # send 1 cycle and exit (automated check)
"""
import json
import math
import sys
import time
import paho.mqtt.client as mqtt

BROKER = "broker.hivemq.com"
PORT = 1883
NODE_ID = "node1"
BASE = f"farm/{NODE_ID}"

ON_THRESH = 35.0
OFF_THRESH = 55.0

def classify_light(lux: float) -> str:
    if lux < 10:   return "Dark"
    if lux < 200:  return "Dim / Shade"
    if lux < 1000: return "Moderate"
    return "Bright Daylight"

import threading

def main():
    once = "--once" in sys.argv
    client_id = f"SmartAgri-SimPub-{int(time.time())}"
    received = {}
    connected_evt = threading.Event()
    subscribed_evt = threading.Event()

    def on_connect(c, userdata, flags, rc, properties=None):
        print(f"[MQTT] Connected to {BROKER}:{PORT} (rc={rc}) as {client_id}")
        c.subscribe(f"{BASE}/#")
        connected_evt.set()

    def on_subscribe(c, userdata, mid, reason_codes, properties=None):
        subscribed_evt.set()

    def on_message(c, userdata, msg):
        received[msg.topic] = msg.payload.decode()

    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, client_id=client_id)
    client.on_connect = on_connect
    client.on_subscribe = on_subscribe
    client.on_message = on_message
    client.connect(BROKER, PORT, 30)
    client.loop_start()

    if not connected_evt.wait(timeout=10):
        print("[MQTT] ERROR: Timed out waiting for CONNACK")
        client.loop_stop()
        return
    subscribed_evt.wait(timeout=5)
    moisture = 32.0
    pump_on = False
    seq = 0
    t0 = time.time()

    try:
        while True:
            seq += 1
            uptime = int(time.time() - t0)
            if not pump_on:
                moisture -= 3.2
            else:
                moisture += 4.5
            moisture = max(18.0, min(72.0, moisture))
            if not pump_on and moisture < ON_THRESH:
                pump_on = True
            elif pump_on and moisture >= OFF_THRESH:
                pump_on = False

            temp = round(28.5 + math.sin(seq * 0.4) * 2.0, 1)
            hum  = round(62.0 - math.sin(seq * 0.4) * 4.0, 1)
            lux  = round(480.0 + math.cos(seq * 0.3) * 320.0, 1)
            raw_soil = int(round((moisture / 100.0) * 4095))
            raw_ldr  = int(round(min(4094, max(100, lux * 3.1))))
            volt_ldr = round((raw_ldr / 4095.0) * 3.3, 2)

            payloads = {
                f"{BASE}/temperature": {"node": NODE_ID, "value": temp, "unit": "C", "valid": True, "status": "OK", "uptime_s": uptime, "source": "sim_test"},
                f"{BASE}/humidity":    {"node": NODE_ID, "value": hum,  "unit": "%", "valid": True, "status": "OK", "uptime_s": uptime, "source": "sim_test"},
                f"{BASE}/moisture":    {"node": NODE_ID, "value": round(moisture, 1), "unit": "%", "raw_adc": raw_soil, "valid": True, "pump": "ON" if pump_on else "OFF", "uptime_s": uptime, "source": "sim_test"},
                f"{BASE}/light":       {"node": NODE_ID, "value": lux, "unit": "lux", "percent": round((raw_ldr / 4095.0) * 100.0, 1), "level": classify_light(lux), "raw_adc": raw_ldr, "voltage": volt_ldr, "valid": True, "uptime_s": uptime, "source": "sim_test"},
                f"{BASE}/status":      {"node": NODE_ID, "online": True, "pump": "ON" if pump_on else "OFF", "pump_active": pump_on, "mode": "AUTO", "dht_ok": True, "dht_status": "OK", "threshold_on": ON_THRESH, "threshold_off": OFF_THRESH, "uptime_s": uptime, "rssi": -55, "seq": seq, "source": "sim_test"},
            }
            for topic, body in payloads.items():
                client.publish(topic, json.dumps(body), retain=topic.endswith("/status"))

            print(f"[PUB #{seq}] T={temp}C H={hum}% M={moisture:.1f}% L={lux}lux Pump={'ON' if pump_on else 'OFF'}")
            if once:
                time.sleep(1.5)
                print(f"[VERIFY] Echoed back {len(received)}/5 topics from {BROKER}:")
                for k in sorted(received):
                    print(f"  OK {k} -> {received[k]}")
                break
            time.sleep(3.0)
    except KeyboardInterrupt:
        print("\nStopped.")
    finally:
        client.loop_stop()
        client.disconnect()

if __name__ == "__main__":
    main()
