# 🔋 Super B

**Settings → [Batteries (BMS)](EN-Batteries)** · Status: *beta, not tested on any battery* · Connection: Bluetooth, connection with pairing

## Detection

- Name with "Epsilon", "Super B" or "SuperB" or the Super B service; newer **Epsilon V2** by manufacturer ID `0x50BE`.

## Setup

- Enter the battery's **pairing PIN** in the "PIN / password" field (manufacturer's app: "Be in Charge"). The panel tells you when it is missing.

## Values shown

- Charge level, health, voltage, current, remaining time; V2 also cycles.

## Protocol

*Technical details for developers and the curious – the panel is an own implementation; sources below.*

- **Epsilon (older):** service `74b9c2d1-…`, status packet via notify `6edadbe4-…`: [1] state bits, [2] SoC, [3] SoH, [4…7] remaining s, [8…11] current A (float), [12…15] voltage V (float), big endian. Unlocked via the text console `93618162-…`.
- **Epsilon V2:** service `cf9ccdf7-…`, request `21 54 00` → 24-byte frame via notify: type 0 = SoC, cycles, SoH, remaining time; type 2 = mA, mV. Polled every 10 s.

## Sources

- Ältere Akkus: eigene Analyse der App „Be in Charge“ 2.1.1 / own analysis of the app
- Epsilon V2: [patman15/aiobmsble](https://github.com/patman15/aiobmsble) (Apache-2.0)
- [Sources and licences](EN-Sources-and-Licences)

---

← Back to [Batteries (BMS)](EN-Batteries)
