# ☀️ KA Solar (KickAss MPPT)

**Settings → [Batteries (BMS)](EN-Batteries)**

| | |
|---|---|
| **Manufacturer** | KickAss Products (Australia), brand **KickAss** |
| **Devices** | MPPT solar charge controllers with the **"KA Solar"** app, e.g. KickAss MPPT 20 A and 40 A, 20 A in-line controller (12/24 V) |
| **Device kind** | solar charge controller (MPPT) |
| **Type in the panel** | **"KA Solar / KickAss MPPT (untested)"** – group "Charging – charge controllers, DC-DC chargers, inverters" |
| **Connection** | Bluetooth, connection · assign by hand (no fixed name) |
| **Can do** | read values · switch the load output on/off (with confirmation) |
| **Status** | ***beta*** – built in from 0.2.62, **not tested on any real controller**. PV power from a guessed register (otherwise charge power), PV current not shown yet. |

> **Beta:** the protocol was worked out from the KA Solar app, but we couldn't check it on **any real controller**
> yet. Feedback (see below) helps a lot.

## Setup

1. Firmware **0.2.62 or newer**.
2. **Close the KA Solar app on the phone** (or switch off Bluetooth on the phone). The controller only talks to one
   device.
3. In the editor go to **Batteries (BMS) → Search** (or **Bluetooth search → Search**).
4. The controller is **not** listed with the recognised devices but further down under
   **"Other Bluetooth devices nearby – battery not recognised? Assign it manually here"**
   (in the Bluetooth search: "Unrecognised Bluetooth devices nearby"). Pick the controller – usually the device with
   service `ffe0` and the strongest signal when you stand next to it. The KA Solar app shows its name too.
5. Choose the type **"KA Solar / KickAss MPPT (untested)"** (group "Charging – charge controllers …") and **Add**.
6. After about half a minute the controller shows up with its values. On the first connection the panel reads the
   model name and firmware from the controller.

No password and no pairing needed. Assigning by hand only works in the web interface, not on the panel itself. The type
is not available on the mini display.

### Why not automatic?

The controller has **no fixed name** (it can be renamed freely) and no manufacturer ID. Service `FFE0`/`FFE1` is also
used by JK, ANT and some JBD batteries and by diesel heaters – the radio signal alone can't reliably identify a KA Solar
controller.

## Values shown

- **Battery:** state of charge, voltage, charge current, battery temperature (with sensor).
- **Solar:** PV voltage and power.
- **Load:** current, power, on/off.
- **Charge state:** off, MPPT/bulk, boost (absorption), float, equalise.
- **Yield today**; controller temperature and total yield in the sub line.
- **Faults** in plain text, e.g. "battery deeply discharged", "PV overvoltage", "load short circuit", "controller too hot".

The PV power comes from a register the app itself doesn't read (probably PV power). If the value is implausible the
panel uses the charge power instead – that one is certain. PV current isn't shown yet.

## Switching the load output

If your controller has a **load output** (DC load), you can switch it on and off on the panel – just like in the app:

- On the panel tap the controller's tile → in the detail view **"Load output" → On / Off**.
- The panel asks first ("Switch on the charge controller's load output?"). The controller takes the new state on the
  next connection (a few seconds) and reports it back.
- The controller's own protections (low-voltage disconnect, short circuit, overload) stay active.

Charge voltages, battery type, factory reset and equalising are **deliberately not** set by the panel – use the app
for that.

## If no values arrive

- Is the KA Solar app on the phone really closed?
- Right device picked? Another `ffe0` device won't answer the request.
- [Switch on the debug log](EN-Troubleshooting) (editor → Settings → Info), wait a few minutes, download the log and send
  it on [Discord](https://discord.gg/wvPvU5Mc6G). The panel then records the raw data (line "KA Solar 0x0101 x19 = …")
  – that also lets us check the guessed PV values.

## Protocol

*Technical details for developers and the curious – the panel uses its own implementation.*

- Modbus RTU at address 1 over a BLE UART bridge: service `FFE0`, write and notify `FFE1`.
- Live data from register `0x0101`, daily values from `0x0400`, load output `0x0120`.
- Details:
  [docs/protokolle/ka_solar.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ka_solar.md).

## Sources

- Protocol knowledge from the vendor app "KA Solar" (not freely licensed), own implementation.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
