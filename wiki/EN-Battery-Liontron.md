# 🔋 Liontron

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: Bluetooth, listen only (EKOcast) · older: JBD

## Detection

- **With EKOcast:** manufacturer data with ID `0x0211` (Telink) and plausible battery values. Name = the battery's serial number.
- **Without EKOcast (older batteries):** JBD BMS, run as [JBD](EN-Battery-JBD).

## Setup

- The battery must have been given the **EKOcast firmware** once (via Liontron).
- Search, tap – no connection, no password. Range according to Liontron about 5–10 m.

## Values shown

- Charge level, voltage, current, power, remaining time, capacity, cycles, cell voltages, charge/discharge permission, protection messages (alarm code).
- **No temperature** – the battery only broadcasts a fixed value.

## Notes

- **Liontron app:** the Android app (version 1.6) does no harm when you just look at it, it only listens as well. But if you set the PIN or unlock the battery in it, it connects – while it stays open the battery broadcasts nothing. Other versions (e.g. iPhone) are not checked – if in doubt, close the app.
- The panel and a Cerbo GX with Liontron's EKOcast driver can listen **at the same time**.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Manufacturer data `11 02` + 27 bytes, big endian: protection bits (like JBD, bit 14 = own PIN), voltage (13 bits × 0.01 V) with FET bits, current (raw − 32767) × 0.01 A, remaining/nominal capacity × 0.01 Ah (× 10 with the scaling bit set), SoC, cell count, cycles, cell voltages (byte × 10 + 1500 mV), BMS version, chip type.
- Service data `0x262A`: firmware. Newer firmware also sends a BLE5 frame (not decoded, not by Liontron either).
- All details (German): [`docs/protokolle/liontron_ekocast.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/liontron_ekocast.md)

## Sources

- Liontron: BLE-ADV-Dokumentation und EKOcast-Treiber für Victron (liontron.com/ekocast) / documentation and driver
- Liontron-Android-App 1.6 (nur Protokollwissen / protocol knowledge only)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
