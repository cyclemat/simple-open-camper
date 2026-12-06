# 🔋 Akkus (BMS)

**Einstellungen → Akkus (BMS)** am Panel · Reiter **Akkus** im Editor. Power Stations haben einen eigenen Menüpunkt:
[Power Stations](Power-Stations). Victron-Geräte und Cerbo GX: [Victron](Victron), Votronic: [Votronic](Votronic).

## Bedienung

- **Suchen:** Am Panel **Einstellungen → Akkus (BMS)** → „Suchen“, im Editor Reiter **Akkus** → „Suchen“. Gefundene
  Akkus antippen bzw. „Hinzufügen“.
- **App des Herstellers vorher schließen** – die meisten Akkus sprechen nur mit einem Gerät. Ausnahme: Akkus, die ihre
  Werte nur aussenden (Liontron mit EKOcast, Victron Smart Lithium) – da hört das Panel nur mit.
- **PIN / Passwort:** Verlangt der Akku eine Kopplungs-PIN oder hat er in seiner App ein Passwort, dieses im Feld
  „PIN / Passwort“ eintragen. Das Panel zeigt an, wenn der Akku danach fragt.
- **Nicht erkannt?** Bei der Suche im Editor steht er unter „Andere Bluetooth-Geräte in der Nähe“ – dort den passenden
  Typ von Hand wählen. Viele Akkus anderer Marken haben innen ein JBD-, Daly- oder JK-BMS. Klappt es nicht: ein
  [Issue](https://github.com/cyclemat/simple-open-camper/issues) mit Name des Akkus und Debug-Log.
- **Kachel:** Akku-Kachel aufs Panel ziehen. **Lange drücken** öffnet ein Fenster mit allen Werten, die der Akku
  liefert (Spannung, Strom, Leistung, Restzeit, Temperatur, Zyklen, Gesundheit, Kapazität, Alarme) und allen Zellen als
  Kästchen – die höchste orange, die niedrigste blau umrandet, dazu die Differenz (Δ).
- **Nur lesen** – am Akku wird nichts geschaltet oder eingestellt.
- **PIN ändern und Entfernen** gibt es nur in den Einstellungen, nicht im Fenster der Kachel.
- **Fehlersuche:** In der Weboberfläche unter Akkus „Protokoll (für die Fehlersuche)“ und das Debug-Log
  ([Fehlersuche](Fehlersuche)).

## Unterstützte Geräte

| Gerät | Anbindung | Zellen | Stand |
|---|---|---|---|
| [ANT](Akku-ANT) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [Berger](Akku-Berger) (Apps „Berger“ und „Berger LFP“) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [CS-BATTERIES](Akku-CS-BATTERIES) | Bluetooth, Verbindung mit Anmeldung | ✓ | Beta, an keinem Akku getestet |
| [Daly / Bulltron](Akku-Daly-Bulltron) | Bluetooth, Verbindung · auch RS485 | ✓ | Teststand offen – Rückmeldungen willkommen |
| [Eco-Worthy](Akku-Eco-Worthy) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [JBD / Xiaoxiang](Akku-JBD) | Bluetooth, Verbindung · auch RS485 | ✓ | Teststand offen – Rückmeldungen willkommen |
| [JK-BMS](Akku-JK) | Bluetooth, Verbindung · auch RS485 | ✓ | Teststand offen – Rückmeldungen willkommen |
| [LiTime / Redodo / PowerQueen](Akku-LiTime) | Bluetooth, Verbindung | – | Beta, an keinem Akku getestet |
| [Liontron](Akku-Liontron) | Bluetooth, nur mithören (EKOcast) · ältere: JBD | ✓ | Beta, an keinem Akku getestet |
| [Power Quarry / Shentec](Akku-Power-Quarry) | Bluetooth, Verbindung ohne Kopplung | ✓ | getestet am VB037 (2026-11-13), andere Modelle Beta |
| [Renogy](Akku-Renogy) | Bluetooth, Verbindung | ✓ | Beta, an keinem Gerät getestet |
| [Super B](Akku-Super-B) | Bluetooth, Verbindung mit Kopplung | – | Beta, an keinem Akku getestet |
| [Vatrer](Akku-Vatrer) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [Akku am CAN-Bus](Akku-CAN-Bus) | CAN-Kabel, alle Hersteller | – | Beta, an keinem Akku getestet |
| [Akku am RS485-Kabel](Akku-RS485) | RS485-Kabel: JBD, Daly, JK | ✓ | Beta, an keinem Akku getestet |
| [Victron Smart Lithium](Victron-Bluetooth) | Bluetooth, nur mithören (Instant Readout) | – | über die Victron-Seite |

Alle Bluetooth-Akkus lesen sich am Panel und an einem [Satelliten](Satelliten) (C3/C6/S3) gleich.
