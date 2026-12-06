# Live view

### 📱 Live view (operate the panel in the browser)

- **`http://<panel>/live`** (or the **"Live"** button at the top of the editor) shows the panel with its pages and tiles
  in the browser – **tap to switch**, **long press** for brightness or on/off. Values refresh every 1.5 s.
- **Tap the heater** *(from 0.2.27, beta)*: values and controls like on the panel – on/off, target temperature (or
  ventilation level), level, boiler and energy. This also applies to the “S.O.C. Live” app, which shows this page.
- Protected by the **access password** (like the editor). On the phone "Add to Home screen" (iPhone: see [iPhone](EN-iPhone)) – it then starts like an app;
  held sideways the panel gets bigger. With **Tailscale** also from anywhere (`http://<name-in-tailnet>/live`).
- Costs the panel only processing time while someone is watching; switching uses the same paths as the screen.
- **Changes arrive on their own** *(from 0.2.29, beta)*: if tiles, pages, backgrounds or custom icons are changed on the
  panel or in the editor, an open live view shows the new state within a few seconds – no reload needed.
- **Whole pages** *(from 0.2.29, beta)*: a “Victron overview” page shows real values in the live view with brief,
  overview, levels and notifications (see [GX Display Emulation](EN-GX-Display-Emulation)), a “Heater” page shows the
  heater with controls. Before, only a preview without values was shown there.
- **Faster start** *(from 0.2.29, beta)*: the page itself is only transferred again after a firmware update; otherwise
  only the values are sent. This is most noticeable over Tailscale.
