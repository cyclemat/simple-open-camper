# Spirit level

**Settings → Spirit level**

### 📐 Spirit level (caravan and motorhome) *(tested with MPU-6050)*

Shows how unlevel the vehicle stands and **what to do**:

- **Caravan:** which side to raise by how many centimetres (track width) and how far to wind the **jockey wheel** up or
  down (distance axle–jockey wheel).
- **Motorhome:** the **ramp height per wheel** in centimetres (wheelbase, track width). If more than the highest step of
  your levelling ramps is needed, it turns red ("ramps too small"). One wheel always stays at 0 – that is the highest point.
- Tile: largest tilt in degrees and the next step ("Front right: drive up 6.5 cm"). Green = level (default up to 0.3°),
  amber = almost level (up to 1.5°), red = unlevel or ramps too small. Tap the tile for a top view with centimetres at
  the wheels and a bubble level.
- **In the browser and the app** *(from 0.2.29, beta)*: the same top view with bubble level in the web interface
  (Settings → Spirit level) and in the live view or the "S.O.C. Live" app (tap the tile), refreshed every second.
- **As a whole page** *(from 0.2.30, beta)*: in the editor pick a page and switch on **"Whole page: spirit level"**
  under **Page content** on the right, then save. The panel then shows the next step large in the status colour, the
  tilt along/across, the top view with centimetres and the bubble level – handy while manoeuvring on the pitch. Live
  view and app show the same page with values; the app in portrait puts top view and bubble level below each other.
  Panels with at least 800 pixels width only (not round).
- **Rotate the whole page** *(from 0.2.34, beta)*: if the panel is mounted sideways or upside down, pick 0°, 90°, 180°
  or 270° (clockwise) under **"Rotate spirit level and vehicle"** for the spirit-level page in the editor. Top view and
  bubble level rotate with it so you see which way the vehicle really leans; the text stays upright.
- **In the Victron display (CYD 2.8")** *(from 0.2.34, beta, untested)*: with an **MPU-6050 directly on connector CN1**
  (3.3 V, GND, GPIO 27 = SDA, GPIO 22 = SCL) or a **Ruuvi Tag**. Tap the tile for the full-screen view with top view and
  bubble level (rotatable). Set it up in the display's web interface ("Spirit level" card) – see
  [Victron Edition](EN-Victron-Display).

**Sensor:** a **satellite with an MPU-6050** (tested successfully), an **MPU-6050 directly on the panel** *(from 0.2.35,
beta, untested: add it under Settings → Sensors → Wired sensors as "MPU-6050 (tilt for the spirit level)", then pick
"MPU-6050 (wired sensors)" here; on the CrowPanel P4 it goes to the I²C connector J13 – 1 SCL, 2 SDA, 3 3.3 V, 4 GND;
any mounting position, even upright on a wall – set the zero point first, then run the assistant)* or a **Ruuvi Tag** *(beta, untested)* (add it under
sensors; uses its accelerometer, data format 5). *From 0.2.31 (beta, untested):* a **SkyRC spirit level**
(RVLevel/RVbalance) or a **Berger/HY leveling sensor** – add it under Sensors →
[More Bluetooth devices](EN-Sensor-More-Bluetooth), then pick it here; the panel connects via Bluetooth and takes
the tilt in degrees. *From 0.2.72 (beta, untested):* a **WitMotion tilt sensor** WT901BLECL, BWT901BLECL5.0 or
WT9011DCL (name "WT901BLE…", the sensors of the "Level light" app) – add it the same way; the panel uses its
accelerometer like with the Ruuvi, so any mounting position works. The sensor sends on its own; the panel sends it nothing.

**Where** the sensor sits does not matter – the vehicle is rigid, the tilt is the same everywhere. The centimetres come
from the angle and the vehicle dimensions only. What matters is **which way round** it is mounted.

**Setup – in the editor only** (Settings → **Spirit level** / „Wasserwaage“), on purpose not on the panel so nobody
changes the zero point by accident:

1. Switch on, pick the **sensor** and **vehicle** (caravan/motorhome), enter the **dimensions** (track width; caravan:
   axle to jockey wheel; motorhome: wheelbase and highest ramp step).
2. Park on level ground (check with a real spirit level) and **set the zero point**. After that the sensor does not
   have to be mounted level – tilted or (Ruuvi) upright on a wall works too.
3. **Orientation:** choose where the edge/arrow of the sensor points (front, right, back, left) and whether left/right
   is swapped – **or use the wizard**: "Start wizard", raise the front (motorhome: both front wheels onto the ramps;
   caravan: wind up the jockey wheel) and "Next". Optionally raise the right side and "Next" to check left/right too.
   The wizard sets the orientation itself, even if the sensor sits at an angle to the direction of travel.

Signs in the web UI: longitudinal + = front lower, lateral + = right side higher. API: `/api/level`.

---

← Back to the [start page](EN-Home)
