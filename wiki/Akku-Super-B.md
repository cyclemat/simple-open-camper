# 🔋 Super B

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: Bluetooth, Verbindung mit Kopplung

## Erkennung

- Name mit „Epsilon“, „Super B“ bzw. „SuperB“ oder Super-B-Dienst; neuere **Epsilon V2** an der Hersteller-ID `0x50BE`.

## Einrichten

- Die **Kopplungs-PIN** des Akkus ins Feld „PIN / Passwort“ (App des Herstellers: „Be in Charge“). Das Panel meldet, wenn sie fehlt.

## Angezeigte Werte

- Ladezustand, Gesundheit, Spannung, Strom, Restzeit; bei V2 zusätzlich Zyklen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- **Epsilon (ältere):** Dienst `74b9c2d1-…`, Statuspaket per Notify `6edadbe4-…`: [1] Zustandsbits, [2] SoC, [3] SoH, [4…7] Restzeit s, [8…11] Strom A (Float), [12…15] Spannung V (Float), Big Endian. Entsperren über die Textkonsole `93618162-…`.
- **Epsilon V2:** Dienst `cf9ccdf7-…`, Anfrage `21 54 00` → 24-Byte-Rahmen per Notify: Typ 0 = SoC, Zyklen, SoH, Restzeit; Typ 2 = mA, mV. Abfrage alle 10 s.

## Quellen

- Ältere Akkus: eigene Analyse der App „Be in Charge“ 2.1.1 / own analysis of the app
- Epsilon V2: [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
