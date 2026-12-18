# 📡 LED displays (iPixel Color)

**Settings → LED displays** in the editor · tap the tile on the panel · Status: *beta, not tested with any display yet*

The cheap LED pixel displays you control with the phone app **„iPixel Color“** (16 × 16 up to 640 × 64 pixels, e.g.
64 × 16 for the rear window, 32 × 32 or 64 × 64 as „eyes“) can be controlled by the panel directly via Bluetooth:

- type a **scrolling text** – colour, movement (scrolls left/right, still, blinks, breathes, snowflakes, laser) and speed
- send **animations (GIF) and pictures (PNG/JPG)** from the SD card – the display plays them itself
- **on/off, brightness, clock**
- **several displays at once**: displays in a group get everything together and **start at the same time** – e.g. a
  left and a right eye blinking in sync
- via **rules**: text with values of tiles (e.g. „Battery 85 %“), play a file, on/off

**Where to buy?** These displays are sold cheaply at **Action**, for example – look for the „iPixel Color“ app on
the box.

P4 and S3 panels (not the round 1.46" panel, not the satellites).

## Setting up

1. Switch the display on and **close the iPixel app on the phone** – the display accepts only one Bluetooth connection.
2. Editor → **Settings → LED displays** → „Search for displays“ (20 seconds).
3. **Add** the display found. It gets an „iPixel“ tile in the device list – drag it onto the panel.
4. In the display's **Settings**: name, **pair side** (single / left / right), **group** (1–4) and – only if one is set on
   the display – the **PIN** (4 or 6 digits). Displays that announce a 4-digit PIN are taken over automatically.

The panel keeps **no permanent connection**: it only connects briefly to send, asks for the display's size, sends the
data and disconnects again.

## On the panel

**Tap** the display's tile → window with

- **text** (tapping opens the keyboard), colour, movement, speed → **„Send text“**
- **animations and pictures** from the SD card (tap the list = send)
- brightness, switch on/off, „Show clock“

If the display is in a group, everything goes to the whole group.

## Animations and pictures

- Folder **`panel/ipixel`** on the panel's SD card – copy files there with the PC or use „Upload files“ in the editor.
- **GIF, PNG or JPG in exactly the display's size** (e.g. 64 × 16), at most 512 KB. The panel converts nothing, the
  display decodes the file itself. Exception: 256 × 32 displays take pictures only as GIF.
- **Pairs** (e.g. eyes): two files `eyes_left.gif` and `eyes_right.gif` (also `_l`/`_r` or the German `_links`/`_rechts`).
  The list then shows only **`eyes.gif`** – the display with pair side „left“ gets the left file, the right one the right.

## Starting at the same time (groups)

For a group the panel connects to **all displays of the group at once**, puts each one's file or text into a memory slot
and then starts all of them right after each other (milliseconds). The slot is adjustable (**„Memory slot for the
synchronous start“**, default 1) – whatever the iPixel app had stored there is overwritten.

If not all connections can be open at once (the panel has only a few Bluetooth connections in total, e.g. when batteries
are already connected), each display gets its file one after the other – then they don't run exactly in sync.

## Rules

Block **„LED display“** (actions): target = name of a display, `g1` … `g4` for a group or `*` for all.

- **Scrolling text**: `{name of a tile}` is replaced by its value, `{Uhrzeit}` by the time – e.g.
  „Battery {House battery} · Water {Fresh water}“
- **File from the SD card**: e.g. `eyes.gif`
- switch on, switch off, show clock

## Troubleshooting

- **„not reachable“**: display on? In range? iPixel app on the phone really closed (also in the background)?
- **„Display requires a PIN“**: enter the PIN in the display's settings.
- **Picture doesn't show**: the file's size must match the display exactly.
- Serial command **`ipixel`** (USB console): state of all displays, `ipixel suche` (search), `ipixel text <target> <text>`,
  `ipixel datei <target> <name.gif>`, `ipixel spur an` (log the display's replies), `ipixel roh <target> <hex>` (raw
  command for testing). With the debug log switched on, the display's replies are in there as well.

**Beta:** built from an analysis of the Bluetooth protocol, not yet tested with a real display. Least certain are the
synchronous start via the memory slot and the „colourful“ colour mode. Feedback (ideally with a debug log) please as an
issue or on Discord.

---

← Back to the [home page](EN-Home)
