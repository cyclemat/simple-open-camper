# 🛰️ Starlink

**Settings → Vehicle** (editor: Vehicle tab) · Status: *beta, not tested on any dish* · Link: Wi-Fi (local, no
cloud) · since 0.2.28

The panel queries the Starlink dish directly – no account, no internet – and shows the values like the ports of a
satellite called **"Starlink"**.

## What works

| Value in the device list ("Starlink") | Tile |
|---|---|
| Download, upload (Mbit/s), latency (ms) | value |
| Packet loss, obstructions (%) | value |
| Azimuth, elevation (°), uptime (h), GPS satellites, Ethernet (Mbit/s) | value |
| Starlink online (with reason on outage: obstructed, stowed, searching …) | on/off |
| Obstructed now, Starlink warning (motor, heat, mast, Ethernet …) | on/off |
| Starlink stowed | switch – **only if allowed** (stow / unstow) |

## Connection

No wires. The panel must reach the dish at **192.168.100.1** – easiest is to connect the panel to the Starlink router's
Wi-Fi in **Settings → Wi-Fi**.

```
[Starlink dish] ── cable ── [Starlink router] ──Wi-Fi── [Panel]
   192.168.100.1:9200
```

With your own router behind Starlink (bypass mode) the dish is often still reachable at 192.168.100.1.

## Setup

1. Editor → **Vehicle** → turn on **Query Starlink dish**.
2. Check the address (default 192.168.100.1) → **Save**.
3. Optional **Allow stow and unstow** – then the switch "Starlink stowed" appears (e.g. before driving off via a
   [rule](EN-Rules)).
4. Drag values from the device list under **"Starlink"** onto the panel.

## Good to know

- Queried every 10 s. Older dish firmware may not report orientation, GPS and Ethernet.
- Protocol: [docs/protokolle/starlink_grpc.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/starlink_grpc.md)
  (field numbers from ewilken/starlink-rs, MIT/Apache).

---

← Back to [Vehicle](EN-Vehicle)
