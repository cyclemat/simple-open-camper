# 🔋 JBD / Xiaoxiang

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *tested by a user (Supervolt Polar)* · Connection: Bluetooth, connection · also RS485

## Detection

- Bluetooth service `FF00` or name "JBD…", "SP…"/"DP…" with digits, "xiaoxiang".
- Variants with service `FFF0` (e.g. DH04) or `FFE0` are tried as well.
- **Berger LFP** (name "11608…"/"BER11608…", from 0.2.31, beta): service `FFF0` with swapped channels –
  see [Berger](EN-Battery-Berger).
- Inside many batteries of other brands – also older [Liontron](EN-Battery-Liontron) and [CS-BATTERIES](EN-Battery-CS-BATTERIES).
- **Supervolt Polar**: runs as JBD – tested by a user.
- **Overkill Solar** (BMS and batteries, app "Overkill Solar BMS"): this is a JBD BMS and runs as JBD – detected by
  service `FF00`; otherwise assign "JBD" by hand in the [Bluetooth search](EN-Bluetooth-Search). Not yet tested with an
  Overkill device – feedback welcome.

## Setup

- Search, tap. If the battery has a password in its app, put it in the "PIN / password" field.

## Values shown

- Charge level, voltage, current, remaining/nominal capacity, cycles, temperatures, charge/discharge permission, protection messages (alarm code), cell voltages.

## Notes

- Also **via RS485 cable**: [Battery on the RS485 cable](EN-Battery-RS485).

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Service `FF00`, notify `FF01`, write `FF02`.
- Frame: `DD CMD STATUS LEN DATA SUM(2, BE) 77`, SUM = `0x10000` − sum(STATUS…DATA).
- Basic values: `DD A5 03 00 FF FD 77` → voltage u16/100, current s16/100 (+ charging), remaining u16/100 Ah, nominal u16/100 Ah, cycles, date, balancing (2×2), protection u16, version, SoC, FET (bit 0 charge, bit 1 discharge), cells, NTC count, NTC u16 in 0.1 K.
- Cell voltages: `DD A5 04 00 FF FC 77` → u16 mV per cell.

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
