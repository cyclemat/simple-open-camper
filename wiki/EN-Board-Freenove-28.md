# Freenove 2.8" Touch (FNK0104B)

Code **FN-S3-2.8** · Status: ***beta*, not yet tested on real hardware** · Firmware `freenove28-panel` (folder
`crowpanel146-sock32/`), in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
"Freenove 2,8" Touch (Beta)" · Where to buy: [Amazon](https://link.amazon/B06VUf9V0)

[← Board info](EN-Board-Info)

> 💡 **Works, but we recommend a panel with an ESP32-P4.** This panel has an ESP32-S3: internal memory is tight,
> Wi-Fi and Bluetooth share one radio, and not all modules can run at the same time. The P4 is where the main
> development and testing happens – new features arrive there first and run most reliably. Ideally the
> **[CrowPanel Advanced 7" (P4)](EN-Board-CrowPanel-Advanced-7-P4)**, see
> [Panels and requirements](EN-Panels-and-Requirements).

## Specs

| | |
|---|---|
| Chip | ESP32-S3R8 |
| Memory | 8 MB PSRAM (octal), 16 MB flash |
| Display | 2.8", **320 × 240** (ILI9341 via SPI) |
| Touch | capacitive, FT6336U (I²C 0x38), no calibration |
| Other | microSD, battery connector with charger and voltage measurement, RGB LED, USB-C, codec ES8311 with speaker |

**Full panel** with all functions of the round panel (Bluetooth devices, Victron, Cerbo, heating on the LIN bus,
Zigbee module, rules, broker, Tailscale, Home Assistant). The interface shows **4 tiles per screen** (2 × 2): **swipe
left/right** = next four tiles, **tap** = control page (heating, fridge, power station, MultiPlus) or the device's
values one by one and large (scroll up/down). The info page comes last. No settings menu on the display – setup is done
in the browser (own Wi-Fi with captive portal at 4.3.2.1).

The same device is also available as **extra display** and **satellite with display** (environments
`freenove28-remote` and `freenove28` in the folder `satellite/`, interface like the CYD).

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display (SPI2) | SCK **12**, MOSI **11**, MISO **13**, CS **10**, DC **46** | reset on EN |
| Backlight | **45** (PWM, high = on) | |
| Touch FT6336U | I²C SDA **16**, SCL **15**, INT **17**, reset **18** | same bus as the codec ES8311 (0x18) |
| microSD (SDMMC) | **38–41, 47, 48** | |
| Battery measurement | **9** | divider 1:2, connector JP1 |
| RGB LED (WS2812) | **42** | stays off |
| USB | 19/20 | log and flashing |

## For your own devices

Free is the **"Expanded IO"** connector: **GPIO 2, 3, 14, 21** (3.3 V level; GPIO 3 is a strapping pin).

- **Zigbee radio module (H2):** GPIO **21 (TX) / 14 (RX)**.
- **LIN** (Truma, Alde), RS485 or similar: GPIO **2 and 3** stay free for this – enter the pins in the web interface.
- **CAN** *(beta)*: via an external transceiver (e.g. SN65HVD230, 3.3 V) on free pins – enter the pins in the web interface under **RS485 / CAN**, off by default.
- **Not used yet:** speaker (codec ES8311).

Source of the values: Freenove documents (schematic, examples) – own implementation.
