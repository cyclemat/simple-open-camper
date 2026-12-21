# 🔋 LiTime / Redodo / PowerQueen

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *tested by a user (Redodo, LiTime)* · Connection: Bluetooth, connection

## Detection

- Name "L-12…", "R-12…" or "P-12…" (letter, dash, digits) or manufacturer ID `0x585A`.

## Setup

- Search, tap – no PIN.

## Values shown

- Charge level, voltage, current, cell temperature, remaining and full capacity, protection messages, discharges.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Request `00 00 04 01 13 55 AA 17` → reply little endian: total mV u32 @8, current mA i32 @48, cell temperature i16 @52, remaining u16/100 Ah @62, full u16/100 Ah @64, protection u32 @76, state u16 @88, SoC u16 @90, discharges u32 @96.

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
