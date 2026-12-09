# ⛵ NMEA 2000 – Boat Edition

**Settings → RS485 / CAN → CAN bus** · Status: *beta, not tested on any boat* · Connection: CAN bus (250 kbit/s) ·
since 0.2.34 (Boat Edition)

The **Boat Edition** is a separate firmware for the **CrowPanel Advanced 7″, 9″ and 10.1″ (ESP32-P4)**. It does
everything the normal P4 panel does, plus NMEA 2000 – the bus system on boats (chart plotters, depth sounders, wind
sensors, engines, tanks, battery monitors).

> Only in the firmware **"CrowPanel P4 7″/9″/10.1″ NMEA2K Boots-Edition"** in the
> [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) – in German, English, Spanish and French.
> Always update with this firmware, otherwise NMEA 2000 is gone again. Not available on the round and the S3 panels.
> The panel is **not NMEA 2000 certified**.

## What works

| Area | What the panel does |
|---|---|
| **Read values** | Tanks, batteries (voltage, current, state of charge, time remaining), engines (rpm, coolant, oil pressure and temperature, alternator, fuel rate, hours, load), depth, speed through water and over ground, course, heading, rudder angle, wind (apparent and true), temperatures, humidity, air pressure, switch banks (display only), position and time |
| **"Boat instruments" page** | Wind rose with apparent (amber) and true wind (blue), bow up, starboard green, port red; plus cards for depth, speed, heading, true wind, water temperature/air pressure and anchor |
| **Anchor alarm** | Circle around the dropped anchor; alarm tone, notice and phone notification when the boat drags or the position is lost |
| **Send values** *(off by default)* | Panel values (e.g. Bluetooth tanks, SmartShunt) are sent to the chart plotter as NMEA 2000 messages |
| **Forward to Wi-Fi** *(off by default)* | NMEA 0183 (TCP/UDP port 10110) for OpenCPN, Navionics, Aqua Map …; Signal K data stream (port 3000) for WilhelmSK, KIP … |

All values appear in the device list under **"NMEA 2000"** – as tiles, in rules and in Home Assistant.

## Wiring

NMEA 2000 is a CAN bus at 250 kbit/s. The P4 panel needs a **CAN transceiver** (e.g. **SN65HVD230**, 3.3 V) on two
free pins:

```
NMEA 2000 backbone        Transceiver SN65HVD230         CrowPanel P4
NET-H (white) ─────────── CANH                 3V3 ───── 3.3 V
NET-L (blue)  ─────────── CANL                 GND ───── GND
NET-C (black) ─────────── GND                  CTX ───── TX pin (e.g. GPIO 2)
                                               CRX ───── RX pin (e.g. GPIO 3)
```

- Best via a **T-connector with drop cable** (Micro-C) on the backbone. Do **not** connect NET-S (+12 V) to the
  transceiver – the panel is powered as before.
- The backbone is terminated with 120 Ω at both ends: **no** extra terminating resistor in the panel. Many
  SN65HVD230 boards have a 120 Ω resistor soldered on – remove it.
- Free pins on the 7″, e.g. on header J7 (GPIO 2, 3, 4, 5, 25, 50–54) – see
  [Board CrowPanel Advanced 7″](EN-Board-CrowPanel-Advanced-7-P4).

## Setup

1. Flash the **Boat Edition** from the online flasher (coming from the normal P4 panel: "Firmware only", settings
   are kept).
2. Web interface → **Settings → RS485 / CAN** → **switch CAN on**, enter TX and RX pin.
3. Switch on **Read NMEA 2000 values** – the bit rate is set to 250 kbit/s. (RV-C is switched off: only one protocol
   per CAN bus.)
4. Below, **"Seen on the bus"** lists the incoming messages (PGN / source / count); ✓ = used by the panel. If the list
   stays empty: check pins, wiring and bus power.
5. Drag values from the device list **"NMEA 2000"** onto the panel – or set a page to **"Whole page: boat
   instruments"** (web editor → click the page → page content).

## "Boat instruments" page

- **Wind rose** on the left: amber pointer = apparent wind, blue pointer = true wind; in the middle the wind speed
  (kn) and angle ("45° stbd" = starboard, "port"), the rudder angle at the bottom.
- **Cards** on the right: depth, speed (through water, otherwise over ground), heading (otherwise course over
  ground), true wind with direction, water temperature with air pressure, anchor.
