# Tailscale

**Settings → [Network](EN-Network)**

### 🔐 Tailscale – remote access from anywhere (P4 and round panel) *(beta)*

- Brings the panel into your **tailnet** via [microlink](https://github.com/CamM2325/microlink) (Tailscale-compatible
  client, MIT). Editor and web interface are then reachable from anywhere under the 100.x address or the name
  (e.g. `http://simply-open-camper/`, with MagicDNS), on all devices running Tailscale (phone, laptop …). The access
  password still applies. No open port on the router, no cloud in between.
- **Setup (off by default):**
  1. In the browser editor go to **Settings → Network**, scroll down to **"Tailscale (Beta)"**.
  2. Switch on **"Panel ins Tailnet bringen"**. Without an auth key the button **"Bei Tailscale anmelden"** appears after
     a few seconds – open the link, log in with your Tailscale account, approve the device. Alternatively enter an
     **auth key** from the Tailscale admin (Settings → Keys, ideally one-off and short-lived).
  3. Done: status and address are shown in the editor and on the panel under **Settings → Network**.
- The auth key and the panel's keys stay **in the panel only** (not in the firmware, not in the repo). **"Abmelden"**
  deletes them – then remove the old device in the Tailscale admin. Device name in the tailnet: field
  "Gerätename im Tailnet" (otherwise the panel's network name).
- **Tested (P4):** directly connected on the home Wi-Fi (editor in 0.3 s), via phone hotspot/mobile data through the
  Tailscale relay in Frankfurt (ping 150–200 ms, editor in 4–5 s, also several requests at once). Round panel: built,
  not tested yet.
- Costs about 105 KB flash and a little over 40 KB internal RAM – only when switched on. Not on the Waveshare (too little
  internal RAM) and not on the small displays/satellites (no PSRAM). microlink supports Headscale, but the panel can't
  configure it yet.
- Tip: other devices in the camper (satellites, GX, extra displays) are easiest to reach remotely through a router running
  Tailscale as a "subnet router" (e.g. GL.iNet).

---

← Back to [Network](EN-Network)
