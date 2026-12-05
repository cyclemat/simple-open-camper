<p align="center">
  <img src="assets/banner.png" alt="Simple Open Camper (S.O.C.) – touch panel for your camper" width="100%">
</p>

<h1 align="center"><img src="assets/van-right.svg" height="36" alt=""> Simple Open Camper <img src="assets/van-left.svg" height="36" alt=""></h1>
<h3 align="center">S.O.C. – touch panel for your camper: Zigbee2MQTT, gas, water, heating and on-board systems – local, no cloud, no Home Assistant</h3>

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

---

## 🚧 Beta – testers and ideas welcome!

The panel runs day to day with Zigbee2MQTT (tested with **131 devices / 73 tiles**). Some modules are built from
open protocol descriptions but have **not been tested on real hardware yet**:
Mopeka with a real sensor, Truma CP Plus, Truma iNet X, Alde, WLED and Cerbo GX, most battery types and power
stations as well as the new **SuperSense**, **Simarine STRx**, **Ruuvi**, **SwitchBot** sensors, **CS-BATTERIES**
batteries, the new **[spirit level](#-spirit-level-caravan-and-motorhome-tested-with-mpu-6050)** for caravans and
motorhomes and **[sound & music](#-sound--music-p4-only-beta)** *(beta)* on the P4.

If you own one of them and want to help: feedback, logs and ideas are very welcome!

💬 **New: [Discord server](https://discord.gg/wvPvU5Mc6G)** – English help in `#help`, discussion, build photos and
beta testing. Confirmed bugs still go to [GitHub issues](https://github.com/cyclemat/simple-open-camper/issues).

---

## 🚀 About

A wall panel with a 7-inch touch screen (1024 × 600) that controls lights and switches from **Zigbee2MQTT directly
over MQTT** – no Home Assistant in between. It also reads gas bottles, tanks, Victron devices and the heating system
of your motorhome. You build the layout in the browser editor served by the panel itself.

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

> The panel UI is available in German, English, Spanish and French (`lang` in `platformio.ini`).

---

## ✨ Features

**Operation**
- 💡 **Tiles** show the real light colour (colour, white tone, brightness bar). Tap to toggle, long-press for
  brightness, colour temperature, saturation and colour wheel – only where the device supports it.
- 🗂️ **Multiple pages** (swipe or tabs), each with an optional background image (e.g. floor plan).
- ✏️ **Web editor** at `http://<panel>/`: drag & drop devices, sizes, icons (home as well as boat and technology), pages, backgrounds, names, settings,
  firmware update over Wi-Fi. Without a panel connection it starts with demo data.
- 🔒 **Access password** for the editor and web interface – you set your own on first opening.
- ⌨️ **Settings on the panel** with an on-screen keyboard (QWERTZ, ä ö ü ß).
- 🌍 **UI in German, English, Spanish or French** – more languages are easy to add.
- 🌙 **Screen saver**: dim, black (easiest on the LCD), dark clock or bouncing logo (your own PNG possible).
- 💾 **Backup to SD card**: layout, names, all settings, sensors, logo and backgrounds.
- 🕐 **Set the clock by hand** when there is no internet; otherwise via internet or browser.
- 🔋 **Battery indicator** in the top bar (level, estimated: on battery / charging / USB full).

**Devices**
- 🐝 **Zigbee2MQTT** – lights and switches, large networks too
- 🔌 **Shelly** (Gen1 and Gen2+) on the same broker
- 🧩 **ESPHome, Tasmota & co.** *(beta)* – devices with MQTT discovery show up by themselves, like satellites (sensors, switches, lights)
- 🌈 **WLED** on the same broker – on/off, brightness, colour
- ⛽ **Truma LevelControl** over Bluetooth – up to two gas bottles
- 🛢️ **Mopeka** over Bluetooth – up to four gas and tank sensors
- ⚖️ **Senso4s** *(beta)* – Basic/Plus gas cylinder scale over Bluetooth, level in % and kg
- ☀️ **Victron** over Bluetooth ("Instant Readout") – solar chargers, battery monitors, DC-DC chargers
- ⚡ **Votronic** *(beta)* – battery computer/Smart Shunt, solar chargers, chargers and DC-DC chargers via Bluetooth (S-BC) or cable (Display Link)
- 🔌 **RS485 and Modbus** *(beta)* – devices by cable instead of radio: your own satellites (relays, dimmers, sensors) are found automatically, plus Modbus relay boards from Waveshare (P4 and round panel)
- 🔋 **Victron Cerbo GX** (Venus OS) over MQTT – solar, grid/shore power, charger, battery (SOC) and DC system
- 🔥 **Truma heating** (Combi/VarioHeat) – via **CP Plus** (LIN bus), **iNet X** (Bluetooth) or the classic
  **iNet Box** (Bluetooth, *beta*)
- ♨️ **Alde hydronic heating** (Compact 3020, 3030, 3030 Plus) via LIN bus
- 🔋 **Batteries with Bluetooth BMS** – Super B, Power Quarry/Shentec, Daly/Bulltron, JBD/Xiaoxiang, CS-BATTERIES *(beta)*,
  JK-BMS, LiTime/Redodo/PowerQueen, Renogy, Eco-Worthy, ANT, Vatrer: state of charge, voltage, current, temperature,
  cells – read-only; pairing PIN or password from the manufacturer's app supported
- ⚡ **Power stations** over Bluetooth – Bluetti, Allpowers, Anker SOLIX, EcoFlow, BrightEMS (Fossibot, AFERIY, Sydpower): charge level, power, switch AC/DC output
- 💧 **SuperSense tank module** *(beta)* – up to four tank sensors over Bluetooth
- 💧 **Simarine STRx** *(STR1 tested, STR2/STR3 beta)* – tank sensors STR1/STR2/STR3 via Bluetooth broadcast, open or encrypted
- 📐 **Spirit level** *(tested with MPU-6050, Ruuvi beta)* – caravan (side and jockey wheel in cm) or motorhome (ramp height per wheel), sensor:
  satellite with MPU-6050 or Ruuvi Tag; zero point and orientation in the editor only, with a wizard
- 🔊 **Sound & music** *(beta, P4 only)* – warning and alert tones and announcements via rules through the speaker
  connector; MP3 music from the SD card comes on top as a **gimmick**
- 🌡️ **Climate sensors** *(beta)* – **Ruuvi** Tag/Air and **SwitchBot** Meter/Meter Plus/Outdoor Meter: temperature,
  humidity, pressure, CO₂ and particulate matter on the Ruuvi Air; the panel only listens, no pairing
- 🔥 **Diesel heater** *(beta)* – Vevor/Hcalory, HeaterCC/AirHeater: show and control (on/off, level, temperature)
- 🧊 **Fridge** *(beta)* – Alpicool, IceCube/Plug-in Festivals, Bodega and more: show and control (on/off, target per zone)
- 📡 **BTHome** *(beta)* – Shelly BLU (door, motion, button, H&T), Xiaomi with pvvx firmware and more, also encrypted
- 🐝 **Zigbee direct** *(beta, P4 and round panel)* – with the ESP32-H2 radio module, no Zigbee2MQTT needed: pair devices, lights,
  sockets (with power and energy), switches and sensors as tiles
- 📲 **App "S.O.C. Live"** *(beta, Android)* – the panel on your phone, Tailscale built in: tiles like on the panel, tap switches or shows all values
- 📱 **Live view** – operate the panel in the browser or on the phone (`/live`), password protected
- 🔐 **Tailscale** *(beta, P4 and round panel)* – editor and web interface from anywhere, no open port and no cloud:
  log the panel into your own tailnet via a link
- 🧩 **Rules** *(beta, P4 and round panel)* – automations with graphical blocks (Blockly) in the editor, e.g. motion light,
  light by button, dimming by button

**Three network modes**

| Mode | Description |
|---|---|
| Network | Panel and hub on your home Wi-Fi |
| Router | Panel opens its own Wi-Fi with DHCP; the SMHUB Nano joins it, the panel finds the broker automatically |
| Combined | Own Wi-Fi for the hub **and** home Wi-Fi, with internet forwarding (NAT) |

---

## 📋 Requirements

- A panel – see [Which panel?](#which-panel) for a comparison:
  **Elecrow CrowPanel Advanced 7" (ESP32-P4)** (EC-P4-7-V1.2), **Waveshare ESP32-S3-Touch-LCD-7B** (WS-S3-7B) or, as a
  small round panel, the **Elecrow CrowPanel 1.46" Rotary** (EC-S3-1.46); *(beta)* also CrowPanel Advanced 5", 9" and 10.1"
  and the round 4" panel **Waveshare ESP32-P4-WIFI6-Touch-LCD-4C** (WS-P4-4C) and the small **Freenove 2.8" Touch**
  (FN-S3-2.8)
- Only if you need Zigbee, one of these:
  - **Zigbee2MQTT** with an MQTT broker (e.g. SMHUB Nano) – on the P4 and the round panel the panel's **built-in
    broker** is enough
  - *(beta, P4 and round panel)* **Zigbee direct** via the ESP32-H2 radio module, no Zigbee2MQTT and no broker needed
- VS Code with **PlatformIO** (pioarduino, Arduino-ESP32 3.x / ESP-IDF 5.x)
- Optional: microSD card (FAT32/exFAT) for backgrounds and backups
- For CP Plus or Alde: a **LIN transceiver** (TJA1020/TJA1021/MCP2025) and an RJ12 cable

---

<a id="which-panel"></a>

## 🖥️ Which panel? – finding the right one

> ⭐ **Our recommendation: a panel with an ESP32-P4** – ideally the **CrowPanel Advanced 7"** (EC-P4-7-V1.2). Only the
> P4 has enough headroom to run all modules at once, plus its own radio chip for Wi-Fi and Bluetooth, a slot for the
> Zigbee radio module, sound and many free connectors. The other panels work too – with the limits listed below.

| Panel | Screen | Chip | Status | Pros | Cons |
|---|---|---|---|---|---|
| ⭐ **CrowPanel Advanced 7"** (EC-P4-7-V1.2) | 7", 1024 × 600 | P4 | tested | lots of headroom, all modules at once, own radio chip, Zigbee module in the slot, sound, Tailscale, rules, many free GPIOs | more expensive; battery only measurable with your own voltage divider |
| **CrowPanel Advanced 9" / 10.1"** (EC-P4-9/10.1-V1.2) | 9" / 10.1", 1024 × 600 | P4 | *beta* | like the 7", bigger screen – same firmware | not yet tested on real hardware |
| **CrowPanel Advanced 5"** (EC-P4-5-V1.0) | 5", 800 × 480 | P4 | *beta* | P4 headroom in a small case, built-in battery measurement, Zigbee slot | fewer tiles per page (3 × 3), not yet tested |
| **Round 4"** (WS-P4-4C) | round, 720 × 720 | P4 | *beta* | one big round tile, P4 headroom | no Zigbee slot, no sound yet, no settings menu on the display, not yet tested |
| **Waveshare 7B** (WS-S3-7B) | 7", 1024 × 600 | S3 | tested | cheap, battery connector with measurement, SD card, RTC | **internal RAM is tight** – not all modules at once; image glitches possible with lots of motion; only one free UART |
| **Waveshare 4.3B** (WS-S3-4.3B) | 4.3", 800 × 480 | S3 | *beta* | runs directly on 7–36 V, RS485, CAN, 2 inputs and 2 outputs | tight RAM, backlight on/off only, no free pins for LIN, not yet tested |
| **Waveshare 7" 800 × 480** (WS-S3-7, without B) | 7", 800 × 480 | S3 | *beta* | cheap, RS485 | tight RAM, backlight on/off only, no CAN, no battery display, not yet tested |
| **CrowPanel Advance 7" 800 × 480** (EC-S3-7) | 7", 800 × 480 | S3 | *beta* | IPS screen, radio module slot | tight RAM; SD card, sound and slot share pins; choose LIN pins yourself; not yet tested. **Don't mix it up** with the P4 models |
| **Round 1.46"** (EC-S3-1.46) | round, 360 × 360 | S3 | tested | small, rotary knob and LED ring – as extra display or mini panel | one tile per screen, no SD card, setup in the browser only |
| **Freenove 2.8" Touch** (FN-S3-2.8) | 2.8", 320 × 240 | S3 | *beta* | very cheap and small, 4 tiles per screen, capacitive touch, SD card, battery connector with measurement, all features of the round panel | small picture, setup in the browser only, sound not used, not tested yet |

The **CYD** (ESP32-2432S028R, 2.8") is not a panel but a Victron display, satellite or extra display. Which pins each
panel has free is listed under [Pin assignment of all panels](#-pin-assignment-of-all-panels).

**Device codes** – used for short in the text and in files: manufacturer – chip – inches – board revision (the revision
only where it matters for the firmware).

| Code | Device |
|---|---|
| **EC-P4-7-V1.2** | Elecrow CrowPanel Advanced 7" HMI (ESP32-P4), board V1.2 – later revisions accordingly V1.3 etc. |
| **EC-P4-5-V1.0** | Elecrow CrowPanel Advanced 5" HMI (ESP32-P4), 800 × 480 – own firmware *(beta)* |
| **EC-P4-9-V1.2** / **EC-P4-10.1-V1.2** | Elecrow CrowPanel Advanced 9" / 10.1" HMI (ESP32-P4), 1024 × 600 – 7" firmware *(beta)* |
| **EC-S3-7-V1.5** | Elecrow CrowPanel Advance 7" HMI (**ESP32-S3**), 800 × 480 – different chip than the P4, own firmware *(beta)* (see below) |
| **WS-S3-7B** | Waveshare ESP32-S3-Touch-LCD-7B |
| **WS-S3-4.3B** | Waveshare ESP32-S3-Touch-LCD-4.3B (4.3", 800 × 480, ESP32-S3) – own firmware *(beta)* |
| **WS-S3-7** | Waveshare ESP32-S3-Touch-LCD-7 (7" **without B**, 800 × 480, ESP32-S3) – own firmware *(beta)* |
| **EC-S3-1.46** | Elecrow CrowPanel 1.46" Rotary (round, ESP32-S3) |
| **WS-P4-4C** | Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (round 4", 720 × 720, ESP32-P4) – same interface as the round panel *(beta)* |
| **FN-S3-2.8** | Freenove FNK0104B "ESP32-S3 2.8inch Display" with touch (320 × 240, ESP32-S3) – full panel *(beta)* |
| **CYD-ESP32-2.8** | "Cheap Yellow Display" ESP32-2432S028R (2.8", ESP32) – Victron display, satellite, extra display |

#### In detail: CrowPanel Advanced 7" (P4) vs. Waveshare 7B

Both are 7 inch with 1024 × 600 pixels and run the same interface and the same editor. The difference is
the chip – and therefore how much can run at the same time.

| | **Elecrow CrowPanel Advanced 7" (ESP32-P4)** (EC-P4-7-V1.2) | **Waveshare ESP32-S3-Touch-LCD-7B** (WS-S3-7B) |
|---|---|---|
| Chip | ESP32-P4, 2 RISC-V cores, 400 MHz | ESP32-S3, 2 Xtensa LX7 cores, 240 MHz |
| Internal RAM | 768 KB – **~270 KB free** in operation | 512 KB – **~45 KB free** in operation (with Wi-Fi, Zigbee, Cerbo and Bluetooth) |
| PSRAM | **32 MB** | 8 MB (octal, 80 MHz) |
| Flash | 16 MB | 16 MB |
| Wi-Fi / Bluetooth | separate **ESP32-C6** radio chip (Wi-Fi 6, BLE 5) – takes load off the main chip | on the chip itself – Wi-Fi and Bluetooth share RAM and antenna with everything else |
| Display | IPS, MIPI-DSI, graphics acceleration (DMA2D, hardware JPEG) | parallel RGB, the image is constantly read from PSRAM |
| Battery | no measuring point on the P4 – only with your own voltage divider (2 × 100 kΩ to GPIO 49) | battery connector with voltage measurement |
| Firmware size | ~66 % of the app partition (6 MB since 0.2.7) | ~75 % of the app partition |
| Build | ~1–2 min (pre-built framework libraries) | first build 10–20 min (framework is rebuilt) |
| Environment | `crowpanel-p4` (folder `p4/`) | `waveshare-7b` |
| Where to buy | [on Amazon](https://link.amazon/B04j2pDnV) | [on Amazon](https://www.amazon.de/dp/B0FDQXKFJ5) |

**P4 – pros:** plenty of headroom, all modules at the same time; built-in MQTT broker (P4 and round panel); radio on its own chip;
steady image without a PSRAM bottleneck; planned: Zigbee directly via the ESP32-H2 radio module.
**P4 – cons:** more expensive; battery not measurable out of the box; the C6 radio chip may need a firmware update
(editor → Settings → Info, button “Update radio module”, or serial command `c6update`); early chips (revision v1.x) compute Bluetooth pairing keys wrongly with the hardware
ECC – the firmware therefore computes them in software automatically.

**Waveshare – pros:** cheap and widely available; everything on one chip; battery connector with measurement, SD card,
RTC.
**Waveshare – cons:** **internal RAM is very tight**; the image is read from the same PSRAM the panel draws into – with
full pages and a lot of movement, stripes/glitches are possible (refresh rate therefore 25 Hz); Wi-Fi and Bluetooth
share memory and antenna.

> ⚠️ **Waveshare: don't build in everything!** With UI, Wi-Fi, Zigbee2MQTT, Cerbo GX and Bluetooth the ESP32-S3 is
> **almost full** (as of 0.2.0: ~45 KB internal RAM free). Only build in the modules you really need
> (`[features]`, `[truma]`, `[alde]` in `platformio.ini`) – `check-all` is for test builds only, not for uploading.
> Also switch off Bluetooth protocols you don't use on the panel (e.g. iNet X without pairing): disabled modules
> use no RAM. If you want many modules at the same time, choose the **P4**.

#### More CrowPanel Advanced (ESP32-P4): 5", 9" and 10.1" *(beta, not yet tested)*

| Panel | Pixels | Firmware | Where to buy |
|---|---|---|---|
| **CrowPanel Advanced 5"** (EC-P4-5-V1.0) | 800 × 480 | **own variant** `panel-crowpanel-p4-5.bin` (environment `crowpanel-p4-5`), in the online flasher "CrowPanel Advanced 5" (Beta)" | [on Amazon](https://link.amazon/B0dm5UhlV) |
| **CrowPanel Advanced 9"** (EC-P4-9-V1.2) | 1024 × 600 | the **7"** one (`panel-crowpanel-p4.bin`) – should work | [on Amazon](https://link.amazon/B08MuMOni) |
| **CrowPanel Advanced 10.1"** (EC-P4-10.1-V1.2) | 1024 × 600 | the **7"** one (`panel-crowpanel-p4.bin`) – should work | [on Amazon](https://link.amazon/B01JFBGPf) |

- **9" and 10.1":** according to Elecrow's documents (board V1.2) wired exactly like the 7" model – same display driver
  (EK79007, MIPI-DSI), same pins for touch, backlight, SD card and radio chip, same timings. The **7" firmware should
  therefore run unchanged**; the online flasher offers its own entry for both with exactly this firmware.
- **5":** different hardware – the display is connected in **parallel (RGB, 16 bit)** instead of MIPI-DSI, backlight
  and speaker amplifier are switched by a small helper controller (STC8, I2C), the ESP32-C6 radio chip uses other pins.
  Hence an **own firmware** with 800 × 480; the editor adapts to the panel's size. Tiles are arranged smaller (3 × 3
  instead of 5 × 4 per page). The **Zigbee radio module (ESP32-H2)** fits the same socket as on the 7" (the firmware
  talks to it via GPIO 31/32 instead of 27/28 there). **Battery** (3.7 V, connector J3): the 5" measures it itself
  via the STC8 – the voltage is shown in the top bar as on the Waveshare. UART
  socket for RS485 etc.: GPIO 48 (RX) / 47 (TX) as on the 7" – set the DIP switch to UART.
- If you have one: please try it and report as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues)
  (picture, touch, backlight, Wi-Fi, Bluetooth, SD card, sound).

#### Don't mix them up: CrowPanel Advance 7" with 800 × 480 (ESP32-S3) – own firmware *(beta, untested)*

Under an almost identical name Elecrow also sells a **7" panel with 800 × 480** (model DIS02170A, "CrowPanel Advance
7.0 HMI ESP32 AI Display"). It looks like a big 5", but it has **no ESP32-P4 – it has an ESP32-S3**. The P4 firmware
(including the 5" one) does **not** run on it – so it gets its **own firmware** (`crowpanel-s3-7`, in the online
flasher "CrowPanel Advance 7" with ESP32-S3"). All 7" panels with a **P4** have 1024 × 600.

| | **CrowPanel Advanced 5"** (EC-P4-5-V1.0) | **CrowPanel Advance 7" 800 × 480** (EC-S3-7-V1.5) |
|---|---|---|
| Chip | ESP32-P4, 2 cores RISC-V, 400 MHz | ESP32-S3-WROOM-1-N16R8, 2 cores Xtensa LX7, 240 MHz |
| Internal RAM | 768 KB | 512 KB – as tight as on the Waveshare |
| PSRAM / flash | 32 MB / 16 MB | 8 MB / 16 MB |
| Wi-Fi / Bluetooth | own radio chip ESP32-C6 (Wi-Fi 6) | inside the S3 (Wi-Fi 4, BLE 5) |
| Display | 5", 800 × 480, parallel RGB | 7" IPS, 800 × 480, parallel RGB, driver SC7277 |
| Touch | GT911 | GT911 (I2C 0x5D, GPIO 15/16) |
| Backlight, amplifier | helper controller STC8 (I2C) | helper controller STC8H1K28 (I2C 0x30) – from board V1.2, V1.0 still uses a PCA9557 |
| Sound | I2S, amplifier via STC8 | I2S speaker and I2S microphone |
| SD card | own pins | SPI on GPIO 4/5/6 – **shares pins** with sound and the radio module |
| Radio module socket (H2, C6, LoRa, nRF24) | yes, own pins (GPIO 31/32) | yes, but a **function switch S0/S1** selects radio module **or** microphone/speaker **or** SD card |
| Battery | connector J3, measured via STC8 | PH2.0 with charger; voltage measurement not described by Elecrow |
| UART sockets | GPIO 48/47 | UART0 GPIO 44/43, UART1 GPIO 19/20 |
| Boards | V1.0 | V1.0 – V1.5 (on sale V1.4/V1.5; V1.4 = different button, V1.5 = silkscreen or touch connector only) |
| Firmware here | own variant *(beta)* | own variant `crowpanel-s3-7` *(beta, untested)* |
| Where to buy | [on Amazon](https://link.amazon/B0dm5UhlV) | [on Amazon](https://link.amazon/B06Ek5hg3) |

- **In common** they only have the 800 × 480 resolution, the GT911 touch chip and the helper-controller idea for
  backlight and amplifier. Chip, memory, radio and all pins differ.
- **The firmware** is the Waveshare 7B one (same chip, same memory) with the 800 × 480 interface – all modules,
  Bluetooth devices, batteries, Victron, Cerbo GX and the [GX Display Emulation](#-gx-display-emulation-beta).
  Display, touch and backlight follow Elecrow's examples (board V1.0 with PCA9557, V1.2 and V1.3–V1.5 with STC8 – the
  firmware detects this by itself).
- **Limitations:** SD card only with the function switch S0/S1 set to "SD"; the Zigbee radio module in the socket and
  sound are not used (yet); no LIN pins preset (GPIO 15/16 are the I²C bus here – enter free pins in the web interface
  under Gas/Heating); no battery reading. Brightness: V1.3–V1.5 stepless, V1.0 on/off only, on V1.2 only "on"
  is known.
- **Nothing tested** on real hardware yet – please report as a
  [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) (display, touch, backlight, WiFi, Bluetooth, SD card).
- Data from Elecrow's [wiki](https://www.elecrow.com/wiki/ESP32_Display-7.0_inch%28Advance_Series%29wiki.html) and
  [GitHub](https://github.com/Elecrow-RD/CrowPanel-Advance-7-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480); the
  speaker and SD card pins partly contradict each other there – check the schematic before soldering.

**Round panel – Elecrow CrowPanel 1.46" Rotary** (EC-S3-1.46; ESP32-S3R8, 8 MB PSRAM, 16 MB flash, round 360 × 360, rotary knob,
LED ring; environment `crowpanel-146`, folder `crowpanel146/`): small panel or additional display with one tile per
screen. No settings menu – set up in the browser (own Wi-Fi with captive portal). Where to buy:
[on Amazon](https://link.amazon/B02xEzSrj).

#### Round 4" panel – Waveshare ESP32-P4-WIFI6-Touch-LCD-4C *(beta, not yet tested)*

WS-P4-4C: ESP32-P4 with ESP32-C6 radio chip (Wi-Fi 6, BLE 5), 32 MB PSRAM, 32 MB flash, round 4" IPS display
**720 × 720** (MIPI-DSI, JD9365 driver), GT911 touch, SD card. Where to buy: [on Amazon](https://link.amazon/B0jhvEjNU).

- **Same interface as the round 1.46" panel**, just twice the size: one large round tile per screen, **swipe left/right**
  = next device, **swipe up/down** = the device's values one at a time in large print, tap = switch. No settings menu
  on the display – set up in the browser (own Wi-Fi with captive portal at 4.3.2.1). No rotary knob, no LED ring.
- **Two firmware files because of the chip revision:** Waveshare's examples are set up for the ESP32-P4 **revision
  v3.x**, but there are also boards with the older chip – for v3.x use `panel-waveshare-p4-4c.bin` (environment `waveshare-p4-4c`, own
  folder `p4-rund4/` with its own framework). For boards with the **older chip v1.x** there is
  `panel-waveshare-p4-4c-r1.bin` (environment `waveshare-p4-4c-r1` in `p4-sock32/`). `esptool` shows the revision when
  connecting ("Chip is ESP32-P4 (revision v3.1)"); if one file does not start, use the other.
- **Not included yet:** sound (the board has an ES8311 codec that needs its own driver) and the Zigbee radio module (no
  slot; possible via the UART socket).
- The radio chip pins (SDIO) are Espressif's default assignment for the P4 (Waveshare's examples don't set their own).
  If the panel reports that the radio chip does not respond, please open a
  [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) – likewise for anything else (picture, touch,
  backlight, Wi-Fi, Bluetooth, SD card).

#### Small panel – Freenove 2.8" Touch (FNK0104B) *(beta, untested)*

FN-S3-2.8: ESP32-S3R8 (8 MB PSRAM, 16 MB flash), 2.8" display **320 × 240** (ILI9341 via SPI), capacitive touch
(FT6336U, no calibration), microSD, battery connector with charger and voltage measurement, RGB LED, USB-C.
Environment `freenove28-panel` (folder `crowpanel146-sock32/`), in the online flasher "Freenove 2,8" Touch (Beta)".
Where to buy: [on Amazon](https://link.amazon/B06VUf9V0).

- **Full panel** with all features of the round panel (Bluetooth devices, Victron, Cerbo, heater on the LIN bus,
  Zigbee module, rules, broker, Tailscale, Home Assistant). The interface shows **4 tiles per screen** (2 × 2):
  **swipe left/right** = next four tiles, **tap** = control page (heater, cool box, power station, MultiPlus) or the
  device values one by one in large type (swipe up/down). The info page comes last.
- No settings menu on the display – setup is done in the browser (own Wi-Fi with captive portal at 4.3.2.1).
- Free for your own devices: the **"Expanded IO"** connector (GPIO 2, 3, 14, 21, 3.3 V levels). The **Zigbee radio
  module** goes to **GPIO 21 (TX) / 14 (RX)**; GPIO 2 and 3 stay free, e.g. for the LIN bus.
- **Not used yet:** speaker (ES8311 codec); the RGB LED stays off.
- The same device also works as an **extra display** and a **satellite with display** (environments `freenove28-remote` and
  `freenove28` in the `satellite/` folder, same interface as the CYD).

#### Small Waveshare 4.3" – ESP32-S3-Touch-LCD-4.3B *(beta, untested)*

The small Waveshare is interesting for campers because it runs **directly on 7–36 V** and already has **RS485, CAN and
two isolated inputs and two isolated outputs** on its screw terminal. It has its **own firmware** (`waveshare-43b`, in
the online flasher "Waveshare 4,3" (4.3B, Beta)") – but nothing has been tested on a real device yet.

👉 **Where to buy:** [on Amazon](https://link.amazon/B07nuFtvu)

| | Waveshare ESP32-S3-Touch-LCD-4.3B (WS-S3-4.3B) |
|---|---|
| Chip | ESP32-S3 (module ESP32-S3-WROOM-1-N16R8), dual core, 240 MHz – like the 7B |
| Memory | 16 MB flash, 8 MB PSRAM |
| Display | 4.3" IPS, **800 × 480**, parallel RGB, GT911 touch (5 points) |
| Power | **7–36 V DC** or USB-C 5 V; connector for a 3.7 V battery |
| RS485 | on the screw terminal, automatic send/receive switching, 120 Ω termination via switch |
| CAN | on the screw terminal (TJA1051 transceiver), 120 Ω termination via switch |
| Inputs/outputs | **2 inputs** (5–36 V, optocoupler, dry contact or NPN/PNP) and **2 outputs** (open drain, up to 450 mA, 5–36 V) |
| Other | SD card, PCF85063 real-time clock with battery holder, I²C terminal |

**What's in:**

- The usual panel interface, fitted to 800 × 480 (like the CrowPanel 5"), with all modules of the 7B and the
  [GX Display Emulation](#-gx-display-emulation-beta).
- **RS485** for satellites and Modbus devices, preset to GPIO 43/44 (module off by default). Log output therefore goes
  over USB.
- **CAN** as a general base, off by default and listen-only at first; what it will be used for (Victron VE.Can,
  batteries with a CAN BMS …) comes later.
- The **two inputs and two outputs** as tiles *(beta, untested)*: in the device list under **"Klemme"** (terminal) –
  inputs DI0/DI1 as a state (e.g. door, ignition or a shore power contact), outputs DO0/DO1 as switches. Serial: `dio`,
  `do 0 ein`.

**Still open:** backlight on/off only, no LIN pins preset (GPIO 15/16 are CAN –
enter free pins in the web interface under Gas/Heating).

Good to know: the 4.3B is wired differently from the 7B inside. GPIO 15/16 carry CAN here, not the UART header, and the
expander pins for the inputs and the SD card are assigned differently. The 7B firmware therefore does **not** run on the
4.3B – please do not flash it.

#### Waveshare 7" with 800 × 480 – ESP32-S3-Touch-LCD-7 *(beta, untested)*

Not to be confused with the **7B** (1024 × 600): Waveshare also sells the 7" **without the "B", with 800 × 480**.
Inside it is built almost like the 4.3B (same display wiring, touch and CH422G IO expander). It therefore gets its
**own firmware** (`waveshare-7-800`, in the online flasher "Waveshare 7" mit 800 × 480 (ohne B, Beta)") with the 800 × 480 interface – the 7B firmware does **not** run on it.

👉 **Where to buy:** [on Amazon](https://link.amazon/B09RoDgOg)

| | Waveshare ESP32-S3-Touch-LCD-7 (WS-S3-7) |
|---|---|
| Chip | ESP32-S3 (module ESP32-S3-WROOM-1-N16R8), 2 cores, 240 MHz – like the 7B |
| Memory | 16 MB flash, 8 MB PSRAM |
| Display | 7" IPS, **800 × 480**, parallel RGB, GT911 touch (5 points) |
| Power | USB-C 5 V; connector for a 3.7 V battery |
| RS485 | GPIO 15/16, send/receive switches automatically |
| CAN | GPIO 19/20 – **the same pins as USB**, so the firmware does **not use** it |
| Other | SD card, I²C connector, USB-UART port |

**What's in:** the usual panel interface at 800 × 480 (like the 4.3B and CrowPanel 5"), all modules of the 7B –
Bluetooth devices, batteries, Victron, Cerbo GX, Truma, satellites … – and the
[GX Display Emulation](#-gx-display-emulation-beta). **RS485** is preset to GPIO 15/16 (module off by default).

**What's missing or different:**

- **No CAN:** it sits on the USB pins; switching it on would cut off USB (flashing, log).
- **No LIN pins preset** (Truma, Alde): GPIO 15/16 – the UART header on the 7B – are RS485 here. Enter free pins in
  the web interface under Gas/Heating.
- **Backlight on/off only** (the IO expander has no PWM), **no battery reading**.
- **Nothing tested** on real hardware yet – please report as a
  [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) (display, touch, backlight, WiFi, Bluetooth, SD card).

### 🔌 Connectors and free GPIOs on the CrowPanel P4

Taken from Elecrow's Eagle schematic **V1.2**
([schematic as PDF](https://github.com/Elecrow-RD/CrowPanel-Advanced-7inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/blob/master/Eagle_SCH%26PCB/1.2/ESP32-P4%20Display%207.0%20inch%20V1.2.pdf) ·
[folder with the Eagle files](https://github.com/Elecrow-RD/CrowPanel-Advanced-7inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/tree/master/Eagle_SCH%26PCB/1.2)).
For other board revisions compare with the silkscreen before soldering. All signals are **3.3 V** unless stated
otherwise. The 5 V pins are for power only – **never connect them to a GPIO**.

**GPIO header J7 (2 × 12 pins, top edge)** – eleven GPIOs **directly on the P4**, no series resistors or pull-ups:

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | 3V3 | 2 | 5 V |
| 3 | 3V3 | 4 | 5 V |
| 5 | 3V3 | 6 | 5 V |
| 7 | GND | 8 | GND |
| 9 | **GPIO 2** | 10 | GND |
| 11 | **GPIO 3** | 12 | **GPIO 54** (ADC) |
| 13 | **GPIO 4** | 14 | **GPIO 53** (ADC) |
| 15 | **GPIO 5** | 16 | **GPIO 52** (ADC) |
| 17 | **GPIO 25** | 18 | **GPIO 51** (ADC) |
| 19 | **GPIO 49** (ADC) | 20 | **GPIO 50** (ADC) |
| 21 | GND | 22 | GND |
| 23 | GND | 24 | GND |

Pin numbers as in the schematic (odd row / even row); the silkscreen on the board is what counts.

- **GPIO 49–54:** ADC2 channels 0–5 (analog up to ~3.1 V). GPIO 49 is the intended pin for the battery voltage divider
  (see the table above); the other five are free.
- **GPIO 2–5:** low-power pins (deep-sleep wake-up, touch pads), digital only. **GPIO 25:** digital.
- Any of these pins can take any peripheral via the GPIO matrix: UART, I²C, SPI, CAN (TWAI), PWM, 1-Wire. Free hardware
  UARTs: **1, 2 and 4** (0 = USB console, 3 = Zigbee radio module). Load: a few mA per pin – relays and LEDs always
  through a driver.

**Usable in the firmware:** LIN for CP Plus/Alde (web interface → Gas/Heating, preset to the UART1 socket 48/47),
Hobby CI-BUS and Votronic Display Link (Settings → Vehicle or Votronic: choose UART and pins), battery measurement
(GPIO 49). Your own sensors (DS18B20, tank probes …) still go on **satellites** – there is no setting for them directly
on the panel yet.

**Other sockets**

| Socket | Pins | GPIO / notes |
|---|---|---|
| **UART1** (HY2.0-4P, J2) | 1 RX, 2 TX, 3 3V3, 4 GND | **GPIO 48 (RX) / 47 (TX)**, directly on the P4, 3.3 V – free, e.g. for Hobby, Votronic, an RS485 transceiver or a LIN transceiver |
| **I2C** (HY2.0-4P, J13) | 1 SCL, 2 SDA, 3 3V3, 4 GND | I²C1 **GPIO 46 (SCL) / 45 (SDA)** through level shifters (BSS138), 3.3 V; same bus as the touch controller (0x5D) and the module slot – more devices with a free address are possible, but the firmware does not read anything there yet |
| **UART3-IN** (XH2.54-4P, J10) | 1 TX, 2 RX, 3 5 V in, 4 GND | **GPIO 34 (TX) / 33 (RX)** through MOSFET level shifters with **5 V level**; also the panel's 5 V power input. GPIO 34 is a strapping pin – a device pulling the line low at power-up can disturb booting |
| **Module slot** (2 × 7 pins, J9/J11) | SPI, UART, I²C, 3V3 (own regulator), 5 V | SPI2 **GPIO 8/7/6** (SCK/MISO/MOSI), **GPIO 9/10**, UART2 **GPIO 27 (TX) / 28 (RX)**, I²C1. Occupied by the Zigbee module (H2) when plugged in – without a module GPIO 6–10, 27 and 28 are free on the socket strips |
| Speakers (2 × PH2.0, J4/J6) | left / right | I²S **GPIO 22/21/23**, amplifier enable **GPIO 30** – see [Sound & music](#-sound--music-p4-only-beta) |
| Battery (PH2.0, J3) | +, – | TP4059 charger; only the STC8 auxiliary controller measures the voltage, not the P4 → voltage divider to GPIO 49 |
| microSD (J5) | – | SDMMC **1 bit**: CLK 43, CMD 44, D0 39 (D1/D2 are not wired to the P4) |
| USB-C "UART" (J1) / "USB" (J16) | – | CH340K → **GPIO 37/38** (UART0: console, flashing) / native USB of the P4 (not used by the firmware) |
| Camera (24-pin FPC) | – | MIPI-CSI, I²C2 **GPIO 12/13**, reset **GPIO 11** – not used |
| STC8 (1 × 4, J8) | TX, RX, 3V3, GND | Programming header of the STC8H1K08 auxiliary controller (battery, charging) – **not a GPIO port** |

**Fixed** (do not use): 0/1 clock crystal · 6–10, 27/28 module slot · 11–13 camera · 14–19 SDIO to the C6 radio chip ·
20 microphone · 21–24, 26 I²S · 29 backlight power · 30 amplifier · 31 backlight (PWM) · 32 C6 reset · 33/34 UART3
socket · 35 BOOT button · 36 download strapping · 37/38 UART0 · 39/43/44 SD card · 40/42 touch · 41 LCD reset ·
45/46 I²C1 · 47/48 UART1 socket.

### 📌 Pin assignment of all panels

Which pins the firmware itself needs on each panel, and what is left for your own devices (LIN for CP Plus/Alde, Hobby
CI-BUS, Votronic, RS485) and the Zigbee radio module (H2). Source: the firmware's pin tables (`src/board_p4_boards.cpp`,
`src/app_config.h`, `src/board_crowpanel146.cpp`), taken from the makers' schematics and examples. All GPIOs are
**3.3 V** unless stated otherwise – never connect 5 V or 12 V directly; LIN always needs a transceiver
(TJA1020/TJA1021/MCP2025). Anything marked "per maker" should be measured on your own board before soldering.

| Panel | Free for your own devices | Zigbee radio module (H2) | Used by the firmware |
|---|---|---|---|
| **CrowPanel Advanced 7"** (EC-P4-7-V1.2, P4) | UART1 socket: **GPIO 48 (RX) / 47 (TX)**; header J7: **GPIO 2–5, 25, 50–54** (49 = battery measurement); free UARTs 1, 2, 4 – details [above](#-connectors-and-free-gpios-on-the-crowpanel-p4) | slot J9/J11, UART3 **GPIO 27 (TX) / 28 (RX)** | display MIPI-DSI, LCD reset 41, backlight 31 · touch I²C 45/46, INT 42, reset 40 · radio chip C6 SDIO 14–19, reset 32 · SD 39/43/44 · sound I²S 21–23, amplifier 30 · UART0 37/38 |
| **CrowPanel Advanced 9" / 10.1"** (EC-P4-9/10.1-V1.2, P4) | same as the 7" (same board per Elecrow – not checked ourselves) | same as the 7" | same as the 7" |
| **CrowPanel Advanced 5"** (EC-P4-5-V1.0, P4) | UART socket: **GPIO 48 (RX) / 47 (TX)** (DIP switch to UART); other header pins not checked yet | slot, **GPIO 31 (TX) / 32 (RX)** | display RGB 2–19, 40, 41 · touch I²C 45/46 (also the STC8 helper for backlight/amplifier), INT 42, reset 36 · radio chip C6 SDIO **49–54**, reset 20 (so no battery measurement on 49 – the STC8 measures) · SD 39/43/44 · sound I²S 21–23 · UART0 37/38 |
| **Round 4"** (WS-P4-4C, P4) | connectors not checked against the schematic yet | no slot – not planned yet | display MIPI-DSI, LCD reset 27, backlight 26 · touch I²C 7/8 · radio chip C6 SDIO 14–19, reset 54 · SD 39/43/44 · UART0 37/38 · sound (ES8311) not used yet |
| **Waveshare 7B** (WS-S3-7B, S3) | UART header **GPIO 15/16** (switch to "UART" – on "RS485" the RS485 converter sits there); enough for **one** device. GPIO 6 is free, not checked whether it is broken out | – | display RGB 0–3, 5, 7, 10, 14, 17, 18, 21, 38–42, 45–48 · I²C 8/9 (touch, IO expander 0x24), touch INT 4 · SD 11/12/13 (CS via IO expander) · USB 19/20 (CAN shares them, not used) · UART0 43/44 · 26–37 flash/PSRAM |
| **Waveshare 4.3B** (WS-S3-4.3B, S3) | screw terminal: **RS485** (GPIO 43/44, preset), **CAN** (GPIO 15/16), **2 inputs, 2 outputs** (via the IO expander). No free GPIOs for LIN | – | display RGB as 7B · I²C 8/9 (touch, IO expander CH422G), touch INT 4 · SD 11/12/13 · USB 19/20 (log via USB only) |
| **Waveshare 7" 800 × 480** (WS-S3-7, S3) | **RS485** GPIO 15/16 (preset). No free GPIOs for LIN | – | display RGB as 7B · I²C 8/9 (touch, CH422G), touch INT 4 · SD 11/12/13 · USB 19/20 (CAN shares them, so off) · UART0 43/44 (USB-UART socket) |
| **CrowPanel Advance 7" 800 × 480** (EC-S3-7, S3) | per Elecrow UART1 socket GPIO 19/20 (= the S3's USB pins) – not used by the firmware yet; no free GPIOs for LIN | slot present, not used yet (function switch S0/S1) | display RGB 3, 7, 9–14, 17, 18, 21, 38–42, 45–48 · I²C 15/16 (touch 0x5D, STC8 0x30), touch INT 1 · SD 4/5/6 (only with switch on "SD") · UART0 43/44 |
| **Round 1.46"** (EC-S3-1.46, S3) | UART socket at the back: **1 = RX (GPIO 44), 2 = TX (GPIO 43)**, 3 = 5 V, 4 = GND – **5 V levels**; either the Zigbee module **or** another device | on the UART socket (regulator and level shifter needed, see [wired connections](#-wired-connections-lin-bus-and-ci-bus)) | display SPI 3, 9, 10, 11, reset 14, backlight 46 · power rails 1/2 · touch I²C 6/7, INT 5, reset 13 · rotary knob 41/42/45 · LED ring 48 (data), 17 (power) · power LED 40 · USB 19/20 · no SD card |
| **Freenove 2.8" Touch** (FN-S3-2.8, S3) | "Expanded IO" connector: **GPIO 2, 3, 14, 21** (3.3 V; 14/21 are taken by the Zigbee module, GPIO 3 is a strapping pin) | "Expanded IO" connector: **GPIO 21 (TX) / 14 (RX)** | display SPI 10–13, DC 46, backlight 45 · touch I²C 15/16, INT 17, reset 18 (bus shared with the ES8311 codec) · SD (SDMMC) 38–41, 47, 48 · battery measurement 9 · RGB LED 42 · USB 19/20 |

- **Strapping pins** (do not pull to ground at power-up): ESP32-S3 GPIO 0, 3, 45, 46; ESP32-P4 GPIO 34–38.
- **LIN (CP Plus, Alde)**, Hobby CI-BUS, Votronic and RS485: UART and pins are chosen in the web interface; the panel
  checks whether another module already uses them.

---

## 📦 Installation

1. Install VS Code and PlatformIO, open this folder (path without spaces, e.g. `C:\zp\simply-open-camper`).
2. Connect the board to the USB-C port labelled **"UART"** – that is also where the logs come out.
3. Choose the environment: `waveshare-7b`, `crowpanel-p4` or `crowpanel-146` (in the PlatformIO menu), then
   **PlatformIO: Upload**. On the Waveshare the **first build takes 10–20 minutes** because the Arduino framework is
   rebuilt with custom settings (XIP from PSRAM against flicker, NAT for combined mode).
4. Before uploading, the terminal waits for **Enter** – time to plug in.
5. The panel then guides you through the setup.
6. When you first open the editor (`http://<panel>/`), set your own **access password** (factory default
   `panelsat`). Forgotten? Reset it on the panel under **Settings → Network** (round panel: serial command `webpw`).

### 🛠 Maintenance and diagnostics

- **⚡ [Online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) (easiest):** open it in the browser (Chrome or Edge on a PC), connect the device via USB,
  pick the firmware – no download, no installation. Sections **Panels** and **Satellites and accessories**, per device
  **"Firmware only (update)"** (settings stay) or **"Complete (set up anew)"**; P4 and round panel also in
  **Español** and **Français**.
- ⚠️ **P4 from 0.2.7: new flash layout** (2 × 6 MB program instead of 2 × 4 MB, the firmware no longer fitted). Flash
  **"Firmware only (update)"** once with the online flasher – it writes the new layout too, **settings stay** (Wi-Fi,
  devices, passwords). The **file system is empty afterwards**: back up the tile layout, rules, background and logo
  images first (Settings → Backup to SD) and restore them afterwards. An update via the web interface is rejected by a
  P4 with the old layout ("file too large") – then once via USB.
- **Web flasher on your own computer:** double-click **`flasher.bat`** in the project folder (or `python tools/flasher.py`). It starts a small
  web server for this computer only and opens **http://localhost:8765/flasher/** with the sections **Panels** and
  **Satellites and accessories**. Per device: firmware from the **GitHub release** or the **locally built** one, and
  **"Nur Firmware (Update)"** (settings stay) or **"Komplett (neu einrichten)"** (everything erased). Chrome or Edge.
- **Debug log (troubleshooting):** switch on in the web interface (panel: editor → Settings → Info; satellites,
  Victron display, extra displays: card "Fehlersuche"), **off by default**. Records every firmware message with the
  time, plus memory, Wi-Fi and connections (MQTT, Cerbo …) every 60 s and the reason for the last restart (crash,
  watchdog, brownout). With an SD card (P4, Waveshare, CYD with card slot) as files `log-NNNNN.txt` (up to 1 MB each,
  the last 10; panel: `panel/logs`, CYD: `logs`), otherwise the last 8–64 KB in memory. View, download and delete
  right in the browser. When off it uses no memory.
- **Radio module (P4):** the ESP32-C6 radio chip (Wi-Fi/Bluetooth, ESP-Hosted) has its own firmware. If it does not match
  the panel firmware, editor → Settings → Info and the panel's Info page show the versions and the button **Update radio
  module**: the panel downloads the matching file from the internet and writes it itself (about a minute), then restarts.
  Without internet: put the file as `c6.bin` on the SD card and use “From SD file”. No automatic update. The online
  flasher cannot reach the radio chip (it sits behind the P4 on the SDIO bus).
- `tools/embed_web.py` packs the editor gzip-compressed into the firmware on every build.
- `tools/upload_wait.py` waits for Enter before uploading (`PANEL_UPLOAD_NOWAIT=1` disables it).
- `pio run -e check-all` builds a test variant with **all** modules (not meant for uploading).
- **32 instead of 16 network sockets (P4 and round panel)**: since 0.2.8 the published firmware files come from the
  environments `crowpanel-p4-sock32` and `crowpanel-146-sock32` (own project folders `p4-sock32/` and
  `crowpanel146-sock32/`). The web server, built-in MQTT broker, Tailscale, Home Assistant and UDP share the socket pool;
  with 16 the web server hung when many services ran at once. The socket count is baked into the precompiled framework
  libraries, so the **first build** recompiles them (**1–2 hours**, own package folder, the normal environments stay
  untouched). On the P4 the versions of the radio-chip components are pinned (`tools/pin_components.py`, otherwise no
  Wi-Fi). These environments also keep the Bluetooth host memory and (P4) the network buffers in PSRAM, give the
  Bluetooth host task a larger stack, and the round panel allows 5 instead of 3 simultaneous Bluetooth connections. The
  environments `crowpanel-p4` and `crowpanel-146` (16 sockets, 3–4 minute build) remain as a fallback. Tested on the P4,
  not yet on the round panel *(beta)* – if it causes problems, we go back to 16.
- **Bluetooth and Wi-Fi share the antenna.** The continuous scan (Victron, Mopeka, Ruuvi …) therefore listens only
  12–15 % of the time; new values arrive roughly every 5–10 s, the tile shows their age. When no search is running, the
  panel listens only to the configured devices (controller whitelist, up to 12 devices) – other devices on the campsite
  no longer load it. After start-up and every 10 minutes (if a device is missing) it listens openly for one minute. While
  the editor or the app is in use, the P4 keeps scanning sparingly (5 %), the S3 panels pause the scan. *(Beta)*
- Only needed if you change fonts, icons or the editor:

```sh
python3 tools/gen_icons.py     # icons: downloads Phosphor SVGs, renders with headless Chrome (or node tools/gen_icons.js with react-icons + sharp)
python3 tools/gen_fonts.py     # LVGL fonts from Inter + icons
python3 tools/build_editor.py  # web/editor.src.html -> web/editor.html
python3 tools/eagle_pins.py <schematic.sch>  # pin assignment from an Eagle schematic (e.g. a new CrowPanel revision)
```


#### 🐞 Finding and reporting problems

**1. Switch on the debug log** (see above), reproduce the problem and download the log in the browser. It also shows
why the panel restarted last time.

**2. Serial console:** connect the panel to the PC with the USB cable you use for flashing and open a terminal at
**115200 baud** – e.g. the serial monitor of PlatformIO or the Arduino IDE, PuTTY or any other terminal program. Type a
command and press Enter. Opening the port may restart the panel; that is normal. The console shows all firmware
messages live – even if the display stays black.

**Display or web interface not working?** Then switch the debug log via the console: `log an` (stays on after a
restart), `log zeigen` prints the last 8 KB, `log aus` switches it off again. With an SD card the files end up in
`panel/logs` and can be read on a PC.

| Command | What it shows or does |
|---|---|
| `help` | all commands this firmware knows |
| `debug` (also `info`, `status`) | firmware version, uptime, **reason of the last restart** (crash, watchdog, undervoltage), memory, WiFi with signal strength and IP, MQTT, connections |
| `boot` | memory use during start-up, step by step |
| `tasks` | running tasks with their stack reserve |
| `sockets` | network connections in use |
| `ble` | counts the Bluetooth devices nearby for 20 seconds |
| `log`, `log an`, `log aus`, `log zeigen` | debug log: state, on/off, print the last 8 KB |
| `rs485`, `can`, `can mit`, `can stop`, `dio`, `do 0 ein` | RS485, CAN and inputs/outputs (only boards and firmwares with these modules) |
| `votronic`, `hobby`, `hymer`, `vctl`, `rules` | state of the respective module |
| `touch` | round CrowPanel: raw touch values for 20 s |
| `lcd`, `lcd takt 14`, `lcd puffer 20`, `lcd sync pclk 0`, `lcd speichern`, `lcd zurück` | ESP32-S3 panels (Waveshare, CrowPanel S3): show the display timing and change it without new firmware – the pixel clock applies at once, buffer and edges after `lcd speichern` and a restart; `lcd zurück` restores the defaults |
| `c6update`, `c6datei` | P4: update the radio chip from the internet or from the SD card |
| `zb …` | P4 with Zigbee module: Zigbee diagnostics (`zb`, `zb list`, `zb diag` …) |
| `webpw` | reset the web interface password to `panelsat` |
| `reboot` (`neustart`) | restart |

Satellites, the Victron display and additional displays have the card "Fehlersuche" (troubleshooting) in their web
interface for this.

**3. Typical problems**

- **Display flickers or shows glitches** (mainly Waveshare with ESP32-S3):
  - Only at **low brightness**? Then it is the backlight – set the brightness a little higher.
  - Only on pages with a **background image** or many tiles? The ESP32-S3 reads the picture from PSRAM all the time;
    a lot of simultaneous work (WiFi, Bluetooth, picture) can slow it down briefly. Try without a background image.
  - **Stripes, shifted picture or restarts** together with flicker: often the power supply – use 5 V with at least
    2 A and a short, good USB cable. After a restart `debug` shows "Unterspannung" (undervoltage).
  - Please report with: device and board revision, firmware version, a **video** (phone, slow motion welcome),
    brightness, the affected page (with/without background image) and the output of `debug`.
  - **Try it yourself** (ESP32-S3 panels): `lcd` shows the timing. `lcd takt 14` lowers the pixel clock immediately
    (default 16 MHz, 7B 22.9 MHz) – if it gets better, keep it with `lcd speichern` (save). Then try `lcd puffer 20`
    (more buffer) and the edges (`lcd sync pclk 0`), each followed by `lcd speichern` and `reboot`. If the picture is
    wrong afterwards: `lcd zurück` (reset). Please report the value that helps together with the output of `lcd`.
- **Panel restarts:** `debug` shows the reason (crash, watchdog, undervoltage). Switch on the debug log and send the log
  that covers the restart.
- **A device does not appear or values stay empty:** `ble` (is the device in range?), `debug` (WiFi signal in dBm, MQTT
  connected?).
- **Web interface not reachable or password forgotten:** `debug` shows the IP address, `webpw` resets the password.

**4. Reporting:** as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues). Please include:

- device (code from the table above, e.g. `WS-S3-7B`) and board revision
- firmware version (editor → settings → info, or `debug`)
- what happens, what you expected and how to reproduce it
- a photo or video for display problems
- the debug log or the output of `debug` and `boot`

Before uploading, blank out WiFi names, IP addresses outside your home network and credentials.

---

## ⚙ Configuration

### Enabling and disabling modules (`platformio.ini`)

| Section | Switch | Meaning |
|---|---|---|
| `[features]` | `wled = 1` | WLED over MQTT |
| | `cerbo = 1` | Victron Cerbo GX over MQTT |
| | `lang = de` | Language of the panel UI: `de`, `en`, `es`, `fr` |
| | `hymer = 1` | Hymer Connect over Bluetooth (switch on/off in the settings; satellite: `[sat] hymer`) |
| `[truma]` | `cpplus = 1` | build in Truma CP Plus over LIN (off by default, switched on in the web interface) |
| | `lin_uart`, `lin_rx`, `lin_tx`, `lin_en` | preset of the LIN connection in the web interface (default UART2) |
| | `inetx = 1` | Truma iNet X over Bluetooth (switch on/off in the settings) |
| | `inetbox = 1` | classic Truma iNet Box over Bluetooth *(beta)* (off by default, switch on/off in the settings) |
| `[alde]` | `enabled = 1` | build in Alde over LIN (off by default; the panel is LIN master); model, baud rate, checksum and red bus are chosen in the web interface, the values below are only presets |
| | `model` | `3020`, `3030` or `3031` (= 3030 Plus) |
| | `baud`, `checksum` | 19200 / auto; possibly 9600 on the 3020 |
| | `red_uart`, `red_rx` | 3030 only: internal bus, read-only (−1 = off) |

Truma LevelControl, Mopeka and Victron are always built in and switched on or off on the panel under
**Einstellungen → Gas/Heizung** or **Victron**. Disabled protocols are not scanned and don't load radio and Wi-Fi.

### 🌍 Languages & dictionaries

| Part | Languages | Selection | Dictionary | Tool |
|---|---|---|---|---|
| **Panel** (screen) | German, English, Spanish, French | `lang` under `[features]` in `platformio.ini` | `src/i18n/<code>.h` | `tools/i18n_update.py` |
| **Browser editor** | German, English | automatically like the panel, or `http://<panel>/?lang=en` | `web/i18n/<code>.json` | `tools/i18n_editor.py` |

The texts in the source code are German – they are also the **key** in the dictionary. If a translation is
missing, the German text is shown; nothing breaks. Device names are never translated.

#### 📖 Panel dictionary (`src/i18n/<code>.h`)

One line per text: German on the left (do not change), translation on the right, followed by the source location.

```c
{"Einstellungen", "Settings"},                       // src/ui/ui_settings.cpp:1424
{"vor %ld Min.", "%ld min ago"},                     // src/ui/ui_gas.cpp:29
{"Kein Echo – Sensor richtig angebracht?", ""},      // empty = stays German
```

**New language** (e.g. Italian):

1. `python tools/i18n_update.py it` – creates `src/i18n/it.h` with all texts (right side empty).
2. Translate the right side.
3. Set `lang = it` in `platformio.ini` and build.

#### 📖 Editor dictionary (`web/i18n/<code>.json`)

A JSON object: German text → translation. `{}` stands for a variable part (number, name …) and is inserted into
the translation in the same order.

```json
{
 "Einstellungen": "Settings",
 "vor {} Min.": "{} min ago",
 "„{}“ heißt danach überall „{}“ – auch in Home Assistant.": "“{}” will then be called “{}” everywhere – including Home Assistant."
}
```

**New language** (e.g. French):

1. `python tools/i18n_editor.py fr` – creates `web/i18n/fr.json` with all texts (translations empty).
2. Translate the values.
3. Run `python tools/i18n_editor.py` again – it injects the dictionaries into `web/editor.src.html` and
   `web/editor.html`. Then build and upload.

#### ✍️ Rules for translators

- **Never change the left side / the key** – that is how the text is found in the code.
- **Keep placeholders:** on the panel `%s`, `%d`, `%u`, `%ld`, `%.1f`; in the editor `{}`. Count and order must match.
- **Keep leading/trailing spaces** (e.g. `"  ·  Boiler "`) – such pieces are combined with other texts.
- The panel fonts cover the Latin-1 range (á é í ó ú ñ ç à è ê ü ß …), but e.g. not "œ" and no non-Latin scripts.
- **New texts in the code:** `python tools/i18n_update.py` or `python tools/i18n_editor.py` add them to every
  dictionary; with `--report` they only show what is missing.

Pull requests with new or improved translations are very welcome!

### SMHUB Nano

- **Network mode:** On the Nano, enable "Allow External" under **Settings → MQTT**. Enter the Nano's IP on the
  panel (port 1883, base topic `zigbee2mqtt`).
- **Router mode:** On the panel choose **Netzwerk → Router** (the panel restarts). On the Nano select the panel
  Wi-Fi (2.4 GHz) – name and password are shown on the panel. The editor is then at `http://192.168.4.1/`.
- **Radio channels:** Wi-Fi and Zigbee share 2.4 GHz. Zigbee2MQTT uses channel 11 by default → keep the panel
  Wi-Fi on 13. In combined mode the panel Wi-Fi follows the channel of your home Wi-Fi.

---

## 📡 Setting up devices

### ⛽ Truma LevelControl

- The sensor only advertises every few minutes and allows **one connection at a time**. If the Truma app,
  Home Assistant or the Victron GX is connected, the panel retries on the next round.
- Scanning runs up to three minutes; polling interval 5 to 60 minutes (default 10).
- The last reading survives restarts.

### 🛢️ Mopeka

- Supported: Pro Check, Pro Plus, Pro Check Universal, Pro Check H2O, Lippert BottleCheck, Pro-200, TD40/TD200 and
  the older Standard sensors. The panel only listens – the Mopeka app keeps working.
- While scanning, briefly press the **sync button** on the sensor – it is then marked "Taste gedrückt".
- Choose the bottle type in the detail view: 6/11/14 kg (Europe), 20/30/40 lb (US) or custom values (mm, kg/l).

### ⚖️ Senso4s *(beta, untested)*

- The **Senso4s Basic / Plus** gas cylinder scale sits under the cylinder and broadcasts the level in % openly over
  Bluetooth (updated every 15 minutes). No pairing, no password, the Senso4s app keeps working.
- Set up the cylinder (tare weight, capacity) and the zeroing once in the **Senso4s app**.
- Set up like a Mopeka sensor: enable the **Mopeka** Bluetooth protocol, **Mopeka → Search** – the scale shows up as
  "Senso4s Basic" or "Senso4s Plus". Choose the cylinder size and the panel calculates the kg.
- Notices from the scale appear in the status: zeroing needed, setup error, batteries empty, on the Plus warnings
  about temperature, incline or motion.

### 🔋 Batteries and power stations

- On the panel **Settings → Batteries (BMS)** or **Power Stations** → "Search", in the editor the **Batteries** tab.
- **Close the manufacturer's app first** – most batteries only talk to one device at a time.
- If the battery asks for a **pairing PIN** (e.g. Super B) or has a **password** in its app (e.g. CS-BATTERIES), enter
  it in the "PIN / password" field. The panel shows when the battery asks for it.
- **CS-BATTERIES** *(beta, untested)*: JBD BMS with login – the panel handles the app login itself, only a password
  you set yourself has to be entered.
- **Cell voltages:** many batteries now show every single cell – JBD/Xiaoxiang, CS-BATTERIES, JK-BMS, Daly/Bulltron,
  ANT, Eco-Worthy, Renogy, Vatrer and Power Quarry/Shentec. **Long-press the battery tile**: window with all values the
  battery reports (voltage, current, power, remaining time, temperature, cycles, health, capacity, alarms) and all
  cells as boxes – highest outlined orange, lowest blue, plus the difference (Δ).
- PIN/password and removing are only in the settings, not in the tile window.
- Read-only – nothing is switched or changed on the battery. Power stations: AC/DC output can be switched.
- **BrightEMS** *(beta, untested)*: all power stations that work with the **BrightEMS** app – Fossibot F2400/F3600
  (Pro), AFERIY P210/P310, Sydpower N052/N066, ABOK. Detected by name ("FOSSIBOT…", "SYDPOWER…", "AFERIY…",
  "POWER-…") or the Bluetooth service A002; if not detected, pick **BrightEMS** by hand in the editor (Batteries tab →
  Search) under "Other Bluetooth devices nearby". Charge level, power in/out, remaining time, switch AC and DC output.

### 💧 Simarine STRx tank sensors *(STR1 tested, STR2/STR3 beta)*

Simarine tank sensors **STR1** (analog), **STR2** (NMEA 2000) and **STR3** (RV-C) can broadcast their level over
Bluetooth. The panel only listens – no pairing, **no app key needed**.
The **STR1** has been tested successfully with a real sensor; STR2 and STR3 are still untested.

1. Set up the tank in the **Simarine Connect** app (height, capacity, fluid type, calibration).
2. For each sensor enable **Device Management → Broadcast Settings → Broadcast Mode** – **it is off by default**.
3. Choose the mode:
   - **Open** – level, capacity and fluid type readable by anyone. Nothing to enter; easiest for a first test.
   - **Low / Medium / High Security** – level encrypted. Every sensor has **its own key**: tap **Show Encryption Key**
     in the app and enter the **32 characters** when adding the sensor or later in the **PIN / password** field. The key is
     not the 4-digit device PIN of the app. In Medium/High the sensor does not send capacity and fluid type – the panel
     then shows the percentage only.
4. **Close the Simarine app / disconnect it from the sensor** – while a phone is connected the sensor does not broadcast.
5. On the panel **Batteries (BMS) → Search** (editor: Batteries tab). The sensor shows up as "Simarine STRx". Add it –
   tile with the level, details show the content in litres, fluid type and whether the broadcast is open or encrypted.

If there is no value, the status says why: broadcast off, key missing, key does not match. If you regenerate the key
in the Simarine app, enter the new one. Do not use it as the only measurement for safety-critical levels.

### 🔥 Diesel heater *(beta, untested)*

- Chinese diesel heaters with Bluetooth: **Vevor/Hcalory** with the "AirHeaterBLE" app (also the encrypted variant) and
  **HeaterCC/AirHeater**. Names like BYD-…, Heater…, "Air Heater", HC-…, BAC-…, CRONUS…, Hcalory…, boygu… are detected.
- **Booyood** (e.g. **Nordkapp**, "Booyood" app): all three protocol versions – the new **V2.1** ("FE AA", encrypted
  with the heater's MAC, login with the PIN) is detected automatically too. Protocol:
  [docs/protokolle/booyood_ble.md](docs/protokolle/booyood_ble.md).
- Set up under **Gas/Heating → Search heater** (editor: Gas/Heating tab), shows up as "Dieselheizung". Close the app first.
- Tile: on/off, level or target temperature, cabin temperature; faults (E1…E10) in red.
- **Control:** long-press the tile → **on/off**, **level ±**, **target temperature ±**. On the Victron display in the
  web interface (battery card).
- Safety: only on/off, level and temperature – no pump or setup values. If the heater reports a fault, only switching
  off is possible. At least 0.7 s between commands.
- The app passkey is 1234 by default; if you changed it, enter it in the **PIN / password** field.
- Not yet: Hcalory MVP1/MVP2 and Sunster (other protocols).

### 🧊 Fridge *(beta, untested)*

- Compressor fridges with the **Alpicool / Car Fridge Freezer** and **IceCube / Plug-in Festivals** apps, also Bodega,
  Brass Monkey and others (names WT-…, A1-…, AK1/2/3-…), single and dual zone.
- Set up under its own menu item **Cool box → Search cool box** (on the panel and in the editor), shows up as "Kühlbox". On the first connection you may have to
  press the **settings button on the fridge**. Close the app first – while it is connected the fridge talks to nobody else.
- Tile: inside temperature large, target below (second zone next to it).
- **Control:** long-press the tile → **on/off**, **target ±** per zone. Settings are always written from the last read
  state, nothing is guessed; reset is never sent.

### 📡 BTHome *(beta, untested)*

- Open standard for many cheap wireless sensors: **Shelly BLU** (door/window, motion, button, H&T), **Xiaomi
  thermometers with pvvx firmware** and many more. The panel only listens, no pairing.
- Set up like a battery: **Batteries (BMS) → Search**, the device shows up as "BTHome".
- Tile: temperature and humidity, or the state for door/motion sensors ("door open", "motion", "wet!" …). Button
  events ("button: short/double/long") show in the state.
- **Encrypted** (e.g. Shelly BLU with key): enter the key (32 characters, from the Shelly app) in the **PIN / password**
  field.

### 🌡️ Ruuvi and SwitchBot *(beta, untested)*

- **Ruuvi Tag / Ruuvi Air** and **SwitchBot Meter, Meter Plus, Outdoor Meter** broadcast their values openly over
  Bluetooth. No pairing, no password, the manufacturer's app may stay open, no SwitchBot hub needed.
- Set up like a battery: **Batteries (BMS) → Search** – the sensor shows up as "Ruuvi" or "SwitchBot Meter".
- Tile: temperature large, humidity below (Ruuvi Air: CO₂). Details show pressure, particulate matter and battery.

### 📐 Spirit level (caravan and motorhome) *(tested with MPU-6050)*

Shows how unlevel the vehicle stands and **what to do**:

- **Caravan:** which side to raise by how many centimetres (track width) and how far to wind the **jockey wheel** up or
  down (distance axle–jockey wheel).
- **Motorhome:** the **ramp height per wheel** in centimetres (wheelbase, track width). If more than the highest step of
  your levelling ramps is needed, it turns red ("ramps too small"). One wheel always stays at 0 – that is the highest point.
- Tile: largest tilt in degrees and the next step ("Front right: drive up 6.5 cm"). Green = level (default up to 0.3°),
  amber = almost level (up to 1.5°), red = unlevel or ramps too small. Tap the tile for a top view with centimetres at
  the wheels and a bubble level.

**Sensor:** a **satellite with an MPU-6050** (tested successfully) or a **Ruuvi Tag** *(beta, untested)* (add it under
sensors; uses its accelerometer, data format 5).

**Where** the sensor sits does not matter – the vehicle is rigid, the tilt is the same everywhere. The centimetres come
from the angle and the vehicle dimensions only. What matters is **which way round** it is mounted.

**Setup – in the editor only** (Settings → **Spirit level** / „Wasserwaage“), on purpose not on the panel so nobody
changes the zero point by accident:

1. Switch on, pick the **sensor** and **vehicle** (caravan/motorhome), enter the **dimensions** (track width; caravan:
   axle to jockey wheel; motorhome: wheelbase and highest ramp step).
2. Park on level ground (check with a real spirit level) and **set the zero point**. After that the sensor does not
   have to be mounted level – tilted or (Ruuvi) upright on a wall works too.
3. **Orientation:** choose where the edge/arrow of the sensor points (front, right, back, left) and whether left/right
   is swapped – **or use the wizard**: "Start wizard", raise the front (motorhome: both front wheels onto the ramps;
   caravan: wind up the jockey wheel) and "Next". Optionally raise the right side and "Next" to check left/right too.
   The wizard sets the orientation itself, even if the sensor sits at an angle to the direction of travel.

Signs in the web UI: longitudinal + = front lower, lateral + = right side higher. API: `/api/level`.

### 🔊 Sound & music (P4 only) *(beta)*

The P4 has a speaker connector (I2S amplifier). The panel plays **MP3 files from its SD card** through it – no internet,
no phone needed.

> ℹ️ **The core of this feature is warning and alert tones** (e.g. an announcement when the gas bottle is almost
> empty). **Music playback is just a gimmick**: it is part of the warning-tone playback function and uses the same
> player – not a full music player.

- **Music:** put MP3s into the **`music`** folder of the SD card. "Music" tile (device list → Musik): **short tap =
  play/pause**, **long press** = player window with title, controls and volume. Tracks play in alphabetical order and
  start over at the end.
- **Alert tones and announcements:** built-in **gong, beep, alarm** or your own MP3s in the **`sounds`** folder (e.g.
  "gas low.mp3"). If music is playing it pauses briefly and then continues.
- **In rules:** actions **"Play sound"** (tone or announcement) and **"Music"** (play, pause, stop, next/previous,
  volume) – e.g. an **alarm clock** (trigger "daily at 7:00" → play music), a **gas warning** (gas tile below 15 % →
  announcement) or a **doorbell** (Zigbee button → gong).
- **Settings in the editor only** (Settings → **Ton & Musik**): on/off (off by default), separate volume for music and
  alerts, track list, test tones.
- Lean: the MP3 decoder is [minimp3](https://github.com/lieff/minimp3) (public domain, about 30 KB). The audio part
  lives in PSRAM (buffers and the decoder's working memory), needs only a few KB of the scarce internal RAM and frees
  its buffers 20 s after playback. The amplifier is off while silent (no hiss).
- Wiring: speaker (e.g. 4–8 Ω, 2–3 W) on the CrowPanel's speaker connector. Pins per Elecrow's examples: BCLK GPIO 22,
  LRCK GPIO 21, data GPIO 23, amplifier enable GPIO 30 (low = on) – checked on a P4 V1.2 with a speaker.

### ☀️ Victron

- Enable **Instant Readout** in VictronConnect (**Settings → Product info → Instant Readout**).
- Paste each device's key from **Show details** into the editor or type it on the panel.
- Read-only – Instant Readout cannot switch anything. Exception *(beta)*: **Orion XS / Orion Smart** can be **switched
  on and off** and their **charging current (max.)** set in the tile window – the panel briefly connects via Bluetooth
  for this (PIN from VictronConnect, default 000000, "PIN" button). On/off also works via the Cerbo GX.
- **Key and PIN are two different things:**
  - **Key** (Instant Readout, 32 characters): only for **reading** values from the broadcast packets, no connection.
    Needed for every Victron device.
  - **PIN** (6 digits, Bluetooth pairing): only for **switching** the Orion, because Victron accepts commands only over
    a real connection. Default `000000` – the panel uses it automatically. Only enter it if you set your own PIN in
    VictronConnect (**Product info → Bluetooth → PIN**). Disconnect VictronConnect meanwhile; the Orion talks to one
    device only.

### 🔋 Victron Cerbo GX

- On the GX enable **Settings → Services → MQTT** (plain, port 1883).
- Enter the GX IP address on the panel under **Einstellungen → Victron** or in the editor. The panel detects the
  portal ID itself; a password is only needed if one is set on the GX for the local network.
- The panel connects directly to the GX (its own MQTT connection, independent of the Zigbee2MQTT broker),
  subscribes only to the values it needs and keeps the GX publishing with a keepalive.
- Five tiles: **Solar** (PV power, charge state, yield today), **Grid** (power, voltage, current limit),
  **Charger** (Multi/Quattro or mains charger: state, switch, power), **Battery** (SOC, voltage, power,
  time to go) and **DC system** (load power).
- Read-only – switching (e.g. inverter mode) is not built in yet.

### 🔥 Truma heating

- **CP Plus** wired on the LIN bus *(beta)*: step-by-step guide in [Truma CP Plus on the LIN bus](#-truma-cp-plus-on-the-lin-bus).
- **iNet X:** Enable the protocol in the settings, tap **"iNet X koppeln"** and then open **"Add device"** on the
  control panel (3 minutes). The iNet X remembers at most four devices.
- **Classic iNet Box** (with CP Plus) over Bluetooth *(beta)*: guide in [Truma iNet Box over Bluetooth](#-truma-inet-box-over-bluetooth-beta).

### 🔥 Truma iNet Box over Bluetooth *(beta)*

*(Beta – pairing, values and controlling the heater checked on real iNet Boxes. Feedback
welcome as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues))*

If you already have a **classic Truma iNet Box** (the little box on the LIN bus next to the CP Plus), the panel talks to it
over **Bluetooth** – no cable to the heater. It shows room and water temperature, the voltage at the box as well as warnings
and faults, and switches heating (target 5–30 °C in whole degrees, fan eco/high) and hot water (off, 40 °C, 60 °C, boost).
The box does not report the energy type (gas/electric) or whether the burner is running.

> **Basis and thanks:** protocol knowledge from
> **[Lorilonlon/truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge)** (MIT), own
> implementation.

**How it works:** it is the other way round than with the iNet X – the panel presents itself like the **Truma app** and
the **box connects to the panel**. The box keeps **only one connection**: if a phone with the Truma app is connected, the
panel cannot get in (and vice versa).

**1. Switch on**
- On the panel under **Settings → Gas/Heating** or in the editor under **Settings → Gas/Heating**: switch on
  **"Truma iNet Box (heater, beta)"** (off by default).

**2. Pair**
- **Switch off Bluetooth on phones** paired with the box.
- Tap **"Pair iNet Box"**, then press the **Bluetooth button on the iNet Box** within **3 minutes**.
- The box connects, the panel checks that it really is a Truma box and remembers the pairing. **"Unpair"** forgets it
  again (only this box – other Bluetooth devices stay paired).

**3. Connect only when needed** *(optional, off by default)*
- While the panel is connected, the box is busy for the Truma app. With the switch **"Connect only when needed"**
  (editor → Gas/Heating → iNet Box) the panel only connects
  - every **5, 10, 15, 30 or 60 minutes** briefly to fetch the values,
  - while the **heater page on the panel is open** (at most 10 minutes in a row, then 1 more minute),
  - and to **switch** (then 1 more minute).
- In between the box is free for the app. The tile keeps showing the last values until the poll after next.

**4. What the status means**

| Status | Meaning | What to do |
|---|---|---|
| "Not paired" | no box paired yet | step 2 |
| "Pairing – press the Bluetooth button on the iNet Box" | the panel waits for the box | press the button on the box |
| "Waiting for iNet Box …" | paired, the box is not connected right now | phone Bluetooth off? box in range? |
| "Box connected – no heater detected" | the box is there, but no heater is on its LIN bus (yet) | check heater/CP Plus at the box – the panel searches again every minute |
| "Pairing rejected / failed – press the Bluetooth button on the iNet Box" | the box did not accept the pairing | pair again |
| "Not a Truma iNet Box (no Truma services)" | another device connected | – the panel rejects it |
| "On demand – disconnected until the next poll" | mode "only when needed", not connected right now | – |
| "On demand – box not reached" | the box did not come within 60 s (e.g. phone connected) | retried later |
| "Connected" | all fine | – |

**Good to know**
- The box needs a **heater with CP Plus** on its LIN bus – without a heater it offers no heater values.
- **Ventilation ("Vent", levels 1–10) is not supported – this is a limitation of the iNet Box, not of the panel.** The
  CP Plus does not report ventilation to the box at all (it only shows "heating off"), and the box does not accept it as
  a command either – checked on 3 Dec 2026 on a real box with all levels 1–10. Keep setting ventilation directly on the
  CP Plus. Through the panel, ventilation only works with
  **[Truma Combi direct](#-truma-combi-direct--without-cp-plus-beta-untested)**.
- Instead of the box over Bluetooth you can also use **[Truma CP Plus on the LIN bus](#-truma-cp-plus-on-the-lin-bus)**
  (panel wired as "iNet Box") or without CP Plus **[Truma Combi direct](#-truma-combi-direct--without-cp-plus-beta-untested)**.

### 🔥 Truma CP Plus on the LIN bus

*(beta – tested on a real CP Plus: registration and control work, commands take a moment. Feedback welcome in
[issue #5](https://github.com/cyclemat/simple-open-camper/issues/5))*

> **Only one "iNet Box" on the LIN bus:** if a real iNet Box is also connected to the same bus, both answer the same
> requests and interfere (the panel then shows "Waiting for registration …" now and then). Better connect a real box
> to the panel over [Bluetooth](#-truma-inet-box-over-bluetooth-beta).

The panel is wired to the LIN bus of the Truma heater and registers with the **CP Plus as an "iNet Box"**. It then shows
room and water temperature, operating state and faults, and switches heating, hot water and energy source
(gas/mix/electric) – without the Truma app and without a cloud. The CP Plus stays master and fully usable.

> **Based on and thanks to:** others decoded the Truma LIN protocol – without these projects this would not exist.
> Original: **[danielfett/inetbox.py](https://github.com/danielfett/inetbox.py)** (Raspberry Pi/Python) and
> **[Fabian-Schmidt/esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox)** (ESP32/ESPHome),
> both building on **[muccc/WomoLIN](https://github.com/muccc/WomoLIN)**. Simple Open Camper only uses the protocol
> knowledge; the code is an own implementation (the originals are GPL-3.0). If you only want Home Assistant, the
> ESPHome project is the way to go.

> ⚠️ **Important:** the LIN heater is switched on and set up **only in the web interface** (browser on phone or PC →
> panel address), **not on the display**. The settings on the display only show the heater status.

**What you need**
- Panel firmware **0.2.23** or later – CP Plus is included in **all** panel firmwares (off by default), no own build
  needed. Update via the web interface or the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/);
  settings are kept.
- A **LIN transceiver**, e.g. a ready-made TJA1020/TJA1021 module (MCP2025 works similarly). **Never** connect the LIN
  bus directly to the ESP32 – it carries 12 V.
- An RJ12 cable (6P6C) or an RJ12 splitter for the Truma bus.

![Wiring CP Plus on the LIN bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_cpplus.svg)

**1. Connect the transceiver**

| Transceiver | Connect to |
|---|---|
| VBAT / VS | **+12 V** vehicle supply (fused) |
| GND | vehicle ground **and** panel GND |
| LIN | LIN wire to the Combi (step 2) |
| RXD | panel **RX pin** (open drain: 4.7 kΩ pull-up to 3.3 V, usually already on ready-made modules) |
| TXD | panel **TX pin** |
| SLP / NSLP (MCP2025: CS) | **3.3 V** – otherwise the transceiver sleeps. Or a GPIO entered as **Enable pin** |
| jumper "Master" / 1 kΩ | **leave open** – with the CP Plus, the CP Plus is the master (green TJA1021 module: **leave INH unconnected**) |

Which pins on the panel:

| Panel | Connector | RX | TX | Preset |
|---|---|---|---|---|
| CrowPanel P4 7" / 9" / 10.1" | **UART1 socket**: pin 1 RX, pin 2 TX, pin 3 3.3 V (fine for SLP), pin 4 GND | GPIO 48 | GPIO 47 | yes (UART2) |
| CrowPanel P4 5" | UART socket (DIP switch to "UART") | GPIO 48 | GPIO 47 | yes (UART2) |
| Waveshare 7B | UART header (switch to "UART") | GPIO 15 | GPIO 16 | yes (UART2) |
| Round panel 1.46" | I²C socket J36 (SDA/SCL) – measure the level first | GPIO 38 | GPIO 39 | yes (UART1) |
| other panels | free GPIOs | free choice | free choice | no |

**2. LIN wire to the heater**
- RJ12 socket on the **Combi**: **pin 3 = LIN**, **pin 5 = ground**. Or loop in with an RJ12 splitter between Combi and
  CP Plus – the CP Plus stays connected.

**3. Switch on in the web interface** (not on the display – the setting does not exist there)
- Open the panel's web interface in a browser (the IP address is shown on the display under Settings → Info) → **Settings (gear) → Gas/Heating** → at the bottom **"Heating on the LIN bus"**.
- Choose **Heating: Truma CP Plus**.
- Check or enter **UART** (UART1, UART2 …), **RX pin**, **TX pin** and, if used, **Enable pin (SLP/EN)** (-1 = unused).
  Every change applies **at once** – no restart, no new firmware.

**4. Register at the CP Plus**
- Run **PR SET → Init** once on the CP Plus (menu via the rotary knob). The CP Plus searches for new devices and
  registers the panel as iNet Box. This takes up to a minute.

**5. Check – what the status means** (same page, line below "CP Plus"; the panel shows these texts in German)

| Status | Meaning | What to do |
|---|---|---|
| green "Interface running" (below the selection) | UART and pins are set up | – |
| red: "… already used by RS485 / Hobby / Votronic / Zigbee module" | UART or pins already in use | choose another UART/pins |
| red: "These pins do not exist or are used twice" | invalid pins | check the pins |
| "Keine Verbindung zum CP Plus (LIN)" | nothing arrives on the RX pin | **swap RX and TX** (in the web interface), check 12 V and ground at the transceiver, SLP at 3.3 V, RJ12 pins 3/5 |
| "Warte auf Anmeldung … PR SET > Init" | the bus works, the CP Plus does not know the panel yet | **PR SET → Init** on the CP Plus |
| "Warte auf Status …" | registered, first status coming | wait a moment |
| "OK" | connected | done |
| "Störung, Code …" | the heater reports a fault | look up the code in the Truma manual |

**6. Use it**
- In the editor the heater appears as device **"Truma CP Plus"** – drag it onto the panel. Tapping opens room
  temperature (5–30 °C), mode (Eco/High/Boost), hot water (off/eco 40 °C/hot 60 °C/boost) and energy source (gas, mix,
  electric 900/1800 W).
- The panel sets the **clock** on the CP Plus 30 seconds after registration and once a day afterwards (button
  "Uhr ans CP Plus" in the settings).
- To switch off: **Heating: Off** – the panel releases the pins at once.

**Good to know**
- Only **one** heater runs on the LIN bus at a time (CP Plus **or** Alde). For Alde see [Alde](#️-alde).

### 🔥 Truma Combi direct – without CP Plus *(beta, untested)*

*(Beta, not yet tested on a real Combi – feedback very welcome, e.g. as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues))*

Here the **panel replaces the CP Plus**: it is the "master" on the LIN bus itself and controls the Combi directly –
room heating, hot water, fan (eco/high) and energy type, plus room and water temperature, voltage, burner state and
faults. Meant for vehicles **without a CP Plus** or when the panel should be the only control panel. Two variants:
**Combi gas** and **Combi D (diesel)**. If you want to keep the CP Plus, use
[Truma CP Plus on the LIN bus](#-truma-cp-plus-on-the-lin-bus) instead (there the panel registers as an iNet Box).

> **Basis and thanks:** master operation was worked out by **[olivluca/TruMinus](https://github.com/olivluca/TruMinus)**
> (proven on a Combi D; the gas variant is untested there too). Simple Open Camper only uses the protocol knowledge, the
> code is an own implementation (the original is GPL-3.0).

> ⚠️ **Important:** a LIN bus may only have **one** master. **The CP Plus must be unplugged.** If the panel hears another
> control panel on the bus before sending, it stays silent and reports it. Settings are – as with the CP Plus – made
> **only in the web interface**, not on the display.

**What you need**
- Panel firmware **0.2.24** or newer (in all panel firmwares with LIN, off by default).
- A **LIN transceiver** (TJA1020/TJA1021 module, MCP2025 similar) – **never** connect the LIN bus directly to the ESP32.
- An RJ12 cable (6P6C) to the Combi.

![Wiring Truma Combi direct](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_combi_direkt.svg)

**1. Connect the transceiver as master**

| Transceiver | Connection |
|---|---|
| VBAT / VS | **+12 V** vehicle supply (fused) |
| GND | vehicle ground **and** panel GND |
| LIN | LIN line to the Combi (step 2) |
| RXD | panel **RX pin** (pull-up 4.7 kΩ to 3.3 V, usually already on ready-made modules) |
| TXD | panel **TX pin** |
| SLP / NSLP (MCP2025: CS) | **3.3 V** or a GPIO as **enable pin** |
| "Master" jumper / 1 kΩ | **close or fit** – here the panel is the master (see below: green TJA1021 module) |

**Green TJA1021 module** (terminals left **GND · LIN · INH · 12V**, right **GND · RX · SLP · TX**): it has no master
jumper – for master operation simply **connect the INH and LIN terminals with a wire**. The board already carries a 1 kΩ
resistor ("01B") and a diode for this. Check without power: measure the resistance between INH and LIN (both directions) –
a few hundred Ω up to about 1 kΩ in one direction = termination present. If both read "open", add **1 kΩ + a diode
(e.g. 1N4148, ring towards LIN) from 12V to LIN**. For CP Plus operation **leave INH unconnected**.

The pins are the same as for the CP Plus (table under [Truma CP Plus on the LIN bus](#-truma-cp-plus-on-the-lin-bus)),
e.g. CrowPanel P4: UART1 socket, RX GPIO 48, TX GPIO 47.

**2. LIN line to the Combi**
- RJ12 socket on the **Combi**: **pin 3 = LIN**, **pin 5 = ground**. **Unplug the CP Plus** (or don't connect it at all).

**3. Switch on in the web interface**
- Web interface → **Settings (gear) → Gas/Heating** → **"Heater on the LIN bus"**.
- Choose **Heater: Truma Combi direct (without CP Plus, beta)**, below it **Combi gas** or **Combi D (diesel)**.
- Check **UART**, **RX pin**, **TX pin** and the **enable pin** if used. Takes effect immediately, no restart.
- After switching on (and after every panel restart) the heater is **off** – it is only switched on by command.

**4. Check – what the status means** (line below "Combi direct")

| Status | Meaning | What to do |
|---|---|---|
| "Waiting for the Combi …" | the panel is sending, the Combi has not answered yet | wait a moment |
| "No response from the Combi (LIN)" | nothing comes back | **swap RX and TX**, check 12 V and ground at the transceiver, master jumper, RJ12 pins 3/5 |
| "A control panel is already sending on the LIN bus (CP Plus?) – please unplug it" | another master is on the bus | unplug the CP Plus – the panel only sends once the bus is free |
| "Fault on the LIN bus – is a CP Plus still connected?" | its own frames come back corrupted | CP Plus unplugged? Check the line |
| "OK" | connected | done |
| "Fault – reset it in the web interface" / "Fault, code …" | the Combi reports a fault | fix the cause, then **"Reset fault"** |

**5. Operation**
- Same heater tile as with the CP Plus (device "Truma CP Plus" in the editor) – tapping opens:
  - **Heating** on/off, room temperature 5–30 °C, **eco/high**
  - **Ventilate** *(beta, untested)*: air circulation only, room heating off, **level 1–10** with the arrows (like
    "Vent" on the CP Plus)
  - **Boiler**: off, eco 40 °C, hot 60 °C, **boost** (up to 40 min or until the water is hot; room heating pauses until
    the water reaches 50 °C, then it continues with "hot")
  - **Energy**: gas, mix 900/1800 W, electric 900/1800 W (electric only on the Combi E)
- **"Reset fault"** (web interface or heater page, long press): Combi off, 10 s of silence on the bus – this resets the
  fault, afterwards it continues as set.
- Tip: set a page in the editor to **"Whole page: heater"** – it additionally shows burner state, frost protection,
  230 V and the Combi's state.

**Good to know**
- After switching off the panel keeps sending for 20 s (otherwise the Combi would start the boiler when shutting down).
- If the panel is missing (power off, restart), the Combi gets no more commands – like with an unplugged CP Plus.
- Only **one** heater runs on the LIN bus at a time (CP Plus, Combi direct **or** Alde).

### ♨️ Alde

- Connect the LIN wire to the **yellow RJ12 socket** (pin 4, ground pin 2). In the web interface under **Gas/Heating →
  Heating on the LIN bus** choose "Alde Compact" and enter model, UART and pins *(beta)*.
  The panel is the LIN master here (1 kΩ resistor needed) – see [Wired connections](#-wired-connections-lin-bus-and-ci-bus).
- The panel polls the boiler every 500 ms and only sends on changes – settings on the Alde panel stay valid.
- Compact 3020 HE: as far as known it can only be read, not controlled – not supported.

### 🚐 Hymer Connect

- For Erwin Hymer Group vehicles with **HYMER Connect** (Hymer, Bürstner, Dethleffs, Eriba, LMC, Carado …): lights,
  main switch, water pump, battery, lithium BMS, fresh/grey water, solar, shore power, outside temperature – directly
  over Bluetooth from the SCU, **no cloud**.
- On the panel enable "Hymer Connect" under **Einstellungen → Fahrzeug** (Vehicle), tap **Hymer koppeln** and then press
  **CONNECTION** on the control panel in the vehicle (3 minutes). On a satellite the same works in its web UI.
- The values show up in the editor like the ports of a satellite named **"Hymer"** and can be dragged onto the panel;
  lights and switches toggle with a tap.
- Bluetooth only – a cable connection to the SCU is not provided.
- **Not yet tested on a real SCU** – feedback very welcome.

### ⚡ Votronic (S-BC via Bluetooth or Display Link via cable) *(beta, untested)*

- **Battery computer and Smart Shunt** (state of charge, voltage, current, remaining and nominal capacity, starter
  battery), **solar chargers SR/MPP** (PV power, voltage, current, charging phase, temperature), **chargers VBCS/VAC**
  and **DC-DC chargers VCC** (voltages, charging current, load, charging phase) – read-only.
- **Two ways**, each switchable and **off by default** – under **Einstellungen → Votronic** (panel and editor):
  - **Bluetooth Connector S-BC:** switch on, tap the S-BC that was found (or enter its address by hand). First pairing:
    **briefly press the button** on the S-BC; the panel pairs with the PIN (default **173928**) – both LEDs lit means it
    worked. Delivers battery computer and solar charger. Disconnect the Votronic app first.
  - **Display Link via cable:** a device's display socket (RJ11, 6-pin) to a free serial port: **pin 1 TXD → RX pin**,
    **pin 6 GND → GND**, leave pin 3 open, don't use pin 2 (VBAT+) as supply. 1000 baud, receive only. Measure the level
    first – above 3.3 V put a voltage divider in front.
- Tiles like Victron: **Votronic battery** (battery monitor), **Votronic solar**, **Votronic charger**, **Votronic DC-DC
  charger** – on the panel **"Kacheln anlegen"** creates them all at once. Serial command `votronic`.
- Protocol: [`docs/protokolle/votronic.md`](docs/protokolle/votronic.md) (German).

### 🏕️ Hobby (HobbyConnect box or CI-BUS) *(beta, untested)*

- For **Hobby** caravans and motorhomes: lights (switchable), leisure battery (voltage, current, state of charge,
  time left, temperature), fresh water, inside/outside temperature, shore power, heating, hot water, fridge,
  air conditioning, main switch – directly on the panel, no app and no cloud.
- **Two ways**, each switchable and **off by default** – under **Einstellungen → Fahrzeug** (Vehicle):
  - **HobbyConnect box via Bluetooth:** switch on, tap the box that was found. Disconnect the Hobby app on the phone
    first (the box only talks to one device).
  - **CI-BUS cable at the LSG** (replaces the box): RS232-to-TTL converter (e.g. MAX3232, **3.3 V**) on a free serial
    port; choose port (UART1, UART2 …) and RX/TX pin on the panel. 115200 baud; the panel fetches the value numbers
    from the LSG itself. Wiring: see [Wired connections](#-wired-connections-lin-bus-and-ci-bus).
- The values show up in the editor like the ports of a satellite **"Hobby"**; the leisure battery additionally as a
  **battery monitor tile**. On the panel **"Kacheln anlegen"** creates all tiles at once. The **main switch** only
  works over the cable – careful if the panel itself is behind the main switch.
- `LIGHT_DUSCHE`/`LIGHT_WASCH` are swapped depending on the vehicle – just rename the tile. The serial command
  `hobby` lists all received values (unknown ones too) – please include it for other models.
- Protocol: [`docs/protokolle/hobby_ble_cibus.md`](docs/protokolle/hobby_ble_cibus.md) (German).

### 🔌 RS485 and Modbus (devices by cable) *(beta, untested)*

Satellites and relay boards can be wired to the panel – without Wi-Fi, over an RS485 bus. Built into the **P4**, the
**round panel** and the Waveshare panels, off by default. **Not yet tested on real hardware.**

- **On the panel:** a TTL-RS485 transceiver with **automatic direction control** on a serial port, easiest on the UART
  socket on the back (P4: UART1, GPIO 48 RX / 47 TX, 3.3 V). Round panel: **port 1** is by default the I²C socket
  **J36** (RX 38 on SDA, TX 39 on SCL), **port 2** the UART socket **J34** (RX 44, TX 43 – otherwise used for the Zigbee
  module); both sockets have 5 V levels. Waveshare 4.3B and 7" (800 × 480): the transceiver is already on the board.
  Transceivers with a DE/RE pin additionally need a free GPIO as direction pin.
- **Setup:** editor → **Settings → RS485** – enable the port, choose mode, UART, RX/TX (and optionally the direction
  pin). **Why two ports?** Satellites and Modbus boards speak different languages (own protocol at 115200 baud or Modbus
  RTU at 9600 baud) and cannot share one cable – one mode per port, its own transceiver and cable. Usually one is
  enough. A UART can only do one job (not Hobby, Votronic or the Zigbee module at the same time – the panel says so).
- **Wiring:** twisted pair (A/B) plus ground, as a chain from device to device, 120 ohms at both ends.

| Mode | Devices | Discovery | Baud rate |
|---|---|---|---|
| **Satellites** | your own satellites: relays, dimmers, all sensors | automatic – just connect | 115200 |
| **Modbus RTU** | Waveshare "Modbus RTU Relay" (8/16/32 channels) | connect new boards one at a time, the panel assigns the address | 9600 |

**"Satellites" mode** – own protocol: JSON lines with checksum, the panel is the master and polls in turn.
- On the satellite, enable **RS485 cable to the panel** in its web interface under "Ways to the panel" and enter the
  port and the GPIOs of its transceiver. All chip variants (ESP32, C3, S3, C6).
- The panel regularly calls "who is new?" on the bus, finds the satellite within about 10 seconds and adds it. Several
  new satellites at once are fine. There are no bus addresses – a satellite is addressed by its ID.
- Sensors, switches and dimmers appear in the device list under the satellite's name, as with Wi-Fi. Tiles stay valid
  when a satellite moves from Wi-Fi to the cable.
- Switching and dimming with acknowledgement, up to three attempts without a reply. Contacts and buttons on the
  satellite are reported at the next poll (about half a second).
- The satellite then needs Wi-Fi only for setup and updates.

**"Modbus RTU" mode** – for now only the relay boards from Waveshare.
- The boards ship with **address 1**. The panel keeps this address free for new connections: connect a new board, it
  gets the next free address (2–8) and appears with its relays under **"RS485"** in the device list.
- **Connect only one new board at a time** – two boards on address 1 disturb each other; the panel reports that.
- Up to 7 boards. Rename and remove on the RS485 page. The panel finds the channel count by probing.

**Dimmer on the satellite** *(beta)*: a switch output can run as "dimmer (PWM)" – for a MOSFET or LED driver, not for
relays. On the panel: tap = on/off, long press = brightness (round panel: steps 25/50/75/100 %).

#### 📜 The protocol in "Satellites" mode

To listen in or put your own device on the bus you only need a USB-RS485 stick and a terminal program: everything is
readable text.

**Basic rules**
- 115200 baud, 8 data bits, no parity, 1 stop bit. Half duplex: only one device transmits at a time.
- **The panel is the only master.** A satellite transmits only when it has been called – the one exception is the
  reply to the discovery call.
- Every message is **one line**: `{JSON}*XXXX` and a line end (`\n`). At most 700 characters.
- `XXXX` is the **CRC-16/Modbus** checksum (initial value `FFFF`, polynomial `A001`) over the characters of the JSON,
  as four upper-case hex digits. Lines with a wrong checksum are dropped silently.
- There are no bus addresses. A satellite is addressed by its **ID** (factory default `Satellite-<MAC>`).
- Lines **with** the field `"sat"` come from a satellite, lines **without** it from the panel. That way a transceiver
  that echoes what was sent does no harm either.
- No encryption: whoever is on the cable can listen and switch.

**Messages from the panel**

| Purpose | Line (shown without checksum) |
|---|---|
| Discovery call to all | `{"who":1}` |
| Fetch values | `{"to":"Satellite-A1B2C3D4E5F6","poll":1}` |
| Request all values | `{"to":"Satellite-A1B2C3D4E5F6","poll":1,"all":1}` |
| Switch | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1","on":true}}` |
| Toggle | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1"}}` |
| Dim (0 = off) | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"switch":"switch1","bri":40}}` |
| Measure gas cylinder again | `{"to":"Satellite-A1B2C3D4E5F6","cmd":{"measure":"<MAC of the LevelControl>"}}` |

**Replies from the satellite** – one line per device or connection, always ending with `end`:

```
{"sat":"Satellite-A1B2C3D4E5F6","type":"info","d":{"name":"Satellit Heck","fw":"0.2.10","chip":"ESP32-C3","uptime":812,"heap":141200}}
{"sat":"Satellite-A1B2C3D4E5F6","name":"Satellit Heck","type":"sensor","mac":"temp1","d":{"name":"Innen","kind":"temp","unit":"°C","ok":true,"value":21.4,"age":0}}
{"sat":"Satellite-A1B2C3D4E5F6","name":"Satellit Heck","type":"switch","mac":"switch1","d":{"name":"Deckenlicht","kind":"switch","ok":true,"on":true,"bri":40,"age":0}}
{"sat":"Satellite-A1B2C3D4E5F6","end":1}
```

| Field | Meaning |
|---|---|
| `sat` | ID of the satellite |
| `name` | display name of the satellite |
| `type` | `info`, `sensor`, `switch`, plus `truma`, `mopeka`, `victron` for Bluetooth devices the satellite collects |
| `mac` | connection on the satellite (`tank1`, `temp2`, `analog1`, `tilt1`, `input1`, `switch1` …) or the MAC of the Bluetooth device |
| `d` | the values – the same fields as with MQTT and UDP |
| `d.kind` | `tank`, `temp`, `analog`, `tilt`, `input`, `switch` |
| `d.ok` | value present |
| `d.value` / `d.on` | reading or state (switch, input) |
| `d.bri` | dimmers only: brightness 1–100 % |
| `d.age` | age of the value in seconds when sent |

On `poll` the satellite sends **only what has changed**; every value at the latest every 30 seconds, the `info` line
every 60 seconds. If nothing changed, the reply consists of the `end` line only. With `"all":1` everything is sent –
the panel requests that on the first call and after a failure. A command (`cmd`) is answered the same way: the new
switch state is part of the reply and thereby the acknowledgement.

**Automatic discovery**
1. The panel sends `{"who":1}` – every second during the first 60 seconds after start and while the RS485 page is open
   in the editor, otherwise every 10 seconds.
2. Only satellites that have **not been called for 30 seconds** reply (new or lost ones).
3. Each one first waits a **random time of up to about 80 ms** and then sends its `info` line. If it sees someone
   else's line while waiting, it stays quiet until the next discovery call.
4. If two transmit at once anyway, the checksum is wrong and the panel drops the line – at the next discovery call
   both pick a new random delay.
5. The panel remembers the ID permanently and polls the satellite from then on.

**Timing and failures**

| What | Value |
|---|---|
| poll interval per satellite | about 0.5 s |
| panel waits for the first character | 250 ms |
| longest gap between two lines of a reply | 120 ms |
| longest reply | 3 s |
| "not reachable" after | 3 polls without a complete reply |
| unreachable satellites | one attempt every 10 s |
| command without acknowledgement | up to 3 attempts, commands take priority over polls |

**Your own device on the bus:** it is enough to answer `who`, `poll` and `cmd` with your own ID, to ignore lines with
`"sat"` and to finish every reply with `{"sat":"<ID>","end":1}`. The ID must not start with `Display-`.

#### 📜 What the panel sends in "Modbus RTU" mode

Standard Modbus RTU, 9600 baud 8N1, CRC-16/Modbus checksum (low byte first). Commands and registers follow Waveshare's
public documentation; `AA` is the board's address.

| Purpose | Request (hex, without checksum) | When |
|---|---|---|
| Read software version | `AA 03 80 00 00 01` | search on address 1 (every 3 s), check after changing the address |
| Find the channel count | `AA 01 00 00 00 NN` with NN = 32, 16, 8, 4, 2, 1 | once per new board – the largest count without an error reply wins |
| Set address | `01 06 40 00 00 AA` | new board from address 1 to the next free one (2–8) |
| Read relay states | `AA 01 00 00 00 NN` | every 2 s per board, unreachable ones every 10 s |
| Switch a relay | `AA 05 00 KK FF 00` (on) / `AA 05 00 KK 00 00` (off), KK = channel from 0 | on demand, then the states are read back as a check (up to 3 attempts) |

A board's relays appear as `satio:RS485/switch<n>` with n = (address − 2) × 32 + channel + 1.

Diagnostics: serial command `rs485` (valid and corrupted replies, devices found). API `/api/rs485`.
Remove from the build: `-DWITH_RS485=0`. Satellite protocol: header of [`src/sat_proto.h`](src/sat_proto.h).

### 🔌 Wired connections (LIN bus and CI-BUS)

Truma CP Plus, Alde and the Hobby CI-BUS are wired to the panel. **Hymer Connect needs no cable** – it only uses
Bluetooth to the SCU (see above).

**Basic rules**

- The ESP32 pins only tolerate **3.3 V**. Never connect the bus directly: LIN (12 V) only through a
  **LIN transceiver**, CI-BUS (RS232, ±12 V) only through an **RS232-to-TTL converter**.
- Connect **ground (GND)** of panel, converter and vehicle.
- The panel's **RX** goes to the converter's **output**, the panel's **TX** to its **input**. Nothing arrives?
  Swap RX and TX.
- Each device needs its **own serial port** (UART). UART0 is reserved for log/USB.

| Device | Bus and connector | Converter | Baud | Master | Setting |
|---|---|---|---|---|---|
| Truma CP Plus | LIN, RJ12: **pin 3 = LIN, pin 5 = ground** (on the Combi or via a splitter) | LIN transceiver | 9600 | CP Plus | web interface: **Gas/Heating** |
| Alde 3020/3030 | LIN, **yellow** RJ12 socket: **pin 4 = LIN, pin 2 = ground** | LIN transceiver + master resistor | 19200 | **panel** | web interface: **Gas/Heating** |
| Hobby (CI-BUS) | RS232 at the LSG, Hobby wiring kit "Bluetooth-Modul" | RS232-to-TTL converter (MAX3232) | 115200 | LSG | on the panel: **Einstellungen → Fahrzeug** (Vehicle) |
| Hymer Connect | – (Bluetooth) | – | – | – | Einstellungen → Fahrzeug |
| Votronic (Display Link) | RJ11 6-pin: **pin 1 = TXD, pin 6 = ground** (pin 3 open) | voltage divider if above 3.3 V | 1000 | Votronic device | on the panel: **Einstellungen → Votronic** |

**LIN transceiver** (TJA1020/TJA1021 ready-made module; MCP2025 likewise):

| Transceiver | Connection |
|---|---|
| VBAT / VS | +12 V vehicle supply (through a fuse) |
| GND | vehicle ground **and** panel GND |
| LIN | LIN wire (pin see table above) |
| RXD | panel RX pin – open-drain output: 4.7 kΩ pull-up to 3.3 V (usually already on ready-made modules) |
| TXD | panel TX pin |
| SLP / NSLP (MCP2025: CS) | to 3.3 V – or to a GPIO entered in the web interface as **Enable pin (SLP/EN)** (the panel drives it high) |

- **Alde:** the panel is the LIN master. It needs a **1 kΩ resistor with a diode** (e.g. 1N4148, anode to +12 V)
  from +12 V to the LIN wire – many modules have a "Master" jumper for this.
- **CP Plus:** the CP Plus is the master, the panel only answers – **no** 1 kΩ resistor, "Master" jumper open.
- Alde 3030 (optional): the internal red bus (glycol/hot-water temperature) can only be listened to with a second
  transceiver (web interface: **Red bus: UART / RX pin**).

**RS232-to-TTL converter for the Hobby CI-BUS** (e.g. MAX3232 module):

| Converter (TTL side) | Panel |
|---|---|
| VCC | **3.3 V** (not 5 V – otherwise 5 V reach the ESP32) |
| GND | GND |
| TXD (output) | RX pin |
| RXD (input) | TX pin |

The RS232 side (D-sub 9) goes to Hobby's "Bluetooth-Modul" wiring kit (TX, RX, ground of the LSG). The kit's pinout is
documented in [BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity](https://github.com/BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity).
Nothing arrives? Swap RX and TX on the RS232 side (null modem). Port and pins are chosen on the panel (no rebuild);
the status shows whether the LSG answers.

**Pins per panel**

| Panel | Connection | Note |
|---|---|---|
| Waveshare 7B | UART header, **GPIO 15/16** (switch set to "UART", not RS485) | Free pins are scarce – the header serves **one** device (CP Plus, Alde **or** Hobby). Docs and wiki disagree on the direction: nothing arrives → swap RX/TX. |
| CrowPanel P4 | free GPIOs on the headers – list under [Connectors and free GPIOs](#-connectors-and-free-gpios-on-the-crowpanel-p4) (e.g. UART1 socket: GPIO 48/47, or J7) | Enter pins in `p4/platformio.ini` or (Hobby) on the panel. **UART3 / GPIO 27/28** is used by the Zigbee radio module (H2) – don't use it while the module is plugged in. |
| Round panel 1.46" | UART socket on the back (1.25 mm, 4-pin): **1 = RX (GPIO 44), 2 = TX (GPIO 43), 3 = 5 V, 4 = GND** | This is where the **Zigbee radio module (H2)** goes, see below. The socket uses **5 V logic** (level shifters on the board). |

**Zigbee radio module (ESP32-H2) on the round panel** *(beta, untested)*: the module is made for the P4's 3.3 V slot,
but the socket on the back of the round panel supplies 5 V and 5 V logic. In between you need:

| From the socket | Via | To the H2 module |
|---|---|---|
| Pin 3 (5 V) | 3.3 V regulator (e.g. AMS1117-3.3, HT7333) | 3V3 |
| Pin 4 (GND) | – | GND |
| Pin 2 (panel TX) | level shifter 5 V → 3.3 V (e.g. BSS138 module) | module RX |
| Pin 1 (panel RX) | level shifter 3.3 V → 5 V | module TX |

Then switch on **Settings → Zigbee → "Use Zigbee module"** in the browser editor (off by default) and pair devices;
they can also be renamed, configured and removed there. New devices get a tile automatically. The pinout comes from
Elecrow's schematic – measure before soldering. **Never connect 5 V or 5 V logic directly to the H2!**

### 📱 Live view (operate the panel in the browser)

- **`http://<panel>/live`** (or the **"Live"** button at the top of the editor) shows the panel with its pages and tiles
  in the browser – **tap to switch**, **long press** for brightness or on/off. Values refresh every 1.5 s.
- Protected by the **access password** (like the editor). On the phone "Add to Home screen" – it then starts like an app;
  held sideways the panel gets bigger. With **Tailscale** also from anywhere (`http://<name-in-tailnet>/live`).
- Costs the panel only processing time while someone is watching; switching uses the same paths as the screen.

### 📲 App "S.O.C. Live" (Android) *(beta)*

The panel on your phone – at home, at the campsite and on the road over mobile data. The app shows the tiles **exactly
as the panel computes them** (values, colours, levels), landscape across the whole screen.

<p><img src="assets/app/live.png" width="49%" alt="S.O.C. Live – tiles like on the panel"> <img src="assets/app/detail.png" width="49%" alt="S.O.C. Live – all values of a battery"></p>

- **Tap** switches lights and sockets; for readings (battery, Victron, gas, heating, sensors) a window with **all
  values** opens – for a battery e.g. state of charge, voltage, current, power, temperature and cells.
- **Long press** on a dimmable light: brightness.
- **Tailscale is built in** – no Tailscale app needed, no open port on the router.
- You enter the panel's access password once; the app remembers it (only on the phone).

**Install and set up**

1. Download [`release/soc-live.apk`](release/soc-live.apk) to the phone and open it (Android 7 or newer, 64-bit;
   allow "install unknown apps" once).
2. Read and accept the notes.
3. **"Sign in with Tailscale"** – the browser opens the Tailscale sign-in, the phone shows up as **soc-live** in your
   tailnet. No account yet? **"Create Tailscale account"** (free for personal use).
4. The app **searches the panel in the tailnet** and connects; with several panels you tap one.
   Requirement: Tailscale is on at the panel, same account (see [Tailscale](#-tailscale--remote-access-from-anywhere-p4-and-round-panel-beta)).
5. The first time, the panel asks for its access password – done.

**Without Tailscale** (only on the panel's Wi-Fi or the same network): on first start choose "Without Tailscale – only
on the panel's Wi-Fi" and enter the address (panel Wi-Fi: `192.168.4.1`, otherwise the IP from Settings → Network).

**Settings:** **long-press** the back button – address, Tailscale on/off, search panel again, auth key (instead of the
browser sign-in), keep screen on, full screen, delete saved password, sign out of Tailscale.
Tailscale only runs while the app is used (off after 2 min in the background).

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

### 🖼️ Splash screen

At start-up the panel shows a splash image with a **loading bar** on top *(beta)*: status line, percentage and – on
the big panels – the steps WiFi, MQTT, devices and interface. The progress is real (a step only completes once WiFi or
MQTT are actually connected, each with a time limit); afterwards the image disappears by itself and the memory is
freed. Tapping skips it. The default is `assets/splash.jpg` (round: `splash_round.jpg` or `splash_720.jpg`,
800 × 480: `splash_800.jpg`); your own **`splash.jpg`** in the project folder takes precedence at build time. Save it as baseline JPEG (not progressive), ideally 1024×600 – larger images are scaled down
by 1/2, 1/4 or 1/8.

### 🎨 Tile icons

Every tile gets an icon in the editor (Properties → Icon): **Auto** picks one by device type; below that are the
built-in groups **Home** (lamps, socket, fan, heating, rooms …) and **Boat and technology** (anchor, boat, sailboat,
engine, fuel, waves for the bilge pump, water, shower, toilet, pipe, compass, lighthouse, lifebuoy, siren, radio, wind,
awning, ladder, fish, flashlight, solar, cooling). The icons come from the Phosphor set (MIT).

**“Icon only” tile** *(beta)*: enable it for a tile under **Appearance** in the editor (lights and switches). Frame and
text disappear, the icon fills the tile and grows with it when you resize (minimum 40 × 40 pixels). The colour shows
the state (light in its colour, switch blue, off grey); tap and long press work like on the normal tile – for example
for lamps on a floor plan used as page background. Not on the round panel.

**Custom icons** (group “Custom”, up to 96 per panel):
- **Upload in the editor:** press **+** in the icon picker or use Settings → Display → Custom icons “Upload PNG”. The
  browser scales the image to 96 × 96 pixels and sends it to the panel (flash). Name = file name without extension
  (lower case, a–z, 0–9, - and _).
- **Home Assistant icon catalogue:** the **HA** button in the icon picker searches the Material Design Icons (English
  names as after `mdi:` in Home Assistant, e.g. `sofa`, `garage`, `robot-vacuum`). The chosen icon is loaded onto the
  panel as custom icon `mdi-<name>`; the browser needs internet access for this (jsDelivr).
- **SD card** (P4 and Waveshare): put PNG files into the folder `icons`, file name = icon name. After inserting the
  card use Settings → Display “Rescan SD card” or restart the panel.
- **Image guideline:** transparent background, drawing in one colour (white or black), square, 96 to 512 pixels, at
  most 300 KB. Without transparency “dark = icon” applies (black drawing on white). The panel shows the icon in the
  tile colour, exactly like the built-in ones.
- **Memory:** about 3.5 KB of PSRAM per icon, no internal RAM. Remote displays and the app show the tile's automatic
  icon instead of a custom one.
- **Remove:** Settings → Display → Custom icons (flash only; delete SD card files on the PC).

### 🔌 Shelly via Bluetooth *(beta, untested)*

- For **Shelly Gen2, Gen3 and Gen4** (Plus, Pro, Mini …) – no Wi-Fi connection and no MQTT broker needed. P4, round
  panel (EC-S3-1.46) and Waveshare 7B. Gen1 has no Bluetooth: keep using Shelly over MQTT for those.
- Enable Bluetooth on the Shelly (Shelly app → Settings → Bluetooth).
- Panel: enable **Settings → Shelly (BT)**, “Search Shellys”, add the one found (name, password only if set on the
  Shelly). The editor has the same page under Settings.
- The panel connects briefly: state every 30 s, switching immediately (1–2 s). Switches, lights/dimmers, power and
  energy appear as tiles like the MQTT Shellys and also work in rules and on remote displays.

### 🧩 ESPHome, Tasmota & co. (MQTT discovery)

Devices that announce themselves on the broker via **Home Assistant discovery** are shown on the panel automatically –
without Home Assistant. Each device appears in the device list **like a satellite** (its own group with its name);
drag tiles onto the panel from there. Supported: **sensors** (value + unit), **binary sensors** (door, motion, water …),
**switches** and **lights** (on/off). The values also work in rules, the app, the live view and on extra displays.

1. Panel: **Settings → MQTT → "Show devices from MQTT discovery"** (off by default; prefix `homeassistant`, can be
   changed in the editor).
2. Connect the device to the same broker as the panel – in a camper the easiest is the panel's **built-in broker**.
   Example for ESPHome:

   ```yaml
   mqtt:
     broker: 192.168.4.1        # panel IP (panel Wi-Fi) or its address on your network
     username: !secret mqtt_user   # only if a user is set on the panel's broker
     password: !secret mqtt_pass
   ```

   Tasmota: enter the broker under *Configuration → MQTT* and set `SetOption19 1` (Home Assistant discovery).
3. After a few seconds "Found: … values from … devices" shows below the switch.

Own satellites and Zigbee2MQTT devices are skipped (the panel knows them directly); the panel does not forward anything
from discovery devices – no loop. Value templates are understood in the simple form (`{{ value }}`,
`{{ value_json.ENERGY.Power }}`); controls like numbers, selects or climate will come later.

### 🌈 WLED

- In WLED enable **Config → Sync Interfaces → MQTT**, enter the same broker and keep the device topic
  `wled/<name>`. The panel discovers the devices automatically.
- Colour temperature and effects are not available over MQTT – keep using the WLED app for those.

---

## 🛰️ Satellites

A satellite is a cheap **ESP32** that you place anywhere in the vehicle – at the gas
locker, under the bed next to the fresh water tank, in the utility compartment. It reads Bluetooth devices and its own
sensors and sends the values to the panel. This saves memory and radio time on the panel (Bluetooth and Wi-Fi share
one antenna there) and bridges distances Bluetooth alone cannot cover.

**Supported chips** – one environment per chip in the PlatformIO menu:

| Environment | Chip / board | Analog (ADC1) | I²C (default) | Notes |
|---|---|---|---|---|
| `satellite` | ESP32 (WROOM, esp32dev) | GPIO 32–39 | 21 / 22 | most pins, GPIO 34–39 input only |
| `satellite-c3` | ESP32-C3 (Super Mini, DevKitM-1) – [on Amazon](https://link.amazon/B04vjKxhb) | GPIO 0–4 | 8 / 9 | small, 13 free pins, log over USB |
| `satellite-c3-oled` | ESP32-C3 with 0.42" OLED (ABrobot, 72 × 40) – [on Amazon](https://link.amazon/B00lVYc7g) | GPIO 0–4 | 5 / 6 (shared with the OLED) | shows a sensor value or the spirit level, see below |
| `satellite-s3` | ESP32-S3 (DevKitC-1) | GPIO 1–10 | 8 / 9 | log over the "UART" port |
| `satellite-c6` | ESP32-C6 (DevKitC-1, Super Mini) – [on Amazon](https://link.amazon/B0gJnV7Pv) | GPIO 0–6 | 23 / 22 | log over USB |

All need at least 4 MB flash. The web UI only lists the pins that the chip actually has free.

**ESP32-C3 with OLED** (`satellite-c3-oled`): on start the small display alternately shows a motorhome or a
caravan with "S.O.C.", then **automatically** – with an MPU-6050 tilt sensor a **two-axis spirit level** (bubble in a
circle, pitch and roll), otherwise the connected sensors one after another (e.g. temperature), without a sensor the
satellite's name and address. Can be fixed in the web interface ("OLED" card), as can brightness and rotation. The
MPU-6050 goes on the same pins as the OLED (SDA GPIO 5, SCL GPIO 6). To protect the OLED it briefly turns fully black
and fully white every 20 minutes.

**16-channel relay board** (environment `satellite-relay16`, ESP32-WROOM-32E with 2× 74HC595) –
[relay board on Amazon](https://link.amazon/B0iiq4OLG), [USB-TTL adapter on Amazon](https://link.amazon/B02ciSu8U):

- The board has **no USB port** – to flash it you need a **USB-TTL adapter** with 3.3 V levels: adapter TX to board
  RX, RX to TX, GND to GND. To flash, hold **IO0 to GND while powering on** (or press BOOT), then release.
- It needs its **own 5 V supply** – the adapter is not enough (switching relays would otherwise make the voltage
  drop or the USB connection break). Connect the GND of board and adapter.
- Later updates go through the satellite's web interface, without the adapter.

**4-channel MOSFET board** *(Beta, untested)* (diymore „DC 5-60V 4 Way MOS Switch Module“, ESP32-WROOM-32E) –
[on Amazon](https://link.amazon/B0bRpt0Lw):

- Environment `satellite` (regular ESP32). In the satellite's web interface create four outputs:
  **GPIO 16, 17, 26, 27** = channel 1–4 (active high). Status LED on GPIO 23. Pin map taken from the Tasmota template.
- Supply 5–60 V (12 V recommended) or 5 V via USB-C. N-channel MOSFETs up to 60 V switch the **negative side**
  (low side): load to plus, its minus to the output terminal.
- Being MOSFETs, the channels can be **dimmed and combined into colour lights** *(Beta)* – choose the “type” per entry,
  e.g. **4 × single-colour dimmer** (4 white strips), **RGB + dimmer** (colour strip plus a white one) or **RGBW** (one
  strip, white via the white channel); for warm/cold white strips “warm/cold white” (2 channels).
- Flashing: if the board does not show up via USB-C, use the UART header and a USB-TTL adapter as above.

**What a satellite reads and switches**

| Type | Capacity | Notes |
|---|---|---|
| ⛽ Truma LevelControl, 🛢️ Mopeka, ☀️ Victron | via Bluetooth | same modules as in the panel |
| 💧 Tank probes | up to 4 tanks, up to 5 probes each | rods of different lengths, each with its own percentage step |
| 🌡️ DS18B20 | up to 8 sensors on one GPIO | 1-Wire, search sensors with a button, offset per sensor |
| 📈 Analog | up to 4 inputs (ADC1, see above) | two points to convert mV into the value |
| 📐 MPU-6050 (GY-521) | tilt, lengthwise and crosswise | zero point via button, smoothing see below |
| 🔌 Switches | up to 8 outputs (relays) | active low selectable, state after boot: off / on / last |
| 🌈 Dimmers and colour lights *(Beta)* | selectable per switch: dimmer (1 channel), warm/cold white (2), RGB (3), RGBW (4) | PWM outputs for MOSFET/LED drivers; on the panel a light window with colour wheel or colour temperature, in Home Assistant as a light with brightness (relays stay switches) |
| 🔘 Inputs | up to 8 contacts or buttons | pull-up and invert selectable |

**Three ways to the panel** – each can be enabled on the satellite:

- **Bluetooth** straight to the panel, no Wi-Fi needed. Encrypted (AES-CTR) with one shared password for all
  satellites. The panel adopts satellites with a matching password automatically.
- **MQTT** via the broker, with **Home Assistant discovery** – so the values also show up in Home Assistant.
  Topics: `panelsat/<id>/sensor/<point>`, switch with `panelsat/<id>/switch/<point>/set` (`ON` / `OFF` / `TOGGLE`).
- **UDP** (port 47811) as broadcast or to a fixed panel IP.

The panel needs `satellites = 1` under `[features]` in `platformio.ini` (default).

### Setup

1. Flash the firmware: pick the matching environment in the PlatformIO menu (`satellite`, `satellite-c3` …) and
   click **Upload** – or `pio run -e satellite-c3 -t upload`. Internally the satellite is a separate PlatformIO
   project in the `satellite/` folder with its own package folder; the entries in the panel menu just hand over.
   That way panel and satellite don't keep reinstalling each other's framework.
2. Without Wi-Fi access the satellite opens the Wi-Fi **"SOC-Satellite-…"** (password `panelsat`).
   Connect and open **http://192.168.4.1/**.
3. In the web UI set up Wi-Fi, the way to the panel and the Bluetooth password, then add Bluetooth devices and assign
   the GPIOs. The web UI shows what each pin can do and warns about boot pins, boot button, LED and double use.

### 💧 Tank probes

Several stainless steel rods of different lengths in the tank plus a shared ground rod. When water touches a probe it
conducts to ground; the highest step with contact is shown (e.g. 20 / 40 / 60 / 80 / 100 %).

- **One GPIO per probe** – the simplest way. The ground rod goes to GND or to its own GPIO.
  For modules with a transistor there is "contact = high".
- **Resistor ladder on one analog pin** – all probes on one pin through resistors. In the web UI you enter the
  measured voltage for each step; the satellite picks the closest one.
- **Against corrosion** the probes are only powered briefly while measuring (own interval, default 60 s) and are
  unpowered otherwise. Each probe is read three times, the majority wins.
- If a higher probe is wet and a lower one dry, the satellite reports the value as **implausible** – usually a dirty
  rod or a wiring fault.

### 📐 Calming the tilt reading (MPU-6050)

Something always moves in a camper: people walking around, wind pushing. To keep the value from jumping, the
satellite smooths in several stages – all adjustable in the web UI:

| Stage | Default | Effect |
|---|---|---|
| Low-pass in the sensor | 5 Hz | filters vibration inside the MPU-6050 already |
| Median | last 5 values | single outliers are dropped |
| Time filter | 2 s | moving average (0 = off) |
| Dead band | 0.2° | smaller changes are not reported |
| Only when still | from 3 °/s | while the sensor rotates (gyro), the last value is held until 1 s of rest |

Set the **zero point** with a button while the vehicle is level. Axes can be swapped and inverted if the board is
mounted the other way round.

On the panel this becomes the **[spirit level](#-spirit-level-caravan-and-motorhome-tested-with-mpu-6050)**: a tile
with centimetres per side/wheel, set up in the editor with its own zero point and an orientation wizard.

---

## 🏠 Home Assistant

The panel does not need Home Assistant – but works well together with it. If you use HA, the panel can also serve
as a **control panel for Home Assistant**.

| Direction | What | Status |
|---|---|---|
| **Satellites → HA** | All satellites register themselves via MQTT discovery: tank probes, temperatures, relays (switchable), inputs, level, extra sensors and their Bluetooth sensors | ✅ working |
| **Zigbee2MQTT → HA** | as usual through Zigbee2MQTT itself | ✅ working |
| **Panel → HA** | Via the integration [simple-open-camper-HA-Integration](https://github.com/cyclemat/simple-open-camper-HA-Integration): selected panel values (lights, switches, batteries, Victron, gas, satellite tanks and temperatures …) as sensors, switches and lights in HA | *(beta)* – P4, round panel, Waveshare |
| **HA → Panel** | Via the same integration: selected HA entities (lights, switches, sensors …) appear on the panel like a satellite "Home Assistant" – as tiles, in rules, the app and the live view | *(beta)* – P4, round panel, Waveshare |

### 🔌 "Simple Open Camper" integration for Home Assistant *(beta)*

Home Assistant connects to the panel itself – **one** WebSocket connection, local or over Tailscale, no MQTT broker.
In the integration you choose **which panel values HA gets** and **which HA entities the panel shows**; each side only
gets what is selected.

1. **Panel:** browser editor → **Settings → Network → Home Assistant** → switch on "Allow Home Assistant to connect" and
   copy the **access code**. (From firmware 0.2.7 on the P4, round panel and Waveshare.)
2. **HA – install:** HACS → ⋮ → **Custom repositories** → `https://github.com/cyclemat/simple-open-camper-HA-Integration`,
   type **Integration** → download → restart HA. (Without HACS: copy `custom_components/simple_open_camper` to
   `config/custom_components/`.)
3. **HA – set up:** Settings → Devices & services → **Add integration → Simple Open Camper** → enter the panel's address
   (LAN IP, Tailscale IP or tailnet name) and the access code.
4. **HA – choose:** on the integration **Configure** →
   step 1 "Take over from the panel": tick panel values (show up in HA, grouped like on the panel) →
   step 2 "Provide to the panel": pick HA entities (show up in the panel's device list, one group per area).

If the panel is not on the same network as HA (e.g. in the camper on the road), put both into your tailnet: on the panel
[Tailscale](#-tailscale--remote-access-from-anywhere-p4-and-round-panel-beta), in HA the Tailscale add-on – then use the
panel's 100.x address.

### 🔁 No data loop

To make sure no value runs in circles (panel → HA → panel → HA …), fixed rules apply:

- The panel reports to HA **only what is attached directly to the panel** (Bluetooth, H2 radio module, heating bus,
  rules).
- What the panel **already receives via MQTT** is **not** passed on: Zigbee2MQTT devices, Cerbo GX, satellites and
  extra displays (they register themselves or have their own HA integrations).
- Values the panel fetches **from Home Assistant** never go back to HA.
- The panel never reads topics below `homeassistant/` as input.
- The HA selection in the editor hides devices that come from the panel itself or its satellites – the panel already
  has them directly.

## 📟 GX Display Emulation *(beta)*

On the **1024 × 600** panels – **Waveshare 7"** and **Elecrow CrowPanel P4 7"** (also 9" and 10.1" with the same
firmware), full firmware and Victron Edition – and *(beta, untested)* on the **800 × 480** panels (CrowPanel P4 5",
Waveshare 4.3" and 7" without B, CrowPanel S3 7"; same layout, a bit smaller) – a **whole page can look and work like
the display of a Victron GX**, inspired by Victron's **GUI v2**. A bar at the bottom offers five views:

| View | What you see |
|---|---|
| **Brief** | state of charge as a large ring with voltage, current, power and time left; solar and shore power on the left (bar = share of the input current limit), AC and DC loads on the right; four tank levels below |
| **Overview** | AC input, inverter/charger, AC loads, solar, battery and DC loads – moving dots on the lines show where the energy flows. Tap a box for its detail window (input limit, on/off) |
| **Levels** | tanks filled from the bottom in the colour of their content, plus temperature sensors – from the GX and from the panel's own sensors (gas, Bluetooth tank modules, climate sensors). Each can be hidden in the editor |
| **Notifications** | GX alarms, warnings and info with device and time; acknowledge one or all; a red number on the bar shows open ones |
| **Settings** | the GX settings like in GUI v2: General, Connectivity, VRM, Integrations, System setup – with switches, option lists and number fields |

<p align="center">
  <img src="assets/victron/gx-kurzinfo.png" alt="GX Display Emulation: brief view with state-of-charge ring, solar, grid, AC and DC loads" width="49%">
  <img src="assets/victron/gx-uebersicht.png" alt="GX Display Emulation: overview with energy flow between grid, inverter/charger, loads, solar and battery" width="49%">
</p>
<p align="center">
  <img src="assets/victron/gx-meldungen.png" alt="GX Display Emulation: GX notifications, tabs active and history" width="49%">
  <img src="assets/victron/gx-einstellungen.png" alt="GX Display Emulation: GX settings, display and appearance page" width="49%">
</p>

### Why “emulation”?

The panel does **not show a picture of the GX**. The GX does not send screen contents over the network: GUI v2 runs on
the GX itself (GX Touch or HDMI) and, for the Remote Console, as a program in the browser. So the panel **rebuilds the
view itself**:

- Values come **directly from the Cerbo GX via MQTT** – on the local network, no cloud, over the same connection as
  the Victron tiles (see [Victron Cerbo GX](#-victron-cerbo-gx)).
- Everything is drawn **in the panel's design**. Layout and operation follow GUI v2, but it is not a copy of the
  Victron screen.
- The **settings menu** is generated from Victron's open-source GUI v2 (`tools/gen_gx_menu.py`): pages, texts (German,
  English, Spanish, French) and GX paths come from there. Licence “Victron Energy OS license v1”, see
  `src/gxmenu/LICENSE-victron.txt` – *this code is based on Victron Energy code*. Not an official Victron Energy
  product.
- Changes are sent **to the GX right away**. Everything except the GX display settings asks for confirmation first.
- A setting only appears if your GX provides it – whatever your system does not have stays hidden.
- The panel only requests the values of the settings page that is currently open (saves memory and network).

Without a Cerbo GX, Brief, Overview and Levels still work – with the values of the Bluetooth devices (Instant Readout,
batteries, gas). Notifications and Settings need the GX.

**Not yet included:** pages of individual devices (e.g. MultiPlus settings), buttons such as “Reboot GX”, and text
input.

### Round panels *(beta, untested)*

On the round panels (1.46" with rotary knob, round 4") the Victron overview is **one entry in the tile sequence** with
its own circular views. Swipe up and down to change the view; the dots on the right show where you are:

- **Brief** – the state-of-charge ring runs along the edge of the display, state of charge and power in the middle,
  solar, grid, AC and DC around it.
- **Overview** as a compass – the battery in the middle, grid, solar, AC and DC around it, moving dots show the
  energy flow.
- **Levels** – one screen per tank or sensor, the whole circle fills from the bottom.
- **Notifications** – one open notification per screen, the rim glows in its colour; press the knob (or tap
  “Acknowledge”) to acknowledge. The LED ring of the 1.46" pulses red while a GX notification is open.
- **Settings as a rotary list** – turn = scroll, press = change or open a sub-page, long press = back. Without a
  knob: tap the top or bottom to scroll, tap the middle to change.

Switch it on in the browser editor with **“Victron overview on the round display”**.

### Setup

1. Connect the Cerbo GX to the panel (enable MQTT on the GX, enter its address on the panel under
   **Settings → Victron**).
2. In the browser editor, select a page or add a new one with **+**.
3. On the right under **Page content**, switch on **“Whole page: Victron overview”** and save. The tiles of this page
   are kept and come back when you switch it off again.
4. Optional: hide single tanks and sensors under **Levels**, and choose “Show only the settings icon” under
   **Settings → Display** – then the page tabs and the clock disappear and you switch pages by swiping.

## 📟 Victron Edition (lean stand-alone firmware)

For everyone who only wants to see **Victron, gas and batteries**, there is the **Simple Open Camper – Victron Edition**,
a lean firmware for the 2.8" display
ESP32-2432S028R (“Cheap Yellow Display”, CYD-ESP32-2.8, about €15): Cerbo GX via WiFi, Victron devices, Truma LevelControl, Mopeka,
batteries with Bluetooth BMS and power stations, plus SuperSense, Simarine STRx, Ruuvi and SwitchBot as beta – as tiles, without a big
panel. **English or German.** The same firmware also exists for the Waveshare 7" with settings on the screen.
MultiPlus and Orion XS/Smart can be controlled there too (Orion: on/off and charging current, beta).

- **⚡ [Web flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/)** – install from the browser
  (Chrome/Edge), choose the language there
- Code, manual and ready-made files: [simply-open-camper-victron-beta](https://github.com/cyclemat/simply-open-camper-victron-beta)
- In this project: environments `satellite-cyd-victron` (German) and `satellite-cyd-victron-en` (English)

## ⚠ Known limitations

| Problem | What to adjust |
|---|---|
| Picture flickers/drifts | Lower `LCD_PCLK_HZ` in `src/app_config.h` to 21 or 18 MHz |
| Touch mirrored/rotated | `TOUCH_SWAP_XY`, `TOUCH_INVERT_X/Y` in `src/app_config.h` |
| Bounce buffer artefacts | Set `LCD_BOUNCE_BUFFER_PX` to 0 |
| No MQTT in router mode | "Allow External" enabled on the Nano? Broker running? Status is shown under **Info** |
| SD card not detected | Format FAT32/exFAT, restart the panel; if needed lower `SD_FREQ_KHZ` |
| Panel restarts with large Zigbee networks | Check the log on "UART"; "Interner RAM knapp" shows where memory gets tight |
| No log on the PC | Use the **"UART"** port, not "USB" |
| Missing umlauts | Run `python3 tools/gen_fonts.py` again |
| `IncompatiblePlatform … 6.2.0-post.1` | Install `pioarduino==6.2.0` in PlatformIO's Python (pioarduino issue #563) |
| `whitespace character in project paths` | Move the project to a path without spaces |

- The board doesn't report whether USB power is present – "USB / battery" is estimated from the voltage trend.
  The 7B has no RTC chip; without internet the time is lost on power failure.
- The 7B's UART header shares its interface with RS485 (switch on the board).

---

## 🔌 REST API

Used by the editor, also handy for your own scripts:

| Endpoint | Purpose |
|---|---|
| `GET /api/info`, `GET /api/devices` | Panel state, device list |
| `GET\|POST /api/layout` | Layout (`?force=1` on conflict) |
| `GET\|POST /api/bg?page=<id>&fmt=jpg` | Background (JPEG 1024 × 600, `&delete=1`) |
| `GET\|POST /api/backup` | `{"create":true}`, `{"restore":"<name>"}`, `{"delete":"<name>"}` |
| `GET\|POST /api/settings` | Settings, incl. `{"ble":{"truma","mopeka","victron","inetx"}}` |
| `POST /api/wifi`, `/api/time`, `/api/refresh`, `/api/reboot`, `/api/saver` | Wi-Fi, time, reload, restart, screen saver |
| `POST /api/ota` | Firmware update (firmware.bin) |
| `GET\|POST /api/saver_logo?fmt=bin\|png` | Custom logo (`&delete=1`) |
| `GET\|POST /api/truma` | `{"scan":true}`, `{"measure":"<mac>"}`, `{"add":{mac,type,name}}`, `{"remove"}`, `{"rename"}`, `{"interval"}` |
| `GET\|POST /api/mopeka` | `{"scan":true}`, `{"add":{mac,name,tank}}`, `{"remove"}`, `{"rename"}`, `{"tank":{mac,tank,empty,full,capacity}}` |
| `GET\|POST /api/victron` | `{"scan":true}`, `{"add":{mac,key,name}}`, `{"key":{mac,key}}`, `{"remove"}`, `{"rename"}` |
| `GET\|POST /api/heat` | `{"src":"cpplus"\|"inetx"\|"alde", "heat":{on,target,mode}, "water", "energy":{e,power}, "clock", "pair", "forget"}` |

---

## 🧩 Protocols & related projects

The device protocols are based on these open projects. What was taken is the **protocol description** (byte
layout, constants, sequences) – the code here is an independent C++ implementation. Exceptions live in
`src/third_party/` (third-party code or data, unchanged with licence notice) and are marked below. Many thanks to the
authors!

| Module (file) | Reference | Licence of the reference | Used for |
|---|---|---|---|
| Truma LevelControl (`src/truma.cpp`) | [cyclemat/HAOS-Truma-Levelcontrol-Integration](https://github.com/cyclemat/HAOS-Truma-Levelcontrol-Integration) | GPL-3.0 | Password/RC4 key, measurement sequence |
| Mopeka (`src/mopeka.cpp`) | [esphome/esphome](https://github.com/esphome/esphome) – `mopeka_pro_check`, `mopeka_std_check` | GPL-3.0 (C++) / MIT (Python) | Pro/Standard packet layout, temperature compensation, echo evaluation, tank dimensions |
| | [Bluetooth-Devices/mopeka-iot-ble](https://github.com/Bluetooth-Devices/mopeka-iot-ble) | MIT | Model list, medium coefficients (air, water) |
| Truma CP Plus (`src/truma_cpplus.cpp`) | [danielfett/inetbox.py](https://github.com/danielfett/inetbox.py) | GPL-3.0 | LIN frames, diagnostic services, status buffers, encoding |
| | [Fabian-Schmidt/esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) | GPL-3.0 | Registration, buffer layouts, ESP32 timing |
| | [muccc/WomoLIN](https://github.com/muccc/WomoLIN) | see project | Early decoding of the Truma LIN protocol (via the two above) |
| Truma Combi direct (`src/truma_combi.cpp`) | [olivluca/TruMinus](https://github.com/olivluca/TruMinus) | GPL-3.0 | LIN master schedule, frames 0x02–0x07/0x16/0x1D, on/off and errors via diagnostics, fault reset, boiler boost |
| Truma iNet Box (`src/truma_inetbox.cpp`) | [Lorilonlon/truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge) | MIT | GATT services and characteristics, value encoding, role swap (panel advertises, box connects), pairing |
| Truma iNet X (`src/truma_inetx.cpp`) | [rpodgorny/hass-truma-inetx](https://github.com/rpodgorny/hass-truma-inetx) | GPL-3.0; its bundled protocol files come from [daaaaan/truma-inetx-ble](https://github.com/daaaaan/truma-inetx-ble) **without a licence** | GATT characteristics, transfer sequence, frames, topics/parameters |
| Alde (`src/alde.cpp`) | [daviddootson/alde_3030_plus](https://github.com/daviddootson/alde_3030_plus) | MIT | Bus layout, control and info frames, red bus (glycol/hot water) |
| | [holdestmade/esphome-alde-3020](https://github.com/holdestmade/esphome-alde-3020) | MIT | 3020 specifics, checksum detection, timing |
| | [darenshaw/truma-inet-x-to-alde-3020](https://github.com/darenshaw/truma-inet-x-to-alde-3020), [inetbox.py issue #28](https://github.com/danielfett/inetbox.py/issues/28) | GPL-3.0 / – | Notes on models and limits (3020 HE) |
| Hymer Connect (`src/hymer.cpp`, `src/hymer_tls.cpp`) | [Facetti/hymer-connect-ha-ble](https://github.com/Facetti/hymer-connect-ha-ble), [BetaHydri/hymer-connect-ha](https://github.com/BetaHydri/hymer-connect-ha) | MIT | GATT services, TLS profile, PIA frames, sensor maps; the seven subscription messages are taken verbatim |
| Tailscale (`src/tailscale.cpp`, `src/third_party/microlink/`) | [CamM2325/microlink](https://github.com/CamM2325/microlink) (includes wireguard-lwip, BSD-3-Clause) | MIT | Tailscale-compatible client, taken over unchanged (only settings instead of Kconfig) |
| Hobby (`src/hobby.cpp`) | [AndreasKirsten79/hobby-caravan-pi](https://github.com/AndreasKirsten79/hobby-caravan-pi) (with [paveltresnak/hobby-caravan-esphome-ble](https://github.com/paveltresnak/hobby-caravan-esphome-ble)) | not stated | protocol knowledge only: BLE service, login, fragments, commands |
| | [BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity](https://github.com/BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity) | MIT | CI-BUS serial: login, commands, variable table |
| Votronic (`src/votronic.cpp`) | [syssi/esphome-votronic](https://github.com/syssi/esphome-votronic) | Apache-2.0 | protocol knowledge: S-BC services, pairing PIN, Display Link frames; own code |
| WLED (`src/wled.cpp`) | [WLED – MQTT interface](https://kno.wled.ge/interfaces/mqtt/) | EUPL-1.2 (WLED) | Topics and commands |
| Cerbo GX (`src/cerbo.cpp`) | [victronenergy/dbus-flashmq](https://github.com/victronenergy/dbus-flashmq), [dbus API in the Victron wiki](https://github.com/victronenergy/venus/wiki/dbus) | see project | Topics, keepalive, value paths |
| Victron Smart Lithium, Smart BatteryProtect (`src/victron.cpp`) | [keshavdv/victron-ble](https://github.com/keshavdv/victron-ble) | Unlicense | Layout of records 0x05 and 0x09 |
| Batteries with BMS (`src/bms.cpp`) | [patman15/aiobmsble](https://github.com/patman15/aiobmsble) | Apache-2.0 | Detection, frames and values for Daly/Bulltron, JBD, JK, LiTime/Redodo, Eco-Worthy, ANT, Vatrer, Super B Epsilon V2 |
| | [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) | AGPL-3.0 | Protocols JBD, JK-BMS (JK02), LiTime |
| CS-BATTERIES, SuperSense (`src/bms.cpp`) | own analysis of the apps | – | CS-BATTERIES login (app key, password), SuperSense tank module |
| Ruuvi (`src/bms.cpp`) | [ruuvi/ruuvi-sensor-protocols](https://github.com/ruuvi/ruuvi-sensor-protocols) | see project | Data formats 3, 5 and 6 (advertisements) |
| Simarine STRx (`src/bms.cpp`) | [Simarine/strx-ble-broadcast-protocol](https://github.com/Simarine/strx-ble-broadcast-protocol) | see project | Advertisements, metadata, AES-CCM encryption |
| Diesel heater (`src/bms.cpp`) | [Spettacolo83/diesel-heater-ble](https://github.com/Spettacolo83/diesel-heater-ble), [homeassistant-diesel-heater](https://github.com/Spettacolo83/homeassistant-diesel-heater), [mSoftMS/AirHeater-BLE](https://github.com/mSoftMS/AirHeater-BLE) | MIT | Frames AA55/AA66/ABBA, XOR key, commands, detection |
| Fridge (`src/bms.cpp`) | [klightspeed/BrassMonkeyFridgeMonitor](https://github.com/klightspeed/BrassMonkeyFridgeMonitor), [deeteeppg/bodega-bluetooth-le-hass](https://github.com/deeteeppg/bodega-bluetooth-le-hass) | MIT | Frames, status, commands |
| | Analysis of the IceCube / Plug-in Festivals app (user's document) | – | Set layout per model, bind |
| BTHome (`src/bms.cpp`) | [bthome.io](https://bthome.io), [Bluetooth-Devices/bthome-ble](https://github.com/Bluetooth-Devices/bthome-ble) | MIT | Object table, encryption |
| Senso4s (`src/mopeka.cpp`) | [ksanislo/senso4s_ble](https://github.com/ksanislo/senso4s_ble) | Apache-2.0 | Advertisements, error and warning codes |
| SwitchBot (`src/bms.cpp`) | [OpenWonderLabs/SwitchBotAPI-BLE](https://github.com/OpenWonderLabs/SwitchBotAPI-BLE) | see project | Advertisements of the thermo-hygrometers |
| | Manufacturer documents or own analysis of the apps | – | Super B (older batteries), Power Quarry/Shentec |
| Renogy (`src/bms.cpp`) | [cyrils/renogy-bt](https://github.com/cyrils/renogy-bt) | GPL-3.0 | Modbus registers of charge controllers, DC-DC chargers, batteries, inverters |
| | [IAmTheMitchell/renogy-ble](https://github.com/IAmTheMitchell/renogy-ble) | Apache-2.0 | Device detection, Smart Shunt 300, Pro battery |
| Power stations (`src/bms_ps.inc`) | [Patrick762/bluetti-bt-lib](https://github.com/Patrick762/bluetti-bt-lib), [warhammerkid/bluetti_mqtt](https://github.com/warhammerkid/bluetti_mqtt) | MIT | Bluetti: Modbus registers, encryption of newer models |
| | [madninjaskillz/allpowers-ble](https://github.com/madninjaskillz/allpowers-ble) | MIT | Allpowers |
| | [Ylianst/ESP-FBot](https://github.com/Ylianst/ESP-FBot) | Apache-2.0 | BrightEMS (Fossibot, AFERIY, Sydpower): service, request, registers – own implementation |
| | [flip-dots/SolixBLE](https://github.com/flip-dots/SolixBLE) | MIT | Anker SOLIX: login, packets, field mapping per model |
| | [rabits/ha-ef-ble](https://github.com/rabits/ha-ef-ble) | Apache-2.0 | EcoFlow: login, encryption, data structures; **key table taken over** (`src/third_party/ecoflow/ef_keydata.h`) |
| Round panel (`src/board_crowpanel146.cpp`) | [Elecrow-RD/CrowPanel-1.46inch-HMI-ESP32-Rotary-Display](https://github.com/Elecrow-RD/CrowPanel-1.46inch-HMI-ESP32-Rotary-Display) | no licence stated | Pin assignment, display init commands |
| Waveshare 4" round (`src/board_p4_hw.cpp`, `src/board_p4_boards.cpp`) | [waveshareteam/ESP32-P4-WIFI6-Touch-LCD-XC](https://github.com/waveshareteam/ESP32-P4-WIFI6-Touch-LCD-XC), BSP `waveshare/esp32_p4_wifi6_touch_lcd_xc` | Apache-2.0 | Pin assignment, timings; **display init commands (JD9365) taken over** |

For the project licence see [Licence](#licence). The licences of the references apply to their code, not to the
own implementation here. For the iNet X, the original
protocol analysis has no licence. This is not legal advice.

### 📚 Libraries, fonts and icons used

| Name | Source | Licence | Used for |
|---|---|---|---|
| LVGL 8.4 | [lvgl/lvgl](https://github.com/lvgl/lvgl) | MIT | UI of all panels and displays |
| ArduinoJson 7 | [bblanchon/ArduinoJson](https://github.com/bblanchon/ArduinoJson) | MIT | JSON (MQTT, web API, settings) |
| NimBLE-Arduino | [h2zero/NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) | Apache-2.0 | Bluetooth (Waveshare, round panel, satellites, Victron display) |
| esp-nimble-cpp | [h2zero/esp-nimble-cpp](https://github.com/h2zero/esp-nimble-cpp) | Apache-2.0 | Bluetooth on the P4 (via the C6 radio chip) |
| LovyanGFX | [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX) | FreeBSD (BSD-2-Clause) | Display driver for round panel and CYD |
| minimp3 | [lieff/minimp3](https://github.com/lieff/minimp3) | CC0 (public domain) | **included** in `src/third_party/minimp3/`: MP3 playback on the P4 |
| micro-ecc | [kmackay/micro-ecc](https://github.com/kmackay/micro-ecc) | BSD-2-Clause | **included** in `src/third_party/`: EcoFlow key exchange, Bluetooth pairing on the P4 |
| Arduino-ESP32 | [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32) | LGPL-2.1 | Framework |
| ESP-IDF | [espressif/esp-idf](https://github.com/espressif/esp-idf) | Apache-2.0 | Framework, incl. MQTT, HTTP server, NimBLE stack |
| ESP-Hosted | [espressif/esp-hosted-mcu](https://github.com/espressif/esp-hosted-mcu) | see project | Wi-Fi/Bluetooth via the C6 (P4) |
| pioarduino | [pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32) | Apache-2.0 | PlatformIO platform |
| Inter | [rsms/inter](https://github.com/rsms/inter) | SIL OFL 1.1 | Font (converted in `src/fonts/`) |
| Phosphor Icons | [phosphor-icons/core](https://github.com/phosphor-icons/core) | MIT | Icons (`tools/gen_icons.py` or `tools/gen_icons.js`) |
| Material Design Icons | [Pictogrammers](https://pictogrammers.com/library/mdi/) | Apache-2.0 | Icon catalogue in the editor (“HA” button, fetched from the internet only on request) |

---

## 📝 Changes

What changed from version to version (German): **[CHANGELOG.md](CHANGELOG.md)**

## 🛠 Feedback & contributions

- Please report bugs and ideas as issues – ideally with a log from the "UART" port
- Pull requests are welcome
- Tested Mopeka, CP Plus, iNet X, Alde, WLED, Cerbo GX, batteries, power stations, SuperSense, Simarine, Ruuvi or SwitchBot?
  Let me know – even if it doesn't work!

---

## ❤ Support & donations

This project is built in my spare time. If it helps you, I'd be happy about a coffee:

**[☕ PayPal – support CycleMat](https://paypal.me/cyclemat)**

**Hardware helps just as much:** I can only add and test new panels, sensors and Victron devices when I have them here. If you'd like to support the project that way: **[🎁 My wish list on Amazon](https://www.amazon.de/hz/wishlist/ls/V9DTDQH5OGB7)**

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
