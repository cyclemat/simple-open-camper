# Home Assistant

**Settings → [Network](EN-Network)**

## 🏠 Home Assistant

The panel does not need Home Assistant – but works well together with it. If you use HA, the panel can also serve
as a **control panel for Home Assistant**.

| Direction | What | Status |
|---|---|---|
| **Satellites → HA** | All satellites register themselves via MQTT discovery: tank probes, temperatures, relays (switchable), inputs, level, extra sensors and their Bluetooth sensors | ✅ working |
| **Zigbee2MQTT → HA** | as usual through Zigbee2MQTT itself | ✅ working |
| **Panel → HA** | Via the integration [simple-open-camper-HA-Integration](https://github.com/cyclemat/simple-open-camper-HA-Integration): selected panel values (lights, switches, batteries, Victron, gas, satellite tanks and temperatures …) as sensors, switches and lights in HA | *(beta)* – P4, round panel, Waveshare |
| **HA → Panel** | Via the same integration: selected HA entities (lights, switches, sensors …) appear on the panel like a satellite "Home Assistant" – as tiles, in rules, the app and the live view | *(beta)* – P4, round panel, Waveshare |

### 🔌 "Simple Open Camper" integration for Home Assistant *(beta)*

Home Assistant connects to the panel itself – **one** WebSocket connection, local or over Tailscale, no MQTT broker.
In the integration you choose **which panel values HA gets** and **which HA entities the panel shows**; each side only
gets what is selected.

1. **Panel:** browser editor → **Settings → Network → Home Assistant** → switch on "Allow Home Assistant to connect" and
   copy the **access code**. (From firmware 0.2.7 on the P4, round panel and Waveshare.)
2. **HA – install:** HACS → ⋮ → **Custom repositories** → `https://github.com/cyclemat/simple-open-camper-HA-Integration`,
   type **Integration** → download → restart HA. (Without HACS: copy `custom_components/simple_open_camper` to
   `config/custom_components/`.)
3. **HA – set up:** Settings → Devices & services → **Add integration → Simple Open Camper** → enter the panel's address
   (LAN IP, Tailscale IP or tailnet name) and the access code.
4. **HA – choose:** on the integration **Configure** →
   step 1 "Take over from the panel": tick panel values (show up in HA, grouped like on the panel) →
   step 2 "Provide to the panel": pick HA entities (show up in the panel's device list, one group per area).

If the panel is not on the same network as HA (e.g. in the camper on the road), put both into your tailnet: on the panel
[Tailscale](EN-Tailscale), in HA the Tailscale add-on – then use the
panel's 100.x address.

### 🔁 No data loop

To make sure no value runs in circles (panel → HA → panel → HA …), fixed rules apply:

- The panel reports to HA **only what is attached directly to the panel** (Bluetooth, H2 radio module, heating bus,
  rules).
- What the panel **already receives via MQTT** is **not** passed on: Zigbee2MQTT devices, Cerbo GX, satellites and
  extra displays (they register themselves or have their own HA integrations).
- Values the panel fetches **from Home Assistant** never go back to HA.
- The panel never reads topics below `homeassistant/` as input.
- The HA selection in the editor hides devices that come from the panel itself or its satellites – the panel already
  has them directly.

---

← Back to [Network](EN-Network)
