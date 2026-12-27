# Elecrow CrowPanel Advanced 7" (ESP32-P4) – also 9" and 10.1"

⭐ **Recommended panel.** Code **EC-P4-7-V1.2** · Status: **tested** (9" and 10.1": *beta*, same firmware) ·
Firmware `crowpanel-p4` (folder `p4/`), in the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
"CrowPanel Advanced 7"" · Where to buy: [7"](https://link.amazon/B04j2pDnV) · [9"](https://link.amazon/B08MuMOni) ·
[10.1"](https://link.amazon/B01JFBGPf) (Amazon)

[← Board info](EN-Board-Info) · 🖨️ [3D-printed front plate](EN-3D-Print)

## Specs

| | |
|---|---|
| Chip | ESP32-P4, 2 RISC-V cores, 400 MHz; internal RAM 768 KB (~270 KB free in operation) |
| Memory | 32 MB PSRAM, 16 MB flash |
| Radio | separate radio chip **ESP32-C6** (Wi-Fi 6, BLE 5) via SDIO |
| Display | 7" IPS, 1024 × 600, MIPI-DSI 2 lanes (driver EK79007), graphics accelerator |
| Touch | GT911 (I²C 0x5D) |
| Other | microSD, speakers (I²S, 2 channels), microphone, camera connector, battery connector with charger, module slot |
| Battery | charger TP4059; only the helper controller STC8 measures the voltage, not the P4 → your own voltage divider (2 × 100 kΩ on **GPIO 49**) |

**9" and 10.1"** (EC-P4-9/10.1-V1.2): according to Elecrow's documents the same circuit as the 7" V1.2 – same display
driver, same pins and timings. The 7" firmware should run unchanged; the online flasher has a separate entry for each
with exactly this firmware. Not checked by us.

**Board revisions:** V1.0 → V1.1: data lines D0–D3 to the radio chip reversed; V1.2: module slot moved from GPIO 53/54
to 27/28. The firmware knows V1.0, V1.1 and V1.2.

## Pin assignment (used by the firmware)

| Function | GPIO | Note |
|---|---|---|
| Display | MIPI-DSI, LCD reset **41** | LDO3 2.5 V (MIPI), LDO4 3.3 V |
| Backlight | **31** (PWM) | 29 = supply, not touched by the firmware |
| Touch GT911 | I²C SDA **45**, SCL **46**, INT **42**, reset **40** | I²C1, also on socket J13 and the module slot |
| Radio chip ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **17/16/15/14** (V1.0: 14/15/16/17), reset **32** | |
| microSD (SDMMC, 1 bit) | CMD **44**, CLK **43**, D0 **39** | |
| Sound (I²S) | **21/22/23**, amplifier enable **30** | see [Sound & music](EN-Sound-and-Music) |
| Microphone | 20 | not used |
| Camera | I²C2 12/13, reset 11 | not used |
| Console UART0 | **37/38** (CH340K on USB-C "UART") | flashing and log |
| Zigbee radio module (H2) | slot: UART **27 TX / 28 RX** | [Zigbee direct](EN-Zigbee) – or as the Bluetooth radio *(beta)*: same firmware, the panel switches the module, see [Zigbee](EN-Zigbee#h2-module-as-bluetooth-radio-instead-of-zigbee-beta) |
| LIN (Truma/Alde) – preset | UART1 socket **48 RX / 47 TX** | web interface → Gas/Heating |
| Battery measurement | **49** | only with your own voltage divider |

**Reserved** (do not use): 0/1 RTC crystal · 6–10, 27/28 module slot · 11–13 camera · 14–19 SDIO to the radio chip ·
20 microphone · 21–24, 26 I²S · 29 backlight supply · 30 amplifier · 31 backlight (PWM) · 32 C6 reset · 33/34 UART3
socket · 35 BOOT button · 36 download strapping · 37/38 UART0 · 39/43/44 SD card · 40/42 touch · 41 LCD reset ·
45/46 I²C1 · 47/48 UART1 socket.

## Connectors

Read from Elecrow's Eagle schematic **V1.2**
([schematic as PDF](https://github.com/Elecrow-RD/CrowPanel-Advanced-7inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/blob/master/Eagle_SCH%26PCB/1.2/ESP32-P4%20Display%207.0%20inch%20V1.2.pdf) ·
[folder with Eagle files](https://github.com/Elecrow-RD/CrowPanel-Advanced-7inch-ESP32-P4-HMI-AI-Display-1024x600-IPS-Touch-Screen/tree/master/Eagle_SCH%26PCB/1.2)).
Compare other board revisions with the silkscreen before soldering. All signals are **3.3 V** unless stated otherwise.
The 5 V pins are for power only – **never connect them to a GPIO**.

**GPIO header J7 (2 × 12 pins, top)** – eleven GPIOs **directly on the P4**, without series resistors or pull-ups:

| Pin | Signal | Pin | Signal |
|---|---|---|---|
| 1 | 3V3 | 2 | 5 V |
| 3 | 3V3 | 4 | 5 V |
| 5 | 3V3 | 6 | 5 V |
| 7 | GND | 8 | GND |
| 9 | **GPIO 2** | 10 | GND |
| 11 | **GPIO 3** | 12 | **GPIO 54** (ADC) |
| 13 | **GPIO 4** | 14 | **GPIO 53** (ADC) |
| 15 | **GPIO 5** | 16 | **GPIO 52** (ADC) |
| 17 | **GPIO 25** | 18 | **GPIO 51** (ADC) |
| 19 | **GPIO 49** (ADC) | 20 | **GPIO 50** (ADC) |
| 21 | GND | 22 | GND |
| 23 | GND | 24 | GND |

Pin numbers as in the schematic (odd row / even row); the silkscreen on the board is what counts.

- **GPIO 49–54:** ADC2 channels 0–5 (analog up to ~3.1 V). GPIO 49 is intended for the battery voltage divider, the
  other five are free.
- **GPIO 2–5:** low-power pins (wake from deep sleep, touch pads), digital only. **GPIO 25:** digital.
- Each of these pins can get any interface via the GPIO matrix: UART, I²C, SPI, CAN (TWAI), PWM, 1-Wire. Free hardware
  UARTs: **1, 2 and 4** (0 = USB console, 3 = Zigbee radio module). Load: a few mA per pin, always drive relays and LEDs
  through a driver.

**Other connectors**

| Connector | Pins | GPIO / note |
|---|---|---|
| **UART1** (HY2.0-4P, J2) | 1 RX, 2 TX, 3 3V3, 4 GND | **GPIO 48 (RX) / 47 (TX)**, directly on the P4, 3.3 V – free, e.g. for Hobby, Votronic, an RS485 converter or a LIN transceiver |
| **I2C** (HY2.0-4P, J13) | 1 SCL, 2 SDA, 3 3V3, 4 GND | I²C1 **GPIO 46 (SCL) / 45 (SDA)** via level shifter (BSS138), 3.3 V; same bus as touch (0x5D) and module slot – more devices with a free address possible, e.g. relays and ADC for the [CBE DS-300 e-block](EN-E-Block-CBE-DS300) |
| **UART3-IN** (XH2.54-4P, J10) | 1 TX, 2 RX, 3 5 V in, 4 GND | **GPIO 34 (TX) / 33 (RX)** via MOSFET level shifter with **5 V level**; also the 5 V supply of the panel. GPIO 34 is a strapping pin – a device pulling the line low at start-up can disturb booting |
| **Module slot** (2 × 7 pins, J9/J11) | SPI, UART, I²C, 3V3 (own regulator), 5 V | SPI2 **GPIO 8/7/6** (SCK/MISO/MOSI), **GPIO 9/10**, UART2 **GPIO 27 (TX) / 28 (RX)**, I²C1. Used by the plugged-in H2 module (Zigbee or Bluetooth radio) – without a module, GPIO 6–10, 27 and 28 are free via the socket strips |
| Speakers (2 × PH2.0, J4/J6) | left / right | I²S **GPIO 22/21/23**, amplifier enable **GPIO 30** |
| Battery (PH2.0, J3) | +, – | charger TP4059; voltage only measurable via your own divider on GPIO 49 |
| microSD (J5) | – | SDMMC **1 bit**: CLK 43, CMD 44, D0 39 (D1/D2 are not connected to the P4) |
| USB-C "UART" (J1) / "USB" (J16) | – | CH340K → **GPIO 37/38** (UART0: console, flashing) / USB of the P4 (not used by the firmware) |
| Camera (FPC 24-pin) | – | MIPI-CSI, I²C2 **GPIO 12/13**, reset **GPIO 11** – not used |
| STC8 (1 × 4, J8) | TX, RX, 3V3, GND | programming header of the helper controller STC8H1K08 (battery, charging) – **not a GPIO port** |

## For your own devices

- **LIN** for CP Plus/Alde: web interface → Gas/Heating, by default the UART1 socket 48/47.
- **Hobby CI-BUS** and **Votronic Display Link:** Settings → Vehicle or Votronic, choose UART and pins.
- **RS485:** converter on the UART1 socket or on free pins of header J7, enter the pins in the web interface.
- **CAN** *(beta)*: via an external transceiver (e.g. SN65HVD230, 3.3 V) on free pins – enter the pins in the web interface under **RS485 / CAN**, off by default.
- Your own sensors (I²C sensors, MPU-6050, DS18B20, tank probes, analog inputs, contacts …) *(from 0.2.35, beta)*:
  directly on the panel under Settings → Sensors → **Wired sensors** – I²C on connector J13 (leave SDA/SCL empty) or
  on two free pins of header J7 (e.g. SDA = GPIO 2, SCL = GPIO 3), analog values on GPIO 50–54.
  Or on a **[satellite](EN-Satellites)** when the sensor sits far from the panel.

## Notes

- **Upright mounting (portrait)** *(Beta, from 0.2.41)*: for a panel mounted upright there is a separate firmware
  “CrowPanel P4 7"/9"/10,1" Portrait” in the online flasher (interface 600 × 1024). Details:
  [Display → Portrait mode](EN-Display#-portrait-mode--crowpanel-p4-only-beta-from-0241).
- ⚠️ **Update the C6 radio chip – strongly recommended** (right after the first flash): editor → Settings → Info, button "Funkmodul aktualisieren", or the
  serial command `c6update`.
- Early P4 chips (revision v1.x) compute Bluetooth pairing keys wrongly with the hardware ECC – the firmware therefore
  computes them in software automatically.
- Comparison with the Waveshare 7B: [Panels and requirements](EN-Panels-and-Requirements).
