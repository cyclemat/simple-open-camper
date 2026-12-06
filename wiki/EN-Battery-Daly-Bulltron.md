# 🔋 Daly / Bulltron

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *test status open – feedback welcome* · Connection: Bluetooth, connection · also RS485

## Detection

- Name "DL-…", "DL"/"JHB" in the name or Daly manufacturer ID (`0x102`, `0x104`, `0x107`, `0x302`, `0x303`, `0x402`).
- Bulltron uses Daly BMS.

## Setup

- Search, tap – no pairing needed.

## Values shown

- Charge level, voltage, current, temperature, cycles, cell voltages.

## Notes

- Also **via RS485 cable**: [Battery on the RS485 cable](EN-Battery-RS485).

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Service `FFF0`, replies `FFF1` (notify), requests `FFF2`. No pairing.
- Modbus RTU: `D2 03 LEN DATA CRClo CRChi`, CRC-16/Modbus (start `0xFFFF`, polynomial `0xA001`).
- Second variant `0x81` (reply `0x51`): 64 registers from 0 and 62 from `0x41`.

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
