# 🔋 CTEK Battery Sense

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: Bluetooth, Verbindung
mit Freischaltung · nur lesen

Der **CTEK Battery Sense** ist ein kleiner 12-V-Batteriewächter, der an den Batteriepolen hängt und **Spannung** und
**Temperatur** misst. Simple Open Camper verbindet sich kurz per Bluetooth, liest die Werte und trennt wieder (damit
das Gerät seine eigene Aufzeichnung weiterführen kann).

## Erkennung

- Das Gerät wirbt als **`CTEK`** mit einer eigenen Service-UUID und wird in der **[Bluetooth-Suche](Bluetooth-Suche)**
  von selbst erkannt.
- Nicht dabei? Dann steht es unter „Nicht erkannte Bluetooth-Geräte in der Nähe" – von Hand als „CTEK Battery Sense"
  hinzufügen.
- Nur das Modell **40-149** (Plattform CTEK1088) ist berücksichtigt. Andere CTEK-Produkte sprechen ein anderes
  Protokoll und funktionieren nicht.

## Aufkleber-Code eintragen (wichtig)

Zum Auslesen braucht das Gerät eine **Freischaltung** mit dem **Code vom Aufkleber** (bzw. Barcode) des Geräts – das
ist die „Sender-ID". Ohne diesen Code liefert der CTEK keine Werte.

1. Den Code vom Aufkleber ablesen (11 oder 16 Zeichen, z. B. `40149A00W0000000`).
2. Beim Gerät ins Feld **„PIN"** eintragen (Panel oder Weboberfläche).

Danach koppelt sich das Panel beim ersten Mal mit dem CTEK (Just Works) und liest die Werte.

## Angezeigte Werte

- **Spannung** und **Temperatur** (gemessen).
- **Ladezustand** – nur grob **aus der Spannung geschätzt** (die CTEK-App rechnet ihn aus der aufgezeichneten
  Historie; beim Laden/Entladen weicht der Schätzwert ab).
- Kachel aufs Panel ziehen; **lange drücken** öffnet das Fenster mit den Werten. Am Panel und an einem
  [Satelliten](Satelliten) gleich.

## Hinweise

- **Eine Verbindung zur Zeit:** Die Original-App und das Panel können nicht gleichzeitig verbunden sein.
- Solange jemand verbunden ist, schreibt der CTEK seine Historie nicht mit – das Panel verbindet deshalb nur kurz
  (etwa alle 20 s), liest und trennt.
- Die **Historie** (Ringpuffer) holt das Panel (v1) noch nicht ab – nur die aktuellen Live-Werte.

## Protokoll

*Technik für Entwickler und Neugierige – eigene Umsetzung, kein fremder Code übernommen.*

- Freischaltung: `MD5(fester 16-Byte-Salt + Aufkleber-Code)` auf das Unlock-Merkmal, dann BLE-Verschlüsselung.
- Spannung: 2 Byte Little Endian / 2048 = V. Temperatur: 1 Byte signed / 2 = °C.
- Alles im Detail: [`docs/protokolle/ctek_battery_sense.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ctek_battery_sense.md)

## Quellen

- [dtech77pl/esphome-ctek-battery-sense](https://github.com/dtech77pl/esphome-ctek-battery-sense) (MIT, nur Protokollwissen / protocol knowledge only)
- [Danw33/py-ctek-battery-sense](https://github.com/Danw33/py-ctek-battery-sense) (Apache-2.0, nur Protokollwissen / protocol knowledge only)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
