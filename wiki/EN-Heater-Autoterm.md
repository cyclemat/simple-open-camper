# 🔥 Autoterm Air 2D/4D (Planar) by cable or Bluetooth adapter

**Settings → Gas/Heating → wired heater** (editor: Gas/Heating tab) · Status: *beta, not tested on any heater* ·
Connection: UART (2400 baud, **5 V level**) · since 0.2.28

The diesel heater **Autoterm Air 2D / 4D** (formerly **Planar 2D / 4D / 44D**) connects with a serial line to the
panel or to a [satellite](EN-Satellites). It gets the same heater tile as the Truma (device "Autoterm").

## What works

- **On/off**, mode **temperature** (target 1–30 °C), **power** (level 0–9) and **ventilation** (level 1–10).
- Power level in the **"Fan"** row of the heater window (0, 2, 4, 6, 8, 9).
- Display: state (off, starting, running, shutting down, ventilating), room temperature (heater sensor or external
  sensor), supply voltage.
- **Error codes with text** (e.g. "Fault 13: No ignition") and the **phase** (preheating, ignition, heating …) in the
  state *(since 0.2.41, beta)*.
- Not yet: pump frequency. For testing, the web interface shows the last status frame as hex – please include it when
  reporting problems.
- **Without a cable:** via the original **Autoterm Bluetooth adapter** – see [below](#bluetooth-adapter).

## Wiring

> ⚠️ **The heater uses 5 V, the ESP32 3.3 V.** Always put a **level shifter** or better a **signal isolator**
> (e.g. **ADUM1201**) in between. Common ground (with an isolator: heater side to the heater's ground).

The heater's control-panel cable has a **green** and a **white** wire:

| Wire at the heater | Direction | ESP32 |
|---|---|---|
| **Green** (heater transmits) | heater → ESP32 | **RX** |
| **White** (heater receives) | ESP32 → heater | **TX** |
| Ground | – | GND |

**Two ways:**

1. **Without control panel** (simple): unplug the panel, heater to RX/TX. Panel or satellite polls the heater every
   2 s itself. Leave **control panel: RX/TX** at **-1**.
2. **With control panel (pass-through):** the original panel stays in use. The cable is split: heater to **RX/TX**,
   panel to the **second interface** (panel RX = white wire from the panel, panel TX = green wire to the panel). The
   panel forwards all frames in both directions and inserts its commands right after a heater reply. Both paths need a
   level shifter (take two ADUM1201).

```
 heater green ──►[ADUM1201]──► RX (e.g. GPIO 16)        panel white ──►[ADUM1201]──► panel RX (e.g. GPIO 5)
 heater white ◄──[ADUM1201]◄── TX (e.g. GPIO 17)        panel green ◄──[ADUM1201]◄── panel TX (e.g. GPIO 4)
```

If nothing arrives, **swap RX and TX**. Only use pins that are free on the board.

## Setup

1. **Gas/Heating → wired heater → heater: "Autoterm Air 2D/4D (Planar, UART, Beta)"**.
2. Enter the interface (UART1/2), **RX** and **TX**; the panel pins if needed.
3. **Temperature sensor:** heater sensor (intake air) or external sensor (on the heater's connector).
4. The line below shows "interface running" or the error (duplicate pins, interface in use …).

On a satellite: satellite web interface → **Heizung per Kabel (LIN / UART)** – same fields.

## Bluetooth adapter

*(beta, since 0.2.41, not tested on any heater)*

If you have the original **Autoterm Bluetooth adapter** (app **"Autoterm Connect 2"**, Bluetooth name e.g. "BLE pult",
"PU-28" or "Autoterm…"), you don't need a cable to the panel:

1. **Settings → Gas/Heating → Search heater** (editor: Gas/Heating tab). The adapter is detected as a diesel
   heater and then shows as "Autoterm (Bluetooth adapter)". If it only appears under "Other Bluetooth devices", add it
   manually as **diesel heater**.
2. **Disconnect the app** – the adapter accepts only one connection.
3. The panel connects briefly every 20 s (immediately for a command), reads settings and status and disconnects again.

Operation as with the other [diesel heaters](EN-Heater-Diesel): **on/off**, **level 1–10** (= heater power 0–9) or
**target temperature 1–30 °C**. Shown: state, phase, room temperature, flame sensor, voltage and the fault with text.

> 🛡️ **Deliberately not included:** unlock after a fault, fuel pump priming and blower test. These bypass the
> heater's protective functions and stay in the Autoterm app. With a fault code the panel only switches the heater
> off, never on.

## Good to know

- Only **one** wired heater runs at a time (CP Plus, Combi direct, Alde, Autoterm **or** Webasto).
- Switching on from "off" starts the heater (start command), later changes are applied while running; switching off
  shuts the heater down normally (after-run).
- For testing (cable and adapter): enable the **debug log** – faults and commands appear there ("Autoterm: …").
- Protocol knowledge from [timokovanen/esphome-autoterm](https://github.com/timokovanen/esphome-autoterm)
  (Apache-2.0), own implementation:
  [docs/protokolle/autoterm_uart.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/autoterm_uart.md).

---

← Back to [Heating](EN-Heating)
