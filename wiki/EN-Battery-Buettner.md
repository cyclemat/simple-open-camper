# 🔋 Büttner / Dometic energy systems (TEMPRA)

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any device* · Connection: **Bluetooth**
*or* **N-BUS cable** · read only

The panel reads values from Büttner / Dometic energy systems: the **TEMPRA** lithium battery, solar charge controller
("Sun Control"), MT-LB charge booster, mains charger and inverter all sit on the **N-BUS**. There are **two ways** to
the same values – pick the one that suits your setup. Both are **off by default** and only read (nothing is switched).

| Way | What you need | Token required? |
|---|---|---|
| **Bluetooth** | nothing extra – the Büttner Bluetooth gateway must be present | **yes** (captured once from the app) |
| **N-BUS cable** | a small **LIN transceiver** on the bus cable | **no** |

> **Which way?** If you have the Büttner Bluetooth gateway, the Bluetooth way is quickest to set up – but you need the
> access token once. If you want to listen in **without a token** and without radio (or have no gateway), use the
> **cable way**: a LIN transceiver is cheap and the panel only listens.

---

## Way 1: over Bluetooth

### Detection

- The Büttner gateway uses the **Telit Terminal I/O** Bluetooth profile (advertised service `FEFB`). The panel finds
  it automatically in the **[Bluetooth search](EN-Bluetooth-Search)**.
- Not there? It is listed under "Unrecognised Bluetooth devices nearby" – add it by hand as "Büttner / Dometic".

### Entering the token

Logging in to the gateway needs an **access token** (15 characters) that the original app generates randomly and
stores in the device. Get it once like this:

1. On an Android phone turn on the **Bluetooth HCI snoop log** (developer options) and connect the original app to the
   device once.
2. Open the capture in **Wireshark** and search for the text `APP+AEN=` – the 15 characters follow it.
3. Enter those characters in the device's **"PIN"** field (panel or web interface).

The panel then keeps the connection and reads the values continuously.

---

## Way 2: over the N-BUS cable (no token)

The **N-BUS** is a LIN bus (19200 baud). Through a small **LIN transceiver** the panel sits on the bus cable **with
its receiver only** and listens in like a second, silent display – it never transmits and needs no token.

### What you need

- A **LIN transceiver**: **TJA1027** (recommended – `VIO` to 3.3 V gives a level-correct RX) or TJA1021. Both are
  available cheaply as ready-made breakouts (TJA1021 module e.g. [on Amazon](https://link.amazon/B0iOdFabL)).
- Three wires from the N-BUS: **data (LIN)**, **ground (GND)** and **+12 V** (powers the transceiver).

### Wiring

| LIN transceiver | to |
|---|---|
| `LIN` | the N-BUS data wire |
| `GND` | common ground with the N-BUS **and** the panel |
| `VS` / `+12V` | +12 V from the N-BUS |
| `VIO` (TJA1027) | the panel's **3.3 V** |
| `EN` / `STB` | active (high) |
| `RXD` | the **RX pin** you set in the editor |
| `TXD` | **leave unconnected** (the panel does not transmit) |

**N-BUS connector (RJ12, 6-pin):** pin 3 = LIN data wire, pin 2 = GND, pin 1/5 = +12 V. This is manufacturer-typical –
**check with a meter before connecting** (do not swap GND and +12 V).

### Setting up

1. Editor → **Sensors** → turn on **"Büttner / Dometic via N-BUS cable"**.
2. Enter the **interface** (a free UART or an SC16IS752 channel) and the **RX pin** (which goes to the transceiver's
   `RXD`), save.
3. Once frames arrive, the card shows "Receiving" and the frame counter. The battery then appears in the
   **[Bluetooth search](EN-Bluetooth-Search)** under **"Batteries on the cable"** – add it there like any other
   battery.
4. Troubleshooting: the serial command **`nbus`** shows the state, interface, RX pin, received/discarded frames and the
   last device seen (NAD).

> **Several batteries** on the same bus are not yet told apart – the first TEMPRA battery is read. For multiple packs
> please get in touch via Discord/issue.

---

## Values shown (both ways)

- State of charge, voltage, current, power, temperature, cell voltages 1–4, health, rated capacity, time remaining,
  state (on / standby / off, charge booster active, heater on) and faults of the **TEMPRA battery**.
- Drag the tile onto the panel; a **long press** opens the window with all values. Same on the panel and on a
  [satellite](EN-Satellites).
- Values from DC-DC chargers, mains chargers and inverters are not decoded yet.

## Deliberately not built in (safety)

Switching the mains off, disconnecting the battery, changing charge profiles, capacity, battery type or voltage/current
limits and all firmware commands are **not** part of the firmware – on either way. They bypass the device's safety
functions.

## Protocol

*Technical details for developers and the curious – our own implementation, no third-party code taken over.*

- Bluetooth: Telit Terminal I/O (service `FEFB`), ASCII read commands, values as 8-byte `#` frames + family/type.
- Cable: LIN 19200, diagnostic response PID `0x7D`, payload `NAD, 0x06, 0xF4, reg, d0..d3` – **the same data type
  codes** as over Bluetooth.
- Full details: [`docs/protokolle/buettner_nbus.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/buettner_nbus.md)

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (`dometic_bms`, Apache-2.0, protocol knowledge only)
- [Wannesgarrevoet/nbus-esp32](https://github.com/Wannesgarrevoet/nbus-esp32) (MIT, N-BUS over cable)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
