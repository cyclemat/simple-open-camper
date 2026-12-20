# 🚐 Swift / Sterling Wohnwagen (Sargent-CAN)

**Einstellungen → RS485 / CAN → CAN-Bus** · Stand: *Beta, an keinem Wohnwagen getestet* · Anbindung: CAN-Bus
(125 kbit/s) · seit 0.2.53

Neuere **Swift**- und **Sterling**-Wohnwagen verbinden Bedienteil, Sargent-Netzteil (EC6xx), Alde-Heizung und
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

## Einrichten

1. **CAN einschalten**, TX-/RX-Pin eintragen.
2. **„Werte des Wohnwagens mitlesen“** einschalten – die Bitrate stellt sich auf 125 kbit/s; RV-C und NMEA 2000 gehen
   dabei aus (je Bus nur ein Protokoll).
3. Unter dem Schalter steht, wie viele der acht Nachrichtenarten gerade ankommen.

## Lichter schalten

Ab Werk liest das Panel **nur mit** und sendet nichts. Erst mit **„Lichter schalten und dimmen (Panel sendet)“**
sendet es Lichtbefehle. Zwei Dinge dazu:

- Die Lichtbefehle des Busses **schalten um**. Das Panel sendet nur, wenn es den Ist-Zustand kennt.
- Jeder Lichtbefehl trägt auch den Heizungs-Sollwert und die Warmwasser-Stufe mit. Das Panel setzt die zuletzt
  gemeldeten Werte ein und sendet nicht, solange es diese nicht kennt. Getestet ist das an keinem Wohnwagen – nach
  dem ersten Schalten bitte am Bedienteil prüfen, ob die Heizung unverändert steht.

Die **Heizung** lässt sich in dieser Fassung nicht stellen.

## Fehlersuche

- Nichts kommt an: CAN-H/CAN-L vertauscht, Bitrate (125 kbit/s), Pins. Serieller Befehl `can` zeigt den Bus.
- Serieller Befehl **`swift`** zeigt die letzten Rohdaten je Nachricht – bitte bei Rückmeldungen mitschicken.

Hintergrund und Byte-Belegung: `docs/protokolle/swift_sargent_can.md` im Repository.
