# 🛰️ Satellites

**Settings → Devices → Satellites** on the panel · **Satellites** tab in the editor

A satellite is a cheap **ESP32** that you place anywhere in the vehicle – at the gas
locker, under the bed next to the fresh water tank, in the utility compartment. It reads Bluetooth devices and its own
sensors and sends the values to the panel. This saves memory and radio time on the panel (Bluetooth and Wi-Fi share
one antenna there) and bridges distances Bluetooth alone cannot cover.

## Topics

| Page | Content |
|---|---|
| [Chips and boards](EN-Satellite-Boards) | supported ESP32, ESP32-C3 with OLED, 16-channel relay board, Waveshare 8-relay board, 4-channel MOSFET board |
| [Setup](EN-Satellite-Setup) | flashing, connecting to the panel with the button, the satellite's own Wi-Fi |
| [Wiring (with pictures)](EN-Satellite-Wiring) | DS18B20, tank probes, relays, buttons, analog, MPU-6050 |
| [Tank probes](EN-Satellite-Tank-Probes) | stainless steel rods, resistor ladder, protection against corrosion, contactless XKC-Y25 sensors |
| [IR satellite](EN-Satellite-IR) | IR LEDs as remote control for MaxxFan, Truma Saphir and others *(beta, since 0.2.28)* |
| [Calming the tilt](EN-Satellite-Tilt) | filter stages for the MPU-6050 |
| [Spirit level](EN-Spirit-Level) | what the panel makes of the tilt |

## What a satellite reads and switches

| Type | Capacity | Notes |
|---|---|---|
| ⛽ Truma LevelControl, 🛢️ Mopeka, ☀️ Victron | via Bluetooth | same modules as in the panel |
| 🔋 Batteries, power stations, Renogy, sensors *(Beta)* | via Bluetooth, up to 6 devices | the same battery module as in the panel: all values, power station outputs switchable. Only ESP32-C3, -C5, -C6 and -S3 (not enough internal memory on the classic ESP32) |
| 🔥 Diesel heater, ❄️ cool box *(Beta)* | via Bluetooth | controllable from the panel (on/off, level or set point); part of the battery module, so only ESP32-C3, -C5, -C6 and -S3 |
| 🔥 Heater on the LIN bus *(Beta)* | Truma CP Plus, Truma Combi direct, Alde Compact | LIN transceiver ([on Amazon](https://link.amazon/B0iOdFabL)) on a serial port; on the panel a heater tile with control page |
| 🧊 [Fridge on the CI-BUS](EN-Fridge) *(beta, since 0.2.66)* | Dometic RC10/RM/RML, Thetford, other Dometic devices, Truma Aventa/Saphir | second LIN transceiver; on the panel values under the satellite, Truma AC as a climate tile (not on display satellites) |
| 🔥 [Truma Trumatic C](EN-Heater-Trumatic-C) *(Beta, since 0.2.37)* | replace the analogue control panel: winter/summer/off, room temperature 5–30 °C, boiler 40/60 °C, lamps | relays, PhotoMOS and optocouplers at panel connector X2; on the panel a heater tile |
| 💧 [Tank probes](EN-Satellite-Tank-Probes) | up to 4 tanks, up to 5 probes or 8 level sensors each | rods of different lengths or contactless sensors (XKC-Y25, beta), each with its own percentage step |
| 🌡️ DS18B20 | up to 8 sensors on one GPIO | 1-Wire, search sensors with a button, offset per sensor |
| 📈 Analog | up to 4 inputs (ADC1, see [chips](EN-Satellite-Boards)) | two points to convert mV into the value |
| 📐 MPU-6050 (GY-521) – [spirit level](EN-Spirit-Level) | tilt, lengthwise and crosswise | zero point via button, [smoothing](EN-Satellite-Tilt) |
| 🔌 Switches | up to 8 outputs (relays), 16 with the relay board (`satellite-relay16`, 2× 74HC595), 8 with the Waveshare 8-relay board (`satellite-relay8`) | active low selectable, state after boot: off / on / last |
| 🌈 Dimmers and colour lights *(Beta)* | selectable per switch: dimmer (1 channel), warm/cold white (2), RGB (3), RGBW (4) | PWM outputs for MOSFET/LED drivers; on the panel a light window with colour wheel or colour temperature, in Home Assistant as a light with brightness (relays stay switches) |
| 🔘 Inputs | up to 8 contacts or buttons | pull-up and invert selectable |

## Two ways to the panel

Each can be switched on separately on the satellite (both are off by default):

- **UDP** over Wi-Fi straight to the panel (port 47811, broadcast or fixed panel IP) – **no server needed**. Values
  and switch commands are encrypted with the shared **satellite password** (AES-CTR). Setting up
  [with the button](EN-Satellite-Setup) switches UDP on automatically.
- **MQTT** via a broker, with **Home Assistant discovery** – the values then also show up in Home Assistant.
  Topics: `panelsat/<id>/sensor/<point>`, switch with `panelsat/<id>/switch/<point>/set` (`ON` / `OFF` / `TOGGLE`).

Bluetooth is only used for **setup** – as a data path it was too slow. The evaluated Bluetooth devices (Truma,
Mopeka, Victron, batteries …) are off by default too: on the satellite only switch on what it should read.

## Just like on the panel *(since 0.2.27, Beta)*

Batteries, power stations, heaters and cool boxes on a satellite
show up on the panel like its own devices – same tiles, all values, and they can be controlled from there (outputs,
heater, cool box). Commands take the same way as the values: via RS485 with acknowledgement, via UDP encrypted (each
command works only once) or via MQTT. These devices are set up, renamed and removed in the **satellite's** web
interface; the panel lists them in its settings under “On satellites”. Panel and satellite both need at least 0.2.27.

The panel needs `satellites = 1` under `[features]` in `platformio.ini` (default).

---

← Back to the [start page](EN-Home)
