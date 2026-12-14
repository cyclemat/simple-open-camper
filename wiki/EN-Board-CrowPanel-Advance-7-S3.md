# Elecrow CrowPanel Advance 7" with 800 × 480 (ESP32-S3)

Code **EC-S3-7-V1.5** · Status: ***beta*, not yet tested on real hardware** · Firmware `crowpanel-s3-7`, in the
[online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) "CrowPanel Advance 7" mit ESP32-S3 (Beta)" ·
Where to buy: [Amazon](https://link.amazon/B06Ek5hg3)

[← Board info](EN-Board-Info)

> 💡 **Works, but we recommend a panel with an ESP32-P4.** This panel has an ESP32-S3: internal memory is tight,
> Wi-Fi and Bluetooth share one radio, and not all modules can run at the same time. The P4 is where the main
> development and testing happens – new features arrive there first and run most reliably. Ideally the
> **[CrowPanel Advanced 7" (P4)](EN-Board-CrowPanel-Advanced-7-P4)**, see
> [Panels and requirements](EN-Panels-and-Requirements).

> ⚠️ **Don't mix them up:** under almost the same name Elecrow also sells a 7" panel with 800 × 480 (model DIS02170A,
> "CrowPanel Advance 7.0 HMI ESP32 AI Display"). It looks like a big 5" but has **no ESP32-P4, it has an ESP32-S3**. The
> P4 firmware (including the 5" one) does **not** run on it. All 7" panels with a **P4** have 1024 × 600 – see
> [CrowPanel Advanced 7" (P4)](EN-Board-CrowPanel-Advanced-7-P4).

## Specs

| | **CrowPanel Advance 7" 800 × 480** (EC-S3-7) | for comparison: CrowPanel Advanced 5" (P4) |
|---|---|---|
| Chip | ESP32-S3-WROOM-1-N16R8, 2 Xtensa LX7 cores, 240 MHz | ESP32-P4, 2 RISC-V cores, 400 MHz |
| Internal RAM | 512 KB – as tight as on the Waveshare | 768 KB |
| PSRAM / flash | 8 MB / 16 MB | 32 MB / 16 MB |
| Wi-Fi / Bluetooth | inside the S3 (Wi-Fi 4, BLE 5) | separate radio chip ESP32-C6 (Wi-Fi 6) |
| Display | 7" IPS, 800 × 480, parallel RGB, driver SC7277 | 5", 800 × 480, parallel RGB |
| Touch | GT911 (I²C 0x5D, GPIO 15/16) | GT911 |
| Backlight, amplifier | helper controller STC8H1K28 (I²C 0x30) – from board V1.2, V1.0 still PCA9557 | helper controller STC8 (I²C) |
| Sound | I²S speaker and I²S microphone | I²S, amplifier via STC8 |
| SD card | SPI via GPIO 4/5/6 – **shares pins** with sound and radio module | own pins |
| Radio module slot (H2, C6, LoRa, nRF24) | yes, but the **function switch S0/S1** selects radio module **or** microphone/speaker **or** SD card | yes, own pins (GPIO 31/32) |
| Battery | PH2.0 with charger; voltage measurement not described by Elecrow | connector J3, measured via STC8 |
| UART sockets | UART0 GPIO 44/43, UART1 GPIO 19/20 | GPIO 48/47 |
| Boards | V1.0 – V1.5 (in shops V1.4/V1.5; V1.4 = different button, V1.5 = only silkscreen or touch connector) | V1.0 |

**The firmware** is the one of the Waveshare 7B (same chip, same memory) with the interface for 800 × 480 – all modules,
Bluetooth devices, batteries, Victron, Cerbo GX and the [GX Display Emulation](EN-GX-Display-Emulation). Display, touch
and backlight follow Elecrow's examples (board V1.0 with PCA9557, V1.2 and V1.3–V1.5 with STC8 – the firmware detects
this itself). Brightness: V1.3–V1.5 dimmable, V1.0 on/off only, V1.2 only "on" known.

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display RGB | PCLK **39**, DE **42**, HSYNC **40**, VSYNC **41** | 16 MHz, approx. 40 Hz |
| Display data | B0–B4 **21, 47, 48, 45, 38** · G0–G5 **9, 10, 11, 12, 13, 14** · R0–R4 **7, 17, 18, 3, 46** | |
| I²C | SDA **15**, SCL **16** | touch GT911 (0x5D), STC8 (0x30) or PCA9557 (0x18) |
| Touch INT | **1** | |
| microSD (SPI) | MOSI **6**, SCK **5**, MISO **4** | only with function switch S0/S1 set to "SD" |
| Console UART0 | **43/44** | |
| UART1 socket | 19/20 | = USB pins of the S3, not used by the firmware yet |

## For your own devices

- **LIN** (Truma, Alde) and **RS485:** no free GPIOs preset (GPIO 15/16 are the I²C bus here). Enter free pins in the
  web interface yourself – there is hardly anything free on this board.
- **CAN:** no built-in port.
- The **Zigbee radio module** in the slot and **sound** are not used (yet).

## Feedback

Nothing has been **tested on a real device** yet – please report as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) (screen, touch, backlight, Wi-Fi, Bluetooth, SD card).

Data from Elecrow's [wiki](https://www.elecrow.com/wiki/ESP32_Display-7.0_inch%28Advance_Series%29wiki.html) and
[GitHub](https://github.com/Elecrow-RD/CrowPanel-Advance-7-HMI-ESP32-S3-AI-Powered-IPS-Touch-Screen-800x480); the pins
for speaker and SD card partly contradict each other there – check the schematic before soldering.
