# ⚡ BrightEMS (Fossibot, AFERIY, Sydpower, ABOK)

**Settings → [Power Stations](EN-Power-Stations)** · Status: *beta, not tested on any device* · Connection: Bluetooth, connection

## Detection

- All power stations with the **BrightEMS** app: Fossibot F2400/F3600 (Pro), AFERIY P210/P310, Sydpower N052/N066, ABOK Ark.
- Name "FOSSIBOT…", "SYDPOWER…", "AFERIY…", "POWER-…" or Bluetooth service `A002`.

## Setup

- Search, tap. If not detected: in the editor (Batteries tab → Search) pick **BrightEMS** by hand under "Other Bluetooth devices nearby".

## Values shown

- Charge level, power in (AC, DC, total) and out, remaining time; **AC and DC output switchable**.

## Notes

- For troubleshooting, with the debug log on, the panel writes every request and the registers to the log.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Service `A002`, write `C304` (without response), replies via notify `C305` (in chunks).
- Request 8 bytes: `11 <fn> <register 2> <count or value 2> <CRC-16/Modbus>`; fn `04` = read status registers (0…79), fn `06` = write a register.
- Status registers: 3 AC in W, 4 DC in W, 6 total in W, 20 total out W, 41 switch bits (9 USB, 10 DC, 11 AC, 12 light), 56 charge × 0.1 %, 58 minutes to full, 59 minutes to empty. Switching: 24 USB, 25 DC, 26 AC, 27 light.

## Sources

- [Ylianst/ESP-FBot](https://github.com/Ylianst/ESP-FBot) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Power Stations](EN-Power-Stations)
