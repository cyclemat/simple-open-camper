# ⚡ Anker SOLIX

**Settings → [Power Stations](EN-Power-Stations)** · Status: *beta, not tested on any device* · Connection: Bluetooth, permanent connection

## Detection

- **C300, C800, C1000, C1000 Gen 2, F2600, F3800** – name "…SOLIX C1000…" or manufacturer data `0xFFFF` with product type.

## Setup

- Search, tap. On the first login the power station may ask you to **press a button on the device**.

## Values shown

- Charge level, power in/out, remaining time; **AC and DC output switchable**.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- Packets `FF 09 <length 2 LE> <pattern 3> <command 2> <payload> <XOR checksum>`; command bit 15 fragment, bit 14 encrypted.
- Login with P-256 key exchange, then AES (CBC or GCM depending on firmware – if one is rejected, the panel uses the other).

## Sources

- [flip-dots/SolixBLE](https://github.com/flip-dots/SolixBLE) (MIT)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Power Stations](EN-Power-Stations)
