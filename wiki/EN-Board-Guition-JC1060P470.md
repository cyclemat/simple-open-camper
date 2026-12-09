# Guition JC1060P470 (7", ESP32-P4)

Status: ***beta*, not yet tested on real hardware** · Firmware `guition-jc1060` (English: `guition-jc1060-en`),
in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) "Guition JC1060P470 7" (Beta)"

[← Board info](EN-Board-Info)

## Overview

| | |
|---|---|
| Chip | ESP32-P4 with ESP32-C6 radio (Wi-Fi 6, BLE 5) |
| Memory | 16 MB flash, PSRAM |
| Display | 7" IPS, **1024 × 600**, MIPI-DSI 2 lanes (driver JD9165) |
| Touch | GT911 |
| Other | SD card, ES8311 audio codec (not used yet) |

Same user interface as the CrowPanel Advanced 7" (same screen size), with settings on the display and in the browser.

## Board versions

The JC1060P470 exists in several versions. The firmware starts with the **V2** setting (since 2026, "V2" after the
material number on the back). On a **V1** the screen stays white with noise or touch is off – then switch in the web
interface under **Settings → Info → Board** (Wi-Fi keeps working, the panel restarts):

| Choice | Board |
|---|---|
| Guition JC1060P470 7" (V2) | newer version with a different panel (default) |
| Guition JC1060P470 7" (V1, schwarze Platine) | black PCB, JC1060P470C_I_W_Y |
| Guition JC1060P470 7" (V1, gelbe Platine) | yellow PCB, JC1060P470C_I_W – touch mirrored in X and Y |

If your board has an ESP32-P4 of **chip revision v3.x** (`esptool` shows it when connecting), this firmware will not
start – please open an issue, then a separate build will follow.

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display | MIPI-DSI, LCD reset **0** | LDO3 2.5 V (MIPI) |
| Backlight | **23** (PWM 1 kHz) | |
| Touch GT911 | I²C SDA **7**, SCL **8**, INT **21**, reset **22** | |
| Radio ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, reset **54** | SDIO clock reduced: V1 20 MHz, V2 10 MHz |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | assumed (P4 default pins), unverified |
| BOOT button | **35** | |

## For your own devices

- **Zigbee radio module:** no slot.
- **Audio:** the ES8311 codec is not driven yet.
- **Battery measurement:** not available.
- RS485, LIN, CAN: enter the pins yourself in the web interface (no defaults).

## Feedback

Please report everything (picture, touch, light, Wi-Fi, Bluetooth, SD card) as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) – ideally with a photo of the back (version).

Source of the display values: ESPHome `mipi_dsi/models/guition.py` (MIT license).
