# 3D print – front plates for the panels

Status: **beta** – the dimensions come from data sheets and Elecrow's PCB and STEP data; not every plate has been
printed and checked against a real panel yet. Please do a test print before building it into furniture.

A front plate lets the panel sit cleanly in a cabinet front, wall or flap: cut the opening, mount the plate, done.
Each plate comes as two files:

- **STL** – ready to print, just load it into your slicer.
- **OpenSCAD** (`.scad`) – to adapt. All dimensions are at the top of the file (plate size, thickness, corner radius,
  clearance in the opening, standoff height, mounting holes …). In [OpenSCAD](https://openscad.org) use
  *Window → Customizer* to change them; then *Render (F6)* and *Export as STL*.

**Download:** all files are in the project's
[3d-print](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print) folder (open a file → "Download raw file").

## The plates

| Panel | Plate (W × H × D) | Opening | Panel mounting | Files |
|---|---|---|---|---|
| [CYD 2.8"](EN-Board-CYD) (ESP32-2432S028R, also CYD2USB) | 120 × 100 × 4 mm | display 69.2 × 50 mm | 4 × M3 countersunk from the front, nuts at the back (hole pattern 78 × 42) | [cyd-2.8](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/cyd-2.8) |
| [CrowPanel Advanced 7" P4](EN-Board-CrowPanel-Advanced-7-P4) | 210 × 140 × 4 mm | glass 164.9 × 100 mm | M3 × 6 from the back, 2 mm standoffs (hole pattern 170.9 × 98) | [elecrow-p4-7](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/elecrow-p4-7) |
| CrowPanel Advanced 9" P4 | 250 × 165 × 4 mm | glass 210.7 × 126.5 mm | M3 × 6 from the back, 3.6 mm standoffs (hole pattern 216.7 × 124.5) | [elecrow-p4-9](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/elecrow-p4-9) |
| CrowPanel Advanced 10.1" P4 | 270 × 180 × 4 mm | glass 235 × 143 mm | M3 × 6 from the back, 2.8 mm standoffs (hole pattern 240.95 × 141) | [elecrow-p4-10](https://github.com/cyclemat/simple-open-camper/tree/main/3d-print/elecrow-p4-10) |

### Elecrow CrowPanel Advanced (7", 9", 10.1")

- The glass sits **flush** with the front: 4 mm plate + standoffs = height of the display stack. If you prefer the glass
  to stand out a little, set `abstand = 0` – the PCB then rests directly against the plate.
- Screwed **from the back**: M3 × 6 through the PCB mounting holes into the pilot holes (2.6 mm, self-tapping in
  PLA/PETG). The front stays without holes.
- The back has **pockets** for the PCB's flat cables and solder pins. If the panel is mounted the other way round, set
  `drehen_180 = true`.
- **Printing:** visible side down, standoffs pointing up – this gives a smooth front.

### CYD 2.8"

- The display module sits in the opening, the PCB rests at the back. 4 × M3 countersunk from the front, nuts at the back.
- The back has a shallow 1 mm recess for the PCB; `freistich_tiefe = 0` turns it off.
- **Printing:** visible side up.

### Mounting the plate itself

All plates have four optional **countersunk holes in the corners** for screwing to furniture or a wall – off by default,
enable with `befestigung = true` in the OpenSCAD file. Alternatively glue it or clamp it from behind.

## Tips

- **PETG** (more heat resistant than PLA – vehicles get hot in summer) or PLA for indoor use.
- 0.2 mm layer height, 3–4 walls, 20 % infill is enough.
- Opening too tight or too loose: adjust `spiel` (clearance per side, default 0.25 mm).

The parameter names in the OpenSCAD files are German (e.g. `platte_b` = plate width, `abstand` = standoff height,
`befestigung` = mounting holes); each has a short comment.

## Contributing

Printed a plate, made one for another panel or found a wrong dimension? Please report it as an
[issue](https://github.com/cyclemat/simple-open-camper/issues) or on [Discord](https://discord.gg/wvPvU5Mc6G) – ideally
with a photo. Plates for the other panels (Waveshare, CrowPanel 5", round 1.46" …) are especially welcome.

[Deutsche Version](3D-Druck)
