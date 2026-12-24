# 🔋 PowerBoozt / Wattstunde Nova

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *PowerBoozt tested on a 200 Ah battery (December 2026), Wattstunde
Nova beta, not tested on any battery* · Connection: Bluetooth, connection

**For:** LiFePO4 batteries that show up via Bluetooth as **"BT-Battery"**.

> Other **Wattstunde** batteries ("WATTSTUNDE" app, no "BT-Battery" name) use a different type – see
> [Wattstunde](EN-Battery-Wattstunde).

## Setup

- **Search for batteries** (editor → Bluetooth search, or on the panel Settings → Batteries (BMS) → Search). The panel
  recognises the battery by the name "BT-Battery" and the service `FFF0`. Then tap it or click **Add**.
- Close the manufacturer's app on your phone first – the battery only talks to one device.
- No password and no pairing needed.
- Some Nova batteries have a different name and only appear under "Other Bluetooth devices nearby": choose
  **"PowerBoozt / Wattstunde Nova"** there and add it.

## Values shown

- State of charge, voltage, current (charging/discharging), temperature (average of the sensors), cycles, nominal capacity.
- All cell voltages and alarms (protection cut-offs).
- **Read only** – nothing is switched or changed on the battery.

## If no values arrive

- "getrennt (Grund 520)" in the log means that the radio link was lost. If the signal is weak (from about −75 dBm), move
  the panel closer to the battery.
- [Turn on the debug log](EN-Troubleshooting): while it is on, every reply of the battery is logged as hex text.

## Protocol

*Technical details for developers – the panel uses its own implementation.*

- Service `FFF0`, notify `FFF1`, request `:015150000EFE~` to `FFF1` or `FFF2`, reply `:0154…~` as hex text.
- Details (German):
  [docs/protokolle/bt_battery.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/bt_battery.md).

## Sources

- [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0) – protocol knowledge, own implementation.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
