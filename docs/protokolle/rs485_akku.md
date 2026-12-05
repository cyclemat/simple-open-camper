# Akku am RS485-Kabel – JBD, Daly, JK

Stand: 2026-12-05 · Umsetzung: `src/bms_wire.cpp` (Rahmen bauen/auswerten), `src/rs485.cpp` (`bw_task`, Modus
`RS485_M_BMS`), `src/bms.cpp` (`bms_wire_feed`, Typ `BMS_RS485`) · Schalter `BMS_RS485_ON` (wirkt nur mit
`WITH_RS485` und `WITH_BMS`) · *(Beta, an keinem Akku getestet)*

Protokollwissen aus mr-manuel/venus-os_dbus-serialbattery (AGPL-3.0) – eigene Umsetzung, kein Code übernommen.

## Ablauf

- Ein RS485-Anschluss im Modus **„Akku (BMS)“** (Weboberfläche, **RS485 / CAN**) startet den Task `rs485bms`.
- Ohne bekanntes Protokoll probiert er reihum JBD (9600), Daly (9600) und JK (115200) – ist eine feste Baudrate
  eingestellt, nur mit dieser. Findet er nichts, wartet er 5 s und sucht erneut.
- Danach Abfrage alle 5 s, jede 3. Abfrage mit Zellspannungen (JBD, Daly) bzw. Nennkapazität (Daly). JK liefert
  alles in einer Antwort. Nach 4 Abfragen ohne Antwort beginnt die Suche neu.
- Je Anschluss **ein** Akku. Platzhalter statt MAC: `rs485-batt-bus-01` bzw. `-02` (17 Zeichen wie eine MAC).
  Eingerichtet wird er über die normale Akku-Suche (Fundliste „Akku an RS485“).
- Echo eines Wandlers ohne Echo-Unterdrückung schadet nicht: Die Auswertung sucht den Antwortrahmen.
- Es wird nur gelesen, nie geschaltet oder eingestellt.

## JBD / Xiaoxiang / LLT

- 9600 Baud 8N1, gleiche Rahmen wie per Bluetooth.
- Anfrage `DD A5 <reg> 00 <prüfsumme u16> 77`, Prüfsumme = 0x10000 − (reg + Länge) → Register 0x03
  `DD A5 03 00 FF FD 77`, Register 0x04 `DD A5 04 00 FF FC 77`.
- Antwort `DD <reg> <status 00> <len> <daten> <prüfsumme u16> 77`, Prüfsumme = 0x10000 − Summe(status, len, daten).
- Register 0x03 (Big Endian): V u16/100, A s16/100 (+ laden), Rest u16/100 Ah, Nenn u16/100 Ah, Zyklen u16,
  Datum, Balance 2×u16, Schutz u16 (Byte 16), Version, SoC (Byte 19), FET (Byte 20, Bit 0 Laden, Bit 1 Entladen),
  Zellenzahl, Anzahl NTC (Byte 22), je NTC u16 in 0,1 K. Temperatur = Mittel der NTC.
- Register 0x04: je Zelle u16 mV.

## Daly (UART / RS485-Adapter)

- 9600 Baud 8N1. Vor jeder Anfrage 20 ms Pause (sonst antwortet der Daly oft nicht).
- Anfrage 13 Byte: `A5 40 <cmd> 08` + 8 × `AA` (Füllbytes helfen dem UART des Daly) + Summe der Bytes 0..11.
- Antwort 13 Byte: `A5 01 <cmd> 08` + 8 Datenbytes + Summe. 0x95 schickt mehrere solche Sätze hintereinander.
- 0x90: V u16/10, (Sammelspannung), Strom u16 mit Nullpunkt 30000 in 0,1 A (Rohwert unter 30000 = Laden, wie
  serialbattery), SoC u16/10.
- 0x93: Zustand (0 Ruhe, 1 Laden, 2 Entladen – setzt das Vorzeichen des Stroms), Lade-FET, Entlade-FET, Zyklen u8,
  Restkapazität mAh u32.
- 0x92: höchste Temperatur −40, Fühler, niedrigste −40, Fühler. 0x98: 7 Byte Fehlerbits.
- 0x94: Zellenzahl, Fühlerzahl, Lader, Last, Zustand, Zyklen u16. 0x50: Nennkapazität mAh u32.
- 0x95: ⌈Zellen/3⌉ Sätze, je Satznummer (ab 1) + 3 × u16 mV. Fehlt ein Satz, werden keine Zellwerte übernommen.

## JK-BMS (RS485 / GPS-Anschluss, Protokoll „4E 57“)

- 115200 Baud 8N1.
- Anfrage „alles lesen“ (21 Byte): `4E 57 00 13 00 00 00 00 06 03 00 00 00 00 00 00 68 00 00 01 29`
  (Prüfsumme u32 = Summe aller Bytes davor).
- Antwort: `4E 57`, Länge u16 (ab dem Längenfeld, Gesamtlänge = Länge + 2), …, `68` an Position −5, Prüfsumme: die
  letzten 2 Byte = Summe aller Bytes außer den letzten 4. Nutzdaten ab Byte 10 bis Länge − 7.
- Werte als Kennung + Wert, an festen Abständen (cbc = Zahl der Zellbytes aus Kennung 0x79):
  0x79 Zellen (1 + cbc, je Nummer + u16 mV) · 0x80 MOS-Temperatur (cbc + 3) · 0x81/0x82 Akku-Temperatur
  (cbc + 6 / + 9; Wert ≤ 100 = °C, sonst 100 − Wert) · 0x83 V/100 (cbc + 12) · 0x84 Strom (cbc + 15; Bit 15 =
  Laden, Betrag in 0,01 A) · 0x85 SoC (cbc + 18) · 0x87 Zyklen (cbc + 22) · 0x8B Schutzbits (cbc + 33, Bit 0 nur
  Hinweis) · 0x8C Zustand (cbc + 36, Bit 0 Laden, Bit 1 Entladen) · 0xAA Nennkapazität u32 Ah (cbc + 121).

## Offen

- An keinem Akku getestet. Am unsichersten: Vorzeichen des Daly-Stroms (wird über den Zustand aus 0x93
  abgesichert) und die Strom-Kodierung neuerer JK-Firmware.
- Daly mit Modbus-Protokoll (neuere „Smart BMS“ am RS485) und JK-Modbus (neue JK-B…-Inverter-BMS) fehlen noch.
- Mehrere Akkus an einem Kabel (Daly-Adressen, JK-Inverter-BMS-Adressen) fehlen noch.
