// =====================================================================
//  CYD-Frontplatte für ESP32-2432S028R "Cheap Yellow Display" 2,8"
//  (passt auch für die CYD2USB-Variante: gleiche Platine 86 x 50)
//
//  Platte 120 x 100 x 4 mm, Displayausschnitt mittig, 4 Senkbohrungen
//  vorne für das Lochbild des CYD (78 x 42), Ecken und Kanten verrundet.
//  Maße in mm. Sichtseite = Oberseite (z = platte_d), so auch drucken.
//
//  Montage: Displaymodul sitzt im Ausschnitt, Platine liegt hinten an,
//  4 x M3 Senkkopf von vorne, Muttern hinten.
// =====================================================================

/* [Platte] */
platte_b       = 120;   // Breite (x)
platte_h       = 100;   // Höhe (y)
platte_d       = 4;     // Dicke
eck_r          = 6;     // Eckenradius in der Draufsicht
kante_r_vorne  = 1.5;   // Kantenrundung Sichtseite
kante_r_hinten = 1.0;   // Kantenrundung Rückseite

/* [Display / CYD] */
lcd_l     = 69.2;  // Displaymodul Länge (Datenblatt JC2432A028N, ±0,2)
lcd_b     = 50.0;  // Displaymodul Breite
spiel     = 0.25;  // Luft pro Seite im Ausschnitt
fase      = 0;     // Fase an der Ausschnittkante vorne (max. ca. 0,5)
pcb_l     = 86;    // Platinenlänge
loch_x    = 78;    // Lochabstand längs
loch_y    = 42;    // Lochabstand quer
versatz_x = 0;     // Display + Lochbild aus der Mitte verschieben
versatz_y = 0;

/* [Schrauben] */
loch_d = 3.4;   // Durchgangsloch (M3)
senk_d = 6.4;   // Senkung 90° vorne, 0 = ohne Senkung

/* [Freistich Rückseite] */
freistich_tiefe = 1.0;  // 0 = aus
freistich_luft  = 0.3;  // Überstand über die Platinenkante
freistich_steg  = 1.5;  // Material um die Schraublöcher

/* [Befestigung der Platte selbst] */
befestigung = false;    // 4 Löcher in den Ecken
bef_rand    = 6;        // Abstand Lochmitte zum Rand
bef_d       = 3.4;
bef_senk_d  = 6.4;

/* [Hidden] */
$fn = 96;
eps = 0.01;
aus_x  = lcd_l / 2 + spiel;                          // halbe Ausschnittlänge
aus_y  = lcd_b / 2 + spiel;                          // halbe Ausschnitthöhe
frei_x = pcb_l / 2 + freistich_luft;                 // Freistich bis hier
frei_y = loch_y / 2 - loch_d / 2 - freistich_steg;   // halbe Freistichhöhe

// Querschnitt (r, z) einer Plattenecke, wird um die Eckenmitte rotiert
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

module ausschnitt() {
    translate([-aus_x, -aus_y, -1]) cube([2 * aus_x, 2 * aus_y, platte_d + 2]);
    if (fase > 0)
        hull() {
            translate([-aus_x, -aus_y, platte_d - fase])
                cube([2 * aus_x, 2 * aus_y, eps]);
            translate([-aus_x - fase - 1, -aus_y - fase - 1, platte_d + 1 - eps])
                cube([2 * (aus_x + fase + 1), 2 * (aus_y + fase + 1), eps]);
        }
}

module freistich() {
    if (freistich_tiefe > 0)
        for (sx = [-1, 1])
            translate([sx > 0 ? aus_x - eps : -frei_x, -frei_y, -1])
                cube([frei_x - aus_x + eps, 2 * frei_y, freistich_tiefe + 1]);
}

module senkloch(d, sd) {
    translate([0, 0, -1]) cylinder(d = d, h = platte_d + 2);
    if (sd > d)
        let (h = (sd - d) / 2)
            translate([0, 0, platte_d - h])
                cylinder(d1 = d, d2 = sd + 2, h = h + 1);   // 90°, oben überstehend
}

difference() {
    platte_roh();
    translate([versatz_x, versatz_y, 0]) {
        ausschnitt();
        freistich();
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * loch_x / 2, sy * loch_y / 2, 0])
                senkloch(loch_d, senk_d);
    }
    if (befestigung)
        for (sx = [-1, 1], sy = [-1, 1])
            translate([sx * (platte_b / 2 - bef_rand), sy * (platte_h / 2 - bef_rand), 0])
                senkloch(bef_d, bef_senk_d);
}
