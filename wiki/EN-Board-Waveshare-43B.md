# Waveshare ESP32-S3-Touch-LCD-4.3B

Code **WS-S3-4.3B** · Status: ***beta*, not yet tested on real hardware** · Firmware `waveshare-43b` (also
`-en`/`-es`/`-fr`), in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
"Waveshare 4,3" (4.3B, Beta)" – choose English there · Where to buy: [Amazon](https://link.amazon/B07nuFtvu)

[← Board info](EN-Board-Info)

> 💡 **Works, but we recommend a panel with an ESP32-P4.** This panel has an ESP32-S3: internal memory is tight,
> Wi-Fi and Bluetooth share one radio, and not all modules can run at the same time. The P4 is where the main
> development and testing happens – new features arrive there first and run most reliably. Ideally the
> **[CrowPanel Advanced 7" (P4)](EN-Board-CrowPanel-Advanced-7-P4)**, see
> [Panels and requirements](EN-Panels-and-Requirements).

Interesting for campers because it runs **directly on 7–36 V** and already has **RS485, CAN and two galvanically
isolated inputs and outputs** on the screw terminal.

> ⚠️ The 4.3B is wired differently inside than the 7B: GPIO 15/16 carry CAN here, not the UART header, and the expander
> pins for inputs and SD card are distributed differently. The 7B firmware does **not** run on the 4.3B.

## Specs

| | |
|---|---|
| Chip | ESP32-S3 (module ESP32-S3-WROOM-1-N16R8), 2 cores, 240 MHz – like the 7B |
| Memory | 16 MB flash, 8 MB PSRAM |
| Display | 4.3" IPS, **800 × 480**, parallel RGB, touch GT911 (5 points) |
| Power | **7–36 V DC** or USB-C 5 V; connector for a 3.7 V battery |
| RS485 | on the screw terminal, send/receive switches automatically, 120 Ω termination by switch |
| CAN | on the screw terminal (transceiver TJA1051), 120 Ω termination by switch |
| Inputs/outputs | **2 inputs** (5–36 V, optocoupler, dry contact or NPN/PNP) and **2 outputs** (open drain, up to 450 mA, 5–36 V) |
| Other | SD card, RTC PCF85063 with battery holder, I²C terminal |

**What's included:** the panel interface for 800 × 480 with all modules of the 7B and the
[GX Display Emulation](EN-GX-Display-Emulation). The **two inputs and two outputs** are available as tiles *(beta)*: in
the device list under **"Klemme"** – inputs DI0/DI1 as state (e.g. door, ignition or shore power contact), outputs
DO0/DO1 as switches. Serial: `dio`, `do 0 ein`.

**Still open:** backlight on/off only (the IO expander has no PWM).

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display RGB | as on the [7B](EN-Board-Waveshare-7B): PCLK 7, DE 5, HSYNC 46, VSYNC 3, data 0–2, 10, 14, 17, 18, 21, 38–42, 45, 47, 48 | 16 MHz, approx. 40 Hz |
| I²C | SDA **8**, SCL **9** | touch GT911, IO expander CH422G |
| Touch INT | **4** | |
| microSD (SPI) | MOSI **11**, SCK **12**, MISO **13** | CS via EXIO4 |
| RS485 (screw terminal) | RX **43**, TX **44** | preset, module off by default – log therefore only via USB |
| CAN (screw terminal) | TX **15**, RX **16** | preset, off by default |
| USB | 19/20 | log and flashing |

**IO expander CH422G:** EXIO0 input DI0 · EXIO1 touch reset · EXIO2 backlight on/off · EXIO3 LCD reset · EXIO4 SD CS ·
EXIO5 input DI1 · OC0/OC1 = outputs DO0/DO1.

## For your own devices

- **RS485** for satellites and Modbus devices: screw terminal, switch on in the web interface under **RS485 / CAN**.
- **CAN** *(beta)*: screw terminal, also under **RS485 / CAN** – e.g. for a [battery on the CAN bus](EN-Battery-CAN-Bus).
- **LIN** (Truma, Alde): **no free GPIOs** – GPIO 15/16 are CAN here. If you don't need CAN, you can enter these pins
  in the web interface under Gas/Heating (only with your own LIN transceiver, [on Amazon](https://link.amazon/B0iOdFabL), not via the CAN terminal).

## Feedback

Nothing has been **tested on a real device** yet – please report as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues) (screen, touch, backlight, Wi-Fi, Bluetooth, SD card).

Source of the values: Waveshare's examples for the ESP32-S3-Touch-LCD-4.3B.
