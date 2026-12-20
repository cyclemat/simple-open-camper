# ⛽ Gasolina

**Settings → Gas/Heating → [Gas and tanks](EN-Gas-and-Tanks)** · Status: *beta, untested* · since 0.2.31 · Connection: Bluetooth, listen only

**Manufacturer:** Gasolina Germany GmbH (Lemgo, Germany)

- The **Gasolina** ultrasonic sensor (GSO-GCio4, "Gaso-1") sticks under the gas cylinder and broadcasts the fill
  height openly over Bluetooth. No pairing, no password – the Gasolina app keeps working.
- Set up like a Mopeka sensor: enable the **Gas and tank sensors** Bluetooth protocol, then **Gas/heating → Gas and tank sensors → Search** (search time 3, 10 or 30 minutes) – the sensor shows up as
  "Gasolina". Add it and choose the **cylinder size**; the panel then calculates percent and kg.
- Shown: level, fill height in mm, content in kg and the battery. The sensor does not report a temperature.
- If the sensor gets no echo, the status says "No echo – sensor mounted correctly?".

## Good to know

- The cylinder presets come from Mopeka (empty from 38 mm). If the reading does not fit, enter the fill height for an
  empty and a full cylinder in mm under **Bottle → Custom values**. The Gasolina app treats 100 % as 80 % of the
  cylinder height (11 kg cylinder: 46.3 cm → full at about 370 mm).
- **No values or odd values?** It may already work – or it needs a debug log:
  [turn on the debug log](EN-Troubleshooting) (Editor → Settings → Info), add the sensor, wait a few minutes,
  download the log and send it on [Discord](https://discord.gg/wvPvU5Mc6G). The panel then records the raw data of the
  device, so the conversion can be checked.
- Protocol: [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md)
  (protocol knowledge from the vendor app, own implementation).

---

← Back to [Gas and tanks](EN-Gas-and-Tanks)
