# 🚐 Swift / Sterling caravans (Sargent CAN)

**Settings → RS485 / CAN → CAN bus** · Status: *beta – tested by a user on a Sargent EC480 (on a satellite): reading values works, switching lights not yet tested* · Connection: CAN bus (125 kbit/s) ·
since 0.2.53

Recent **Swift** and **Sterling** caravans link the control panel, the Sargent power supply (e.g. EC480, EC6xx), the Alde heating
and the solar charger with a CAN bus. The panel listens on that bus and shows the values in the device list under
**“Swift”** – and, if you like, all together as a full page.

## What works

| Value in the device list (“Swift”) | Tile |
|---|---|
| Vehicle battery, leisure battery (voltage), leisure battery current | value |
| Solar current, solar panel voltage, mains current | value |
| Inside and outside temperature, inside humidity | value |
| Heating: set point, electric level (kW), gas on, hot water, faults | value / on-off – **display only** |
| Pump, mains, engine running, solar charging | on-off |
| Warnings: frost, vehicle/leisure battery, mains, 230 V overcurrent | on-off (for rules and notifications) |
| Interior, awning and entry light | switch – only if allowed |
| Bedroom and living area light (dimmers) | switch with brightness – only if allowed |

## Full page

In the web editor set a page to **“Full page: E-Block”**: the five lights large at the top, below them batteries,
currents, temperatures and the heating. Warnings and faults appear there only while active. With many values the
page scrolls vertically.

## Wiring

- Use a CAN port of the panel (built in, e.g. Waveshare 4.3B) or a CAN transceiver (e.g. **SN65HVD230**, 3.3 V) and
  connect it **in parallel** to CAN-H and CAN-L of the caravan – do not break the bus.
- The bus is already terminated: do **not** add a 120 Ω resistor (remove the jumper on the transceiver module).
- Connect ground; power the panel from a fused supply.

### Wire colours at the Sargent unit

Pinout of the 6-way “Control panel” connector on the power supply unit according to the Sargent dealer guide (EC500
with EC480/EC300 control panel) – *not measured by us on a vehicle, other series may differ*:

| Pin | Wire | Colour | To the panel / transceiver |
|---|---|---|---|
| 1 | Positive (+12 V) | Red (R) | not to the transceiver (3.3 V!) – only as supply through a fuse and a converter |
| 2 | Positive (+12 V) | **White (W)** | same as pin 1 – **white is positive here, not ground!** |
| 3 | Data H (CAN High) | Green (G) | CAN-H |
| 4 | Data L (CAN Low) | Yellow (Y) | CAN-L |
| 5 | Negative / ground | Blue (U) | GND |
| 6 | Negative / ground | Black (B) | GND |

> **Corrected on 2026-12-28:** This table used to say “negative / ground = white”. That was wrong – according to
> the Sargent guide white carries +12 V. If you wired by the old table, please measure.

**Check before you tap in.** Converters (e.g. Auto-Trail, Swift) sometimes use their own intermediate looms or
RJ45/Molex adapters, so colours may differ:

- **Twisted pair:** green and yellow are usually twisted together inside the data loom.
- **Idle voltage** with the system powered on, measured against ground (blue/black / chassis negative):
  CAN High (green) about **2.5 – 3.5 V**, CAN Low (yellow) about **1.5 – 2.5 V**.
- If one of the two wires shows 12 V or 0 V, it is not the data line – do not connect it.

## Setup

1. **Switch CAN on**, enter the TX/RX pins.
2. Switch on **“Read the caravan's values”** – the bit rate is set to 125 kbit/s; RV-C and NMEA 2000 are switched off
   (one protocol per bus).
3. Below the switch you see how many of the eight message types are currently received.

## On a satellite (from 0.2.59)

Any satellite with CAN (ESP32, C3, C6) can read the Swift/Sterling bus as well and passes the values to the panel as
its own points – usable there like any satellite point for tiles, rules and the alarm system. Set it up in the
satellite's web interface, card **“Swift/Sterling CAN”**: enter the transceiver's RX/TX, switch on, save.
**“Allow switching and dimming lights”** (off by default) enables switching; then the satellite transmits. The
satellite's CAN bus then belongs to Swift/Sterling – vehicle CAN is switched off.

## Switching lights

