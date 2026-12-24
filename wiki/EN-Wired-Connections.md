# Wired connections (LIN, CI-BUS, Zigbee module)

### 🔌 Wired connections (LIN bus and CI-BUS)

Truma CP Plus, Alde and the Hobby CI-BUS are wired to the panel. **Hymer Connect needs no cable** – it only uses
Bluetooth to the SCU (see above).

**Basic rules**

- The ESP32 pins only tolerate **3.3 V**. Never connect the bus directly: LIN (12 V) only through a
  **LIN transceiver**, CI-BUS (RS232, ±12 V) only through an **RS232-to-TTL converter**.
- Connect **ground (GND)** of panel, converter and vehicle.
- The panel's **RX** goes to the converter's **output**, the panel's **TX** to its **input**. Nothing arrives?
  Swap RX and TX.
- Each device needs its **own serial port** (UART). UART0 is reserved for log/USB.

| Device | Bus and connector | Converter | Baud | Master | Setting |
|---|---|---|---|---|---|
| Truma CP Plus | LIN, RJ12: **pin 3 = LIN, pin 5 = ground** (on the Combi or via a splitter) | LIN transceiver | 9600 | CP Plus | web interface: **Gas/Heating** |
| Alde 3020/3030 | LIN, **yellow** RJ12 socket: **pin 4 = LIN, pin 2 = ground** | LIN transceiver + master resistor | 19200 | **panel** | web interface: **Gas/Heating** |
| Hobby (CI-BUS) | RS232 at the LSG, Hobby wiring kit "Bluetooth-Modul" | RS232-to-TTL converter (MAX3232) | 115200 | LSG | on the panel: **Einstellungen → Fahrzeug** (Vehicle) |
| Hymer Connect | – (Bluetooth) | – | – | – | Einstellungen → Fahrzeug |
| Votronic (Display Link) | RJ11 6-pin: **pin 1 = TXD, pin 6 = ground** (pin 3 open) | voltage divider if above 3.3 V | 1000 | Votronic device | on the panel: **Einstellungen → Votronic** |

**Truma wiring diagrams** – step by step on the pages [CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN) and
[Combi direct](EN-Truma-Combi-Direct):

![Wiring CP Plus on the LIN bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_cpplus.svg)

![Wiring Truma Combi direct](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_combi_direkt.svg)

![RJ12 pinout on the Truma bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/rj12_truma.svg)

**Alde wiring diagram** – details on the page [Alde](EN-Heater-Alde):

![Wiring Alde on the LIN bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_alde.svg)

![RJ12 pinout Alde](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/rj12_alde.svg)

**Hobby wiring diagram (CI-BUS)** – details on the page [Hobby](EN-Vehicle-Hobby):

![Wiring Hobby CI-BUS](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/hobby_cibus.svg)

![DB9 pinout on the RS232 converter](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/hobby_db9.svg)

**Votronic wiring diagram (Display Link)** – details on the page [Votronic](EN-Votronic):

![Wiring Votronic Display Link](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/votronic_displaylink.svg)

**LIN transceiver** (TJA1020/TJA1021 ready-made module [on Amazon](https://link.amazon/B0iOdFabL); MCP2025 likewise):

| Transceiver | Connection |
|---|---|
| VBAT / VS | +12 V vehicle supply (through a fuse) |
| GND | vehicle ground **and** panel GND |
| LIN | LIN wire (pin see table above) |
| RXD | panel RX pin – open-drain output: 4.7 kΩ pull-up to 3.3 V (usually already on ready-made modules) |
| TXD | panel TX pin |
| SLP / NSLP (MCP2025: CS) | to 3.3 V – or to a GPIO entered in the web interface as **Enable pin (SLP/EN)** (the panel drives it high) |

- **Alde:** the panel is the LIN master. It needs a **1 kΩ resistor with a diode** (e.g. 1N4148, anode to +12 V)
  from +12 V to the LIN wire – many modules have a "Master" jumper for this.
- **CP Plus:** the CP Plus is the master, the panel only answers – **no** 1 kΩ resistor, "Master" jumper open.
- Alde 3030 (optional): the internal red bus (glycol/hot-water temperature) can only be listened to with a second
  transceiver (web interface: **Red bus: UART / RX pin**).

**RS232-to-TTL converter for the Hobby CI-BUS** (e.g. MAX3232 module):

| Converter (TTL side) | Panel |
|---|---|
| VCC | **3.3 V** (not 5 V – otherwise 5 V reach the ESP32) |
| GND | GND |
| TXD (output) | RX pin |
| RXD (input) | TX pin |

The RS232 side (D-sub 9) goes to Hobby's "Bluetooth-Modul" wiring kit (TX, RX, ground of the LSG). The kit's pinout is
documented in [BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity](https://github.com/BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity).
Nothing arrives? Swap RX and TX on the RS232 side (null modem). Port and pins are chosen on the panel (no rebuild);
the status shows whether the LSG answers.

**Pins per panel**

| Panel | Connection | Note |
|---|---|---|
| Waveshare 7B | UART header, **GPIO 15/16** (switch set to "UART", not RS485) | Free pins are scarce – the header serves **one** device (CP Plus, Alde **or** Hobby). Docs and wiki disagree on the direction: nothing arrives → swap RX/TX. |
| CrowPanel P4 | free GPIOs on the headers – list under [Board info: CrowPanel Advanced 7"](EN-Board-CrowPanel-Advanced-7-P4#connectors) (e.g. UART1 socket: GPIO 48/47, or J7) | Enter pins in `p4/platformio.ini` or (Hobby) on the panel. **UART3 / GPIO 27/28** is used by the Zigbee radio module (H2) – don't use it while the module is plugged in. |
| Round panel 1.46" | UART socket on the back (1.25 mm, 4-pin): **1 = RX (GPIO 44), 2 = TX (GPIO 43), 3 = 5 V, 4 = GND** | This is where the **Zigbee radio module (H2)** goes, see below. The socket uses **5 V logic** (level shifters on the board). |

**Zigbee radio module (ESP32-H2) on the round panel** *(beta, untested)*: the module is made for the P4's 3.3 V slot,
but the socket on the back of the round panel supplies 5 V and 5 V logic. In between you need:

| From the socket | Via | To the H2 module |
|---|---|---|
| Pin 3 (5 V) | 3.3 V regulator (e.g. AMS1117-3.3, HT7333) | 3V3 |
| Pin 4 (GND) | – | GND |
| Pin 2 (panel TX) | level shifter 5 V → 3.3 V (e.g. BSS138 module) | module RX |
| Pin 1 (panel RX) | level shifter 3.3 V → 5 V | module TX |

Then switch on **Settings → Zigbee → "Use Zigbee module"** in the browser editor (off by default) and pair devices;
they can also be renamed, configured and removed there. New devices get a tile automatically. The pinout comes from
Elecrow's schematic – measure before soldering. **Never connect 5 V or 5 V logic directly to the H2!**
