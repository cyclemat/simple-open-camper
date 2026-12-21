# 🔋 JBD / Xiaoxiang

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *von Nutzer getestet (Supervolt Polar)* · Anbindung: Bluetooth, Verbindung · auch RS485

## Erkennung

- Bluetooth-Dienst `FF00` oder Name „JBD…“, „SP…“/„DP…“ mit Ziffern, „xiaoxiang“.
- Varianten mit Dienst `FFF0` (z. B. DH04) bzw. `FFE0` werden ebenfalls versucht.
- **Berger LFP** (Name „11608…“/„BER11608…“, ab 0.2.31, Beta): Dienst `FFF0` mit vertauschten Kanälen –
  siehe [Berger](Akku-Berger).
- Steckt in vielen Akkus anderer Marken – auch in älteren [Liontron](Akku-Liontron) und in [CS-BATTERIES](Akku-CS-BATTERIES).
- **Supervolt Polar**: läuft als JBD – von einem Nutzer getestet.
- **Overkill Solar** (BMS und Akkus, App „Overkill Solar BMS“): das ist ein JBD-BMS und läuft als JBD – wird am Dienst
  `FF00` erkannt; sonst in der [Bluetooth-Suche](Bluetooth-Suche) von Hand „JBD“ zuordnen. Mit einem Overkill-Gerät
  noch nicht getestet – Rückmeldungen willkommen.

## Einrichten

- Suchen, antippen. Hat der Akku in seiner App ein Passwort, ins Feld „PIN / Passwort“.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Rest-/Nennkapazität, Zyklen, Temperaturen, Lade-/Entladefreigabe, Schutzmeldungen (Alarmcode), Zellspannungen.

## Besonderheiten

- Auch **per RS485-Kabel**: [Akku am RS485-Kabel](Akku-RS485).

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Dienst `FF00`, Notify `FF01`, Schreiben `FF02`.
- Rahmen: `DD CMD STATUS LEN DATEN SUM(2, BE) 77`, SUM = `0x10000` − Summe(STATUS…DATEN).
- Grundwerte: `DD A5 03 00 FF FD 77` → Spannung u16/100, Strom s16/100 (+ laden), Rest u16/100 Ah, Nenn u16/100 Ah, Zyklen, Datum, Ausgleich (2×2), Schutz u16, Version, SoC, FET (Bit 0 Laden, Bit 1 Entladen), Zellen, NTC-Anzahl, NTC u16 in 0,1 K.
- Zellspannungen: `DD A5 04 00 FF FC 77` → je Zelle u16 mV.

## Quellen

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
