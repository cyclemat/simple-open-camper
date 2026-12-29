# 🚐 Swift / Sterling Wohnwagen (Sargent-CAN)

**Einstellungen → RS485 / CAN → CAN-Bus** · Stand: *Beta – von einem Nutzer am Sargent EC480 getestet (am Satelliten): Werte lesen läuft, Lichter schalten noch ungetestet* · Anbindung: CAN-Bus
(125 kbit/s) · seit 0.2.53

Neuere **Swift**- und **Sterling**-Wohnwagen verbinden Bedienteil, Sargent-Netzteil (z. B. EC480, EC6xx), Alde-Heizung und
Solarregler über einen CAN-Bus. Das Panel liest dort mit und zeigt die Werte in der Geräteliste unter **„Swift“** –
und auf Wunsch alles zusammen als ganze Seite.

## Was geht

| Wert in der Geräteliste („Swift“) | Kachel |
|---|---|
| Fahrzeugbatterie, Aufbaubatterie (Spannung), Strom der Aufbaubatterie | Wert |
| Solarstrom, Solarmodul-Spannung, Strom am Landstrom | Wert |
| Innen- und Außentemperatur, Luftfeuchte innen | Wert |
| Heizung: Sollwert, elektrische Stufe (kW), Gas an, Warmwasser, Störungen | Wert / An-Aus – **nur Anzeige** |
| Pumpe, Landstrom, Motor läuft, Solar lädt | An-Aus |
| Warnungen: Frost, Fahrzeug-/Aufbaubatterie, Landstrom, Überstrom 230 V | An-Aus (für Regeln und Meldungen) |
| Innenlicht, Vorzeltlicht, Eingangslicht | Schalter – schalten nur, wenn erlaubt |
| Schlafraum- und Wohnraum-Licht (Dimmer) | Schalter mit Helligkeit – nur, wenn erlaubt |

## Ganze Seite

Im Webeditor eine Seite auf **„Ganze Seite: E-Block“** stellen: oben groß die fünf Lichter, darunter Batterien,
Ströme, Temperaturen und die Heizung. Warnungen und Störungen erscheinen dort nur, solange sie anstehen. Sind es
viele Werte, rollt die Seite senkrecht.

## Anschluss

- Am Panel einen CAN-Anschluss (eingebaut, z. B. Waveshare 4.3B) oder einen CAN-Transceiver (z. B. **SN65HVD230**,
  3,3 V) verwenden und **parallel** an CAN-H und CAN-L des Wohnwagens anschließen – den Bus nicht auftrennen.
- Der Bus ist schon abgeschlossen: **keinen** 120-Ω-Widerstand zuschalten (Brücke am Transceiver-Modul entfernen).
- Masse verbinden; das Panel über eine abgesicherte Leitung aus dem Bordnetz versorgen.

### Aderfarben am Sargent-E-Block

Belegung des 6-poligen Steckers „Control panel“ am Netzteil laut Sargent-Händlerunterlage (EC500 mit Bedienteil
EC480/EC300) – *von uns an keinem Fahrzeug nachgemessen, andere Baureihen können abweichen*:

| Pin | Ader | Farbe | An das Panel bzw. den Transceiver |
|---|---|---|---|
| 1 | Plus (+12 V) | Rot (R) | nicht an den Transceiver (3,3 V!) – nur als Versorgung über Sicherung und Spannungswandler |
| 2 | Plus (+12 V) | **Weiß (W)** | wie Pin 1 – **Weiß ist hier Plus, nicht Masse!** |
| 3 | Data H (CAN High) | Grün (G) | CAN-H |
| 4 | Data L (CAN Low) | Gelb (Y) | CAN-L |
| 5 | Minus / Masse | Blau (U) | GND |
| 6 | Minus / Masse | Schwarz (B) | GND |

> **Berichtigt am 28.12.2026:** Hier stand vorher „Minus / Masse = Weiß“. Das war falsch – Weiß führt laut
> Sargent-Unterlage +12 V. Wer danach angeschlossen hat, bitte nachmessen.

