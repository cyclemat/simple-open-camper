# 🚐 Swift / Sterling caravans (Sargent CAN)

**Settings → RS485 / CAN → CAN bus** · Status: *beta, not tested on any caravan* · Connection: CAN bus (125 kbit/s) ·
since 0.2.53

Recent **Swift** and **Sterling** caravans link the control panel, the Sargent power supply (EC6xx), the Alde heating
and the solar charger with a CAN bus. The panel listens on that bus and shows the values in the device list under
**“Swift”** – and, if you like, all together as a full page.

## What works

| Value in the device list (“Swift”) | Tile |
|---|---|
| Vehicle battery, leisure battery (voltage), leisure battery current | value |
| Solar current, solar panel voltage, mains current | value |
| Inside and outside temperature, inside humidity | value |
| Heating: set point, electric level (kW), gas on, hot water, faults | value / on-off – **display only** |
| Pump, mains, engine running, solar charging | on-off |
| Warnings: frost, vehicle/leisure battery, mains, 230 V overcurrent | on-off (for rules and notifications) |
| Interior, awning and entry light | switch – only if allowed |
| Bedroom and living area light (dimmers) | switch with brightness – only if allowed |

## Full page

In the web editor set a page to **“Full page: E-Block”**: the five lights large at the top, below them batteries,
currents, temperatures and the heating. Warnings and faults appear there only while active. With many values the
page scrolls vertically.

## Wiring

- Use a CAN port of the panel (built in, e.g. Waveshare 4.3B) or a CAN transceiver (e.g. **SN65HVD230**, 3.3 V) and
  connect it **in parallel** to CAN-H and CAN-L of the caravan – do not break the bus.
- The bus is already terminated: do **not** add a 120 Ω resistor (remove the jumper on the transceiver module).
- Connect ground; power the panel from a fused supply.

## Setup

1. **Switch CAN on**, enter the TX/RX pins.
2. Switch on **“Read the caravan's values”** – the bit rate is set to 125 kbit/s; RV-C and NMEA 2000 are switched off
   (one protocol per bus).
3. Below the switch you see how many of the eight message types are currently received.

## Switching lights

By default the panel **only listens** and transmits nothing. Only with **“Switch and dim lights (panel transmits)”**
does it send light commands. Two things to know:

- The light commands on this bus **toggle**. The panel only sends when it knows the current state.
- Every light command also carries the heating set point and the hot water level. The panel fills in the values last
  reported and does not send while it does not know them. This is untested on a real caravan – after the first
  switching please check on the control panel that the heating is unchanged.

The **heating** cannot be controlled in this version.

## Troubleshooting

- Nothing arrives: CAN-H/CAN-L swapped, bit rate (125 kbit/s), pins. The serial command `can` shows the bus.
- The serial command **`swift`** shows the last raw data per message – please include it in feedback.

Background and byte layout: `docs/protokolle/swift_sargent_can.md` in the repository.
