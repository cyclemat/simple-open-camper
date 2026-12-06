# 🔋 Daly / Bulltron

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Teststand offen – Rückmeldungen willkommen* · Anbindung: Bluetooth, Verbindung · auch RS485

## Erkennung

- Name „DL-…“, „DL“/„JHB“ im Namen oder Daly-Hersteller-ID (`0x102`, `0x104`, `0x107`, `0x302`, `0x303`, `0x402`).
- Bulltron verbaut Daly-BMS.

## Einrichten

- Suchen, antippen – keine Kopplung nötig.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Temperatur, Zyklen, Zellspannungen.

## Besonderheiten

- Auch **per RS485-Kabel**: [Akku am RS485-Kabel](Akku-RS485).

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Dienst `FFF0`, Antworten `FFF1` (Notify), Anfragen `FFF2`. Ohne Kopplung.
- Modbus-RTU: `D2 03 LEN DATEN CRClo CRChi`, CRC-16/Modbus (Start `0xFFFF`, Polynom `0xA001`).
- Zweite Variante `0x81` (Antwort `0x51`): 64 Register ab 0 und 62 ab `0x41`.

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
