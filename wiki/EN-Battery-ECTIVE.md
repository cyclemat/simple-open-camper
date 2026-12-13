# ☀️ ECTIVE / Olys / Antarion Solar

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *Beta – not yet tested on real hardware* ·
Connection: Bluetooth · read only

The MPPT solar charge controllers of the **ECTIVE DSC/SC series** (first generation, app **"ECTIVE Solar"**) have
Bluetooth. The same hardware powers the identical **Olys MPPT5012A/5025A-DUO-BT** and **Antarion MPPT BT 10/20/30 A**
controllers – so one driver covers all three brands.

> **Beta:** The protocol was worked out from the ECTIVE Solar app and the driver reads the live values, but we have not
> yet been able to verify it **on a real controller**. Feedback (see below) helps us a lot.

## What the panel shows

- **PV voltage and power** of the solar panel
- **Battery voltage and charge current** into the battery
- **Load side:** current, voltage, power at the load output
- **Charged energy** (Wh) and charged capacity (Ah)
- **State:** charging / battery full, plus alarms (controller hot, over-/undervoltage)

## Setup

1. On the panel under **Batteries (BMS) → Add device**, pick the controller. The advertised name is often
   **"Solar regulator"**; if it does not show up, add it by hand from **"Unrecognised Bluetooth devices"** as
   **"ECTIVE / Olys / Antarion Solar"**.
2. **Close the original app** – only **one** Bluetooth connection at a time.
3. Done. The tile appears under "Batteries (BMS)" or as a solar tile.

## If values are missing or wrong

Please help us check (this device has not been tested on real hardware yet):

1. Serial command **`ective`** (turns on the debug log) or enable "Debug log" in the web interface.
2. The panel connects briefly every ~20 s and writes the raw reply as
   `BMS <MAC>: ECTIVE <- <hex> (Ziffern: …)` to the log (serial command `log show` or SD card).
3. Send that line **together with the values shown in the ECTIVE app** via GitHub issue or Discord.

## Notes

- **Check the generation:** If your controller uses an external **BT-1 dongle**, it belongs to the "ECTIVE Charge" app
  and probably speaks a different protocol – this path will not fit.
- The **SC Pro series** also has **RS485/Modbus** – the cable route is likely easier there.
- Only **one** Bluetooth connection at a time: close the original app.

## Protocol knowledge

*Technical details for developers and the curious – own implementation from the decompiled app, no third-party code
reused.*

- **Transport:** serial BLE profile, service `18F0`, notify `2AF0`, write `2AF1` (the app's older `FFF0`/`FFE0`
  characteristics are unused legacy code).
- **Request:** after connecting, write `OK` (ASCII) to `2AF1` → the controller continuously streams a live frame of
  two notifications (**20 + 19 characters = 39 ASCII decimal digits**). `0x01` to `2AF1` only requests the history.
- **Live frame** (each character one decimal digit):

  | Chars | Meaning | Factor |
  |------:|---------|--------|
  | 0–2 | charge current | /10 A |
  | 3–5 | battery voltage | /10 V |
  | 6–8 | PV power | W |
  | 9–13 | charged capacity | Ah |
  | 14–19 | charged energy | Wh |
  | 20–22 | PV voltage | /10 V |
  | 23/24 | charge state (0/0 = charging, 0/1 = full) | — |
  | 25–28 | alarms: controller hot, battery over-, PV over-, battery undervoltage | 0/1 |
  | 29 | load on | 0/1 |
  | 30–32 | load current | /10 A |
  | 33–35 | load voltage | /10 V |
  | 36–38 | load power | W |

- The history (up to 13 days) is deliberately not fetched.
- Full detail: [`docs/protokolle/ective_solar.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/ective_solar.md)

## Sources

- App "ECTIVE Solar" 1.4 (code `com.xuaya.olyssolar`, jadx decompile) – own analysis, protocol knowledge only.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
