# Liontron EKOcast – Akkuwerte in Bluetooth-Werbepaketen

Stand: 2026-12-05 · Umsetzung: `src/bms.cpp` (`lt_parse`, `lt_take`), Typ `BMS_LIONTRON` · *(Beta, an keinem Akku getestet)*

## Quellen

- Liontron: „Documentation for the integration of battery information via the BLE ADV protocol“ (PDF, 2024),
  verlinkt auf liontron.com/ekocast unter „Entwickler“. Beschreibt Spannung, Strom, SoC und Kapazität mit Rechenweg,
  die übrigen Felder nur als Bit-Tabelle.
- Liontron: EKOcast-Treiber für Victron (`venus-data.zip`, gleiche Seite), Datei `lt_ekocast_ble_handler.py`.
  Daraus stammen Temperatur, Zellenzahl, Zyklen, Zellspannungen, Restkapazität und FET-Bits.
- Lizenz: keine angegeben. Liontron veröffentlicht das Protokoll ausdrücklich „für Entwickler, Integratoren und
  Hersteller“. Hier wird nur das Protokollwissen genutzt, eigene Umsetzung, kein übernommener Code.

## Erkennung

- Herstellerdaten mit ID `0x0211` (im Paket `11 02`). Die ID gehört dem Chiphersteller **Telink**, nicht Liontron –
  andere Telink-Geräte senden womöglich dieselbe ID. Deshalb zählen nur 27 Byte Nutzdaten mit plausiblen Werten
  (SoC ≤ 100 %, 2–70 V, 2,0–4,0 V je Zelle).
- Name des Geräts = Seriennummer des Akkus.
- Keine Verbindung, kein Passwort, passives Mithören genügt. Der Akku sendet mehrmals je Sekunde.
- Neuere Akku-Firmware sendet zusätzlich einen **BLE5-Rahmen** (≥ 60 Byte, erstes Nutzbyte `0x01`) mit anderem,
  undokumentiertem Aufbau. Wird erkannt und übersprungen.
- Ältere Liontron-Akkus mit JBD-BMS (Verbindung, Dienst `0xFF00`) laufen weiter als „JBD“.

## Aufbau (Nutzdaten ohne die 2 Byte ID, Big Endian)

In der Liontron-Doku zählen die Byte-Nummern **mit** ID, dort also jeweils +2.

| p[] | Inhalt | Umrechnung |
|---|---|---|
| 0–1 | ungenutzt | – |
| 2–3 | „Lock“ | Bedeutung nicht dokumentiert (wird ins Protokoll geschrieben) |
| 4–5 | Spannung + FET | obere 13 Bit × 0,01 V; untere 2 Bit FET-Zustand (Bedeutung der Bits offen) |
| 6–7 | Strom | (roh − 32767) × 0,01 A, + laden / − entladen (Doku: „oder × 0,1 A je nach Skalierung“ – offen) |
| 8–9 | Restkapazität | × 0,01 Ah |
| 10–11 | Nennkapazität | × 0,01 Ah |
| 12 | SoC | Bit 1–7, % |
| 12 Bit 0, 13 Bit 3–7 | Temperatur | 6 Bit (Bit 0 von p[12] ist das oberste), × 2 − 30 °C |
| 13 Bit 0–2 | Zellenzahl | + 1 (1–8) |
| 14–15 | Zyklen | p[14] << 6 \| p[15] >> 2 |
| 16 | ? | nicht genutzt |
| 17–24 | Zellspannungen | je 1 Byte: roh × 10 + 1500 mV (1,50–4,05 V) |
| 25 | BMS-Version | – |
| 26 | Chip-Typ / ADV-Version | – |

## Bekannte Einschränkungen

- **Temperatur im Funk ist fest** (Firmware-Fehler laut Kommentar im Liontron-Treiber: ändert sich nie). Wird daher
  nicht angezeigt, nur ins Protokoll geschrieben. Echte Zelltemperatur nur über eine Verbindung (nicht veröffentlicht).
- FET-Bits und Lock-Feld: Bedeutung offen. Laden/Entladen gelten als erlaubt. Rohwerte stehen im Protokoll
  (Weboberfläche > Akkus > „Protokoll (für die Fehlersuche)“ und Debug-Log), damit Tester sie liefern können.
