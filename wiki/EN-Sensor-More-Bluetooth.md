# 📡 More Bluetooth devices

**Settings → Sensors → "More Bluetooth devices"** · Status: *beta, not tested on any device* · since 0.2.28

The panel listens to these devices via Bluetooth (or connects to them). The values appear in the device list like the
ports of a satellite called **"BT-Geräte"** – each with the device name in front.

## What works

| Device | Link | Values |
|---|---|---|
| **Govee** H5072, H5075, H5074, H5179, H5101, H5102, H5177 … | listen only | temperature, humidity, battery |
| **Inkbird** IBS-TH, IBS-TH2, ITH-11-B/13-B/21-B | listen only | temperature, humidity, battery |
| **Xiaomi** with original firmware (LYWSD03MMC, MJWSD05MMC …) | listen only, **bindkey needed** | temperature, humidity, battery |
| **BM2** battery monitor (starter battery) | listen only | voltage, state of charge |
| **Junctek KG-F / KH-F** battery monitor (module "BTG…") | connection | voltage, current (+ charge / − discharge), power, remaining capacity, time left, temperature |
| **LevelMate Pro** leveling sensor | connection, read only | tilt side and front/rear in cm, temperature |
| **Xantrex Freedom X / XC** inverter-charger (name "ID…") | connection | AC in/out, load W and %, battery, charge current, state of charge, frequency, mode; **inverter on/off** |

Not included: BM6 (different key), Junctek KM-F (Wi-Fi only), Xiaomi with old encryption (v2/v3).
Xiaomi sensors with **pvvx/ATC firmware** already work via [BTHome](EN-Sensor-BTHome).

## Connection

Bluetooth only, no wires. Close the vendor app on your phone if the device needs a connection (Junctek, LevelMate, Xantrex) –
it only talks to one device. The panel keeps at most **one** such connection at a time.

## Setup

1. Editor → **Sensors** → **More Bluetooth devices** → **Search devices** (60 s).
2. Tap a device found – it then shows at the top of the list with status "Receiving".
3. **Xiaomi:** enter the **bindkey** (32 hex characters). It comes from the Mi Home app, e.g. read it with the
   "Xiaomi Cloud Tokens Extractor".
4. Drag values from the device list under **"BT-Geräte"** onto the panel.

## Good to know

- Junctek: the shunt has no state of charge in % – the remaining capacity in Ah is shown.
- Govee H5074/H5179 only send values on request – the panel then scans actively (a bit more radio traffic).
- Protocols and sources (all MIT or Apache, own implementation):
  [docs/protokolle/blesens.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/blesens.md).

---

← Back to [Sensors](EN-Sensors)
