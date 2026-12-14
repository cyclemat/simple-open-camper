# Waveshare ESP32-S3-Touch-LCD-7B

Code **WS-S3-7B** · Status: **tested** · Firmware `waveshare-7b`, in the
[online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) "Waveshare 7" (7B)" · Where to buy:
[Amazon](https://www.amazon.de/dp/B0FDQXKFJ5)

[← Board info](EN-Board-Info)

> 💡 **Works, but we recommend a panel with an ESP32-P4.** This panel has an ESP32-S3: internal memory is tight,
> Wi-Fi and Bluetooth share one radio, and not all modules can run at the same time. The P4 is where the main
> development and testing happens – new features arrive there first and run most reliably. Ideally the
> **[CrowPanel Advanced 7" (P4)](EN-Board-CrowPanel-Advanced-7-P4)**, see
> [Panels and requirements](EN-Panels-and-Requirements).

## Specs

| | |
|---|---|
| Chip | ESP32-S3, 2 Xtensa LX7 cores, 240 MHz; internal RAM 512 KB (~45 KB free in operation) |
| Memory | 8 MB PSRAM (octal, 80 MHz), 16 MB flash |
| Radio | inside the chip (Wi-Fi 4, BLE 5) |
| Display | 7", 1024 × 600, parallel RGB (refresh rate 25 Hz) |
| Touch | GT911 |
| IO expander | CH32V003 (I²C 0x24): touch reset, backlight (PWM), LCD reset, SD CS, USB/CAN switch, battery measurement |
| Other | microSD, RTC chip, battery connector with voltage measurement, CAN transceiver, RS485 converter |

> ⚠️ **Don't build in everything:** internal RAM is tight. Only build in and switch on the modules you need – details
> under [Panels and requirements](EN-Panels-and-Requirements).

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display RGB | PCLK **7**, DE **5**, HSYNC **46**, VSYNC **3** | |
| Display data | B0–B4 **14, 38, 18, 17, 10** · G0–G5 **39, 0, 45, 48, 47, 21** · R0–R4 **1, 2, 42, 41, 40** | |
| I²C | SDA **8**, SCL **9** | touch GT911, IO expander CH32V003 (0x24) |
| Touch INT | **4** | reset via EXIO1 |
| microSD (SPI) | MOSI **11**, SCK **12**, MISO **13** | CS via EXIO4 |
| USB / CAN | **19/20** | USB by default; with CAN switched on: TX **20**, RX **19** (switched via EXIO5) |
| UART header | **15/16** | switch "UART": free (LIN preset 15 RX / 16 TX); switch "RS485": RS485 converter |
| Console UART0 | **43/44** | flashing and log (USB-C "UART") |
| Flash/PSRAM | 26–37 | do not use |

**IO expander CH32V003:** EXIO1 touch reset · EXIO2 backlight on/off · EXIO3 LCD reset · EXIO4 SD CS · EXIO5 USB/CAN
(low = USB, high = CAN) · EXIO6 LCD supply · PWM register for brightness · ADC for the battery voltage (divider 3:1).

## For your own devices

- **UART header GPIO 15/16** – enough for **one** device: switch to "UART" for LIN (Truma/Alde), Hobby or Votronic,
  switch to "RS485" for the built-in RS485 converter.
- **GPIO 6** is free; whether it is brought out has not been checked.
- **CAN** *(beta)*: built-in transceiver on GPIO 20 (TX) / 19 (RX). These pins belong to the **"USB"** port (the ESP32-S3's
  own USB) – while CAN is running, that port does not work. **Flashing and log still work via the "UART" port**
  (USB-serial converter on GPIO 43/44), updates also via the web interface. Off by default; switch it on in the web
  interface under **RS485 / CAN** (with confirmation).

## Sources

Pins from Waveshare's examples and wiki for the ESP32-S3-Touch-LCD-7B (including example `04_CAN` for the USB/CAN switch).
