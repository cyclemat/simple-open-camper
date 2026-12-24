# Elecrow CrowPanel 1.46" Rotary (round)

Code **EC-S3-1.46** · Status: **tested** · Firmware `crowpanel-146` (folder `crowpanel146/`), as extra display
`crowpanel-146-remote`, in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
"CrowPanel 1,46" rund" or "Zusatzdisplay rund 1,46"" · Where to buy: [Amazon](https://link.amazon/B02xEzSrj)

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
| Memory | 8 MB PSRAM, 16 MB flash |
| Display | round, **360 × 360**, SPI |
| Controls | touch, **rotary knob with push button**, **LED ring** (8 LEDs) |
| Other | no SD card |

Small panel or extra display with **one tile per screen**: turn or swipe left/right = next device, press or tap =
switch, up/down = the device's values. No settings menu on the display – setup is done in the browser (own Wi-Fi with
captive portal at 4.3.2.1).

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display (SPI) | **3, 9, 10, 11**, reset **14** | |
| Backlight | **46** (PWM) | |
| Display/peripheral supply | **1, 2** | high = on |
| Touch | I²C **6/7**, INT **5**, reset **13** | own bus |
| Rotary knob | A **45**, B **42**, button **41** | button active low |
| LED ring (WS2812) | data **48**, supply **17** | |
| Power LED | **40** | |
| USB | 19/20 | log and flashing |

## Sockets

| Socket | Pins | Use |
|---|---|---|
| **UART socket J34** (back) | 1 = RX (**GPIO 44**), 2 = TX (**GPIO 43**), 3 = 5 V, 4 = GND | Zigbee radio module (UART2) **or** RS485 port 2 |
| **I²C socket J36** | 1 = SCL (**GPIO 39**), 2 = SDA (**GPIO 38**), 5 V, GND | own bus (touch uses 6/7): preset for **LIN** and **RS485 port 1** (RX 38, TX 39) |

According to Elecrow's schematic both sockets have **level shifters with pull-ups to 5 V** and a 5 V supply – devices
with 3.3 V levels may need a regulator or level shifter. Connecting the Zigbee module, with picture:
[Wired connections](EN-Wired-Connections).

## For your own devices

- **LIN** (Truma, Alde): preset on J36 (UART1, RX 38 / TX 39), LIN transceiver needed ([on Amazon](https://link.amazon/B0iOdFabL)).
- **RS485:** port 1 = J36, port 2 = J34 (then without the Zigbee module).
- **Zigbee radio module (H2):** J34, switch on in the editor under Settings → Zigbee.
- **CAN** *(beta)*: via an external transceiver (e.g. SN65HVD230, 3.3 V) on free pins – enter the pins in the web interface under **RS485 / CAN**, off by default.
