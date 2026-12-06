# 🔋 Vatrer

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: Bluetooth, connection

## Detection

- 15-character name made of date and type (e.g. "2403151280100A1") with the Nordic UART service.

## Setup

- Search, tap – no PIN.

## Values shown

- Charge level, voltage, current, temperatures, switches, alarms, cell voltages.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Nordic UART: service `6e400001-…`, notify `6e400003-…`, write `6e400002-…`.
- Modbus, device `0x02`: `0x00` ×20 = values, `0x34` ×18 = temperatures/switches/alarms.

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
