# ⚡ Mastervolt Mass Combi (serial)

**Settings → Sensors → Mastervolt Mass Combi on the serial port** · Status: *beta, not tested on any device* ·
Connection: serial port QRS232 (RJ12) · since 0.2.55

Older Mastervolt **Mass Combi** units have no MasterBus but a serial socket (“QRS232”) that normally takes the remote
panel or the PC-Link. The panel can read the measurements there.

> Newer devices with MasterBus (CombiMaster, ChargeMaster Plus …): see [Mastervolt MasterBus](EN-Vehicle-Mastervolt-MasterBus).

## What works

| Value | |
|---|---|
| Battery voltage, battery current | yes |
| Mains input: voltage, current | yes |
| Output: voltage, current | yes |
| Shore power present, charger on, inverter on, fault | yes (from the remote panel's indicator LEDs) |
| Charge stage (bulk / absorption / float), load in steps | yes (from the indicator LEDs) |

The values appear in the device list under **“Mass Combi”**.

**Read only.** The panel switches neither charger nor inverter and does not change any settings (charge voltages,
shore current limit). It only ever requests four measurement registers.

**The protocol is documented only for the Mass Combi 12/2200-100 (230 V).** Other Mass Combi units should work the same
way, but that is unverified. Mass chargers and Mass Sine inverters: unknown.

## Wiring

The socket works at **5 V** and its ground is **battery negative**. Therefore:

- **A galvanically isolated level shifter is mandatory** (e.g. an ADuM1201 module): one side to the socket (5 V), the
  other to the panel (3.3 V). Without isolation, large equalising currents can flow through ground and damage the
  panel, the Mass Combi or a connected PC.
- Cable: 6-wire telephone cable with an RJ12 plug.

| RJ12 pin (per the PC-Link manual) | Signal | Where to |
|---|---|---|
| 3 | device transmits (TxD) | via the level shifter to the panel's **RX** pin |
| 4 | device receives (RxD) | via the level shifter to the panel's **TX** pin |
| 5 | ground | ground of the device side of the level shifter |
| 1, 2, 6 | unused or, depending on year of manufacture, supply | not to the panel |

> ⚠️ **Measure all pins before connecting.** The pin counting direction and a possible supply pin (one source mentions
> 12 V) are not reliably documented. Ground: continuity to battery negative. The device's transmit line: a steady
> 5 V or so. If any pin carries more than 5 V, do not use that pin.

## Setup

1. **Settings → Sensors** → section “Mastervolt Mass Combi on the serial port”.
2. Enter the port, RX and TX pin and save.
3. Switch on **“Read Mass Combi”**. After a few seconds “Status” shows **“Receiving”**.
4. If a remote panel or a PC is on the same line at the same time, switch on **“Listen only”** – the panel then
   transmits nothing and only reads the replies the device gives to the other one.

## If something does not work

| Display | Meaning |
|---|---|
| “No reply from the device” | RX/TX swapped, level shifter not powered, wrong pin on the socket |
| Implausible values | please report – the serial command `masscombi` shows the raw replies |
| nothing at all | serial `masscombi mithoeren` prints every received byte for 30 s |

Feedback from real devices is very welcome (device type and the output of `masscombi`).

Protocol: [docs/protokolle/mastervolt_qrs232.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/mastervolt_qrs232.md).
