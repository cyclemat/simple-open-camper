# Nordelettronica NE185/NE355 – RS485

Stand 0.2.28, **Beta, an keinem Fahrzeug getestet.** Protokollwissen aus Ehuntabi/nordelettronica-ne185-rs485 (CC0),
class142/ne-rs485 und Smando87/ne274 (beide ohne Lizenz – nur Wissen), eigene Umsetzung in `src/rs485.cpp`
(Modus `RS485_M_NE`).

## Leitung

- RS485 zweiadrig, 38400 Baud 8N1. 4-polige Leitung Elektroblock ↔ Bedienteil: 1 braun +12 V, 2 grün B, 3 gelb A,
  4 weiß Masse (Farben laut Quellen „können abweichen“).
- Master ist das Bedienteil (NE187 u. a., liefert auch die Vorspannung 680 Ω), der Elektroblock antwortet.

## Abfrage (Master → Elektroblock), 5 Byte

`FF b1 00 b3 SUM`, SUM = (FF + b1 + 00 + b3) & 0xFF.

| Rahmen | Bedeutung |
|---|---|
| `FF 00 00 00 FF` | Abfrage (meist) |
| `FF 40 00 00 3F` | Abfrage (etwa jede 16.) |
| `FF 00 00 C0 BF` | Abfrage NE355 |
| `FF 01 00 C0 C0` | Licht innen umschalten |
| `FF 02 00 C0 C1` | Licht außen umschalten |
| `FF 04 00 C0 C3` | Wasserpumpe umschalten |
| `FF 08 00 C0 C7` | Aux umschalten (ungeprüft) |
| `FF 80 00 00 7F` | alles aus |

Umschaltbefehle wirken beim NE185 erst, wenn sie an **zwei Abfragen hintereinander** stehen; danach wieder normale
Abfragen (sonst schaltet es doppelt). Takt etwa 60–100 ms.

## Antwort (Elektroblock), 15 Byte

| Byte | Inhalt |
|---|---|
| 0 | unteres Halbbyte Frischwasser: 0 leer, 1 = ¼, 3 = ½, 7 = ¾, F voll (3 Sonden: 0, 1 = ⅓, 3 = ⅔, 7 voll) |
| 1 | fest `02` (NE355: `10`) – Gültigkeitsprüfung |
| 2 | Bit 0 Grauwasser voll |
| 3 | meist `40` |
| 4, 9 | veränderlich, unbekannt |
| 7 | Aufbaubatterie, (Wert − 30) / 10 V (NE355: Starter) |
| 8 | Starterbatterie, gleiche Formel (NE355: Aufbau) |
| 10 | Bit 0 Licht innen, Bit 1 Licht außen, Bit 2 Pumpe, Bit 7 Takt |
| 11 | `31` Landstrom da, `30` nicht |
| 14 | Summe Byte 0–13 & 0xFF |

Beispiel: `01 02 00 40 EC 00 FF 9C AB EC 81 31 00 00 13` → Frischwasser ¼, Aufbau 12,6 V, Starter 14,1 V, alles aus,
Landstrom da.

## Umsetzung im Panel

- Mithören: nach 4 ms Pause wird der Block nach einer gültigen Antwort durchsucht.
- Abfragen eines anderen Masters werden erkannt; schweigt das Bedienteil 3 s, fragt das Panel selbst ab (nur mit
  Option „Schalten erlauben“, `RS485_NE_TX`).
- Schalten: Wunsch ≠ gemeldeter Zustand → Umschaltbefehl zweimal (als Master statt der Abfrage, sonst direkt nach
  einer Antwort des Elektroblocks).
- NE334-Antworten (anderes Format, Prüfsumme mod 128 + 2) werden noch nicht ausgewertet.
