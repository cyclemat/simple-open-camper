# iPhone and iPad

### 📲 App "S.O.C. Live" for iPhone and iPad *(beta)*

The panel on your iPhone and iPad – like the [Android app](EN-App): tiles exactly as the panel calculates them,
tap to switch, long press opens the controls. **Tailscale is built in** (for use on the road, no Tailscale app needed).

<p align="center"><a href="https://github.com/cyclemat/soc-live-ios/releases"><b>📲 Download the app (.ipa)</b></a> ·
<a href="https://github.com/cyclemat/soc-live-ios/blob/main/docs/Guide-Xcode-EN.md"><b>📖 Guide</b></a> ·
<a href="https://github.com/cyclemat/soc-live-ios"><b>💻 Source code</b></a></p>

> 🏪 **Not in the App Store or on Google Play yet:** publishing in the stores costs money (Apple: 99 € a year).
> We are working with a partner to get the apps there. Until then, you can download them here.

- **Live view** of all pages and tiles, landscape like the panel or portrait to scroll; iPhone and iPad.
- **Heater, Victron overview, spirit level** as full pages (firmware 0.2.29 or later).
- Access password stored safely in the **keychain**, no cloud, no account, no ads.
- **Keep screen on** and **full screen** – good for a permanently mounted iPad.
- Open the **setup**: press the screen with two fingers for one second.

**Install** (iOS 16 or newer):

- **Without a Mac (easiest):** download the latest `SOCLive-….ipa` from [Releases](https://github.com/cyclemat/soc-live-ios/releases) and put it
  on the iPhone with **Sideloadly** or **AltStore** (Windows or Mac) and your own free Apple ID –
  see the [guide](https://github.com/cyclemat/soc-live-ios/blob/main/docs/Guide-Xcode-EN.md).
- **With a Mac:** build it yourself with Xcode – [guide](https://github.com/cyclemat/soc-live-ios/blob/main/docs/Guide-Xcode-EN.md).
- ⚠️ With a free Apple ID the app runs for **7 days**, then install it again (settings and password are kept).
  AltStore can renew it automatically. Without this limit only via TestFlight or the App Store.

Then enter the panel's address (on the panel under **Settings → Network**, in the panel Wi-Fi `192.168.4.1`),
allow access to the local network and enter the access password. Questions and feedback welcome on
[Discord](https://discord.gg/wvPvU5Mc6G).

### 🍏 No app at all: live view on the home screen *(from 0.2.29, beta)*

If you don't want to install anything: the [live view](EN-Live-View) can also be put on the home screen like an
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

### 🌍 Home screen when away (Tailscale)

The app above has Tailscale built in. For the home-screen way:

- Install the free **Tailscale** app from the App Store on the iPhone and log in with the same account as the panel
  (see [Tailscale](EN-Tailscale)) – or use a router with Tailscale in the camper.
- In Safari open **`http://<name-in-tailnet>/live`** (or the 100.x address) and add it to the home screen as above.
  Easiest: a second icon, e.g. "S.O.C. away", next to the one for Wi-Fi.
- Tailscale must be switched on on the iPhone (VPN icon at the top), otherwise the panel can't be reached when away.

---

← Back to [Live view](EN-Live-View) · [App (Android)](EN-App)
