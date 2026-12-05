# Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (round 4")

Code **WS-P4-4C** · Status: ***beta*, not yet tested on real hardware** · Firmware `waveshare-p4-4c` (chip revision
v3.x) or `waveshare-p4-4c-r1` (older chips v1.x), in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
"Waveshare 4" rund (ESP32-P4, Beta)" or "… älterer Chip v1.x (Beta)" · Where to buy: [Amazon](https://link.amazon/B0jhvEjNU)

[← Board info](EN-Board-Info)

## Specs

| | |
|---|---|
| Chip | ESP32-P4 with radio chip ESP32-C6 (Wi-Fi 6, BLE 5) |
| Memory | 32 MB PSRAM, 32 MB flash |
| Display | round 4" IPS, **720 × 720**, MIPI-DSI 2 lanes (driver JD9365) |
| Touch | GT911 (without INT/reset line) |
| Other | SD card, sound codec ES8311 (not used yet) |

**Interface like the round 1.46" panel**, just twice the size: one big round tile per screen, **swipe left/right** =
next device, **swipe up/down** = the device's values one by one and large, tap = switch. No settings menu on the
display – setup is done in the browser (own Wi-Fi with captive portal at 4.3.2.1). No rotary knob, no LED ring.

**Two firmware files because of the chip revision:** Waveshare's examples are set up for the ESP32-P4 **revision v3.x**,
but there are also boards with an older chip – for v3.x `panel-waveshare-p4-4c.bin` (environment `waveshare-p4-4c`,
own folder `p4-rund4/` with its own framework), for the **older chip v1.x** `panel-waveshare-p4-4c-r1.bin`
(environment `waveshare-p4-4c-r1` in `p4-sock32/`). `esptool` shows the revision when connecting ("Chip is ESP32-P4
(revision v3.1)"); if one file does not start, use the other.

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display | MIPI-DSI, LCD reset **27** | LDO3 2.5 V (MIPI) |
| Backlight | **26** (PWM 5 kHz, inverted) | |
| Touch GT911 | I²C SDA **7**, SCL **8** | |
| Radio chip ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, reset **54** | Espressif's default assignment (Waveshare's examples set none) |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | powered via LDO4 |
| Console UART0 | **37/38** | |

## For your own devices

- The sockets have **not been checked against the schematic yet** – LIN, RS485 etc. have no preset, enter the pins in
  the web interface yourself.
- **Zigbee radio module:** no slot; possible via the UART socket, not provided yet.
- **Sound:** the ES8311 codec needs its own driver – not included yet.
- **CAN** *(beta)*: via an external transceiver (e.g. SN65HVD230, 3.3 V) on free pins – enter the pins in the web interface under **RS485 / CAN**, off by default.

## Feedback

If the panel reports "Funkchip antwortet nicht" (radio chip not responding), please open a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) – likewise for anything else (screen, touch,
backlight, Wi-Fi, Bluetooth, SD card).

Source of the values: Waveshare BSP `esp32_p4_wifi6_touch_lcd_xc` (Apache-2.0).
