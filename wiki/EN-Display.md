# 🖥️ Display

**Settings → Display** on the panel · **Display** tab in the editor

## Operation

- **Sleep mode:** start after …; display: dim, black (saves the LCD), dark clock or bouncing logo.
- **Own logo** (PNG) and **own icons** – see [Splash screen and icons](EN-Splash-and-Icons).
- **Custom splash screen** *(beta, since 0.2.28)*: **Startbild → Bild wählen …** – any image, the browser scales it to
  the screen size; stored on the SD card or in the panel – see [Splash screen and icons](EN-Splash-and-Icons).
- **Background images** *(beta, from 0.2.30)*: every page can have its own image (floor plan, photo). Under
  **Background images** all pages are listed with a preview, each with **Choose image** or **Replace** and **Remove**;
  the image is cropped and darkened. Also in the editor: tap the page, then **Background** on the right. Full pages
  (heating, spirit level, Victron overview, E-Block, boat) get their image in the editor since 0.2.35: tap the page →
  **Background**, with the same **Dim** slider.
  In the editor since 0.2.37 *(beta)*: **Size** (fill screen / show whole image with a background colour / stretch),
  **Zoom** (100–400 %, also mouse wheel) and drag the preview with mouse or finger to move the visible part.
- **LED ring** (round panel): warn from … %.
- **Header bar** on/off and the panel's **network name**.

## 📱 Portrait mode – CrowPanel P4 only *(Beta, from 0.2.41)*

If you mount your CrowPanel Advanced 7"/9"/10,1" (P4) **upright**, use the separate firmware
“**CrowPanel P4 7"/9"/10,1" Portrait**” from the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/).
The whole interface then runs in portrait (600 × 1024).

- There is deliberately **no menu switch**: the screen size is fixed in the firmware, so portrait is a separate file
  (just like the 5" build is a separate file).
- **Flashing:** one “Firmware only” in the flasher is enough – same memory layout as the normal 7", so **your settings
  are kept**. You can switch between the landscape and portrait firmware any time.
- If the image is **upside down**, go to **Settings → Info → Board** in the editor and pick the **“flipped”** variant
  (rotates 180°, no re-flash). You can also select **9"** and **10,1"** there.
- The **touch** is rotated along with the image.
- **Full pages** have their own portrait layout: Victron overview (from 0.2.43), weather, **level** (top view and
  bubble stacked), **heating** (room, boiler, energy stacked), **E-block** (switches and values two per row) and
  **boat instruments** (wind rose on top, cards below) – from 0.2.44 *(Beta)*; from 0.2.46 also the [alarm system](EN-Alarm-System)
  (state and buttons on top, sensors below) *(Beta)*.
- *Beta:* not yet tested on real hardware. Feedback (does the portrait layout look good?) is welcome via an
  [issue](https://github.com/cyclemat/simple-open-camper/issues).

## Topics

| Page | Content |
|---|---|
| [Splash screen and icons](EN-Splash-and-Icons) | picture at power-on (also your own), built-in and own tile icons |
| [Floor plan](EN-Floor-Plan) | camper from above with areas, lights glow in their area *(Beta, from 0.2.45)* |
| [Scrolling text](EN-Scrolling-Text) | own text that scrolls through a tile, stands still or blinks – also via rules *(Beta, from 0.2.50)* |

---

## 🔧 How portrait mode works (technical background)

Kept for reference (and for porting to more boards):

- The panel stays **physically landscape** (CrowPanel 7" = 1024 × 600). Only the **image** is rotated: the interface is
  drawn in portrait **600 × 1024** and rotated by 90°/270° on `flush` (`src/board_p4_hw.cpp`, `flush_rot` + rotation
  buffer `s_rot`). The same engine runs the other way round on the **Guition JC8012 (10.1")** (landscape on a panel
  mounted in portrait).
- `LCD_H_RES`/`LCD_V_RES` are **compile-time constants** (`src/app_config.h`) and appear in `#if` switches across the
  UI. **That is why a runtime switch is not practical** – portrait is its own firmware: environment
  `crowpanel-p4-hoch` with `-DP4_LCD_W=600 -DP4_LCD_H=1024`.
- The board (`src/board_p4_boards.cpp`, macro `CROWPANEL7R`) has `rot = 90` (or `270` for “flipped”). Invariant: with
  `rot = 90/270`, `LCD_H_RES == panel v_res` and `LCD_V_RES == panel h_res` (`p4_board_fits()`).
- The **touch** (GT911): raw values arrive in panel orientation, are scaled to panel pixels and mapped onto the
  interface with `rot_point()` (the inverse of the flush rotation). For `rot = 0` this is unchanged.
- **RAM:** the rotation buffer is the size of one draw buffer (`LCD_H_RES × LVGL_BUF_LINES`). In portrait `LCD_H_RES` is
  smaller (600 vs 1024), so even **less** than landscape. Flash: essentially no extra.

---

← Back to the [start page](EN-Home)
