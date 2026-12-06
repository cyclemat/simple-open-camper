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
| 5–7 | offen (vermutlich Zustand/Unterzustand/Fehler) |
| 8 | Temperatur Fühler der Heizung, °C, mit Vorzeichen |
| 9 | Temperatur externer Fühler, °C, mit Vorzeichen |
| 10–11 | Spannung, ÷ 10 V (Big Endian) |
| 12 | offen |
| 13 | offen (vermutlich Gehäuse-/Brennkammertemperatur) |
| 14 | Betriebszustand: `00` aus, `01` startet, `04` läuft, `05` fährt herunter, `06` Test, `08` lüftet |

**Einstellungen `01`/`02`** (13 Byte, Länge 6): Byte 7 Betriebsart, 8 Soll, 9 Lüften, 10 Leistung.

**Bedienteil-Temperatur `11`**: Byte 5 = Temperatur im Bedienteil (°C, mit Vorzeichen).

## Umsetzung im Panel

- **Ohne Bedienteil:** alle 2 s Status, jedes vierte Mal Einstellungen; Befehle sofort.
- **Mit Bedienteil (durchschleifen):** zweite Schnittstelle; gültige Rahmen (CRC) werden in beide Richtungen
  weitergereicht, eigene Befehle direkt nach einer Antwort der Heizung eingefügt. Hört das Panel 5 s nichts vom
  Bedienteil, fragt es selbst ab.
- Kachel über `heat_ext.h` (`trumaheat:autoterm`): Modi Temperatur / Leistung / Lüften, Leistung in der Lüfter-Reihe.
