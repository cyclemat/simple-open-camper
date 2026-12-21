# 🔋 Power Quarry / Shentec

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *tested on the VB037 (2026-11-13) and on a CREABEST battery (user), other models beta* · Connection: Bluetooth, connection without pairing

## Detection

- Like the app: manufacturer data "CBT^" (version > 1, 2 = ASCII protocol), otherwise name with product code (10 characters) or name starting with "VB"/"CBT". The panel knows capacity and cell count per model (VB001 … VB107, CBT001).
- **CREABEST** lithium batteries are found as "Power Quarry / Shentec" – tested by a user.

## Setup

- Search, tap – no pairing.

## Values shown

- Charge level, voltage, current, temperature, cycles, cell voltages. Readings only, no settings.

## Notes

- Voltage/current every 20 s, charge level and the rest every minute.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Write `FFE5`/`FFE9` (without response, 20-byte chunks, 30 ms apart), receive `FFE0`/`FFE4` (notify).
- Binary: `AA 55 CMD LEN DATA SUM 0A 0D`, SUM = (CMD + LEN + DATA) & 0xFF – the battery ends its replies with `0D 0A`.
- ASCII: `~` … `\r`, with checksum and length.

## Sources

- Eigene Analyse der App „Power Quarry“ 3.5.2 / own analysis of the app
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
