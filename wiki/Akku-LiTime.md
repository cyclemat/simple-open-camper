# 🔋 LiTime / Redodo / PowerQueen

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *von Nutzer getestet (Redodo, LiTime)* · Anbindung: Bluetooth, Verbindung

## Erkennung

- Name „L-12…“, „R-12…“ bzw. „P-12…“ (Buchstabe, Strich, Ziffern) oder Hersteller-ID `0x585A`.

## Einrichten

- Suchen, antippen – keine PIN.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Zelltemperatur, Rest- und Vollkapazität, Schutzmeldungen, Entladungen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Anfrage `00 00 04 01 13 55 AA 17` → Antwort Little Endian: Gesamt-mV u32 @8, Strom mA i32 @48, Zelltemperatur i16 @52, Rest u16/100 Ah @62, Voll u16/100 Ah @64, Schutz u32 @76, Zustand u16 @88, SoC u16 @90, Entladungen u32 @96.

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
