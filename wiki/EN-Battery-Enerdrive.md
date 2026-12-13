# 🔋 Enerdrive ePRO / TBS Dashboard

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *Omnicharge Solar = works (as Renogy); ePRO & co. beta,
capture only* · Connection: Bluetooth · read only

Enerdrive's **"ePRO Battery Monitor"** app is the same as TBS Electronics' **"Dashboard Mobile"**. It serves two very
different device families – and they take two different routes here:

## Route A – Omnicharge Solar: already works (as a "Renogy charge controller")

The **TBS Omnicharge Solar** controllers (OCS100-20/30/50, OCS150-60, OCS250-70) are **SRNE MPPT controllers** inside
and speak **exactly the same Modbus protocol as Renogy** (Rover/Wanderer) over Bluetooth. Our firmware already handles
that.

**How to add an Omnicharge Solar:**

1. Under **Batteries (BMS) → Add device** / **"Unrecognised Bluetooth devices"**, add the controller by hand as a
   **"Renogy charge controller"** (it has no `BT-TH-…` name, so it isn't detected automatically).
2. Done – the tile shows SoC, battery voltage, charge current, PV voltage/power and the charge stage.

See also [Renogy devices](EN-Battery-Renogy).

## Route B – ePRO Plus, Expert Modular, Omnicharge2/DC: capture only

The battery monitors **ePRO Plus** and **Expert Modular** and the chargers **Omnicharge2** and **Omnicharge DC** run
through the **QuickLink-to-Bluetooth dongle** (TBS-specific service `65333333-…`, "DataDump" packets).

> **Important:** We know the values (voltage, current, SoC/SoH, temperature, time remaining, charge stage, alarms,
> history) but **not yet how the packet is laid out** – there is no public project for it. So for now the panel only
> makes a **capture** and shows no readings. With a capture from a real device we'll finish the driver. **We need you**
> for that 👇

### What does the panel do already?

- Add the device by hand under "Unrecognised Bluetooth devices" as **"Enerdrive / TBS Dashboard"** (no fixed name
  filter).
- It connects briefly every ~20 s, subscribes to every notify channel in service `65333333-…` and writes **everything
  received as hex lines into the debug log**.
- **No made-up values:** until the format is confirmed, the tile only shows the capture status.

### How to help rebuild the protocol (capture)

1. **Add the device** in the panel by hand as "Enerdrive / TBS Dashboard". **Close the original app** – only **one**
   Bluetooth connection is possible at a time.
2. **Turn on the capture:** enter the serial command **`tbs`** (turns on the debug log and explains the steps). Or use
   "Debug log" in the web interface.
3. **Also capture on the phone:** in the **Android developer options** enable the **"Bluetooth HCI snoop log"**, connect
   with the ePRO app, open status/history/settings and **note the displayed values** (photos help).
4. **Get the log:** the panel lines look like `BMS <MAC>: TBS <- 94C3…`. Open the HCI snoop log on a PC in Wireshark
   (filter `btatt`): writes = requests, notifications = replies.
5. **Send it to the developer** (GitHub issue or Discord): the hex lines / capture **and** the noted values.

## Notes

- Only **one** Bluetooth connection at a time: close the original app, otherwise no capture happens.
- Expert Modular can be **PIN-locked** by the installer; whether reading still works then is open.

## Protocol

*Technical details – own implementation, no third-party code taken.*

- Route A: BT-1 scheme (`FFD0`/`FFD1` write, `FFF0`/`FFF1` notify), Modbus RTU, SRNE/Rover register map.
  Test frame `FF 03 01 00 00 22 D1 F1`.
- Route B: service `65333333-A115-11E2-9E9A-0800200CA100`, characteristics `…CA101`/`…CA102`, "DataDump" (J1939 terms
  PGN/SPN/NAME, byte stuffing). Packet layout open → determine by capture.
- Full detail: [`docs/protokolle/enerdrive_tbs.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/enerdrive_tbs.md)

## Sources

- App "ePRO Battery Monitor" 2.2.2 (`com.enerdrive.dashboardmobile`) – own analysis.
- [cruscio/renogy-bt](https://github.com/cruscio/renogy-bt) (route A, Modbus/UUIDs)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
