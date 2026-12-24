# Board info – pin assignment and connectors

For each board: which pins the firmware uses itself, which connectors there are and what is left for your own devices
(LIN for Truma/Alde, RS485, CAN, Hobby CI-BUS, Votronic, Zigbee radio module). Which panel suits you is explained under
[Panels and requirements](EN-Panels-and-Requirements).

**Source:** the pin tables of the firmware (`src/app_config.h`, `src/board_p4_boards.cpp`,
`src/board_crowpanel146.cpp`, `src/board_fn28.cpp`), which in turn come from the manufacturers' schematics and examples.
Anything that is only "according to the manufacturer" is marked as such – measure on your own board before soldering.

## Panels

| Board | Chip | Screen | Status | Page |
|---|---|---|---|---|
| ⭐ Elecrow CrowPanel Advanced 7" (also 9" and 10.1") | ESP32-P4 | 1024 × 600 | tested (9"/10.1" beta) | [CrowPanel Advanced 7" (P4)](EN-Board-CrowPanel-Advanced-7-P4) |
| Elecrow CrowPanel Advanced 5" | ESP32-P4 | 800 × 480 | *beta* | [CrowPanel Advanced 5" (P4)](EN-Board-CrowPanel-Advanced-5-P4) |
| Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (round 4") | ESP32-P4 | 720 × 720 | *beta* | [Waveshare P4 round 4"](EN-Board-Waveshare-P4-4C) |
| Waveshare ESP32-P4-WIFI6 (Pico format, **without display**) | ESP32-P4 | – (web interface, app, additional displays) | *beta* | [Waveshare P4-WIFI6 without display](EN-Board-Waveshare-P4-WIFI6) |
| Guition JC1060P470 (7") | ESP32-P4 | 1024 × 600 | *beta* | [Guition JC1060P470](EN-Board-Guition-JC1060P470) |
| Guition JC8012P4A1 (10.1") | ESP32-P4 | 1280 × 800 | *beta* | [Guition JC8012P4A1](EN-Board-Guition-JC8012P4A1) |
| Waveshare ESP32-S3-Touch-LCD-7B | ESP32-S3 | 1024 × 600 | tested | [Waveshare 7B](EN-Board-Waveshare-7B) |
| Waveshare ESP32-S3-Touch-LCD-4.3B | ESP32-S3 | 800 × 480 | *beta* | [Waveshare 4.3B](EN-Board-Waveshare-43B) |
| Waveshare ESP32-S3-Touch-LCD-7 (without B) | ESP32-S3 | 800 × 480 | *beta* | [Waveshare 7" 800 × 480](EN-Board-Waveshare-7-800) |
| Elecrow CrowPanel Advance 7" with ESP32-S3 | ESP32-S3 | 800 × 480 | *beta* | [CrowPanel Advance 7" (S3)](EN-Board-CrowPanel-Advance-7-S3) |
| Elecrow CrowPanel 1.46" Rotary (round) | ESP32-S3 | 360 × 360 | tested | [CrowPanel 1.46" round](EN-Board-CrowPanel-146) |
| Freenove FNK0104B 2.8" Touch | ESP32-S3 | 320 × 240 | *beta* | [Freenove 2.8"](EN-Board-Freenove-28) |

## Other devices

| Board | Used as | Page |
|---|---|---|
| "Cheap Yellow Display" ESP32-2432S028R (CYD) | Victron display, satellite with display, extra display | [CYD](EN-Board-CYD) |
| ESP32, ESP32-C3, -S3, -C6, 16-relay board | satellites | [Satellites](EN-Satellites) |
| ESP32-H2 (Elecrow radio module) | Zigbee direct – on the P4 switchable to Bluetooth radio *(beta)* | [Zigbee](EN-Zigbee) |

## At a glance: what is free?

| Panel | LIN (Truma/Alde) | RS485 | CAN *(beta)* | Zigbee radio module (H2) |
|---|---|---|---|---|
| CrowPanel Advanced 7"/9"/10.1" (P4) | preset: UART1 socket **48 RX / 47 TX** | converter on the UART1 socket or header J7, enter the pins | external transceiver, enter free pins yourself | slot, **27 TX / 28 RX** |
| CrowPanel Advanced 5" (P4) | preset: UART socket **48 RX / 47 TX** (DIP switch to UART) | like LIN | external transceiver, enter free pins yourself | slot, **31 TX / 32 RX** |
| Waveshare P4 round 4" | enter the pins yourself (sockets not yet checked) | enter the pins yourself | external transceiver, enter free pins yourself | no slot |
| Waveshare P4-WIFI6 without display | 25 free GPIOs on the header – enter the pins yourself | like LIN | external transceiver, enter free pins yourself | on the header, **27 TX / 28 RX** (off by default) |
| Waveshare 7B | preset: UART header **15 RX / 16 TX** (switch to UART) | same header (switch to RS485) – **only one of the two** | built in, **20 TX / 19 RX**, shares the pins with USB | – |
| Waveshare 4.3B | no free pins | screw terminal, preset **43 RX / 44 TX** | built in, screw terminal, **15 TX / 16 RX** | – |
| Waveshare 7" 800 × 480 | no free pins | preset **16 RX / 15 TX** | built in, **20 TX / 19 RX**, shares the pins with USB | – |
| CrowPanel Advance 7" (S3) | no free pins | no free pins | no built-in port, no free pins | slot present, not used yet |
| CrowPanel 1.46" round | preset: I²C socket J36 **38 RX / 39 TX** | port 1 = J36 (**38/39**), port 2 = J34 (**44/43**) | external transceiver, enter free pins yourself | UART socket J34 **44 RX / 43 TX** |
| Freenove 2.8" | "Expanded IO" connector **GPIO 2/3** | "Expanded IO" | external transceiver, enter free pins yourself | "Expanded IO" **21 TX / 14 RX** |

## Applies to all boards

- **Levels:** all GPIOs are **3.3 V** unless stated otherwise – never connect 5 V or 12 V directly. The 5 V pins on the
  headers are for power only.
- **Strapping pins** (do not pull to ground at power-up): ESP32-S3 GPIO 0, 3, 45, 46; ESP32-P4 GPIO 34–38.
- **LIN** (Truma CP Plus, Alde) always needs a **LIN transceiver** (TJA1020/TJA1021/MCP2025, e.g. [on Amazon](https://link.amazon/B0iOdFabL)), **RS485** an RS485
  converter, **CAN** a CAN transceiver (e.g. SN65HVD230, 3.3 V) – unless the board already has one built in.
- **Interface and pins** for LIN, Hobby CI-BUS, Votronic, RS485 and CAN are chosen in the web interface; the panel
  checks whether another module already uses them. The presets above are only suggestions.
- Wiring with pictures: [Wired connections](EN-Wired-Connections) · sensors on satellites: [Satellites](EN-Satellites).
