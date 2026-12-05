# Elecrow CrowPanel Advanced 5" (ESP32-P4)

Code **EC-P4-5-V1.0** · Status: ***beta*, not yet tested on real hardware** · Firmware `crowpanel-p4-5` (folder
`p4-sock32/`, file `panel-crowpanel-p4-5.bin`), in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
"CrowPanel Advanced 5" (Beta)" · Where to buy: [Amazon](https://link.amazon/B0dm5UhlV)

[← Board info](EN-Board-Info)

> Don't mix it up with the **CrowPanel Advance 7" with 800 × 480** – that one has an ESP32-S3 and its own firmware:
> [CrowPanel Advance 7" (S3)](EN-Board-CrowPanel-Advance-7-S3).

## Specs

| | |
|---|---|
| Chip | ESP32-P4, 2 RISC-V cores, 400 MHz; internal RAM 768 KB |
| Memory | 32 MB PSRAM, 16 MB flash |
| Radio | separate radio chip **ESP32-C6** (Wi-Fi 6, BLE 5) via SDIO |
| Display | 5" IPS, **800 × 480**, **parallel RGB (16 bit)** instead of MIPI-DSI |
| Touch | GT911 |
| Backlight and amplifier | via the helper controller **STC8** (I²C 0x2F): register 0x20 = backlight 0–100 %, 0x1A = amplifier |
| Battery | connector J3 (3.7 V); the 5" measures it itself via the STC8 – the voltage is shown in the top bar |

**What's included:** the panel interface for 800 × 480 (3 × 3 tiles per page instead of 5 × 4), all modules of the 7".
The editor adapts to the panel size.

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display RGB | PCLK **3**, DE **2**, HSYNC **40**, VSYNC **41**, data **4–19** | B0–B4 = 8, 7, 6, 5, 4 · G0–G5 = 14, 13, 12, 11, 10, 9 · R0–R4 = 19, 18, 17, 16, 15 |
| Touch GT911 | I²C SDA **45**, SCL **46**, INT **42**, reset **36** | same bus as the STC8 |
| Radio chip ESP32-C6 (SDIO) | CLK **53**, CMD **54**, D0–D3 **52/51/50/49**, reset **20** | hence no battery measurement on GPIO 49 |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** | |
| Sound (I²S) | **21–23** | amplifier via the STC8 |
| Console UART0 | **37/38** | flashing and log |
| Zigbee radio module (H2) | slot as on the 7", but **31 TX / 32 RX** | |
| LIN (Truma/Alde) – preset | UART socket **48 RX / 47 TX** | set the DIP switch to UART |

## For your own devices

- **UART socket:** GPIO 48 (RX) / 47 (TX) as on the 7" – for LIN, an RS485 converter, Hobby or Votronic. Set the DIP
  switch to UART.
- Other pins of the headers have **not been checked yet**.
- **CAN** *(beta)*: via an external transceiver (e.g. SN65HVD230, 3.3 V) on free pins – enter the pins in the web interface under **RS485 / CAN**, off by default.

## Feedback

If you have one: please try it and report as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues)
(screen, touch, backlight, Wi-Fi, Bluetooth, SD card, sound).

Source of the values: Elecrow's repository for the 5" (schematic V1.0, examples Lesson07) – values only.
