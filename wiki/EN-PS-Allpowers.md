# ⚡ Allpowers

**Settings → [Power Stations](EN-Power-Stations)** · Status: *beta, not tested on any device* · Connection: Bluetooth, connection

## Detection

- "ALLPOWERS" in the name.

## Setup

- Search, tap – no PIN.

## Values shown

- Charge level, power in/out, remaining time; **AC and DC output switchable**.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Service `FFF0`, values arrive by themselves on `FFF1`: [7] switch bits, [8] SoC, [9…10] W in, [11…12] W out, [13…14] remaining min.
- Switching via `FFF2`: `A5 65 00 B1 01 01 00 <bits: 0 DC, 1 AC, 5 light> <check value>`.

## Sources

- [madninjaskillz/allpowers-ble](https://github.com/madninjaskillz/allpowers-ble) (MIT)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Power Stations](EN-Power-Stations)
