# Sensors

### 📡 BTHome *(beta, untested)*

- Open standard for many cheap wireless sensors: **Shelly BLU** (door/window, motion, button, H&T), **Xiaomi
  thermometers with pvvx firmware** and many more. The panel only listens, no pairing.
- Set up like a battery: **Batteries (BMS) → Search**, the device shows up as "BTHome".
- Tile: temperature and humidity, or the state for door/motion sensors ("door open", "motion", "wet!" …). Button
  events ("button: short/double/long") show in the state.
- **Encrypted** (e.g. Shelly BLU with key): enter the key (32 characters, from the Shelly app) in the **PIN / password**
  field.

### 🌡️ Ruuvi and SwitchBot *(beta, untested)*

- **Ruuvi Tag / Ruuvi Air** and **SwitchBot Meter, Meter Plus, Outdoor Meter** broadcast their values openly over
  Bluetooth. No pairing, no password, the manufacturer's app may stay open, no SwitchBot hub needed.
- Set up like a battery: **Batteries (BMS) → Search** – the sensor shows up as "Ruuvi" or "SwitchBot Meter".
- Tile: temperature large, humidity below (Ruuvi Air: CO₂). Details show pressure, particulate matter and battery.
