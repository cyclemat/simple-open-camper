# Truma Cooler C44 / C69 per Bluetooth

Quelle (Protokollwissen, eigene Umsetzung): **havanti/esphome-truma** (ESPHome-Komponente `truma_cooler`).
Stand 2026-12-06, **nicht am Gerät getestet**.

## Verbindung

- Bluetooth-Name nicht sicher bekannt → Erkennung nur, wenn der Name „TRUMA“ bzw. „COOLER“ **und** „C44“ bzw. „C69“
  enthält; sonst in den Einstellungen unter **Kühlbox → Andere Bluetooth-Geräte** von Hand zuordnen.
- Dienst `0xFFF0`; Schreiben über Handle `0x0012` (ohne Bestätigung), Antworten per Notify auf Handle `0x0015`.
  Die UUIDs der Merkmale sind nicht dokumentiert – die Firmware nimmt die Handles, sonst das erste schreibbare bzw.
  Notify-Merkmal des Dienstes.
- Laut Quelle kein Koppeln nötig.

## Rahmen

16 Byte: `AA C1 TYP b3 … b14 SUM`, `SUM = (Summe Byte 0–14 + 1) & 0xFF`.

| Befehl | Rahmen |
|---|---|
| Abfrage | `AA C1 F0 00 … 00 5C` |
| Ein | `AA C1 F1 01 00 … 00 5E` (Box nimmt ihr gespeichertes Soll) |
| Aus | `AA C1 F1 00 … 00 5D` |
| Soll Zone 1 | `F1`, Byte 7 = °C (int8), Byte 9 = `01` |
| Soll Zone 2 (C69) | `F1`, Byte 8 = °C (int8), Byte 9 = `02` |
| Turbo ein (C44, Box an) | `F1`, Byte 4 = `01`, Byte 9 = `03` |
| Turbo aus (C44, Box an) | `F1`, Byte 9 = `03` |

- **Soll nie vor dem Einschalten senden:** das öffnet am Gerät die Temperatureingabe, das Ein wird ignoriert.
- C44: nach dem Einschalten (0,5 s später) „Turbo aus“ senden, sonst startet sie im zuletzt gespeicherten Turbo.
- Soll −22 … +10 °C in 1-°C-Schritten.

## Status (Typ `F2`, nur als Antwort auf eine Abfrage)

| Byte | C44 | C69 |
|---|---|---|
| 4 | Gerät: `01` = an | Bit 0 = an |
| 5 | Kompressor: `01` läuft, `0D`/`05` Turbo | Bit 3 = Leerlauf |
| 6 | Innen °C (int8) | Zone 1 innen °C |
| 7 | Soll °C (int8) | Zone 1 Soll °C |
| 8 | – | Zone 2 innen °C |
| 9 | – | Zone 2 Soll °C |
| 11 | Umgebung, int8 × 0,1 °C | – |

## Umsetzung im Panel

`src/bms.cpp` (Modelle `BMS_TRUMA_C44` = 38, `BMS_TRUMA_C69` = 39, Schalter `BMS_TRUMA_COOLER_ON`):
verbinden, abfragen, bei Bedarf Ein/Aus und Soll senden, erneut abfragen, trennen (alle 10 s wie die anderen
Bluetooth-Geräte). Kachel und Bedienung wie die übrigen Kühlboxen (Ein/Aus, Soll ± je Zone).
