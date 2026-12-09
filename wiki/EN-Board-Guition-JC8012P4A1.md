# Guition JC8012P4A1 (10.1", ESP32-P4)

Status: ***beta*, not yet tested on real hardware** · Firmware `guition-jc8012` (English: `guition-jc8012-en`),
in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) "Guition JC8012P4A1 10,1" (Beta)"

[← Board info](EN-Board-Info)

## Overview

| | |
|---|---|
| Chip | ESP32-P4 with ESP32-C6 radio (Wi-Fi 6, BLE 5) |
| Memory | 16 MB flash, PSRAM |
| Display | 10.1" IPS, 800 × 1280 **mounted in portrait** – the user interface runs **in landscape at 1280 × 800** (the firmware rotates the picture), MIPI-DSI 2 lanes (driver JD9365) |
| Touch | GSL3680 |
| Other | SD card, ES8311 audio codec (not used yet) |

## Board versions

The firmware starts with the **V2** setting. On a **V1**, switch in the web interface under
**Settings → Info → Board** (Wi-Fi keeps working, the panel restarts).

The **V3** has an ESP32-P4 of the newer **chip revision v3.x** and needs its own firmware:
**`guition-jc8012-r3`** (in the online flasher "Guition JC8012P4A1 10,1" V3") *(beta, untested)*. `guition-jc8012`
does not start on a V3 – and vice versa. It uses the same display values as the V2 (not checked yet).

**Picture upside down?** The rotation direction has not been checked on a device yet – please report.

## Touch chip GSL3680

The GSL3680 needs a firmware table from the manufacturer at every start. There is no license for this table, so it
is **not part of the source code**: while building, `tools/fetch_gsl3680.py` downloads it from Guition's package
`guition/esp_lcd_touch_gsl3680` (Espressif Component Registry). Without it the firmware still builds, but touch stays
off (Settings → Info shows "GSL3680: Tabelle fehlt im Build").

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display | MIPI-DSI, LCD reset **27** | LDO3 2.5 V (MIPI) |
| Backlight | **23** (PWM 1 kHz) | |
| Touch GSL3680 | I²C SDA **7**, SCL **8** (address 0x40), INT **21**, reset **22** | |
| Radio ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, reset **54** | |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | assumed (P4 default pins), unverified |

## Not included yet

- Victron overview as a full page (so far only for 1024 × 600 and 800 × 480)
- Screenshot (off with a rotated picture)
- Audio (ES8311), Zigbee slot, battery measurement

## Feedback

Please report everything (picture, rotation, touch, light, Wi-Fi, Bluetooth, SD card) as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) – ideally with a photo of the back (version).

Source of the display values: ESPHome `mipi_dsi/models/guition.py` (MIT license); touch driver sequence after
`guition/esp_lcd_touch_gsl3680` (MIT, own implementation).
