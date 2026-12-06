# ⚡ Allpowers

**Einstellungen → [Power Stations](Power-Stations)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: Bluetooth, Verbindung

## Erkennung

- „ALLPOWERS“ im Namen.

## Einrichten

- Suchen, antippen – keine PIN.

## Angezeigte Werte

- Ladestand, Leistung rein/raus, Restzeit; **AC- und DC-Ausgang schaltbar**.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Dienst `FFF0`, Werte kommen von selbst auf `FFF1`: [7] Schalter-Bits, [8] SoC, [9…10] W rein, [11…12] W raus, [13…14] Restzeit min.
- Schalten über `FFF2`: `A5 65 00 B1 01 01 00 <Bits: 0 DC, 1 AC, 5 Licht> <Prüfwert>`.

## Quellen

- [madninjaskillz/allpowers-ble](https://github.com/madninjaskillz/allpowers-ble) (MIT)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Power Stations](Power-Stations)
