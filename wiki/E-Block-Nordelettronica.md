# 🔌 Nordelettronica (NE185 / NE355 mit Bedienteil NE187, NE334, NE274)

**Einstellungen → RS485** (Editor: Reiter RS485 / CAN) · Stand: *Beta, an keinem Fahrzeug getestet* · Anbindung:
RS485-Kabel (38400 Baud) · seit 0.2.28

Viele italienische Reisemobile (Laika, Rimor, Elnagh, McLouis, Mobilvetta, Roller Team …) haben einen Elektroblock
von **Nordelettronica** (NE185, NE355 …) mit einem Bedienteil an der Wand (NE187, NE334, NE274). Beide reden über
eine RS485-Leitung. Das Panel hört dort mit und zeigt die Werte an.

## Was geht

| Wert | in der Geräteliste unter „RS485“ |
|---|---|
| Frischwasser | Tank, Stufen 0/25/50/75/100 % (bzw. 0/33/67/100 % mit 3 Sonden) |
| Grauwasser | Tank, nur leer (0 %) oder voll (100 %) |
| Aufbau- und Starterbatterie | Spannung (0,1 V genau) |
| Landstrom (230 V) | an/aus |
| Licht innen, Licht außen, Wasserpumpe | Schalter (Zustand; schalten nur mit „Schalten erlauben“) |

Nicht auf der Leitung: Innen-/Außentemperatur, Ladestrom, Solar (hängen bei Nordelettronica nicht am Bus).

Alle Werte gibt es als einzelne Kacheln und zusammen auf der **ganzen Seite „E-Block“** (Editor → Seite →
*Ganze Seite: E-Block*), siehe [E-Blocks](E-Blocks).

## Anschluss

![Nordelettronica am RS485-Wandler](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/eblock_nordelettronica.svg)

Ein **TTL-RS485-Wandler** am Panel (wie bei [RS485](RS485)), seine Klemmen **A**, **B** und **GND** an die
**4-polige Leitung** zwischen Elektroblock und Bedienteil (z. B. mit einem Abzweig oder an den Klemmen des
Steckers):

| Ader (kann abweichen!) | Bedeutung | Wandler |
|---|---|---|
| Pin 1 braun | +12 V | **nicht anschließen** |
| Pin 2 grün | B | **B** |
| Pin 3 gelb | A | **A** |
| Pin 4 weiß | Masse | **GND** |

- Vorher mit dem Messgerät prüfen: zwischen Pin 1 und Pin 4 liegen bei eingeschaltetem Bedienteil etwa 12 V.
- **Keinen 120-Ω-Widerstand** zusätzlich einsetzen; Bedienteil und Elektroblock schließen die Leitung schon ab.
- Kommen keine Daten: **A und B tauschen**.
- Stecker am Elektroblock: Lumberg 3114 04 (Kontakte 3111 03 L).

## Einrichten

1. Editor → **RS485** → Anschluss einschalten, Modus **„Nordelettronica (NE185/NE355, Beta)“**, Schnittstelle und
   Pins des Wandlers.
2. Baudrate auf **Vorgabe (38400)** lassen.
3. Optionen:
   - **Schalten erlauben (Licht, Pumpe):** ab Werk aus – dann sendet das Panel nie etwas. Eingeschaltet schaltet es
     Licht und Pumpe (Umschaltbefehle, direkt nach einer Antwort des Elektroblocks); ist das Bedienteil aus, fragt das
     Panel den Elektroblock selbst ab (alle 0,1 s).
   - **Batterien vertauscht (NE355):** wenn Aufbau- und Starterbatterie vertauscht angezeigt werden.
   - **Frischwasser mit 3 Sonden:** für Tanks mit drei statt vier Stufen.
4. Die Zeile „Stand“ zeigt „Nordelettronica verbunden (hört mit)“. Danach die Werte aus der Geräteliste („RS485“)
   aufs Panel ziehen.

## Bedienteil ersetzen (ohne NE187)

Das Panel kann das Bedienteil auch ganz ersetzen – dann fragt es den Elektroblock selbst ab:

- **„Schalten erlauben“ einschalten** – nur dann sendet das Panel. Schweigt die Leitung 3 s, fragt es selbst ab.
- **Vorspannung nachrüsten:** Die Widerstände dafür sitzen im Bedienteil. Ohne sie „schwebt“ die Leitung und der
  Elektroblock hört nichts. Üblich: **A über ca. 680 Ω an +5 V**, **B über ca. 680 Ω an Masse** (Bezug +5 V, **nicht**
  12 V). Viele RS485-Wandler haben solche Widerstände schon (meist 10–20 kΩ – reicht oft nicht, dann zusätzlich
  680 Ω). 120 Ω zwischen A und B sind meist nicht nötig.
- **Kaltstart:** Nach dem Anklemmen der Batterie schweigt der Elektroblock, bis jemand abfragt – die CHECK-Taste des
  Bedienteils macht nichts anderes. Das Panel weckt ihn also einfach durch seine Abfragen.
- Quelle: [Ehuntabi/nordelettronica-ne185-rs485](https://github.com/Ehuntabi/nordelettronica-ne185-rs485#9-replacing-the-panel-with-your-own-mcu--checklist)
  (an echter Hardware geprüft, dort ersetzt ein ESP32-P4 das Bedienteil).

## Gut zu wissen

- Licht und Pumpe kennen nur **Umschalten** – das Panel schickt den Befehl nur, wenn der gemeldete Zustand nicht dem
  gewünschten entspricht. Gleichzeitiges Drücken am Bedienteil kann sich überschneiden.
- Protokollwissen aus [Ehuntabi/nordelettronica-ne185-rs485](https://github.com/Ehuntabi/nordelettronica-ne185-rs485)
  (CC0), [class142/ne-rs485](https://github.com/class142/ne-rs485) und [Smando87/ne274](https://github.com/Smando87/ne274)
  (ohne Lizenz, nur Wissen übernommen), eigene Umsetzung:
  [docs/protokolle/nordelettronica_rs485.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/nordelettronica_rs485.md).
- Das NE334 (älteres Bedienteil mit eigener Antwort) wird noch nicht ausgewertet.

---

← [E-Blocks](E-Blocks) · [Startseite](Home) · 🇬🇧 [English](EN-E-Block-Nordelettronica)
