# 🔋 WattCycle

*Seit 0.2.39 – von einem Nutzer an einem 314-Ah-Akku bestätigt (Dezember 2026).*

**Für:** WattCycle-LiFePO4-Akkus mit Bluetooth (App „WattCycle“). Sie melden sich meist als **„WT…“**, manche als
**„XDZN…“**.

## Einrichten

- **Akkus suchen** (Editor → Bluetooth-Suche bzw. am Panel Einstellungen → Akkus (BMS) → Suchen). Das Panel erkennt den
  Akku an den Herstellerdaten bzw. am Namen. Dann antippen bzw. **Hinzufügen**.
- Die App „WattCycle“ am Handy vorher schließen – der Akku spricht nur mit einem Gerät.
- Kein Passwort und keine Kopplung nötig.
- Steht er nur unter „Andere Bluetooth-Geräte in der Nähe“: dort als **„WattCycle“** auswählen und hinzufügen.
- Manche WattCycle-Akkus haben ein **JBD-BMS** im Inneren (Bluetooth-Dienst `FF00`). Die laufen als
  [JBD](Akku-JBD). Meldet das Protokoll „Dienst FF00 vorhanden“, den Akku entfernen und von Hand als **JBD** hinzufügen.

## Angezeigte Werte

- Ladezustand, Spannung, Strom (laden/entladen), Temperatur (Zellfühler), Zyklen, Nennkapazität, Gesundheit (SoH, wenn
  der Akku sie liefert).
- Alle Zellspannungen.
- Lade- und Entlade-MOSFET (an/aus) und Alarme (Schutzabschaltungen, Fehler).
- Firmware und Seriennummer (einmal nach dem Verbinden).
- **Nur lesen** – am Akku wird nichts geschaltet oder eingestellt.

## Wenn keine Werte kommen

- Beim ersten Verbinden probiert das Panel mehrere Schreibweisen durch (das dauert bis zu ~15 s) und merkt sich die
  passende. Im Protokoll steht dann „WattCycle antwortet auf Kopf …“.
- [Debug-Log einschalten](Fehlersuche) (Editor → Einstellungen → Info), ein paar Minuten warten, das Log herunterladen
  und im [Discord](https://discord.gg/wvPvU5Mc6G) schicken. Das Protokoll der Bluetooth-Suche zeigt außerdem, was
  gesendet und empfangen wurde. Hilfreich ist auch ein Bild aus **nRF Connect** (Name, Dienste, Herstellerdaten „RAW“).

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung.*

- Dienst `FFF0`, Notify `FFF1`, Schreiben `FFF2`; vorher `HiLink` an `FFFA`. Rahmen `7E 00 01 03 <Register> 00 00 <CRC> 0D`,
  CRC-16/Modbus. Register 140 = Werte, 141 = Status/MOSFET/Alarme, 146 = Produktinfo.
- Einzelheiten:
  [docs/protokolle/wattcycle.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/wattcycle.md).

## Quellen

- Protokollwissen aus der Hersteller-App „WattCycle“ (nicht frei lizenziert) und dem Projekt
  [frabnet/esphome-wattcycle-ble](https://github.com/frabnet/esphome-wattcycle-ble) (ohne Lizenz) – nur Wissen, eigene
  Umsetzung.
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
