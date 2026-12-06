# 🔌 Shelly via Bluetooth

**Settings → Shelly (BT)** on the panel and in the editor · Status: *beta, untested*

- For **Shelly Gen2, Gen3 and Gen4** (Plus, Pro, Mini …) – no Wi-Fi connection and no MQTT broker needed. P4, round
  panel (EC-S3-1.46) and Waveshare 7B. Gen1 has no Bluetooth: keep using Shelly over MQTT for those.
- Enable Bluetooth on the Shelly (Shelly app → Settings → Bluetooth).
- Panel: enable **Settings → Shelly (BT)**, “Search Shellys”, add the one found (name, password only if set on the
  Shelly). The editor has the same page under Settings.
- The panel connects briefly: state every 30 s, switching immediately (1–2 s). Switches, lights/dimmers, power and
  energy appear as tiles like the MQTT Shellys and also work in rules and on remote displays.

Shellys over Wi-Fi and MQTT (Gen1 too): [MQTT](EN-MQTT).

---

← Back to the [start page](EN-Home)
