# ☀️ ECTIVE / Olys / Antarion Solar (capture)

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *Beta – byte layout not yet known, capture only* ·
Connection: Bluetooth · read only

The MPPT solar charge controllers of the **ECTIVE DSC/SC series** (first generation, app **"ECTIVE Solar"**) have
Bluetooth. The same hardware powers the identical **Olys MPPT5012A/5025A-DUO-BT** and **Antarion MPPT BT 10/20/30 A**
controllers – so one driver covers all three brands.

> **Important:** We know the values (PV voltage/power, battery voltage, charge current, load side, history) but **not
> yet where they sit in the Bluetooth packet** – there is no public project for it. So for now Simple Open Camper only
> **captures** the traffic and does not show readings yet. With a capture from a real controller we finish the driver.
> **We need your help** 👇

## What the panel already does

- Detects the controller (advertised name usually **"Solar regulator"**); otherwise add it by hand from
  "Unrecognised Bluetooth devices" as **"ECTIVE / Olys / Antarion Solar"**.
- Connects briefly every ~20 s, subscribes to every notify channel (service `FFF0`/`FFE0`), sends the two candidate
  commands `014B`/`024B` and writes **everything received as hex lines to the debug log**.
- **No made-up values:** until the format is confirmed, the tile only shows the capture status.

## How to help reverse the protocol (capture)

You only need the controller, the panel, and briefly the **ECTIVE Solar app** on your phone.

1. **Add the controller:** On the panel under **Batteries (BMS) → Add device**, pick the controller (or add it by hand
   as "ECTIVE / Olys / Antarion Solar"). **Close** the original app – only **one** Bluetooth connection at a time.
2. **Start the capture:** Type the serial command **`ective`**. It turns the debug log on and explains the steps.
   (Alternatively enable "Debug log" in the web interface.)
3. **Let it run** and **note the values shown in the ECTIVE app** (e.g. battery 13.2 V, PV 18.6 V, charge current
   2.4 A). Best do it two or three times with **different** values (sun/shade, morning/evening).
4. **Grab the log:** The lines look like
   `BMS <MAC>: ECTIVE 014B/ascii <- 3031...` – they are in the debug log (serial command `log zeigen`/`log show` or on
   the SD card).
5. **Send it to the developer** (GitHub issue or Discord): the hex lines **and** the app values you noted.

The PC tool `ective_decode.py` then finds the byte positions automatically and we complete the driver – after which the
tile shows real values for ECTIVE, Olys **and** Antarion.

## Notes

- **Check the generation:** If your controller uses an external **BT-1 dongle**, it belongs to the "ECTIVE Charge" app
  and probably speaks a different protocol – this path will not fit.
- The **SC Pro series** also has **RS485/Modbus** – the cable route is likely easier there (see
  [Solar/Inverter (Modbus)](EN-Solar-Modbus)).
- Only **one** Bluetooth connection at a time: close the original app, otherwise no capture happens.

## Protocol

*Technical details for developers and the curious – own implementation, no third-party code reused.*

- TI-CC254x module: service `FFF0` ("Simple Profile") or `FFE0`, notify e.g. `FFE1`/`FFF6`, CCCD `2902`.
- The app assembles the reply from **two notifications (19 + 20 bytes)**, values as **hex text with checksum**. Byte
  positions are open → determine them from a capture.
- Full detail: [`docs/protokolle/ective_solar.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ective_solar.md)

## Sources

- App "ECTIVE Solar" 1.4 (code `com.xuaya.olyssolar`), manufacturer documents – own analysis.
- [Capture guide (Olen/solar-monitor)](https://github.com/Olen/solar-monitor/blob/master/REVERSE-ENGNEER.md)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
