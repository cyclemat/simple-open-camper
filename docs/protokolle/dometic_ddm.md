# Dometic per Bluetooth – „DDM“ (FreshJet-Klimaanlagen, CFX3/CFX5-Kühlboxen)

Quellen (Protokollwissen, eigene Umsetzung, alle MIT): **prebsit/dometic-fjx7-ha** (FreshJet FJX7/FJZ7, an Geräten
erprobt), **sjoram/esphome-dometic-ble** (FreshJet 1700), **icodeforyou/ha-dometic-ddm** (CFX3 und FJZ7, Mitschnitte),
**philippe-a11y/home-assistant-dometic-cfx** (CFX3 und CFX5). Stand 2026-12-06, **im Panel nicht am Gerät getestet**.

## Gemeinsam

- Rahmen ohne Länge und ohne Prüfsumme: `[Aktion][Thema, 4 Byte][Wert …]`; Steuerrahmen sind ein einzelnes Byte.
- Alle Geräte verlangen eine **Kopplung** (verschlüsselte Verbindung, „Just Works“) und lassen sich nur im
  Kopplungsmodus koppeln. Nur eine Verbindung gleichzeitig (Dometic-App trennen).
- UUID-Basis `xxxxxxxx-0995-481f-926c-1604e23fd515`.

## DDM2 – FreshJet und CFX5

Dienst `537a0400`, Schreiben `537a0401` (mit Antwort), Notify `537a0402`. Hersteller-ID in der Werbung `0x0845`.

| Aktion | Byte |
|---|---|
| Meldung (Gerät → uns) | `10` |
| Setzen | `11` |
| Abonnieren (liefert sofort den Wert, danach jede Änderung) | `12` |

Kein Handshake, Meldungen werden nicht bestätigt.

**FreshJet** (Name „SHE_xxxxxx“; Kopplungsmodus: am Bedienteil + und − 3 s, Anzeige „BL“). Thema `pp 00 02 01`,
Wert uint32 LE:

| pp | Bedeutung |
|---|---|
| 01 | an/aus |
| 02 | Lüfter: 0 niedrig, 1 mittel, 2 hoch, 3 Turbo, 5 Auto |
| 03 | Modus: 0 Kühlen, 1 Heizen, 2 Lüften, 3 Auto, 4 Entfeuchten |
| 04 | Soll in m°C (16 000 … 31 000) |
| 05 / 0E | Innen- / Außenlicht |
| 06 | Lüfter in % |
| 0A | Innentemperatur m°C (int32) |
| 1B | Schlafmodus |
| 2D | Leistungsbegrenzung (nur FJZ bestätigt) |

**CFX5** (Kopplung im Menü der Box). Thema `pp 00 00 1A`, Werte int32 LE, je Fach ein Wert:

| pp | Bedeutung |
|---|---|
| 01 | Produkttyp (3 = zwei Fächer) |
| 02 | Zahl der Fächer |
| 03 | Fach an/aus (je Fach) |
| 04 | Innentemperatur je Fach (m°C) |
| 05 | Soll je Fach (m°C) – Setzen immer mit allen Fächern |
| 07 | Tür offen je Fach |
| 08 | Bereich: min, max je Fach (m°C) |
| 0B | Box an/aus |
| 0C | Spannung (mV) |
| 0E | Kompressor läuft |
| 0F | Strom (mA) |

## DDM1 – CFX3

Dienst `537a0300`, Schreiben `537a0301`, Notify `537a0302`. Name beginnt mit „CFX3“.

| Aktion | Byte |
|---|---|
| Melden **und** Schreiben | `00` |
| Abonnieren | `01` |
| PING | `02` |
| HELLO | `03` |
| ACK | `04` |
| NAK | `05` |

Ablauf: Notify an → wir `02` (PING) → Box `04` → wir `03` (HELLO) → Box `04` → abonnieren. **Jede Meldung und jedes
PING der Box (etwa alle 2 s) mit `04` beantworten**, sonst hört die Box auf zu melden. Geschriebenes meldet die Box
nicht zurück – danach neu abonnieren.

Thema `[Fach, Parameter, Klasse, 01]`, Fach `00` bzw. `10` (zweites Fach):

| Thema | Typ | Bedeutung |
|---|---|---|
| `xx 00 01 01` | bool | Fach an/aus |
| `xx 01 01 01` | int16 LE × 0,1 °C | Innentemperatur (`8000` = kein Wert) |
| `xx 02 01 01` | int16 LE × 0,1 °C | Soll |
| `xx 08 01 01` | bool | Tür offen |
| `xx 80 01 01` | 2 × int16 × 0,1 °C | Bereich min/max |
| `00 00 03 01` | bool | Box an/aus |
| `00 01 03 01` | uint16 × 0,1 V | Batteriespannung |
| `00 02 03 01` | int8 | Batterieschutz |
| `00 03 03 01` | bool | Kompressor |

## Umsetzung im Panel

- FreshJet: `src/freshjet.cpp` (eigenes Modul, Klima-Kachel `trumaheat:freshjet`), Einrichten in der Weboberfläche
  unter Gas/Heizung.
- CFX3/CFX5: `src/bms.cpp`, Modell `BMS_CFX` = 40, Kühlbox-Kachel; Dauerverbindung, Abfrage-Takt 0,4 s für Handshake,
  ACKs, Abos und Befehle; alle 60 s neu abonnieren.
