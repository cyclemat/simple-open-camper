# 📜 Lauftext *(Beta, ab 0.2.50)*

**[English](EN-Scrolling-Text)**

Eine Kachel mit **eigenem Text**, der durch die Kachel läuft, fest steht oder blinkt – zum Beispiel
„Willkommen an Bord!“ über die ganze Breite oder per Regel „Gas fast leer – {Gasflasche links}“.
Farbe, Hintergrund, Tempo, Schriftgröße und ein Symbol stellst du selbst ein.

> *Beta:* eingebaut und im Editor/Simulator geprüft, am echten Panel noch nicht getestet.
> Gibt es auf allen eckigen Panels (nicht auf dem runden 1,46").

---

## Lauftext anlegen

1. Weboberfläche öffnen → **Kacheln**.
2. In der Geräteliste links ganz unten: **Lauftexte → „Lauftext anlegen“**, Namen eingeben (z. B. „Begrüßung“).
3. Die Kachel landet gleich breit auf der aktuellen Seite und ist ausgewählt. Rechts im Bereich **Lauftext** einstellen:

| Einstellung | Wirkung |
|---|---|
| **Text** | bis 300 Zeichen. Bei „Steht“ und „Blinkt“ gelten Zeilenumbrüche, beim Laufen werden sie zu Leerzeichen |
| **Bewegung** | **Läuft** (nach links, endlos), **Steht** (mittig, umbrochen) oder **Blinkt** (steht und blinkt) |
| **Tempo** | Langsam … Schnell (nur bei „Läuft“). Passt der Text ganz in die Kachel, bleibt er stehen |
| **Schriftgröße** | Klein, Mittel, Groß, Riesig. Ist die Kachel zu niedrig, nimmt das Panel die nächstkleinere |
| **Schriftfarbe** | Bernstein, Weiß, Blau, Grün, Rot, Gelb, Lila oder eigene Farbe |
| **Hintergrund** | wie jede Kachel oder eine eigene Farbe |
| **Symbol** | unten unter „Symbol“ – erscheint links vom Text („Auto“ = ohne Symbol) |

4. Kachel größer/kleiner ziehen wie jede andere und **Speichern**. Text und Farben gehen sofort ans Panel,
   die Lage der Kachel erst mit „Speichern“.

Bis zu **8 Lauftexte** pro Panel. Löschen: Mülleimer neben dem Lauftext in der Liste oder „Lauftext löschen“ rechts.

## Text per Regel ändern

In den [Regeln](Regeln) gibt es die Aktion **Lauftext setzen … auf …**. Im Text gehen dieselben Platzhalter wie in
Nachrichten: `{Name einer Kachel}` (aktueller Wert), `{Uhrzeit}`, `{Datum}`, `{GPS}` …

Beispiele:

```
wenn  Gasflasche links  ändert sich
und falls  Pegel % von Gasflasche links  < 20
dann  Lauftext setzen  Hinweis  auf  „Gas fast leer – {Gasflasche links}“
```

```
wenn  täglich um 07:30
dann  Lauftext setzen  Begrüßung  auf  „Guten Morgen! Akku {Bordbatterie} · Frischwasser {Frischwasser}“
```

- Der Text aus einer Regel gilt, bis eine Regel ihn wieder ändert oder das Panel neu startet – danach zeigt die
  Kachel wieder den eingestellten Text.
- **Leerer Text** in der Regel = zurück zum eingestellten Text.
- Zeigt das Panel gerade einen Regel-Text, steht das rechts im Editor; „Wieder den eigenen Text zeigen“ setzt ihn zurück.

## Wo sieht man ihn noch?

- **Live-Ansicht** und App **S.O.C. Live**: Kachel läuft genauso mit.
- **Zusatzdisplays**: zeigen den aktuellen Text als Wert der Kachel.

## Technisches

- Die Laufschrift ist eine LVGL-Animation am Panel – **kein eigener Task**, kein Dauer-Speicher. Ohne angelegte
  Lauftexte kostet die Funktion nichts.
- Gespeichert im NVS-Bereich `ticker` (Schlüssel der Kachel `txt:<Nummer>`).
- Schnittstelle: `POST /api/ticker` mit `{"add":{…}}`, `{"save":{"key":"txt:1",…}}`, `{"remove":"txt:1"}` oder
  `{"text":{"key":"txt:1","t":"…"}}` (Text nur bis zum Neustart). Die Lauftexte stehen in `/api/devices` (Art `ticker`).

**Geplant:** Bilder/Grafiken in der Kachel, Anzeige auf einer LED-Matrix (iPixel Color per Bluetooth).
