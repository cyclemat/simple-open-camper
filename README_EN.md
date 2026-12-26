<p align="center">
  <img src="assets/banner.png" alt="Simple Open Camper (S.O.C.) – touch panel for your camper" width="100%">
</p>

<p align="center">
  <a href="https://cyclemat.github.io/simple-open-camper/flasher/"><img src="https://img.shields.io/badge/%E2%9A%A1_Online_flasher-F3A43B?style=for-the-badge&logoColor=1E1206&labelColor=F3A43B" alt="⚡ Online flasher" height="48"></a>
  &nbsp;
  <a href="https://cyclemat.github.io/simple-open-camper/simulator/?live&lang=en"><img src="https://img.shields.io/badge/%F0%9F%96%A5%EF%B8%8F_Live_demo-5BD38A?style=for-the-badge&labelColor=5BD38A" alt="🖥️ Live demo" height="48"></a>
  &nbsp;
  <a href="https://cyclemat.github.io/simple-open-camper/diagnose/"><img src="https://img.shields.io/badge/%F0%9F%A9%BA_Diagnostics-DD7B1F?style=for-the-badge&labelColor=DD7B1F" alt="🩺 Diagnostics" height="48"></a>
  &nbsp;
  <a href="https://github.com/cyclemat/simple-open-camper/wiki/EN-Home"><img src="https://img.shields.io/badge/%F0%9F%93%96_Manual_%28wiki%29-3C8DFF?style=for-the-badge" alt="📖 Manual (wiki)" height="48"></a>
</p>
<p align="center">Flash the firmware via USB straight from Chrome or Edge – no download, no installation.<br>
<a href="https://cyclemat.github.io/simple-open-camper/simulator/?live&lang=en">Live demo</a>: try the panel in your browser – with sample data on every page.<br>
<a href="https://cyclemat.github.io/simple-open-camper/diagnose/">Diagnostics</a>: log, commands, report for an issue and screenshot via USB – also right in the browser.</p>

<h1 align="center"><img src="assets/van-right.svg" height="36" alt=""> Simple Open Camper <img src="assets/van-left.svg" height="36" alt=""></h1>
<h3 align="center">S.O.C. – touch panel for your camper: heating, power and Victron, gas and water, fridge and lights – local, no cloud, no Home Assistant</h3>

<p align="center">
  <img src="https://img.shields.io/badge/Hardware-ESP32--P4%20%7C%20ESP32--S3-0089D0" alt="Hardware">
  <img src="https://img.shields.io/badge/Display-1024%C3%97600%20Touch-blue" alt="Display">
  <img src="https://img.shields.io/badge/Framework-Arduino%20%2F%20ESP--IDF%205-orange" alt="Framework">
  <img src="https://img.shields.io/badge/Connection-MQTT%20%7C%20Bluetooth%20LE%20%7C%20LIN-blueviolet" alt="Connection">
  <img src="https://img.shields.io/badge/Satellites-ESP32-0075A9" alt="Satellites">
  <img src="https://img.shields.io/badge/Cloud-none-brightgreen" alt="No cloud">
  <img src="https://img.shields.io/badge/License-PolyForm%20Noncommercial-blue" alt="License PolyForm Noncommercial">
  <img src="https://img.shields.io/badge/Status-Beta%20%2F%20Testing-yellow" alt="Status">
</p>

<p align="center">
  <a href="README.md">🇩🇪 Deutsch</a> · <strong>🇬🇧 English</strong>
</p>

<p align="center">
  <a href="https://discord.gg/wvPvU5Mc6G"><img src="https://img.shields.io/badge/Discord-join-5865F2?logo=discord&logoColor=white" alt="Join Discord"></a>
</p>

> **Lights, gas, heating and battery on one screen – straight over MQTT, Bluetooth and LIN bus.**

