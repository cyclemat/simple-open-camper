# Splash screen and icons

**Settings → [Display](EN-Display)**

### 🖼️ Splash screen

At start-up the panel shows a splash image with a **loading bar** on top *(beta)*: status line, percentage and – on
the big panels – the steps WiFi, MQTT, devices and interface. The progress is real (a step only completes once WiFi or
MQTT are actually connected, each with a time limit); afterwards the image disappears by itself and the memory is
freed. Tapping skips it. The default is `assets/splash.jpg` (round: `splash_round.jpg` or `splash_720.jpg`,
800 × 480: `splash_800.jpg`); your own **`splash.jpg`** in the project folder takes precedence at build time. Save it as baseline JPEG (not progressive), ideally 1024×600 – larger images are scaled down
by 1/2, 1/4 or 1/8.

**Upload your own splash screen** *(since 0.2.28, beta)* – without rebuilding: **Settings → Display → Startbild →
Bild wählen …**
1. Choose any image (photo, logo, graphic – JPG, PNG, WebP).
2. **Size:** "fill the screen" crops overlapping edges, "show completely" centres the image on the chosen
   **background colour** (good for logos). The preview shows exactly what the panel will show.
3. **Startbild übernehmen** – the browser scales the image to the screen size and sends it to the panel as JPEG. It
   appears from the **next start**.

- It is stored on the **SD card** (`panel/splash.jpg`), without a card in the panel. You can also copy the file to the
  card on a PC – it must then be a baseline JPEG in exactly the screen size.
- The loading bar sits at the bottom of the image during start-up – keep important parts in the middle or at the top.
- **Eingebautes Bild nehmen** deletes your own image again. If the file is broken, the built-in image is used.
- The custom splash screen is included in the **backup** on the SD card.
- Panels only (Waveshare, P4, round, Freenove) – not on the CYD remote displays and satellites.

### 🎨 Tile icons

Every tile gets an icon in the editor (Properties → Icon): **Auto** picks one by device type; below that are the
built-in groups **Home** (lamps, socket, fan, heating, rooms …) and **Boat and technology** (anchor, boat, sailboat,
engine, fuel, waves for the bilge pump, water, shower, toilet, pipe, compass, lighthouse, lifebuoy, siren, radio, wind,
awning, ladder, fish, flashlight, solar, cooling). The icons come from the Phosphor set (MIT).

**“Icon only” tile** *(beta)*: enable it for a tile under **Appearance** in the editor – works for every tile (lamps,
switches, gas bottles, batteries, Victron, heating, sensors, satellites …). Frame and text disappear, the icon fills the
tile and grows with it when you resize (minimum 40 × 40 pixels). The colour shows the state like on the normal tile
(light in its colour, off grey, levels in their traffic-light colour); tap and long press work like on the normal tile –
for example for lamps on a floor plan used as page background.

**“Value only” tile** *(beta)*: also under **Appearance**. The tile shows just the large value of the normal tile – such
as “62 %”, “13.30 V” or “21.5 °C” – without frame, icon and name; the text grows with the tile. Low values (below 15 %)
turn red, lights that are on show their colour. Handy for temperatures or levels right on the floor plan. Neither type
is available on the round panel.

**Custom icons** (group “Custom”, up to 96 per panel):
- **Upload in the editor:** press **+** in the icon picker or use Settings → Display → Custom icons “Upload PNG”. The
  browser scales the image to 96 × 96 pixels and sends it to the panel (flash). Name = file name without extension
  (lower case, a–z, 0–9, - and _).
- **Home Assistant icon catalogue:** the **HA** button in the icon picker searches the Material Design Icons (English
  names as after `mdi:` in Home Assistant, e.g. `sofa`, `garage`, `robot-vacuum`). The chosen icon is loaded onto the
  panel as custom icon `mdi-<name>`; the browser needs internet access for this (jsDelivr).
- **SD card** (P4 and Waveshare): put PNG files into the folder `icons`, file name = icon name. After inserting the
  card use Settings → Display “Rescan SD card” or restart the panel.
- **Image guideline:** transparent background, drawing in one colour (white or black), square, 96 to 512 pixels, at
  most 300 KB. Without transparency “dark = icon” applies (black drawing on white). The panel shows the icon in the
  tile colour, exactly like the built-in ones.
- **Memory:** about 3.5 KB of PSRAM per icon, no internal RAM. Remote displays and the app show the tile's automatic
  icon instead of a custom one.
- **Remove:** Settings → Display → Custom icons (flash only; delete SD card files on the PC).

---

← Back to [Display](EN-Display)