- If a value is missing for more than 10 s, the card shows "–". True wind is completed from direction and heading if
  only one of them arrives on the bus.

## Anchor alarm

1. At anchor, tap the **anchor card** on the "Boat instruments" page → **"Drop anchor here"**. The panel takes the
   current GPS position (from the plotter or a GPS on the NMEA 2000).
2. Set the radius with **− 5 m / + 5 m** or **"Radius = distance + 10 m"** once the chain is out (10–500 m, default
   30 m).
3. The anchor window shows the circle, the anchor (centre) and the boat (blue, north up), plus distance and
   direction to the anchor.

The **alarm** goes off when the boat is **outside the circle for more than 10 s** (short GPS jumps are ignored) or
**no position arrives for more than 30 s**:
- Alarm tone on the panel every 4 s (speaker needed) – **"Alarm tone off"** only silences the tone, the alarm stays.
- Notice on the panel and – if [phone notifications](Regeln#nachrichten-aufs-handy-ntfy) (German page) are set up – an urgent notification.
- When the boat is back inside the circle for 20 s, the alarm ends (with a notification).

The anchor stays set after a restart. **"Weigh anchor"** (with confirmation) switches the alarm off. The same is
available in the web interface under RS485 / CAN. For your own rules there are the points **"Anchor alarm"**
(on/off) and **"Distance to anchor"** (m) – e.g. switch on a light or a siren via a satellite.

> The anchor alarm is an aid, not a replacement for an anchor watch. Without power, GPS or speaker there is no tone.

## Send panel values to NMEA 2000

This lets the chart plotter show values only the panel knows – e.g. fresh water from a Bluetooth tank sensor or the
battery from a Victron SmartShunt.

1. Under **"Send panel values to NMEA 2000"** switch on **Enable sending** (confirmation). The panel then registers
   as a display device on the bus (address claim, default address 34 – on conflict it picks a free one and
   remembers it). **Takes effect after a restart** – the "Restart now" button appears.
2. **Add value**: pick the panel device, "Send as" tank (with fluid type), battery, temperature (with source) or
   humidity, plus the **instance**. → **Save send list** (up to 12 entries).
3. Sent every 2.5 s: tank 127505, battery 127508 + 127506 (state of charge), temperature 130312 + 130316, humidity
   130313.

- **Battery**: Bluetooth and GX devices (SmartShunt, BMS …) provide voltage, current and state of charge; for other
  devices the displayed value is used according to its unit (V, A or %).
- Choose an **instance** that is still free on the bus (e.g. the plotter already has tank 0 fuel from a sender).
- Values that come from the NMEA 2000 itself are **never** sent back.
- Shown below: address on the bus, sent and failed messages.

## Forward to Wi-Fi (navigation apps)

**NMEA 0183** (switch "NMEA 0183 via TCP and UDP"): in the app, create a **TCP** connection, address = panel IP,
**port 10110** (or UDP port 10110). Sent once per second: RMC/GGA (position), VTG, HDG, DBT/DPT (depth), VHW (speed),
MWV (apparent and true wind), MWD, MTW (water temperature), RSA (rudder), XDR (air pressure) – only what is on the bus.
Up to 4 apps at once. Works with OpenCPN, Navionics Boating, Aqua Map, iNavX and as input for a Signal K server.

**Signal K** (switch "Signal K"): server address = panel IP, **port 3000**. The panel provides a data stream
(WebSocket `ws://<panel>:3000/signalk/v1/stream`) with navigation, wind, depth, tanks and batteries – e.g. for
WilhelmSK or KIP. It is **not a full Signal K server** (no subscriptions, no REST, read only).

Both only run while switched on and free memory and connections when switched off.

## Good to know

- By default the panel only listens and cannot disturb the bus; it only sends with the "Enable sending" switch.
- Multi-frame messages (fast packet) and decoding are handled by Timo Lappalainen's NMEA2000 library (MIT licence) –
  see [Sources and licences](EN-Sources-and-Licences).
- Switch banks (127501) are only displayed, not switched yet.
- Missing values or wrong names? Take a photo of the "Seen on the bus" list and report it on
  [Discord](https://discord.gg/wvPvU5Mc6G) or as an issue.

---

← Back to [CAN bus](EN-CAN-Bus) · [Supported devices](EN-Supported-Devices)
