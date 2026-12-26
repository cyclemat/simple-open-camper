# 🔌 CBE DS-300 (replacing the PC-100 / PC-200 / PC220 control panel)

**Settings → E-block** (editor: tab E-block) · Status: *Beta, not tested on a vehicle with SOC* · Connection: I²C
(relay module + ADC) · **ESP32-P4 panels** only · since 0.2.32

Many Italian motorhomes (Elnagh, Laika, Rimor, McLouis …) have a **CBE DS-300** distribution unit with a small
control panel (PC-100, PC-200, PC220). The control panel is **only a remote control**: through the 16-pin
**connector 17** it pulls two command lines to ground and reads the tank probes. The panel does exactly that – with a
relay module (PCF8574) and an ADC (ADS1115) on the I²C connector.

> **All the groundwork comes from [danderik88/cbe-ds300-esphome-panel](https://github.com/danderik88/cbe-ds300-esphome-panel)**
> (MIT licence): pinout of connector 17, wiring diagram, perfboard layout, 3D-printed plug, pitfalls. All technical
> instructions with pictures are there – **please read them before building.** SOC uses the same circuit; the
> firmware is its own implementation.

## What works

| Value in the device list ("CBE") | Tile | Note |
|---|---|---|
| **12 V loads** (pin 14, C.GEN) | switch | switching off asks first (can be turned off) |
| **Water pump** (pin 6, C.POMPA) | switch | |
| **Fridge** (pin 4, +12 V) | switch | from 0.2.66 (beta), own relay on NO, no output set by default |
| **Fresh water**, **grey water** | tank (steps from the probes) | one input per probe |
| Temperature probes (CBE NTC inside/outside) | temperature | B value, R25, series resistor adjustable |
| Voltages (e.g. starter battery via divider) | voltage | divider factor adjustable |
| On/off inputs (D+, mains) | on/off | above 6 V (after divider) = on |

Plus the **full page "E-block"**: the switches large at the top, tanks, temperatures and voltages below
(editor → page → *Full page: E-block*; also in the [live view](EN-Live-View)).

## What you need

| Part | Note |
|---|---|
| ESP32-P4 panel with I²C connector | e.g. [CrowPanel Advanced 7"/9"/10.1"](EN-Board-CrowPanel-Advanced-7-P4): socket **J13** (HY2.0-4P: 1 SCL, 2 SDA, 3 3V3, 4 GND) |
| PCF8574 module | address 0x20 (A0–A2 to GND) |
| 2-channel relay module, 5 V coils, opto-isolated, **low-level trigger**, with `GND · VCC · JD-VCC` | **remove** the VCC–JD-VCC jumper; with a fridge use a **4-channel module** |
| ADS1115 module | address 0x48 (ADDR to GND **with a wire**) |
| Resistors | 10 kΩ 1 % per NTC probe, 100 kΩ per tank probe |
| Plug for connector 17 | 3D-print file in danderik88's repo |

## Wiring (short version)

In detail, with diagrams and pictures: **[danderik88's README](https://github.com/danderik88/cbe-ds300-esphome-panel#3-wire-the-interface)**.

![CBE DS-300: relays and ADS1115 on connector 17 (J9)](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/cbe_ds300_anschluss.svg)

*Own drawing based on danderik88 and WomoNET. The original DS-300 schematic and the block diagram are in the
[WomoNET wiki](https://wiki.womonet.io/protocols/cbe_ds_series/) ([archive copy](https://web.archive.org/web/20260215222141/https://wiki.womonet.io/protocols/cbe_ds_series/)) – for licence reasons they are not shown here.*

| Connector 17 | Signal | to |
|---|---|---|
| 15 | +12 V (B2) | 2 A fuse → buck converter → panel; with a fridge also (through a fuse) **COM** of relay 3 |
| 3 | ground | buck converter, COM of both relays |
| 14 | C.GEN – 12 V loads (to ground = on) | **NC** of relay 1 |
| 6 | C.POMPA – water pump (to ground = on) | **NC** of relay 2 |
| 9 | grey water full (REC 3/3) | 3V3 → 100 kΩ → ADS A2 → pin 9 |
| 11 | AGND – probe ground (**not** ground!) | **own wire** to ADS GND |
| 13 / 2 / 8 / 7 | grey ⅓ / fresh ⅓, ⅔, full | optional, like pin 9 to more inputs |
| 5 | D+ (alternator running, 12 V) | optional: divider → ADS input, type "on/off input" |
| 10 | 230 V present (signal) | optional: divider → ADS input, type "on/off input" |
| 12 | +12 V (B1, starter battery) | optional: divider → ADS input, type "voltage" |
| 4 | fridge relay – switched with **+12 V** (not to ground) | **NO** of relay 3 (from 0.2.66, beta) |
| 1 / 16 | unknown | leave free |

Pins 4, 5, 10, 12 and 1/16 according to the [WomoNET wiki](https://wiki.womonet.io/protocols/cbe_ds_series/) (reverse
engineering, unverified). There the connector on the board is called **J9**: TE **AMPMODU MOD II**, 16 pins, 2 × 8,
2.54 mm pitch – instead of the 3D print a MOD II 2 × 8 receptacle housing fits. Never connect the 12 V signals (D+,
230 V, B1) directly to the ADS1115, always through a divider (e.g. 100 kΩ / 22 kΩ, divider factor ≈ 5.5).

- **I²C** from the panel (J13) to PCF8574, ADS1115 and the input side of the relay module (VCC = **3.3 V**).
- **PCF8574 P0 → IN1** (12 V loads), **P1 → IN2** (pump), optionally **P2 → IN3** (fridge). 5 V for the relay coils
  on **JD-VCC**.
- **Fridge (relay 3):** COM through its own fuse to pin 15 (+12 V), **NO** to pin 4. Unlike relays 1/2 this is
  **always NO**: panel off, restarting or broken = fridge relay in the DS-300 off. Never tie pin 4 to ground.
- **NTC probes:** 3V3 → 10 kΩ → ADS A0 (or A1) → probe → GND.
- **Fail-safe:** at rest (panel off, restarting, broken) the NC contacts are closed → loads and pump stay **on**. The
  panel energises a relay only to switch something **off**.
- Before plugging in: relay module powered, panel off → relay 1 must show continuity between COM and NC.

## Setup

1. Editor → **Settings → E-block** → turn on *Connect the e-block via relays and ADC*.
2. **Scan I²C bus**: 0x20 (PCF8574) and 0x48 (ADS1115) must show up (plus the panel's own addresses, e.g. 0x5D
   touch).
3. Relays: address, outputs (default P0 = 12 V loads, P1 = pump, fridge = *none*), *Relays on the NC contacts*
   (default; does not apply to the fridge, which is always NO).
4. ADC: choose the type of each input. Defaults as in danderik88's build: **A0** temperature inside, **A1**
   temperature outside, **A2** grey water probe (full). Each input shows the measured voltage live.
5. **Save.** The values appear in the device list under **"CBE"**.

| Setting | Default | Meaning |
|---|---|---|
| Probe wet below | 1.6 V | dry ≈ 3.3 V, wet clearly lower |
| Divider supply | 3.30 V | voltage at the top of the series resistors |
| NTC B value / R25 / series resistor | 3950 / 9200 Ω / 10 kΩ | values of the CBE probes according to danderik88 |
| Level when wet | 100 % | per probe: e.g. 33, 67, 100 for fresh water ⅓, ⅔, full |
| Divider factor | 1 | e.g. 5.7 with 47 kΩ / 10 kΩ for 12 V signals |

A second ADS1115 (0x49) gives four more inputs (B0–B3), e.g. for all fresh-water probes, D+ and mains.

## Good to know

- **After a panel restart** the 12 V loads and the pump are **on** again (as with the CBE control panel). The fridge
  gets its last state back.
- **A 12 V fridge drains the battery:** best couple it to D+ with a [rule](EN-Rules) (pin 5 as on/off input) or
  switch it off at low voltage.
- **No low-voltage cut-off any more:** the old control panel switched off below about 10 V, the DS-300 itself does
  not. Keep an eye on the battery (e.g. with a [rule](EN-Rules) that switches off the 12 V loads).
- **No resistor** between pin 14/6 and ground – otherwise the DS-300 does not switch.
- If the router or Home Assistant hang on the 12 V loads, they go off too.
- Relay does not click? Tie IN to GND by hand: if it clicks then, a Dupont wire is usually broken.

## Sources and licence

Pinout, circuit and notes: [danderik88/cbe-ds300-esphome-panel](https://github.com/danderik88/cbe-ds300-esphome-panel),
MIT licence, Copyright (c) danderik88. More pins and connector type: [WomoNET wiki "CBE DS Powerblock Series"](https://wiki.womonet.io/protocols/cbe_ds_series/)
(knowledge only). CBE is a trademark of its owner; SOC is not affiliated with CBE.

---

← [E-blocks](EN-E-Blocks) · [Home](EN-Home) · 🇩🇪 [Deutsch](E-Block-CBE-DS300)
