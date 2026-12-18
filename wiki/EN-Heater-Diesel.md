# 🔥 Diesel heater

**Settings → Gas/Heating → [Heating](EN-Heating)** · Status: *Nordkapp Air tested (2026-12-18), others beta* · Connection: Bluetooth

- Chinese diesel heaters with Bluetooth: **Vevor/Hcalory** with the "AirHeaterBLE" app (also the encrypted variant) and
  **HeaterCC/AirHeater**. Names like BYD-…, Heater…, "Air Heater", HC-…, BAC-…, CRONUS…, Hcalory…, boygu… are detected.
- **Booyood** (e.g. **Nordkapp**, "Booyood" app) – ✅ **Nordkapp Air tested** (2026-12-18): all three protocol versions – the new **V2.1** ("FE AA", encrypted
  with the heater's MAC, login with the PIN) is detected automatically too. Protocol:
  [docs/protokolle/booyood_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/booyood_ble.md).
- Set up under **Gas/Heating → Search heater** (editor: Gas/Heating tab), shows up as "Dieselheizung". Close the app first.
- Tile: on/off, level or target temperature, cabin temperature; faults (E1…E10) in red.
- **Control:** long-press the tile → **on/off**, **level ±**, **target temperature ±**. On the Victron display in the
  web interface (battery card).
- Safety: only on/off, level and temperature – no pump or setup values. If the heater reports a fault, only switching
  off is possible. At least 0.7 s between commands.
- The app passkey is 1234 by default; if you changed it, enter it in the **PIN / password** field.
- **Hcalory TB3, HBU1S and others with the "MVP2" protocol** (name "Heater####") *(beta, since 0.2.28, untested)*: set
  up the same way; enter the Hcalory app's PIN in the **PIN** field (factory **0000**, empty = 0000). On/off,
  temperature or level mode, target 8–36 °C, level 1–10, voltage, ambient and case temperature.
- **Autoterm Air 2D/4D with the original Bluetooth adapter** *(beta, since 0.2.41, untested)*: see
  [Autoterm](EN-Heater-Autoterm#bluetooth-adapter).
- Not yet: Hcalory MVP1 and Sunster (other protocols).

---

← Back to [Heating](EN-Heating)
