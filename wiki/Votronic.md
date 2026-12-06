# ⚡ Votronic

**Einstellungen → Votronic** am Panel und im Editor · Stand: *Beta, ungetestet* · Anbindung: S-BC per Bluetooth oder Display-Link per Kabel

- **Batteriecomputer und Smart Shunt** (Ladezustand, Spannung, Strom, Rest- und Nennkapazität, Starterbatterie),
  **Solarregler SR/MPP** (PV-Leistung, -Spannung, -Strom, Ladephase, Temperatur), **Ladegeräte VBCS/VAC** und
  **Ladebooster VCC** (Spannungen, Ladestrom, Auslastung, Ladephase) – nur Anzeige.
- **Zwei Wege**, einzeln schaltbar und **ab Werk aus** – unter **Einstellungen → Votronic** (Panel und Editor):
  - **Bluetooth Connector S-BC:** einschalten, den gefundenen S-BC antippen (oder die Adresse von Hand eintragen). Erstes
    Koppeln: am S-BC die **Taste kurz drücken**, das Panel koppelt mit der PIN (ab Werk **173928**) – leuchten beide LEDs,
    hat es geklappt. Liefert Batteriecomputer und Solarregler. Die Votronic-App vorher trennen.
  - **Display-Link per Kabel:** die Display-Buchse (RJ11, 6-polig) eines Geräts an eine freie serielle Schnittstelle:
    **Pin 1 TXD → RX-Pin**, **Pin 6 GND → GND**, Pin 3 frei lassen, Pin 2 (VBAT+) nicht zur Versorgung nutzen.
    1000 Baud, nur Empfang. Pegel vorher messen – über 3,3 V einen Spannungsteiler davor.
- Kacheln wie bei Victron: **Votronic Batterie** (Batteriewächter), **Votronic Solar**, **Votronic Ladegerät**,
  **Votronic Ladebooster** – am Panel legt **„Kacheln anlegen“** alles auf einmal an. Serieller Befehl `votronic`.
- Protokoll: [`docs/protokolle/votronic.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/votronic.md).

## Verkabelung (Display-Link)

![Anschlussplan Votronic Display-Link](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/votronic_displaylink.svg)

Belegung der Buchse (Draufsicht): 1 TXD (zum RX des Panels), 2 VBAT+ (nicht zur Versorgung!), 3 frei lassen, 4 GND,
5 RXD, 6 GND. Höchstens 50 mA je Pin. Freie Pins je Panel: [Kabelanschlüsse](Kabelanschluesse).

---

← Zurück zur [Startseite](Home)
