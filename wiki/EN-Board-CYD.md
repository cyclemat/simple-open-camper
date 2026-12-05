# CYD – "Cheap Yellow Display" ESP32-2432S028R

Code **CYD-ESP32-2.8** · Status: **tested** · not a panel but a **Victron display**, **satellite with display** or
**extra display**

[← Board info](EN-Board-Info)

## Specs

| | |
|---|---|
| Chip | classic ESP32 (WROOM), **no PSRAM** |
| Display | 2.8", 320 × 240 (ILI9341) |
| Touch | resistive, XPT2046 (own SPI bus) |
| Other | microSD, RGB LED, light sensor, speaker connector |

## Firmware

| Environment (folder `satellite/`) | Used as | Page |
|---|---|---|
| `esp32-cyd` | satellite with its own display in the panel's style | [Satellites](EN-Satellites) |
| `esp32-cyd-remote` | extra display for a panel | [Satellites](EN-Satellites) |
| `esp32-cyd-victron` / `esp32-cyd-victron-en` | stand-alone Victron display | [Victron Edition](EN-Victron-Display) |

In the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/): "CYD-Satellit 2,8"" and
"Zusatzdisplay CYD 2,8"".

**CYD satellite** (from 0.2.27): one large program partition without updater – updates via USB only, in the
[online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) ("Firmware only", settings stay).
**Additional display** and **Victron display** keep the large program partition with a small updater: updates via the
web interface.

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display (SPI) | SCK **14**, MOSI **13**, MISO **12**, CS **15**, DC **2** | |
| Backlight | **21** | |
| Touch XPT2046 (own SPI) | CLK **25**, MOSI **32**, MISO **39**, CS **33**, IRQ **36** | |
| RGB LED | **4 / 16 / 17** | low = on |

## Free for your own devices

Display, touch, SD card and RGB LED use almost all pins – only **GPIO 22** and **27** (connector CN1/P3) and **GPIO 35**
(input only) remain free. For sensors on GPIOs, a separate [satellite](EN-Satellites) is the better choice.
