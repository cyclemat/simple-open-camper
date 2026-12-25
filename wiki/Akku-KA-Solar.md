# ☀️ KA Solar (KickAss MPPT)

**Einstellungen → [Akkus (BMS)](Akkus)**

| | |
|---|---|
| **Hersteller** | KickAss Products (Australien), Marke **KickAss** |
| **Geräte** | MPPT-Solarladeregler mit der App **„KA Solar“**, z. B. KickAss MPPT 20 A und 40 A, 20-A-In-Line-Regler (12/24 V) |
| **Geräteart** | Solarladeregler (MPPT) |
| **Typ im Panel** | **„KA Solar / KickAss MPPT (ungetestet)“** – Gruppe „Laden – Laderegler, Ladebooster, Wechselrichter“ |
| **Anbindung** | Bluetooth, Verbindung · von Hand zuordnen (kein fester Name) |
| **Kann** | Werte lesen · Lastausgang ein/aus (mit Rückfrage) |
| **Status** | ***Beta*** – eingebaut ab 0.2.62, **an keinem echten Regler getestet**. PV-Leistung aus einem vermuteten Register (sonst Ladeleistung), PV-Strom noch nicht angezeigt. |

> **Beta:** Das Protokoll ist aus der KA-Solar-App herausgearbeitet, aber wir konnten es noch **an keinem echten
> Regler** prüfen. Rückmeldungen (siehe unten) helfen uns sehr.

## Einrichten

1. Firmware **ab 0.2.62**.
2. **KA-Solar-App am Handy schließen** (oder Bluetooth am Handy aus). Der Regler spricht nur mit einem Gerät.
3. Im Editor **Akkus (BMS) → Suchen** (oder **Bluetooth-Suche → Suchen**).
4. Der Regler steht **nicht** bei den erkannten Geräten, sondern unten bei
   **„Andere Bluetooth-Geräte in der Nähe – Akku nicht erkannt? Hier von Hand zuordnen“**
   (in der Bluetooth-Suche: „Nicht erkannte Bluetooth-Geräte in der Nähe“). Den Regler auswählen – meist das Gerät mit
   Dienst `ffe0` und dem stärksten Signal, wenn du daneben stehst. Den Namen zeigt auch die KA-Solar-App.
5. Als Typ **„KA Solar / KickAss MPPT (ungetestet)“** wählen (Gruppe „Laden – Laderegler …“) und **Hinzufügen**.
6. Nach etwa einer halben Minute erscheint der Regler mit seinen Werten. Beim ersten Verbinden liest das Panel den
   Modellnamen und die Firmware aus dem Regler.

Kein Passwort und keine Kopplung nötig. Zuordnen geht nur in der Weboberfläche, nicht am Panel selbst.
Im Mini-Display gibt es den Typ nicht.

### Warum nicht automatisch?

Der Regler hat **keinen festen Namen** (er ist frei umbenennbar) und keine Hersteller-Kennung. Dienst `FFE0`/`FFE1`
nutzen auch JK-, ANT- und manche JBD-Akkus und Dieselheizungen – am Funksignal allein ist ein KA-Solar-Regler nicht
sicher zu erkennen.

## Angezeigte Werte

- **Batterie:** Ladezustand, Spannung, Ladestrom, Batterietemperatur (mit Fühler).
- **Solar:** PV-Spannung und Leistung.
- **Last:** Strom, Leistung, an/aus.
- **Ladephase:** aus, MPPT/Bulk, Boost (Absorption), Float, Ausgleich.
- **Ertrag heute**, in der Unterzeile Reglertemperatur und Ertrag gesamt.
- **Fehler** im Klartext, z. B. „Batterie tiefentladen“, „PV Überspannung“, „Last Kurzschluss“, „Regler zu heiß“.

Die PV-Leistung kommt aus einem Register, das die App selbst nicht liest (vermutlich PV-Leistung). Ist der Wert
unplausibel, nimmt das Panel die Ladeleistung – die stimmt sicher. Den PV-Strom zeigen wir noch nicht an.

## Lastausgang schalten

Hat dein Regler einen **Lastausgang** (DC-Last), kannst du ihn am Panel ein- und ausschalten – genau wie in der App:

- Am Panel die Kachel des Reglers antippen → in der Detailansicht **„Lastausgang“ → Ein / Aus**.
- Das Panel fragt vorher nach („Lastausgang des Ladereglers einschalten?“). Der Regler übernimmt den Zustand bei der
  nächsten Verbindung (wenige Sekunden) und meldet ihn zurück.
- Die Schutzfunktionen des Reglers (Tiefentladeschutz, Kurzschluss, Überlast) bleiben aktiv.

Ladespannungen, Akkutyp, Werksreset und Ausgleichsladung stellt das Panel **bewusst nicht** ein – das bleibt in der App.

## Wenn keine Werte kommen

- Ist die KA-Solar-App am Handy wirklich zu?
- Richtiges Gerät gewählt? Ein anderes `ffe0`-Gerät antwortet nicht auf die Abfrage.
- [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), ein paar Minuten warten, das Log herunterladen und
  im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Panel schreibt dann die Rohdaten mit (Zeile
  „KA Solar 0x0101 x19 = …“) – damit können wir auch die vermuteten PV-Werte prüfen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung.*

- Modbus-RTU an Adresse 1 über eine BLE-UART-Brücke: Dienst `FFE0`, Schreiben und Notify `FFE1`.
- Live-Daten ab Register `0x0101`, Tageswerte ab `0x0400`, Lastausgang `0x0120`.
- Einzelheiten:
  [docs/protokolle/ka_solar.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ka_solar.md).

## Quellen

- Protokollwissen aus der Hersteller-App „KA Solar“ (nicht frei lizenziert), eigene Umsetzung.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
