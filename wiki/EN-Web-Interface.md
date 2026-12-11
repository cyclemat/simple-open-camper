# Web interface – overview

The panel serves its own web interface. It is the **editor** (build the layout) and the **settings** at the same time.
To open it: enter the panel's address in the browser (shown on the panel under Settings → Info, e.g.
`http://192.168.0.85/`), in the panel Wi-Fi `http://4.3.2.1/`. The first time you open it you set your own access
password.

This page follows the layout of the web interface: the header bar at the top, below it devices, panel and properties,
plus the settings with their tabs and the rules. Each tab links to its detailed page.

> The web interface can be switched to English; the picture below shows the German labels.

![Layout of the web interface](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/menue_weboberflaeche.svg)

## Header bar

| Button | What it does |
|---|---|
| **Undo** (Ctrl+Z) | take back the last change to the layout |
| **Settings** | settings with all tabs (see below) |
| **Rules** | automation: when … and if … then … – see **[Rules](EN-Rules)** (P4, round panel, Freenove) |
| **Save** (Ctrl+S) | send the layout to the panel. Only then does the panel change. |

Next to it a dot shows whether the web interface is connected to the panel. If something was changed on the panel
itself while the editor was open, the editor asks on saving which version should apply.

**On a phone** the areas are stacked; at the bottom there is a bar with **Devices · Panel · Settings · Rules**.
Tip: hold the phone sideways, the panel gets bigger.

## ① Devices

On the left are all devices the panel knows: Zigbee lights and switches, gas bottles, batteries, Victron, heating,
sensors, satellites … The search field finds them quickly. **Dragging** puts a device as a tile on the current page of
the panel (or tap → add). New devices are set up in the **settings**; after that they show up here.

**Virtual switches** *(beta, since 0.2.33)*: at the very bottom of the list you create switches without a device (e.g.
"Night mode", up to 16), rename or delete them. They can be tapped as a tile, used in the [rules](EN-Rules) as trigger,
condition and action (also without a tile) and appear in [Home Assistant](EN-Home-Assistant) as switches. Their state
survives a restart.

## ② Panel

The middle shows the panel at its real size with all **pages**.

- **Move a tile:** drag it. **Size:** drag the edge or pick a preset in the properties (Compact, Standard, Wide, Tall,
  Large). The **grid** below the panel (off, 4, 8, 16 px) helps with aligning.
- **Pages:** add a page, rename it (double-click), delete it. On the panel you change pages with the tabs in the header
  bar or by swiping.
- **Long press** on a tile opens its controls – just like on the panel (brightness, colour, heater …).
- Free moving and resizing only work on a PC. "Place in a free spot" finds a gap automatically.

## ③ Properties

On the right are the settings of the selected tile: **name** on the panel, **icon** (built-in or your own, see
[Splash screen and icons](EN-Splash-and-Icons)), **size**, **colour/display** (depending on the device, e.g. level as a
bar), **move** to another page and **remove from the page**. The device itself is kept.

## ④ Settings

The tabs are named like the settings menu on the panel. Only the tabs your firmware supports are shown.

