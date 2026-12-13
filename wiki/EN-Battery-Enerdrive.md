# 🔋 Enerdrive ePRO / TBS Dashboard

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *Omnicharge Solar = works (as Renogy); ePRO & co. beta,
untested on hardware* · Connection: Bluetooth · read only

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

## Route B – ePRO Plus, Expert Modular, Omnicharge2/DC (QuickLink)

The battery monitors **ePRO Plus** and **Expert Modular** and the chargers **Omnicharge2** and **Omnicharge DC** run
through the **QuickLink-to-Bluetooth dongle** (TBS-specific service `65333333-…`). The panel now reads them directly.

> **Status:** built in, but **not tested on real hardware** (beta). The protocol is known; if the tile shows no or
> wrong values, a short capture (below) helps us fine-tune it. 👇

### Setup

1. Add the device under **Batteries (BMS) → Add device** / "Unrecognised Bluetooth devices" by hand as
   **"Enerdrive / TBS Dashboard"** (no fixed name filter).
2. The panel connects briefly every ~20 s, queries the device and shows voltage, current, SoC, SoH, temperature and
   time remaining; device errors appear as a note.
3. **Close the original app** – only **one** Bluetooth connection is possible at a time.

Read only: reset, installer lock and writing settings are deliberately **not** built in.

### If values are missing or wrong (capture)

1. Serial command **`tbs`** (turns on the debug log). The panel writes the raw reply as
   `BMS <MAC>: TBS N Rahmen <- …` (serial `log zeigen` or SD card).
2. Also on the phone: **Android developer options → "Bluetooth HCI snoop log"**, connect with the ePRO app, open
   status/history/settings and note the displayed values (photos help).
3. Send both to the developer (GitHub issue or Discord).

## Notes

- Only **one** Bluetooth connection at a time: close the original app.
- Expert Modular can be **PIN-locked** by the installer; whether reading still works then is open.
- Which of the two dongle characteristics (`…CA101`/`…CA102`) writes vs. notifies isn't certain yet – the panel tries
  automatically.

## Protocol

*Technical details – own implementation, no third-party code taken.*

- Route A: BT-1 scheme (`FFD0`/`FFD1` write, `FFF0`/`FFF1` notify), Modbus RTU, SRNE/Rover register map.
  Test frame `FF 03 01 00 00 22 D1 F1`.
- Route B: service `65333333-A115-11E2-9E9A-0800200CA100`, characteristics `…CA101`/`…CA102`, QuickLink (J1939-style
  frames `AA…99`, escape `A9`, PGN/SPN/NAME). NAME request + "send all", then parse live PGNs 127000 ff. – own
  implementation from protocol knowledge (decompiled app, header kept private; no third-party code taken).
- Full detail: [`docs/protokolle/enerdrive_tbs.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/enerdrive_tbs.md)

## Sources

- App "ePRO Battery Monitor" 2.2.2 (`com.enerdrive.dashboardmobile`) – own analysis.
- [cruscio/renogy-bt](https://github.com/cruscio/renogy-bt) (route A, Modbus/UUIDs)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
