# 🔋 WattCycle

*Since 0.2.39 – confirmed by a user on a 314 Ah battery (December 2026).*

**For:** WattCycle LiFePO4 batteries with Bluetooth ("WattCycle" app). They usually show up as **"WT…"**, some as
**"XDZN…"**.

## Setup

- **Search for batteries** (editor → Bluetooth search, or on the panel Settings → Batteries (BMS) → Search). The panel
  recognises the battery by its manufacturer data or its name. Then tap it or click **Add**.
- Close the "WattCycle" app on your phone first – the battery only talks to one device.
- No password and no pairing needed.
- If it only appears under "Other Bluetooth devices nearby": choose **"WattCycle"** there and add it.
- Some WattCycle batteries have a **JBD BMS** inside (Bluetooth service `FF00`). They run as [JBD](EN-Battery-JBD). If the
  log says "Dienst FF00 vorhanden" (service FF00 present), remove the battery and add it manually as **JBD**.

## Values shown

- State of charge, voltage, current (charging/discharging), temperature (cell sensors), cycles, nominal capacity, state of
  health (SoH, if the battery reports it).
- All cell voltages.
- Charge and discharge MOSFET (on/off) and alarms (protection cut-offs, faults).
- Firmware and serial number (once after connecting).
- **Read only** – nothing is switched or changed on the battery.

## If no values arrive

- On the first connection the panel tries several write formats (this can take up to ~15 s) and remembers the one that
  works. The log then says "WattCycle antwortet auf Kopf …".
- [Turn on the debug log](EN-Troubleshooting) (editor → Settings → Info), wait a few minutes, download the log and send it
  on [Discord](https://discord.gg/wvPvU5Mc6G). The log of the Bluetooth search also shows what was sent and received. A
  screenshot from **nRF Connect** (name, services, manufacturer data "RAW") helps too.

## Protocol

*Technical details for developers – the panel uses its own implementation.*

- Service `FFF0`, notify `FFF1`, write `FFF2`; first write `HiLink` to `FFFA`. Frame
  `7E 00 01 03 <register> 00 00 <CRC> 0D`, CRC-16/Modbus. Register 140 = values, 141 = status/MOSFET/alarms,
  146 = product info.
- Details (German):
  [docs/protokolle/wattcycle.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/wattcycle.md).

## Sources

- Protocol knowledge from the manufacturer's "WattCycle" app (not freely licensed) and the project
  [frabnet/esphome-wattcycle-ble](https://github.com/frabnet/esphome-wattcycle-ble) (no licence) – knowledge only, own
  implementation.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
