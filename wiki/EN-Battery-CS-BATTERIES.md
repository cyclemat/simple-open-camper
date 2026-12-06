# 🔋 CS-BATTERIES

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: Bluetooth, connection with login

## Detection

- Like [JBD](EN-Battery-JBD) (service `FF00`/`FFE0`); the panel detects the login by itself.

## Setup

- The panel handles the login of the app "CS-BATTERIES Smart Connect" itself.
- If the owner set **an own password** (6 characters) in the app, enter it in the "PIN / password" field. The panel tells you when it is missing.

## Values shown

- Like JBD: charge level, voltage, current, temperatures, cycles, charge/discharge permission, cell voltages.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- JBD protocol (see [JBD](EN-Battery-JBD)) with a login first: `FF AA CMD 07 K0…K5 81 SUM`.
- `Ki = (MAC[i] ^ char[i]) + 0x81` (MAC in write order), SUM = sum of bytes 2…10 (low byte).
- CMD `0x21` = app key (fixed in the app), `0x18` = user password. Reply `FF AA CMD LEN STATUS …`, status 0 = accepted.

## Sources

- Eigene Analyse der App „CS-BATTERIES Smart Connect“ 2.3 / own analysis of the app
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
