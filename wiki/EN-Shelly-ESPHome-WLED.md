# Shelly, ESPHome, Tasmota and WLED

### 🔌 Shelly via Bluetooth *(beta, untested)*

- For **Shelly Gen2, Gen3 and Gen4** (Plus, Pro, Mini …) – no Wi-Fi connection and no MQTT broker needed. P4, round
  panel (EC-S3-1.46) and Waveshare 7B. Gen1 has no Bluetooth: keep using Shelly over MQTT for those.
- Enable Bluetooth on the Shelly (Shelly app → Settings → Bluetooth).
- Panel: enable **Settings → Shelly (BT)**, “Search Shellys”, add the one found (name, password only if set on the
  Shelly). The editor has the same page under Settings.
- The panel connects briefly: state every 30 s, switching immediately (1–2 s). Switches, lights/dimmers, power and
  energy appear as tiles like the MQTT Shellys and also work in rules and on remote displays.

### 🧩 ESPHome, Tasmota & co. (MQTT discovery)

Devices that announce themselves on the broker via **Home Assistant discovery** are shown on the panel automatically –
without Home Assistant. Each device appears in the device list **like a satellite** (its own group with its name);
drag tiles onto the panel from there. Supported: **sensors** (value + unit), **binary sensors** (door, motion, water …),
**switches** and **lights** (on/off). The values also work in rules, the app, the live view and on extra displays.

1. Panel: **Settings → MQTT → "Show devices from MQTT discovery"** (off by default; prefix `homeassistant`, can be
   changed in the editor).
2. Connect the device to the same broker as the panel – in a camper the easiest is the panel's **built-in broker**.
   Example for ESPHome:

   ```yaml
   mqtt:
     broker: 192.168.4.1        # panel IP (panel Wi-Fi) or its address on your network
     username: !secret mqtt_user   # only if a user is set on the panel's broker
     password: !secret mqtt_pass
   ```

   Tasmota: enter the broker under *Configuration → MQTT* and set `SetOption19 1` (Home Assistant discovery).
3. After a few seconds "Found: … values from … devices" shows below the switch.

Own satellites and Zigbee2MQTT devices are skipped (the panel knows them directly); the panel does not forward anything
from discovery devices – no loop. Value templates are understood in the simple form (`{{ value }}`,
`{{ value_json.ENERGY.Power }}`); controls like numbers, selects or climate will come later.

### 🌈 WLED

- In WLED enable **Config → Sync Interfaces → MQTT**, enter the same broker and keep the device topic
  `wled/<name>`. The panel discovers the devices automatically.
- Colour temperature and effects are not available over MQTT – keep using the WLED app for those.
