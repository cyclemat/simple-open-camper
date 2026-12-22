# 🔋 Victron Cerbo GX

**Settings → [Victron](EN-Victron)** · Connection: network (MQTT, port 1883)

- On the GX enable **Settings → Services → MQTT** (plain, port 1883).
- Enter the GX IP address on the panel under **Einstellungen → Victron** or in the editor. The panel detects the
  portal ID itself; a password is only needed if one is set on the GX for the local network.
- The panel connects directly to the GX (its own MQTT connection, independent of the Zigbee2MQTT broker),
  subscribes only to the values it needs and keeps the GX publishing with a keepalive.
- Five tiles: **Solar** (PV power, charge state, yield today), **Grid** (power, voltage, current limit),
  **Charger** (Multi/Quattro or mains charger: state, switch, power), **Battery** (SOC, voltage, power,
  time to go) and **DC system** (load power).
- **Operate MultiPlus/Quattro and chargers:** in the detail window (long-press the tile) input current limit and
  switch (on, off, charger only, inverter only) – only if the GX allows it.
- **DC-DC chargers on the GX** (Orion XS, Orion Smart) and **alternator regulators** (e.g. Wakespeed): one tile per
  device with state, input and output (name from the GX). Via Bluetooth without a GX, Orion XS/Smart work anyway.
- **Inputs and outputs of the GX** – only what is set up there: **relays** (switchable if their function on the GX is
  set to "Manual"), **tanks** (level, content in litres), **temperature sensors** (also humidity, e.g. Ruuvi) and
  **digital inputs** (door, bilge, alarm, generator). They appear in the editor like the ports of a satellite named
  **"GX"** and can be dragged onto the panel.
- **The other way round:** show the panel's tanks, temperatures, batteries, switches, heaters, sensors and GPS position
  on the GX (and optionally control them from the GX) – [Send to Victron GX](EN-Victron-Send-to-GX) *(beta)*.

---

← Back to [Victron](EN-Victron)
