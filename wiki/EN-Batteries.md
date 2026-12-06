# 🔋 Batteries (BMS)

**Settings → Batteries (BMS)** on the panel · **Batteries** tab in the editor. Power stations have their own menu
item: [Power Stations](EN-Power-Stations). Victron devices and Cerbo GX:
[Victron](EN-Victron), Votronic: [Votronic](EN-Votronic).

## Operation

- **Search:** on the panel **Settings → Batteries (BMS)** → "Search", in the editor **Batteries** tab → "Search". Tap
  the batteries found or "Add".
- **Close the manufacturer's app first** – most batteries only talk to one device at a time. Exception: batteries that
  only broadcast their values (Liontron with EKOcast, Victron Smart Lithium) – the panel just listens there.
- **PIN / password:** if the battery asks for a pairing PIN or has a password in its app, enter it in the
  "PIN / password" field. The panel shows when the battery asks for it.
- **Not detected?** The editor search lists it under "Other Bluetooth devices nearby" – pick the matching type by hand
  there. Many batteries of other brands have a JBD, Daly or JK BMS inside. If that does not work: open an
  [issue](https://github.com/cyclemat/simple-open-camper/issues) with the battery's name and a debug log.
- **Tile:** drag the battery tile onto the panel. **Long-press** opens a window with all values the battery reports
  (voltage, current, power, remaining time, temperature, cycles, health, capacity, alarms) and all cells as boxes –
  highest outlined orange, lowest blue, plus the difference (Δ).
- **Read-only** – nothing is switched or changed on the battery.
- **Changing the PIN and removing** are only in the settings, not in the tile window.
- **Troubleshooting:** in the web interface under Batteries "Log (for troubleshooting)" and the debug log
  ([Troubleshooting](EN-Troubleshooting)).

## Supported devices

| Device | Connection | Cells | Status |
|---|---|---|---|
| [ANT](EN-Battery-ANT) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [Berger](EN-Battery-Berger) ("Berger" and "Berger LFP" apps) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [CS-BATTERIES](EN-Battery-CS-BATTERIES) | Bluetooth, connection with login | ✓ | beta, not tested on any battery |
| [Daly / Bulltron](EN-Battery-Daly-Bulltron) | Bluetooth, connection · also RS485 | ✓ | test status open – feedback welcome |
| [Eco-Worthy](EN-Battery-Eco-Worthy) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [JBD / Xiaoxiang](EN-Battery-JBD) | Bluetooth, connection · also RS485 | ✓ | test status open – feedback welcome |
| [JK-BMS](EN-Battery-JK) | Bluetooth, connection · also RS485 | ✓ | test status open – feedback welcome |
| [LiTime / Redodo / PowerQueen](EN-Battery-LiTime) | Bluetooth, connection | – | beta, not tested on any battery |
| [Liontron](EN-Battery-Liontron) | Bluetooth, listen only (EKOcast) · older: JBD | ✓ | beta, not tested on any battery |
| [Power Quarry / Shentec](EN-Battery-Power-Quarry) | Bluetooth, connection without pairing | ✓ | tested on the VB037 (2026-11-13), other models beta |
| [Renogy](EN-Battery-Renogy) | Bluetooth, connection | ✓ | beta, not tested on any device |
| [Super B](EN-Battery-Super-B) | Bluetooth, connection with pairing | – | beta, not tested on any battery |
| [Vatrer](EN-Battery-Vatrer) | Bluetooth, connection | ✓ | beta, not tested on any battery |
| [Battery on the CAN bus](EN-Battery-CAN-Bus) | CAN cable, any manufacturer | – | beta, not tested on any battery |
| [Battery on the RS485 cable](EN-Battery-RS485) | RS485 cable: JBD, Daly, JK | ✓ | beta, not tested on any battery |
| [Victron Smart Lithium](EN-Victron-Bluetooth) | Bluetooth, listen only (Instant Readout) | – | see the Victron page |

All Bluetooth batteries work the same on the panel and on a [satellite](EN-Satellites) (C3/C6/S3).
