# 🔋 Renogy

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *DC-DC-Lader mit MPPT, Smart Shunt und LiFePO4-Akkus getestet (2026-12-18), übrige Geräte Beta* · Anbindung: Bluetooth, Verbindung

> ✅ **Getestet (2026-12-18):** Renogy **DC-DC-Lader mit MPPT**, **Smart Shunt** und **LiFePO4-Akkus** laufen an
> echter Hardware. Laderegler (Rover/Wanderer/Adventurer), Wechselrichter und die übrigen Modelle sind noch ungetestet.

## Erkennung

- **Akku mit eigenem Bluetooth:** „RNGRBP…“, „RNGC…“ oder Hersteller-ID `0xE14C` („Pro“), „RNGPRO…“.
- **Am BT-1/BT-2-Modul:** „BT-TH-…“ – der Name sagt nicht, was dahinter hängt; die erste Verbindung klärt es (Akku, Laderegler, DC-DC-Lader) und merkt es sich.
- **Laderegler und DC-DC-Lader mit eigenem Bluetooth** *(seit 0.2.33)*: „RNGRCC…“, „RNGRCB…“, „RNGP2830…“, REGO;
  alle „RNGRBC…“ gelten als DC-DC-Lader.
- **Weitere Geräte:** Wechselrichter „RNGRIU…“/„BTRIC…“ (am BT-1/BT-2 ohne Modellantwort wird ein Wechselrichter
  gesucht), Smart Shunt 300 „RTMSHUNT…“, **Smart Shunt 500** „RNGSHUNT500…“ *(seit 0.2.33)*.
- **Power Stations** (Renogy 500, PEX): eigene Seite [Renogy-Power-Stations](PS-Renogy).

## Einrichten

- Suchen, antippen – keine PIN.

## Angezeigte Werte

- **Akku:** Ladezustand, Spannung, Strom, Kapazität, Zyklen, Temperaturen, Alarme, Zellspannungen.
- **Laderegler** (Rover/Wanderer/Adventurer), **DC-DC-Lader** (DCC/RBC), **Wechselrichter**, **Smart Shunt 300**: eigene Kacheln, nur lesen.
- Laderegler zeigen die Ladephase (Bulk, Absorption, Ausgleich, Erhaltung …), DC-DC-Lader mit MPPT die Ladeleistung.
- **Smart Shunt 500:** Spannung, Strom, Ladestand, Kapazität, Temperatur, Zyklen (Batteriewächter).
- **Unbekanntes Renogy-Gerät?** Verbinden, dann über USB im seriellen Monitor `renogy scan` eingeben – das Panel
  liest die Register roh ins Protokoll. Das Protokoll mit einem [Issue](https://github.com/cyclemat/simple-open-camper/issues)
  schicken.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Antworten auf `FFF1` (Dienst `FFF0`), Anfragen auf `FFD1` (Dienst `FFD0`).
- Akku (Modbus): alt an Adresse `0x30`, „Pro“ an `0xFF` (sonst die andere probieren). `0x13B2` ×7 = Strom/Spannung/Ladung/Kapazität/Zyklen, `0x1388` ×34 = Zellen/Temperaturen, `0x13EC` ×8 = Alarme und Schalter.
- Smart Shunt 300: Werte kommen von selbst (Notify `C411`), Rahmen ab `42 57 01 19`.
- Smart Shunt 500 (Modbus an `0xFF`): `0x1000` Spannung, `0x1001/02` Strom, `0x2019` Kapazität/Ladestand.
- Feldbelegung der neuen Geräte aus der Renogy-App (eigene Umsetzung).

## Quellen

- [cyrils/renogy-bt](https://github.com/cyrils/renogy-bt) (GPL-3.0, nur Protokollwissen / protocol knowledge only)
- [IAmTheMitchell/renogy-ble](https://github.com/IAmTheMitchell/renogy-ble) (Apache-2.0)
- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
