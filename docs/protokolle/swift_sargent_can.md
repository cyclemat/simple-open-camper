# Swift / Sterling Wohnwagen – CAN-Bus der Sargent-Elektrik

Stand: *Beta – von einem Nutzer am Sargent EC480 getestet (Satellit, 2026-12-23): Werte lesen läuft, Außentemperatur fehlt noch (Rohdaten offen), Lichter schalten ungetestet.* Umsetzung: `src/swiftcan.cpp`.

Quelle des Protokollwissens: das Projekt
[holdestmade/swift-sterling-caravan-canbus-esphome](https://github.com/holdestmade/swift-sterling-caravan-canbus-esphome)
(am eigenen Wohnwagen ermittelt). Das Projekt hat **keine Lizenz** – übernommen ist deshalb nur das Wissen über die
Nachrichten, kein Code; die Umsetzung im Panel ist eigenständig.

## Bus

- 125 kbit/s, 11-Bit-Kennungen, 8 Datenbytes.
- Teilnehmer: Bedienteil, Sargent-Netzteil (z. B. EC480, EC6xx), Alde-Heizung, Solarregler, Al-Ko ATC.
- Der Bus ist bereits abgeschlossen – **keinen** weiteren 120-Ω-Widerstand setzen, parallel an CAN-H/CAN-L anschließen.

## Zustand (gelesen)

| Kennung | Byte | Bedeutung |
|---|---|---|
| `032` | 0 | Pumpe an |
| | 1 | gewählte Batterie (0 Aufbau, 1 Fahrzeug) |
| | 2 / 3 | Innenlicht / Vorzeltlicht an |
| | 5 / 6 / 7 | Motor läuft / Landstrom / Versorgung an |
| `033` | 0 / 1 | Dimmer 1 (Schlafraum) / Dimmer 2 (Wohnraum) an |
| | 2 / 3 | Helligkeit Dimmer 1 / 2 in % |
| | 6 / 7 | Solar lädt die Fahrzeugbatterie / Solar lädt |
| `04E` | – | Solarregler, zwei Unterarten nach Byte 0: 240 (3 Ladestrom ×0,01 A) und 241 (1 Modulspannung ×0,1 V, 3 Ausgangsspannung ×0,1 V) |
| `05A` | 0 / 1 / 2 | Warnung Frost / Fahrzeugbatterie / Aufbaubatterie |
| | 6 / 7 | Warnung Landstrom / Überstrom 230 V |
| `05B` | 0 / 1 | Softwarestand Bedienteil / Netzteil |
| | 4 | Heizung Soll in °C |
| | 5 | Warmwasser (0 aus, 1 normal, 2 Boost) |
| | 6 / 7 | Störung Heizung / Warmwasser |
| `083` | 2–3 | Außentemperatur, Little Endian, ×0,1 K (0 = kein Fühler) |
| | 4–5 | Innentemperatur, ebenso |
| `084` | 0 / 1 | Fahrzeugbatterie / Aufbaubatterie ×0,1 V |
| | 2 / 3 | Strom der Aufbaubatterie ×0,1 A / Richtung (1 = laden) |
| | 4 / 5 | Solarstrom / Landstrom ×0,1 A |
| | 6 / 7 | Luftfeuchte innen % / Eingangslicht an |
| `085` | 0 / 1 | Heizung elektrisch (0–3 kW) / Gas an |
| `086` | 4 / 5 | Ziel der Solarladung / Lademodus |
| `087` | 6 | Heizung: 0 = von Hand, sonst Zeitprogramm |
| `0D8` | – | Al-Ko ATC (Zustand) |

Das Panel wertet `032`, `033`, `04E` (241), `05A`, `05B`, `083`, `084` und `085` aus (EC480 siehe unten).

## Lichter schalten (gesendet, nur wenn erlaubt)

Kennung `00B`, 8 Byte: `Befehl, 150, Dimmer 1 %, Dimmer 2 %, 4, Heizung Soll, Warmwasser, Dauer`.

| Befehl | Wirkung |
|---|---|
| 1 | Helligkeit der Dimmer setzen (Byte 2/3) |
| 5 / 6 / 8 | Innenlicht / Vorzeltlicht / Eingangslicht umschalten |
| 9 / 10 | Dimmer 1 / Dimmer 2 umschalten |

- Die Befehle 5–10 **schalten um**. Das Panel sendet deshalb nur, wenn es den Ist-Zustand kennt und er vom Wunsch
  abweicht.
- Jeder Befehl trägt Heizungs-Sollwert und Warmwasser-Stufe mit. Das Panel setzt dort die zuletzt gemeldeten Werte
  aus `05B` ein und sendet gar nicht, solange `033` und `05B` nicht frisch (jünger als 30 s) sind.
- Byte 7 (Dauer der Hand-Einstellung in Stunden) hat keine bekannte Rückmeldung; das Panel sendet 1.

## Ältere Anlage EC480 (Mitschnitt eines Nutzers, 2026-12-25)

Am EC480 kommen `032`, `05A`, `083`, `082`, `0D2` – **nie** `033` oder `05B`. Das Bedienteil schaltet auf `00A`:

`Befehl, 0xC1, 0, 0, 0, 0, 0, 0`

| Befehl | Wirkung im Mitschnitt |
|---|---|
| 5 / 6 | Innenlicht / Vorzeltlicht umschalten (`032` Byte 2 / 3) |
| 2 | Batterie-Wahl umschalten (`032` Byte 1: 0 Aufbau, 1 Fahrzeug) |
| 7 | Tankheizung (Frisch- und Abwasser) umschalten (`032` Byte 4) |
| 3 | Wasserpumpe umschalten (`032` Byte 0; geht bei leerem Frischwassertank mit Warnung gleich wieder aus) |
| 4 | Versorgung ein/aus (`032` Byte 7; beim Einschalten geht das Innenlicht mit an) |
| 8 | keine sichtbare Änderung (beim EC6xx Eingangslicht) |
| 0x15 / 0x16 / 0x17 | Pfeiltasten (Menü), keine Änderung am Bus |

Befehle 3, 4 und 7 aus einem zweiten Mitschnitt mit Notizen (2026-12-26). Die Batterie-Wahl springt nach etwa
48 s von selbst auf die Aufbaubatterie zurück (`032` Byte 1 wird 0 ohne Tastendruck) – sie wählt, welche Batterie
das Netzteil lädt (der Strom in `082` springt dabei).

- Nach **jedem** Befehl auf `00A` folgen `0AC` (73 ms später) und `0AD` (weitere 82 ms später) mit immer demselben
  Text (ASCII, vermutlich Kennung/Stand) – in einem Mitschnitt mit 17 Tastendrücken ohne Ausnahme. Wer sie sendet
  (Bedienteil als Anhang zum Befehl oder Netzteil als Quittung), ist offen. Test: `swift schalte <n> blind kennung`
  sendet sie hinterher (der Satellit merkt sich die zuletzt gesehenen).
- `082`: **Bytes 4–5 (Big Endian) = Batteriestrom, (Rohwert − 512) × 0,1 A**, positiv = laden (544 = 3,2 A wie am
  Bedienteil, 503 = −0,9 A bei Ladegerät aus, 585 = +7,3 A). Bytes 6–7 liegen um 512 (`02 00`, `01 FF`, `01 FE`),
  Bedeutung offen.
  **Bytes 0–1 = Fahrzeugbatterie, Bytes 2–3 = Aufbaubatterie** (Little Endian), **V = (Rohwert − 780) / 15**.
  An fünf Messpunkten eines Nutzers gegen die Anzeige des EC480 geprüft (964 = 12,3 V, 985 = 13,6 V, 991 = 14,1 V,
  992/993 = 14,1/13,9 V, 997 = 14,3–14,4 V), Abweichung um 0,1 V.
- `083`: Bytes 2–3 Außentemperatur-Rohwert (551–554 bei 5,7–5,9 °C; Umrechnung offen, zweiter Messpunkt fehlt),
  Bytes 4–5 um 905–914 – **nicht** die Innentemperatur (die stieg dabei von 14,5 auf 15,7 °C; der Fühler sitzt im
  EC480-Bedienteil und kommt nicht über den Bus). Byte 6 = 173 = Version des Netzteils (Anzeige „PSU173“),
  Byte 7 = 1 bei Aufbaubatterie, 0 bei Fahrzeugbatterie. Passt **nicht** zur Kelvin-Umrechnung der EC6xx – S.O.C.
  zeigt am EC480 deshalb keine Temperaturen aus `083`.
- `0D2`: immer `01 02 00 00 00 00 00 00`.

**Ohne angestecktes Bedienteil** (Mitschnitt 2026-12-29) kommt am Bus nur noch `082`; `032`, `05A`, `083` und `0D2`
fehlen dann. Ob das Bedienteil diese Nachrichten selbst sendet oder das Netzteil sie nur schickt, solange ein
Bedienteil da ist, ist offen. Ein Schaltbefehl des Satelliten bei angestecktem Bedienteil führte einmal zu „Bus aus“
(161 Busfehler) – vermutlich Kollision mit dem Bedienteil auf derselben Kennung `00A`, nicht bestätigt.

Das Panel erkennt das EC480 nach 5 s Mitlesen (`033`/`05B` nie, `082` da oder `032` + `0D2` da) und sendet dann
Befehl 5, 6, 2, 7, 3 und 4 im obigen Format auf `00A` (Versorgung ausschalten nur nach Rückfrage).

## Bewusst weggelassen

Die Heizung stellen (Sollwert, Elektro-Stufe, Gas, Warmwasser, Zeitprogramm; Kennungen `00B` Befehl 108/110 und
`0AD`) – erst, wenn das Mitlesen an einem echten Wohnwagen bestätigt ist.

## Diagnose

Serieller Befehl `swift`: letzte Rohdaten je Nachricht. `can` zeigt den Bus-Zustand.
