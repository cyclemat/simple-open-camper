# 🔋 ANT

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: Bluetooth, Verbindung

## Erkennung

- Name „ANT-BLE…“ (z. B. „ANT-BLE24…“, „ANT-BLE3…“).

## Einrichten

- Suchen, antippen, fertig – keine PIN.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Leistung, Temperaturen, Zellspannungen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Rahmen: `7E A1 TYP ADR(2) LEN DATEN CRC(2) AA 55` – CRC-16/Modbus über TYP…DATEN, Little Endian.
- Status anfordern: `7E A1 01 0000 BE CRC AA 55`, Antwort Typ `0x11`; Werte hinter Zellen und Temperaturen.

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
