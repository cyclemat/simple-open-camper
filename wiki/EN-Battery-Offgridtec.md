# 🔋 Offgridtec

*Beta – not tested on any battery (since 0.2.36).*

**Manufacturer:** Offgridtec ("Offgridtec Akku Viewer" app). The BMS comes from Topband – other brands using the same
app technology ("LiFePo4 Smart Pro") probably work the same way.

> **Same protocol – also for WATTSTUNDE:** The **WATTSTUNDE** app (`com.smartbattery`) uses the same Topband library
> (`com.topband.lib_ble`) with exactly the same characteristics (service `FFE0`, notify `FFE4`, rename `FFE6`).
> WATTSTUNDE batteries are therefore added the same way: in the editor under "Unrecognised Bluetooth devices" pick the
> device with service `ffe0` and add it as **"Offgridtec / Topband / Wattstunde"**. Other Topband brands (PowerXtreme,
> KiloVault, …) probably work too.

## Setup

- The battery has **no fixed Bluetooth name**; it is only recognised by the service `FFE0`, which other devices use
  too. So assign it by hand: **Editor → Bluetooth search** → Search, then open
  "Unrecognised Bluetooth devices nearby", pick the device with service `ffe0`, choose the type
  **"Offgridtec / Topband (untested)"** and **Add**.
- To find out which device is the battery: check the name shown in the Offgridtec app, or scan with the
  "nRF Connect" app (device with service `FFE0` close to the battery = strong signal).
- Close the Offgridtec app on the phone first – the battery only talks to one device.
- No password needed. The "login" in the app only locks the app itself; the battery checks nothing.

## Values shown

- State of charge, voltage, current (charging/discharging), temperature, cycles, capacity, cell voltages (up to 16).
- Alarm on over/under temperature, over current, under/over voltage and short circuit.
- Whether the battery's "capacity" is the remaining or the nominal capacity is still unclear.
- **Read only** – the panel sends nothing to the battery.

## If no values arrive

- [Turn on the debug log](EN-Troubleshooting) (Editor → Settings → Info), assign the battery, wait a few minutes,
  download the log and send it on [Discord](https://discord.gg/wvPvU5Mc6G). The panel then records what the battery
  sends.

## Protocol

*For developers and the curious – the panel is an independent implementation.*

- Service `FFE0`, notify `FFE4`. The battery sends text frames `m` … `0x03` (121 characters, hex) with a checksum on
  its own; the panel only listens.
- Details (German):
  [docs/protokolle/offgridtec_topband.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/offgridtec_topband.md).

## Sources

- Protocol knowledge from the vendor app "Offgridtec Akku Viewer" (not freely licensed), own implementation.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
