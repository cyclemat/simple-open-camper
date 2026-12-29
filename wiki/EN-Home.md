# Simple Open Camper – Manual (English)

<p align="center"><img src="https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/assets/banner.png" alt="Simple Open Camper (S.O.C.) – touch panel for your camper" width="100%"></p>

<p align="center"><a href="Home">🇩🇪 Deutsches Handbuch</a> &nbsp;·&nbsp; <b>🇬🇧 English</b></p>

Control panel for motorhomes and caravans: lights, gas, heating and battery on one screen – via MQTT, Bluetooth, Zigbee
and cable.

<h2 align="center"><a href="https://cyclemat.github.io/simple-open-camper/flasher/">⚡ Open the online flasher ⚡</a></h2>
<p align="center">Flash firmware for panels, satellites and accessories via USB straight from Chrome or Edge – no download, no installation.</p>
<p align="center">🖥️ <a href="https://cyclemat.github.io/simple-open-camper/simulator/?live&lang=en">Simulator</a> – try the panel in your browser (Victron, heating, level, weather, floor plan, E-block, alarm system with sample data)</p>
<p align="center">💬 <a href="https://discord.gg/wvPvU5Mc6G">Discord</a> – English help in <code>#help</code></p>

An on-board panel with a touch screen for motorhomes and caravans – everything important in one place: it **controls
the heating** (Truma, Alde, diesel heater), shows **batteries, Victron and GX devices** – optionally as a whole page
like a Victron GX display –, reads **gas and tanks**, controls **fridges** and switches **lights and loads** – no Home
Assistant in between. You build the layout in the browser editor served by the panel itself.
All features in detail: [Features](EN-Features) · every device with manufacturer and link:
[Supported devices](EN-Supported-Devices).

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

> A few pages exist in more detail in German only so far (e.g. wiring pictures for satellites) – see the
> [German manual](Home).

---

## Contents

### Getting started
- [Features](EN-Features)
- [Supported devices and manufacturers](EN-Supported-Devices)
- [Panels and requirements](EN-Panels-and-Requirements)
- [Board info – pin assignment and connectors per board](EN-Board-Info)
- [Installation and flashing](EN-Installation)
- [Web interface – overview](EN-Web-Interface)

### Settings – structured like the panel menu

Each menu item has a page with its operation and the list of supported devices; below it every device has its own page.

- **Network**
  - [Operation: Wi-Fi and access](EN-Network)
  - [Tailscale – remote access](EN-Tailscale)
  - [Home Assistant](EN-Home-Assistant)
  - [Cellular modem (LTE)](EN-Mobile-Modem)
  - [Meshtastic (LoRa)](EN-Meshtastic)
- **MQTT**
  - [Operation: broker](EN-MQTT)
  - [ESPHome, Tasmota & co.](EN-ESPHome-Tasmota)
  - [WLED](EN-WLED)
- **Display**
  - [Operation](EN-Display)
  - [Splash screen and icons](EN-Splash-and-Icons)
