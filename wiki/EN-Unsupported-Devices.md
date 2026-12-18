# 🚫 Unsupported devices (and why)

As of 0.2.28. These devices were checked but cannot be integrated (yet). Simple Open Camper works **local only**
(no cloud) and only takes over foreign code with a suitable licence – that is why some devices are missing here even
though apps or cloud access exist for them.

| Device | Why not | What works instead |
|---|---|---|
| **Carbest VanVent** (roof fan) | No Bluetooth/Wi-Fi; the only source shows solder pads of a serial line without data and has no licence. | Roof fans with an IR remote via the [IR satellite](EN-Satellite-IR) (learn buttons). |
| **Berger Plus Fan** (roof fan) | Radio remote on 2.4 GHz (GFSK); the radio protocol is currently being investigated. Chip/module: [on Amazon](https://link.amazon/B0dsEN4Sl). | Still open – if you have a complete fan and can capture: please get in touch ([Contributing](EN-Contributing)). |
| **Renogy ONE** (display/gateway) | Data only via the Renogy cloud (login with password). | Renogy charge controllers and batteries **directly** via Bluetooth – see [Renogy](EN-Battery-Renogy). |
| **Mastervolt MasterBus** | The frame structure is known, but not which field holds voltage, current etc. of each device. That needs a capture on a real bus. | If you have a MasterBus and can capture: please get in touch ([Contributing](EN-Contributing)). |
| **EcoFlow Wave 2 / Wave 3** (air conditioner) | Wave 3 only via the EcoFlow cloud; for the Wave 2 there is only a replica of the internal battery bus, no remote control. | EcoFlow power stations via Bluetooth – see [EcoFlow](EN-PS-EcoFlow). |
| **Schaudt EBL** (power unit) | Has no data bus – the displays are wired directly. | Measure voltages and tanks with a [satellite](EN-Satellites) (analog inputs, tank probes). |
| **Redarc** (charger/manager) | No usable protocol description found. | – |

If you own one of these devices and can contribute captures, that helps a lot – see [Contributing](EN-Contributing).

---

← Back to the [home page](EN-Home)
