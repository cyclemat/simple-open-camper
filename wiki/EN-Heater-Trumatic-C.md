# 🔥 Truma Trumatic C – replacing the control panel (satellite)

**Satellite → web interface → card "Truma Trumatic C"** · Status: *beta, not tested on any heater* · Connection:
cable at the control panel connector X2 · since 0.2.37 (panel **and** satellite)

The gas heaters **Trumatic C 3402, C 4002, C 6002 and C 6002 EH** have an analogue control panel: slide switch
winter/off/summer, knob for the room temperature, switch for boiler 40/60 °C and three indicator lamps. A
[satellite](EN-Satellites) (ESP32-C3) replaces this panel. The panel then shows a heater tile like for the Truma Combi.

> ⚠️ **Beta, not tested on any heater.** The pinout comes from Truma's document "Trumatic C Bedienteil –
> Schnittstellenbeschreibung" (34000-10100, series 2, 10/2006). **Measure your own control panel before connecting
> anything** (see below). Only wire with the power off. Safety functions (flame monitoring, overheat protection) stay
> in the heater – the satellite only replaces switch and knob.

## What works

- **Winter** (heating + boiler), **summer** (boiler only), **off** – like the slide switch.
- **Room temperature 5–30 °C** in whole degrees – like the scale of the knob. For this you measure the old knob at
  its scale marks 5, 10, 15, 20, 25 and 30 °C; the firmware interpolates in between.
- **Boiler 40 °C / 60 °C** (eco / hot on the tile).
- Shows: **boiler heating up** (yellow lamp), **fault** (red steady), **low voltage** (red blinking) and whether
  X2-4 is live.
- No boost, no energy selection, no room temperature in °C – the analogue panel cannot do that either.
- After a restart of the satellite the heater stays **off** (optional: "switch last state on again").
- **Emergency use:** plug the old control panel back in – it works as before.

## How the original control panel works

![Original Trumatic C control panel](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/trumac_original.svg)

| X2 | Meaning |
|---|---|
| 1 | ground |
| 2 | yellow lamp "boiler heating up" – the heater pulls the pin to ground |
| 3 | red lamp "fault" – the heater applies voltage |
| 4 | "on": from the switch, in **summer and winter** |
| 5 | set point (node between R7 and R8) |
| 6 | room sensor NTC 10 kΩ to ground |
| 7 | "winter": from the switch, **winter only**; feeds the knob branch |
| 8 | boiler 40/60 °C (R4 + R5 from X2-4) |
| 9, 10 | supply from the heater (bridged in the panel) |

**The slide switch has two poles:** summer connects X2-9/10 to X2-4, winter **additionally** to X2-7. So winter is
"summer plus X2-7" – not a separate line next to summer.

## Measure first (on your own control panel)

To make sure pin numbers and the counting direction of the connector are right:

1. **Panel plugged in, heater powered:** measure voltage against **X2-1**.
   - Switch **off**: X2-9/10 is live, X2-4 and X2-7 are not.
   - **Summer**: X2-4 as well.
   - **Winter**: X2-4 **and** X2-7.
   Note the voltage at X2-9/10.
2. **Connector unplugged**, measure on the panel:
   - **X2-6 ↔ X2-1:** about 10 kΩ at 25 °C (room sensor).
   - **X2-4 ↔ X2-8**, switch **off**: about 22.6 kΩ at 40 °C, about 33.1 kΩ at 60 °C.
   - **X2-7 ↔ X2-5**, switch **off**: set the knob to the marks **5, 10, 15, 20, 25 and 30 °C** one after the other
     and note each value (expected roughly 5.0 to 9.7 kΩ). These are the **measured values** for the web interface.
     The direction in which the value rises matters too – it is not documented anywhere.

