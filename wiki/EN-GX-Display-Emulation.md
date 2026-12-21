# GX Display Emulation

**Part of [Victron](EN-Victron)**

## 📟 GX Display Emulation *(beta)*

On the **1024 × 600** panels – **Waveshare 7"** and **Elecrow CrowPanel P4 7"** (also 9" and 10.1" with the same
firmware), full firmware and Victron Edition – and *(beta, untested)* on the **800 × 480** panels (CrowPanel P4 5",
Waveshare 4.3" and 7" without B, CrowPanel S3 7"; same layout, a bit smaller) – a **whole page can look and work like
the display of a Victron GX**, inspired by Victron's **GUI v2**. A bar at the bottom offers five views:

| View | What you see |
|---|---|
| **Brief** | state of charge as a large ring with voltage, current, power and time left; solar and shore power on the left (bar = share of the input current limit), AC and DC loads on the right; four tank levels below |
| **Overview** | AC input, inverter/charger, AC loads, solar, battery and DC loads – moving dots on the lines show where the energy flows. Tap a box for its detail window (input limit, on/off) |
| **Levels** | tanks filled from the bottom in the colour of their content, plus temperature sensors – from the GX and from the panel's own sensors (gas, Bluetooth tank modules, climate sensors). Each can be hidden in the editor |
| **Notifications** | GX alarms, warnings and info with device and time; acknowledge one or all; a red number on the bar shows open ones |
| **Settings** | the GX settings like in GUI v2: General, Connectivity, VRM, Integrations, System setup – with switches, option lists and number fields |

<p align="center">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-kurzinfo.png" alt="GX Display Emulation: brief view with state-of-charge ring, solar, grid, AC and DC loads" width="49%">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-uebersicht.png" alt="GX Display Emulation: overview with energy flow between grid, inverter/charger, loads, solar and battery" width="49%">
</p>
<p align="center">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-meldungen.png" alt="GX Display Emulation: GX notifications, tabs active and history" width="49%">
  <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/victron/gx-einstellungen.png" alt="GX Display Emulation: GX settings, display and appearance page" width="49%">
</p>

### Why “emulation”?

The panel does **not show a picture of the GX**. The GX does not send screen contents over the network: GUI v2 runs on
the GX itself (GX Touch or HDMI) and, for the Remote Console, as a program in the browser. So the panel **rebuilds the
view itself**:

- Values come **directly from the Cerbo GX via MQTT** – on the local network, no cloud, over the same connection as
  the Victron tiles (see [Victron Cerbo GX](EN-Victron-Cerbo-GX)).
- Everything is drawn **in the panel's design**. Layout and operation follow GUI v2, but it is not a copy of the
  Victron screen.
- The **settings menu** is generated from Victron's open-source GUI v2 (`tools/gen_gx_menu.py`): pages, texts (German,
  English, Spanish, French) and GX paths come from there. Licence “Victron Energy OS license v1”, see
  `src/gxmenu/LICENSE-victron.txt` – *this code is based on Victron Energy code*. Not an official Victron Energy
  product.
- Changes are sent **to the GX right away**. Everything except the GX display settings asks for confirmation first.
- A setting only appears if your GX provides it – whatever your system does not have stays hidden.
- The panel only requests the values of the settings page that is currently open (saves memory and network).

Without a Cerbo GX, Brief, Overview and Levels still work – with the values of the Bluetooth devices (Instant Readout,
batteries, gas). Notifications and Settings need the GX.

**Not yet included:** pages of individual devices (e.g. MultiPlus settings), buttons such as “Reboot GX”, and text
input.

### Round panels *(beta, untested)*

On the round panels (1.46" with rotary knob, round 4") the Victron overview is **one entry in the tile sequence** with
its own circular views. Swipe up and down to change the view; the dots on the right show where you are:

- **Brief** – the state-of-charge ring runs along the edge of the display, state of charge and power in the middle,
  solar, grid, AC and DC around it.
- **Overview** as a compass – the battery in the middle, grid, solar, AC and DC around it, moving dots show the
  energy flow.
- **Levels** – one screen per tank or sensor, the whole circle fills from the bottom.
- **Notifications** – one open notification per screen, the rim glows in its colour; press the knob (or tap
  “Acknowledge”) to acknowledge. The LED ring of the 1.46" pulses red while a GX notification is open.
- **Settings as a rotary list** – turn = scroll, press = change or open a sub-page, long press = back. Without a
  knob: tap the top or bottom to scroll, tap the middle to change.

Switch it on in the browser editor with **“Victron overview on the round display”**.

### Setup

1. Connect the Cerbo GX to the panel (enable MQTT on the GX, enter its address on the panel under
   **Settings → Victron**).
2. In the browser editor, select a page or add a new one with **+**.
3. On the right under **Page content**, switch on **“Whole page: Victron overview”** and save. The tiles of this page
   are kept and come back when you switch it off again.
4. Optional: hide single tanks and sensors under **Levels**, and choose “Show only the settings icon” under
   **Settings → Display** – then the page tabs and the clock disappear and you switch pages by swiping.

### In the live view and the app *(from 0.2.29, beta)*

The Victron page also appears in the **live view** (`http://<panel>/live`) and in the **S.O.C. Live** app with real
values: **Brief**, **Overview**, **Levels** and **Notifications** (with acknowledge) as on the panel. Tapping a box shows
all values of the device. Since 0.2.55 *(beta)* the **GX settings** are there too: tap a section at the top, change
switches, options and numbers; everything except the GX display settings asks first. A **“Whole page: Heater”**
page in the live view shows the heater with values and controls.

---

← Back to [Victron](EN-Victron)
