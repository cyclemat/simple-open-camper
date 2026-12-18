# 🌀 Berger Plus Fan (roof vent) – work in progress

The **Berger Plus Fan** roof vent is operated by a **2.4 GHz radio remote**
(FCC 2BNB6-PLUSFAN-RC). We are investigating the radio protocol so the fan can be
controlled from Simple Open Camper later. **Not finished yet** – if you own a fan,
you can help.

> Status: reverse engineering in progress. Sniffing works, replay is being tested.
> Chip/module: [on Amazon](https://link.amazon/B0dsEN4Sl).

## What is known so far
- 2.4 GHz **GFSK, 2 Mbit/s**, Nordic-compatible.
- Hops over **14 channels** (2409–2470 MHz), 64 ms each.
- Every packet starts after the sync word `18 02 27 B9`.
- The **button code** sits in a fixed byte (Power, In/Out, Auto, Plus, Minus, Light,
  Flap open, Flap close – all known).
- Each remote has its own **4-byte ID**.
- Open: whether the packets carry a **rolling code** that the fan checks. That decides
  whether a simple replay is enough.

All details, raw captures and tools:
[werkzeuge/berger-plusfan](https://github.com/cyclemat/simple-open-camper/tree/beta/werkzeuge/berger-plusfan)
(see `PROTOKOLL.md`).

## How to help
With a **nice!nano (nRF52840)** and the ready Windows kit (no install) you can capture
your own remote and run a replay test at your fan. Please contribute your captures –
see [Contributing](EN-Contributing). The kit is in the `kit/` folder above.

## Connecting to the panel (planned) · *(beta, not yet tested on real wiring)*
The panel itself has no suitable 2.4 GHz radio. The nice!nano therefore stays as a
small radio add-on at the panel and receives the same commands over a serial line
(UART):

| nice!nano | → | Panel |
|---|---|---|
| **P0.06 (TX)** | → | RX |
| **P0.08 (RX)** | ← | TX |
| **GND** | – | GND |

115200 baud, 8N1, 3.3 V. The convenient panel command (`fan <button>`) will follow once
the replay test shows the fan accepts a re-sent packet.

---

← Back to [Unsupported devices](EN-Unsupported-Devices) · [Home](EN-Home)
