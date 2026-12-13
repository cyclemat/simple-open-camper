# Enerdrive ePRO / TBS Dashboard — BLE (öffentliche Kurzfassung)

App **„ePRO Battery Monitor"** von Enerdrive = **TBS Electronics „Dashboard Mobile"** im Enerdrive-Gewand. Sie
bedient zwei Gerätefamilien über **zwei Wege**:

- **Weg A — Omnicharge Solar (MPPT-Laderegler):** BT-1-Schema wie Renogy (Dienst `FFD0`, Schreiben `FFD1`, Dienst
  `FFF0`, Notify `FFF1`) mit **Modbus RTU**. Die App-Metadaten nennen das Enum `SRNEDeviceType { MC24, MC48 }`, und die
  Register entsprechen **exakt der SRNE/Rover-Karte** (Live `0x0100`–`0x0121`, Einstellungen `E002`–`E014`, Summen
  `0x0115`–`0x011F`). Der Testrahmen `FF 03 01 00 00 22 D1 F1` liest `0x0100`–`0x0121`.
- **Weg B — QuickLink-Geräte:** TBS-eigener Dienst `65333333-A115-11E2-9E9A-0800200CA100` (Merkmale `…CA101`/`…CA102`)
  mit „DataDump"-Paketen (J1939-Begrifflichkeit: PGN/SPN/NAME, mit Byte-Stuffing). Betrifft **ePRO Plus**,
  **Expert Modular**, **Omnicharge2**, **Omnicharge DC** über den QuickLink-to-Bluetooth-Dongle (Art. 5092230).

## Stand in Simple Open Camper

- **Weg A ist bereits abgedeckt:** Unser Renogy-Treiber (Modell „Renogy Laderegler", `BMS_RENOGY_SOLAR`) spricht genau
  dieses Modbus-Schema. Eine **TBS Omnicharge Solar** wird darum **von Hand als „Renogy Laderegler" hinzugefügt** – kein
  eigener Treiber nötig. (Automatische Erkennung greift nicht, weil TBS keinen `BT-TH-…`-Namen hat.)
- **Weg B ist umgesetzt** (Modell `BMS_TBS` „Enerdrive / TBS Dashboard", Beta, an keinem Gerät getestet): das Panel
  verbindet kurz am Dienst `65333333-…`, sendet NAME-Request + „alles senden" und wertet die Live-PGNs aus. Nur Lesen –
  **keine** Reset-/Installer-Lock-/Schreib-Befehle (Sicherheitsregel). Das QuickLink-Format ist aus der dekompilierten
  App bekannt; Simple Open Camper nutzt davon **nur das Protokollwissen** und eine **eigene Umsetzung** (`bms.cpp`,
  Namespace `tbsq`) – der dekompilierte Header der App wird **nicht** übernommen (liegt privat unter
  `C:\zp\_fremd\apk neu\Enerdrive\`).

## QuickLink-Rahmen (Weg B)

```
AA | SRC | DST | PGN_lo | PGN_hi | LEN | DATEN[LEN] | CHK | 99
```

- `AA` Anfang, `99` Ende, `A9` Escape (folgendes Byte XOR `0x20`).
- `SRC` = `0xFD` (App), `DST` = `0x00`. PGN 16 Bit Little Endian; Werte ≥ `0xF000` liegen auf Datenseite 1 (`+0x10000`).
- `CHK` = Zweierkomplement der 8-Bit-Summe `SRC…DATA` (Summe `SRC…CHK` = 0). Mehrbytewerte Little Endian.
- Begriffe aus SAE J1939 / NMEA 2000: `0xEA00` Request, `0xEE00` Address Claim (NAME), `0xE800` ACK.

Ablauf: verbinden → NAME-Request (PGN 59904, `00 EE 00`) → Address Claim (60928, Geräte-ID) → „alles senden" (neue
Firmware PGN 61184 ohne Daten, alte Expert-Modular-FW ≤ 105 PGN 126979 mit `8× FF`) → Gerät sendet laufend die
Live-PGNs.

Ausgewertete Live-PGNs (je Bank `+10`: 127000/127010/127020):

| PGN | Inhalt |
|---|---|
| 127000 | Spannung `D2–3` ×0,01 V · Strom `D4–6` ×0,01 − 80000 A · Temp `D7` ×0,5 − 40 °C (`FE/FF` kein Fühler) |
| 127002 | SOC `D2–3` ×0,01 % · SOH `D4–5` ×0,01 % · Restlaufzeit `D6–7` min |
| 127008 | Kapazität `D4–5` |
| 60928 | Geräte-ID `(D6–7) & 0x1FFF` |
| 126994 | aktive Fehler: `D0` Anzahl, `D1…` Codes |

Noch nicht ausgewertet (später, Dump-Blöcke): Leistung/Ah (127001), Ladephase (127006), DC-Eingang (127100),
Historie/Einstellungen über die Dump-PGNs, Zyklenzähler.

## Offen / Prüfen am Gerät

- Welche der beiden Merkmale (`…CA101`/`…CA102`) schreibt und welche meldet (wir abonnieren beide und schreiben auf ein
  schreibbares, bevorzugt `…CA101`).
- ePRO Plus: eigene Geräte-ID? Dump-Auswertung bisher nur Expert Modular (ID 2596).
- Fester BLE-Namenspräfix der Dongles (derzeit nur von Hand hinzufügbar).
- Zeigt die Kachel keine/falsche Werte: serieller Befehl `tbs` (Roh-Hex ins Log) und HCI-Snoop der App einsenden.

## Quellen

- App „ePRO Battery Monitor" 2.2.2 (`com.enerdrive.dashboardmobile`, Xamarin) – Klasse `QuickLinkEncoderDecoder` mit
  ILSpy dekompiliert (vom Nutzer); daraus **nur das Protokollwissen**, **eigene Umsetzung** in `bms.cpp` (`tbsq`). Der
  dekompilierte Header wird nicht übernommen (liegt privat).
- [TBS QuickLink to Bluetooth kit](https://tbs-electronics.nl/product/quicklink-to-bluetooth-kit/)
- [cruscio/renogy-bt](https://github.com/cruscio/renogy-bt) – UUIDs `ffd1`/`fff1`, Modbus-Beispielframe (Weg A).
