# ⛽ SkyRC PTS01 (Berger Smart Level Gas)

**Settings → Gas/Heating → [Gas and tanks](EN-Gas-and-Tanks)** · Status: *beta, untested* · since 0.2.31 · Connection: Bluetooth, listen only

**Manufacturer:** SkyRC, sold under the Fritz Berger brand

- Ultrasonic gas cylinder sensor by **SkyRC**, sold by Berger as "Smart Level Gas" ("Berger Smart Level" app).
  Bluetooth name **"PTS01"**. It broadcasts its readings openly – no connection, the app keeps working.
- Set up like a Mopeka sensor: enable the **Gas and tank sensors** Bluetooth protocol, then **Gas/heating → Gas and tank sensors → Search** (search time 3, 10 or 30 minutes) – the sensor shows up as
  "SkyRC PTS01". Add it and choose the **cylinder size**.
- Shown: level, fill height in mm, content in kg, temperature and battery.
- The panel corrects the speed of sound for temperature and assumes **pure propane** (like the app at 100 % propane).

## Good to know

- Not yet checked on a real sensor: where exactly the values sit in the radio packet is derived from the app. If no
  sensible value appears after adding it, please report it on [Discord](https://discord.gg/wvPvU5Mc6G) – a capture
  (e.g. nRF Connect) settles it quickly.
- Cylinder presets and "custom values" as with [Mopeka](EN-Gas-Mopeka).
- **No values or odd values?** It may already work – or it needs a debug log:
  [turn on the debug log](EN-Troubleshooting) (Editor → Settings → Info), add the sensor, wait a few minutes,
  download the log and send it on [Discord](https://discord.gg/wvPvU5Mc6G). The panel then records the raw data of the
  device, so the conversion can be checked.
- Protocol: [docs/protokolle/berger_skyrc_gasolina.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/berger_skyrc_gasolina.md)
  (protocol knowledge from the vendor app, own implementation).

---

← Back to [Gas and tanks](EN-Gas-and-Tanks)
