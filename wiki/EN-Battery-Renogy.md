# 🔋 Renogy

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *DC-DC charger with MPPT, Smart Shunt and LiFePO4 batteries tested (2026-12-18), other devices beta* · Connection: Bluetooth, connection

> ✅ **Tested (2026-12-18):** Renogy **DC-DC charger with MPPT**, **Smart Shunt** and **LiFePO4 batteries** run
> on real hardware. Charge controllers (Rover/Wanderer/Adventurer), inverters and the other models are still untested.

## Detection

- **Battery with its own Bluetooth:** "RNGRBP…", "RNGC…" or manufacturer ID `0xE14C` ("Pro"), "RNGPRO…".
- **On the BT-1/BT-2 module:** "BT-TH-…" – the name does not tell what is behind it; the first connection finds out (battery, charge controller, DC-DC charger) and remembers it.
- **Charge controllers and DC-DC chargers with built-in Bluetooth** *(since 0.2.33)*: "RNGRCC…", "RNGRCB…",
  "RNGP2830…", REGO; every "RNGRBC…" counts as a DC-DC charger.
- **Other devices:** inverters "RNGRIU…"/"BTRIC…" (on a BT-1/BT-2 without a model reply an inverter is looked for),
  Smart Shunt 300 "RTMSHUNT…", **Smart Shunt 500** "RNGSHUNT500…" *(since 0.2.33)*.
- **Power stations** (Renogy 500, PEX): own page [Renogy power stations](EN-PS-Renogy).

## Setup

- Search, tap – no PIN.

## Values shown

- **Battery:** charge level, voltage, current, capacity, cycles, temperatures, alarms, cell voltages.
- **Charge controllers** (Rover/Wanderer/Adventurer), **DC-DC chargers** (DCC/RBC), **inverters**, **Smart Shunt 300**: own tiles, read-only.
- Charge controllers show the charging stage (bulk, absorption, equalise, float …), DC-DC chargers with MPPT the charging power.
- **Smart Shunt 500:** voltage, current, charge level, capacity, temperature, cycles (battery monitor).
- **Unknown Renogy device?** Connect it, then enter `renogy scan` in the serial monitor over USB – the panel dumps
  the registers raw into the log. Send that log with an [issue](https://github.com/cyclemat/simple-open-camper/issues).

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Replies on `FFF1` (service `FFF0`), requests on `FFD1` (service `FFD0`).
- Battery (Modbus): old at address `0x30`, "Pro" at `0xFF` (else the other one is tried). `0x13B2` ×7 = current/voltage/charge/capacity/cycles, `0x1388` ×34 = cells/temperatures, `0x13EC` ×8 = alarms and switches.
- Smart Shunt 300: values arrive by themselves (notify `C411`), frame starts with `42 57 01 19`.
- Smart Shunt 500 (Modbus at `0xFF`): `0x1000` voltage, `0x1001/02` current, `0x2019` capacity/charge level.
- Field layout of the new devices from the Renogy app (own implementation).

## Sources

- [cyrils/renogy-bt](https://github.com/cyrils/renogy-bt) (GPL-3.0, nur Protokollwissen / protocol knowledge only)
- [IAmTheMitchell/renogy-ble](https://github.com/IAmTheMitchell/renogy-ble) (Apache-2.0)
- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
