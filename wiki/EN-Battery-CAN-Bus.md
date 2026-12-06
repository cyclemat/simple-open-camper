# 🔋 Battery on the CAN bus

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: CAN cable, any manufacturer

## Detection

- Batteries that talk to the inverter via CAN (**Pylontech/SMA/Victron** protocol, 500 kbit/s) – many LiFePO4 batteries with a CAN port, whatever the brand.
- The search switches CAN on for this (500 kbit/s, listen only); the battery shows up as "Akku am CAN-Bus".

## Setup

- CAN port and pins per board: [Board info](EN-Board-Info); set up in the web interface under **RS485 / CAN**.
- By default the panel only listens: another device on the bus (inverter, Cerbo GX) has to acknowledge the messages.
- If only the battery and the panel are on the bus: switch on **"Panel replies like an inverter"** *(beta)* – the panel then acknowledges and sends an inverter's keep-alive message every second; many batteries only send once they get it.

## Values shown

- Charge level, health, voltage, current, power, temperature, charge and discharge limits, permissions, alarms, manufacturer.

## Notes

- On the Waveshare 7"/7B, CAN takes over the "USB" port (flashing via "UART" still works) – there the search does not switch CAN on by itself.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- `0x351` charge/discharge limits, `0x355` SoC/SoH, `0x356` voltage/current/temperature, `0x359`/`0x35A` alarms and warnings, `0x35C` permissions, `0x35E` manufacturer.
- Replying like an inverter: `0x305` with 8 zero bytes every second.
- All details (German): [`docs/protokolle/can_akku_pylontech.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/can_akku_pylontech.md)

## Sources

- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
