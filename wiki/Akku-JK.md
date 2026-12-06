# 🔋 JK-BMS

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Teststand offen – Rückmeldungen willkommen* · Anbindung: Bluetooth, Verbindung · auch RS485

## Erkennung

- Name beginnt mit „JK“ (z. B. „JK-B2A24S…“, „JK_…“).

## Einrichten

- Suchen, antippen. Bluetooth-PIN des BMS bei Bedarf ins Feld „PIN / Passwort“.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Temperaturen, Zyklen, Zellspannungen.

## Besonderheiten

- Auch **per RS485-Kabel**: [Akku am RS485-Kabel](Akku-RS485).

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- JK02: Geräteinfo (`0x97`) und Zelldaten (`0x96`) anfordern, dann kommt der 300-Byte-Rahmen.
- Rahmen `55 AA EB 90 TYP …`, 300 Byte, Byte 299 = Summe der Bytes 0…298 (unteres Byte). TYP 2 = Zelldaten, 3 = Geräteinfo (Firmware ab Byte 30).
- Ab Firmware 11 Aufbau für 32 Zellen, sonst 24; ohne Info an Byte 287 erkannt.

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
