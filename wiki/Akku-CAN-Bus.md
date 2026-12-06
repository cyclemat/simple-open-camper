# 🔋 Akku am CAN-Bus

**Einstellungen → [Akkus (BMS)](Akkus)** · Stand: *Beta, an keinem Akku getestet* · Anbindung: CAN-Kabel, alle Hersteller

## Erkennung

- Akkus, die mit dem Wechselrichter per CAN sprechen (Protokoll **Pylontech/SMA/Victron**, 500 kbit/s) – viele LiFePO4-Akkus mit CAN-Anschluss, egal welcher Marke.
- Die Suche schaltet CAN dafür ein (500 kbit/s, nur mithören); der Akku erscheint als „Akku am CAN-Bus“.

## Einrichten

- CAN-Anschluss und Pins je Board: [Board-Infos](Board-Infos); einstellen in der Weboberfläche unter **RS485 / CAN**.
- Ab Werk hört das Panel nur mit: Ein anderes Gerät am Bus (Wechselrichter, Cerbo GX) muss die Nachrichten bestätigen.
- Hängen nur Akku und Panel am Bus: Schalter **„Panel antwortet wie ein Wechselrichter“** einschalten *(Beta)* – dann bestätigt das Panel und sendet jede Sekunde das Lebenszeichen eines Wechselrichters; viele Akkus senden erst damit.

## Angezeigte Werte

- Ladezustand, Gesundheit, Spannung, Strom, Leistung, Temperatur, Lade- und Entladegrenze, Freigaben, Alarme, Hersteller.

## Besonderheiten

- Beim Waveshare 7"/7B legt eingeschaltetes CAN die Buchse „USB“ still (Flashen über „UART“ geht weiter) – dort schaltet die Suche CAN nicht selbst ein.

## Protokoll

*Technik für Entwickler und Neugierige – das Panel ist eine eigene Umsetzung; Quellen siehe unten.*

- `0x351` Lade-/Entladegrenzen, `0x355` SoC/SoH, `0x356` Spannung/Strom/Temperatur, `0x359`/`0x35A` Alarme und Warnungen, `0x35C` Freigaben, `0x35E` Hersteller.
- Antwort wie ein Wechselrichter: `0x305` mit 8 Null-Bytes jede Sekunde.
- Alles im Detail: [`docs/protokolle/can_akku_pylontech.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/can_akku_pylontech.md)

## Quellen

- [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) (AGPL-3.0, nur Protokollwissen / protocol knowledge only)
- [Quellen und Lizenzen](Quellen-und-Lizenzen)

---

← Zurück zu [Akkus (BMS)](Akkus)
