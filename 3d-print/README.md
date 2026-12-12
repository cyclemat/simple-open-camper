# 3D-Druck – Frontplatten / 3D print – front plates

**Deutsch** · [English below](#english)

Frontplatten zum Einbau der Panels in Möbel oder Wand. Zu jeder Platte gibt es die fertige **STL-Datei** zum Drucken und
die **OpenSCAD-Datei** (`.scad`) zum Anpassen: Maße, Spiel, Abstandshalter, Eckenradius und optionale Befestigungslöcher
stehen oben in der Datei. In OpenSCAD mit *Fenster → Customizer* bequem einstellbar.

| Ordner | Panel | Platte (B × H × D) | Befestigung des Panels |
|---|---|---|---|
| [cyd-2.8](cyd-2.8/) | ESP32-2432S028R „Cheap Yellow Display“ 2,8" (auch CYD2USB) | 120 × 100 × 4 mm | 4 × M3 Senkkopf von vorne, Muttern hinten |
| [elecrow-p4-7](elecrow-p4-7/) | Elecrow CrowPanel Advanced 7" ESP32-P4 | 210 × 140 × 4 mm | M3 × 6 von hinten in die Abstandshalter (Glas bündig) |
| [elecrow-p4-9](elecrow-p4-9/) | Elecrow CrowPanel Advanced 9" ESP32-P4 | 250 × 165 × 4 mm | M3 × 6 von hinten in die Abstandshalter (Glas bündig) |
| [elecrow-p4-10](elecrow-p4-10/) | Elecrow CrowPanel Advanced 10,1" ESP32-P4 | 270 × 180 × 4 mm | M3 × 6 von hinten in die Abstandshalter (Glas bündig) |

**Drucken:** CYD-Platte mit der Sichtseite nach oben, Elecrow-Platten mit der Sichtseite nach unten (Abstandshalter
zeigen nach oben). PLA oder PETG; die Kernlöcher (2,6 mm) sind für M3 selbstschneidend ausgelegt.

Anleitung im Wiki: [3D-Druck](https://github.com/cyclemat/simple-open-camper/wiki/3D-Druck) · [3D print](https://github.com/cyclemat/simple-open-camper/wiki/EN-3D-Print)

*(Beta)* Die Maße stammen aus Datenblättern bzw. Elecrows Platinen- und STEP-Daten. Noch nicht jede Platte ist gedruckt
und mit dem echten Panel geprüft – vor dem Einbau ins Möbel bitte einen Probedruck machen. Rückmeldungen gern als
Issue oder im Discord.

---

## English

Front plates for mounting the panels in furniture or a wall. Each plate comes as a ready-to-print **STL file** and as an
**OpenSCAD file** (`.scad`) to adapt: dimensions, clearance, standoffs, corner radius and optional mounting holes are at
the top of the file. In OpenSCAD use *Window → Customizer* to change them easily.

| Folder | Panel | Plate (W × H × D) | Panel mounting |
|---|---|---|---|
| [cyd-2.8](cyd-2.8/) | ESP32-2432S028R “Cheap Yellow Display” 2.8" (also CYD2USB) | 120 × 100 × 4 mm | 4 × M3 countersunk from the front, nuts at the back |
| [elecrow-p4-7](elecrow-p4-7/) | Elecrow CrowPanel Advanced 7" ESP32-P4 | 210 × 140 × 4 mm | M3 × 6 from the back into the standoffs (glass flush) |
| [elecrow-p4-9](elecrow-p4-9/) | Elecrow CrowPanel Advanced 9" ESP32-P4 | 250 × 165 × 4 mm | M3 × 6 from the back into the standoffs (glass flush) |
| [elecrow-p4-10](elecrow-p4-10/) | Elecrow CrowPanel Advanced 10.1" ESP32-P4 | 270 × 180 × 4 mm | M3 × 6 from the back into the standoffs (glass flush) |

**Printing:** CYD plate with the visible side up, Elecrow plates with the visible side down (standoffs pointing up).
PLA or PETG; the pilot holes (2.6 mm) are made for self-tapping M3 screws.

*(Beta)* The dimensions come from data sheets and Elecrow's PCB and STEP data. Not every plate has been printed and
checked against a real panel yet – please do a test print before building it into furniture. Feedback welcome as an
issue or on Discord.
