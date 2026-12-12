# Waveshare ESP32-P4-WIFI6 (without display)

Short name **WS-P4-WIFI6** · Status: ***beta*, not yet tested on real hardware** (from 0.2.38) · Firmware
`waveshare-p4-wifi6` (chip revision v3.x) or `waveshare-p4-wifi6-r1` (older chips v1.x); in the
[online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) there is **one** entry “Waveshare ESP32-P4-WIFI6
ohne Display (Beta)” with the choice **Chip Rev. 3** / **Chip Rev. < 3** · Where to buy: [Amazon](https://link.amazon/B0geiYITl) · Manufacturer page:
[docs.waveshare.com/ESP32-P4-WIFI6](https://docs.waveshare.com/ESP32-P4-WIFI6)

[← Board info](EN-Board-Info)

## Overview

| | |
|---|---|
| Chip | ESP32-P4 with ESP32-C6 radio (Wi-Fi 6, BLE 5) |
| Memory | 32 MB PSRAM, 32 MB flash |
| Form factor | Pico format, 2 × 20 pin header, USB-C (CH343, console and flashing) |
| Display | **none** – MIPI-DSI/camera connectors stay unused |
| Other | microSD, ES8311 audio codec with amplifier (not used yet), BOOT button |

**A panel without a screen:** the user interface keeps running invisibly. You operate it through the **web interface**
(editor and live view), the **“S.O.C. Live” app**, **Home Assistant** and **additional displays** (e.g. the round 1.46"
or a CYD) – distributing tiles to additional displays works as with any panel. Everything else works like a P4 panel:
Bluetooth devices, Victron, Zigbee module, rules, Tailscale, satellites, RS485, CAN, LIN …

On top of that **wired switches** and **wired sensors** directly on the pin header – relays, dimmers, colour lights,
74HC595 relay boards, climate/current/tank sensors, contacts. See [Sensors](EN-Sensors#wired-switches-directly-on-the-panel-from-0238-beta-untested).

## Setup

1. In the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/) choose the board, select the **chip
   revision** and flash **“Komplett (neu einrichten)”** (full install). The revision is shown by the flasher or by
   `esptool` when connecting (“Chip is ESP32-P4 (revision v3.1)” = Rev. 3, “v1.0”/“v1.3” = Rev. < 3). If one file does
   not start, use the other one.
2. The board opens its own Wi-Fi **“SOC-Panel-XXXX”**, password **`panelsat`**. Connect your phone – the setup page opens
   by itself, otherwise go to **http://4.3.2.1**.
3. Set the access password for the web interface (factory default `panelsat`) and enter the camp Wi-Fi. After that the
   board is reachable under its address in the camp Wi-Fi.

### How do I find the board afterwards?

Without a display the board cannot show its address. To find it in the camp Wi-Fi:

- Open **http://soc-panel.local** in the browser (or your own device name + `.local` if changed) – works on PC, Mac,
  iPhone and most Android phones.
- Look for “soc-panel” in the **router's device list** (e.g. FRITZ!Box: Home Network → Network) and read the address
  there. Tip: enable “always assign the same IP address” in the router.
- Over the **USB cable** (next section): the command `wifi` shows the address.
- If you cannot find it at all: switch off and on 3 times in quick succession – the own Wi-Fi “SOC-Panel-…” is back
  (**http://4.3.2.1**).

### Set up Wi-Fi over the USB cable *(from 0.2.38, beta)*

If you have no phone at hand or want to change the camp Wi-Fi, you can also set up Wi-Fi over the serial console:
connect the board via **USB-C** to the PC, open a serial terminal (e.g. the monitor in VS Code/PlatformIO, PuTTY,
Arduino Serial Monitor) at **115200 baud**, line ending “newline”. Then type:

| Command | Effect |
|---|---|
| `wifi` | status: mode, configured Wi-Fi, connected?, **IP address**, signal, own Wi-Fi, address of the web interface |
| `wifi scan` | list Wi-Fi networks nearby (name, signal, secured/open) |
| `wifi MyWifi secret123` | connect to the Wi-Fi “MyWifi” with password “secret123” |
| `wifi "My Wifi" secret123` | put Wi-Fi names with spaces in quotes |
| `wifi MyWifi` | open Wi-Fi without password |
| `wifi delete` | delete the configured Wi-Fi |
| `wifi ?` | this help |

Upper/lower case of name and password are kept; the password is never shown. After a few seconds check with `wifi`
whether the connection is up and which address the board got. The command exists on all panels, not only on this
one. The console replies in German.

> Note: some terminals restart the board when opening the port (DTR/RTS). That does no harm – wait a moment, then type.

**Wi-Fi cannot be switched off on this device** (without a display you could never reach it again). If the camp Wi-Fi
is not reachable for 3 minutes, the board's own Wi-Fi comes back on by itself.

**Reset without a display:**

| What | Effect |
|---|---|
| Switch off and on **3 times** in quick succession (each time running less than 10 s) | own Wi-Fi “SOC-Panel-…” on immediately |
| Switch off and on **5 times** in quick succession | access password and password of the own Wi-Fi back to `panelsat`, camp Wi-Fi forgotten |
| Hold the **BOOT** button for **3 s** during operation | own Wi-Fi on immediately |
| Hold the **BOOT** button for **10 s** during operation | like 5 times, then restart |

Tiles, devices, rules and all other settings are kept.

## Used by the firmware

| Function | GPIO | Note |
|---|---|---|
| ESP32-C6 radio (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, reset **54** | as on the Waveshare 4C |
| ESP32-C6 radio, further line | **6** | hard-wired |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** (D1–D3 **40–42**), power **45** | supplied via LDO4 |
| ES8311 audio + amplifier | **9–13**, **53** | not used yet, but hard-wired |
| 32 kHz crystal | **0**, **1** | |
| BOOT button | **35** | strapping pin; used for resetting during operation (see above) |
| Console UART0 (USB-C via CH343) | **37** TX, **38** RX | |
| Board I²C | SDA **7**, SCL **8** (on the header) | bus for I²C sensors (leave SDA/SCL empty in the web interface); further I²C devices may share the bus |

## Freely usable pins on the header

25 GPIOs on the pin header plus two solder pads underneath. All pins are **3.3 V** – never apply 5 V or 12 V directly.
Every pin can be input or output; analogue inputs (ADC) only on the marked pins.

| GPIO | Side | ADC | At power-on | Note |
|---|---|---|---|---|
| **2** | left | – | ⚠ **high** (weak pull-up) | JTAG MTCK |
| **3** | left | – | floating | JTAG MTDI |
| **4** | left | – | floating | JTAG MTMS |
| **5** | left | – | floating | JTAG MTDO |
| **20** | right | ✔ (ADC1) | floating | |
| **21** | right | ✔ (ADC1) | floating | |
| **22** | right | ✔ (ADC1) | floating | |
| **23** | right | ✔ (ADC1) | floating | |
| **24** | left | – | floating | USB D− of the P4 – better use last |
| **25** | left | – | ⚠ **high** (USB pull-up) | USB D+ of the P4 – better use last |
| **26** | right | – | floating | |
| **27** | right | – | floating | **Zigbee module TX** (when Zigbee is switched on) |
| **28** | left | – | floating | **Zigbee module RX** (when Zigbee is switched on) |
| **29** | left | – | floating | |
| **30** | left | – | floating | |
| **31** | left | – | floating | |
| **32** | right | – | floating | |
| **33** | right | – | floating | |
| **46** | right | – | floating | |
| **47** | right | – | floating | |
| **48** | right | – | floating | |
| **49** | left | ✔ (ADC2) | floating | |
| **50** | left | ✔ (ADC2) | floating | |
| **51** | left | ✔ (ADC2) | floating | |
| **52** | left | ✔ (ADC2) | floating | |
| **34** | solder pad underneath | – | ⚠ **strapping pin** | do not pull low/high at power-on |
| **36** | solder pad underneath | – | ⚠ **strapping pin** | do not pull low/high at power-on |

“Left/right” = side of the pin header according to the board print – check on your own board before soldering.
The web interface shows the same list in the pin selection (“Wired switches”) with ⚠ and marks pins already used by
another module. The panel **never assigns a pin twice** (switches, sensors, Zigbee, RS485, CAN, LIN, GPS, modem,
Meshtastic, CC1101, Hobby, Votronic).

### What happens at power-on? (undefined states)

After power-on it takes **about 1–2 seconds** (estimated, not measured) until the firmware starts and sets the pins.
During this time, according to the **ESP32-P4 datasheet** (pin overview table, “Reset” column):

- **Almost all pins are high-impedance (“floating”, no pull-up/-down).** A connected input – e.g. a relay module or a
  MOSFET – then sees an **undefined level** and may switch or flicker briefly.
- **GPIO 2** has a **weak pull-up** by default (JTAG) → **high** at start.
- **GPIO 25** has the **pull-up of the USB port** (D+) → **high** at start.
- **GPIO 34 and 36** are **strapping pins**: a fixed level at power-on can put the chip into a different boot mode. Only
  use them if the connected circuit does not pull them at power-on.
- **GPIO 46–48** are on a separate supply rail of the chip according to the schematic (VDD_IO_5) – presumably 3.3 V like
  the others, **not measured**.

**Recommendations:**

- For **relays, pumps, heaters** use pins **without ⚠** and solder in a **pull-down (10 kΩ to GND)**, or a **pull-up to
  3.3 V** for “active low” relay modules – then the relay stays reliably off at start.
- Relay modules with optocoupler and a defined input (built-in resistor) are the easiest solution.
- Relay boards with **74HC595**: connect the **OE** pin with a **pull-up to 3.3 V** – then all relays stay off until the
  firmware has set them.
- Use **GPIO 2 and 25** only for things that tolerate a short “high” at start (inputs, LEDs).
- The **state after start-up** can be set per switch: off (default), on or as before.

## Zigbee radio module

The ESP32-H2 radio module can be connected to the header: **GPIO 27 → module RX**, **GPIO 28 ← module TX**, plus 3.3 V
and GND. Zigbee is **off** by default so that 27/28 stay free – switch it on in the web interface under
**Settings → Zigbee**. If 27/28 are already used by switches/sensors, the panel reports it and does not switch on.
The pins are fixed (firmware); details under [Zigbee](EN-Zigbee).

## For your own devices

- **LIN** (Truma/Alde), **RS485**, **CAN** *(beta)*, **GPS**, **modem**, **Meshtastic**: transceiver or module on free
  pins, enter the pins in the web interface. No presets.
- **I²C sensors** on SDA 7 / SCL 8 – leave SDA/SCL empty in the web interface.
- **Sound:** the ES8311 codec is fitted but not driven yet.
- **PWM:** up to **8** dimmer/colour light channels in total (LEDC of the P4; no backlight that needs one).

## Not on panels yet (satellite only)

IR transmitter/learning, the Trumatic C control panel replacement and the SmartShunt satellite are so far only
available as satellites.

## Feedback

The board is **untested**. Please report everything as a [GitHub issue](https://github.com/cyclemat/simple-open-camper/issues)
– especially whether it starts, which chip revision it has, Wi-Fi/Bluetooth, SD card and how the pins really behave at
power-on.

Sources: Waveshare schematic ESP32-P4-WIFI6, ESP32-P4 datasheet and Technical Reference Manual (Espressif).
