# SmartBat – Bluetooth-Protokoll

Akkus, die sich als `SmartBat-A…` oder `SmartBat-B…` melden (App „LiFePO4 Power“).
Umgesetzt in `src/bms.cpp` als `BMS_SMARTBAT` (Typ 46, Schalter `BMS_SMARTBAT_ON`). **Beta, an keinem Akku getestet.**

Quelle: Auswertung der Hersteller-App (nicht frei lizenziert) – nur Protokollwissen, eigene Umsetzung.

## Erkennen und Verbinden

- Name enthält `SmartBat` → automatisch erkannt. `SmartBat-A…` = Typ A, sonst Typ B.
- Dienst `FFF0`, Notify `FFF4` (Antworten), Schreiben `FFF6` (Befehle, ohne Antwort). Kein Pairing.
- Typ und Schlüssel hängen am **Bluetooth-Namen**. Das Panel speichert den Originalnamen beim Hinzufügen; der Akku
  darf im Panel umbenannt werden.

## Schlüssel

Jedes gesendete und empfangene Byte wird mit einem Byte XOR-verknüpft:

1. Letzte 6 Zeichen des Namens, z. B. `B04711`; die Ziffern dahinter dezimal lesen (4711).
2. In Hex umwandeln, mindestens 4 Stellen (`1267`).
3. Je Hex-Ziffer den Wert aus der Tabelle `2 5 4 3 1 4 1 6 8 3 7 2 5 8 9 3` (Index 0…f) summieren (5+4+1+6 = 16).
4. +5 bei Typ A, sonst +8 → `0x18`.

Ohne `smartbat-a`/`smartbat-b` im Namen ist der Schlüssel 0.

## Befehle und Antworten

- Befehl (8 Zeichen): `+R<Adresse><Register><Anzahl>` – Adresse `16` (Typ B) bzw. `AA` (Typ A), Anzahl `01`/`02`
  oder `03` (16-Bit-Wert + Faktor-Byte).
- Antwort: `+RD,<Register><Daten-Hex>`, Little-Endian; bei Anzahl 3 ist das dritte Byte ein Faktor (Wert × Faktor).
  `ERR` = Register unbekannt.
- Immer erst die Antwort abwarten; ohne Antwort bis zu zweimal wiederholen.

## Register Typ B (Smart-Battery-Standard)

| Register | Inhalt | Umrechnung |
|---|---|---|
| `09` | Spannung | mV |
| `0A` | Strom (+ laden) | s16 × Faktor, mA |
| `0D` | Ladezustand | % (1 Byte) |
| `08` | Temperatur | 0,1 K → (w − 2731) / 10 °C |
| `0F` / `10` / `18` | Rest- / volle / Nennkapazität | w × Faktor, mAh |
| `12` / `13` | Zeit bis leer / voll | min, 65535 = nicht verfügbar |
| `17` | Zyklen | |
| `3F` … `31` | Zelle 1 … 15 | mV, 0 oder `ERR` = keine Zelle |

## Register Typ A (Adresse `AA`)

| Register | Inhalt |
|---|---|
| `02` | Ladezustand % (erstes Byte) |
| `0A` | nur Faktor-Byte (für den Strom) |
| `08` | Spannung mV |
| `10` | Strom s16 × Faktor aus `0A`, mA |
| `0C` | Temperatur 0,1 K |
| `04` / `06` / `3C` | Rest- / volle / Nennkapazität (× Faktor) |
| `2C` | Zyklen |

Typ A hat keine Zellspannungen.

## Ablauf im Panel

Kurz verbinden (alle 20 s wie die anderen Akkus). Jedes Mal: Spannung, Strom, Ladezustand. Bei jeder dritten Abfrage
zusätzlich Temperatur, Zyklen, Nennkapazität und (Typ B) die Zellen, bis die erste Zelle 0 oder `ERR` meldet.
Mit eingeschaltetem Debug-Log schreibt das Panel Typ, Schlüssel und die Grundwerte mit.
