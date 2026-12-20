# ⚡ Mastervolt MasterBus

**Einstellungen → RS485 / CAN → CAN-Bus** · Stand: *Beta, an keinem Mastervolt-Gerät getestet* · Anbindung: CAN-Bus
(250 kbit/s) · seit 0.2.55

Mastervolt verbindet Ladegeräte, Kombigeräte, Batteriemonitore, Lithium-Akkus und die DC-Verteilung über den
**MasterBus**. Das Panel hängt sich als weiterer Teilnehmer an den Bus und zeigt die Messwerte der Geräte in der
Geräteliste unter **„MasterBus“**.

## Was geht

Das Panel braucht keine Liste von Gerätetypen: Jedes MasterBus-Gerät meldet sich selbst und liefert die Namen und
Einheiten seiner Werte mit. Angezeigt wird, was das Gerät auf seinem Reiter **Monitoring** hat – zum Beispiel
Spannung, Strom, Ladezustand, Ladephase, Temperatur, Leistung.

| Art | Geräte, die am MasterBus gesehen wurden (laut Quelle, nicht von uns getestet) |
|---|---|
| Kombigeräte | CombiMaster, Mass Combi Ultra, MCU |
| Ladegeräte | ChargeMaster Plus, Mass Charger MB, Mac Plus |
| Regler | Alpha Pro III, SCM60 |
| Batterie | MLI Ultra, MasterShunt, Batteriemonitor |
| Verteilung | DC Distribution, Digital Input Switch |
| Netz | AC Power Analyser, Trenntransformator |

Jeder Wert wird eine Kachel: Zahlen als Wert, Zustände als An/Aus, Auswahlen (z. B. die Ladephase) als Text.

**Nur lesen.** Das Panel ändert keine Einstellungen der Geräte und schaltet nichts – das würde Ladegrenzen und
Schutzfunktionen berühren und ist bewusst nicht eingebaut.

**Nicht dabei:** reine CZone-/NMEA-2000-Geräte. Ältere Mass Combi ohne MasterBus: siehe
[Mastervolt Mass Combi (seriell)](Fahrzeug-Mastervolt-Mass-Combi).

## Anschluss

Du brauchst einen **CAN-Transceiver** am Panel (bei Boards mit eingebautem CAN-Anschluss ist er schon da) und ein
Netzwerkkabel mit RJ45-Stecker für eine freie MasterBus-Buchse.

| RJ45-Pin | Signal | Ans Panel |
|---|---|---|
| 3 | CAN-L | CAN-L des Transceivers |
| 6 | CAN-H | CAN-H des Transceivers |
| 5 | Masse | Masse |
| 4 | +12 V (Busversorgung) | **nicht** anschließen |

> ⚠️ **Vor dem Anschließen nachmessen.** Auf dem Stecker liegen 12 V. Die Belegung stammt aus einem fremden Projekt
> und ist von uns nicht nachgemessen. Zwischen Pin 4 und Pin 5 müssen etwa 12 V liegen, CAN-H und CAN-L liegen in
> Ruhe beide bei rund 2,5 V. Passt das nicht, nicht anschließen.

- Der MasterBus braucht an **beiden Enden** einen Abschluss (120 Ω). Das Panel am besten in die Mitte hängen und
  den Abschlusswiderstand am Transceiver weglassen; sitzt das Panel am Ende der Kette, gehört der Abschluss dorthin.
- Empfohlen ist ein **galvanisch getrennter** Transceiver: Der Bus führt 12 V, und Masseschleifen zwischen
  Bordnetz und Panel können stören oder Schaden anrichten.

## Einrichten

1. **Einstellungen → RS485 / CAN → CAN-Bus** einschalten und die Pins des Transceivers eintragen.
2. **„MasterBus-Geräte mitlesen“** einschalten. Die Bitrate wird auf 250 kbit/s gestellt; RV-C, NMEA 2000 und
   Swift / Sterling gehen dabei aus (je CAN-Bus geht nur ein Protokoll).
3. In der Zeile **„Stand“** steht nach wenigen Sekunden, wie viele Geräte sich melden.
4. **„Geräte abfragen (Panel sendet)“** einschalten. Erst dann liest das Panel die Werte: MasterBus-Geräte schicken
   Messwerte nur auf Anfrage.
5. Das Einlesen dauert je Gerät einige Sekunden bis etwa eine Minute (die Namen kommen in Stücken zu vier Zeichen).
   Danach stehen die Werte in der Geräteliste unter „MasterBus“.

## Was das Panel auf dem Bus sendet

- Anfragen an die Geräte (Namen, Felder, Werte) – dieselben, die auch ein Mastervolt-Bedienpanel stellt.
- Wenn **kein** Bedienpanel (EasyView, SmartRemote …) am Bus ist: jede Sekunde das Lebenszeichen des Bus-Masters,
  damit die Geräte antworten. Ist ein Bedienpanel da, lässt das Panel das bleiben.
- Sonst nichts. Keine Einstellungen, keine Schaltbefehle.

## Wenn etwas nicht geht

| Anzeige | Bedeutung |
|---|---|
| „Noch kein Gerät gehört“ | Verdrahtung prüfen (CAN-H/CAN-L vertauscht?), Abschluss, Bitrate 250 kbit/s |
| Geräte werden gehört, aber keine Werte | „Geräte abfragen (Panel sendet)“ ist noch aus |
| Werte fehlen bei einem Gerät | seriell `masterbus` eingeben – zeigt je Gerät, was eingelesen wurde |
| Kacheln zeigen nach einem Gerätetausch falsche Werte | seriell `masterbus neu` – vergibt die Nummern der Werte neu |

Rückmeldungen von echten Anlagen sind sehr willkommen: Die Ausgabe von `masterbus` (serieller Monitor oder
Debug-Log) hilft am meisten.

Protokoll: [docs/protokolle/mastervolt_masterbus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/mastervolt_masterbus.md).
Das Protokollwissen stammt aus dem Projekt [keesverruijt/masterbus](https://github.com/keesverruijt/masterbus)
(Apache-2.0).
