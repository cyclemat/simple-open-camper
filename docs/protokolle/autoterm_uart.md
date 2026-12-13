# Autoterm Air 2D/4D (Planar) – UART-Protokoll

Stand 0.2.28, **Beta, an keiner Heizung getestet.** Protokollwissen aus
[timokovanen/esphome-autoterm](https://github.com/timokovanen/esphome-autoterm) (Apache-2.0), eigene Umsetzung in
`src/autoterm.cpp`. Was dort nicht entschlüsselt ist, ist hier als offen markiert.

## Leitung

- 2400 Baud, 8N1, **5-V-Pegel** (Pegelwandler/Trenner, z. B. ADUM1201).
- Bedienteil-Leitung: **grün** = Heizung sendet (→ Bedienteil), **weiß** = Bedienteil sendet (→ Heizung).
- Rahmenende = Pause von 20 ms (keine Längenprüfung nötig, die Länge steht aber in Byte 2).

## Rahmen

```
AA <Absender> <Länge Nutzdaten> 00 <Befehl> <Nutzdaten …> <CRC hi> <CRC lo>
```

- Absender `03` = Bedienteil, `04` = Heizung.
- CRC-16/MODBUS (Start 0xFFFF, Polynom 0xA001 gespiegelt) über alle Bytes davor, **höherwertiges Byte zuerst**.
  Beispiele: `AA 03 00 00 03` → `5D 7C`, `AA 03 00 00 0F` → `58 7C`, `AA 03 00 00 02` → `9D BD`.

## Befehle (Bedienteil → Heizung)

| Befehl | Rahmen | Bedeutung |
|---|---|---|
| `01` Start | `AA 03 06 00 01 FF FF M T V P CRC` | nur aus dem Zustand „aus“ |
| `02` Einstellen | `AA 03 06 00 02 FF FF M T V P CRC` | im Betrieb |
| `02` ohne Nutzdaten | `AA 03 00 00 02 9D BD` | Einstellungen lesen (*angenommen*, Antwort wie unten) |
| `03` Aus | `AA 03 00 00 03 5D 7C` | regulär herunterfahren |
| `0F` Status | `AA 03 00 00 0F 58 7C` | Status abfragen |

Nutzdaten M/T/V/P:
- **M** Betriebsart: `01` nach Fühler der Heizung, `02` nach Fühler im Bedienteil, `03` nach externem Fühler,
  `04` nach Leistung.
- **T** Soll 1–30 °C.
- **V** Lüften: `01` an, `02` aus.
- **P** Leistungsstufe 0–9.
- Bytes 5–6 sind immer `FF FF` (Bedeutung offen).

## Antworten (Heizung → Bedienteil)

**Status `0F`** (17 Byte, Länge 0x0A):

| Byte | Inhalt |
|---|---|
| 5–6 | Phase (Haupt-/Unterphase, z. B. `02 01` Vorglühen, `03 00` Heizen) – Community-Beschreibung, unbestätigt |
| 7 | Fehlercode (0 = keiner; Texte siehe unten) |
| 8 | Temperatur Fühler der Heizung, °C, mit Vorzeichen |
| 9 | Temperatur externer Fühler, °C, mit Vorzeichen |
| 10–11 | Spannung, ÷ 10 V (Big Endian) |
| 12–13 | Flammfühler in Kelvin (Big Endian) – unbestätigt, das Panel zeigt ihn nur bei 200–1500 K |
| 14 | Betriebszustand: `00` aus, `01` startet, `04` läuft, `05` fährt herunter, `06` Test, `08` lüftet |

**Einstellungen `01`/`02`** (13 Byte, Länge 6): Byte 7 Betriebsart, 8 Soll, 9 Lüften, 10 Leistung.

**Bedienteil-Temperatur `11`**: Byte 5 = Temperatur im Bedienteil (°C, mit Vorzeichen).

**Fehlercodes** (Texte aus der App „Autoterm Connect 2“, gemeinsam in `src/autoterm_proto.h`): 1 Überhitzung,
2 mögliche Überhitzung, 3–6 Fühler (Überhitzung, Flüssigkeit, Flamme, Platine) Kurzschluss/Leitungsbruch,
7 Wärmetauscherfühler, 8/29 zulässige Zahl der Flammabrisse erschöpft, 9 Glühkerze, 10 Gebläsedrehzahl,
11 Ansaugluftfühler, 12 Spannung zu hoch, 13 keine Zündung, 14 Pumpe, 15 Spannung zu niedrig, 16 Flammfühler nicht
abgekühlt, 17/22 Kraftstoffpumpe, 20 keine Verbindung zum Steuergerät, 24 Fühler außerhalb des Messbereichs,
25 Überhitzung beim Zünden/Spülen, 26 Motor überlastet, 27 Motor dreht nicht, 28 Motor dreht von selbst, 30 keine
Verbindung zum Bedienteil/Modem, 31/32 Warmluftfühler, 33 Heizung gesperrt, 34 Gehäusefühler falsch eingebaut,
35 Flammabriss durch Spannungseinbruch, 36 Flammfühler zu heiß, 37 gesperrt nach Fehler 13, 78 Warnung Flammabriss.

## Bluetooth-Adapter (seit 0.2.41, Beta)

Der originale Autoterm-Bluetooth-Adapter (App „Autoterm Connect 2“, Namen „BLE pult“, „PU-28“, „Autoterm…“) ist ein
ST-BlueNRG-Baustein mit „Serial Port over BLE“: Er reicht **dieselben Rahmen** wie auf der Leitung durch.

- Dienst `d973f2e0-b19e-11e2-9e96-0800200c9a66`, Notify `…e1`, Schreiben `…e2` (das Panel wählt die Merkmale nach
  ihren Eigenschaften). Geprüft an den Kennungen in der App (`libapp.so`).
- Rahmen können in mehreren Notify-Stücken kommen → im Empfangspuffer nach `AA`, Länge und CRC suchen.
- Ablauf je Abfrage (kurz verbinden, alle 20 s bzw. sofort bei einem Befehl): `1C` (Begrüßung wie das Bedienteil),
  `02` leer (Einstellungen lesen), `0F` (Status). Befehle nur, wenn die Einstellungen gelesen sind; Laufzeit und
  Lüften werden aus den gelesenen Einstellungen übernommen.
- Einschalten nur ohne Fehlercode und nicht, während die Heizung noch abkühlt (dann beim nächsten Durchgang).
  War „Fühler am Bedienteil“ eingestellt, startet das Panel mit dem Fühler der Heizung (sonst Fehler 30 ohne
  Bedienteil).
- **Bewusst nicht eingebaut:** Entsperren (`0D`), Kraftstoffpumpe füllen (`13`), Gebläse-Test (`08`) – sie umgehen
  Schutzfunktionen und bleiben in der App.

## Umsetzung im Panel

- **Ohne Bedienteil:** alle 2 s Status, jedes vierte Mal Einstellungen; Befehle sofort.
- **Mit Bedienteil (durchschleifen):** zweite Schnittstelle; gültige Rahmen (CRC) werden in beide Richtungen
  weitergereicht, eigene Befehle direkt nach einer Antwort der Heizung eingefügt. Hört das Panel 5 s nichts vom
  Bedienteil, fragt es selbst ab.
- Kachel über `heat_ext.h` (`trumaheat:autoterm`): Modi Temperatur / Leistung / Lüften, Leistung in der Lüfter-Reihe.
- Zustand mit Phase in Klammern, bei Fehler „Fehler N: Text“ (seit 0.2.41).
- Bluetooth-Adapter: Dieselheizung Variante 5 in `bms.cpp` (`at_poll`), Kachel und Fenster wie die anderen
  Bluetooth-Dieselheizungen; Stufe 1–10 = Leistung 0–9, Solltemperatur 1–30 °C.