| Tab | What you set there | Details |
|---|---|---|
| **Network** | panel Wi-Fi (own network, name, channel, password), camp Wi-Fi (panel as a client), access password of the web interface, **Tailscale** (remote access), **phone notifications (ntfy)**, **Home Assistant** (access code for the integration) | [Network](EN-Network), [Installation](EN-Installation), [Tailscale](EN-Tailscale), [Rules → ntfy](EN-Rules#phone-notifications-ntfy), [Home Assistant](EN-Home-Assistant) |
| **MQTT** | broker for Zigbee2MQTT (server, port, user, base topic) **or** the built-in broker; ESPHome, Tasmota & co. via discovery. MQTT off = no Zigbee2MQTT devices, everything else keeps running. | [MQTT](EN-MQTT), [ESPHome, Tasmota & co.](EN-ESPHome-Tasmota), [WLED](EN-WLED) |
| **Display** | idle mode (start after …, display), own logo, LED ring (round panel, warn below … %), own icons, header bar on/off, network name of the panel | [Display](EN-Display), [Splash screen and icons](EN-Splash-and-Icons) |
| **Devices** | **satellites** (search, set up, password, forget) and **additional displays** | [Satellites](EN-Satellites) |
| **Gas/Heating** | Truma LevelControl, Mopeka and other gas/tank sensors; heating: Truma CP Plus, Combi direct, iNet Box, Alde, diesel heater | [Gas and tanks](EN-Gas-and-Tanks), [Heating](EN-Heating), [CP Plus](EN-Truma-CP-Plus-LIN), [Combi direct](EN-Truma-Combi-Direct), [iNet Box](EN-Truma-iNet-Box) |
| **Victron** | Victron devices via Bluetooth (key), Cerbo GX on the network | [Victron](EN-Victron), [GX Display Emulation](EN-GX-Display-Emulation) |
| **Votronic** | Votronic S-BC via Bluetooth | [Votronic](EN-Votronic) |
| **RS485 / CAN** | devices on a cable (Modbus), port 1/2, external Bluetooth module | [RS485](EN-RS485), [CAN bus](EN-CAN-Bus) |
| **Bluetooth search** | one search for all Bluetooth devices (batteries, battery monitors, charge controllers, power stations, sensors, cool boxes, heaters, Victron), grouped by kind; assign unrecognised devices by hand | [Bluetooth search](EN-Bluetooth-Search), [Batteries (BMS)](EN-Batteries) |
| **Batteries & energy** | batteries, battery monitors and charge controllers that are set up (PIN, remove) | [Batteries (BMS)](EN-Batteries) |
| **Power stations** | portable power stations (e.g. EcoFlow) | [Power stations](EN-Power-Stations) |
| **Sensors** | BTHome, Ruuvi, SwitchBot, Thetford iNDUS | [Sensors](EN-Sensors) |
| **Cool box** | compressor cool boxes via Bluetooth | [Fridge](EN-Fridge) |
| **Vehicle** | Hymer Connect, Hobby | [Vehicle](EN-Vehicle) |
| **Spirit level** | sensor, vehicle, dimensions, zero point, mounting position (assistant) | [Spirit level](EN-Spirit-Level) |
| **Sound & music** | speaker, notification tones, music from the SD card (P4) | [Sound & music](EN-Sound-and-Music) |
| **Shelly (BT)** | Shelly devices via Bluetooth | [Shelly via Bluetooth](EN-Shelly-Bluetooth) |
| **Zigbee** | Zigbee module directly on the panel (without Zigbee2MQTT): pair devices, channel, transmit power | [Zigbee](EN-Zigbee), [Wired connections](EN-Wired-Connections) |
| **Backup** | create, restore, delete a backup on the SD card | see below |
| **Info** | firmware, address, memory, radio module, firmware update, restart, debug log | [Troubleshooting and maintenance](EN-Troubleshooting) |

### Backup

With a microSD card in the panel (FAT32 or exFAT): **Back up now** creates a backup in the folder `panel/backup` –
layout, names, settings **including Wi-Fi and MQTT passwords**, gas bottles, Victron keys, logo and backgrounds.
**Restore** brings it back, **Delete** removes it. So don't leave the card lying around. Without a card, backgrounds
are stored in the internal memory and backups are not possible.

> ⚠️ The **[rules](EN-Rules)** are currently **not** part of the backup.

### Info

Shows firmware version, address, network and MQTT status, memory, last reset reason, file system, SD card and uptime.
Here you upload a **firmware file** (settings are kept), restart the panel, reload the device list and switch on the
**debug log** (see [Troubleshooting](EN-Troubleshooting)). On P4 panels the **radio module** (ESP32-C6) is shown here
too – if its firmware does not match, the panel updates it at the press of a button.

**Board** – switch board *(beta, P4 only, since 0.2.34)*: if picture or touch are wrong because the board is a different
revision (e.g. Guition V1/V2), pick the matching board here. Only boards with the same display format and the same
radio chip connection are offered, so the Wi-Fi keeps working after the restart.

**Bluetooth pre-filter in the radio chip** *(beta, P4 only, not tested on any panel)*: with the own C6 firmware
[soc-c6-hosted](https://github.com/cyclemat/soc-c6-hosted) the radio chip only passes the Bluetooth packets of the
devices that are set up (up to 64) on to the P4 – this takes load off the P4 and lifts the whitelist limit of 12. While
searching and pairing it lets everything through. To install: copy the file as `c6.bin` to the SD card, then here
under **Radio module** → "From SD file c6.bin". The panel detects the firmware by itself; with the original firmware
everything stays as before. Status: serial command `c6filter`.
