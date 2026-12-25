# 🔋 Wattstunde

**Settings → [Batteries (BMS)](EN-Batteries)**

| | |
|---|---|
| **Manufacturer** | **WATTSTUNDE** (brand); the BMS comes from **Topband** |
| **Devices** | LiFePO4 batteries with Bluetooth and the **"WATTSTUNDE"** app (12 V and 24 V) – **not** Wattstunde Nova |
| **Device kind** | battery (BMS) |
| **Type in the panel** | **"Offgridtec / Topband / Wattstunde (untested)"** – group "Batteries" |
| **Connection** | Bluetooth, connection, listen only · assign by hand (no fixed name) |
| **Can do** | read values (read only) |
| **Status** | ***beta*** – built in from 0.2.62, **not tested on any real battery** |

The battery speaks the same protocol as [Offgridtec](EN-Battery-Offgridtec), only with a different start byte – that's
why both share one type in the panel.

## Which type for which battery?

| Battery | Type in the panel | Detection |
|---|---|---|
| Wattstunde battery with the "WATTSTUNDE" app | **Offgridtec / Topband / Wattstunde** | assign by hand (this page) |
| **Wattstunde Nova** (Bluetooth name "BT-Battery") | **PowerBoozt / Wattstunde Nova** | automatic – see [PowerBoozt / Wattstunde Nova](EN-Battery-PowerBoozt) |

If in doubt: if the battery shows up in the search as "BT-Battery", it is a Nova. Otherwise use this page.

## Setup

You need firmware **0.2.62 or newer**. Older versions don't find the start byte in the battery's frames.

> **From 0.2.63** *(beta)* the panel usually detects Topband batteries by itself: they advertise service `FFE0`
> with manufacturer data of ID `0x0000` or `0xFFFF` and no service data. The battery is then listed with the
> recognised batteries straight away. If it is not, assign it by hand:

1. **Close the Wattstunde app on the phone** (or switch off Bluetooth on the phone). The battery only talks to one device.
2. **Find out the battery's name:** the Wattstunde app shows it in its device list. Without the app: scan with
   **nRF Connect** – the battery advertises service `FFE0` and has the strongest signal when you stand next to it.
3. In the editor go to **Batteries (BMS) → Search** (or **Bluetooth search → Search**).
4. The battery is **not** listed with the recognised batteries but further down under
   **"Other Bluetooth devices nearby – battery not recognised? Assign it manually here"**
   (in the Bluetooth search: "Unrecognised Bluetooth devices nearby"). Pick the battery there (service `ffe0`).
5. Choose the type **"Offgridtec / Topband / Wattstunde (untested)"** and **Add**.
6. After about half a minute the values show up under **Batteries**. From now on the MAC address counts – renaming the
   battery in the app doesn't break the assignment.

Set up several batteries one after the other the same way. Assigning by hand only works in the web interface, not on
the panel itself. The type is not available on the mini display.

**No password needed:** the password "5678" in the app only locks renaming inside the app; the battery itself checks
nothing. The panel sends nothing to the battery, it only listens.

### Why not automatic?

The battery has **no fixed name** (it can be renamed freely) and **no manufacturer ID** in its advertising. The only
feature is service `FFE0` – but JK, ANT and LiTime batteries, diesel heaters and many simple Bluetooth radio modules
advertise it too. So the advertising alone can't reliably identify a Wattstunde battery.

## Values shown

- State of charge, voltage, current (charge/discharge), temperature, cycles, remaining capacity, cell voltages (12 V:
  4 cells, 24 V: 8 cells, up to 16).
- Alarms: over/under temperature while charging and discharging, over current while charging and discharging,
  under/over voltage, short circuit.
- **Read only** – switching or changing settings is not possible (the app can't do that either).

## If no values arrive

- Is the Wattstunde app on the phone really closed? As long as it is connected, the panel can't reach the battery.
- Right device picked? Another `ffe0` device won't send matching frames.
- Is it maybe a **Nova** ("BT-Battery")? Then use the type "PowerBoozt / Wattstunde Nova".
- [Switch on the debug log](EN-Troubleshooting) (editor → Settings → Info), wait a few minutes, download the log and send
  it on [Discord](https://discord.gg/wvPvU5Mc6G). If no valid frame arrives, it says
  "kein Offgridtec-/Wattstunde-Rahmen in 8 s" with the raw characters received – that shows us what the battery sends.

## Protocol

*Technical details for developers and the curious – the panel uses its own implementation.*

- Service `FFE0`, notify `FFE4`, rename via `FFE6` (not used by the panel). No pairing, no login.
- The battery sends 121-character text frames by itself: start byte **0xE8**, values as hex text, checksum, end byte
  **0x13**. Offgridtec uses the same frames with `m` … `0x03`.
- Details:
  [docs/protokolle/offgridtec_topband.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/offgridtec_topband.md).

## Sources

- Protocol knowledge from the vendor app "WATTSTUNDE" (Topband library, not freely licensed), own implementation.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
