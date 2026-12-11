# 🔥 Truma Trumatic C – Bedienteil ersetzen (Satellit)

**Satellit → Weboberfläche → Karte „Truma Trumatic C“** · Stand: *Beta, an keiner Heizung getestet* · Anbindung: Kabel
am Bedienteil-Stecker X2 · seit 0.2.37 (Panel **und** Satellit)

Die Gasheizungen **Trumatic C 3402, C 4002, C 6002 und C 6002 EH** haben ein analoges Bedienteil: Schiebeschalter
Winter/Aus/Sommer, Drehknopf für die Raumtemperatur, Schalter Boiler 40/60 °C und drei Kontrolllampen. Ein
[Satellit](Satelliten) (ESP32-C3) ersetzt dieses Bedienteil. Am Panel erscheint dann eine Heizungskachel wie bei der
Truma Combi.

> ⚠️ **Beta, an keiner Heizung getestet.** Die Belegung stammt aus Trumas Unterlage „Trumatic C Bedienteil –
> Schnittstellenbeschreibung“ (34000-10100, Baureihe 2, 10/2006). **Vor dem Anschließen am eigenen Bedienteil
> nachmessen** (siehe unten). Nur spannungslos verdrahten. Die Sicherheitsfunktionen (Flammenüberwachung,
> Überhitzungsschutz) bleiben in der Heizung – der Satellit ersetzt nur Schalter und Drehknopf.

## Was geht

- **Winter** (Heizung + Boiler), **Sommer** (nur Boiler), **Aus** – wie am Schiebeschalter.
- **Raumtemperatur 5–30 °C** in ganzen Grad – wie die Skala des Drehknopfs. Dafür misst du den alten Drehknopf an
  seinen Skalenstrichen 5, 10, 15, 20, 25 und 30 °C; dazwischen rechnet die Firmware.
- **Boiler 40 °C / 60 °C** (Eco / Heiß an der Kachel).
- Anzeige: **Boiler heizt auf** (gelbe Lampe), **Störung** (rot dauerhaft), **Unterspannung** (rot blinkt) und
  ob an X2-4 Spannung ankommt.
- Kein Boost, keine Energieauswahl, keine Raumtemperatur in °C – das kann das analoge Bedienteil auch nicht.
- Nach einem Neustart des Satelliten bleibt die Heizung **aus** (einstellbar: „letzten Zustand wieder einschalten“).
- **Notbetrieb:** altes Bedienteil wieder aufstecken – es funktioniert wie vorher.

## So funktioniert das Original-Bedienteil

![Original-Bedienteil Trumatic C](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/trumac_original.svg)

| X2 | Bedeutung |
|---|---|
| 1 | Masse |
| 2 | gelbe Lampe „Boiler heizt auf“ – die Heizung zieht den Pin nach Masse |
| 3 | rote Lampe „Störung“ – die Heizung legt Spannung an |
| 4 | „Ein“: vom Schalter, in **Sommer und Winter** |
| 5 | Sollwert (Knoten zwischen R7 und R8) |
| 6 | Raumfühler NTC 10 kΩ nach Masse |
| 7 | „Winter“: vom Schalter, **nur im Winter**; speist den Drehknopf-Zweig |
| 8 | Boiler 40/60 °C (R4 + R5 von X2-4) |
| 9, 10 | Versorgung von der Heizung (im Bedienteil gebrückt) |

**Der Schiebeschalter ist zweipolig:** Sommer verbindet X2-9/10 mit X2-4, Winter **zusätzlich** mit X2-7. Winter ist
also „Sommer plus X2-7“ – keine eigene Leitung neben Sommer.

## Vorher messen (am eigenen Bedienteil)

Damit Pin-Nummern und Zählrichtung des Steckers sicher stimmen:

1. **Bedienteil gesteckt, Heizung versorgt:** Spannung gegen **X2-1** messen.
   - Schalter **Aus**: an X2-9/10 liegt Spannung, an X2-4 und X2-7 nicht.
   - **Sommer**: zusätzlich an X2-4.
   - **Winter**: an X2-4 **und** X2-7.
   Spannung an X2-9/10 notieren.
