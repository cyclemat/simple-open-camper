# Mastervolt Mass Combi – serieller Anschluss QRS232 (MasterAdjust)

Stand: *Beta, an keinem Gerät getestet.* Umsetzung: `src/masscombi.cpp` (nur lesen).

Quellen: öffentliche Forenbeiträge (Panbo, EEVblog) und das Projekt
[clickworkorange/node-red-contrib-mass-combi](https://github.com/clickworkorange/node-red-contrib-mass-combi)
(ohne Lizenz – nur Protokollwissen, eigene Umsetzung). Alles stammt aus Mitschnitten an **einem** Gerätetyp
(Mass Combi 12/2200-100, 230 V). Andere Mass-Geräte: nicht belegt.

## Anschluss

- 19200 Baud, 8N1, 5 V TTL, nicht invertiert. Buchse RJ12 („QRS232“).
- Belegung laut Tabelle im Handbuch des PC-Link (Geräteseite): Pin 3 TxD, Pin 4 RxD, Pin 5 Masse, Rest unbelegt.
  Das Original-Kabel ist laut Hersteller 6-adrig und **gekreuzt (1 auf 6)** – am anderen Stecker eines solchen Kabels
  liegen die Signale also auf 4 / 3 / 2.
  Zählrichtung und ein möglicher Versorgungspin (eine Quelle nennt 12 V) sind **nicht sicher** – vor dem Anschließen
  alle Pins messen.
- Die Masse der Buchse ist Batterie-Minus. Galvanische Trennung (z. B. ADuM1201) verwenden.

## Rahmen

Immer 9 Byte, Prüfsumme = Summe der Bytes 0–7 modulo 256.

| | 0 | 1 | 2 | 3–4 | 5–6 | 7 | 8 |
|---|---|---|---|---|---|---|---|
| Anfrage | `C1` | `F0` | Register | `00 00` | `00 00` | `01` (lesen) | Summe |
| Antwort | `F0` | `C1` | Register | Wert 1 (low, high) | Wert 2 (low, high) | – | Summe |

Beispiel: `C1 F0 24 00 00 00 00 01 D6`.

Das Gerät sendet nur auf Anfrage. Steht der Hauptschalter auf „Off“ oder auf „Ch.“ ohne Landstrom, ist die
Schnittstelle laut Hersteller abgeschaltet – keine Antwort ist dann kein Fehler. An die Buchse gehört laut Hersteller
immer nur **ein** Abfrager (Remote APC, Masterlink MICC oder MasterBus-Combi-Interface); steckt dort schon eines,
liest das Panel nur mit („Nur mithören“).

## Was das Panel fragt

| Register | Inhalt | Wert 1 | Wert 2 |
|---|---|---|---|
| `24` | Batterie | Spannung ÷ 100 V | Ladestrom ÷ 10 A (ohne Vorzeichen; im Wechselrichterbetrieb 0) |
| `37` | Netz-Eingang | Spannung in V | Strom ÷ 10 A |
| `38` | Ausgang | Spannung in V | Strom ÷ 10 A |
| `25` | Anzeige-LEDs der Fernbedienung | siehe unten | |

Register `25`: Byte 3 Bits 7–6 = Betriebsart (11 Laden, 01 Lader und Wechselrichter aus, 00 Wechselrichter), Bits 1–5
= Lastbalken (16/24/28/30/31 = 5/25/50/75/100 %), Bit 0 = Störung; Byte 4 unteres Halbbyte 1 = lädt, 3 =
Wechselrichterbetrieb (Bit 1 = Wechselrichter an, Bit 2 = Störung Wechselrichter), oberes Halbbyte = Ladephase
(0/8 Bulk, C/E Absorption, F Float) bzw. im Wechselrichterbetrieb der Batteriebalken; Byte 5 Bit 6 = Alarm;
Byte 6 **nur Bit 0** auswerten: 0 = Landstrom liegt an (die übrigen Bits wechseln, z. B. `20`/`25`/`35`).

Beispiele aus einem veröffentlichten Mitschnitt (Prüfsummen nachgerechnet):

| Antwort | Bedeutung |
|---|---|
| `F0 C1 24 49 05 35 00 00 58` | 13,53 V, 5,3 A Ladestrom |
| `F0 C1 37 F7 00 14 00 00 F3` | Eingang 247 V, 2,0 A |
| `F0 C1 38 F8 00 04 00 00 E5` | Ausgang 248 V, 0,4 A |
| `F0 C1 25 E0 F1 00 20 00 C7` | Lader an, Last 5 %, Float, Landstrom da |

Quellen: EEVblog-Forum „Need help decoding RS232 data from Mastervolt inverter/charger“ (2021), Panbo-Kommentare
(2021, 2026), Handbücher Mass Combi (2015), MasterBus-Combi-Interface 77030475, PC-Link 21730100.

Ab Werk sendet das Panel ausschließlich diese vier Anfragen (alle 5 s).

## Steuern (nur mit „Steuern erlauben“)

Dieselben Schalter wie an der Original-Fernbedienung (Remote APC). Erst mit dem eigenen Schalter „Steuern erlauben“
(ab Werk aus, nicht zusammen mit „Nur mithören“) liest das Panel zusätzlich:

| Register | Inhalt |
|---|---|
| `47` | Landstromgrenze: Byte 3 ÷ 10 A |
| `48` | Schaltzustand: Byte 3 = `00` beide an, `02` nur Wechselrichter, `04` nur Lader, `06` beide aus |

Schalten: Register `32`, Byte 3 = Landstromgrenze × 10 A, Byte 4 = Schaltzustand wie oben, Byte 7 = `00`
(so sendet es auch die Original-Software). Die Antwort trägt den Zustand in Byte 7 zurück. **Achtung:** `32` wirkt bei
**jeder** Übertragung – deshalb sendet das Panel es nur auf Befehl und immer mit dem eben gelesenen Ist-Zustand
(fehlt der oder ist er unplausibel, sendet es nichts). `47`/`48` sind nur aus einer Quelle belegt.

## Bewusst weggelassen

Alle Einstellregister (Ladespannungen, Ladezeiten, Abschaltgrenzen): Das ändert Schutzfunktionen. Nicht eingebaut und
hier nicht beschrieben. Für eigene Versuche: nicht blind alle Register abfragen – mindestens eines schaltet.
