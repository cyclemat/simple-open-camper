# Garnet SeeLevel II 709-BT / BTP3 / BTP7 – Bluetooth-Werbung

Stand 0.2.28, **Beta – an keinem Gerät getestet**. Umsetzung: `src/seelevel.cpp`.

Quelle: [TechBlueprints/victron-seelevel-python](https://github.com/TechBlueprints/victron-seelevel-python)
(Apache-2.0, Copyright 2025 Clint Goudie-Nice) und Garnets BLE-Beschreibung (zitiert im Home-Assistant-Forum).
Eigene Umsetzung.

Das Gerät sendet nur Werbepakete (Broadcaster), keine Verbindung, kein Pairing.

## Hersteller-ID 0x0131 (Cypress) – 709-BT / BTP3, ein Sensor je Paket

| Byte (nach der ID) | Inhalt |
|---|---|
| 0–2 | Gerätekennung (Little Endian) |
| 3 | Sensornummer |
| 4–6 | Wert, 3 Zeichen ASCII (`OPN` = nicht angeschlossen, `ERR` = Fehler) |
| 7–9 | Volumen (ASCII, „künftig“) |
| 10–12 | Gesamt (ASCII, „künftig“) |
| 13 | Alarm `'0'`–`'9'` |

Sensoren: 0 Frischwasser, 1 Schwarzwasser, 2 Grauwasser, 3 Gas, 4 Gas 2, 5 Küchenwasser, 6 Küchenwasser 2,
7–10 Temperatur 1–4 (°F), 11 Chemie, 12 Chemie 2, 13 Batterie (V × 10). Tanks in %.

Die Cypress-ID nutzen auch andere Geräte – das Panel prüft den Aufbau (ASCII-Wert, Alarm-Ziffer, Sensor ≤ 13).

## Hersteller-ID 0x0CC0 – BTP7, alle Tanks in einem Paket

| Byte (nach der ID) | Inhalt |
|---|---|
| 0–2 | Gerätekennung |
| 3–10 | Tank 0–7: 0–100 %, darüber Fehlercode |
| 11 | Batterie (V × 10, unsicher – Quelle nennt auch × 100) |

Tanks: 0 Frischwasser, 1 Grauwasser, 2 Schwarzwasser, 3 Frischwasser 2, 4 Grauwasser 2, 5 Schwarzwasser 2,
6 Grauwasser 3, 7 Gas.

Fehlercodes: 101 Kurzschluss, 102 keine Antwort (nicht angeschlossen), 103 Bitfehler, 104/105/106 Stapel-Fehler,
108 Prüfsumme, 110 Tank abgeschaltet, 111 Tank startet. 102 und 110 blendet das Panel aus.

## Im Panel

Punkte „SeeLevel“: tank1–13 (0x0131, Sensor + 1), tank33–40 (BTP7), temp1–4, analog1 Batterie. Das erste gefundene
Gerät wird übernommen (Kennung gespeichert), „Anderes Gerät wählen“ setzt zurück.
