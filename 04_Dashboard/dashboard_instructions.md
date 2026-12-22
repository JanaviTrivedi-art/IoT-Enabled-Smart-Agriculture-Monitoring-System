# Monitoring Dashboard Setup Instructions

Two dashboard options are provided so you can demonstrate the system in **Node-RED Dashboard** (as requested) **OR** immediately in any modern browser with zero setup using the included standalone web dashboard!

## Option 1: Standalone Web Dashboard (Zero Install — Instant Demo)

Open [`web_dashboard/index.html`](web_dashboard/index.html) directly in Chrome, Edge, or Firefox (double-click it, or serve via `python -m http.server 8080`).

- **Live MQTT Mode:** Connects over secure WebSockets to `wss://broker.hivemq.com:8884/mqtt` and subscribes to `farm/node1/#`. Works directly with your running Wokwi ESP32 simulation!
- **Demo Simulation Mode:** One-click toggle to generate clearly labeled *illustrative* sensor sweeps so you can demonstrate gauges, charts, hysteresis pump control, and DHT22 error states even offline.
- **Note:** Requires internet access to load `mqtt.js` / `Chart.js` from CDN for Live MQTT/rich charts; clean fallback SVG gauges and canvas chart work even offline! (Wait: let's build the standalone web dashboard with **self-contained pure SVG gauges & SVG/Canvas trend charts** + optional HiveMQ WSS via CDN `mqtt.js`, so it renders beautifully **100% offline** AND connects live to HiveMQ when online!)

## Option 2: Node-RED Dashboard (`flows.json`)

Node-RED was not pre-installed in this local environment, so `flows.json` is ready for direct import into any local Node-RED instance.

### Prerequisites
- Node.js (v18+ — current machine has `v26.15.1`)
- npm

### Step 1: Install Node-RED & Dashboard Package
```bash
npm install -g --unsafe-perm node-red
cd %USERPROFILE%\.node-red
npm install node-red-dashboard
```

### Step 2: Run Node-RED
```bash
node-red
```
Open the editor at `http://127.0.0.1:1880`.

### Step 3: Import the Flow
1. Click the top-right **Menu (☰)** → **Import**.
2. Select **select a file to import** → choose [`flows.json`](flows.json).
3. Click **Import** → click **Deploy** (red button top-right).
4. Verify the MQTT-in nodes show a green **`connected`** dot beneath them (broker: `broker.hivemq.com:1883`).

### Step 4: Open the Dashboard
Navigate to:
```
http://127.0.0.1:1880/ui
```

### Dashboard Widgets Included
- Project title banner: **Smart Agriculture Monitoring System** (green & white theme)
- Live **Temperature gauge (°C)** (`0–50°C`)
- Live **Humidity gauge (%)** (`0–100%`)
- Live **Soil Moisture gauge (%)** (`<35%` red, `35–55%` amber, `>=55%` green)
- Live **Light Intensity gauge (lux)** + condition badge
- **Water Pump ON/OFF indicator**
- **Automatic Irrigation status** (`IRRIGATING`, `HOLD / HYSTERESIS`, `OPTIMAL`)
- **ESP32 Node1 connection status** (live LWT-aware)
- **DHT22 health indicator** (`OK` vs explicit error code)
- **Last Data Received timestamp**
- **Historical trend charts** (Temperature & Humidity, Soil Moisture, Light Intensity — 1-hour rolling window)

### Security Note
`broker.hivemq.com:1883` is a public unencrypted demo broker. For production deployments, enable TLS (`usetls: true`, port `8883`), authentication, and ACLs in the MQTT broker config node inside Node-RED.
