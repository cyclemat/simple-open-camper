# ⚡ Mastervolt Mass Combi (seriell)

**Einstellungen → Sensoren → Mastervolt Mass Combi am seriellen Anschluss** · Stand: *Beta, an keinem Gerät getestet* ·
Anbindung: serieller Anschluss QRS232 (RJ12) · seit 0.2.55

Ältere Mastervolt **Mass Combi** haben keinen MasterBus, sondern eine serielle Buchse („QRS232“), an die sonst die
Fernbedienung oder der PC-Link kommt. Das Panel kann dort die Messwerte lesen.

> Neuere Geräte mit MasterBus (CombiMaster, ChargeMaster Plus …): siehe [Mastervolt MasterBus](Fahrzeug-Mastervolt-MasterBus).

## Was geht

| Wert | |
|---|---|
| Batteriespannung, Ladestrom | ja (der Strom nur beim Laden, im Wechselrichterbetrieb 0) |
| Netz-Eingang: Spannung, Strom | ja |
| Ausgang: Spannung, Strom | ja |
| Landstrom da, Lader an, Wechselrichter an, Störung | ja (aus den Anzeige-LEDs der Fernbedienung) |
| Ladephase (Bulk / Absorption / Float), Last in Stufen | ja (aus den Anzeige-LEDs) |

Die Werte stehen in der Geräteliste unter **„Mass Combi“**.

**Ab Werk nur lesen** – das Panel fragt dann ausschließlich vier Messwert-Register ab. Schalten geht nur mit dem
eigenen Schalter „Steuern erlauben“ (siehe [Steuern](#steuern-beta)). Einstellungen wie Ladespannungen ändert das
Panel nie.

**Belegt ist das Protokoll nur am Mass Combi 12/2200-100 (230 V).** Andere Mass Combi sollten gleich arbeiten, das ist
aber nicht geprüft. Mass-Ladegeräte und Mass-Sine-Wechselrichter: unbekannt.

## Anschluss

Die Buchse arbeitet mit **5 V** und ihre Masse ist **Batterie-Minus**. Deshalb:

- **Galvanisch getrennter Pegelwandler ist Pflicht** (z. B. ein ADuM1201-Modul): eine Seite an die Buchse (5 V),
  die andere ans Panel (3,3 V). Ohne Trennung können über die Masse hohe Ausgleichsströme fließen und Panel,
  Mass Combi oder einen angeschlossenen PC beschädigen.
- Kabel: 6-poliges Telefonkabel mit RJ12-Stecker. Das Original-Kabel von Mastervolt ist **gekreuzt (1 auf 6)** –
  die Pin-Nummern unten gelten an der Buchse des Mass Combi; am anderen Stecker eines gekreuzten Kabels sind es 4 / 3 / 2.
- An die Buchse „QRS232“ gehört laut Hersteller nur **ein** Bedienteil (Remote APC, Masterlink MICC oder
  MasterBus-Combi-Interface). Steckt dort schon eines, das Panel nur über ein Y-Stück anhängen und „Nur mithören“
  einschalten.

| RJ12-Pin (laut Handbuch des PC-Link) | Signal | Wohin |
|---|---|---|
| 3 | Gerät sendet (TxD) | über den Pegelwandler an den **RX**-Pin des Panels |
| 4 | Gerät empfängt (RxD) | über den Pegelwandler an den **TX**-Pin des Panels |
| 5 | Masse | Masse der Geräteseite des Pegelwandlers |
| 1, 2, 6 | unbelegt bzw. je nach Baujahr Versorgung | nicht ans Panel |

> ⚠️ **Vor dem Anschließen alle Pins messen.** Zählrichtung der Pins und ein möglicher Versorgungspin (eine Quelle
> nennt 12 V) sind nicht sicher belegt. Masse: Durchgang zu Batterie-Minus. Sendeleitung des Geräts: dauerhaft etwa
> 5 V. Liegt irgendwo mehr als 5 V an: diesen Pin nicht verwenden.

## Einrichten

1. **Einstellungen → Sensoren** → Abschnitt „Mastervolt Mass Combi am seriellen Anschluss“.
2. Schnittstelle, RX- und TX-Pin eintragen und speichern.
3. **„Mass Combi lesen“** einschalten. Nach einigen Sekunden steht unter „Stand“ **„Empfängt“**.
4. Hängt gleichzeitig eine Fernbedienung oder ein PC an derselben Leitung, **„Nur mithören“** einschalten – das Panel
   sendet dann nichts und liest nur die Antworten mit, die das Gerät dem anderen gibt.

## Steuern *(Beta)*

Ab Werk liest das Panel nur. Mit **„Steuern erlauben“** (eigener Schalter, ab Werk aus, mit Rückfrage) erscheinen in
der Geräteliste unter „Mass Combi“ zusätzlich:

- **Lader** und **Wechselrichter** als Schalter (Ausschalten fragt am Panel nach),
- **Landstromgrenze** als Zahl (2 bis 25 A).

Das sind dieselben Schalter wie an der Original-Fernbedienung; die Schutzfunktionen des Geräts bleiben aktiv.
Ladespannungen und andere Einstellungen ändert das Panel nie. „Steuern erlauben“ geht nicht zusammen mit
„Nur mithören“ – hängt schon ein Bedienteil (APC, MICC, Combi-Interface) an der Buchse, bleibt das Panel beim Mithören.

## Wenn etwas nicht geht

| Anzeige | Bedeutung |
|---|---|
| „Keine Antwort vom Gerät“ | Hauptschalter auf „Off“ oder auf „Ch.“ ohne Landstrom (dann schaltet das Gerät die Schnittstelle ab – normal), RX/TX vertauscht, Pegelwandler nicht versorgt, falscher Pin an der Buchse |
| Werte unplausibel | bitte melden – die Ausgabe des seriellen Befehls `masscombi` zeigt die Rohantworten |
| gar nichts | seriell `masscombi mithoeren` gibt 30 s lang jedes empfangene Byte aus |

Rückmeldungen von echten Geräten sind sehr willkommen (Gerätetyp und die Ausgabe von `masscombi`).

Protokoll: [docs/protokolle/mastervolt_qrs232.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/mastervolt_qrs232.md).
