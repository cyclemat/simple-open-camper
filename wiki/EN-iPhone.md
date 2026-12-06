# iPhone and iPad

### 🍏 Live view as an "app" on the iPhone *(from 0.2.29, beta)*

There is no iPhone app in the App Store (yet). But the [live view](EN-Live-View) can be put on the home screen like an
app – with its own icon, without the address bar, and full screen in landscape. No Mac and no Apple developer account
needed.

**How to:**

1. Connect the iPhone to the same Wi-Fi as the panel (or use Tailscale when away, see below).
2. Open **Safari** and enter **`http://<panel>/live`** – `<panel>` is the panel's IP address (shown on the panel under
   **Settings → Network**) or its network name.
3. Log in with the **access password**.
4. Tap **Share** (square with arrow) → **"Add to Home Screen"** → keep the name **"S.O.C. Live"** → **Add**.
5. The caravan icon is now on the home screen and opens the live view directly.

**Good to know:**

- The home-screen "app" has its **own storage** – log in once more the first time you open it there.
- The login lasts until the panel restarts or more than four devices have logged in. Then just enter the password
  again.
- The icon needs firmware **0.2.29 or later**. With older firmware it works too, but the iPhone shows a screenshot or a
  letter instead of the caravan.
- Same controls as in the browser: **tap to switch**, **long press** for brightness or on/off; heater, Victron overview
  and levels open as whole pages.
- When something changes on the panel (tiles, pages, backgrounds), the "app" shows it by itself. After a firmware
  update it reloads the page once.
- Android works the same way (Chrome → menu → **"Add to Home screen"**), but there is also the real
  [app "S.O.C. Live"](EN-App) with built-in Tailscale.

### 🌍 When away (Tailscale)

- Install the free **Tailscale** app from the App Store on the iPhone and log in with the same account as the panel
  (see [Tailscale](EN-Tailscale)) – or use a router with Tailscale in the camper.
- In Safari open **`http://<name-in-tailnet>/live`** (or the 100.x address) and add it to the home screen as above.
  Easiest: a second icon, e.g. "S.O.C. away", next to the one for Wi-Fi.
- Tailscale must be switched on on the iPhone (VPN icon at the top), otherwise the panel can't be reached when away.

### 📱 What about a real iPhone app?

An app like the Android one is in the works. The App Store needs an Apple developer account (99 € a year) and a Mac to
build it. Without an account, anyone with a Mac can put the app on their own iPhone with Xcode (it then has to be
re-installed every 7 days). Until then, the home-screen way above is the easiest solution.

---

← Back to [Live view](EN-Live-View) · [App (Android)](EN-App)