**Vor dem Anklemmen nachmessen.** Ausbauer (z. B. Auto-Trail, Swift) setzen manchmal eigene Zwischenkabel oder
RJ45-/Molex-Adapter ein – dann können die Farben abweichen:

- **Verdrilltes Paar:** Grün und Gelb sind im Datenkabel meist miteinander verdrillt.
- **Ruhespannung** bei eingeschalteter Anlage, gemessen gegen Masse (Blau/Schwarz bzw. Fahrzeugmasse):
  CAN High (Grün) etwa **2,5 – 3,5 V**, CAN Low (Gelb) etwa **1,5 – 2,5 V**.
- Liegen auf einer der beiden Adern 12 V oder 0 V, ist es nicht die Datenleitung – nicht anschließen.

## Einrichten

1. **CAN einschalten**, TX-/RX-Pin eintragen.
2. **„Werte des Wohnwagens mitlesen“** einschalten – die Bitrate stellt sich auf 125 kbit/s; RV-C und NMEA 2000 gehen
   dabei aus (je Bus nur ein Protokoll).
3. Unter dem Schalter steht, wie viele der acht Nachrichtenarten gerade ankommen.

## Am Satelliten (ab 0.2.59)

Jeder Satellit mit CAN (ESP32, C3, C6) kann den Swift/Sterling-Bus ebenso lesen und gibt die Werte als eigene
Punkte ans Panel weiter – dort wie jeder Satelliten-Punkt für Kacheln, Regeln und die Alarmanlage. Einrichten in der
Weboberfläche des Satelliten, Karte **„Swift/Sterling-CAN“**: RX/TX des Transceivers eintragen, einschalten,
speichern. **„Lichter schalten und dimmen erlauben“** (ab Werk aus) gibt das Schalten frei; dann sendet der Satellit.
Der CAN-Bus des Satelliten gehört dann Swift/Sterling – Fahrzeug-CAN geht dabei aus.

## Lichter schalten

Ab Werk liest das Panel **nur mit** und sendet nichts. Erst mit **„Lichter schalten und dimmen (Panel sendet)“**
sendet es Lichtbefehle. Zwei Dinge dazu:

- Die Lichtbefehle des Busses **schalten um**. Das Panel sendet nur, wenn es den Ist-Zustand kennt.
- Jeder Lichtbefehl trägt auch den Heizungs-Sollwert und die Warmwasser-Stufe mit. Das Panel setzt die zuletzt
  gemeldeten Werte ein und sendet nicht, solange es diese nicht kennt. Getestet ist das an keinem Wohnwagen – nach
  dem ersten Schalten bitte am Bedienteil prüfen, ob die Heizung unverändert steht.

Die **Heizung** lässt sich in dieser Fassung nicht stellen.

### Ältere Anlage EC480 (ab 0.2.64, Beta)

Das **Sargent EC480** spricht anders als die EC6xx-Anlagen: Es meldet weder Dimmer (`033`) noch Heizung (`05B`), und
sein Bedienteil schaltet auf der Kennung `00A`. S.O.C. erkennt das nach etwa 5 Sekunden Mitlesen von selbst und
sendet dann wie das Original-Bedienteil auf `00A`. Am EC480 schaltbar: **Innenlicht**, **Vorzeltlicht**, die
**Batterie-Wahl** (Schalter „Fahrzeugbatterie gewählt“: an = Fahrzeugbatterie, aus = Aufbaubatterie – wie die Taste am
Bedienteil; springt nach knapp einer Minute von selbst zurück) und ab 0.2.66 auch **Tankheizung**, **Wasserpumpe** und
**Versorgung** (aus nur nach Rückfrage). Dimmer gibt es dort nicht. Neu ab 0.2.66: **Batteriestrom**, ab 0.2.70
*(Beta)* auch **Fahrzeug- und Aufbaubatterie-Spannung** und der Strom mit Vorzeichen (laden/entladen). Die
Außentemperatur rechnet S.O.C. noch nicht um (es fehlt ein zweiter Vergleichswert); die Innentemperatur misst das
EC480-Bedienteil selbst, sie kommt nicht über den Bus.

