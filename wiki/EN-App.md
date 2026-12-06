# App "S.O.C. Live" (Android)

### 📲 App "S.O.C. Live" (Android) *(beta)*

The panel on your phone – at home, at the campsite and on the road over mobile data. The app shows the tiles **exactly
as the panel computes them** (values, colours, levels), landscape across the whole screen.

<p><img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/app/live.png" width="49%" alt="S.O.C. Live – tiles like on the panel"> <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/app/detail.png" width="49%" alt="S.O.C. Live – all values of a battery"></p>

- **Tap** switches lights and sockets; for readings (battery, Victron, gas, sensors) a window with **all
  values** opens – for a battery e.g. state of charge, voltage, current, power, temperature and cells.
- **Tap the heater** *(from 0.2.27, beta)*: values and controls like on the panel – on/off, target temperature, level,
  boiler, energy (CP Plus, Combi direct, iNet X, iNet Box, Alde, also on a satellite).
- **Long press** on a dimmable light: brightness.
- **Tailscale is built in** – no Tailscale app needed, no open port on the router.
- You enter the panel's access password once; the app remembers it (only on the phone).

> 🏪 **Not in the App Store or on Google Play yet:** publishing in the stores costs money (Apple: 99 € a year).
> We are working with a partner to get the apps there. Until then, you can download them here.
>
> 🍏 **iPhone and iPad:** the app is also available for Apple – see [iPhone and iPad](EN-iPhone).

**Install and set up** · all versions and source code: [soc-live-android](https://github.com/cyclemat/soc-live-android)

1. Download [`soc-live.apk`](https://github.com/cyclemat/soc-live-android/releases/latest/download/soc-live.apk) to the phone and open it (Android 7 or newer, 64-bit;
   allow "install unknown apps" once).
2. Read and accept the notes.
3. **"Sign in with Tailscale"** – the browser opens the Tailscale sign-in, the phone shows up as **soc-live** in your
   tailnet. No account yet? **"Create Tailscale account"** (free for personal use).
4. The app **searches the panel in the tailnet** and connects; with several panels you tap one.
   Requirement: Tailscale is on at the panel, same account (see [Tailscale](EN-Tailscale)).
5. The first time, the panel asks for its access password – done.

**Without Tailscale** (only on the panel's Wi-Fi or the same network): on first start choose "Without Tailscale – only
on the panel's Wi-Fi" and enter the address (panel Wi-Fi: `192.168.4.1`, otherwise the IP from Settings → Network).

**Settings:** **long-press** the back button – address, Tailscale on/off, search panel again, auth key (instead of the
browser sign-in), keep screen on, full screen, delete saved password, sign out of Tailscale.
Tailscale only runs while the app is used (off after 2 min in the background).
