# 🔋 JK-BMS

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *test status open – feedback welcome* · Connection: Bluetooth, connection · also RS485

## Detection

- Name starts with "JK" (e.g. "JK-B2A24S…", "JK_…").

## Setup

- Search, tap. The BMS Bluetooth PIN goes into the "PIN / password" field if needed.

## Values shown

- Charge level, voltage, current, temperatures, cycles, cell voltages.

## Notes

- Also **via RS485 cable**: [Battery on the RS485 cable](EN-Battery-RS485).

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- JK02: request device info (`0x97`) and cell data (`0x96`), then the 300-byte frame arrives.
- Frame `55 AA EB 90 TYPE …`, 300 bytes, byte 299 = sum of bytes 0…298 (low byte). TYPE 2 = cell data, 3 = device info (firmware from byte 30).
- From firmware 11 the 32-cell layout, otherwise 24; without info detected at byte 287.

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
