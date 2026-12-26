# 🔌 CAN bus

**Settings → [RS485 / CAN](EN-RS485)** (web interface tab) · Status: *beta, untested*

The same tab of the web interface (**RS485 / CAN**) has the **CAN bus** section – on all panels
(ESP32-S3 and ESP32-P4):

- **Switch** (off by default), **bit rate** (125k, 250k, 500k, 1M), **TX/RX pin**, status and receive counter.
- **Listen only** is on by default: the panel neither sends nor acknowledges anything and cannot disturb an existing bus.
- **Panel replies like an inverter** *(beta, off by default, asks before switching on)*: for a battery that is alone
  with the panel on the bus. The panel then acknowledges the battery's messages and sends an inverter's keep-alive
  message every second (ID 0x305, Pylontech protocol); many batteries only send once they get it. Do **not** switch it
  on if an inverter, Cerbo GX or other device talks to the battery. The bit rate must be right (usually 500 kbit/s),
  otherwise the panel disturbs the bus.
- **Pins:** preset where the board has a built-in port – Waveshare 4.3B TX 15 / RX 16 (screw terminal), Waveshare 7"
  and 7B TX 20 / RX 19. Other boards: enter the pins of your own CAN transceiver (e.g. SN65HVD230, 3.3 V; CANH/CANL to
  the bus, 120 Ω termination at both ends of the bus). Free pins per board: [Board info](EN-Board-Info).
- **Waveshare 7"/7B:** the built-in CAN sits on the USB pins. While CAN is running, the **"USB"** port (the ESP32-S3's
  own USB) does not work – that's why the web interface asks before switching it on. Flashing and log still work via
  the **"UART"** port, updates also via the web interface.
- Used for: [battery on the CAN bus](EN-Battery-CAN-Bus) (Pylontech/SMA/Victron protocol), [RV-C](EN-Vehicle-RV-C) (RV CAN), [NMEA 2000](EN-NMEA2000-Boats) (boats, Boat Edition only).

## Building CAN FD yourself *(beta, untested – not in any ready-made firmware)*

The ESP32's CAN port (TWAI) only supports **classic CAN 2.0**: at most 8 bytes per message and at most 1 Mbit/s.
**CAN FD** carries up to **64 bytes** per message and sends the data phase faster (e.g. arbitration at 500 kbit/s, data
at 2 Mbit/s). It is mostly found in newer vehicles; caravan systems (Swift/Sterling, RV-C, NMEA 2000, CAN batteries,
MasterBus) run on classic CAN and don't need CAN FD.

A classic CAN port treats a CAN FD message as an error: in normal operation it sends error frames and **disturbs the
FD bus**; only in listen-only mode does it stay quiet. Drivers that send themselves (RV-C, NMEA 2000, battery reply)
must therefore **never** be connected to a CAN FD bus.

For CAN FD there is a separate module for an add-on chip **Microchip MCP2518FD** on the SPI bus. It is meant **for
building yourself only** and is not included in any firmware of the online flasher or the releases.

**What you need**
- An **MCP2518FD module** with a **CAN FD capable transceiver** (e.g. MCP2562FD, ATA6563, TJA1462). The usual
  transceivers SN65HVD230 or TJA1050 are only meant for up to 1 Mbit/s. Preferably with a **40 MHz crystal** (20 MHz and
  4 MHz work too, but 20 MHz not for 8 Mbit/s).
- **5 free GPIOs:** SCK, MOSI (to SDI), MISO (to SDO), CS and INT, plus 3.3 V and GND; CANH/CANL to the bus. INT can be
  left out; the panel then polls every 2 ms and is more likely to lose messages on a busy bus. Free pins per board:
  [Board info](EN-Board-Info).
- The module uses its own SPI bus (SPI3) – **it does not work together with the CC1101**.

![MCP2518FD module on an ESP32 (wiring)](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/canfd_mcp2518fd.svg)

**Building the firmware** (VS Code with PlatformIO)
1. CrowPanel Advanced 7"/9"/10.1" (P4): in the folder `p4-sock32` pick the environment **`crowpanel-p4-canfd`** and
   upload it. Your settings are kept.
2. Other panels: add the line `-DWITH_CANFD=1` under `build_flags` of your environment in `platformio.ini`.
3. **Sending** is switched off on top of that. If you really need it, set `custom_canfd_tx = 1` on the P4, or
   `-DWITH_CANFD_TX=1` otherwise. Even then sending is off by default and has to be allowed separately in the web
   interface (it asks first). A node with a wrong bit rate disturbs the whole bus – in a vehicle only if you know what
   is on the bus.

**Setup:** web interface → **RS485 / CAN** → section **CAN FD (MCP2518FD)**: enter pins, crystal, bit rate
(arbitration) and bit rate (data phase), then switch it on. By default the panel only listens: it sends nothing,
acknowledges nothing and sends no error frames. Classic CAN messages are received too.

**Viewing:** serial command `canfd` (status, counters) and on the [diagnostics page](EN-Diagnostics) → **Bus capture**
→ **CAN FD** (command `mitschnitt canfd`), with all 64 bytes per message. There are no drivers yet that evaluate CAN FD
messages – the module is the foundation for them.

---

← Back to [RS485 and Modbus](EN-RS485)
