# 🔌 E-blocks (power distribution units)

The **e-block** (power distribution unit) sits in almost every motorhome and caravan: it distributes the 12 V to
lights, pump and sockets, separates leisure and starter battery and reads the tanks. It is operated from a small
control panel on the wall. The panel can replace or listen to this control panel – in a different way for each
manufacturer.

## Supported e-blocks

| E-block | Control panel | Connection | Panel | Status | Page |
|---|---|---|---|---|---|
| **CBE DS-300** (also DS-300/E) | PC-100, PC-200, PC220 | I²C: relay module + ADC on the 16-pin connector 17 | ESP32-P4 only | Beta, untested | [CBE DS-300](EN-E-Block-CBE-DS300) |
| **Nordelettronica** NE185, NE355 | NE187, NE334, NE274 | RS485 cable (listening, switching optional) | all with RS485 | Beta, untested | [Nordelettronica](EN-E-Block-Nordelettronica) |
| **ArSilicii** (TTK bus, e.g. CP5L24, AL-BK20) | CP5-TTK | LIN module (single-wire bus, listen or replace the control panel) | – | in preparation (protocol known, testers wanted) | [ArSilicii](EN-E-Block-ArSilicii) |

More manufacturers (e.g. Schaudt) will follow as soon as someone with such a unit can help testing – please get in
touch on [Discord](https://discord.gg/wvPvU5Mc6G) or open an issue.

## Values on the panel

All e-blocks appear in the editor like the connections of a satellite (e.g. "CBE" or "RS485"): tanks, temperatures,
voltages and switches can be dragged onto the panel as single tiles, and also show up in Home Assistant (via MQTT)
and in the [rules](EN-Rules).

There is also a **full page "E-block"** (editor → page → **Full page: E-block**): the switches large at the top
(CBE: 12 V loads, water pump; Nordelettronica: interior/exterior light, water pump), tanks, temperatures and
voltages below. In the editor the tab **Settings → E-block** shows both (CBE is set up there, Nordelettronica on the
RS485 port).

---

← Back to the [home page](EN-Home) · 🇩🇪 [Deutsch](E-Blocks)
