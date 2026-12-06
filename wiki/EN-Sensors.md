# 📡 Sensors

**Settings → Sensors** on the panel · **Sensors** tab in the editor

## Operation

- **Sensors → Search sensors**, add the sensor found, drag the tile onto the panel.
- Encrypted sensors: enter the key in the **PIN / password** field.
- Most sensors broadcast openly – the panel only listens, the maker's app keeps working.

## Supported devices

| Device | Connection | Status |
|---|---|---|
| [BTHome](EN-Sensor-BTHome) (Shelly BLU, Xiaomi with pvvx …) | Bluetooth, listen only | beta, untested |
| [Ruuvi and SwitchBot](EN-Sensor-Ruuvi-SwitchBot) | Bluetooth, listen only | beta, untested |
| [More Bluetooth devices](EN-Sensor-More-Bluetooth) (Govee, Inkbird, Xiaomi with bindkey, BM2, Junctek, LevelMate, Xantrex, SkyRC, Berger/HY) | Bluetooth | beta, untested |
| [Thetford iNDUS](EN-Sensor-Thetford-iNDUS) | Bluetooth, short connection | beta, untested |
| [Simarine STRx tank sensors](EN-Gas-Simarine) | Bluetooth, listen only | STR1 tested, STR2/STR3 beta |

## Wired sensors (via a satellite)

Temperature sensors, tank probes, contacts, analog values and the tilt sensor for the spirit level are not connected
to the panel but to a **[satellite](EN-Satellites)** – a small ESP32 somewhere in the vehicle. How to connect them:
**[Satellites: wiring](EN-Satellite-Wiring)**. The **spirit level** has its own page: **[Spirit level](EN-Spirit-Level)**.

---

← Back to the [start page](EN-Home)
