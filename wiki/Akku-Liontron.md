# 🔋 Liontron

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: Bluetooth, nur mithören (EKOcast) · ältere: JBD

## Erkennung

- **Mit EKOcast:** Herstellerdaten mit ID `0x0211` (Telink) und plausiblen Akku-Werten. Name = Seriennummer des Akkus.
- **Ohne EKOcast (ältere Akkus):** JBD-BMS, laufen als [JBD](Akku-JBD).

## Einrichten

- Der Akku muss einmal mit der **EKOcast-Firmware** versehen sein (über Liontron).
- Suchen, antippen – keine Verbindung, kein Passwort. Reichweite laut Liontron etwa 5–10 m.

## Angezeigte Werte

- Ladezustand, Spannung, Strom, Leistung, Restzeit, Kapazität, Zyklen, Zellspannungen, Lade-/Entladefreigabe, Schutzmeldungen (Alarmcode).
- **Keine Temperatur** – der Akku sendet im Funk nur einen festen Wert.

## Besonderheiten

- **Liontron-App:** Die Android-App (Version 1.6) stört beim bloßen Anschauen nicht, sie liest dann ebenfalls nur mit. Setzt man darin aber die PIN oder entsperrt den Akku, verbindet sie sich – solange sie dann offen ist, sendet der Akku nichts. Andere Versionen (z. B. iPhone) sind nicht geprüft – im Zweifel die App schließen.
- Panel und Cerbo GX mit Liontrons EKOcast-Treiber können **gleichzeitig** mitlesen.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Herstellerdaten `11 02` + 27 Byte, Big Endian: Schutzbits (wie JBD, Bit 14 = eigene PIN), Spannung (13 Bit × 0,01 V) mit FET-Bits, Strom (roh − 32767) × 0,01 A, Rest-/Nennkapazität × 0,01 Ah (× 10 bei gesetztem Skalierungsbit), SoC, Zellenzahl, Zyklen, Zellspannungen (je Byte × 10 + 1500 mV), BMS-Version, Chip-Typ.
- Dienstdaten `0x262A`: Firmware-Stand. Neuere Firmware sendet zusätzlich einen BLE5-Rahmen (nicht ausgewertet, auch nicht von Liontron).
- Alles im Detail: [`docs/protokolle/liontron_ekocast.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/liontron_ekocast.md)

## Quellen

- Liontron: BLE-ADV-Dokumentation und EKOcast-Treiber für Victron (liontron.com/ekocast) / documentation and driver
- Liontron-Android-App 1.6 (nur Protokollwissen / protocol knowledge only)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
