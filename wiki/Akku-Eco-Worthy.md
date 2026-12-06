# 🔋 Eco-Worthy

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: Bluetooth, Verbindung

## Erkennung

- Name „ECO-WORTHY…“ oder „DCHOUSE…“.

## Einrichten

- Suchen, antippen – keine PIN.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Temperaturen, Zellspannungen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Nach zwei Startbefehlen schickt der Akku von selbst die Rahmen `A1` (Werte) und `A2` (Zellen, Temperaturen).
- Jeder Notify ist ein ganzer Rahmen: `A1`/`A2` (Version 1) oder MAC + `A1`/`A2` (Version 2, wird vorne um 2 Byte aufgefüllt); am Ende CRC-16/Modbus, Little Endian.

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