💬 **Questions, help, discussion: [Discord server](https://discord.gg/wvPvU5Mc6G)** – English in `#help`.

---

## 🚀 What is it?

An on-board panel with a touch screen for motorhomes and caravans – everything important in one place: it **controls
the heating** (Truma, Alde, diesel heater), shows **batteries, Victron and GX devices** – optionally as a whole page
like a Victron GX display –, reads **gas and tanks**, controls **fridges** and switches **lights and loads** – no Home
Assistant in between. You build the layout in the browser editor served by the panel itself.

- 🏠 Everything runs **locally** on the panel – no cloud, no account
- 📶 Own Wi-Fi possible (router mode) – no home network needed
- 🌍 Interface in German, English, Spanish and French

## ✨ What it does – in short

- 🔥 **Heating control:** Truma Combi/VarioHeat (CP Plus on the LIN bus, Combi direct, iNet X, iNet Box), Alde,
  diesel heaters – on/off, target temperature, level, boiler and energy source; Truma faults in plain language
- 🔋 **Power, Victron and GX:** Victron via Bluetooth, Cerbo GX and other GX devices, GX display view, Votronic,
  batteries with Bluetooth BMS, on the CAN bus or RS485 cable, power stations with switchable outputs
- 🧊 **Fridges:** compressor fridges (Alpicool, IceCube and others) – temperature, on/off and target temperature
- ⛽ **Gas and tanks:** Truma LevelControl, Mopeka, Senso4s, SuperSense, Simarine STRx, tank probes and contactless level sensors on satellites
- 💡 **Lights and switches:** Zigbee direct (ESP32-H2 module), Zigbee2MQTT, Shelly, ESPHome/Tasmota, WLED, relays and
  dimmers on satellites
- 🌡️ **Sensors and more:** BTHome, Ruuvi, SwitchBot, spirit level for caravans and motorhomes
- 🛰️ **Satellites:** small ESP32 boards for relays, dimmers, sensors and tank probes – via Wi-Fi or RS485
- 📲 **Remote access:** app "S.O.C. Live", live view in the browser, Tailscale, Home Assistant
- 🧩 **Rules:** automations with graphical blocks in the editor

All features in detail: **[Features in the wiki](https://github.com/cyclemat/simple-open-camper/wiki/EN-Features)**.

## 🖥️ Which panel?

⭐ **Recommendation: CrowPanel Advanced 7" with ESP32-P4** – only the P4 has enough headroom for all modules at once.

| Panel | Chip | Screen | Status |
|---|---|---|---|
| ⭐ [Elecrow CrowPanel Advanced 7" (also 9" / 10.1")](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-CrowPanel-Advanced-7-P4) | ESP32-P4 | 1024 × 600 | tested (9"/10.1" beta) |
| ⛵ [CrowPanel P4 7"/9"/10.1" NMEA2K Boat Edition](https://github.com/cyclemat/simple-open-camper/wiki/EN-NMEA2000-Boats) – separate firmware for boats (NMEA 2000, boat instruments, anchor alarm) | ESP32-P4 | 1024 × 600 | *beta* |
| [Elecrow CrowPanel Advanced 5"](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-CrowPanel-Advanced-5-P4) | ESP32-P4 | 800 × 480 | *beta* |
| [Waveshare P4 round 4"](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Waveshare-P4-4C) | ESP32-P4 | 720 × 720 | *beta* |
| [Waveshare ESP32-P4-WIFI6 without display](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Waveshare-P4-WIFI6) – operated via web interface, app and additional displays, 25 free GPIOs | ESP32-P4 | – | *beta* |
| [Guition JC1060P470 7"](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Guition-JC1060P470) | ESP32-P4 | 1024 × 600 | *beta* |
| [Guition JC8012P4A1 10.1"](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Guition-JC8012P4A1) | ESP32-P4 | 1280 × 800 | *beta* |
| [Waveshare 7B](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Waveshare-7B) | ESP32-S3 | 1024 × 600 | tested |
| [Waveshare 4.3B](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Waveshare-43B) | ESP32-S3 | 800 × 480 | *beta* |
| [Waveshare 7" without B](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Waveshare-7-800) | ESP32-S3 | 800 × 480 | *beta* |
| [Elecrow CrowPanel Advance 7" (S3)](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-CrowPanel-Advance-7-S3) | ESP32-S3 | 800 × 480 | *beta* |
| [Elecrow CrowPanel 1.46" round](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-CrowPanel-146) | ESP32-S3 | 360 × 360 | tested |
| [Freenove 2.8" Touch](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Freenove-28) | ESP32-S3 | 320 × 240 | *beta* |

*Beta* = built in, but not yet tested on real hardware. Comparison with pros and cons:
[Panels and requirements](https://github.com/cyclemat/simple-open-camper/wiki/EN-Panels-and-Requirements) ·
pin assignment per board: [Board info](https://github.com/cyclemat/simple-open-camper/wiki/EN-Board-Info).

## 📦 Getting started

1. Open the **[online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)** in Chrome or Edge on a PC,
   connect the panel via USB, choose the device and flash **"Komplett (neu einrichten)"** (complete, set up anew).
2. The panel guides you through the setup (Wi-Fi). Panels without a settings menu open their own Wi-Fi with a setup
   page at **4.3.2.1**.
3. Open `http://<panel>/` in the browser and set your own **access password** (factory default `panelsat`).
4. Add devices and tiles in the editor – everything else is in the **[manual](https://github.com/cyclemat/simple-open-camper/wiki/EN-Home)**.

Later updates via the web interface or with **"Nur Firmware (Update)"** (firmware only) in the online flasher – the
settings stay. Building it yourself with PlatformIO:
[Installation](https://github.com/cyclemat/simple-open-camper/wiki/EN-Installation) ·
[Configuration](https://github.com/cyclemat/simple-open-camper/wiki/EN-Configuration).

Something not working? The **[diagnostics page](https://cyclemat.github.io/simple-open-camper/diagnose/)** (Chrome/Edge,
USB) shows the log, detects crashes and creates a report you can attach to an issue – private data is masked.

## 🚧 Beta – testers welcome

Much of it is built from open protocol descriptions but **not yet tested on real hardware** – marked *(beta)* in the
wiki. Feedback, logs and ideas are very welcome:

- 💬 **[Discord](https://discord.gg/wvPvU5Mc6G)** – English help in `#help`, discussion, build photos, beta tests
- 🐞 Confirmed bugs as a **[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues)** – help with logs:
  [Troubleshooting](https://github.com/cyclemat/simple-open-camper/wiki/EN-Troubleshooting)
- 📝 Changes from version to version (German): **[CHANGELOG.md](CHANGELOG.md)**
- Pull requests are welcome – see [CONTRIBUTING.md](CONTRIBUTING.md)

---

## ❤ Support & donations

This project is built in my spare time. If it helps you, I'd be happy about a coffee:

**[☕ PayPal – support CycleMat](https://paypal.me/cyclemat)**

**Hardware helps just as much:** I can only add and test new panels, sensors and Victron devices when I have them here. If you'd like to support the project that way: **[🎁 My wish list on Amazon](https://www.amazon.de/hz/wishlist/ls/V9DTDQH5OGB7)**

**Old hardware wanted:** retired or broken control panels, e-blocks, heaters, sensors or battery monitors help us keep devices alive that the manufacturer no longer supports: **[🔧 Old hardware – legacy support](https://github.com/cyclemat/simple-open-camper/wiki/EN-Old-Hardware)**

No pressure, no ads, no paywalls – just open source and passion ❤

---

<a id="licence"></a>

## 📜 Licence

**[PolyForm Noncommercial 1.0.0](LICENSE)** – Copyright © 2026 cyclemat.

- ✅ **Allowed:** private use, modification and sharing – also for clubs, research and education, in each case
  without a commercial purpose.
- ❌ **Not allowed without a separate licence:** selling the firmware or devices running it, commercial installation
  or offering it as a service. **Commercial licences are granted by the copyright holder only** – please open an issue
  if you are interested.
- Parts in `src/third_party/` are under their own permissive licences (see [there](src/third_party/README.md)).
- Contributions: see [CONTRIBUTING.md](CONTRIBUTING.md).
- Versions previously distributed under GPL-3.0 remain GPL-3.0 for their recipients.

---

## 📄 Trademark notice

**Private, community-driven hobby project.**

- Not affiliated with Truma, Alde, Mopeka, Victron Energy, WLED, Shelly, Waveshare, Zigbee2MQTT, Ruuvi, SwitchBot,
  CS-BATTERIES, SuperSense (comworks), Simarine or the battery and power station makers mentioned.
- "Truma", "LevelControl", "iNet", "Alde", "Mopeka", "Victron", "WLED", "Shelly", "Ruuvi", "SwitchBot", "CS-BATTERIES",
  "SuperSense" and "Simarine" are trademarks or names of their
  respective owners and are only mentioned to describe compatibility.
- The project only connects to your own devices.
- Use at your own risk – especially when working on heating and gas systems.

---

<p align="center"><strong>CycleMat · Your lights. Your heating. Your panel.</strong></p>
