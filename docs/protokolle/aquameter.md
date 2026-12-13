# AquaMeter – Bluetooth-Protokoll (Kurzfassung)

Grundlage: eigene Auswertung der App „AquaMeter“ 2.4.5 (`pt.aquameter.app`). Eigene Umsetzung in `src/bms.cpp`
(`BMS_AQUAMETER`, Schalter `BMS_AQUAMETER_ON`). **Beta, an keinem Gerät getestet.**

## Erkennung und Verbindung

- Gerätename enthält `AquaMeter`; sonst im Editor von Hand als „AquaMeter“ zuordnen.
- Nordic-UART-Dienst `6E400001-…`: Schreiben `6E400002` (ohne Bestätigung), Notify `6E400003`.
- Keine Kopplung, kein Passwort. Das Gerät nimmt **nur eine Verbindung** gleichzeitig an.

## Nachrichten (Text, Zeilenende `\n`, Felder mit `|`)

| Richtung | Zeile | Bedeutung |
|---|---|---|
| Gerät → | `v=2\|Q\|Tank\|Größe\|Reserve\|Durchfluss\|Heute\|Kal\|KalImpulse\|…` | Status, kommt von selbst (Liter, l/min) |
| Gerät → | `v=2\|H\|<Tag seit 1970>\|gestern,vorgestern,…` | Verbrauch der letzten Tage in Litern |
| Gerät → | `FW\|<Version>` | Firmware |
| → Gerät | `TIME <Unix-Zeit>` | Uhr stellen |
| → Gerät | `GET_HIST`, `GET_FW` | Verlauf bzw. Firmware anfordern |
| → Gerät | `FULL` | Tank voll |
| → Gerät | `ADJ <±Liter>` | Inhalt um Liter ändern |
| → Gerät | `SET_MAX <Liter>`, `SET_LOW <Liter>` | Tankgröße, Reserve |
| → Gerät | `CAL_START` / `CAL_STOP` / `CAL_CANCEL` | Kalibrierung (nur in der App, vom Panel nicht benutzt) |

Das Panel verbindet sich alle 20 s kurz (solange Wasser läuft alle 5 s), stellt die Uhr, schickt anstehende Befehle, holt stündlich den Verlauf und
trennt nach der ersten Statuszeile wieder. Firmware-Update und Kalibrierung bleiben in der App.
