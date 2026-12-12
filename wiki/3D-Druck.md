# 3D-Druck – Frontplatten für die Panels

Stand: **Beta** – die Maße stammen aus Datenblättern bzw. Elecrows Platinen- und STEP-Daten; noch nicht jede Platte ist
gedruckt und am echten Panel geprüft. Vor dem Einbau ins Möbel bitte einen Probedruck machen.

Mit einer Frontplatte sitzt das Panel sauber in einer Möbelfront, Wand oder Klappe: Ausschnitt rein, Platte drauf,
fertig. Zu jeder Platte gibt es zwei Dateien:

- **STL** – fertig zum Drucken, einfach in den Slicer laden.
- **OpenSCAD** (`.scad`) – zum Anpassen. Alle Maße stehen oben in der Datei (Plattengröße, Dicke, Eckenradius, Spiel im
  Ausschnitt, Höhe der Abstandshalter, Befestigungslöcher …). In [OpenSCAD](https://openscad.org) unter
  *Fenster → Customizer* lassen sie sich bequem ändern; danach *Rendern (F6)* und *Als STL exportieren*.

**Download:** alle Dateien im Ordner
[3d-print](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print) des Projekts (einzelne Datei öffnen →
Knopf „Download raw file“).

## Die Platten

| Panel | Platte (B × H × D) | Ausschnitt | Befestigung des Panels | Dateien |
|---|---|---|---|---|
| [CYD 2,8"](Board-CYD) (ESP32-2432S028R, auch CYD2USB) | 120 × 100 × 4 mm | Display 69,2 × 50 mm | 4 × M3 Senkkopf von vorne, Muttern hinten (Lochbild 78 × 42) | [cyd-2.8](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/cyd-2.8) |
| [CrowPanel Advanced 7" P4](Board-CrowPanel-Advanced-7-P4) | 210 × 140 × 4 mm | Glas 164,9 × 100 mm | M3 × 6 von hinten, Abstandshalter 2 mm (Lochbild 170,9 × 98) | [elecrow-p4-7](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/elecrow-p4-7) |
| CrowPanel Advanced 9" P4 | 250 × 165 × 4 mm | Glas 210,7 × 126,5 mm | M3 × 6 von hinten, Abstandshalter 3,6 mm (Lochbild 216,7 × 124,5) | [elecrow-p4-9](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/elecrow-p4-9) |
| CrowPanel Advanced 10,1" P4 | 270 × 180 × 4 mm | Glas 235 × 143 mm | M3 × 6 von hinten, Abstandshalter 2,8 mm (Lochbild 240,95 × 141) | [elecrow-p4-10](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/elecrow-p4-10) |

### Elecrow CrowPanel Advanced (7", 9", 10,1")

- Das Glas liegt im Ausschnitt **bündig** mit der Sichtseite: 4 mm Platte + Abstandshalter = Höhe des Display-Aufbaus.
  Wer das Glas lieber etwas vorstehen lässt, setzt `abstand = 0` – dann liegt die Platine direkt an der Platte.
- Verschraubt wird **von hinten**: M3 × 6 durch die Befestigungslöcher der Platine in die Kernlöcher (2,6 mm,
  selbstschneidend in PLA/PETG). Vorne bleibt die Platte ohne Löcher.
- Auf der Rückseite sind **Taschen** für die Flachkabel und Lötstifte der Platine ausgespart. Ist das Panel andersherum
  eingebaut, `drehen_180 = true` setzen.
- **Drucken:** Sichtseite nach unten, Abstandshalter zeigen nach oben – so wird die Front glatt.

### CYD 2,8"

- Displaymodul sitzt im Ausschnitt, die Platine liegt hinten an. 4 × M3 Senkkopf von vorne, Muttern hinten.
- Auf der Rückseite ist ein flacher Freistich (1 mm) für die Platine; `freistich_tiefe = 0` schaltet ihn ab.
- **Drucken:** Sichtseite nach oben.

### Platte selbst befestigen

Alle Platten haben vier optionale **Senklöcher in den Ecken** zum Anschrauben an Möbel oder Wand – ab Werk aus,
einschalten mit `befestigung = true` in der OpenSCAD-Datei. Alternativ kleben oder von hinten klemmen.

## Tipps

- Material **PETG** (wärmefester als PLA – im Sommer wird es im Fahrzeug heiß) oder PLA für drinnen.
- 0,2 mm Schichthöhe, 3–4 Wandlinien, 20 % Füllung reichen.
- Passt der Ausschnitt zu stramm oder zu locker: `spiel` (Luft pro Seite, ab Werk 0,25 mm) anpassen.

## Mitmachen

Du hast eine Platte gedruckt, eine Platte für ein anderes Panel gebaut oder ein Maß stimmt nicht? Gern als
[Issue](https://github.com/cyclemat/simple-open-camper/issues) oder im [Discord](https://discord.gg/wvPvU5Mc6G) melden –
am besten mit Foto. Gesucht sind vor allem Platten für die übrigen Panels (Waveshare, CrowPanel 5", rundes 1,46" …).

[English version](EN-3D-Print)
