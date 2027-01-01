# 🔋 Akkus (BMS)

**Einstellungen → Akkus (BMS)** am Panel · Reiter **Akkus & Energie** im Editor. Power Stations haben einen eigenen Menüpunkt:
[Power Stations](Power-Stations). Victron-Geräte und Cerbo GX: [Victron](Victron), Votronic: [Votronic](Votronic).

## Bedienung

- **Suchen:** Am Panel **Einstellungen → Akkus (BMS)** → „Suchen“. Im Editor gibt es dafür den Reiter
  **[Bluetooth-Suche](Bluetooth-Suche)** (seit 0.2.33): eine Suche für Akkus, Batteriewächter, Laderegler, Power Stations, Sensoren,
  Kühlboxen, Heizungen und Victron, nach Art gruppiert. Gefundene Geräte antippen bzw. „Hinzufügen“. Der Reiter
  **Akkus & Energie** zeigt die eingerichteten Geräte, unterteilt in Akkus, Batteriewächter und Laden; „Geräte suchen“
  springt von dort in die Bluetooth-Suche.
- **App des Herstellers vorher schließen** – die meisten Akkus sprechen nur mit einem Gerät. Ausnahme: Akkus, die ihre
  Werte nur aussenden (Liontron mit EKOcast, Victron Smart Lithium) – da hört das Panel nur mit.
- **PIN / Passwort:** Verlangt der Akku eine Kopplungs-PIN oder hat er in seiner App ein Passwort, dieses im Feld
  „PIN / Passwort“ eintragen. Das Panel zeigt an, wenn der Akku danach fragt.
