# ⚡ Renogy

**Settings → [Power Stations](EN-Power-Stations)** · Status: *Renogy 500 tested (2026-12-08), PEX beta* · since 0.2.33 · Connection: Bluetooth, connection

## Detection

- **Renogy 500 ("Phoenix")** on the BT-1/BT-2 module "BT-TH-…": recognised by its model name "RPS…" (e.g.
  RPS5080AA-PCS-G1). Devices already set up as a charge controller switch over by themselves at the next poll.
- **Renogy PEX** with built-in Bluetooth: "RNGRPS…" *(beta, not tested on any device)*.

## Setup

- **Close the Renogy app first**, in the editor **Bluetooth search** tab → "Search", tap the device – no PIN.

## Values shown

- Charge level, total input and output, AC, solar and USB-C input, AC, 12 V and USB output, remaining time,
  temperature.
- **AC, 12 V (DC) and USB switchable** – on the panel (long-press the tile), in the web interface and from a satellite.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Modbus over `FFD1`/`FFF1` like the other Renogy devices, address `0xFF`.
- Phoenix: `0x0100` ×33, charge level from remaining/full capacity (`0x0102`/`0x0101`). PEX: `0x0104` ×33, charge
  level `0x0122`.
- Outputs in word `0xE006`, one nibble each for USB, 12 V, wireless, AC (2 = on, 1 = off); switching works like the
  app: read the word, change the nibble, write it back.
- Field layout from the Renogy app (own implementation).

## Sources

- [Renogy (batteries, charge controllers)](EN-Battery-Renogy)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Power Stations](EN-Power-Stations)
