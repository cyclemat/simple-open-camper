# ⚡ BrightEMS (Fossibot, AFERIY, Sydpower, ABOK)

**Einstellungen → [Power Stations](Power-Stations)** · Stand: *Beta, an keinem Gerät getestet* · Anbindung: Bluetooth, Verbindung

## Erkennung

- Alle Power Stations mit der App **BrightEMS**: Fossibot F2400/F3600 (Pro), AFERIY P210/P310, Sydpower N052/N066, ABOK Ark.
- Name „FOSSIBOT…“, „SYDPOWER…“, „AFERIY…“, „POWER-…“ bzw. Bluetooth-Dienst `A002`.

## Einrichten

- Suchen, antippen. Wird sie nicht erkannt: im Editor (Reiter Akkus → Suchen) unter „Andere Bluetooth-Geräte in der Nähe“ von Hand **BrightEMS** wählen.

## Angezeigte Werte

- Ladestand, Leistung rein (AC, DC, gesamt) und raus, Restzeit; **AC- und DC-Ausgang schaltbar**.

## Besonderheiten

- Für die Fehlersuche schreibt das Panel bei eingeschaltetem Debug-Log jede Abfrage und die Register ins Log.
- **AFERIY P300** *(ab 0.2.29, Beta)*: meldet die Ausgangsleistung nicht in Register 20, sondern die DC-Leistung in
  Register 39 (W) und 8 (0,1 W). Das Panel nimmt sie, wenn Register 20 leer ist und beide zusammenpassen. Wo die
  AC-Ausgangsleistung steht, ist noch offen (Log mit AC-Verbraucher bekannter Leistung hilft).

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- Dienst `A002`, Schreiben `C304` (ohne Bestätigung), Antworten per Notify `C305` (in Stücken).
- Anfrage 8 Byte: `11 <Fn> <Register 2> <Anzahl bzw. Wert 2> <CRC-16/Modbus>`; Fn `04` = Statusregister lesen (0…79), Fn `06` = Register schreiben.
- Statusregister: 3 AC rein W, 4 DC rein W, 6 rein gesamt W, 20 raus gesamt W, 41 Schalterbits (9 USB, 10 DC, 11 AC, 12 Licht), 56 Ladezustand × 0,1 %, 58 Minuten bis voll, 59 Minuten bis leer. Schalten: 24 USB, 25 DC, 26 AC, 27 Licht.

## Quellen

- [Ylianst/ESP-FBot](https://github.com/Ylianst/ESP-FBot) (Apache-2.0)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Power Stations](Power-Stations)
