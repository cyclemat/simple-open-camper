# 🎙️ Fahrzeug-CAN mitschneiden: eigene Signale finden

Anleitung zum **Mitschnitt-Assistenten** von [Fahrzeug-CAN](Fahrzeug-CAN) · Stand: *Beta, an keinem Fahrzeug getestet*
· seit 0.2.47

Für dein Fahrzeug gibt es keine Datei, oder die Datei passt nicht? Dann findet das Panel Ein/Aus-Signale selbst: Du
nimmst kurz die **Ruhe** auf, machst eine **Aktion** (z. B. Fahrertür auf), machst sie **rückgängig** (Tür zu) – und
das Panel zeigt die Bits, die genau dabei umgesprungen sind. Ein Klick speichert sie auf der SD-Karte. Das Panel
**hört dabei nur mit** und sendet nichts auf den Fahrzeugbus.

**Was der Assistent findet:** Zündung, Motor läuft, alle Türen und Klappen, Zentralverriegelung, Handbremse,
Rückwärtsgang – alles, was **an oder aus** ist.
**Was er nicht findet:** Werte wie Drehzahl, Tempo, Tank oder Temperatur (dazu unten mehr).

## 1. Vorbereitung

**Hardware** (wie bei [Fahrzeug-CAN](Fahrzeug-CAN#was-du-brauchst)):

- CAN-Transceiver an zwei freien Pins des Panels, Pins unter **Einstellungen → RS485 / CAN** eintragen und den CAN-Bus
  einschalten. Fahrzeug-CAN selbst muss für den Assistenten nicht an sein.
- **Keinen 120-Ω-Abschlusswiderstand** auf dem Transceiver-Modul (ablöten oder Brücke öffnen).
- Masse des Panels mit Fahrzeugmasse verbinden (OBD Pin 4 oder 5).
- SD-Karte im Panel – dort landet das Ergebnis (`/panel/fahrzeug/eigene.txt`).

**Den richtigen Bus finden.** Türen, Zündung und Licht laufen meist auf dem **Karosserie- bzw. Komfort-CAN**, nicht auf
dem Antriebs-CAN. Typische Stellen am OBD-Stecker:

| OBD-Pins | Was dort oft liegt |
|---|---|
| 6 (H) / 14 (L) | Antriebs-CAN 500 kbit/s; bei älteren Fahrzeugen (z. B. Ducato X250) auch der Karosserie-CAN |
| 3 (H) / 11 (L) | Ford MS-CAN 125 kbit/s (Karosserie) |
| 1 / 9 | Fiat/Stellantis Karosserie-CAN 50 kbit/s (viele Ducato ab Euro 5) |
| 12 / 13 | bei manchen Herstellern weitere CAN-Busse |

Messhilfe mit dem Multimeter (Zündung aus): etwa **60 Ω** zwischen H und L = Hochgeschwindigkeits-Bus (meist
Antrieb); **hochohmig** = oft ein Low-Speed-Karosseriebus (dafür ist ein TJA1055 robuster als ein SN65HVD230). Kommt
am OBD-Stecker im Stand nichts, sperrt vermutlich ein **Gateway** – dann hinter dem Gateway abgreifen (Radiostecker,
Kombiinstrument, Lenkstock, Gateway selbst).

> **Sicherheit:** Alles im Stand machen, Handbremse an. Nicht während der Fahrt am Panel tippen. Keine Kabel
> auftrennen – zum Abgreifen reichen Abzweigverbinder oder ein OBD-Stecker. Bei Zündung an über längere Zeit an die
> Starterbatterie denken.

## 2. Bitrate finden

Weboberfläche → **Einstellungen → Fahrzeug → Fahrzeug-CAN**, Abschnitt **Mitschnitt-Assistent**:

1. Zündung an (dann ist der Bus sicher wach).
2. **Bitrate suchen**. Das Panel probiert 500, 250, 125, 100, 50 und 1000 kbit/s nacheinander (je ~1,5 s) und nimmt die
   erste, bei der sauber Nachrichten ankommen. Meldung „Keine Bitrate passt“: Bus schläft, CAN-H/CAN-L vertauscht,
   Masse fehlt oder falsche Stelle.
3. Die gefundene Bitrate steht dann bei **Bitrate** („wie Typ bzw. gefunden“). Kennst du sie, kannst du sie auch fest
   wählen.

## 3. Ein Signal aufnehmen

Beispiel Fahrertür:

1. **Gesucht wird:** „Fahrertür“ wählen.
2. Alle Türen zu, Zündung an. **Start: Ruhe aufnehmen** und **mindestens 10 s nichts tun** (nichts anfassen, kein
   Licht schalten). In dieser Zeit lernt das Panel, welche Bits sich von selbst ändern (Zähler, Prüfsummen, Sensoren)
   – die werden später ignoriert. Länger ist besser, 20–30 s schaden nicht.
3. **Aktion** drücken, die **Fahrertür öffnen**, ein paar Sekunden warten und – **mit noch offener Tür** – **Erledigt**
   drücken. In diesem Moment merkt sich das Panel den Zustand „Aktion“.
4. **Tür wieder schließen**, ein paar Sekunden warten, nochmal **Erledigt**.
5. Das Panel zeigt die **Kandidaten**: Bits, die bei der Aktion umgesprungen und danach wieder zurückgegangen sind,
   z. B. `0x3DB · Byte 3 · Bit 2 · = 1`.
6. **Übernehmen als „Fahrertür“** beim passenden Kandidaten – fertig. Das Panel schreibt die Zeile in
   `/panel/fahrzeug/eigene.txt` (Typ „Eigenes Fahrzeug“, Hersteller „Eigene Fahrzeuge“).
7. Oben bei Fahrzeug-CAN Hersteller **„Eigene Fahrzeuge“** und Typ **„Eigenes Fahrzeug“** wählen, speichern – und die
   Tür nochmal auf- und zumachen: In der Werteliste muss „Fahrertür offen/zu“ mitgehen.

Danach das nächste Signal genauso (Beifahrertür, Schiebetür …). Jedes neue „Übernehmen“ ergänzt `eigene.txt`; ein
Punkt, den es dort schon gibt, wird ersetzt.

### Die Aktion muss den Zustand herstellen, den der Punkt meint

Gespeichert wird „Wert bei der Aktion = **an**“. Darum immer so herum aufnehmen:

| Punkt | Ruhe | Aktion | Rückgängig | Tipp |
|---|---|---|---|---|
| Türen, Schiebetür, Heckklappe, Motorhaube | alles zu, Zündung an | öffnen | schließen | gegen die anderen Türen gegenprüfen (siehe unten) |
| Zündung | Bus wach (Tür auf/zu oder Funkschlüssel), Zündung **aus** | Zündung an | Zündung aus | zügig – viele Busse schlafen ~1 min nach Zündung aus ein |
| Motor läuft | Zündung an, Motor aus | Motor starten | Motor aus | alternativ ergibt sich „Motor läuft“ aus der Drehzahl (> 300) |
| Handbremse | Zündung an, Handbremse **gelöst** (Fahrzeug gegen Wegrollen sichern: Gang/Keil) | anziehen | lösen | |
| Rückwärtsgang | Zündung an, Motor aus, Kupplung treten | Rückwärtsgang einlegen | Leerlauf | Automatik: nur nach Anleitung des Fahrzeugs |
| Zentralverriegelung zu | entriegelt | per Funkschlüssel verriegeln | entriegeln | verriegeln schläfert den Bus oft ein – dann klappt es nicht |

### Mehrere Kandidaten?

Häufig springen mit der Tür auch andere Bits: **Innenlicht**, Türwarnung im Kombiinstrument, „irgendeine Tür offen“.
So findest du das richtige:

- **Gegenprobe:** Dieselbe Aufnahme mit einer **anderen Tür** machen. Das Bit, das bei beiden erscheint, ist eine
  Sammelmeldung („eine Tür offen“) oder das Innenlicht – das gesuchte ist das, das nur bei der Fahrertür kommt.
- **Innenlicht ausschalten** (Schalter am Dachlicht) und nochmal aufnehmen – dann fällt das Licht-Bit weg.
- Bei **„Sehr viele Kandidaten“** oder **„Kein Bit gefunden“**: Ruhe länger aufnehmen, die Aktion ruhiger machen
  (nicht nebenbei Licht/Blinker schalten), oder das Signal liegt auf einem anderen Bus.
- Kandidaten in **derselben Nachricht** (gleiche Kennung) wie schon gefundene Türen sind meist die richtigen.

### Grenzen des Assistenten

- Er wertet nur Nachrichten aus, die **schon während der Ruhe** gesendet wurden. Taucht eine Nachricht erst bei der
  Aktion auf (z. B. die der Einparkhilfe beim Rückwärtsgang), findet er sie nicht.
- Er merkt sich bis zu 512 verschiedene Kennungen und zeigt höchstens 24 Kandidaten.
- Der Speicher für den Mitschnitt (~23 KB) wird nur während des Assistenten belegt; **Abbrechen** gibt ihn frei.

## 4. Werte (Drehzahl, Tempo, Tank …)

Werte ändern sich ständig – das kann der Assistent nicht von Zählern unterscheiden. Möglichkeiten:

- In **offenen Projekten** für dein Fahrzeug nachsehen (opendbc, GitHub-Suche „<Fahrzeug> CAN bus ID“) und die Zeile
  von Hand in die Datei schreiben. Format siehe
  [README des Ordners](https://github.com/cyclemat/simple-open-camper/tree/main/FahrzeugSD_Files#dateiformat).
  Lizenz beachten: Bitlagen sind Wissen, übernommen wird nichts anderes.
- Mit einem **USB-CAN-Adapter am PC** (z. B. CANable mit SavvyCAN) mitschneiden und den Wert suchen, der sich mit
  Drehzahl/Tempo ändert.

Beispiel einer Wertezeile (Drehzahl = Byte 6 × 32):

```
S|drehzahl|04214001|48|8|i|32|0
```

## 5. Ergebnis ansehen und anpassen

`eigene.txt` ist eine normale Textdatei (SD-Karte in den PC stecken):

```
# Mit dem Mitschnitt-Assistenten angelegt (Simple Open Camper). Von Hand aenderbar.
H|Eigene Fahrzeuge
T|eigene|Eigenes Fahrzeug|500|Mit dem Mitschnitt-Assistenten angelegt
S|tuer_fl|3DB|26|1|i|=1
S|tuer_fr|3DB|27|1|i|=1
```

- Tür zeigt falsch herum → `=1` in `=0` ändern.
- Name des Fahrzeugs → dritte Spalte der T-Zeile ändern.
- Mehrere Fahrzeuge → Datei kopieren (z. B. `mein-ducato.txt`), `H|`-Zeile und Typ-Schlüssel anpassen.
- Das Panel legt den Index (`.idx`) nach jeder Änderung selbst neu an.

## 6. Ergebnisse teilen

Wer Signale gefunden hat, hilft allen mit demselben Fahrzeug: bitte als
[Issue „Fahrzeug-Signale“](https://github.com/cyclemat/simple-open-camper/issues/new?template=fahrzeug-signale.md)
einsenden – mit **Fahrzeug, Baujahr, Motor/Getriebe**, **Abgriffstelle** (z. B. OBD Pin 6/14), **Bitrate** und den
**S-Zeilen** aus `eigene.txt`, dazu kurz, wie du sie geprüft hast. Dann kommen sie in die Hersteller-Dateien.

## Seriell (ohne Weboberfläche)

Über die serielle Konsole (USB) mit dem Befehl `fahrzeug`:

```
fahrzeug suche             Bitrate suchen, danach "fahrzeug" zeigt das Ergebnis
fahrzeug ruhe [kbit]       Ruhe aufnehmen (z. B. "fahrzeug ruhe 50"), mind. 10 s nichts tun
fahrzeug aktion            jetzt die Aktion ausführen (Tür auf) ...
fahrzeug fertig            ... und mit offener Tür bestätigen; dann Tür zu und nochmal:
fahrzeug fertig            -> Liste der Kandidaten, nummeriert ab 1
fahrzeug speichern tuer_fl 1   Kandidat Nr. 1 als Fahrertür in eigene.txt
fahrzeug stopp             Assistent beenden
```

Punkte: `zuendung`, `motor`, `tuer_fl`, `tuer_fr`, `tuer_hl`, `tuer_hr`, `schiebe_l`, `schiebe_r`, `heck`, `haube`,
`verriegelt`, `handbremse`, `rueckwaerts`.

---

← Zurück zu [Fahrzeug-CAN](Fahrzeug-CAN) · [Startseite](Home)
