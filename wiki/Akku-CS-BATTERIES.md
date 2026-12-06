# 🔋 CS-BATTERIES

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: Bluetooth, Verbindung mit Anmeldung

## Erkennung

- Wie [JBD](Akku-JBD) (Dienst `FF00`/`FFE0`); die Anmeldung erkennt das Panel selbst.

## Einrichten

- Die Anmeldung der App „CS-BATTERIES Smart Connect“ erledigt das Panel selbst.
- Hat der Besitzer in der App ein **eigenes Passwort** (6 Zeichen) gesetzt, dieses ins Feld „PIN / Passwort“ eintragen. Das Panel meldet, wenn es fehlt.

## Angezeigte Werte

- Wie JBD: Ladezustand, Spannung, Strom, Temperaturen, Zyklen, Lade-/Entladefreigabe, Zellspannungen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- JBD-Protokoll (siehe [JBD](Akku-JBD)) mit vorgeschalteter Anmeldung `FF AA CMD 07 K0…K5 81 SUM`.
- `Ki = (MAC[i] ^ Zeichen[i]) + 0x81` (MAC in Schreibreihenfolge), SUM = Summe Byte 2…10 (unteres Byte).
- CMD `0x21` = App-Schlüssel (fest in der App), `0x18` = Benutzerpasswort. Antwort `FF AA CMD LEN STATUS …`, Status 0 = angenommen.

## Quellen

- Eigene Analyse der App „CS-BATTERIES Smart Connect“ 2.3 / own analysis of the app
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
