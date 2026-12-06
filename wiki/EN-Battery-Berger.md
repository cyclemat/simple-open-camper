# 🔋 Berger

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · since 0.2.31 · Connection: Bluetooth, connection

**Manufacturer:** Fritz Berger (batteries with a JBD BMS or their own ASCII protocol)

Berger batteries come with two different apps – and so two protocols:

| App | What is inside | On the panel |
|---|---|---|
| **Berger LFP** | JBD BMS, name "11608…" or "BER11608…" | detected as **JBD** – just search and tap |
| **Berger** | own text protocol (":…~") | assign **by hand** as "Berger (ASCII)" |

## Setup

- **Berger LFP:** Batteries → Search, tap the battery. See also [JBD / Xiaoxiang](EN-Battery-JBD).
- **Berger (ASCII):** the battery has no fixed Bluetooth name. Batteries → Search, then open
  **"Other Bluetooth devices nearby"** at the bottom, pick the battery (usually the strongest signal, service `FFF0`
  or `6E40FFF0`), choose the type **"Berger (ASCII, “Berger” app, untested)"** and **Add**.
- Close the Berger app on the phone first – the battery only talks to one device.

## Values shown (Berger ASCII)

- State of charge, voltage, current (charge/discharge), temperature (average of the sensors), cycles, rated capacity,
  cell voltages (up to 16), alarm if the battery reports none of the states idle/charging/discharging.

## If no values arrive

- **No values or odd values?** It may already work – or it needs a debug log:
  [turn on the debug log](EN-Troubleshooting) (Editor → Settings → Info), assign the battery, wait a few minutes,
  download the log and send it on [Discord](https://discord.gg/wvPvU5Mc6G). The panel then records the battery's reply, so the conversion can be checked.

## Protocol

*For developers and the curious – the panel uses its own implementation.*

- Service `FFF0` with `FFF6` (write and notify), otherwise `6E40FFF0-…` (write `6E40FFF2`, notify `6E40FFF1`).
- Request `:015150000EFE~`, reply `:0154…~` as hex text. Details:
  [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md).
- Berger LFP: JBD protocol; variant with service `FFF0`, write `FFF1`, notify `FFF2`.

## Sources

- Protocol knowledge from the vendor apps "Berger" and "Berger LFP" (not freely licensed), own implementation.
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
