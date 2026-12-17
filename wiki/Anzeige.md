# 🖥️ Anzeige

**Einstellungen → Anzeige** am Panel · Reiter **Anzeige** im Editor

## Bedienung

- **Ruhezustand:** Starten nach …; Anzeige: Abdunkeln, Schwarz (schont das LCD), dunkle Uhr oder hüpfendes Logo.
- **Eigenes Logo** (PNG) und **eigene Symbole** – siehe [Symbole](Symbole).
- **Eigenes Startbild** *(Beta, seit 0.2.28)*: **Startbild → Bild wählen …** – beliebiges Bild, der Browser bringt es
  auf die Bildschirmgröße; liegt auf der SD-Karte bzw. im Panel – siehe [Startbild](Startbild#-eigenes-startbild-hochladen-seit-0228-beta).
- **Hintergrundbilder** *(Beta, ab 0.2.30)*: jede Seite kann ein eigenes Bild haben (Grundriss, Foto). Unter
  **Hintergrundbilder** stehen alle Seiten mit Vorschau, je Seite **Bild wählen** bzw. **Ersetzen** und **Entfernen**;
  das Bild wird zugeschnitten und abgedunkelt. Geht auch im Editor: Seite antippen, dann rechts **Hintergrund**.
  Im Editor seit 0.2.37 *(Beta)*: **Größe** (Bildschirm ausfüllen / Ganz zeigen mit Hintergrundfarbe / strecken),
  **Zoom** (100–400 %, auch Mausrad) und den Ausschnitt in der Vorschau mit Maus oder Finger verschieben.
  Ganze Seiten (Heizung, Wasserwaage, Victron-Übersicht, E-Block, Boot) bekommen ihr Bild seit 0.2.35 im Editor:
  Seite antippen → **Hintergrund**, mit demselben Regler **Abdunkeln**.
- **LED-Ring** (rundes Panel): Warnen ab … %.
- **Kopfleiste** an/aus und **Netzwerkname** des Panels.

## 📱 Hochformat (Hochkant) – nur CrowPanel P4 *(Beta, ab 0.2.41)*

Wer sein CrowPanel Advanced 7"/9"/10,1" (P4) **senkrecht** einbaut, nutzt dafür eine **eigene Firmware**
„**CrowPanel P4 7"/9"/10,1" Hochkant**“ aus dem [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/).
Die ganze Oberfläche läuft dann im Hochformat (600 × 1024).

- Es gibt bewusst **keinen Schalter** im Menü: Die Bildschirmmaße stehen fest in der Firmware, darum ist das Hochformat
  eine eigene Datei (wie die 5"-Firmware eine eigene Datei ist).
- **Flashen:** einmal „Nur Firmware“ im Flasher genügt – die Speicheraufteilung ist dieselbe wie beim normalen 7",
  **Einstellungen bleiben erhalten**. (Von der Quer-Firmware auf die Hochkant-Firmware und zurück geht jederzeit.)
- Steht das Bild **auf dem Kopf**, im Editor unter **Einstellungen → Info → Board** auf die Variante **„umgedreht“**
  stellen (dreht um 180°, kein neues Flashen nötig). Dort auch **9"** und **10,1"** wählbar.
- Der **Touch** wird mitgedreht.
- **Ganze Seiten** haben im Hochformat eine eigene Anordnung: Victron-Übersicht (ab 0.2.43), Wetter, **Wasserwaage**
  (Draufsicht und Libelle untereinander), **Heizung** (Raum, Boiler, Energie untereinander), **E-Block** (Schalter und
  Werte je zwei nebeneinander) und **Bootsinstrumente** (Windrose oben, Karten darunter) – ab 0.2.44 *(Beta)*; ab 0.2.46 auch die [Alarmanlage](Alarmanlage#ganze-seite-alarmanlage-beta)
  (Zustand und Knöpfe oben, Melder darunter) *(Beta)*.
- *Beta:* an echter Hardware noch nicht getestet. Rückmeldungen (sieht das Layout im Hochformat gut aus?) gern über
  ein [Issue](https://github.com/cyclemat/simple-open-camper/issues).

## Themen

| Seite | Inhalt |
|---|---|
| [Startbild](Startbild) | Bild beim Einschalten, eigenes Bild hochladen |
| [Symbole](Symbole) | eingebaute und eigene Symbole für Kacheln |
| [Grundriss](Grundriss) | Camper von oben mit Bereichen, Lichter leuchten im Bereich *(Beta, ab 0.2.45)* |
| [Lauftext](Lauftext) | eigener Text, der durch eine Kachel läuft, steht oder blinkt – auch per Regel *(Beta, ab 0.2.50)* |

---

## 🔧 Technischer Hintergrund: wie das Hochformat funktioniert

Festgehalten für uns (und zum Nachbauen auf weiteren Boards):

- Das Panel bleibt **physisch quer** (CrowPanel 7" = 1024 × 600). Gedreht wird nur das **Bild**: Die Oberfläche wird im
  Hochformat **600 × 1024** gezeichnet und beim Ausgeben (`flush`) um 90°/270° auf das Panel gedreht
  (`src/board_p4_hw.cpp`, `flush_rot` + Drehpuffer `s_rot`). Dieselbe Dreh-Engine fährt beim **Guition JC8012 (10,1")**
  umgekehrt (quer auf einem hochkant verbauten Panel).
- Die Bildschirmmaße `LCD_H_RES`/`LCD_V_RES` sind **Compile-Zeit-Konstanten** (`src/app_config.h`) und stehen u. a. in
  `#if`-Schaltern der Oberfläche. **Deshalb ist ein Laufzeit-Schalter nicht sinnvoll machbar** – das Hochformat ist eine
  eigene Firmware: Umgebung `crowpanel-p4-hoch` mit `-DP4_LCD_W=600 -DP4_LCD_H=1024`.
- Das Board (`src/board_p4_boards.cpp`, Makro `CROWPANEL7R`) hat `rot = 90` (bzw. `270` für „umgedreht“). Es gilt die
  Invariante: bei `rot = 90/270` muss `LCD_H_RES == Panel-v_res` und `LCD_V_RES == Panel-h_res` sein
  (`p4_board_fits()`).
- Der **Touch** (GT911): Die Rohwerte kommen in Panel-Ausrichtung, werden auf Panel-Pixel skaliert und mit `rot_point()`
  (der Umkehrung der Flush-Drehung) auf die Oberfläche abgebildet. Für `rot = 0` ist das unverändert.
- **RAM:** Der Drehpuffer ist so groß wie ein Zeichenpuffer (`LCD_H_RES × LVGL_BUF_LINES`). Im Hochformat ist
  `LCD_H_RES` kleiner (600 statt 1024) – also sogar **weniger** als quer. Flash: praktisch kein Mehrbedarf.

---

← Zurück zur [Startseite](Home)
