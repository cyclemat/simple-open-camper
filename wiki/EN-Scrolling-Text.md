# 📜 Scrolling text *(Beta, from 0.2.50)*

**[Deutsch](Lauftext)**

A tile with **your own text** that scrolls through the tile, stands still or blinks – for example
"Welcome aboard!" across the full width, or via a rule "Gas almost empty – {Gas bottle left}".
You choose colour, background, speed, font size and an icon.

> *Beta:* built in and checked in the editor/simulator, not yet tested on a real panel.
> Available on all rectangular panels (not on the round 1.46").

---

## Adding a scrolling text

1. Open the web interface → **Tiles**.
2. At the very bottom of the device list on the left: **Scrolling texts → "Add scrolling text"**, enter a name (e.g. "Welcome").
3. The tile is placed wide on the current page and selected. Set it up on the right under **Scrolling text**:

| Setting | Effect |
|---|---|
| **Text** | up to 300 characters. With "Still" and "Blinks" line breaks are kept; while scrolling they become spaces |
| **Motion** | **Scrolls** (to the left, endless), **Still** (centred, wrapped) or **Blinks** (still and blinking) |
| **Speed** | Slow … Fast ("Scrolls" only). If the text fits into the tile, it stands still |
| **Font size** | Small, Medium, Large, Huge. If the tile is too low, the panel uses the next smaller one |
| **Text colour** | amber, white, blue, green, red, yellow, purple or a custom colour |
| **Background** | like every tile or a custom colour |
| **Icon** | below under "Icon" – shown left of the text ("Auto" = no icon) |

4. Resize the tile like any other and **Save**. Text and colours go to the panel immediately, the tile position
   only with "Save".

Up to **8 scrolling texts** per panel. Delete: bin next to it in the list or "Delete scrolling text" on the right.

## Changing the text with a rule

[Rules](EN-Rules) have the action **Set scrolling text … to …**. The same placeholders as in messages work in the
text: `{name of a tile}` (current value), `{Uhrzeit}` (time), `{Datum}` (date), `{GPS}` …

Example:

```
when  Gas bottle left  changes
and if  level % of Gas bottle left  < 20
then  Set scrolling text  Notice  to  "Gas almost empty – {Gas bottle left}"
```

- A text from a rule stays until a rule changes it again or the panel restarts – then the tile shows the
  configured text again.
- **Empty text** in the rule = back to the configured text.
- If the panel currently shows a rule text, the editor says so on the right; "Show own text again" resets it.

## Where else is it shown?

- **Live view** and the **S.O.C. Live** app: the tile scrolls there too.
- **Remote displays**: show the current text as the tile value.

## Technical

- The scrolling is an LVGL animation on the panel – **no extra task**, no permanent memory. Without scrolling texts
  the feature costs nothing.
- Stored in NVS namespace `ticker` (tile key `txt:<number>`).
- API: `POST /api/ticker` with `{"add":{…}}`, `{"save":{"key":"txt:1",…}}`, `{"remove":"txt:1"}` or
  `{"text":{"key":"txt:1","t":"…"}}` (text until restart only). Scrolling texts are listed in `/api/devices` (kind `ticker`).

**Planned:** pictures/graphics in the tile, output to an LED matrix (iPixel Color via Bluetooth).
