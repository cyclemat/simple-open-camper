# Panels and requirements

## 📋 Requirements

- A panel – see [Which panel?](#-which-panel--finding-the-right-one) for a comparison:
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
- For CP Plus or Alde: a **LIN transceiver** (TJA1020/TJA1021/MCP2025, e.g. [on Amazon](https://link.amazon/B0iOdFabL)) and an RJ12 cable



<a id="which-panel"></a>

## 🖥️ Which panel? – finding the right one

> ⭐ **Our recommendation: a panel with an ESP32-P4** – ideally the **CrowPanel Advanced 7"** (EC-P4-7-V1.2). Only the
> P4 has enough headroom to run all modules at once, plus its own radio chip for Wi-Fi and Bluetooth, a slot for the
> Zigbee radio module, sound and many free connectors. The other panels work too – with the limits listed below.

| Panel | Screen | Chip | Status | Pros | Cons |
|---|---|---|---|---|---|
| ⭐ **[CrowPanel Advanced 7"](EN-Board-CrowPanel-Advanced-7-P4)** (EC-P4-7-V1.2) | 7", 1024 × 600 | P4 | tested | lots of headroom, all modules at once, own radio chip, Zigbee module in the slot, sound, Tailscale, rules, many free GPIOs | more expensive; battery only measurable with your own voltage divider |
| **[CrowPanel Advanced 9" / 10.1"](EN-Board-CrowPanel-Advanced-7-P4)** (EC-P4-9/10.1-V1.2) | 9" / 10.1", 1024 × 600 | P4 | *beta* | like the 7", bigger screen – same firmware | not yet tested on real hardware |
| **[CrowPanel Advanced 5"](EN-Board-CrowPanel-Advanced-5-P4)** (EC-P4-5-V1.0) | 5", 800 × 480 | P4 | *beta* | P4 headroom in a small case, built-in battery measurement, Zigbee slot | fewer tiles per page (3 × 3), not yet tested |
| **[Round 4"](EN-Board-Waveshare-P4-4C)** (WS-P4-4C) | round, 720 × 720 | P4 | *beta* | one big round tile, P4 headroom | no Zigbee slot, no sound yet, no settings menu on the display, not yet tested |
| **[P4 without display](EN-Board-Waveshare-P4-WIFI6)** (WS-P4-WIFI6) | – | P4 | *beta* | small and cheap, P4 headroom, 25 free GPIOs for switches/relays and sensors, Zigbee module on the header | no screen (operated via web interface, app, additional displays), Wi-Fi cannot be switched off, not yet tested |
| **[Waveshare 7B](EN-Board-Waveshare-7B)** (WS-S3-7B) | 7", 1024 × 600 | S3 | tested | cheap, battery connector with measurement, SD card, RTC | **internal RAM is tight** – not all modules at once; image glitches possible with lots of motion; only one free UART |
| **[Waveshare 4.3B](EN-Board-Waveshare-43B)** (WS-S3-4.3B) | 4.3", 800 × 480 | S3 | *beta* | runs directly on 7–36 V, RS485, CAN, 2 inputs and 2 outputs | tight RAM, backlight on/off only, no free pins for LIN, not yet tested |
| **[Waveshare 7" 800 × 480](EN-Board-Waveshare-7-800)** (WS-S3-7, without B) | 7", 800 × 480 | S3 | *beta* | cheap, RS485 | tight RAM, backlight on/off only, CAN only instead of USB, no battery display, not yet tested |
| **[CrowPanel Advance 7" 800 × 480](EN-Board-CrowPanel-Advance-7-S3)** (EC-S3-7) | 7", 800 × 480 | S3 | *beta* | IPS screen, radio module slot | tight RAM; SD card, sound and slot share pins; choose LIN pins yourself; not yet tested. **Don't mix it up** with the P4 models |
| **[Round 1.46"](EN-Board-CrowPanel-146)** (EC-S3-1.46) | round, 360 × 360 | S3 | tested | small, rotary knob and LED ring – as extra display or mini panel | one tile per screen, no SD card, setup in the browser only |
| **[Freenove 2.8" Touch](EN-Board-Freenove-28)** (FN-S3-2.8) | 2.8", 320 × 240 | S3 | *beta* | very cheap and small, 4 tiles per screen, capacitive touch, SD card, battery connector with measurement, all features of the round panel | small picture, setup in the browser only, sound not used, not tested yet |

The **[CYD](EN-Board-CYD)** (ESP32-2432S028R, 2.8") is not a panel but a Victron display, satellite or extra display.
Pin assignment, connectors and free pins of each board: **[Board info](EN-Board-Info)**.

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
| **WS-P4-WIFI6** | Waveshare ESP32-P4-WIFI6 (Pico format, without display, ESP32-P4) – panel without a screen *(beta)* |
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
| Firmware size | ~85 % of the app partition (7 MB since 0.2.65) | ~75 % of the app partition |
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

### ESP32-S3 panels: what is behind it and where it is heading

The S3 panels (Waveshare 7B, 4.3B, 7" 800 × 480, CrowPanel Advance 7") are **still supported** – but only with
tricks and with reduced functionality. The chip is really too small for this firmware.

**Why memory is so tight.** The ESP32-S3 has two kinds of RAM:

- **Internal RAM (about 270 KB usable):** Wi-Fi, Bluetooth, the image transfer to the display and the web server have
  to live here – this cannot be moved. Measured on the 7B with 0.2.55 in router mode, no devices set up: Wi-Fi 54 KB,
  display 45 KB, web server 13 KB; afterwards a good 40 KB are free, during boot briefly only 7 KB.
- **PSRAM (8 MB):** Plenty of room, but slower and not usable for radio or image transfer. Frame buffers, the UI and
  everything that can be moved live here.

**The most important trick: the firmware runs from PSRAM.** At boot the program is copied from flash into PSRAM and
executed from there. The reason is the display: the S3 keeps pushing the image to the screen itself. Whenever
something is written to flash (saving the layout, settings, updates), the flash is locked for a moment – if the
program lived there, the image output would stall as well and the picture would flicker. From PSRAM it keeps running.
This costs about 4.7 MB of PSRAM, which is why the panel reports only about 3.3 MB PSRAM "total". It costs no internal
RAM.

**More tricks:** 25 Hz refresh rate, Bluetooth memory in PSRAM, buffers only when needed, modules off by default.

**Limits you have to expect:**

- Not all modules at once – the more is switched on, the sooner memory runs out (web interface unreachable, Wi-Fi does
  not start, restarts).
- Wi-Fi and Bluetooth share memory and antenna; with many Bluetooth devices it gets tight.
- No built-in MQTT broker, no Tailscale, no rules, no sound (see the table above).
- New features arrive first, and partly **only**, on the P4; on the S3 they are left out if memory is not sufficient.
- The **4.3B** currently has an unsolved memory problem: Wi-Fi does not start reliably there
  ([issue #16](https://github.com/cyclemat/simple-open-camper/issues/16)).

If you are buying new, choose a **P4**. If you own an S3 panel, you can keep using it – ideally with few modules.

## 📌 Details per board

Specs, pin assignment, connectors, free pins for LIN, RS485, CAN and the Zigbee radio module and other details are on a
separate page per board: **[Board info](EN-Board-Info)**.