- **Devices**
  - Satellites:
    - [Operation and overview](EN-Satellites)
    - [Chips and boards](EN-Satellite-Boards)
    - [Setup](EN-Satellite-Setup)
    - [Wiring (with pictures)](EN-Satellite-Wiring)
    - [Tank probes](EN-Satellite-Tank-Probes)
    - [IR satellite](EN-Satellite-IR)
    - [Calming the tilt (MPU-6050)](EN-Satellite-Tilt)
  - Extra displays:
    - [CYD 2.8"](EN-Board-CYD)
    - [Round panel 1.46"](EN-Board-CrowPanel-146)
- **Gas/Heating**
  - Gas and tanks:
    - [Operation and device list](EN-Gas-and-Tanks)
    - [Truma LevelControl](EN-Gas-Truma-LevelControl)
    - [Mopeka](EN-Gas-Mopeka)
    - [Senso4s](EN-Gas-Senso4s)
    - [Gasolina](EN-Gas-Gasolina)
    - [SkyRC PTS01 (Berger gas)](EN-Gas-SkyRC-PTS01)
    - [Simarine STRx](EN-Gas-Simarine)
    - [Garnet SeeLevel](EN-Gas-SeeLevel)
    - [AquaMeter (water)](EN-Gas-AquaMeter)
  - Heating:
    - [Operation and device list](EN-Heating)
    - [Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN)
    - [Truma Combi direct](EN-Truma-Combi-Direct)
    - [Truma LIN capture (Aventa)](EN-Truma-LIN-Capture)
    - [Truma iNet Box](EN-Truma-iNet-Box)
    - [Truma iNet X](EN-Truma-iNet-X)
    - [Truma error texts](EN-Truma-Error-Texts)
    - [Alde](EN-Heater-Alde)
    - [Diesel heater](EN-Heater-Diesel)
    - [Autoterm / Planar](EN-Heater-Autoterm)
    - [Webasto (W-Bus)](EN-Heater-Webasto)
    - [Truma Trumatic C (panel replacement)](EN-Heater-Trumatic-C)
  - [Air conditioning](EN-Air-Conditioning) (Truma Aventa, Dometic FreshJet, Gree, MaxxFan)
- **[Bluetooth search](EN-Bluetooth-Search)**
- **Victron**
  - [Operation and device list](EN-Victron)
  - [Victron via Bluetooth](EN-Victron-Bluetooth)
  - [Cerbo GX](EN-Victron-Cerbo-GX)
  - [Send to Victron GX](EN-Victron-Send-to-GX)
  - [GX Display Emulation](EN-GX-Display-Emulation)
  - [Victron Edition (own firmware)](EN-Victron-Display)
- **[Votronic](EN-Votronic)**
- **RS485 / CAN**
  - [RS485 and Modbus](EN-RS485)
  - [Solar/inverter (EPEVER, SRNE)](EN-Solar-Modbus)
  - [CAN bus](EN-CAN-Bus)
    - [CAN bridge (who sends what?)](EN-CAN-Bridge)
    - [RV-C](EN-Vehicle-RV-C)
    - [Swift / Sterling](EN-Vehicle-Swift-Sterling)
    - [Mastervolt MasterBus](EN-Vehicle-Mastervolt-MasterBus)
    - [Mastervolt Mass Combi (serial)](EN-Vehicle-Mastervolt-Mass-Combi)
    - [NMEA 2000 (Boat Edition)](EN-NMEA2000-Boats)
- **Batteries (BMS)**
  - [Operation and device list](EN-Batteries)
  - Via Bluetooth:
    - [ANT](EN-Battery-ANT)
    - [Berger](EN-Battery-Berger)
    - [CS-BATTERIES](EN-Battery-CS-BATTERIES)
    - [Daly / Bulltron](EN-Battery-Daly-Bulltron)
    - [Eco-Worthy](EN-Battery-Eco-Worthy)
    - [JBD / Xiaoxiang](EN-Battery-JBD)
    - [JK-BMS](EN-Battery-JK)
    - [LiTime / Redodo / PowerQueen](EN-Battery-LiTime)
    - [Liontron](EN-Battery-Liontron)
    - [Offgridtec](EN-Battery-Offgridtec)
    - [Power Quarry / Shentec](EN-Battery-Power-Quarry)
    - [PowerBoozt / Wattstunde Nova](EN-Battery-PowerBoozt)
    - [Renogy](EN-Battery-Renogy)
    - [SmartBat](EN-Battery-SmartBat)
    - [Super B](EN-Battery-Super-B)
    - [Vatrer](EN-Battery-Vatrer)
    - [WattCycle](EN-Battery-WattCycle)
    - [Wattstunde](EN-Battery-Wattstunde)
  - Wired:
    - [Battery on the CAN bus](EN-Battery-CAN-Bus)
    - [Battery on the RS485 cable](EN-Battery-RS485)
- **Power Stations**
  - [Operation and device list](EN-Power-Stations)
  - [Allpowers](EN-PS-Allpowers)
  - [Anker SOLIX](EN-PS-Anker-SOLIX)
  - [Bluetti](EN-PS-Bluetti)
  - [BrightEMS (Fossibot, AFERIY …)](EN-PS-BrightEMS)
  - [EcoFlow](EN-PS-EcoFlow)
  - [Renogy](EN-PS-Renogy)
- **Sensors**
  - [Operation and device list](EN-Sensors)
  - [BTHome](EN-Sensor-BTHome)
  - [Ruuvi and SwitchBot](EN-Sensor-Ruuvi-SwitchBot)
  - [More Bluetooth devices](EN-Sensor-More-Bluetooth)
  - [Thetford iNDUS](EN-Sensor-Thetford-iNDUS)
  - [Simarine tank sensors](EN-Gas-Simarine)
  - [AquaMeter water meter](EN-Gas-AquaMeter)
- **[Fridge](EN-Fridge)**
- **Vehicle**
  - [Operation and device list](EN-Vehicle)
  - [Hymer Connect](EN-Vehicle-Hymer)
  - [Hobby](EN-Vehicle-Hobby)
  - [CARAWATER water pump](EN-Water-Pump-CARAWATER)
  - [Lippert OneControl](EN-Vehicle-Lippert-OneControl)
  - [RV-C (RV CAN bus)](EN-Vehicle-RV-C)
  - [Swift / Sterling (Sargent CAN)](EN-Vehicle-Swift-Sterling)
  - [Mastervolt MasterBus](EN-Vehicle-Mastervolt-MasterBus)
  - [Mastervolt Mass Combi (serial)](EN-Vehicle-Mastervolt-Mass-Combi)
  - [Starlink](EN-Vehicle-Starlink)
  - [GPS receiver](EN-Vehicle-GPS)
  - [Vehicle CAN (doors, engine)](EN-Vehicle-CAN)
  - [Capturing vehicle CAN](EN-Vehicle-CAN-Capture)
  - [Weather](EN-Vehicle-Weather)
- **E-blocks**
  - [Overview](EN-E-Blocks)
  - [CBE DS-300 (I²C, P4)](EN-E-Block-CBE-DS300)
  - [Nordelettronica (RS485)](EN-E-Block-Nordelettronica)
- **[Shelly (BT)](EN-Shelly-Bluetooth)**
- **[LED displays (iPixel)](EN-LED-Display-iPixel)**
- **[Zigbee (radio module)](EN-Zigbee)**
- **[Spirit level](EN-Spirit-Level)**
- **[Sound & music (P4)](EN-Sound-and-Music)**
- **[Alarm system](EN-Alarm-System)**
- **Rules**
  - [Rules](EN-Rules)
  - [Phone notifications (ntfy)](EN-Rules#phone-notifications-ntfy)
- **[Backup · Info](EN-Troubleshooting)**

### Connecting
- [Wired connections (LIN, CI-BUS, Zigbee module)](EN-Wired-Connections)
- [Sensors on a satellite (with pictures)](EN-Satellite-Wiring)
- [3D print: front plates for mounting](EN-3D-Print)

### Operation and remote access
- [App "S.O.C. Live" (Android)](EN-App)
- [Live view](EN-Live-View)
- [App for iPhone and iPad](EN-iPhone)

### Technical
- [Configuration (modules, languages)](EN-Configuration)
- [Troubleshooting and maintenance](EN-Troubleshooting)
- [SOC BT-Check (read a Bluetooth device, Android)](EN-BT-Check)
- [Tools (screenshot, flasher)](EN-Tools)
- [REST API](EN-REST-API)

### Project
- [Sources and licences](EN-Sources-and-Licences)
- [Unsupported devices (and why)](EN-Unsupported-Devices)
- [Contributing and support](EN-Contributing)
- [Old hardware wanted (legacy support)](EN-Old-Hardware)

---
[Code and ready-made firmware](https://github.com/cyclemat/simple-open-camper) · [Changes](https://github.com/cyclemat/simple-open-camper/blob/main/CHANGELOG.md) · [Deutsch](Home)
