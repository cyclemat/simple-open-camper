# Features

## ✨ Features

**Operation**
- 💡 **Tiles** show the real light colour (colour, white tone, brightness bar). Tap to toggle, long-press for
  brightness, colour temperature, saturation and colour wheel – only where the device supports it.
- 🗂️ **Multiple pages** (swipe or tabs), each with an optional background image (e.g. floor plan).
- ✏️ **Web editor** at `http://<panel>/`: drag & drop devices, sizes, icons (home as well as boat and technology), pages, backgrounds, names, settings,
  firmware update over Wi-Fi. Without a panel connection it starts with demo data.
- 🔒 **Access password** for the editor and web interface – you set your own on first opening.
- ⌨️ **Settings on the panel** with an on-screen keyboard (QWERTZ, ä ö ü ß).
- 🌍 **UI in German, English, Spanish or French** – ready-made for every panel in the online flasher (choose the language at the device), more languages are easy to add.
- 🌙 **Screen saver**: dim, black (easiest on the LCD), dark clock or bouncing logo (your own PNG possible).
- 💾 **Backup to SD card**: layout, names, all settings, sensors, logo and backgrounds.
- 🕐 **Set the clock by hand** when there is no internet; otherwise via internet or browser.
- 🔋 **Battery indicator** in the top bar (level, estimated: on battery / charging / USB full).

**Devices**
- 🐝 **Zigbee2MQTT** – lights and switches, large networks too
- 🔌 **Shelly** (Gen1 and Gen2+) on the same broker
- 🧩 **ESPHome, Tasmota & co.** *(beta)* – devices with MQTT discovery show up by themselves, like satellites (sensors, switches, lights)
- 🌈 **WLED** on the same broker – on/off, brightness, colour
- ⛽ **Truma LevelControl** over Bluetooth – up to two gas bottles
- 🛢️ **Mopeka** over Bluetooth – up to four gas and tank sensors
- ⚖️ **Senso4s** *(tested by a user)* – Basic/Plus gas cylinder scale over Bluetooth, level in % and kg
- ⛽ **Gasolina** and **SkyRC PTS01 / Berger Smart Level Gas** *(beta, untested, from 0.2.31)* – ultrasonic gas
  sensors over Bluetooth, set up like Mopeka
- 📐 **SkyRC spirit level** and **Berger/HY leveling sensor**, **Berger/HY axle-load scale**, **SkyRC battery monitor**
  *(beta, untested, from 0.2.31)* – under [More Bluetooth devices](EN-Sensor-More-Bluetooth); spirit level and
  leveling sensor also as sensor for the [spirit level](EN-Spirit-Level)
- ☀️ **Victron** over Bluetooth ("Instant Readout") – solar chargers, battery monitors, DC-DC chargers
- ⚡ **Votronic** *(beta)* – battery computer/Smart Shunt, solar chargers, chargers and DC-DC chargers via Bluetooth (S-BC) or cable (Display Link)
- 🔌 **RS485 and Modbus** *(beta)* – devices by cable instead of radio: your own satellites (relays, dimmers, sensors) are found automatically, plus Modbus relay boards from Waveshare (P4 and round panel)
- 🔋 **Victron Cerbo GX** (Venus OS) over MQTT – solar, grid/shore power, charger, battery (SOC) and DC system
- 🔥 **Truma heating** (Combi/VarioHeat) – via **CP Plus** (LIN bus), **iNet X** (Bluetooth) or the classic
  **iNet Box** (Bluetooth, *beta*)
- ♨️ **Alde hydronic heating** (Compact 3020, 3030, 3030 Plus) via LIN bus
- 🔋 **Batteries with Bluetooth BMS** – Super B, Power Quarry/Shentec, Daly/Bulltron, JBD/Xiaoxiang, CS-BATTERIES *(beta)*,
  JK-BMS, LiTime/Redodo/PowerQueen, Renogy, Eco-Worthy, ANT, Vatrer, Berger *(beta, from 0.2.31)*: state of charge, voltage, current, temperature,
  cells – read-only; pairing PIN or password from the manufacturer's app supported; plus **Liontron with EKOcast**
  *(beta)* and **batteries on the CAN bus** (Pylontech/SMA/Victron protocol, *beta*) and **on the RS485 cable** (JBD, Daly, JK, *beta*)
- ⚡ **Power stations** over Bluetooth – Bluetti, Allpowers, Anker SOLIX, EcoFlow, BrightEMS (Fossibot, AFERIY, Sydpower): charge level, power, switch AC/DC output
- 💧 **SuperSense tank module** *(beta)* – up to four tank sensors over Bluetooth
- 💧 **Simarine STRx** *(STR1 tested, STR2/STR3 beta)* – tank sensors STR1/STR2/STR3 via Bluetooth broadcast, open or encrypted
- 📐 **Spirit level** *(tested with MPU-6050, Ruuvi beta)* – caravan (side and jockey wheel in cm) or motorhome (ramp height per wheel), sensor:
  satellite with MPU-6050 or Ruuvi Tag; zero point and orientation in the editor only, with a wizard
- 🔊 **Sound & music** *(beta, P4 only)* – warning and alert tones and announcements via rules through the speaker
  connector; MP3 music from the SD card comes on top as a **gimmick**
- 🌡️ **Climate sensors** *(beta)* – **Ruuvi** Tag/Air and **SwitchBot** Meter/Meter Plus/Outdoor Meter: temperature,
  humidity, pressure, CO₂ and particulate matter on the Ruuvi Air; the panel only listens, no pairing
- 🔥 **Diesel heater** *(beta)* – Vevor/Hcalory, HeaterCC/AirHeater: show and control (on/off, level, temperature)
- 🧊 **Fridge** *(beta)* – Alpicool, IceCube/Plug-in Festivals, Bodega and more: show and control (on/off, target per zone)
- 📡 **BTHome** *(beta)* – Shelly BLU (door, motion, button, H&T), Xiaomi with pvvx firmware and more, also encrypted
- 🐝 **Zigbee direct** *(beta, P4 and round panel)* – with the ESP32-H2 radio module, no Zigbee2MQTT needed: pair devices, lights,
  sockets (with power and energy), switches and sensors as tiles; on the P4 the module can be **switched to Bluetooth
  radio** (same firmware)
- 📲 **App "S.O.C. Live"** *(beta, Android)* – the panel on your phone, Tailscale built in: tiles like on the panel, tap switches or shows all values
- 📱 **Live view** – operate the panel in the browser or on the phone (`/live`), password protected
- 🔐 **Tailscale** *(beta, P4 and round panel)* – editor and web interface from anywhere, no open port and no cloud:
  log the panel into your own tailnet via a link
- 🧩 **Rules** *(beta, P4 and round panel)* – automations with graphical blocks (Blockly) in the editor, e.g. motion light,
  light by button, dimming by button
- 🔘 **Virtual switches** *(beta)* – switches without a device (e.g. "night mode") for tiles, rules and Home Assistant

**Three network modes**

| Mode | Description |
|---|---|
| Network | Panel and hub on your home Wi-Fi |
| Router | Panel opens its own Wi-Fi with DHCP; the SMHUB Nano joins it, the panel finds the broker automatically |
| Combined | Own Wi-Fi for the hub **and** home Wi-Fi, with internet forwarding (NAT) |
