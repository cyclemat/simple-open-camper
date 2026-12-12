// =====================================================================
//  Frontplatte für Elecrow CrowPanel Advanced 9" ESP32-P4 (DHE04209D)
//
//  Platte 250 x 165 x 4 mm, Ausschnitt für das Glas (210,7 x 126,5),
//  hinten 4 Abstandshalter 3,6 mm auf dem Lochbild 216,7 x 124,5 der Platine.
//  Der Display-Aufbau ist 7,6 mm hoch (Platinenoberseite bis Glasfront):
//  4 mm Platte + 3,6 mm Abstandshalter -> Glas sitzt bündig.
//  Verschraubung von hinten: M3 x 6 durch die Platine in die Kernlöcher.
//  Vorne bleibt die Platte ohne Löcher.
//
//  Maße in mm, Basis: Elecrows Platine V1.2 (Eagle) und STEP-Modell.
//  z = 0 ist die Rückseite der Platte, z = platte_d die Sichtseite.
//  Druck: Sichtseite nach unten (Abstandshalter zeigen nach oben).
// =====================================================================

/* [Platte] */
platte_b       = 250;   // Breite
platte_h       = 165;   // Höhe
platte_d       = 4;     // Dicke
eck_r          = 8;     // Eckenradius in der Draufsicht
kante_r_vorne  = 1.5;   // Kantenrundung Sichtseite
kante_r_hinten = 1.0;   // Kantenrundung Rückseite

/* [Panel] */
glas_l  = 210.7;  // Glas / Displaymodul, lange Seite
glas_b  = 126.5;  // Glas / Displaymodul, kurze Seite
spiel   = 0.25;   // Luft pro Seite im Ausschnitt
loch_x  = 216.7;  // Lochabstand lang  (Löcher 3 mm vom Platinenrand)
loch_y  = 124.5;  // Lochabstand kurz

/* [Abstandshalter / Schrauben] */
abstand    = 3.6;  // Höhe hinten; 3,6 = Glas bündig, 0 = Platine direkt an der Platte (Glas steht 3,6 mm vor)
boss_d     = 5;    // Durchmesser Abstandshalter (= Lötauge der Platine)
kernloch_d = 2.6;  // für M3 selbstschneidend in PLA/PETG
wand_vorne = 1;    // Material vor dem Kernloch

/* [Taschen für Bauteile an der Platine] */
// Lage aus dem STEP-Modell, Höhe = über Platinenoberseite inkl. 0,5 Zugabe
tp_flex_x  = [-66.85, -60.35];  tp_flex_y  = 65.05;  tp_flex_h  = 6.9;   // Touch-Flachkabel (Oberkante)
lcd_flex_x = [-9.25, 9.25];  lcd_flex_y = 64.55;  lcd_flex_h = 4.4;   // Display-Flachkabel (Oberkante)
pins_x     = [106.1, 107.8];  pins_y     = [27.6, 36.8]; pins_h = 1.9; // Lötstifte Stecker CN2 (USB-C-Seite)
drehen_180 = false;  // Taschen um 180° drehen, falls das Panel andersherum eingebaut wird

/* [Befestigung der Platte selbst] */
befestigung = false;  // 4 Senklöcher in den Ecken
bef_rand    = 7;      // Abstand Lochmitte zum Rand
bef_d       = 3.4;
bef_senk_d  = 6.4;

/* [Hidden] */
$fn = 96;
eps = 0.01;
aus_x = glas_l / 2 + spiel;
aus_y = glas_b / 2 + spiel;

module eck_profil() {
    rb = max(kante_r_hinten, eps);
    rf = max(kante_r_vorne, eps);
    intersection() {
        hull() {
            translate([eck_r - rb, rb]) circle(r = rb);
            translate([eck_r - rf, platte_d - rf]) circle(r = rf);
            square([eps, platte_d]);
        }
        square([eck_r, platte_d]);
    }
}

module platte_roh() {
    hull()
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (platte_b / 2 - eck_r), sy * (platte_h / 2 - eck_r), 0])
                rotate_extrude() eck_profil();
}

module abstandshalter() {
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx * loch_x / 2, sy * loch_y / 2, -abstand])
            cylinder(d = boss_d, h = abstand + eps);
}

// Tasche von hinten; reicht sie durch die Platte, wird sie durchgehend
module tasche(x0, x1, y0, y1, h) {
    t = h - abstand;
    if (t > 0)
        translate([x0, y0, -abstand - 1])
            cube([x1 - x0, y1 - y0, abstand + 1 + (t >= platte_d ? platte_d + 1 : t)]);
}

module taschen() {
    rotate([0, 0, drehen_180 ? 180 : 0]) {
        tasche(tp_flex_x[0],  tp_flex_x[1],  aus_y - 0.5, tp_flex_y,  tp_flex_h);
        tasche(lcd_flex_x[0], lcd_flex_x[1], aus_y - 0.5, lcd_flex_y, lcd_flex_h);
        tasche(pins_x[0], pins_x[1], pins_y[0], pins_y[1], pins_h);
    }
}

module senkloch(d, sd) {
    translate([0, 0, -1]) cylinder(d = d, h = platte_d + 2);
    if (sd > d)
        let (h = (sd - d) / 2)
            translate([0, 0, platte_d - h])
                cylinder(d1 = d, d2 = sd + 2, h = h + 1);
}

difference() {
    union() {
        platte_roh();
        if (abstand > 0) abstandshalter();
    }
    // Ausschnitt für das Glas
    translate([-aus_x, -aus_y, -abstand - 1])
        cube([2 * aus_x, 2 * aus_y, abstand + platte_d + 2]);
    taschen();
    // Kernlöcher von hinten
    for (sx = [-1, 1], sy = [-1, 1])
        translate([sx * loch_x / 2, sy * loch_y / 2, -abstand - 1])
            cylinder(d = kernloch_d, h = abstand + 1 + platte_d - wand_vorne);
    if (befestigung)
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (platte_b / 2 - bef_rand), sy * (platte_h / 2 - bef_rand), 0])
                senkloch(bef_d, bef_senk_d);
}
