# ♨️ Alde

**Settings → Gas/Heating → [Heating](EN-Heating)** · Status: *beta* · Connection: wired, LIN bus

- Connect the LIN wire to the **yellow RJ12 socket** (pin 4, ground pin 2). In the web interface under **Gas/Heating →
  Heating on the LIN bus** choose "Alde Compact" and enter model, UART and pins *(beta)*.
  The panel is the LIN master here (1 kΩ resistor needed) – see [wiring](#wiring).
- The panel polls the boiler every 500 ms and only sends on changes – settings on the Alde panel stay valid.
- Compact 3020 HE: as far as known it can only be read, not controlled – not supported.
- **Alde behind a Truma iNet X** or in a **Hobby** with HobbyConnect box/LSG *(since 0.2.28, beta)*: no cable to the
  Alde needed – see [Truma iNet X](EN-Truma-iNet-X) or [Hobby](EN-Vehicle-Hobby).

## Wiring

![Wiring Alde on the LIN bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_alde.svg)

![RJ12 pinout Alde, yellow socket](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/rj12_alde.svg)

**Basic rules**

- The ESP32 pins only tolerate **3.3 V**. Never connect the bus directly: LIN (12 V) only through a
  **LIN transceiver**, CI-BUS (RS232, ±12 V) only through an **RS232-to-TTL converter**.
- Connect **ground (GND)** of panel, converter and vehicle.
- The panel's **RX** goes to the converter's **output**, the panel's **TX** to its **input**. Nothing arrives?
  Swap RX and TX.
- Each device needs its **own serial port** (UART). UART0 is reserved for log/USB.

| Device | Bus and connector | Converter | Baud | Master | Setting |
|---|---|---|---|---|---|
| Alde 3020/3030 | LIN, **yellow** RJ12 socket: **pin 4 = LIN, pin 2 = ground** | LIN transceiver + master resistor | 19200 | **panel** | web interface: **Gas/Heating** |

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
- Alde 3030 (optional): the internal red bus (glycol/hot-water temperature) can only be listened to with a second
  transceiver (web interface: **Red bus: UART / RX pin**).

Free pins and sockets per panel: [Wired connections → pins per panel](EN-Wired-Connections).

---

← Back to [Heating](EN-Heating)
