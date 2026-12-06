# 🔋 Renogy

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any device* · Connection: Bluetooth, connection

## Detection

- **Battery with its own Bluetooth:** "RNGRBP…", "RNGC…" or manufacturer ID `0xE14C` ("Pro"), "RNGPRO…".
- **On the BT-1/BT-2 module:** "BT-TH-…" – the name does not tell what is behind it; the first connection finds out (battery, charge controller, DC-DC charger) and remembers it.
- **Other devices:** inverters "RNGRIU…"/"BTRIC…", Smart Shunt 300 "RTMSHUNT…".

## Setup

- Search, tap – no PIN.

## Values shown

- **Battery:** charge level, voltage, current, capacity, cycles, temperatures, alarms, cell voltages.
- **Charge controllers** (Rover/Wanderer/Adventurer), **DC-DC chargers** (DCC/RBC), **inverters**, **Smart Shunt 300**: own tiles, read-only.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Replies on `FFF1` (service `FFF0`), requests on `FFD1` (service `FFD0`).
- Battery (Modbus): old at address `0x30`, "Pro" at `0xFF` (else the other one is tried). `0x13B2` ×7 = current/voltage/charge/capacity/cycles, `0x1388` ×34 = cells/temperatures, `0x13EC` ×8 = alarms and switches.
- Smart Shunt 300: values arrive by themselves (notify `C411`), frame starts with `42 57 01 19`.

## Sources

- [cyrils/renogy-bt](https://github.com/cyrils/renogy-bt) (GPL-3.0, nur Protokollwissen / protocol knowledge only)
- [IAmTheMitchell/renogy-ble](https://github.com/IAmTheMitchell/renogy-ble) (Apache-2.0)
- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