2. **Stecker abgezogen**, am Bedienteil messen:
   - **X2-6 ↔ X2-1:** ca. 10 kΩ bei 25 °C (Raumfühler).
   - **X2-4 ↔ X2-8**, Schalter auf **Aus**: ca. 22,6 kΩ bei 40 °C, ca. 33,1 kΩ bei 60 °C.
   - **X2-7 ↔ X2-5**, Schalter auf **Aus**: Drehknopf nacheinander auf die Striche **5, 10, 15, 20, 25 und 30 °C**
     stellen und jeden Wert notieren (zu erwarten etwa 5,0 bis 9,7 kΩ). Das sind die **Messwerte** für die
     Weboberfläche. Wichtig ist auch, in welche Richtung der Wert steigt – das steht nirgends.

Stimmt etwas nicht mit der Tabelle überein: nicht anschließen, sondern im [Discord](https://discord.gg/wvPvU5Mc6G) bzw. in einem
Issue melden – vermutlich ist dein Bedienteil eine andere Baureihe.

## Ersatz: Heizungsseite

![Ersatz-Bedienteil Heizungsseite](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/trumac_ersatz.svg)

- **Relais K1 „Ein“** (X2-9/10 → X2-4) und **K2 „Winter“** (X2-9/10 → X2-7) ersetzen die beiden Schalterebenen.
  Sommer = nur K1, Winter = K1 + K2.
- **Drehknopf:** fünf Widerstände R11–R15 in Reihe (150 Ω, 300 Ω, 620 Ω, 1,2 kΩ, 2,4 kΩ), jeder von einem PhotoMOS
  (AQY212EH) überbrückbar – 0 bis 4,67 kΩ in Schritten von etwa 150 Ω (≈ 0,8 °C). Dahinter **R7 4,99 kΩ** und
  **R8 14 kΩ** wie im Original. Die Firmware rechnet aus deinen Messwerten den Widerstand für die gewünschte
  Temperatur und wählt die Kombination, die am nächsten liegt.
- **Boiler:** R4 22,6 kΩ + R5 10,5 kΩ zwischen X2-4 und X2-8, PhotoMOS U6 überbrückt R5 → 40 °C.
- **Lampen:** statt der LEDs je ein Optokoppler PC817 mit 2,7 kΩ davor. Gelb wie im Original mit 10 kΩ parallel.
- **Raumfühler:** NTC aus dem alten Bedienteil ausbauen und im Wohnraum an X2-6/X2-1 weiterverwenden.

## Ersatz: ESP-Seite

![Ersatz-Bedienteil ESP-Seite](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/trumac_esp.svg)

| ESP32-C3 Super Mini | an |
|---|---|
| GPIO 3 | Relaismodul IN1 (K1 „Ein“) |
| GPIO 4 | Relaismodul IN2 (K2 „Winter“) |
| GPIO 5 | 330 Ω → U6 (Boiler 40 °C) |
| GPIO 6, 7, 10, 1, 0 | je 330 Ω → U1–U5 (R11–R15 überbrücken) |
| GPIO 2 | U7 Kollektor (Spannung an X2-4) |
| GPIO 21 | U8 Kollektor (gelb) |
| GPIO 20 | U9 Kollektor (rot) |
| 5V / GND | LM2596 (5,0 V), Relaismodul, Emitter der PC817, Pin 2 der AQY212EH |

- GPIO 8, 9, 18, 19 bleiben frei (Boot, LED, USB); GPIO 0 ist beim C3 ein normaler Pin. GPIO 2 und 21 sind beim Start sicher aus, weil K1 dann offen ist.
- Andere Pins gehen auch – sie werden in der Weboberfläche eingetragen.
- Relaismodul nehmen, das sicher mit 3,3 V schaltet (High-Trigger bzw. 3,3-V-Ausführung). Schaltet es bei Low:
  Häkchen „Relaismodul schaltet bei Low“.
- Der ESP bekommt einen eigenen Abgriff vom Bordnetz (1 A Sicherung, 1N5819, LM2596 auf 5,0 V) – nichts von X2.

## Teileliste

| Teil | Anzahl |
|---|---|
| ESP32-C3 Super Mini | 1 |
| 2-Kanal-Relaismodul 5 V (3,3-V-tauglich) | 1 |
| PhotoMOS AQY212EH | 6 |
| Optokoppler PC817 | 3 |
| Widerstände 330 Ω (LED-Vorwiderstände) | 6 |
| R11 150 Ω, R12 300 Ω, R13 620 Ω, R14 1,2 kΩ, R15 2,4 kΩ (1 %) | je 1 |
| R7 4,99 kΩ, R8 14 kΩ, R4 22,6 kΩ, R5 10,5 kΩ (1 %) | je 1 |
| 2,7 kΩ (Lampen), 10 kΩ (parallel zu U8) | 3 + 1 |
| LM2596-Modul, Feinsicherung 1 A, Diode 1N5819 | je 1 |
| Gegenstück zum Stecker X2 bzw. Kabel zur Heizung | – |

## Einrichten

1. Satellit mit Firmware 0.2.37 oder neuer, Panel ebenfalls 0.2.37.
2. Satelliten-Weboberfläche → Karte **„Truma Trumatic C“** → **Trumatic C einschalten**.
3. **„Belegung aus dem Wiki (ESP32-C3 Super Mini)“** – oder eigene GPIOs eintragen.
4. Widerstände **R11–R15** so eintragen, wie bestückt.
5. **Messwerte X2-7 ↔ X2-5 bei 5, 10, 15, 20, 25, 30 °C** vom alten Bedienteil eintragen. Ab Werk stehen dort nur
   geschätzte Werte. Darunter zeigt die Karte, welchen Wert die Kette je Skalenstrich tatsächlich erreicht.
6. **Speichern**.
7. **Ausprobieren, ohne dass X2 gesteckt ist:** Sommer/Winter/Aus drücken, Relais klicken hören, Durchgang
   X2-9/10 → X2-4 bzw. → X2-7 messen; Temperaturen wählen und X2-7 ↔ X2-5 an deiner Platine messen.
8. Erst dann die Heizung anschließen. Am Panel erscheint die Kachel **„Truma“** (Gerät des Satelliten).

## Bedienung am Panel

- **Heizung an** = Winter, **−/+** = Raumtemperatur 5–30 °C.
- **Boiler** Eco = 40 °C, Heiß = 60 °C, Aus. Boiler ohne Heizung = Sommer.
- Im Winter heizt der Boiler immer mit (wie am Original). „Boiler aus“ wirkt erst, wenn die Heizung ausgeht.
- Störung: aus- und wieder einschalten setzt sie zurück (wie am Original).
- Meldung „Keine Spannung an X2-4“: K1 ist zu, aber an X2-4 kommt nichts an – Verdrahtung X2-9/10 prüfen.

## Gut zu wissen

- Die °C sind die Skala des Original-Drehknopfs, kein gemessener Wert: Die Heizung regelt wie vorher über ihren
  NTC-Fühler. Eine Raumtemperatur in °C zeigt die Kachel deshalb nicht an.
- Ohne eigene Messwerte rechnet die Firmware mit einer Schätzung (30 °C = Drehknopf-Widerstand 0) – die Richtung ist
  nicht belegt. Darum unbedingt messen.
- Der Schalter am C 6002 EH für den elektrischen Heizstab gehört nicht zu diesem Bedienteil und wird nicht ersetzt.
- Die Verdrahtung ist ein Vorschlag nach dem Truma-Schaltplan; sie ist noch an keiner Heizung erprobt. Rückmeldungen
  bitte als Issue.

---

← Zurück zu [Heizung](Heizung) · [Satelliten](Satelliten)
