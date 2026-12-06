# 🔋 Battery on the RS485 cable

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: RS485 cable: JBD, Daly, JK

## Detection

- Batteries with a **JBD, Daly or JK BMS** by cable instead of Bluetooth. One battery per RS485 port; it shows up in the search as "… an RS485".

## Setup

- In the web interface set an RS485 port to the mode **"Battery (BMS)"** and choose the BMS, then search.
- Wiring and ports: [RS485](EN-RS485).

## Values shown

- As via Bluetooth for the respective BMS: [JBD](EN-Battery-JBD), [Daly](EN-Battery-Daly-Bulltron), [JK](EN-Battery-JK).

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Requests and frames as for the respective BMS, just over the serial line.
- All details (German): [`docs/protokolle/rs485_akku.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/rs485_akku.md)

## Sources

- Siehe JBD, Daly, JK / see JBD, Daly, JK
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
