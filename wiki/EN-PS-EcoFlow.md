# ⚡ EcoFlow

**Settings → [Power Stations](EN-Power-Stations)** · Status: *beta, not tested on any device* · Connection: Bluetooth, permanent connection with login

## Detection

- **Delta 2, River 2, River 3, Delta 3** – manufacturer data `0xB5B5` with serial number.

## Setup

- Required: the **EcoFlow user ID** (the account the power station is bound to in the EcoFlow app) – can be fetched in the editor by logging in. The password is not stored.

## Values shown

- Charge level, power in/out, remaining time; **AC and 12 V output switchable**.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Frame `5A 5A <type> 01 <length LE> <data> <CRC16>`; key exchange secp160r1, session key from MD5, AES-128-CBC.
- Login with MD5(user ID + serial number). Values: Delta 2/River 2 fixed structures, River 3/Delta 3 protobuf.

## Sources

- [rabits/ha-ef-ble](https://github.com/rabits/ha-ef-ble) (Apache-2.0, Schlüsseltabelle übernommen / key table included)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Power Stations](EN-Power-Stations)
