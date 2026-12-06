# 🚐 RV-C (RV CAN bus)

**Settings → RS485 / CAN → CAN bus** · Status: *beta, not tested on any vehicle* · Link: CAN bus (250 kbit/s) ·
since 0.2.28

**RV-C** is the open CAN standard for RVs (mostly North America, e.g. Spyder, Firefly, many chargers and battery
monitors). The panel listens on the CAN bus and shows the values in the device list like the ports of a satellite
called "RV-C".

## What works

| Value in the device list ("RV-C") | Tile |
|---|---|
| Battery N voltage, current, state of charge, temperature | value |
| Fresh, grey, black water, LP tank (also second tanks) | tank in % |
| Room temperature N (thermostats) | temperature |
| Light N (dimmer) | switch with brightness – switching/dimming only if allowed |

Lights are called "Light 1, 2, …" (instance number) – rename them in the tile.

## Connection

RV-C is a normal CAN bus. Use the panel's CAN port (built in, e.g. Waveshare 4.3B) or a CAN transceiver
(e.g. **SN65HVD230**, 3.3 V):

```
RV-C bus             Transceiver SN65HVD230         Panel (ESP32)
CAN_H  ───────────── CANH                 3V3 ───── 3.3 V
CAN_L  ───────────── CANL                 GND ───── GND
GND    ───────────── GND                  CTX ───── TX pin (settings)
                                          CRX ───── RX pin (settings)
```

- There is usually a spare RV-C connector (often 4-pin: +12 V, GND, CAN_H, CAN_L) – **do not connect +12 V**.
- The bus is already terminated: do **not** add another 120 Ω resistor.

## Setup

1. Editor → **RS485 / CAN** → **Turn on CAN**, bitrate **250 kbit/s**, enter pins.
2. Turn on **Read RV-C values**. "Detected values" counts up.
3. Optional **Switch and dim lights via RV-C** – the panel then transmits on the bus (confirmation). Own address
   249 (0xF9) by default; pick another free one if there is a conflict.
4. Drag values from the device list under **"RV-C"** onto the panel.

## Good to know

- By default the panel only listens and cannot disturb the bus.
- Own implementation from the public RV-C specification:
  [docs/protokolle/rvc.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/rvc.md).

---

← Back to [CAN bus](EN-CAN-Bus) · [Vehicle](EN-Vehicle)
