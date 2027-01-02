# 🔥 Truma iNet X

**Settings → Gas/Heating → [Heating](EN-Heating)** · Connection: Bluetooth

Enable the protocol in the settings, tap **"iNet X koppeln"** and then open **"Add device"** on the
control panel (3 minutes). The iNet X remembers at most four devices.

**Diesel heater on the iNet X:** by default the panel shows "Gas" as the energy source. For a diesel Combi, switch on
**"Diesel heater (shows “Diesel” instead of “Gas”)"** at the iNet X in the web interface under **Gas/Heating**. This only
changes the label, not the control. Decoking is not available on the iNet X.

**Alde on the iNet X** *(since 0.2.28, beta, not tested on an Alde)*: if an **Alde Compact 3020/3030** is connected to
the iNet X instead of a Truma Combi, the panel detects it by itself (device 0x0404) and shows the heating tile with the
Alde controls: heating on/off and target, hot water on/boost, **gas on/off** and **electric 1–3 kW** independently,
outside temperature. It only heats if at least one energy source is on. Protocol knowledge from
darenshaw/truma-inet-x-to-alde-3020.

**Truma Aventa (air conditioner, 2nd generation)** *(since 0.2.28, beta, not tested on an Aventa)*: the Aventa
comfort/eco 2nd generation speaks the same protocol – either through an **iNet X control panel** (together with the
Combi) or through its **own Bluetooth interface** (Aventa without iNet X). Pairing is the same: tap "iNet X koppeln" and
choose **"Add device"** on the Aventa or the iNet X. As soon as the Aventa reports values, the editor lists the device
**"Klima"** (Truma, iNet X) – its own tile next to the heater:
- **On/off**, **mode** auto / cool / heat (heat pump) / ventilate, **target 16–30 °C**
- **Fan** auto / low / mid / high / night (applies to the mode currently running)
- Inside temperature (measured at the Aventa), "running" while the compressor or fan works
- "Dehumidify" can only be chosen on the Aventa, the panel shows it.
- Without a Combi there is only the air-conditioning tile. With a Combi on the same iNet X either the heater or the air
  conditioner runs (one shared mode) – "air conditioning off" also switches the heater off.
- No wires needed – only radio range.
- **Ambient light** *(since 0.2.33, beta, not tested on an Aventa)*: when the Aventa reports its light, the dimmable
  lamp **"Aventa light"** appears – as a tile, in rules and in Home Assistant. The brightness steps are not verified yet.
- Since 0.2.33 the panel logs in more reliably: it fetches the device list from the iNet X and queries each device on
  its own instead of calling all of them at once.

Protocol knowledge from omc69/Truma-Aventa2-HomeAssistant-Integration (MIT).

## Electrical block and gas cylinders *(since 0.2.72, beta, not tested on any installation)*

If the iNet X control panel knows further devices, the panel shows their values as points under **"iNet X"** – for
tiles, rules and Home Assistant. Anything an installation does not report does not appear.

- **Electrical block** (e.g. Nordelettronica NE315, Schaudt EBL; according to Truma only with the iNet X Pro Panel):
  fresh and grey water, leisure and starter battery (voltage), state of charge and **leisure battery current**
  (+ = charging), **rated capacity** (with battery type AGM/gel/lead-acid/LiFePO4 in the name – the type mapping is
  only assumed), solar charging current, shore power, engine running (D+), **12 V supply**, **main switch**,
  **grey water heating** (display only; "on" means switched on, not necessarily heating; may be reported even without
  a heater).
- **Switches** water pump, interior light, exterior light – whether the control panel accepts switching is not yet
  verified.
- **Truma LevelControl** per gas cylinder: level, contents in kg, temperature, sensor battery (named as on the control
  panel).
- The factors for **currents** (1/1000 A) have not yet been confirmed on a vehicle with a real charging current.

> ⚠️ **Careful with the light switch:** check what else is on the light circuit. Switching the light off also switches
> off anything connected to it – such as a satellite or another ESP32. If that device carries the link to the iNet X,
> the light can no longer be switched back on remotely (only on the control panel or the vehicle's own switch). Power
> such devices from a supply that always stays on.

Protocol knowledge about the electrical block and gas cylinders from darenshaw/Truma-INET-X-HA (GPL-3.0, knowledge
only).

---

← Back to [Heating](EN-Heating)
