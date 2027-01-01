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
| **SkyRC spirit level** RVLevel / RVbalance ("Berger Smart Level" app) *(from 0.2.31)* | connection, read only | tilt side and front/rear in degrees, battery – also usable as sensor for the [spirit level](EN-Spirit-Level) |
| **SkyRC battery monitor** BatterySense, BatMonitor, BVM02, BVM48, CarCell *(from 0.2.31)* | connection, read only | voltage, temperature |
| **Berger/HY leveling sensor** RVLeveler, HY_EasyLevel ("Berger Smart" app) *(from 0.2.31)* | connection | tilt side and front/rear in degrees, adjustment per corner in cm, battery, temperature – also usable as sensor for the [spirit level](EN-Spirit-Level) |
| **WitMotion tilt sensor** WT901BLECL, BWT901BLECL5.0, WT9011DCL (name "WT901BLE…", "Level light" app) *(from 0.2.72, beta, untested)* | connection, read only | tilt side and front/rear in degrees – also usable as sensor for the [spirit level](EN-Spirit-Level) (there via the accelerometer, any mounting position) |
| **Berger/HY axle-load scale** Berger Smart Scale ("Berger Smart" app) *(from 0.2.31)* | connection | weight in kg at the selected wheel, wheel number, battery |
| **Berger/HY tyre pressure** ("Berger Smart" app) *(from 0.2.31, beta, untested, unclear)* | listen | **raw values** only: voltage, pressure, temperature, acceleration – the conversion is not known yet, see below |

Not included: BM6 (different key), Junctek KM-F (Wi-Fi only), Xiaomi with old encryption (v2/v3).
Xiaomi sensors with **pvvx/ATC firmware** already work via [BTHome](EN-Sensor-BTHome).

## Connection

Bluetooth only, no wires. Close the vendor app on your phone if the device needs a connection (Junctek, LevelMate, Xantrex,
SkyRC, Berger/HY) – it only talks to one device. The panel keeps at most **one** such connection at a time and **takes turns**
(see "Good to know").

## Setup

1. Editor → **Sensors** → **More Bluetooth devices** → **Search devices** (60 s).
2. Tap a device found – it then shows at the top of the list with status "Receiving".
3. **Xiaomi:** enter the **bindkey** (32 hex characters). It comes from the Mi Home app, e.g. read it with the
   "Xiaomi Cloud Tokens Extractor".
4. Drag values from the device list under **"BT-Geräte"** onto the panel.

## Good to know

- Junctek: the shunt has no state of charge in % – the remaining capacity in Ah is shown.
- Govee H5074/H5179 only send values on request – the panel then scans actively (a bit more radio traffic).
- **Several devices with a connection** *(from 0.2.31, beta)*: the panel takes turns. With only one device set up,
  it stays connected. If others are waiting, each gets about **1 minute**, the sensor of the
  [spirit level](EN-Spirit-Level) **5 minutes**. The SkyRC battery monitor is only read briefly **every 2 minutes**.
  Values of devices that are not connected right now stay on screen (they count as current for up to 5 minutes).
  A device that does not answer is retried with growing pauses.
- **Power stations and batteries come first:** the devices here only connect if one Bluetooth slot stays free
  afterwards (the panel has 3, the round one 5). Power stations, batteries (BMS) and Victron control still get
  through.
- SkyRC and Berger/HY: the sign of the tilt is not yet checked on a device. For the spirit level it does not matter –
  the setup wizard sets the direction itself.
- **Berger/HY tyre pressure** *(beta, untested, unclear)*: the sensor is detected, but the meaning of the bytes is
  not known yet – raw numbers are shown. If you have one: please send a debug log (see below), ideally with the
  pressure the app shows at the same time.
- **SkyRC, Berger/HY: no values or odd values?** It may already work – or it needs a debug log:
  [turn on the debug log](EN-Troubleshooting) (Editor → Settings → Info), add the device, wait a few minutes,
  download the log and send it on [Discord](https://discord.gg/wvPvU5Mc6G). The panel then records the raw data of the
  device, so the conversion can be checked.
- Protocols and sources (all MIT or Apache, own implementation):
  [docs/protokolle/blesens.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/blesens.md);
  SkyRC and Berger/HY: [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md)
  (protocol knowledge from the vendor apps, own implementation).

---

← Back to [Sensors](EN-Sensors)
