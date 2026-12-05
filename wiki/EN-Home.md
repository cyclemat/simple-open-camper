# Simple Open Camper – Manual (English)

Control panel for motorhomes and caravans: lights, gas, heating and battery on one screen – via MQTT, Bluetooth, Zigbee
and cable.

<h2 align="center"><a href="https://cyclemat.github.io/simple-open-camper/flasher/">⚡ Open the online flasher ⚡</a></h2>
<p align="center">Flash firmware for panels, satellites and accessories via USB straight from Chrome or Edge – no download, no installation.</p>
<p align="center">💬 <a href="https://discord.gg/wvPvU5Mc6G">Discord</a> – English help in <code>#help</code> · 🇩🇪 <a href="Home">Deutsch</a></p>

An on-board panel with a touch screen for motorhomes and caravans – everything important in one place: it **controls
the heating** (Truma, Alde, diesel heater), shows **batteries, Victron and GX devices** – optionally as a whole page
like a Victron GX display –, reads **gas and tanks**, controls **fridges** and switches **lights and loads** – no Home
Assistant in between. You build the layout in the browser editor served by the panel itself.
All features in detail: [Features](EN-Features).

> 💡 **How it started:** I run Home Assistant in my own caravan – but just for lights and a few readings, that
> system draws too much power in the long run. I was looking for something more frugal. That is how the panel
> began, as a **light controller for the SMHUB Nano**: a screen on the wall that switches the Zigbee lights directly.
>
> The idea to take it further came from my
> [Truma LevelControl integration for Home Assistant](https://github.com/cyclemat/HAOS-Truma-Levelcontrol-Integration):
> if the panel can read the gas level over Bluetooth by itself, there is no need for Home Assistant for that.
> Then came tanks, Victron, the Truma heater, Alde and satellites – step by step it grew into a control panel
> for the whole camper. Hence the new name: the "Zigbee-Panel" became **Simple Open Camper**.

- 🏠 Everything runs **locally** on the panel – no cloud, no account
- 📶 Own Wi-Fi possible (router mode) – no home network needed, ideal for motorhomes
- 🧩 Every optional module can be built in or left out in `platformio.ini`
- 🌍 The panel UI is available in German, English, Spanish and French

> Some pages exist in more detail in German only so far (web interface, rules, wiring pictures for satellites) – see
> the [German manual](Home).

---

## Contents

### Getting started
- [Features](EN-Features)
- [Panels and requirements](EN-Panels-and-Requirements)
- [Board info – pin assignment and connectors per board](EN-Board-Info)
- [Installation and flashing](EN-Installation)

### Devices and functions
- Gas and tanks: [Gas and tanks](EN-Gas-and-Tanks)
- Heating: [Heating](EN-Heating) · [Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN) ·
  [Truma Combi direct (beta)](EN-Truma-Combi-Direct) · [Truma iNet Box (beta)](EN-Truma-iNet-Box) ·
  [Truma error texts (beta)](EN-Truma-Error-Texts)
- Batteries, Victron, Votronic, power stations: [Batteries and Victron](EN-Batteries-and-Victron) ·
  [GX Display Emulation](EN-GX-Display-Emulation)
- [Sensors (BTHome, Ruuvi, SwitchBot)](EN-Sensors) · [Fridge](EN-Fridge) · [Spirit level](EN-Spirit-Level) ·
  [Sound & music (P4)](EN-Sound-and-Music)
- Vehicle: [Hymer and Hobby](EN-Vehicle)
- MQTT: [Shelly, ESPHome, Tasmota and WLED](EN-Shelly-ESPHome-WLED)
- Display: [Splash screen and icons](EN-Splash-and-Icons)

### Connecting
- [RS485, Modbus and CAN](EN-RS485)
- [Wired connections (LIN, CI-BUS, Zigbee module)](EN-Wired-Connections)
- [Satellites](EN-Satellites)

### Operation and remote access
- [App "S.O.C. Live" (Android)](EN-App)
- [Live view](EN-Live-View)
- [Tailscale](EN-Tailscale)
- [Home Assistant](EN-Home-Assistant)
- [Victron Edition (own firmware)](EN-Victron-Display)

### Technical
- [Configuration (modules, languages)](EN-Configuration)
- [Troubleshooting and maintenance](EN-Troubleshooting)
- [REST API](EN-REST-API)

### Project
- [Sources and licences](EN-Sources-and-Licences)
- [Contributing and support](EN-Contributing)

---
[Code and ready-made firmware](https://github.com/cyclemat/simple-open-camper) · [Changes](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md) · [Deutsch](Home)
