# 🔋 Vatrer

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: Bluetooth, Verbindung

## Erkennung

- 15-stelliger Name aus Datum und Typ (z. B. „2403151280100A1“) mit Nordic-UART-Dienst.

## Einrichten

- Suchen, antippen – keine PIN.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Temperaturen, Schalter, Alarme, Zellspannungen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Nordic UART: Dienst `6e400001-…`, Notify `6e400003-…`, Schreiben `6e400002-…`.
- Modbus, Gerät `0x02`: `0x00` ×20 = Werte, `0x34` ×18 = Temperaturen/Schalter/Alarme.

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
