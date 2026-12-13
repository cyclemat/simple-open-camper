# 💧 AquaMeter water meter

**Settings → [Sensors](EN-Sensors)** · Status: *beta, untested* · Connection: Bluetooth, short connections · from 0.2.40

The **AquaMeter** is a Bluetooth flow meter that keeps track of the fresh water tank (litres, percent, usage today and
yesterday). The panel reads it directly – no pairing, no password.

1. Set up and **calibrate** the AquaMeter in its app as usual (calibration and firmware updates stay in the app).
2. **Close the app** – the AquaMeter accepts **only one connection at a time**.
3. On the panel go to **Sensors → Search sensors** (editor: Sensors tab). It shows up as "AquaMeter". If it is not
   detected, assign it by hand as **AquaMeter** under "Unrecognised Bluetooth devices nearby" ([Bluetooth search](EN-Bluetooth-Search)).
4. Add it – tile with the level in percent and "63.4 of 100 l" below. When the reserve you set is reached, the
   second line turns red.

## Using it on the display

Tap the tile – the window shows content, usage today and yesterday, flow and reserve. Buttons:

| Button | Effect |
|---|---|
| **Tank full** | Content = tank size (after filling up) |
| **Topped up …** | Add litres |
| **Contents …** | Enter the content in litres |
| **Tank size …** | Size of the tank (1–10000 l) |
| **Reserve …** | Below this many litres the tank counts as low |

Commands are sent with the next short connection (usually within a few seconds).

**Own tiles** *(from 0.2.41, beta)*: flow, usage today and usage yesterday are also available as single values – in the
device list under **"AquaMeter"** (like a satellite), e.g. for a "water today" tile or for rules. Tapping opens the same
window.

## Good to know

- The panel connects every 20 s for a moment, sets the AquaMeter's clock and disconnects again. **While water is
  running** (flow above 0) it checks every 5 s so the flow is almost live. During that time the phone app cannot
  connect – just wait a moment.
- No AquaMeter? A simple flow meter (YF-S201) on the panel or a satellite can do the same, see
  [Sensors → Water tank via the flow meter](EN-Sensors).
- Protocol: [docs/protokolle/aquameter.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/aquameter.md)

---

← Back to [Gas and tanks](EN-Gas-and-Tanks)
