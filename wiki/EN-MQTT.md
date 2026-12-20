# 📨 MQTT

**Settings → MQTT** on the panel · **MQTT** tab in the editor

## Operation

- **Broker** for Zigbee2MQTT: server, port, user, base topic – **or** the panel's **built-in broker** (enough on P4
  and the round panel, see [Panels and requirements](EN-Panels-and-Requirements)).
- **MQTT off** = no Zigbee2MQTT devices, everything else keeps running.
- **"Show devices from MQTT discovery"** (off by default): ESPHome, Tasmota & co. without Home Assistant.
- SMHUB Nano as Zigbee hub: [Configuration → SMHUB Nano](EN-Configuration).
- The Cerbo GX has its own MQTT connection, independent of this broker: [Cerbo GX](EN-Victron-Cerbo-GX).
- Satellites can also send via MQTT (with Home Assistant discovery): [Satellites](EN-Satellites).

## Devices over MQTT

| Device | What |
|---|---|
| Zigbee2MQTT | lights and switches, large networks too; plus sensors, contacts, motion sensors, covers, thermostats, fans, locks and settings (group "Zigbee2MQTT" in the device list, *beta*) |
| Shelly (Gen1 and Gen2+) | on the same broker; without Wi-Fi via [Bluetooth](EN-Shelly-Bluetooth) |
| [ESPHome, Tasmota & co.](EN-ESPHome-Tasmota) | via Home Assistant or Tasmota discovery: sensors, switches, lights with brightness/colour, covers, climate, fans, locks, buttons, numbers, selects |
| [WLED](EN-WLED) | LED strips |

## Custom MQTT topics

*(Beta, from 0.2.52 – not yet tested on real hardware)*

This turns the broker into the hub of your camper: enter any topics you like and the panel turns them into **tiles**
and **values for rules** – without Home Assistant, Zigbee2MQTT or discovery. Meant for everything that simply writes
to a topic: ESPEasy, your own ESP projects, Tasmota without discovery, Node-RED, scripts.

**Setup:** web interface → **Settings → MQTT → Custom MQTT topics → + Topic**, then **Save topics**. Up to 16
entries. Each entry then shows up in the device list under **MQTT-Topics** and can be dragged onto a page like any
other device.

| Field | Meaning |
|---|---|
| **Name** | name of the tile |
| **Type** | **Value** (show a number or text) or **Switch** (on/off, tappable) |
| **Topic** | the topic the values arrive on – written out exactly, the wildcards `+` and `#` are not supported |
| **JSON path** | empty = the whole content is the value. For JSON the way to the value, see below |
| **Unit** | value only: shown after the number (`°C`, `V`, `A`, `W`, `%` …) |
| **Command topic** | switch only: where the panel writes to when switching. Empty = same as the state topic |
| **Content on / off** | switch only: what is sent when switching on or off (default `ON` / `OFF`). If exactly this content arrives on the state topic, the tile shows on or off; `1`/`0`, `true`/`false`, `on`/`off` are accepted as well |
| **Keep the command on the broker (retain)** | the broker stores the last command – useful for devices that sleep in between |

**JSON path – deliberately simple:** names separated by dots, list positions in square brackets, counted from 0.

| Message | Path | Result |
|---|---|---|
| `21.5` | *(empty)* | 21.5 |
| `{"Temperature": 21.5}` | `Temperature` | 21.5 |
| `{"DS18B20": {"Temperature": 5.4}}` | `DS18B20.Temperature` | 5.4 |
| `{"sensors": [{"val": 12.6}, {"val": 3}]}` | `sensors[0].val` | 12.6 |
| `{"POWER": "ON"}` | `POWER` | ON (text, or switch on) |

Filters, wildcards and recursive search (full JSONPath) are not available – too heavy for the panel.

**Example Tasmota plug without discovery:** type *Switch*, state topic `stat/plug/POWER`, command topic
`cmnd/plug/POWER`, content on `ON`, off `OFF`.

**In the [rules](EN-Rules):**
- Trigger **MQTT topic … reports** – fires on *every* message, even if the value does not change (push buttons);
  with a value in the "equals" field only for exactly this content.
- Trigger **Device … changes** and the value **value of device** – as with any tile, e.g. for "temperature greater
  than 8" in the condition. This also works without a tile on a page.
- Action **MQTT send to** … **content** … – writes to any topic; `{name of a tile}` in the content is replaced by its
  value. This way panel values (battery, gas, temperatures) can be passed on to other devices.

**Good to know**
- Messages over 8 KB are skipped. Texts are cut to 48 characters, the tile shows 16.
- The panel never reports back what it has received. A rule that writes to a topic which triggers that same rule
  does run in a loop, though – you have to avoid that yourself.
- Without a connection to the broker, switching and "MQTT send" fail (hint on the panel, error on the rule).
- Troubleshooting: the serial command `mqttuser` lists all entries with the last value and a hint if the JSON path
  does not match.
- Memory: messages and JSON parsing live in PSRAM, not in the scarce internal memory.

---

← Back to the [start page](EN-Home)
