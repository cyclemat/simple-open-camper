# CARAWATER ISP – Bluetooth LE

Stand 0.2.28, **Beta, an keiner Pumpe getestet.** Protokollwissen aus
[toms2k84/Blackforest-Vanlife-SmartCamper](https://github.com/toms2k84/Blackforest-Vanlife-SmartCamper)
(`carawater-isp-ble`, MIT; dort per HCI-Mitschnitt an einer ISP 15 ermittelt), eigene Umsetzung in `src/carawater.cpp`.

## Verbindung

- Name `ISP_xx_xxxx`, Dienst `FF00` (Achtung: JBD-BMS nutzen denselben Dienst – das Panel unterscheidet am Namen).
- Schreiben `FF02` (ohne Antwort), Notify `FF01`. Keine Kopplung, nur eine Verbindung gleichzeitig.

## Befehle

| Zweck | Rahmen |
|---|---|
| Abfrage / Lebenszeichen | `55 MM HH WT SUM` – Minute, Stunde, Wochentag (Mo = 1 … So = 7), SUM = Summe Byte 0–3 |
| Schalten | `AA 39 MODE 00 00 00 MM HH WT` + Nullen bis Byte 58, Byte 59 = Summe Byte 0–58 (60 Byte) |

MODE: Bit 0 Pumpe an, Bit 5–6 Druckstufe 1–3 (`20` aus/Stufe 1, `21` an/1, `41` an/2, `61` an/3).
Die Pumpe quittiert mit `55`, dann folgt der Status.

## Status (Notify, in Stücken zu 20 Byte)

Beginnt mit `AA 45`, 150 Byte, etwa alle 2 s.

| Byte | Inhalt |
|---|---|
| 2 | MODE (Bit 0 an, Bit 4 Motor läuft, Bit 5–6 Stufe) |
| 6 | Spannung ÷ 10 V |
| 8 | Strom ÷ 10 A |
| 10–11 | Druck LE ÷ 100 bar |
| 14 | Durchfluss ÷ 10 l/min |
| 16–17 | Liter heute LE |
| 18 | Temperatur °C (eher Pumpe als Wasser) |
| 101–102 | Zähler A LE ÷ 10 L |
| 119–120 | Zähler B LE ÷ 10 L |
| 149 | Prüfsumme (Verfahren unbekannt, nicht geprüft) |
