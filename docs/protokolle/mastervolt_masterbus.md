# Mastervolt MasterBus (CAN)

Stand: *Beta, an keinem Mastervolt-Gerät getestet.* Umsetzung: `src/masterbus.cpp` (lesen; schalten nur mit eigenem
Schalter, ab Werk aus).

Quelle des Protokollwissens: [keesverruijt/masterbus](https://github.com/keesverruijt/masterbus) (Apache-2.0),
`docs/PROTOCOL.md` und `HARDWARE.md`. Dort am echten Bus gemessen und gegen die Hersteller-Bibliothek abgeglichen.
Eigene Umsetzung, kein Code übernommen. Ein zweites Projekt (pmarches/masterbus-esp32, GPL-3.0) wurde nur als
Bestätigung gelesen.

## Bus

- CAN, **250 kbit/s**, 29-Bit-Kennungen, jede Nachricht ein Rahmen (höchstens 8 Byte). Nicht NMEA 2000, nicht J1939.
- Stecker RJ45. Belegung laut Quelle: Pin 3 CAN-L, Pin 6 CAN-H, Pin 5 Masse, Pin 4 +12 V (Busversorgung).
  **Vor dem Anschließen nachmessen** – auf dem Stecker liegen 12 V, und die Quellen sind sich bei der Belegung nicht
  in allen Punkten einig.
- 120 Ω an beiden Enden des Busses.

## Kennung

`Kennung = Klasse << 24 | Adresse` (Klasse 5 Bit, Adresse 24 Bit). Die Adresse eines Geräts ist ab Werk fest:
Bits 22–18 Produktklasse, Bits 17–0 aus der Seriennummer. Bit 23 („obere Hälfte“) unterscheidet zwei Arten von
Nachrichten an dasselbe Gerät.

| Klasse | Bedeutung |
|---|---|
| 04 | Gerät meldet sich (8 Byte, von selbst, alle ein bis zwei Sekunden; Byte 0 = Gerätefamilie) |
| 05 | Lebenszeichen des Bus-Masters (0 Byte) |
| 07 → 06 | Eigenschaften und Texte |
| 19 → 09, 11 = gibt es nicht | Gruppen des Reiters *Monitoring* |
| 18 → 08, 10 = gibt es nicht, an Adresse mit gesetztem Bit 23 | Eigenschaften eines Monitoring-Felds |
| 18 → 08, 10 = gibt es nicht, an die Adresse | Wert eines Monitoring-Felds |

Antworten tragen keine Kennzeichnung der Anfrage; zugeordnet wird über Kennung und die ersten Nutzbytes (die Antwort
wiederholt den Kopf der Anfrage).

## Was das Panel fragt

| Anfrage | Antwort |
|---|---|
| `09 03` (Klasse 07) | Text-Nr. des Gerätenamens (Byte 2–3) |
| `08 02` (Klasse 07) | Zahl der Monitoring-Gruppen (Byte 2–3) |
| `30 lo hi seq` (Klasse 07) | Text in Stücken zu 4 Zeichen ab Byte 4; Ende bei 0-Byte oder kürzerem Rahmen |
| `07 g 00` (Klasse 19) | Zahl der Felder der Gruppe als float (Byte 4–7) |
| `28 g 00` (Klasse 19) | Text-Nr. des Gruppennamens (Byte 4–5) |
| `03 g 00 i` (Klasse 19) | Nr. des i-ten Felds (Byte 4–5) |
| `02 f 00` (Klasse 18, obere Hälfte) | Art des Felds (Byte 4): 1/2 Zahl, 3 Auswahl, 5 an/aus, 7 Zeit |
| `28 f 00` / `2C f 00` | Text-Nr. von Name bzw. Einheit (Einheit fehlt oft) |
| `26 f 00 o` | Text-Nr. der Auswahl o |
| `f 00` (Klasse 18, Adresse) | `f 00 b0 b1 b2 b3`: float, `7FC00000` = kein Wert |

Werte: Zahl = float, an/aus = float ungleich 0, Auswahl = Index als float, Zeit = Sekunden als float.

Ein Gerät sendet Messwerte **nur auf Anfrage**. Reines Mithören zeigt deshalb nur, welche Geräte da sind – außer ein
Bedienpanel fragt gerade selbst ab. Ohne Bus-Master (EasyView, SmartRemote …) sendet das Panel dessen Lebenszeichen
jede Sekunde von einer eigenen Adresse (Produktklasse 1C, die kein Mastervolt-Gerät nutzt).

## Schalten (Reiter Monitoring, ohne Anmeldung)

Nur mit dem Schalter „Geräte schalten“ und nur für Felder, die das Gerät selbst als bedienbar meldet:

| Anfrage | Antwort |
|---|---|
| `08 19` (Klasse 07, nur diese 2-Byte-Leseform) | `08 19 Stufe 00` – nur bei Stufe 0 („End User“) wird geschaltet, vor dem Einlesen und vor jedem Befehl gefragt |
| `0B f 00` (Klasse 18, obere Hälfte) | Byte 4 ≠ 0 = bedienbar (auf der Stufe ohne Anmeldung) |
| `06` / `07` / `08 f 00` | Minimum / Maximum / Schritt als float; bei Auswahl ist `07` die Zahl der Auswahlen |
| `f 00 b0 b1 b2 b3` (Klasse 18, Adresse) | Wert schreiben, immer 4-Byte-float: an/aus = 1.0/0.0, Auswahl = Index; keine Antwort |
| `f+1 00 ID3 ID0 ID1 ID2` (Klasse 18, Adresse) | nach an/aus: Bestätigung mit der eigenen BusID (Klasse 1C << 24 \| untere 18 Bit der Adresse) – ohne sie schalten Relais-Ausgänge nicht |

Das Panel prüft vorher, dass Feld f+1 nicht existiert (`02` → „gibt es nicht“) oder keinen Namen hat; bleibt eine
Antwort aus, sendet es nicht. Es schreibt nur Zahlen im vom Gerät genannten Bereich bzw. bekannte Auswahlen, verwirft
Befehle, die älter als 5 s sind, und liest den Wert danach bis zu fünfmal zurück.

## Bewusst weggelassen

Das Anmelden an höheren Zugriffsstufen und die Reiter Alarm, Verlauf und Konfiguration (Ladespannungen, Grenzwerte):
Das ändert Ladegrenzen und Schutzfunktionen der Geräte. Nicht eingebaut.
