# GPS-Empfänger am Kabel: NMEA 0183 und u-blox UBX

Umsetzung: `src/gps.cpp` (eigener Code, keine Bibliothek). Stand: *Beta, an keinem Modul getestet*.

## Module

| Modul | Satellitensysteme | Ab Werk | Bemerkung |
|---|---|---|---|
| u-blox NEO-6M | nur GPS | 9600 Baud, `$GP…` | Nachbauten melden sich teils trotzdem als NEO-6 |
| u-blox NEO-7M | GPS **oder** GLONASS | 9600 Baud | |
| u-blox NEO-M8N | GPS + GLONASS (+ Galileo, BeiDou) | 9600 Baud, `$GN…` gemischt | Galileo je nach Modul-Firmware ab Werk aus |
| ATGM336H u. a. | GPS + BeiDou | 9600 Baud, `$GN…` | kein UBX, nur NMEA |

Versorgung: VCC 3,3–5 V (Regler auf der Platine), 5 V empfohlen, ca. 45 mA. TX/RX mit 3,3-V-Pegel – direkt an den
ESP32.

## NMEA 0183

Textzeilen `$<Talker><Satz>,<Feld>,…*<Prüfsumme>\r\n`, Prüfsumme = XOR aller Zeichen zwischen `$` und `*` (2 Hex).
Zeilen mit falscher Prüfsumme werden verworfen (Zähler „verworfen“ in der Anzeige).

Talker: `GP` GPS, `GL` GLONASS, `GA` Galileo, `GB`/`BD` BeiDou, `GQ` QZSS, `GN` gemischt (mehrere Systeme). Ausgewertet
wird jeder Talker; die Satellitensysteme in der Anzeige kommen aus den `GSV`-Sätzen.

| Satz | Felder (ab 1) | Verwendet |
|---|---|---|
| `RMC` | 1 Zeit hhmmss.ss, 2 Status A/V, 3/4 Breite ddmm.mmmm N/S, 5/6 Länge dddmm.mmmm E/W, 7 Knoten, 8 Kurs, 9 Datum ddmmyy | Fix, Position, Geschwindigkeit (× 1,852), Kurs, Uhrzeit (UTC) |
| `GGA` | 6 Qualität (0 = kein Fix), 7 benutzte Satelliten, 8 HDOP, 9 Höhe über NN (m) | Höhe, Satelliten, HDOP |
| `GSV` | 1 Anzahl Sätze, 2 Satznummer, 3 Satelliten in Sicht | Satelliten in Sicht je System |

Uhrzeit: Aus RMC (Status A, Datum gültig) höchstens alle 10 min, nur wenn das Panel keine Internetzeit hat.

Fahren: ab 8 km/h für 5 s = „Fährt“, unter 3 km/h für 60 s = steht (Hysterese gegen GPS-Zittern im Stand).

## Baudrate

Ohne feste Einstellung probiert das Panel 9600, 38400, 115200, 57600, 4800 Baud je 2,5 s, bis gültige NMEA-Zeilen
kommen. Bleiben die Daten aus, sucht es erneut.

## u-blox UBX (nur mit TX-Pin)

Rahmen: `B5 62 <Klasse> <ID> <Länge LE16> <Nutzdaten> <CK_A> <CK_B>`, Prüfsumme Fletcher-8 über Klasse bis Nutzdaten.

- **MON-VER** (`0A 04`, Abfrage ohne Nutzdaten): Antwort `swVersion[30]`, `hwVersion[10]`, dann `extension[30]` × n.
  `hwVersion`: `00040007` = NEO-6, `00070000` = NEO-7, `00080000` = M8, `00190000` = M9, `000A0000` = M10.
  Erweiterung `MOD=NEO-M8N` liefert den genauen Namen. Bis zu 3 Versuche.
- **CFG-GNSS** (`06 3E`, nur M8 und nur wenn „Galileo einschalten“ an ist): Abfrage ohne Nutzdaten, Antwort
  `msgVer, numTrkChHw, numTrkChUse, numConfigBlocks`, dann je System 8 Byte `gnssId, resTrkCh, maxTrkCh, res, flags(LE32)`.
  Für `gnssId 2` (Galileo) wird `flags` Bit 0 (an) und `sigCfgMask` 0x01 (E1, Bits 16–23) gesetzt und der Block
  zurückgeschickt. Nur im RAM des Moduls – nach dem Ausschalten wieder ab Werk. Kennt die Modul-Firmware kein Galileo
  (fehlt der Block), zeigt das Panel einen Hinweis.

Ohne TX-Pin nur Mitlesen (NMEA); Modultyp und Galileo dann nicht.

## Wegfahr-Alarm

Scharf schalten merkt den aktuellen Standort (braucht einen frischen Fix). Abstand per ebener Näherung
(Breitenkreis-Korrektur mit cos(Breite)). Länger als 10 s weiter als der Radius (10–5000 m, ab Werk 50 m) = Alarm:
Meldung, Ton alle 4 s für höchstens 2 min, Nachricht aufs Handy (Priorität 5, mit OpenStreetMap-Link), wenn
Benachrichtigungen eingerichtet sind. 30 s wieder innerhalb = Alarm endet. Ohne Fix kein Alarm.
