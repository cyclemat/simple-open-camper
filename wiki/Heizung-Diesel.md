# 🔥 Dieselheizung

**Einstellungen → Gas/Heizung → [Heizung](Heizung)** · Stand: *Nordkapp Air getestet (2026-12-18), andere Beta* · Anbindung: Bluetooth

- China-Dieselheizungen mit Bluetooth: **Vevor/Hcalory** mit der App „AirHeaterBLE“ (auch verschlüsselte Variante) und
  **HeaterCC/AirHeater**. Namen wie BYD-…, Heater…, „Air Heater“, HC-…, BAC-…, CRONUS…, Hcalory…, boygu… werden erkannt.
- **Booyood** (z. B. **Nordkapp**, App „Booyood“) – ✅ **Nordkapp Air getestet** (2026-12-18): alle drei Protokollversionen – auch die neue **V2.1** („FE AA“,
  verschlüsselt mit der MAC der Heizung, Anmeldung mit der PIN) wird automatisch erkannt. Protokoll:
  [docs/protokolle/booyood_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/booyood_ble.md).
- Einrichten unter **Gas/Heizung → Heizung suchen** (Editor: Reiter Gas/Heizung), erscheint als „Dieselheizung“. App vorher schließen.
- Kachel: an/aus, Stufe bzw. Solltemperatur, Innenraumtemperatur; Fehler (E1…E10) rot.
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Stufe ±**, **Solltemperatur ±**. Auf dem Victron-Display in
  der Weboberfläche (Akku-Karte).
- Sicherheit: nur Ein/Aus, Stufe und Temperatur – keine Pumpen- oder Einstellwerte. Meldet die Heizung einen Fehler,
  ist nur noch Ausschalten möglich. Abstand zwischen Befehlen mind. 0,7 s.
- Passkey der App ist ab Werk 1234; wer ihn geändert hat, trägt ihn im Feld **PIN / Passwort** ein.
- **Hcalory TB3, HBU1S und andere mit dem „MVP2“-Protokoll** (Name „Heater####“) *(Beta, seit 0.2.28, ungetestet)*:
  werden genauso eingerichtet; im Feld **PIN** die PIN der Hcalory-App eintragen (ab Werk **0000**, leer = 0000).
  Ein/Aus, Temperatur- oder Stufenbetrieb, Soll 8–36 °C, Stufe 1–10, Spannung, Umgebungs- und Gehäusetemperatur.
- **Autoterm Air 2D/4D mit dem originalen Bluetooth-Adapter** *(Beta, seit 0.2.41, ungetestet)*: siehe
  [Autoterm](Heizung-Autoterm#bluetooth-adapter).
- Noch nicht: Hcalory MVP1 und Sunster (andere Protokolle).

---

← Zurück zu [Heizung](Heizung)
