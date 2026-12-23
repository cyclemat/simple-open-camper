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

Das Panel wertet `032`, `033`, `04E` (241), `05A`, `05B`, `083`, `084` und `085` aus.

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

## Bewusst weggelassen

Die Heizung stellen (Sollwert, Elektro-Stufe, Gas, Warmwasser, Zeitprogramm; Kennungen `00B` Befehl 108/110 und
`0AD`) – erst, wenn das Mitlesen an einem echten Wohnwagen bestätigt ist.

## Diagnose

Serieller Befehl `swift`: letzte Rohdaten je Nachricht. `can` zeigt den Bus-Zustand.
