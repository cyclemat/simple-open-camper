# ☀️ Solar charge controllers and inverters on RS485 (EPEVER, SRNE)

**Settings → RS485 / CAN → port → mode "Solar/Inverter"** · Status: *beta, not tested on any device* · Link: RS485
(Modbus RTU) · since 0.2.28

## What works

| Device | Values | Switching |
|---|---|---|
| **EPEVER Tracer** (AN, BN, Triron …) MPPT charge controller | PV V/A/W, battery V/A, charge power, state of charge, load V/A/W, yield today, battery and controller temperature, charge stage | load output (if allowed) |
| **EPEVER iPower** inverter | battery V/A/W, output V/A/W, temperatures, running/fault | inverter on/off (if allowed) |
| **SRNE / SunGoldPower / PowMr** inverter-charger | state of charge, battery V/A, PV V/A/W, grid and output voltage, frequency, load W and %, operating state | – |

The values appear in the device list under **"RS485"**.

## Connection

An RS485 converter (e.g. MAX485/MAX3485 with automatic direction control) on a serial port of the panel, A and B to
the device:

```
EPEVER RJ45 (top view, latch down)           RS485 converter      Panel
Pin 1/2  +5 V or +12 V  – do NOT connect
Pin 3/4  B (RS485−)  ─────────────────────── B
Pin 5/6  A (RS485+)  ─────────────────────── A          TX ─────── TX pin
Pin 7/8  ground      ─────────────────────── GND        RX ─────── RX pin
                                                         GND ────── GND
```

The pinout may differ per model – check the manual. If nothing arrives, swap A and B. SRNE: RS485 socket as in the
device manual.

## Setup

1. Editor → **RS485 / CAN** → turn on a port, mode **Solar/Inverter**.
2. Choose the **device**, **Modbus address** as set in the device (usually 1). Baud rate "default" (EPEVER 115200,
   SRNE 9600) or set it to match.
3. Status "Device responds" – values in the device list under **"RS485"**.
4. Optional **allow switching the load output** or **the inverter**.

## Good to know

- Registers and sources: [docs/protokolle/solar_modbus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/solar_modbus.md).
- EPEVER iPower only accepts switch commands in remote mode – the panel enables it before the command.
- SRNE registers come from the vendor description and are unverified.

---

← Back to [RS485](EN-RS485)
