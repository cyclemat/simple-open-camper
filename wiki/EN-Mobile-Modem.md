# Cellular modem (LTE) – internet via SIM card

**Settings → [Network](EN-Network)** · *from 0.2.36, beta, not tested with any modem*

With an LTE modem and a SIM card the panel gets **internet without camp Wi-Fi** – for phone notifications, Tailscale,
time sync and updates. Panels only (P4, Waveshare S3), not the round 1.46" and the Freenove 2.8".

## Which modems?

| Choice | Examples |
|---|---|
| SIMCom A7670E / A7608 / SIM7600 (LTE) | A7670E (LTE Cat 1, Europe), LilyGO T-A7670, SIM7600E |
| Quectel EC25 / EG25 / BG95 / BG96 | EC25-E, EG25-G |
| SIMCom SIM7070 / SIM7080 / SIM7000 | LTE-M / NB-IoT (little data, low power) |
| Other modem | generic AT commands (3GPP) |

**5G:** 5G modules (e.g. Quectel RM500Q, SIMCom SIM8200) are almost always connected via **USB** to a computer. Over
the serial port only modules with a UART work – the UART then limits the speed to a few Mbit/s. For notifications,
remote access and values, LTE Cat 1 (A7670E) is more than enough.

## Wiring

| Modem | Panel |
|---|---|
| TXD | RX pin (free GPIO) |
| RXD | TX pin (free GPIO) |
| GND | GND |
| PWRKEY | power pin (optional) |
| RESET | reset pin (optional, active low) |
| RTS / CTS | optional, flow control (both or none) |
| VCC | **its own strong supply** (peaks up to 2 A) – not the panel's 3.3 V pin |

- **Levels:** most modem boards use 3.3 V on TX/RX (A7670E boards usually with a level shifter). Bare 1.8 V modules
  need a level shifter.
- **Power pin:** if the modem does not answer, the panel briefly "presses" PWRKEY (not before – on a running modem the
  same press would switch it off). LilyGO T-A7670: PWRKEY via transistor = "High".
- Connect the antenna(s), insert a SIM card with a data plan.

## Setup

1. Editor → **Settings → Network → Cellular modem (LTE, beta)**: switch it on.
2. Choose the modem, enter the provider's **APN** (e.g. `internet`), and the SIM PIN if needed.
3. Enter port, pins and baud rate (usually 115200), **Save**.
4. "Status" shows the steps: modem → network search → data connection → **Online**, plus network and signal.

**Internet via:** *modem only without camp Wi-Fi (fallback)* – the panel uses Wi-Fi while connected, otherwise the
modem. *Always the modem* – everything goes via cellular.

**Data volume:** Tailscale, MQTT to a server on the internet, phone notifications and updates then use cellular data.
Values on the panel itself (Bluetooth, wired, panel Wi-Fi) need no data volume.

Diagnostics: serial command `modem`. Technical details (German): [docs/protokolle/modem_ppp.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/modem_ppp.md).

---

← Back to [Network](EN-Network)
