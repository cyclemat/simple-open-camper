# 🔋 Batteries (BMS)

**Settings → Batteries (BMS)** on the panel · **Batteries & energy** tab in the editor. Power stations have their own menu
item: [Power Stations](EN-Power-Stations). Victron devices and Cerbo GX:
[Victron](EN-Victron), Votronic: [Votronic](EN-Votronic).

## Operation

- **Search:** on the panel **Settings → Batteries (BMS)** → "Search". In the editor there is the **[Bluetooth search](EN-Bluetooth-Search)**
  tab for this (since 0.2.33): one search for batteries, battery monitors, charge controllers, power stations, sensors,
  fridges, heaters and Victron, grouped by type. Tap the devices found or "Add". The **Batteries & energy** tab shows
  the devices already set up, split into batteries, battery monitors and charging; "Search devices" jumps from there to
  the Bluetooth search.
- **Close the manufacturer's app first** – most batteries only talk to one device at a time. Exception: batteries that
  only broadcast their values (Liontron with EKOcast, Victron Smart Lithium) – the panel just listens there.
- **PIN / password:** if the battery asks for a pairing PIN or has a password in its app, enter it in the
  "PIN / password" field. The panel shows when the battery asks for it.
- **Not detected?** The **Bluetooth search** lists it under "Unrecognised Bluetooth devices nearby" – pick the
  matching type by hand there. Many batteries of other brands have a JBD, Daly or JK BMS inside. If that does not work: open an
  [issue](https://github.com/cyclemat/simple-open-camper/issues) with the battery's name and a debug log.
- **Tile:** drag the battery tile onto the panel. **Long-press** opens a window with all values the battery reports
  (voltage, current, power, remaining time, temperature, cycles, health, capacity, alarms) and all cells as boxes –
  highest outlined orange, lowest blue, plus the difference (Δ).
- **Read-only** – nothing is switched or changed on the battery.
- **Changing the PIN and removing** are only in the settings, not in the tile window.
- **Troubleshooting:** in the web interface in the Bluetooth search tab "Log (for troubleshooting)" and the debug log
  ([Troubleshooting](EN-Troubleshooting)).

## Supported devices

| Device | Connection | Cells | Status |
|---|---|---|---|
| [ANT](EN-Battery-ANT) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [Berger](EN-Battery-Berger) ("Berger" and "Berger LFP" apps) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [Büttner / Dometic (TEMPRA)](EN-Battery-Buettner) | Bluetooth (token) · **or N-BUS cable (no token)** | ✓ | beta, not tested on any device |
| [CS-BATTERIES](EN-Battery-CS-BATTERIES) | Bluetooth, connection with login | ✓ | beta, not tested on any battery |
| [CTEK Battery Sense](EN-Battery-CTEK) (battery monitor) | Bluetooth, connection with unlock (sticker code) | – | beta, not tested on any device |
| [Daly / Bulltron](EN-Battery-Daly-Bulltron) | Bluetooth, connection · also RS485 | ✓ | test status open – feedback welcome |
| [Eco-Worthy](EN-Battery-Eco-Worthy) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [ECTIVE / Olys / Antarion Solar](EN-Battery-ECTIVE) | Bluetooth, connection | PV, battery, load | beta, untested |
| [intAct Battery-Guard](EN-Battery-Intact) | Bluetooth, connection | voltage | beta, untested |
| [Bluetooth battery (charge level only)](EN-Battery-Charge-Level), e.g. LiFORCE | Bluetooth, connection | charge level | beta, untested in the panel |
| [Enerdrive / TBS Dashboard](EN-Battery-Enerdrive) | Bluetooth, connection | Omnicharge Solar as "Renogy charge controller" | ePRO & co. beta, untested (route B QuickLink) |
| [KA Solar (KickAss MPPT)](EN-Battery-KA-Solar) (charge controller) | Bluetooth, connection | PV, battery, load · load switchable | beta, not tested on any controller |
| [JBD / Xiaoxiang](EN-Battery-JBD) | Bluetooth, connection · also RS485 | ✓ | tested by a user (Supervolt Polar) |
| [JK-BMS](EN-Battery-JK) | Bluetooth, connection · also RS485 | ✓ | test status open – feedback welcome |
| [LiTime / Redodo / PowerQueen](EN-Battery-LiTime) | Bluetooth, connection | – | tested by a user (Redodo, LiTime) |
| [Liontron](EN-Battery-Liontron) | Bluetooth, listen only (EKOcast) · older: JBD | ✓ | beta, not tested on any battery |
| [Offgridtec](EN-Battery-Offgridtec) ("Offgridtec Akku Viewer" app, Topband) | Bluetooth, connection, listen only | ✓ | beta, not tested on any battery |
| [Power Quarry / Shentec](EN-Battery-Power-Quarry) | Bluetooth, connection without pairing | ✓ | tested on the VB037 (2026-11-13) and on a CREABEST battery (user), other models beta |
| [PowerBoozt / Wattstunde Nova](EN-Battery-PowerBoozt) ("BT-Battery") | Bluetooth, connection | ✓ | PowerBoozt tested (200 Ah), Nova beta |
| [Renogy](EN-Battery-Renogy) | Bluetooth, connection | ✓ | DC-DC charger (MPPT), Smart Shunt, LiFePO4 batteries tested; rest beta |
| [SmartBat](EN-Battery-SmartBat) ("LiFePO4 Power" app) | Bluetooth, connection | ✓ (type B) | tested by a user |
| [Super B](EN-Battery-Super-B) | Bluetooth, connection with pairing | – | beta, not tested on any battery |
| [Vatrer](EN-Battery-Vatrer) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [WattCycle](EN-Battery-WattCycle) ("WattCycle" app, "WT…") | Bluetooth, connection | ✓ | tested by a user (314 Ah) |
| [Wattstunde](EN-Battery-Wattstunde) ("WATTSTUNDE" app, Topband) | Bluetooth, connection, listen only | ✓ | beta, not tested on any battery |
| [Battery on the CAN bus](EN-Battery-CAN-Bus) | CAN cable, any manufacturer | – | beta, not tested on any battery |
| [Battery on the RS485 cable](EN-Battery-RS485) | RS485 cable: JBD, Daly, JK | ✓ | beta, not tested on any battery |
| [Victron Smart Lithium](EN-Victron-Bluetooth) | Bluetooth, listen only (Instant Readout) | – | see the Victron page |

All Bluetooth batteries work the same on the panel and on a [satellite](EN-Satellites) (C3/C6/S3).
