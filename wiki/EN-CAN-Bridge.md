# 🔀 CAN bridge: who sends what?

A tool for exploring an unknown CAN bus: the panel sits between two devices with **two CAN ports**, forwards every
message to the other side and shows **which side** it came from.
*(Beta, not tested on any hardware – P4 panels only, from 0.2.70)*

[Deutsche Fassung](CAN-Bruecke)

## What for?

CAN messages carry no sender. If you only listen (`mitschnitt can`, [diagnostics page](EN-Diagnostics)) you see all
messages but never **which device** sent them. That is exactly what you need to know when you want to replace a
control panel, for example: which messages come from the panel, which from the power supply unit?

The bridge cuts the cable between the two devices and sits in between:

```
Control panel ──── side A ──┐            ┌── side B ──── power supply unit
                        transceiver   transceiver
                            └── P4 panel ──┘
```

Everything arriving on side A is sent on to side B and vice versa. The two devices do not notice (apart from a few
milliseconds of delay), and the panel knows for every message where it came from.

## What you need

- a **P4 panel** (e.g. CrowPanel Advanced 7") with firmware 0.2.70 or later – only the ESP32-P4 has enough CAN controllers
- **two CAN transceiver modules** for 3.3 V, e.g. SN65HVD230 (the same as for the normal [CAN bus](EN-CAN-Bus))
- **four free GPIOs** on the panel (TX and RX per side) – see the board page of your panel, e.g.
  [CrowPanel Advanced 7" P4](EN-Board-CrowPanel-Advanced-7-P4) (header J7)
- a PC with a USB cable to the panel and Chrome/Edge for the [diagnostics page](EN-Diagnostics) (or any serial terminal)
- the **bit rate** of the bus (Swift/Sterling with Sargent: 125 kbit/s; otherwise try with `mitschnitt can` first)

## Wiring

![CAN bridge: panel with two transceivers between two devices (wiring diagram)](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/can_bruecke_anschluss.svg)

> **Read first:** while the bridge is not running (panel off, restarted, `canbruecke stop`) the two sides are
> **disconnected** – the control panel cannot reach its device. Only use it on buses where this is uncritical
> (habitation bus). **Not** on the drive-train / vehicle CAN of a moving vehicle.

1. Switch the system off, then cut the CAN line between the two devices (easiest at a connector, using an adapter
   piece). **Plus and ground stay connected** – only CAN-H and CAN-L are separated.
2. **Side A** (e.g. control panel): CAN-H and CAN-L to transceiver 1.
3. **Side B** (e.g. power supply unit): CAN-H and CAN-L to transceiver 2.
4. Both transceivers to the panel:

| Transceiver | Panel |
|---|---|
| 3V3 | 3.3 V |
| GND | GND – **and** connect it to the ground of the bus |
| Transceiver 1: CTX / CRX | TX A / RX A (two free GPIOs) |
| Transceiver 2: CTX / CRX | TX B / RX B (two more free GPIOs) |

5. **Termination:** each side is now a short bus of its own and needs 120 Ω between CAN-H and CAN-L at the
   transceiver. Most modules have the resistor fitted – leave it in. (On a normal bus it is often removed; the bridge
   needs it.)

Example CrowPanel Advanced 7" P4, header J7: side A on GPIO 2 (TX) and 3 (RX), side B on GPIO 4 (TX) and 5 (RX) –
provided these pins are not in use on your panel. The panel checks this on start and reports pins that are taken.

## Starting and reading the result

Connect the panel to the PC by USB, open the [diagnostics page](EN-Diagnostics), connect and type the commands into
the command line. (The commands are German words; `canbridge` works instead of `canbruecke`.)

**1. Start the bridge** – pin order: TX A, RX A, TX B, RX B, then the bit rate in kbit/s (125 if omitted):

```
canbruecke start 2 3 4 5 125
```

The panel reports "CAN-Brücke (Beta): läuft …". Now switch the system on – the control panel must work as usual.

**2. Wait a few seconds, then fetch the list:**

```
canbruecke
```

Example (made-up values):

```
CAN-Brücke (Beta): läuft seit 42 s – A TX 2 RX 3, B TX 4 RX 5, 125 kbit/s
  Seite A: empfangen 12, weitergereicht 12, zu dieser Seite nicht sendbar 0, Busfehler 0, Bus aus 0×
  Seite B: empfangen 510, weitergereicht 510, zu dieser Seite nicht sendbar 0, Busfehler 0, Bus aus 0×
  Kennung  von  Anzahl  Abstand  Inhalt zuletzt (* = hat sich geändert)
  123      A        12  3400 ms  04 C1 00 00 00 00 00 00 *
  456      B       102  410 ms   00 00 01 00 00 00 01 01 *
```

How to read the list:

| Column | Meaning |
|---|---|
| Kennung | CAN identifier (hexadecimal) |
| von | **A** or **B** = came from this side; **P** = sent by the panel itself |
| Anzahl | count since start |
| Abstand | mean interval – periodic status messages have a fixed value, key presses do not |
| Inhalt zuletzt | the last data bytes; `*` = the content has changed since start |

Per side: "empfangen" = received, "weitergereicht" = forwarded, "nicht sendbar" = could not be sent to this side,
"Busfehler" = bus errors, "Bus aus" = bus-off events.

**3. Press keys one by one** while watching:

```
canbruecke log neu
```

Now every new or changed content gives one line, e.g. `CANB 57.210 A>B 123 [8] 06 C1 00 …` (`A>B` = came from
side A and went to B). Press a key, note the line, next key. `canbruecke log alle` shows every message (at most 40
lines per second), `canbruecke log aus` turns the output off.

**4. Stop:**

```
canbruecke stop
```

The list stays available until the next start. Then reconnect the cable directly.

You can send us the report of the diagnostics page (button "Report") on Discord or in an issue.

## Virtual bus: modules work through the bridge

While the bridge runs, the panel's CAN modules (e.g. [Swift / Sterling](EN-Vehicle-Swift-Sterling)) are attached to
the bridge instead of the normal CAN port:

- They **see the messages of both sides** – values and tiles keep working.
- What they **send** goes to **both sides** and appears in the list as "P". This only works if sending is allowed
  under **RS485 / CAN** ("listen only" off) – as on the normal port.
- The normal CAN port rests meanwhile and runs as configured again after `canbruecke stop`.

## Troubleshooting

| What you see | Cause / remedy |
|---|---|
| "Pin … belegt" on start | the pin is used by another module – use other free GPIOs |
| received 0 on both sides | wrong bit rate, CAN-H/CAN-L swapped, ground missing or TX/RX swapped at the transceiver |
| "nicht sendbar" keeps counting | nobody answers on that side: device off, cable open or termination missing |
| "Busfehler" / "Bus aus" keeps counting | check termination (120 Ω per side) and bit rate, keep cables short |
| control panel shows nothing after start | switch the system on **after** `canbruecke start`; without the bridge the sides are disconnected |
| "Liste voll" | more than 160 different identifiers – the bridge is not meant for very busy buses |

## For tinkerers

- Part of every P4 firmware; no RAM used while idle. Remove in a self-built firmware: `-DWITH_CAN_BRIDGE=0`.
- Never starts on its own and is not stored – after a restart the bridge is off.
- Classic CAN only (up to 8 bytes), bit rates 50/100/125/250/500/1000 kbit/s.
- The bridge deliberately cannot block or modify individual identifiers.
- Source: `src/can_bridge.cpp`.
