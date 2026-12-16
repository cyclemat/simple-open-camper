# 🔋 SmartBat

*Since 0.2.36. Tested by a user (December 2026, 0.2.45, Offgridtec battery with SmartBat BMS): values match the app, also in the live view.*

**For:** batteries that show up over Bluetooth as **"SmartBat-A…"** or **"SmartBat-B…"** ("LiFePO4 Power" app).

## Setup

- **Search for batteries** (Editor → Bluetooth search, or on the panel Settings → Batteries (BMS) → Search) – the
  battery is recognised by its name. Tap it or press **Add**.
- Close the "LiFePO4 Power" app on the phone first – the battery only talks to one device.
- No password needed. The panel derives the encryption from the Bluetooth name itself. Renaming it on the panel is
  fine; the panel remembers the original name.

## Values shown

- State of charge, voltage, current (charging/discharging), temperature, cycles, nominal capacity.
- Cell voltages (up to 15) – only for "SmartBat-B…"; "SmartBat-A…" has no cell data.
- **Read only** – nothing is switched or changed on the battery.

## If no values arrive

- [Turn on the debug log](EN-Troubleshooting) (Editor → Settings → Info), wait a few minutes, download the log and
  send it on [Discord](https://discord.gg/wvPvU5Mc6G). The log of the Bluetooth search also shows what was sent and
  received.

## Protocol

*For developers and the curious – the panel is an independent implementation.*

- Service `FFF0`, notify `FFF4`, write `FFF6`. Text commands `+R<address><register><count>`, answers
  `+RD,<register><data>`; every byte XORed with a key derived from the name. Type B uses the Smart Battery Standard
  registers.
- Details (German):
  [docs/protokolle/smartbat.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/smartbat.md).

## Sources

- Protocol knowledge from the vendor app "LiFePO4 Power" (not freely licensed), own implementation.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
