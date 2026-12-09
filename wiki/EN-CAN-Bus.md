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

---

← Back to [RS485 and Modbus](EN-RS485)