By default the panel **only listens** and transmits nothing. Only with **“Switch and dim lights (panel transmits)”**
does it send light commands. Two things to know:

- The light commands on this bus **toggle**. The panel only sends when it knows the current state.
- Every light command also carries the heating set point and the hot water level. The panel fills in the values last
  reported and does not send while it does not know them. This is untested on a real caravan – after the first
  switching please check on the control panel that the heating is unchanged.

The **heating** cannot be controlled in this version.

### Older EC480 unit (from 0.2.64, beta)

The **Sargent EC480** talks differently from the EC6xx units: it reports neither dimmers (`033`) nor heating (`05B`),
and its control panel switches on ID `00A`. S.O.C. detects this by itself after about 5 seconds of listening and then
sends on `00A` like the original control panel. Switchable on the EC480: **interior light**, **awning light**, the
**battery selection** (switch “Vehicle battery selected”: on = vehicle battery, off = leisure battery – like the button
on the control panel; it falls back by itself after almost a minute) and from 0.2.66 also **tank heating**, **water
pump** and **power** (off only after confirmation). There are no dimmers there. New in 0.2.66: **battery current**; from 0.2.70
*(beta)* also the **vehicle and leisure battery voltage** and the current with sign (charging/discharging).
S.O.C. does not convert the outside temperature yet (a second reference value is missing); the inside
temperature is measured by the EC480 control panel itself and does not come over the bus.

## Troubleshooting

- Nothing arrives: CAN-H/CAN-L swapped, bit rate (125 kbit/s), pins. The serial command `can` shows the bus.
- The serial command **`swift`** shows the last raw data per message – please include it in feedback. On a satellite
  they are shown in the card under **“Raw bus data”** (from 0.2.60). From 0.2.60 `swift` also shows the last switching
  attempt (sent, or why not) and the CAN bus counters.
- **Capture over USB** (panel and satellite, from 0.2.60): connect the device to the PC by USB, open a serial console at
  115200 baud (e.g. Arduino Serial Monitor, PuTTY) and type **`swift mit`**. For 60 seconds every message on the bus is
  shown – commands (`00B`, on the EC480 `00A`) every time, everything else only when it changes. `swift mit alle 120` shows every message
  for 120 seconds, `swift stop` ends early. At the end there is a list of all IDs on the bus.
  This shows what the control panel really sends when switching: start the capture, switch the interior light on and
  off on the control panel, copy the output and send it in. **`swift schalte 1`** (1 interior light, 2 awning,
  3 entrance, 4/5 dimmers, on the EC480 6 battery selection, 7 tank heating, 8 pump, 9 power) switches from the console
  and shows right away whether it was sent. **`swift sendetest`** *(from 0.2.68, beta, untested)* checks the
  transmit path on the bench: unplug the satellite or panel from the vehicle bus, put 120 Ω between CANH and CANL,
  enter the command. "Bus bleibt an" (bus stays on) = the transmit path is fine, "Bus aus" (bus off) = the transmit
  signal does not reach the CAN transceiver (TX pin, solder joint, supply). If there is traffic on the bus the test
  refuses – it never transmits on the vehicle.
- **Diagnostics page on a satellite** (from 0.2.66): the bus capture of the
  [diagnostics page](https://cyclemat.github.io/simple-open-camper/diagnose/) now also works on a satellite (type
  **CAN**, bit rate empty or 125), as do all other diagnostic commands (see [Satellite setup](EN-Satellite-Setup)). Older satellites only know `swift` – there the page reports “No response”.
- Switching does nothing: the command is only sent if “switch lights” is allowed – **on the satellite, in its web
  interface**, not on the panel – and (EC6xx only) `033` and `05B` arrived within the last 30 seconds. `swift` shows
  the reason and whether S.O.C. detected an EC480 or an EC6xx; from 0.2.64 the reason is also in the satellite's
  debug log. On the SN65HVD230, pin 8 (Rs) must be tied to GND, otherwise it only
  listens.
- A value is missing (e.g. outside temperature): the temperatures come in `083` (outside bytes 3–4, inside 5–6,
  counted from 1, ×0.1 kelvin). If that reads `00 00`, the caravan reports no sensor – S.O.C. then hides the value.

Background and byte layout: `docs/protokolle/swift_sargent_can.md` in the repository.
