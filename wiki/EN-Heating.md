# Heating

### 🔥 Diesel heater *(beta, untested)*

- Chinese diesel heaters with Bluetooth: **Vevor/Hcalory** with the "AirHeaterBLE" app (also the encrypted variant) and
  **HeaterCC/AirHeater**. Names like BYD-…, Heater…, "Air Heater", HC-…, BAC-…, CRONUS…, Hcalory…, boygu… are detected.
- **Booyood** (e.g. **Nordkapp**, "Booyood" app): all three protocol versions – the new **V2.1** ("FE AA", encrypted
  with the heater's MAC, login with the PIN) is detected automatically too. Protocol:
  [docs/protokolle/booyood_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/booyood_ble.md).
- Set up under **Gas/Heating → Search heater** (editor: Gas/Heating tab), shows up as "Dieselheizung". Close the app first.
- Tile: on/off, level or target temperature, cabin temperature; faults (E1…E10) in red.
- **Control:** long-press the tile → **on/off**, **level ±**, **target temperature ±**. On the Victron display in the
  web interface (battery card).
- Safety: only on/off, level and temperature – no pump or setup values. If the heater reports a fault, only switching
  off is possible. At least 0.7 s between commands.
- The app passkey is 1234 by default; if you changed it, enter it in the **PIN / password** field.
- Not yet: Hcalory MVP1/MVP2 and Sunster (other protocols).

### 🔥 Truma heating

- **CP Plus** wired on the LIN bus *(beta)*: step-by-step guide in [Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN).
- **iNet X:** Enable the protocol in the settings, tap **"iNet X koppeln"** and then open **"Add device"** on the
  control panel (3 minutes). The iNet X remembers at most four devices.
- **Classic iNet Box** (with CP Plus) over Bluetooth *(beta)*: guide in [Truma iNet Box over Bluetooth](EN-Truma-iNet-Box).
- **Faults in plain language** *(beta)*: when the Truma reports a fault with a number, **"What does this mean?"**
  explains it – meaning, what you can check yourself and hints for the workshop. The texts are on the SD card; the tool
  `tools/truma_fehlertexte.py` creates the complete file from the Truma Diagnostic Suite:
  [Truma error texts](EN-Truma-Error-Texts).

### ♨️ Alde

- Connect the LIN wire to the **yellow RJ12 socket** (pin 4, ground pin 2). In the web interface under **Gas/Heating →
  Heating on the LIN bus** choose "Alde Compact" and enter model, UART and pins *(beta)*.
  The panel is the LIN master here (1 kΩ resistor needed) – see [Wired connections](EN-Wired-Connections).
- The panel polls the boiler every 500 ms and only sends on changes – settings on the Alde panel stay valid.
- Compact 3020 HE: as far as known it can only be read, not controlled – not supported.
