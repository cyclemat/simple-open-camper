# 📡 LED-Anzeigen (iPixel Color)

**Einstellungen → LED-Anzeigen** im Editor · Kachel am Panel antippen · Stand: *Beta, an keiner Anzeige getestet*

Die günstigen LED-Pixelanzeigen, die man mit der Handy-App **„iPixel Color“** bespielt (16 × 16 bis 640 × 64 Pixel,
z. B. 64 × 16 fürs Heckfenster, 32 × 32 oder 64 × 64 als „Augen“), kann das Panel direkt per Bluetooth bedienen:

- **Lauftext** eintippen – Farbe, Bewegung (läuft nach links/rechts, steht, blinkt, atmet, Schneeflocken, Laser) und Tempo
- **Animationen (GIF) und Bilder (PNG/JPG)** von der SD-Karte senden – die Anzeige spielt sie selbst ab
- **an/aus, Helligkeit, Uhr**
- **mehrere Anzeigen gleichzeitig**: Anzeigen einer Gruppe bekommen alles gemeinsam und **starten gleichzeitig** –
  z. B. ein linkes und ein rechtes Auge, die synchron blinzeln
- per **Regel**: Text mit Werten von Kacheln (z. B. „Akku 85 %“), Datei abspielen, an/aus

**Wo kaufen?** Solche Anzeigen gibt es zum Beispiel günstig bei **Action** – erkennbar daran, dass die Packung die
App „iPixel Color“ nennt.

P4 und S3-Panels (nicht das runde 1,46"-Panel, nicht die Satelliten).

## Einrichten

1. Anzeige einschalten und die **iPixel-App am Handy schließen** – die Anzeige nimmt nur eine Bluetooth-Verbindung an.
2. Editor → **Einstellungen → LED-Anzeigen** → „Anzeigen suchen“ (20 Sekunden).
3. Gefundene Anzeige **hinzufügen**. Sie bekommt eine Kachel „iPixel“ in der Geräteliste – aufs Panel ziehen.
4. Unter **Einstellungen** der Anzeige: Name, **Paar-Seite** (allein / links / rechts), **Gruppe** (1–4) und – nur wenn an
   der Anzeige eine gesetzt ist – die **PIN** (4 oder 6 Ziffern). Anzeigen mit 4-stelliger PIN in der Werbung übernimmt
   das Panel automatisch.

Das Panel hält **keine Dauerverbindung**: Es verbindet sich nur zum Senden kurz, fragt die Größe der Anzeige ab, schickt die
Daten und trennt wieder.

## Am Panel

Kachel der Anzeige **antippen** → Fenster mit

- **Text** (Tippen öffnet die Tastatur), Farbe, Bewegung, Tempo → **„Text senden“**
- **Animationen und Bilder** von der SD-Karte (Liste antippen = senden)
- Helligkeit, Ein-/Ausschalten, „Uhr zeigen“

Ist die Anzeige in einer Gruppe, geht alles an die ganze Gruppe.

## Animationen und Bilder

- Ordner **`panel/ipixel`** auf der SD-Karte des Panels – Dateien mit dem PC hineinkopieren oder im Editor unter
  „Dateien hochladen“.
- **GIF, PNG oder JPG in genau der Größe der Anzeige** (z. B. 64 × 16), höchstens 512 KB. Das Panel rechnet nichts um,
  die Anzeige dekodiert die Datei selbst. Ausnahme: Anzeigen mit 256 × 32 Pixeln nehmen Bilder nur als GIF.
- **Paare** (z. B. Augen): zwei Dateien `augen_links.gif` und `augen_rechts.gif` (auch `_l`/`_r` oder `_left`/`_right`).
  In der Liste steht dann nur **`augen.gif`** – die Anzeige mit Paar-Seite „links“ bekommt die linke Datei, die rechte
  die rechte.

## Gleichzeitig starten (Gruppen)

Für eine Gruppe verbindet sich das Panel mit **allen Anzeigen der Gruppe gleichzeitig**, legt bei jeder ihre Datei bzw.
den Text in einen Speicherplatz und startet dann alle direkt hintereinander (Millisekunden). Der Speicherplatz ist
einstellbar (**„Speicherplatz für den Gleichstart“**, ab Werk 1) – was dort mit der iPixel-App gespeichert war, wird
überschrieben.

Klappen nicht alle Verbindungen gleichzeitig (das Panel hat insgesamt nur wenige Bluetooth-Verbindungen, z. B. wenn
schon Akkus verbunden sind), bekommt jede Anzeige ihre Datei nacheinander – dann laufen sie nicht genau synchron.

## Regeln

Baustein **„LED-Anzeige“** (Aktionen): Ziel = Name einer Anzeige, `g1` … `g4` für eine Gruppe oder `*` für alle.

- **Lauftext**: `{Name einer Kachel}` wird durch ihren Wert ersetzt, `{Uhrzeit}` durch die Uhrzeit – z. B.
  „Akku {Bordakku} · Frischwasser {Frischwasser}“
- **Datei von der SD-Karte**: z. B. `augen.gif`
- einschalten, ausschalten, Uhr zeigen

## Fehlersuche

- **„nicht erreichbar“**: Anzeige an? In Reichweite? iPixel-App am Handy wirklich geschlossen (auch im Hintergrund)?
- **„Anzeige verlangt eine PIN“**: PIN unter Einstellungen der Anzeige eintragen.
- **Bild kommt nicht**: Größe der Datei muss genau der Anzeige entsprechen.
- Serieller Befehl **`ipixel`** (USB-Konsole): Stand aller Anzeigen, `ipixel suche`, `ipixel text <ziel> <Text>`,
  `ipixel datei <ziel> <name.gif>`, `ipixel spur an` (Antworten der Anzeige mitschreiben), `ipixel roh <ziel> <hex>`
  (Rohbefehl zum Testen). Mit eingeschaltetem Debug-Log stehen die Antworten der Anzeige auch dort.

**Beta:** gebaut nach einer Auswertung des Bluetooth-Protokolls, noch an keiner echten Anzeige getestet. Unsicher sind
vor allem der Gleichstart über den Speicherplatz und der Farbmodus „bunt“. Rückmeldungen (gern mit Debug-Log) bitte als
Issue oder im Discord.

---

← Zurück zur [Startseite](Home)
