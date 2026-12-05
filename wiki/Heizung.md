# Heizung (Truma, Alde, Dieselheizung)

### 🔥 Dieselheizung *(Beta, ungetestet)*

- China-Dieselheizungen mit Bluetooth: **Vevor/Hcalory** mit der App „AirHeaterBLE“ (auch verschlüsselte Variante) und
  **HeaterCC/AirHeater**. Namen wie BYD-…, Heater…, „Air Heater“, HC-…, BAC-…, CRONUS…, Hcalory…, boygu… werden erkannt.
- **Booyood** (z. B. **Nordkapp**, App „Booyood“): alle drei Protokollversionen – auch die neue **V2.1** („FE AA“,
  verschlüsselt mit der MAC der Heizung, Anmeldung mit der PIN) wird automatisch erkannt. Protokoll:
  [docs/protokolle/booyood_ble.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/booyood_ble.md).
- Einrichten unter **Gas/Heizung → Heizung suchen** (Editor: Reiter Gas/Heizung), erscheint als „Dieselheizung“. App vorher schließen.
- Kachel: an/aus, Stufe bzw. Solltemperatur, Innenraumtemperatur; Fehler (E1…E10) rot.
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Stufe ±**, **Solltemperatur ±**. Auf dem Victron-Display in
  der Weboberfläche (Akku-Karte).
- Sicherheit: nur Ein/Aus, Stufe und Temperatur – keine Pumpen- oder Einstellwerte. Meldet die Heizung einen Fehler,
  ist nur noch Ausschalten möglich. Abstand zwischen Befehlen mind. 0,7 s.
- Passkey der App ist ab Werk 1234; wer ihn geändert hat, trägt ihn im Feld **PIN / Passwort** ein.
- Noch nicht: Hcalory MVP1/MVP2 und Sunster (andere Protokolle).

### 🔥 Truma-Heizung

- **CP Plus** per Kabel am LIN-Bus *(Beta)*: Anleitung Schritt für Schritt unter [Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN).
- **iNet X:** In den Einstellungen das Protokoll einschalten, **„iNet X koppeln“** tippen und dann am Bedienteil
  **„Gerät hinzufügen“** öffnen (3 Minuten Zeit). Das iNet X merkt sich höchstens vier Geräte.
- **Klassische iNet Box** (mit CP Plus) per Bluetooth *(Beta)*: Anleitung unter [Truma iNet Box per Bluetooth](Truma-iNet-Box).
- **Störungen im Klartext** *(Beta)*: Meldet die Truma eine Störung mit Nummer, erklärt **„Was bedeutet das?“** sie –
  Bedeutung, was man selbst prüfen kann, und Hinweise für die Werkstatt. Die Texte liegen auf der SD-Karte; die
  vollständige Datei erzeugt das Werkzeug `tools/truma_fehlertexte.py` aus der Truma Diagnostic Suite:
  [Truma-Fehler im Klartext](Truma-Fehlertexte).

### ♨️ Alde

- LIN-Leitung an die **gelbe RJ12-Buchse** (Pin 4, Masse Pin 2). In der Weboberfläche unter **Gas/Heizung → Heizung
  am LIN-Bus** „Alde Compact“ wählen, Modell, Schnittstelle und Pins eintragen *(Beta)*.
  Das Panel ist hier LIN-Master (1-kΩ-Widerstand nötig) – siehe [Kabelanschlüsse](Kabelanschluesse).
- Das Panel fragt den Kessel alle 500 ms ab und sendet nur bei Änderungen – Einstellungen am Alde-Bedienteil
  bleiben gültig.
- Compact 3020 HE: nach bisherigem Stand lässt sich nur lesen, nicht steuern – nicht unterstützt.
