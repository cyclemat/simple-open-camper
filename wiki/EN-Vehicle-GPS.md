# 🛰️ GPS receiver

**Settings → Vehicle** (editor: Vehicle tab) · Status: *beta, not tested on any module* · Connection: cable (UART) ·
since 0.2.36 · panels only (not satellites, not the Victron Edition)

A small GPS module on the panel provides time, position and speed – and guards the vehicle with a **drive-away
alarm**. The values appear like the ports of a satellite called **"GPS"**.

> Since 0.2.46 the drive-away alarm can also be added as a sensor to the [alarm system](EN-Alarm-System) – the alarm system then arms it and triggers sirens and lights.

## Suitable modules

| Module | Satellite systems | Note |
|---|---|---|
| u-blox **NEO-6M** (e.g. "GY-GPS6MV2") | GPS only | cheap, enough for everything here |
| u-blox **NEO-7M** | GPS or GLONASS | |
| u-blox **NEO-M8N** | GPS + GLONASS (+ Galileo, BeiDou) | fastest fix, Galileo via switch |
| ATGM336H and other NMEA modules | GPS + BeiDou | module type is not detected |

If a "NEO-6M" also lists GLONASS, it is often a clone with a different chip – the panel accepts any NMEA output.

**Where to buy:** [GPS module on Amazon](https://link.amazon/B0j4vNdo6) · [GPS antenna on Amazon](https://link.amazon/B02YhHAwh)

## What works

| Value in the device list ("GPS") | Tile |
|---|---|
| GPS position (on = reception, sub line = position) | on/off |
| Driving (from 10 km/h, off after 60 s standing still) | on/off |
| Speed (km/h, always 0 below 10 km/h – against jitter when parked), altitude (m), heading (°), GPS satellites | value |
| Drive-away alarm (triggered), distance to parking spot (m) | on/off, value |
| Drive-away alarm armed | switch |

Plus: the **time** for the panel when it gets none from the internet (e.g. on the road without Wi-Fi).

## Wiring

```
GPS module       Panel
VCC  ─────────── 5 V   (3.3 V works too)
GND  ─────────── GND
TX   ─────────── RX pin (free choice)
RX   ─────────── TX pin (optional)
```

- **5 V recommended** – the modules have their own regulator and draw about 45 mA. TX/RX use 3.3 V and may go directly
  to the ESP32.
- **The TX pin is optional:** without it the panel only listens. With it, it detects the module type (NEO-6/7/M8) and
  can switch on Galileo on the NEO-M8.
- Antenna with a clear view of the sky (under plastic is fine, under metal is not). The first fix can take a few
  minutes outdoors.
- CrowPanel P4: the UART1 socket (RX 48 / TX 47) is a good choice – but it is also the default for the
  [LIN bus](EN-Truma-CP-Plus-LIN). Both at once is not possible; the panel reports pins used twice.

## Setup

1. Editor → **Settings → Vehicle** → switch on **GPS receiver**.
2. Enter the interface (UART), **RX pin** and optionally **TX pin**, leave the baud rate on **Automatic** → **Save**.
3. After a few seconds the status shows the module, the satellites and – once there is a fix – the position with a
   map link.
4. Drag the values from the device list under **"GPS"** onto the panel.

**Without a GPS module: position from the Meshtastic device** *(from 0.2.48, beta)* – if your
[Meshtastic](EN-Meshtastic) device on the panel has GPS, set **Source: "Meshtastic device (its built-in GPS)"** here.
No cable, no pins; everything above and below (time, Driving, drive-away alarm) works the same. The device reports less
often than a module – for the drive-away alarm set a short position interval on the Meshtastic device. A position is
valid for 15 min here.

**Without a GPS module: location from the phone** *(from 0.2.50, beta)* – the [S.O.C. Live app](EN-App) (Android and
iPhone, 0.2.50 or later) can send the phone’s location to the panel. Open the app setup (Android: **long-press Back**,
iPhone: **press with two fingers for one second**) → **"Update GPS"**; with
**"Send automatically when the app opens"** this happens on every opening (at most every 5 min). If GPS on the panel is
still off, it turns itself on with **source "Phone (S.O.C. Live app)"**. The location stays valid for 24 hours – for the
weather location, the time (without internet) and placeholders like `{GPS}` in rules. **"Driving" and the drive-away
alarm are not available with it** – the phone is usually not in the vehicle. The app only sends the location while it
is open, never in the background.

## Drive-away alarm

1. Set the radius (10–5000 m, default 50 m).
2. **Arm** it – in the editor, with the tile "Drive-away alarm armed" or via a [rule](EN-Rules). The panel remembers
   the current position (it needs reception for that).
3. If the vehicle is **further away than the radius for more than 10 s**: message on the panel, alarm tone (at most
   2 min) and – if [phone notifications](EN-Rules#phone-notifications-ntfy) are set up – a **message to your phone**
   with a map link.
4. Back inside the radius for 30 s → the alarm ends. Without reception there is no alarm (no false alarms in a garage).

The alarm needs power at the panel and only helps as long as the phone can receive the message (internet at the panel).

### Code to switch off (from 0.2.46, beta)

Under **Settings → Vehicle → GPS** you can set a **code with 4–8 digits**. The tile "Drive-away alarm armed" on the
panel then only switches off after entering the code on a **number pad**. After 5 wrong codes the input is locked
(1 min, then 2, 4, 8 up to 15 min). The panel only stores a checksum, not the code. In the web interface, the app and
in rules no code is needed (the panel password protects them). Forgot the code? Save a new one or remove it in the
web interface.

### Rule templates (from 0.2.46)

In the rule editor under **Templates**: "Drive-away alarm light" (a light or relay on for 5 min as soon as the alarm
triggers) and "arm in the evening" (22:00) / "disarm in the morning" (07:00). The tiles "Drive-away alarm" and
"Drive-away alarm armed" must be on a page.

## Good to know

- Baud rate "Automatic" tries 9600, 38400, 115200, 57600 and 4800 baud.
- Galileo on the NEO-M8 is switched on only in the module's RAM and set again after every restart.
- Diagnostics: serial command `gps`.
- Protocol (German): [docs/protokolle/gps_nmea_ubx.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/gps_nmea_ubx.md)

---

← Back to [Vehicle](EN-Vehicle)
