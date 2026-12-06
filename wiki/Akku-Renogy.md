# 🔋 Renogy

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: Bluetooth, Verbindung

## Erkennung

- **Akku mit eigenem Bluetooth:** „RNGRBP…“, „RNGC…“ oder Hersteller-ID `0xE14C` („Pro“), „RNGPRO…“.
- **Am BT-1/BT-2-Modul:** „BT-TH-…“ – der Name sagt nicht, was dahinter hängt; die erste Verbindung klärt es (Akku, Laderegler, DC-DC-Lader) und merkt es sich.
- **Weitere Geräte:** Wechselrichter „RNGRIU…“/„BTRIC…“, Smart Shunt 300 „RTMSHUNT…“.

## Einrichten

- Suchen, antippen – keine PIN.

## Angezeigte Werte

- **Akku:** Ladezustand, Spannung, Strom, Kapazität, Zyklen, Temperaturen, Alarme, Zellspannungen.
- **Laderegler** (Rover/Wanderer/Adventurer), **DC-DC-Lader** (DCC/RBC), **Wechselrichter**, **Smart Shunt 300**: eigene Kacheln, nur lesen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Antworten auf `FFF1` (Dienst `FFF0`), Anfragen auf `FFD1` (Dienst `FFD0`).
- Akku (Modbus): alt an Adresse `0x30`, „Pro“ an `0xFF` (sonst die andere probieren). `0x13B2` ×7 = Strom/Spannung/Ladung/Kapazität/Zyklen, `0x1388` ×34 = Zellen/Temperaturen, `0x13EC` ×8 = Alarme und Schalter.
- Smart Shunt 300: Werte kommen von selbst (Notify `C411`), Rahmen ab `42 57 01 19`.

## Quellen

- [cyrils/renogy-bt](https://github.com/cyrils/renogy-bt) (GPL-3.0, nur Protokollwissen / protocol knowledge only)
- [IAmTheMitchell/renogy-ble](https://github.com/IAmTheMitchell/renogy-ble) (Apache-2.0)
- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
