# Waveshare ESP32-S3-Touch-LCD-7 (7" with 800 × 480, without "B")

Code **WS-S3-7** · Status: ***beta*, not yet tested on real hardware** · Firmware `waveshare-7-800`, in the
[online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) "Waveshare 7" mit 800 × 480 (ohne B, Beta)" ·
Where to buy: [Amazon](https://link.amazon/B09RoDgOg)

[← Board info](EN-Board-Info)

> 💡 **Works, but we recommend a panel with an ESP32-P4.** This panel has an ESP32-S3: internal memory is tight,
> Wi-Fi and Bluetooth share one radio, and not all modules can run at the same time. The P4 is where the main
> development and testing happens – new features arrive there first and run most reliably. Ideally the
> **[CrowPanel Advanced 7" (P4)](EN-Board-CrowPanel-Advanced-7-P4)**, see
> [Panels and requirements](EN-Panels-and-Requirements).

Not to be confused with the **[7B](EN-Board-Waveshare-7B)** (1024 × 600). Inside it is built almost like the
[4.3B](EN-Board-Waveshare-43B) (same display connections, touch and IO expander CH422G). The 7B firmware does **not**
run on it.

## Specs

| | |
|---|---|
| Chip | ESP32-S3 (module ESP32-S3-WROOM-1-N16R8), 2 cores, 240 MHz – like the 7B |
| Memory | 16 MB flash, 8 MB PSRAM |
| Display | 7" IPS, **800 × 480**, parallel RGB, touch GT911 (5 points) |
| Power | USB-C 5 V; connector for a 3.7 V battery |
| RS485 | GPIO 15/16, send/receive switches automatically |
| CAN | built-in transceiver on GPIO 20/19 – **the same pins as USB** |
| Other | SD card, I²C connector, USB-UART port |

**What's included:** the panel interface in 800 × 480, all modules of the 7B – Bluetooth devices, batteries, Victron,
Cerbo GX, Truma, satellites … – and the [GX Display Emulation](EN-GX-Display-Emulation).

**Missing or different:** backlight on/off only (the IO expander has no PWM), no battery display.

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display RGB | as on the [7B](EN-Board-Waveshare-7B): PCLK 7, DE 5, HSYNC 46, VSYNC 3, data 0–2, 10, 14, 17, 18, 21, 38–42, 45, 47, 48 | 16 MHz, approx. 40 Hz |
| I²C | SDA **8**, SCL **9** | touch GT911, IO expander CH422G |
| Touch INT | **4** | |
| microSD (SPI) | MOSI **11**, SCK **12**, MISO **13** | CS via EXIO4 |
| RS485 | RX **16**, TX **15** | preset, module off by default |
| USB / CAN | **19/20** | USB by default; with CAN switched on: TX **20**, RX **19** (switched via EXIO5) |
| Console UART0 | **43/44** | USB-UART port |

**IO expander CH422G:** EXIO1 touch reset · EXIO2 backlight on/off · EXIO3 LCD reset · EXIO4 SD CS · EXIO5 USB/CAN
(low = USB, high = CAN).

## For your own devices

- **RS485** for satellites and Modbus devices: preset on GPIO 15/16, switch on in the web interface under **RS485 / CAN**.
- **CAN** *(beta)*: the built-in port sits on the USB pins. While CAN is running, the **"USB"** port (the ESP32-S3's
  own USB) does not work. **Flashing and log still work via the USB-UART port** (GPIO 43/44), updates also via the web
  interface. Off by default; switch it on under **RS485 / CAN** (with confirmation).
- **LIN** (Truma, Alde): **no pins preset** – GPIO 15/16 (the UART header on the 7B) are RS485 here. Enter free pins in
  the web interface under Gas/Heating yourself.

## Feedback

Nothing has been **tested on a real device** yet – please report as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) (screen, touch, backlight, Wi-Fi, Bluetooth, SD card).

Source of the values: Waveshare's examples for the ESP32-S3-Touch-LCD-7 (including `07_TWAIreceive` for the USB/CAN switch).
