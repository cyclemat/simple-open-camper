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
- **Weg B ist nur Mitschnitt** (Modell `BMS_TBS` „Enerdrive / TBS Dashboard"): Paketformat offen, kein öffentliches
  Projekt. Das Panel hört am Dienst `65333333-…` zu und schreibt das Empfangene als Hex ins Debug-Log – **kein
  Werte-Parser** (keine erfundenen Werte). Arbeitsnotizen privat unter `C:\zp\_fremd\apk neu\Enerdrive\`.

## Datenmodell Weg B (bekannt, Byte-Positionen offen)

Aus den .NET-Metadaten der App (`SPN_…`-Felder): je Batteriebank Spannung/Strom/Leistung, Ah/Kapazität, SoC/SoH,
Temperatur, Restlaufzeit, Ladephase, Alarme; DC-Eingang; Geräteinfo (Seriennummer, Firmware); Summenzähler
(Ah/kWh geladen/entnommen, Zyklen); Historie (`DataDump_…`). Breiten der Felder bekannt, **Positionen im Paket nur per
Mitschnitt**. Welches Merkmal schreibt (`CA101`/`CA102`) ist offen.

## Mitschnitt → Nachbau (Weg B)

1. Gerät im Panel als „Enerdrive / TBS Dashboard" hinzufügen, Original-App schließen (nur eine BLE-Verbindung).
2. Serieller Befehl **`tbs`** (schaltet Debug-Log an). Das Panel verbindet alle ~20 s kurz, hört am Dienst
   `65333333-…` zu und schreibt das Empfangene als Hex-Zeile `TBS <- <hex>`.
3. Zusätzlich mit der Original-App einen **HCI-Snoop-Mitschnitt** machen (Android-Entwickleroptionen →
   „Bluetooth-HCI-Snoop-Log"), dabei Status/Historie/Einstellungen öffnen und die angezeigten Werte notieren.
4. Beides einsenden; aus Writes (Anfragen) und Notifications (Antworten) das Paketformat herleiten, dann Treiber in
   `bms.cpp` (Branch `BMS_TBS`) ergänzen.

## Quellen

- App „ePRO Battery Monitor" 2.2.2 (`com.enerdrive.dashboardmobile`, Xamarin) – eigene Auswertung der Metadaten.
- [TBS QuickLink to Bluetooth kit](https://tbs-electronics.nl/product/quicklink-to-bluetooth-kit/)
- [cruscio/renogy-bt](https://github.com/cruscio/renogy-bt) – UUIDs `ffd1`/`fff1`, Modbus-Beispielframe (Weg A).
