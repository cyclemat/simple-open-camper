# 🚐 Nordelettronica (NE185 / NE355 with control panel NE187, NE334, NE274)

**Settings → RS485** (editor: RS485 / CAN tab) · Status: *beta, not tested in any vehicle* · Connection: RS485 cable
(38400 baud) · since 0.2.28

Many Italian motorhomes (Laika, Rimor, Elnagh, McLouis, Mobilvetta, Roller Team …) have a **Nordelettronica**
power unit (NE185, NE355 …) with a wall control panel (NE187, NE334, NE274). Both talk over an RS485 line. The panel
listens there and shows the values.

## What works

| Value | in the device list under "RS485" |
|---|---|
| Fresh water | tank, steps 0/25/50/75/100 % (or 0/33/67/100 % with 3 probes) |
| Grey water | tank, only empty (0 %) or full (100 %) |
| House and starter battery | voltage (0.1 V resolution) |
| Shore power (230 V) | on/off |
| Interior light, exterior light, water pump | switches (state; switching only with "allow switching") |

Not on the line: inside/outside temperature, charge current, solar (not on the Nordelettronica bus).

## Wiring

A **TTL-RS485 transceiver** on the panel (as for [RS485](EN-RS485)), its terminals **A**, **B** and **GND** to the
**4-pole cable** between power unit and control panel (e.g. with a branch or at the plug terminals):

| Wire (may differ!) | Meaning | Transceiver |
|---|---|---|
| pin 1 brown | +12 V | **do not connect** |
| pin 2 green | B | **B** |
| pin 3 yellow | A | **A** |
| pin 4 white | ground | **GND** |

- Check with a meter first: about 12 V between pin 1 and pin 4 with the control panel switched on.
- **Do not add a 120 Ω resistor**; control panel and power unit already terminate the line.
- No data: **swap A and B**.
- Plug at the power unit: Lumberg 3114 04 (contacts 3111 03 L).

## Setup

1. Editor → **RS485** → enable the port, mode **"Nordelettronica (NE185/NE355, Beta)"**, UART and transceiver pins.
2. Leave the baud rate at **default (38400)**.
3. Options:
   - **Allow switching (light, pump):** off by default – the panel then never transmits. When on, it switches light
     and pump (toggle commands, right after a reply of the power unit); if the control panel is off, the panel polls
     the power unit itself (every 0.1 s).
   - **Batteries swapped (NE355):** if house and starter battery appear swapped.
   - **Fresh water with 3 probes:** for tanks with three instead of four steps.
4. The "status" line shows "Nordelettronica verbunden (hört mit)". Then drag the values from the device list ("RS485")
   onto the panel.

## Good to know

- Light and pump only know **toggle** – the panel only sends the command if the reported state differs from the
  requested one. Pressing the control panel at the same time can overlap.
- Protocol knowledge from [Ehuntabi/nordelettronica-ne185-rs485](https://github.com/Ehuntabi/nordelettronica-ne185-rs485)
  (CC0), [class142/ne-rs485](https://github.com/class142/ne-rs485) and [Smando87/ne274](https://github.com/Smando87/ne274)
  (no licence, knowledge only), own implementation:
  [docs/protokolle/nordelettronica_rs485.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/nordelettronica_rs485.md).
- The NE334 (older control panel with its own reply format) is not decoded yet.

---

← Back to [Vehicle](EN-Vehicle)