- **Nicht erkannt?** In der **Bluetooth-Suche** steht er unter „Nicht erkannte Bluetooth-Geräte in der Nähe“ – dort den
  passenden Typ von Hand wählen. Viele Akkus anderer Marken haben innen ein JBD-, Daly- oder JK-BMS. Klappt es nicht: ein
  [Issue](https://github.com/cyclemat/simple-open-camper/issues) mit Name des Akkus und Debug-Log.
- **Kachel:** Akku-Kachel aufs Panel ziehen. **Lange drücken** öffnet ein Fenster mit allen Werten, die der Akku
  liefert (Spannung, Strom, Leistung, Restzeit, Temperatur, Zyklen, Gesundheit, Kapazität, Alarme) und allen Zellen als
  Kästchen – die höchste orange, die niedrigste blau umrandet, dazu die Differenz (Δ).
- **Nur lesen** – am Akku wird nichts geschaltet oder eingestellt.
- **PIN ändern und Entfernen** gibt es nur in den Einstellungen, nicht im Fenster der Kachel.
- **Fehlersuche:** In der Weboberfläche im Reiter Bluetooth-Suche „Protokoll (für die Fehlersuche)“ und das Debug-Log
  ([Fehlersuche](Fehlersuche)).

## Unterstützte Geräte

| Gerät | Anbindung | Zellen | Stand |
|---|---|---|---|
| [ANT](Akku-ANT) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [Berger](Akku-Berger) (Apps „Berger“ und „Berger LFP“) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [Büttner / Dometic (TEMPRA)](Akku-Buettner) | Bluetooth (Token) · **oder N-BUS-Kabel (ohne Token)** | ✓ | Beta, an keinem Gerät getestet |
| [CS-BATTERIES](Akku-CS-BATTERIES) | Bluetooth, Verbindung mit Anmeldung | ✓ | Beta, an keinem Akku getestet |
| [CTEK Battery Sense](Akku-CTEK) (Batteriewächter) | Bluetooth, Verbindung mit Freischaltung (Aufkleber-Code) | – | Beta, an keinem Gerät getestet |
| [Daly / Bulltron](Akku-Daly-Bulltron) | Bluetooth, Verbindung · auch RS485 | ✓ | Teststand offen – Rückmeldungen willkommen |
| [Eco-Worthy](Akku-Eco-Worthy) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [ECTIVE / Olys / Antarion Solar](Akku-ECTIVE) | Bluetooth, Verbindung | PV, Akku, Last | Beta, ungetestet |
| [intAct Battery-Guard](Akku-Intact) | Bluetooth, Verbindung | Spannung | Beta, ungetestet |
| [Bluetooth-Akku (nur Ladestand)](Akku-Ladestand), z. B. LiFORCE | Bluetooth, Verbindung | Ladestand | Beta, im Panel ungetestet |
| [Enerdrive / TBS Dashboard](Akku-Enerdrive) | Bluetooth, Verbindung | Omnicharge Solar als „Renogy Laderegler" | ePRO & Co. Beta, ungetestet (Weg B QuickLink) |
| [KA Solar (KickAss MPPT)](Akku-KA-Solar) (Laderegler) | Bluetooth, Verbindung | PV, Akku, Last · Last schaltbar | Beta, an keinem Regler getestet |
| [JBD / Xiaoxiang](Akku-JBD) | Bluetooth, Verbindung · auch RS485 | ✓ | von Nutzer getestet (Supervolt Polar) |
| [JK-BMS](Akku-JK) | Bluetooth, Verbindung · auch RS485 | ✓ | Teststand offen – Rückmeldungen willkommen |
| [LiTime / Redodo / PowerQueen](Akku-LiTime) | Bluetooth, Verbindung | – | von Nutzer getestet (Redodo, LiTime) |
| [Liontron](Akku-Liontron) | Bluetooth, nur mithören (EKOcast) · ältere: JBD | ✓ | Beta, an keinem Akku getestet |
| [Offgridtec](Akku-Offgridtec) (App „Offgridtec Akku Viewer“, Topband) | Bluetooth, Verbindung, nur zuhören | ✓ | Beta, an keinem Akku getestet |
| [Power Quarry / Shentec](Akku-Power-Quarry) | Bluetooth, Verbindung ohne Kopplung | ✓ | getestet am VB037 (2026-11-13) und an einem CREABEST-Akku (Nutzer), andere Modelle Beta |
| [PowerBoozt / Wattstunde Nova](Akku-PowerBoozt) („BT-Battery“) | Bluetooth, Verbindung | ✓ | PowerBoozt getestet (200 Ah), Nova Beta |
| [Renogy](Akku-Renogy) | Bluetooth, Verbindung | ✓ | DC-DC-Lader (MPPT), Smart Shunt, LiFePO4-Akkus getestet; Rest Beta |
| [SmartBat](Akku-SmartBat) (App „LiFePO4 Power“) | Bluetooth, Verbindung | ✓ (Typ B) | von Nutzer getestet |
| [Super B](Akku-Super-B) | Bluetooth, Verbindung mit Kopplung | – | Beta, an keinem Akku getestet |
| [Vatrer](Akku-Vatrer) | Bluetooth, Verbindung | ✓ | Beta, an keinem Akku getestet |
| [WattCycle](Akku-WattCycle) (App „WattCycle“, „WT…“) | Bluetooth, Verbindung | ✓ | von Nutzer getestet (314 Ah) |
| [Wattstunde](Akku-Wattstunde) (App „WATTSTUNDE“, Topband) | Bluetooth, Verbindung, nur zuhören | ✓ | Beta, an keinem Akku getestet |
| [Akku am CAN-Bus](Akku-CAN-Bus) | CAN-Kabel, alle Hersteller | – | Beta, an keinem Akku getestet |
| [Akku am RS485-Kabel](Akku-RS485) | RS485-Kabel: JBD, Daly, JK | ✓ | Beta, an keinem Akku getestet |
| [Victron Smart Lithium](Victron-Bluetooth) | Bluetooth, nur mithören (Instant Readout) | – | über die Victron-Seite |

Alle Bluetooth-Akkus lesen sich am Panel und an einem [Satelliten](Satelliten) (C3/C6/S3) gleich.
