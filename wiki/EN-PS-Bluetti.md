# ⚡ Bluetti

**Settings → [Power Stations](EN-Power-Stations)** · Status: *beta, not tested on any device* · Connection: Bluetooth, connection

## Detection

- Advertised name "<type><serial number>", e.g. "AC1802235000123". Types include **AC2A, AC2P, AC50B, AC60(P), AC70(P), AC180(T/P), AC200L/M/PL, AC300, AC500, AP300, EB3A, EL10, EL30V2, EL100V2, EP500(P), EP600, EP760, EP800, EP2000, Handsfree, PR30V2, PR100V2**.

## Setup

- Search, tap – no PIN. The panel handles the encryption of newer models itself.

## Values shown

- Charge level, power in/out; **AC and DC output switchable**.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Modbus RTU, address `0x01`, via service `FF00` (notify `FF01`, write `FF02`).
- Two register generations ("iot 1": SoC 43, power 36…39; "iot 2": SoC 102, power 140…146). Switching: registers 3007/3008 or 2011/2012.
- Newer devices: prompt `**`, key from MD5, P-256 key exchange, then AES-256-CBC per message.

## Sources

- [Patrick762/bluetti-bt-lib](https://github.com/Patrick762/bluetti-bt-lib) (MIT)
- [warhammerkid/bluetti_mqtt](https://github.com/warhammerkid/bluetti_mqtt) (MIT)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Power Stations](EN-Power-Stations)
