# ECTIVE / Olys / Antarion Solar — BLE (öffentliche Kurzfassung)

MPPT-Solarladeregler der **ECTIVE DSC-/SC-Serie** (App „ECTIVE Solar" 1.4, interner Code `com.xuaya.olyssolar`).
Dieselbe App-Familie des Entwicklers `xuaya` steuert **Olys** (MPPT5012A/5025A-DUO-BT) und **Antarion** (MPPT BT
10/20/30 A) – ein Treiber deckt alle drei ab.

**Stand:** Nur-Lesen, **Byte-Positionen noch offen** (kein öffentliches Projekt). Simple Open Camper macht vorerst nur
einen Mitschnitt (kein Werte-Parser). Arbeitsnotizen privat unter `C:\zp\_fremd\apk neu\Ective\`.

## Transport

- TI-CC254x-Muster: Dienst **`FFF0`** („Simple Profile", nummerierte Merkmale `FFF1…FFFA`) bzw. **`FFE0`/`FFE1`**.
  Notify-Kanal typisch `FFE1` oder `FFF6`, CCCD `2902`. Kein Namensfilter in der App; beworbener Name laut
  Olys-Anleitung oft **„Solar regulator"**.
- Anfrage-Antwort: Die App fragt aktiv ab. Antwort wird aus **zwei Notifications (19 + 20 Byte)** zusammengesetzt
  (`mStrRev19`/`mStrRev20`).
- Kodierung: Werte als **Hex-Text** mit Prüfsumme (`HexToInt`, `makeChecksum`, `StringToAsciiString`).
- Kandidaten-Kommandos aus dem String-Pool: **`014B`**, **`024B`** (als ASCII und als Hex testen). Möglich ist auch ein
  Modbus-Tunnel (die COM-Varianten sprechen am Kabel Modbus) – eine Modbus-Leseanfrage `01 03 00 00 00 0A …` ist ein
  schneller Gegentest.
- Die App-Codes `WRITE_DATA=1`, `READ_DATA=2`, `READ_RECORD=7`, `SET_KEY_ID=8` sind **App-interne Ablaufcodes, keine
  Protokollbytes**; die `SET_KEY_ID_STR`-Konstanten sind Reste eines BLE-Türschloss-Beispiels.

## Datenmodell (bekannt, Positionen offen)

- Live: PV-Spannung, PV-Leistung, Batteriespannung, Ladestrom, geladene Kapazität (Ah) und Energie (Wh), Lastspannung/
  -strom/-leistung, Flag „lädt".
- Zustände: Batterie voll, Unterspannung, Überspannung, PV-Überspannung.
- Historie bis 13 Tage: Ertrag/Verbrauch (Wh), Vmax/Vmin, Pmax, Sonnenauf-/-untergang.

## Mitschnitt → Nachbau

1. Regler im Panel als „ECTIVE / Olys / Antarion Solar" hinzufügen, Original-App schließen.
2. Serieller Befehl **`ective`** (schaltet Debug-Log an). Das Panel verbindet alle ~20 s kurz, sendet `014B`/`024B`
   (ASCII + Hex) und schreibt das Empfangene als Hex-Zeilen `ECTIVE <cmd> <- <hex>`.
3. Dabei die in der App angezeigten Werte notieren; zwei, drei Mitschnitte mit unterschiedlichen Werten.
4. PC-Werkzeug `ective_decode.py` (privat, `C:\zp\_fremd\apk neu\Ective\`) findet die Byte-Positionen
   (uint8/16/32 BE/LE, Faktor 1/10/100/1000, ASCII/Hex-Text; `--join` setzt 19+20 zusammen).
5. Treiber in `bms.cpp` ergänzen (Branch `BMS_ECTIVE`, Geräteart `BMS_DEV_SOLAR`).

## Quellen

- App „ECTIVE Solar" 1.4, Herstellerunterlagen (ECTIVE/Olys/Antarion) – eigene Auswertung.
- Mitschnitt-Anleitung: Olen/solar-monitor (REVERSE-ENGNEER.md).