If something does not match the table: do not connect, report it on [Discord](https://discord.gg/wvPvU5Mc6G) or in an
issue – your panel is probably a different series.

## Replacement: heater side

![Replacement heater side](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/trumac_ersatz.svg)

- **Relay K1 "on"** (X2-9/10 → X2-4) and **K2 "winter"** (X2-9/10 → X2-7) replace the two switch poles.
  Summer = K1 only, winter = K1 + K2.
- **Knob:** five resistors R11–R15 in series (150 Ω, 300 Ω, 620 Ω, 1.2 kΩ, 2.4 kΩ), each can be bypassed by a PhotoMOS
  (AQY212EH) – 0 to 4.67 kΩ in steps of about 150 Ω (≈ 0.8 °C). Followed by **R7 4.99 kΩ** and **R8 14 kΩ** as in
  the original. From your measured values the firmware calculates the resistance for the wanted temperature and picks
  the closest combination.
- **Boiler:** R4 22.6 kΩ + R5 10.5 kΩ between X2-4 and X2-8, PhotoMOS U6 bypasses R5 → 40 °C.
- **Lamps:** instead of the LEDs one PC817 optocoupler each with 2.7 kΩ in series. Yellow with 10 kΩ in parallel as
  in the original.
- **Room sensor:** take the NTC out of the old panel and reuse it in the living area at X2-6/X2-1.

## Replacement: ESP side

![Replacement ESP side](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/trumac_esp.svg)

| ESP32-C3 Super Mini | to |
|---|---|
| GPIO 3 | relay module IN1 (K1 "on") |
| GPIO 4 | relay module IN2 (K2 "winter") |
| GPIO 5 | 330 Ω → U6 (boiler 40 °C) |
| GPIO 6, 7, 10, 1, 0 | 330 Ω each → U1–U5 (bypass R11–R15) |
| GPIO 2 | U7 collector (X2-4 live) |
| GPIO 21 | U8 collector (yellow) |
| GPIO 20 | U9 collector (red) |
| 5V / GND | LM2596 (5.0 V), relay module, PC817 emitters, pin 2 of the AQY212EH |

- GPIO 8, 9, 18, 19 stay free (boot, LED, USB); GPIO 0 is a normal pin on the C3. GPIO 2 and 21 are safely off at start-up because K1 is open then.
- Other pins work too – they are entered in the web interface.
- Use a relay module that switches reliably from 3.3 V (high trigger or 3.3 V version). If it switches on low: tick
  "Relaismodul schaltet bei Low".
- The ESP gets its own feed from the 12 V system (1 A fuse, 1N5819, LM2596 set to 5.0 V) – nothing from X2.

## Parts list

| Part | Qty |
|---|---|
| ESP32-C3 Super Mini | 1 |
| 2-channel relay module 5 V (works with 3.3 V) | 1 |
| PhotoMOS AQY212EH | 6 |
| Optocoupler PC817 | 3 |
| Resistors 330 Ω (LED series resistors) | 6 |
| R11 150 Ω, R12 300 Ω, R13 620 Ω, R14 1.2 kΩ, R15 2.4 kΩ (1 %) | 1 each |
| R7 4.99 kΩ, R8 14 kΩ, R4 22.6 kΩ, R5 10.5 kΩ (1 %) | 1 each |
| 2.7 kΩ (lamps), 10 kΩ (parallel to U8) | 3 + 1 |
| LM2596 module, 1 A fuse, 1N5819 diode | 1 each |
| Mating connector for X2 or cable to the heater | – |

## Setup

1. Satellite with firmware 0.2.37 or newer, panel also 0.2.37.
2. Satellite web interface → card **"Truma Trumatic C"** → **"Trumatic C einschalten"** (switch on).
3. **"Belegung aus dem Wiki (ESP32-C3 Super Mini)"** (pins from the wiki) – or enter your own GPIOs.
4. Enter resistors **R11–R15** as fitted.
5. Enter the **measured values X2-7 ↔ X2-5 at 5, 10, 15, 20, 25, 30 °C** from the old panel. By default only
   estimated values are there. Below them the card shows which value the ladder actually reaches per scale mark.
6. **Speichern** (save).
7. **Try it out with X2 unplugged:** press summer/winter/off, listen for the relays, check continuity
   X2-9/10 → X2-4 or → X2-7; choose temperatures and measure X2-7 ↔ X2-5 on your board.
8. Only then connect the heater. The panel shows the tile **"Truma"** (device of the satellite).

## Operation on the panel

- **Heating on** = winter, **−/+** = room temperature 5–30 °C.
- **Boiler** eco = 40 °C, hot = 60 °C, off. Boiler without heating = summer.
- In winter the boiler always heats too (as on the original). "Boiler off" takes effect when the heating goes off.
- Fault: switching off and on again resets it (as on the original).
- Message "Keine Spannung an X2-4" (no voltage at X2-4): K1 is closed but nothing arrives at X2-4 – check the wiring
  of X2-9/10.

## Good to know

- The °C are the scale of the original knob, not a measured value: the heater still regulates with its NTC sensor.
  So the tile does not show a room temperature in °C.
- Without your own measured values the firmware uses an estimate (30 °C = knob resistance 0) – the direction is not
  confirmed. So do measure.
- The switch for the electric heating element of the C 6002 EH is not part of this control panel and is not replaced.
- The wiring is a proposal based on the Truma schematic; it has not been tried on a heater yet. Please report back
  in an issue.

---

← Back to [Heating](EN-Heating) · [Satellites](EN-Satellites)
