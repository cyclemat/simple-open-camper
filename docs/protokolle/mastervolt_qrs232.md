# Mastervolt Mass Combi – serieller Anschluss QRS232 (MasterAdjust)

Stand: *Beta, an keinem Gerät getestet.* Umsetzung: `src/masscombi.cpp` (nur lesen).

Quellen: öffentliche Forenbeiträge (Panbo, EEVblog) und das Projekt
[clickworkorange/node-red-contrib-mass-combi](https://github.com/clickworkorange/node-red-contrib-mass-combi)
(ohne Lizenz – nur Protokollwissen, eigene Umsetzung). Alles stammt aus Mitschnitten an **einem** Gerätetyp
(Mass Combi 12/2200-100, 230 V). Andere Mass-Geräte: nicht belegt.

## Anschluss

- 19200 Baud, 8N1, 5 V TTL, nicht invertiert. Buchse RJ12 („QRS232“).
- Belegung laut Tabelle im Handbuch des PC-Link (Geräteseite): Pin 3 TxD, Pin 4 RxD, Pin 5 Masse, Rest unbelegt.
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

Das Gerät sendet nur auf Anfrage.

## Was das Panel fragt

| Register | Inhalt | Wert 1 | Wert 2 |
|---|---|---|---|
| `24` | Batterie | Spannung ÷ 100 V | Strom ÷ 10 A (Vorzeichen nicht belegt) |
| `37` | Netz-Eingang | Spannung in V | Strom ÷ 10 A |
| `38` | Ausgang | Spannung in V | Strom ÷ 10 A |
| `25` | Anzeige-LEDs der Fernbedienung | siehe unten | |

Register `25`: Byte 3 Bit 7 = Lader an, Bit 0 = Störung Lader, Bits 1–5 = Lastbalken (16/24/28/30/31 = 5/25/50/75/100 %);
Byte 4 Bit 1 = Wechselrichter an, Bit 2 = Störung Wechselrichter, Bits 4–7 = Ladephase (0/8 Bulk, C/E Absorption,
F Float) bzw. im Wechselrichterbetrieb der Batteriebalken; Byte 5 Bit 6 = Alarm; Byte 6 Bit 0 = 0, wenn Landstrom anliegt.

Das Panel sendet ausschließlich diese vier Anfragen (alle 5 s) – der Code kann kein anderes Register senden.

## Bewusst weggelassen

Schalten von Lader und Wechselrichter, die Landstromgrenze und alle Einstellregister (Ladespannungen, Abschaltgrenzen):
Das ändert Schutzfunktionen bzw. schaltet am Gerät. Nicht eingebaut und hier nicht beschrieben. Achtung für eigene
Versuche: Mindestens ein Register schaltet bei **jeder** Übertragung – nicht blind alle Register abfragen.
