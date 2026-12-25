# Offgridtec / Topband / Wattstunde – Bluetooth-Protokoll

Akkus von Offgridtec mit der App „Offgridtec Akku Viewer“ (Bluetooth-Teil von Topband, App intern „LiFePo4 Smart Pro“)
und Wattstunde-Akkus mit der App „WATTSTUNDE“ (umgelabelte Topband-App „smartPower“, Bibliothek
`smartpower.topband.lib_ble`). Beide unterscheiden sich nur im Start- und Endzeichen (siehe „Rahmen“).
Andere Marken mit Topband-BMS nutzen vermutlich dasselbe Protokoll. Wattstunde **Nova** („BT-Battery“) ist anders
gebaut und läuft über `BMS_BTBAT`.
Umgesetzt in `src/bms.cpp` als `BMS_OFFGRIDTEC` (Typ 45, Schalter `BMS_OFFGRIDTEC_ON`). **Beta, an keinem Akku getestet.**

Quelle: Auswertung der Hersteller-App (nicht frei lizenziert) – nur Protokollwissen, eigene Umsetzung.

## Erkennen

- Kein fester Name. Merkmal im Werbepaket: Dienst-UUID `0xFFE0`, Herstellerdaten mit der Kennung `0x0000` oder
  `0xFFFF` und **keine** Dienstdaten (so erkennt es auch aiobmsble, Apache-2.0).
- `FFE0` nutzen auch andere Akkus (JK, ANT, LiTime, eine JBD-Variante) und einfache BLE-UART-Module. Darum prüft das
  Panel diese Regel erst nach allen Namensregeln (ab 0.2.63, Beta).
- Passt die Regel nicht, ordnet man den Akku **von Hand** zu (Bluetooth-Suche → „Nicht erkannte Bluetooth-Geräte“ →
  Typ „Offgridtec / Topband / Wattstunde“). Danach gilt die MAC-Adresse. Der Name ist umbenennbar.

## GATT

| UUID | Rolle |
|---|---|
| `FFE0` | Dienst |
| `FFE4` | Notify: Messwerte vom Akku |
| `FFE6` | Schreiben: Umbenennen (vom Panel nicht benutzt) |

Kein Pairing, keine Anmeldung. Der Akku sendet nach dem Abonnieren von FFE4 von selbst; es gibt keine Abfragebefehle.

## Rahmen

Text, jedes Datenbyte als zwei Hex-Zeichen (Großbuchstaben). Ein Rahmen ist länger als eine Notification und muss
zusammengesetzt werden.

| Byte im Rahmen | Inhalt |
|---|---|
| 0 | Start: `m` (0x6D) bei Offgridtec, **0xE8** bei Wattstunde, `^` (0x5E) = Vorgabe der Topband-Bibliothek; das Panel nimmt jedes Zeichen, das kein Hex-Zeichen ist |
| 1 … 108 | 54 Byte Nutzdaten als Hex-Text |
| 109 … 112 | Prüfsumme, 4 Hex-Zeichen, Big-Endian = Summe der 54 Nutzdaten-Bytes (16 Bit) |
| 113 … 119 | ungenutzt |
| 120 | Ende: `0x03` bei Offgridtec, **0x13** bei Wattstunde (Vorgabe der Bibliothek: 0x00) |

Die App lässt auch Rahmen mit 66 und 88 Zeichen zu, prüft die Prüfsumme aber immer an Stelle 109. Praktisch kommen
nur 121-Zeichen-Rahmen an (bei 12 V sind 4 der 16 Zellplätze belegt). Das Panel sucht eines der drei
Startzeichen (keines ist ein Hex-Zeichen), prüft die Prüfsumme und ignoriert das Endzeichen.
Was in den 7 ungenutzten Zeichen und in den Nutzdaten-Bytes 19 und 21 steht, zeigt nur ein Mitschnitt.

## Nutzdaten (Little-Endian)

| Offset | Typ | Inhalt |
|---|---|---|
| 0 | u32 | Spannung mV |
| 4 | i32 | Strom mA, + = Laden, − = Entladen |
| 8 | u32 | Kapazität mAh (laut Wattstunde-App die Restkapazität) |
| 12 | u16 | Zyklen |
| 14 | u16 | Ladezustand % |
| 16 | u16 | Temperatur in 0,1 K (°C = (Wert − 2731) / 10) |
| 18 | u8 | Schutzbits: 0 HTC, 1 HTD, 2 LTC, 3 LTD, 4 OCD, 5 OCC, 6 LV, 7 HV |
| 20 | u8 | AFE-Status, Bit 5 = Kurzschluss |
| 22 + 2·n | u16 | Zelle n+1 in mV (n = 0 … 15), 0 = nicht vorhanden |

Schutzbits: HTC/HTD = Übertemperatur beim Laden/Entladen, LTC/LTD = Untertemperatur beim Laden/Entladen,
OCD/OCC = Überstrom beim Entladen/Laden, LV/HV = Unter-/Überspannung.
Das Panel legt sie als Alarmcode ab: Bits 0–7 wie oben, Bit 8 = Kurzschluss.

## Ablauf im Panel

Kurz verbinden (wie die anderen Akkus alle 20 s), FFE4 abonnieren, bis 8 s auf einen gültigen Rahmen warten, trennen.
Mit eingeschaltetem Debug-Log schreibt das Panel die Nutzdaten als Hex mit, oder die Rohzeichen, wenn kein gültiger
Rahmen kam.
