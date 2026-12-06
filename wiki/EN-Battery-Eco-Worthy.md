# 🔋 Eco-Worthy

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: Bluetooth, connection

## Detection

- Name "ECO-WORTHY…" or "DCHOUSE…".

## Setup

- Search, tap – no PIN.

## Values shown

- Charge level, voltage, current, temperatures, cell voltages.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- After two start commands the battery sends frames `A1` (values) and `A2` (cells, temperatures) by itself.
- Each notify is a whole frame: `A1`/`A2` (version 1) or MAC + `A1`/`A2` (version 2, padded by 2 bytes in front); CRC-16/Modbus at the end, little endian.

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
