# 🚐 Lippert OneControl (Wi-Fi gateway)

**Settings → Vehicle** (editor: Vehicle tab) · Status: *beta, not tested on any gateway* · Link: Wi-Fi (TCP) ·
since 0.2.28

Many (mostly North American) RVs use the **Lippert / LCI OneControl** system. If it has a **Wi-Fi gateway**, the
panel reads lights, water pump, water heater and tanks and can switch lights, pump and water heater. The values appear
in the device list like the ports of a satellite called "OneControl".

## What works

| Value in the device list ("OneControl") | Tile |
|---|---|
| Lights (kitchen, living room, bedroom, porch, outdoor, awning light …) | on/off switch |
| Water pump, water heater gas / electric, tank heater | on/off switch |
| Fresh, grey, black water, LP tank | tank in % |
| Awning, landing gear, slide-out, generator, vent cover | on/off display only – **deliberately not switched** |

Not included: dimming, RGB lights, air conditioning, generator start.

## Connection

No wires. The panel must reach the gateway on the network:

- **Usual:** the OneControl gateway runs its own Wi-Fi. Connect the panel to it in **Settings → Wi-Fi**; the gateway
  is then at **192.168.1.1**, port **6969**.
- If the gateway is on your own RV Wi-Fi, enter its address (router list).

```
[OneControl gateway] ──Wi-Fi── [Panel]
   192.168.1.1:6969
```

## Setup

1. Connect the panel to the gateway's Wi-Fi (or the gateway to your Wi-Fi).
2. Editor → **Vehicle** → turn on **Connect OneControl gateway via Wi-Fi**.
3. Check address and port (default 192.168.1.1 : 6969) → **Save**.
4. After a few seconds: status "Connected", device count > 0. Values in the device list under **"OneControl"**.

## Good to know

- The panel listens for 3 s every 10 s; each switch command opens its own connection with login (seed/key).
- Bus numbers change after a gateway restart – the panel maps by the fixed function number. Unknown functions are
  called "Relay NN" or "Tank NN".
- Only the Wi-Fi gateways are supported. The Bluetooth variant (Compass console, Unity) is not included yet.
- Protocol knowledge from [manos/HomeAssistant-Lippert-OneControl-Integration](https://github.com/manos/HomeAssistant-Lippert-OneControl-Integration)
  (MIT), own implementation:
  [docs/protokolle/lippert_onecontrol.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/lippert_onecontrol.md).

---

← Back to [Vehicle](EN-Vehicle)
