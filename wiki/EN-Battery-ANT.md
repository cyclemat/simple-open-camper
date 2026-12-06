# 🔋 ANT

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: Bluetooth, connection

## Detection

- Name "ANT-BLE…" (e.g. "ANT-BLE24…", "ANT-BLE3…").

## Setup

- Search, tap, done – no PIN.

## Values shown

- Charge level, voltage, current, power, temperatures, cell voltages.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Frame: `7E A1 TYPE ADDR(2) LEN DATA CRC(2) AA 55` – CRC-16/Modbus over TYPE…DATA, little endian.
- Request status: `7E A1 01 0000 BE CRC AA 55`, reply type `0x11`; values after cells and temperatures.

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
