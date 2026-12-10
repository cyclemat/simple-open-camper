# 🧩 ESPHome, Tasmota & co. (MQTT discovery)

**Settings → [MQTT](EN-MQTT)**

Devices that announce themselves on the broker via **Home Assistant discovery** are shown on the panel automatically –
without Home Assistant. **Tasmota** also works without any extra setting (Tasmota's own discovery). Each device appears
in the device list **like a satellite** (its own group with its name); drag tiles onto the panel from there. The values
also work in rules, the app, the live view and on extra displays.

## What works

| Type | Tile | Control on the panel |
|---|---|---|
| Sensor | value + unit (or text) | – |
| Binary sensor | door/window as "closed/open", otherwise "On/Off" | – |
| Switch, siren | On/Off | tap switches |
| Light | On/Off or brightness | tap switches; long press: brightness, colour temperature, colour |
| Button, scene | "Press" | tap triggers |
| Cover, awning, valve | Open/Closed or position | tap: Open · Stop · Close, position |
| Climate, heater, water heater, humidifier | current value, target and mode | tap: On/Off, target −/+, mode |
| Fan | On/Off or speed in % | tap switches; long press: speed, mode |
| Lock | Locked/Open | tap locks; unlocking only after confirmation |
| Number | value + unit | tap: slider and −/+ |
| Select | current option | tap: list |
| Text | text | tap: enter text |

The device's own safety features stay active – the panel only sends the same commands as Home Assistant.
*(Beta: cover, climate, fan, lock, number, select, text, buttons and light colour/brightness have not been tested with
real devices yet.)*

## Setup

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

   **Tasmota:** enter the broker under *Configuration → MQTT* – done. Relays, lights (brightness, colour temperature,
   colour), shutters and sensors arrive via Tasmota's own discovery. If you prefer the Home Assistant format,
   `SetOption19 1` works just as well.
3. After a few seconds "Found: … values from … devices" shows below the switch.

## Good to know

- Own satellites and Zigbee2MQTT devices are skipped (the panel knows them directly); the panel does not forward
  anything from discovery devices – no loop.
- Value templates are understood in the simple form (`{{ value }}`, `{{ value_json.ENERGY.Power }}`,
  `{{ value_json['AM2301'].Temperature }}`); calculations inside templates are not.
- The newer device-based discovery (`homeassistant/device/<id>/config`) is read as well.
- At most 250 values from discovery.

---

← Back to [MQTT](EN-MQTT)
