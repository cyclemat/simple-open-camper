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
| Zigbee2MQTT | lights and switches, large networks too |
| Shelly (Gen1 and Gen2+) | on the same broker; without Wi-Fi via [Bluetooth](EN-Shelly-Bluetooth) |
| [ESPHome, Tasmota & co.](EN-ESPHome-Tasmota) | sensors, binary sensors, switches and lights via Home Assistant discovery |
| [WLED](EN-WLED) | LED strips |

---

← Back to the [start page](EN-Home)