## Fehlersuche

- Nichts kommt an: CAN-H/CAN-L vertauscht, Bitrate (125 kbit/s), Pins. Serieller Befehl `can` zeigt den Bus.
- Serieller Befehl **`swift`** zeigt die letzten Rohdaten je Nachricht – bitte bei Rückmeldungen mitschicken. Am
  Satelliten stehen sie in der Karte unter **„Rohdaten vom Bus“** (ab 0.2.60). Ab 0.2.60 zeigt `swift` auch den
  letzten Schaltversuch (gesendet oder warum nicht) und die Zähler des CAN-Busses.
- **Mitschnitt über USB** (Panel und Satellit, ab 0.2.60): Gerät per USB an den PC, serielle Konsole mit 115200 Baud
  öffnen (z. B. Arduino Serial Monitor, PuTTY) und **`swift mit`** eingeben. 60 Sekunden lang erscheint jede Nachricht
  auf dem Bus – Befehle (`00B`, am EC480 `00A`) jedes Mal, alles andere nur bei Änderung. `swift mit alle 120` zeigt jede Nachricht
  120 Sekunden lang, `swift stop` beendet vorher. Am Ende steht eine Liste aller Kennungen auf dem Bus.
  So findet man heraus, was das Bedienteil beim Schalten wirklich sendet: Mitschnitt starten, am Bedienteil das
  Innenlicht ein- und ausschalten, Ausgabe kopieren und mitschicken. **`swift schalte 1`** (1 Innenlicht, 2 Vorzelt,
  3 Eingang, 4/5 Dimmer, am EC480 6 Batterie-Wahl, 7 Tankheizung, 8 Pumpe, 9 Versorgung) schaltet von der Konsole aus
  und zeigt sofort, ob gesendet wurde. **`swift sendetest`** *(ab 0.2.68, Beta, ungetestet)* prüft den Sendeweg am
  Tisch: Satellit bzw. Panel vom Fahrzeug-Bus abziehen, 120 Ω zwischen CANH und CANL klemmen, Befehl eingeben. „Bus
  bleibt an“ = der Sendeweg ist in Ordnung, „Bus aus“ = das Sendesignal kommt nicht am CAN-Baustein an (TX-Pin,
  Lötstelle, Versorgung). Läuft Verkehr am Bus, lehnt der Test ab – am Fahrzeug sendet er nie.
- **Diagnose-Seite am Satelliten** (ab 0.2.66): Der Bus-Mitschnitt der
  [Diagnose-Seite](https://cyclemat.github.io/simple-open-camper/diagnose/) geht jetzt auch am Satelliten (Art **CAN**,
  Bitrate leer oder 125), ebenso alle anderen Diagnose-Befehle (siehe [Satelliten einrichten](Satelliten-Einrichten)). Ältere Satelliten kennen nur `swift` – dort meldet die Seite „Keine Antwort“.
- Schalten reagiert nicht: Der Befehl wird nur gesendet, wenn „Lichter schalten“ erlaubt ist – **am Satelliten in
  dessen Weboberfläche**, nicht am Panel – und (nur EC6xx) `033` und `05B` in den letzten 30 Sekunden kamen. `swift`
  zeigt den Grund und, ob S.O.C. die Anlage als EC480 oder EC6xx erkannt hat; ab 0.2.64 steht der Grund auch im
  Debug-Log des Satelliten. Beim SN65HVD230 muss Pin 8 (Rs) auf GND liegen, sonst hört
  er nur mit.
- Ein Wert fehlt (z. B. Außentemperatur): Die Temperaturen kommen in `083` (außen Bytes 3–4, innen 5–6, gezählt ab 1,
  ×0,1 Kelvin). Steht dort `00 00`, meldet der Wohnwagen keinen Fühler – dann blendet S.O.C. den Wert aus.

Hintergrund und Byte-Belegung: `docs/protokolle/swift_sargent_can.md` im Repository.
