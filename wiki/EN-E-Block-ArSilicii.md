# 🔌 ArSilicii (TTK bus, e.g. CP5L24 / AL-BK20, control panel CP5-TTK)

Status: *in preparation – not built in yet* · Connection: single-wire bus (LIN levels, 19,200 baud)

**ArSilicii** power units are found in many Italian motorhomes (e.g. Rimor, Giottiline). The power unit ("master box"
in the electrics compartment) and the wall control panel talk over the **TTK bus** – ArSilicii's name for the bus to
its control panels (also "S-TTK"). This page collects what is known about the bus. If you own such a unit and want
to help testing, please get in touch on [Discord](https://discord.gg/wvPvU5Mc6G).

> Whether all ArSilicii units (including "S-TTK") talk exactly like this is **not verified**. The details below come
> from a CP5L24 (Giottiline W63).

## Planned

| Value | Direction |
|---|---|
| Leisure and starter battery | voltage (0.1 V resolution) |
| Fresh water S1 | levels low / medium / full, overflow |
| Grey water S2, S3 | levels low / medium / full |
| Shore power, "fuse outside" | on/off |
| Light, outside light, water pump | state; switching only when the panel replaces the control panel |

## Connection (preliminary)

You need a **LIN transceiver** – the same green **TJA1021 module** as for Truma (or a TJA1027 with `VIO` at 3.3 V).
The original control panel uses a LIN chip as well (TJA2020).

- **LIN** to the data wire of the TTK connector, **GND** to ground, **VBAT** to 12 V; RX/TX to the satellite or
  panel as for Truma.
- The bus connectors have 4 pins: one pair supplies small loads, the other carries the data. **Measure which wire
  carries the data first:** it idles at about 12 V and flickers while running.
- **Listen only** (control panel stays connected and is the master): leave TX unconnected, do **not** enable the
  master resistor (1 kΩ) on the module.
- **Replace the control panel** (the panel switches itself): unplug the control panel, enable the **master
  resistor** (1 kΩ with diode to 12 V) on the module – otherwise two masters disturb each other.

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

The meaning of the other identifiers (`49`, `55`, `A6`, `8B`, `64`) is still unknown.

## Sources

- Protocol knowledge from [pkoevesdi/ars2mqtt](https://github.com/pkoevesdi/ars2mqtt) (capture on a CP5L24, also
  contains an MQTT bridge) – **no licence, so only the knowledge was taken**, own implementation. Thanks!
- ArSilicii manuals: [DCC-530](https://www.manualslib.com/manual/2437560/Arsilicii-Dcc-530.html?page=11) (TTK bus
  with ArSilicii control panels), [AL-BK20](https://www.manualslib.de/manual/685837/Arsilicii-Al-Bk20.html).

---

← [E-blocks](EN-E-Blocks) · [Home](EN-Home) · 🇩🇪 [Deutsch](E-Block-ArSilicii)
