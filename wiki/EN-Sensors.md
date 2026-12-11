# 📡 Sensors

**Settings → Sensors** on the panel · **Sensors** tab in the editor

## Operation

- **Sensors → Search sensors** (on the panel) or the **[Bluetooth search](EN-Bluetooth-Search)** in the editor, add
  the sensor found, drag the tile onto the panel.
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

## Wired sensors directly on the panel *(from 0.2.35, beta, untested)*

The same sensors as on a satellite can also be wired straight to the panel: **Settings → Sensors → Wired sensors** →
"+ Sensor". Every value appears as its own device under "Sensors" (tiles, rules, Home Assistant). No sensor is set up
by default; nothing is measured until one is added.

| Type | Connection |
|---|---|
| Climate: BME280/BMP280, SHT3x/4x, AHT20, SCD40/41 (CO₂) | I²C |
| Current: INA219/INA226 · precise voltages: ADS1115 | I²C |
| **MPU-6050** (tilt for the [spirit level](EN-Spirit-Level)) | I²C |
| DHT22 · HX711 load cell · flow (YF-S201) | GPIO |
| **DS18B20** temperature probes (up to 4 on one pin, 4.7 kΩ to 3.3 V) | GPIO (1-Wire) |
| **Analog input** (voltage, free two-point conversion, own unit) | analog pin |
| Tank: ultrasonic, float with resistive sender, float switches | GPIO / analog pin |
| **Tank: probes** – rods per GPIO, contactless XKC-Y25 or resistor ladder on one analog pin (measured every 60 s) | GPIO / analog pin |
| **Contact / input** – door, window, switch, push button to GND (shown as "closed/open" or "on/off"). Voltages such as 12 V only through an optocoupler! | GPIO |

- **CrowPanel P4:** I²C sensors go to the I²C connector **J13** (HY2.0: 1 SCL, 2 SDA, 3 3.3 V, 4 GND) – leave SDA/SCL
  empty. Or enter your own pins (second bus).
- **S3 panels:** I²C on two free GPIOs. The board's wiki page lists the free pins – pins used by display, touch, SD card
  or radio chip disturb the panel.
- Not in the round 1.46″, the Freenove 2.8″ and the Victron editions (no room or no free pins).

## Wired sensors (via a satellite)

Temperature sensors, tank probes, contacts, analog values and the tilt sensor for the spirit level can also be connected
to a **[satellite](EN-Satellites)** – a small ESP32 somewhere in the vehicle, handy when the sensor sits far from the
panel. How to connect them:
**[Satellites: wiring](EN-Satellite-Wiring)**. The **spirit level** has its own page: **[Spirit level](EN-Spirit-Level)**.

---

← Back to the [start page](EN-Home)
