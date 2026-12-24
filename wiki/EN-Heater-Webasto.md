# 🔥 Webasto on the W-Bus (Thermo Top, Air Top …)

**Settings → Gas/Heating → wired heater** (editor: Gas/Heating tab) · Status: *beta, not tested on any heater* ·
Connection: W-Bus (single wire, 12 V, 2400 baud 8E1) · since 0.2.28

Webasto parking heaters (coolant heaters **Thermo Top C/E/Evo**, air heaters **Air Top 2000/3500/5000** and others)
have a single-wire line, the **W-Bus**. Normally the timer, MultiControl or Telestart sits on it. The panel or a
[satellite](EN-Satellites) takes over that job – the heater gets the same tile as the Truma (device "Webasto").

## What works

- **Heating** (parking heating) and **ventilation** for the configured **run time** (10–120 min), **off** at any time.
- Display: operating state (starting, burning part/full load, after-run, off, locked …), temperature at the heater
  sensor (Thermo Top: coolant, Air Top: intake air), supply voltage, heating power in W, remaining time, entries in the
  fault memory.
- No target: the heater regulates itself (Air Top: knob on the control element). Clearing the fault memory is not
  possible yet.

## Wiring

As for the LIN bus, a **LIN transceiver** (TJA1020/TJA1021 module [on Amazon](https://link.amazon/B0iOdFabL), L9637) on a serial port:

| Transceiver | Connection |
|---|---|
| **LIN** | the heater's W-Bus wire (in Webasto diagrams usually **blue/white**; the same wire as at the timer or diagnostic plug) |
| **VBAT / 12 V** | permanent plus (fused) |
| **GND** | heater ground |
| **TXD / RXD** | TX or RX pin on the panel/satellite |
| **SLP/EN** | enable pin or tied to 3.3 V |

- **No master resistor/jumper** on the transceiver – the heater has the pull-up.
- An existing timer or Telestart may stay connected but should not be operated at the same time.
- No reply: swap RX and TX; if in doubt check the wire in the heater's wiring diagram.

## Setup

1. **Gas/Heating → wired heater → heater: "Webasto W-Bus (Thermo Top, Air Top, Beta)"**.
2. Enter interface, RX, TX and the enable pin if used.
3. Choose the **run time per start** (default 60 min). The panel keeps the heater awake meanwhile (every 10 s) – then it
   switches off by itself.
4. On a satellite: web interface → **Heizung per Kabel (LIN / UART)** – same fields.

## Good to know

- Thermo Top: "heating" is parking heating (coolant circuit, vehicle fan depending on wiring), "ventilation" only
  switches the vehicle fan (if wired).
- The commands come from the W-Bus description for Thermo Top V; other models may report some values differently.
- Protocol knowledge from libwbus (SourceForge, BSD) and [Moki38/webasto-wbus](https://github.com/Moki38/webasto-wbus)
  (MIT), own implementation:
  [docs/protokolle/webasto_wbus.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/webasto_wbus.md).

---

← Back to [Heating](EN-Heating)
