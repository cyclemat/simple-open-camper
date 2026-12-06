# Liontron EKOcast – Akkuwerte in Bluetooth-Werbepaketen

Stand: 2026-12-06 · Umsetzung: `src/bms.cpp` (`lt_parse`, `lt_take`), Typ `BMS_LIONTRON` · *(Beta, an keinem Akku getestet)*

## Quellen

- Liontron: „Documentation for the integration of battery information via the BLE ADV protocol“ (PDF, 2024),
  verlinkt auf liontron.com/ekocast unter „Entwickler“. Beschreibt Spannung, Strom, SoC und Kapazität mit Rechenweg,
  die übrigen Felder nur als Bit-Tabelle.
- Liontron: EKOcast-Treiber für Victron (`venus-data.zip`, gleiche Seite), Datei `lt_ekocast_ble_handler.py`.
  Daraus stammen Temperatur, Zellenzahl, Zyklen, Zellspannungen, Restkapazität und FET-Bits.
- Liontron-Android-App `com.liontron.liontronmulti` 1.6 (Play Store, vom eigenen Handy, mit jadx gelesen): Bedeutung
  von Schutzfeld, FET-Bits, Skalierungsbit, Firmware-Dienstdaten, Verbindungsprotokoll (JBD + eigene `FF AA`-Befehle).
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
| 2–3 | Schutzfeld | Bits wie JBD (s. u.); Bit 14 = eigene PIN gesetzt (bei Firmware G, P, V kein PIN-Bit) |
| 4–5 | Spannung + FET | obere 13 Bit × 0,01 V; Bit 0 Laden erlaubt, Bit 1 Entladen erlaubt |
| 6–7 | Strom | (roh − 32767) × 0,01 A, + laden / − entladen; × 10, wenn p[15] Bit 0 und 1 gesetzt |
| 8–9 | Restkapazität | × 0,01 Ah (× 10 wie beim Strom) |
| 10–11 | Nennkapazität | × 0,01 Ah (× 10 wie beim Strom) |
| 12 | SoC | Bit 1–7, % |
| 12 Bit 0, 13 Bit 3–7 | Temperatur | 6 Bit (Bit 0 von p[12] ist das oberste), × 2 − 30 °C |
| 13 Bit 0–2 | Zellenzahl | + 1 (1–8) |
| 14–15 | Zyklen | p[14] << 6 \| p[15] >> 2; p[15] Bit 0+1 = Skalierung × 10 |
| 16 | ? | nicht genutzt |
| 17–24 | Zellspannungen | je 1 Byte: roh × 10 + 1500 mV (1,50–4,05 V) |
| 25 | BMS-Version | – |
| 26 | ADV-Version / Chip-Typ | Bit 0–3 ADV-Version, Bit 4–6 Chip-Typ |

## Schutzfeld (p[2–3], wie JBD)

| Bit | Bedeutung (Liontron-App) |
|---|---|
| 0 | Zelle zu hoch – laut App „Zellen nicht im Gleichgewicht, kein Grund zur Sorge“ (beim Ausgleichen voller Zellen); App zeigt es nicht als Fehler |
| 1 | Zelle zu tief |
| 2 | Akku zu hoch |
| 3 | Akku zu tief |
| 4, 6 | zu warm (Laden / Entladen) |
| 5, 7 | zu kalt (Laden / Entladen) |
| 8 | Überstrom Laden |
| 9 | Überstrom Entladen |
| 12 | Sperre (Software-Lock der FETs) – App bietet „Akku entsperren“ an |
| 14 | eigene PIN gesetzt (kein Schutzbit; App warnt bei Firmware „F“ ohne eigene PIN) |

Panel: Bits 0–13 als Alarmcode, Bit 0 zählt nicht als Fehler (wie in der App).

## Firmware (Dienstdaten 0x262A)

3 Byte: Buchstabe, Haupt-, Unterversion. Bekannt aus der App: „F“ (70) mit PIN-Funktion, „B“ (66) = noch die
Grund-Firmware – App: „Es gibt eine andere Firmware, bitte LIONFlash erneut benutzen“. Bei „G“, „P“, „V“ (71, 80, 86)
ist Bit 14 des Schutzfelds kein PIN-Bit. Das Panel schreibt die Firmware ins Protokoll.

## Verbindung (nur zum Verständnis, Panel nutzt sie bei EKOcast nicht)

- Dienst `FF00`, Notify `FF01`, Schreiben `FF02` – wie JBD. Ältere Liontron ohne EKOcast-Daten verbindet die App
  dauerhaft und fragt JBD ab: `DD A5 03 00 FF FD 77` (Grundwerte, alle 0,5 s), `DD A5 04 00 FF FC 77` (Zellen),
  `DD A5 05 00 FF FB 77` (Name/Version), `DD A5 00 00 00 00 77`. Entsperren bei alten: `DD 5A E1 02 00 00 FF 1D 77`
  (MOS beide an).
- Eigene Befehle `FF AA CMD LEN DATEN SUM` (SUM = Summe ab CMD, & 0xFF): `FF AA 14 00 14` Bluetooth-Version,
  `FF AA 0D 04 <PIN 4 Byte BE> SUM` PIN setzen (Antwort `FF AA 0D 00 0D`), Entsperren bei EKOcast: `FF AA 23 00 23`,
  nach 2 s `FF AA 03 00 03`.
- **EKOcast-Akkus liest die App (Android 1.6) nur aus den Werbepaketen.** Sie verbindet sich nur, wenn etwas zu schreiben
  ist (PIN setzen, Entsperren) und bleibt dann verbunden, solange sie im Vordergrund ist (onPause trennt). Während
  einer Verbindung sendet der Akku laut Liontron keine Werbepakete – dann bekommen Panel und Cerbo nichts.

## Bekannte Einschränkungen

- **Temperatur im Funk ist fest** (Firmware-Fehler laut Kommentar im Liontron-Treiber: ändert sich nie). Wird daher
  nicht angezeigt, nur ins Protokoll geschrieben. Echte Zelltemperatur nur über eine Verbindung (nicht veröffentlicht).
- Schutzbits, FET-Bits und Skalierung stammen aus der Liontron-App, nicht aus einer Liontron-Doku; an einem echten
  Akku noch nicht geprüft. Rohwerte stehen weiter im Protokoll (Weboberfläche > Akkus > „Protokoll (für die
  Fehlersuche)“ und Debug-Log).
- Zyklen: Die App maskiert sie mit `& 255` (vermutlich ein Fehler der App); das Panel nicht.
