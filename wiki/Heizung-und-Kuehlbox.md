# Heizung und Kühlbox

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

### 🧊 Kühlbox *(Beta, ungetestet)*

- Kompressor-Kühlboxen mit den Apps **Alpicool / Car Fridge Freezer** und **IceCube / Plug-in Festivals**, auch
  Bodega, Brass Monkey u. a. (Namen WT-…, A1-…, AK1/2/3-…), ein- und zweizonig.
- Einrichten unter dem eigenen Menüpunkt **Kühlbox → Kühlbox suchen** (am Panel und im Editor), erscheint als „Kühlbox“. Beim ersten Verbinden ggf. die
  **Settings-Taste an der Box** drücken. App vorher schließen – solange sie verbunden ist, ist die Box für andere stumm.
- Kachel: Innentemperatur groß, Soll darunter (zweite Zone daneben).
- **Bedienen:** Kachel lange drücken → **Ein/Aus**, **Soll ±** je Zone. Einstellungen werden immer aus dem zuletzt
  gelesenen Stand geschrieben, nichts geraten; Reset wird nie gesendet.

### 🔥 Truma-Heizung

- **CP Plus** per Kabel am LIN-Bus *(Beta)*: Anleitung Schritt für Schritt unter [Truma CP Plus am LIN-Bus](Truma-CP-Plus-LIN).
- **iNet X:** In den Einstellungen das Protokoll einschalten, **„iNet X koppeln“** tippen und dann am Bedienteil
  **„Gerät hinzufügen“** öffnen (3 Minuten Zeit). Das iNet X merkt sich höchstens vier Geräte.
- **Klassische iNet Box** (mit CP Plus) per Bluetooth *(Beta, an einer echten Box noch ungetestet)*: In den
  Einstellungen unter **Gas und Heizung** „Truma iNet Box“ einschalten, **„iNet Box koppeln“** tippen und dann die
  **Bluetooth-Taste an der iNet Box** drücken (3 Minuten Zeit). Hier ist es umgekehrt als beim iNet X: Das Panel
  gibt sich wie die Truma-App aus, und die Box verbindet sich zum Panel. Die Box hält **nur eine Verbindung** –
  Bluetooth an Handys, die mit der Box gekoppelt sind, vorher ausschalten. Steuerbar sind Solltemperatur (5–30 °C,
  ganze Grad), Gebläse Eco/High und Warmwasser (Aus, 40 °C, 60 °C, Boost); angezeigt werden Raum- und
  Wassertemperatur, die Spannung an der Box sowie Warnungen und Störungen. Die Energieart (Gas/Strom) und ob der
  Brenner gerade läuft, liefert die Box nicht.

### ♨️ Alde

- LIN-Leitung an die **gelbe RJ12-Buchse** (Pin 4, Masse Pin 2). In der Weboberfläche unter **Gas/Heizung → Heizung
  am LIN-Bus** „Alde Compact“ wählen, Modell, Schnittstelle und Pins eintragen *(Beta)*.
  Das Panel ist hier LIN-Master (1-kΩ-Widerstand nötig) – siehe [Kabelanschlüsse](Kabelanschluesse).
- Das Panel fragt den Kessel alle 500 ms ab und sendet nur bei Änderungen – Einstellungen am Alde-Bedienteil
  bleiben gültig.
- Compact 3020 HE: nach bisherigem Stand lässt sich nur lesen, nicht steuern – nicht unterstützt.

---
*Diese Seite wird aus der [README](https://github.com/cyclemat/simple-open-camper) erzeugt (`tools/make_wiki.py`) – Änderungen bitte dort.*
