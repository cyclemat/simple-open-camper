# 🔌 ArSilicii (TTK bus, e.g. CP5L24 / AL-BK20, control panel CP5-TTK)

**Settings → RS485** (editor: RS485 / CAN tab, mode "ArSilicii") · Status: *beta, not tested in any vehicle* ·
Connection: single-wire bus (LIN levels, 19,200 baud) via a LIN module · since 0.2.61

**ArSilicii** power units are found in many Italian motorhomes (e.g. Rimor, Giottiline). The power unit ("master box"
in the electrics compartment) and the wall control panel talk over the **TTK bus** – ArSilicii's name for the bus to
its control panels (also "S-TTK"). The panel listens there and shows the values – or replaces the control panel
completely. If you own such a unit and want to help testing, please get in touch on [Discord](https://discord.gg/wvPvU5Mc6G).

> Whether all ArSilicii units (including "S-TTK") talk exactly like this is **not verified**. The details below come
> from a CP5L24 (Giottiline W63).

## What works

| Value | in the device list under "RS485" |
|---|---|
| Leisure and starter battery | voltage (0.1 V resolution) |
| Fresh water S1 | tank, levels 0/33/67/100 % (low/medium/full) |
| Grey water S2 (and S3 as "Grey water 2" once it reports anything) | tank, levels as above |
| Shore power, outside fuse, fresh water overflow | on/off |
| Light, outside light, water pump | switches (state; switching only with "Replace the control panel") |

All values are available as single tiles and together on the **full page "E-block"** (editor → page →
*Full page: E-block*), see [E-blocks](EN-E-Blocks).

**Tank levels** are only reported during a level query (button on the control panel). When listening, the panel shows
the result of the last query; before that it says "Query the level on the control panel". When the panel replaces the
control panel, it queries at start and then every 5 minutes.

## Connection

You need a **LIN transceiver** – the same green **TJA1021 module** as for Truma ([on Amazon](https://link.amazon/B0iOdFabL)) (or a TJA1027 with `VIO` at 3.3 V).
The original control panel uses a LIN chip as well (TJA2020).

- **LIN** to the data wire of the TTK connector, **GND** to ground, **VBAT** to 12 V; RX/TX to the satellite or
  panel as for Truma.
- The bus connectors have 4 pins: one pair supplies small loads, the other carries the data. **Measure which wire
  carries the data first:** it idles at about 12 V and flickers while running.
- **Listen only** (control panel stays connected and is the master): leave TX unconnected, do **not** enable the
  master resistor (1 kΩ) on the module.
- **Replace the control panel** (the panel switches itself): unplug the control panel, enable the **master
  resistor** (1 kΩ with diode to 12 V) on the module – otherwise two masters disturb each other.

**Green TJA1021 module** (terminals left **GND · LIN · INH · 12V**, right **GND · RX · SLP · TX**):

| Terminal | Connect to |
|---|---|
| LIN | data wire of the TTK connector |
| 12V / GND (left) | vehicle 12 V and ground |
| RX / TX | RX and TX pin of the panel's port (no data: swap them in the web interface) |
| GND (right) | panel ground |
| SLP | **3.3 V** – otherwise the module sleeps |
| INH | **Listening: leave unconnected.** Replacing the control panel: **connect INH to LIN** – this adds the 1 kΩ master resistor |

More about the module (checking the resistor, adding a diode): [Truma Combi direct](EN-Truma-Combi-Direct).

## Setup

1. Editor → **RS485** → enable the port, mode **"ArSilicii (TTK bus, LIN module, Beta)"**, UART and the RX/TX pins of
   the LIN module. Leave the direction pin (DE) at **-1**.
2. Leave the baud rate at **Default (19200)**.
3. The "Status" line shows "ArSilicii connected (listening)". Then drag the values from the device list ("RS485")
   onto the panel.
4. No data: check data wire and ground. The serial command `rs485` shows the last bytes on the bus.

### Replace the control panel

- Enable the option **"Replace the control panel (panel is master – unplug the control panel)"**, **unplug** the
  control panel and enable the **master resistor** on the LIN module.
- Only works on a **built-in port** (UART1 …) – the panel has to switch the parity in the middle of a frame.
- The panel only takes over once the bus has been silent for 1.5 s and does not switch anything at first: it adopts
  the state the power unit reports. Every 30 s it listens briefly – if a control panel is sending after all, the panel
  goes back to listening.
- Only then can **light, outside light and water pump** be switched from the panel (tiles, e-block page, rules, Home
  Assistant).

## Capture (different unit, e.g. "S-TTK", or wrong values)

If your unit talks differently from the known CP5L24, a capture helps. The panel only listens.

1. Set up the RS485 port in mode "ArSilicii" as above (the status may also say "no data").
2. Connect the panel to the computer via USB and open a serial console at 115200 baud (e.g. the Serial Monitor in
   VS Code or PuTTY). If the [debug log](EN-Troubleshooting) is on, the output is stored there as well (Settings → Info →
   download debug log).
3. Type **`ars assistent`** + Enter. The assistant guides you step by step: idle, light on/off, outside light on/off,
   pump on/off, level button, battery button, shore power, ignition, control panel off/on. Do each step on the control
   panel and confirm with **1 + Enter** (2 = skip, 3 = repeat, 0 = quit).
4. At the end it says `##### Fertig / Done`. Copy the **whole output from `##### ArSilicii-Mitschnitt`** and send it on
   [Discord](https://discord.gg/wvPvU5Mc6G) or as an issue – together with the type of control panel and power unit
   (type plate, a photo is welcome).

More commands: `ars` (status: which frames are on the bus), `ars mitschnitt` (every change live, until `ars stop`),
`ars mitschnitt roh` (every frame – a lot). If nothing readable arrives, the baud rate may differ: try 9600 or 38400
in the RS485 settings.

## Protocol (summary)

- **Physical:** one wire, LIN levels – but **no** LIN frame (no break, no sync field).
- **Roles:** the **control panel is the master**, the **power unit the slave**.
- **Transfer:** 19,200 baud, least significant bit first.
- About **every 8.2 ms** the master starts a frame with an identifier (PID), always in this order:
  `55 78 49 BA 55 A6 8B 64`. Identifiers are sent with **odd parity (8O1)** and carry the LIN parity bits (bit 6 and
  bit 7).
- Only after **`0x78`** the master sends **two identical command bytes** (**even parity, 8E1**).
- After **`0x78`** (with command bytes) and after **`0xBA`** the power unit replies with **5 bytes** (8E1). Byte 5 is
  the XOR of bytes 1–4 (XOR over all 5 bytes = `0x00`).

**Command byte** (after `0x78`, sent twice):

| Bit | Meaning |
|---:|---|
| 0 | Water pump (1 = on) |
| 1 | Light (1 = on) |
| 2 | Outside light (1 = on) |
| 7 | Level query (**0** = active) |

**Reply to `0x78` – voltages:** byte 2 = leisure battery, byte 4 = starter battery, each in 0.1 V (bytes 1 and 3 so
far always 0).

**Reply to `0xBA` – states** (1 = active; bytes counted from 1):

| Byte | Bits |
|---:|---|
| 1 | bit 0 pump, bit 1 light, bit 2 outside light |
| 2 | bits 1–3 fresh water S1 low/medium/full, bits 5–7 grey water S2 low/medium/full |
| 3 | bit 1 fuse outside, bit 5 shore power, bit 6 fresh water S1 overflow |
| 4 | bits 1–3 grey water S3 low/medium/full |

The meaning of the other identifiers (`49`, `55`, `A6`, `8B`, `64`) is still unknown. In detail (German):
[docs/protokolle/arsilicii_ttk.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/arsilicii_ttk.md).

## Sources

- Protocol knowledge from [pkoevesdi/ars2mqtt](https://github.com/pkoevesdi/ars2mqtt) (capture on a CP5L24, also
  contains an MQTT bridge) – **no licence, so only the knowledge was taken**, own implementation. Thanks!
- ArSilicii manuals: [DCC-530](https://www.manualslib.com/manual/2437560/Arsilicii-Dcc-530.html?page=11) (TTK bus
  with ArSilicii control panels), [AL-BK20](https://www.manualslib.de/manual/685837/Arsilicii-Al-Bk20.html).

---

← [E-blocks](EN-E-Blocks) · [Home](EN-Home) · 🇩🇪 [Deutsch](E-Block-ArSilicii)
