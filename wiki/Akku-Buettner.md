# 🔋 Büttner / Dometic Energietechnik (TEMPRA)

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: **Bluetooth** *oder*
**N-BUS-Kabel** · nur lesen

Das Panel liest Werte von Büttner-/Dometic-Energietechnik aus: Lithium-Akku **TEMPRA**, Solar-Laderegler („Sun
Control“), Ladebooster MT-LB, Netzlader und Wechselrichter hängen am **N-BUS**. Es gibt **zwei Wege** zu denselben
Werten – such dir den aus, der zu deinem Aufbau passt. Beide sind **ab Werk aus** und lesen nur (es wird nichts
geschaltet).

| Weg | Was du brauchst | Token nötig? |
|---|---|---|
| **Bluetooth** | nichts zusätzlich – das Büttner-Funk-Gateway muss vorhanden sein | **ja** (einmal aus der App mitschneiden) |
| **N-BUS-Kabel** | ein kleiner **LIN-Transceiver** am Buskabel | **nein** |

> **Welchen Weg?** Hast du das Büttner-Bluetooth-Gateway, ist der Bluetooth-Weg am schnellsten eingerichtet – du
> brauchst aber einmal das Zugriffs-Token. Willst du **ohne Token** und ohne Funk mitlesen (oder hast kein Gateway),
> nimm den **Kabel-Weg**: ein LIN-Transceiver kostet wenig und das Panel hört nur mit.

---

## Weg 1: über Bluetooth

### Erkennung

- Das Büttner-Gateway nutzt das Bluetooth-Profil **Telit Terminal I/O** (beworbener Dienst `FEFB`). Das Panel erkennt
  es in der **[Bluetooth-Suche](Bluetooth-Suche)** von selbst.
- Nicht dabei? Dann steht es unter „Nicht erkannte Bluetooth-Geräte in der Nähe“ – von Hand als „Büttner / Dometic“
  hinzufügen.

### Token eintragen

Die Anmeldung am Gateway braucht ein **Zugriffs-Token** (15 Zeichen), das die Original-App zufällig erzeugt und im
Gerät speichert. So kommst du einmalig daran:

1. Am Android-Handy die **Bluetooth-HCI-Snoop-Aufzeichnung** einschalten (Entwickleroptionen) und die Original-App
   einmal mit dem Gerät verbinden.
2. Den Mitschnitt in **Wireshark** öffnen und nach dem Text `APP+AEN=` suchen – dahinter stehen die 15 Zeichen.
3. Diese Zeichen beim Gerät ins Feld **„PIN“** eintragen (Panel oder Weboberfläche).

Danach hält das Panel die Verbindung und liest die Werte laufend mit.

---

## Weg 2: über das N-BUS-Kabel (ohne Token)

Der **N-BUS** ist ein LIN-Bus (19200 Baud). Über einen kleinen **LIN-Transceiver** hängt das Panel **nur mit dem
Empfang** am Buskabel und hört mit wie ein zweites, stilles Anzeigegerät – es sendet nie und braucht kein Token.

### Was du brauchst

- Einen **LIN-Transceiver**: **TJA1027** (empfohlen – `VIO` an 3,3 V liefert einen pegelrichtigen RX-Pegel) oder
  TJA1021. Als fertiges Breakout gibt es beide günstig (TJA1021-Modul z. B. [bei Amazon](https://link.amazon/B0iOdFabL)).
- Drei Adern vom N-BUS: **Daten (LIN)**, **Masse (GND)** und **+12 V** (versorgt den Transceiver).

### Verdrahtung

| LIN-Transceiver | wohin |
|---|---|
| `LIN` | an die N-BUS-Datenader |
| `GND` | gemeinsame Masse mit N-BUS **und** Panel |
| `VS` / `+12V` | +12 V vom N-BUS |
| `VIO` (TJA1027) | an **3,3 V** des Panels |
| `EN` / `STB` | auf aktiv (High) |
| `RXD` | an den **RX-Pin**, den du im Editor einstellst |
| `TXD` | **frei lassen** (das Panel sendet nicht) |

**N-BUS-Stecker (RJ12, 6-polig):** Pin 3 = LIN-Datenader, Pin 2 = GND, Pin 1/5 = +12 V. Das ist herstellertypisch –
**vor dem Anklemmen mit dem Messgerät prüfen** (GND und +12 V nicht vertauschen).

### Einrichten

1. Editor → **Sensoren** → **„Büttner / Dometic am N-BUS-Kabel“** einschalten.
2. **Schnittstelle** (eine freie UART oder ein SC16IS752-Kanal) und **RX-Pin** (der an `RXD` des Transceivers geht)
   eintragen, speichern.
3. Kommen Rahmen an, zeigt die Karte „Empfängt“ und den Zähler der empfangenen Rahmen. Der Akku taucht dann in der
   **[Bluetooth-Suche](Bluetooth-Suche)** unter **„Akkus am Kabel“** auf – dort wie jeden anderen Akku hinzufügen.
4. Fehlersuche: serieller Befehl **`nbus`** zeigt Zustand, Schnittstelle, RX-Pin, empfangene/verworfene Rahmen und das
   zuletzt gesehene Gerät (NAD).

> **Mehrere Akkus** am selben Bus werden derzeit noch nicht einzeln getrennt – es wird der erste TEMPRA-Akku
> ausgewertet. Für mehrere Packs bitte im Discord/Issue melden.

---

## Angezeigte Werte (beide Wege)

- Ladezustand, Spannung, Strom, Leistung, Temperatur, Zellspannungen 1–4, Gesundheit, Nennkapazität, Restlaufzeit,
  Zustand (Ein / Standby / Aus, Ladebooster aktiv, Heizung ein) und Fehler des **TEMPRA-Akkus**.
- Kachel aufs Panel ziehen; **lange drücken** öffnet das Fenster mit allen Werten. Am Panel und an einem
  [Satelliten](Satelliten) gleich.
- Werte von DC-DC-Ladern, Netzladern und Wechselrichtern sind noch nicht ausgewertet.

## Bewusst nicht eingebaut (Sicherheit)

Das Netz abschalten, den Akku trennen, Ladeprofile, Kapazität, Batterietyp oder Spannungs-/Stromgrenzen ändern und
alle Firmware-Befehle sind **nicht** Teil der Firmware – egal über welchen Weg. Sie umgehen Schutzfunktionen des
Geräts.

## Protokoll

*Technik für Entwickler und Neugierige – eigene Umsetzung, kein fremder Code übernommen.*

- Bluetooth: Telit Terminal I/O (Dienst `FEFB`), ASCII-Lesebefehle, Werte als 8-Byte-Rahmen `#` + Familie/Typ.
- Kabel: LIN 19200, Diagnose-Antwort PID `0x7D`, Nutzlast `NAD, 0x06, 0xF4, reg, d0..d3` – **dieselben Datentyp-Codes**
  wie per Bluetooth.
- Alles im Detail: [`docs/protokolle/buettner_nbus.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/buettner_nbus.md)

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (`dometic_bms`, Apache-2.0, nur Protokollwissen / protocol knowledge only)
- [Wannesgarrevoet/nbus-esp32](https://github.com/Wannesgarrevoet/nbus-esp32) (MIT, N-BUS per Kabel / N-BUS over cable)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
