# Batteries, Victron and Votronic

### 🔋 Batteries and power stations

- On the panel **Settings → Batteries (BMS)** or **Power Stations** → "Search", in the editor the **Batteries** tab.
- **Close the manufacturer's app first** – most batteries only talk to one device at a time.
- If the battery asks for a **pairing PIN** (e.g. Super B) or has a **password** in its app (e.g. CS-BATTERIES), enter
  it in the "PIN / password" field. The panel shows when the battery asks for it.
- **CS-BATTERIES** *(beta, untested)*: JBD BMS with login – the panel handles the app login itself, only a password
  you set yourself has to be entered.
- **Cell voltages:** many batteries now show every single cell – JBD/Xiaoxiang, CS-BATTERIES, JK-BMS, Daly/Bulltron,
  ANT, Eco-Worthy, Renogy, Vatrer and Power Quarry/Shentec. **Long-press the battery tile**: window with all values the
  battery reports (voltage, current, power, remaining time, temperature, cycles, health, capacity, alarms) and all
  cells as boxes – highest outlined orange, lowest blue, plus the difference (Δ).
- **Liontron with EKOcast** *(beta, untested)*: the panel only listens to what the battery broadcasts via Bluetooth –
  no connection, no password, the Liontron app may stay open. Charge level, voltage, current, power, remaining time,
  capacity, cycles and cell voltages; no temperature (the battery only broadcasts a fixed value). Older Liontron
  batteries with JBD BMS run as "JBD".
- **Battery on the CAN bus** *(beta, untested)*: batteries that talk to the inverter via CAN (Pylontech/SMA/Victron
  protocol, 500 kbit/s) show up in the search as "Akku am CAN-Bus" – charge level, health, voltage, current, power,
  temperature, charge and discharge limits, permissions and alarms. By default the panel only listens and sends
  nothing: another device on the bus (inverter, Cerbo GX) has to acknowledge the messages. If only the battery and the
  panel are on the bus, switch on **"Panel replies like an inverter"** *(beta)*: the panel then acknowledges the
  messages and sends an inverter's keep-alive message every second – many batteries only send once they get it. CAN port and pins per board:
  [Board info](EN-Board-Info); set up in the web interface under **RS485 / CAN**. On the Waveshare 7"/7B, CAN takes over the "USB" port (flashing via "UART" still works) – there the search does not
  switch CAN on by itself.
- **Battery on the RS485 cable** *(beta, untested)*: batteries with a **JBD, Daly or JK BMS** by cable instead of
  Bluetooth – set an RS485 port to the mode "Battery (BMS)", then the battery shows up in the search as "… an RS485".
  Details: [RS485](EN-RS485).
- PIN/password and removing are only in the settings, not in the tile window.
- Read-only – nothing is switched or changed on the battery. Power stations: AC/DC output can be switched.
- **BrightEMS** *(beta, untested)*: all power stations that work with the **BrightEMS** app – Fossibot F2400/F3600
  (Pro), AFERIY P210/P310, Sydpower N052/N066, ABOK. Detected by name ("FOSSIBOT…", "SYDPOWER…", "AFERIY…",
  "POWER-…") or the Bluetooth service A002; if not detected, pick **BrightEMS** by hand in the editor (Batteries tab →
  Search) under "Other Bluetooth devices nearby". Charge level, power in/out, remaining time, switch AC and DC output.

### ☀️ Victron

- Enable **Instant Readout** in VictronConnect (**Settings → Product info → Instant Readout**).
- Paste each device's key from **Show details** into the editor or type it on the panel.
- Read-only – Instant Readout cannot switch anything. Exception *(beta)*: **Orion XS / Orion Smart** can be **switched
  on and off** and their **charging current (max.)** set in the tile window – the panel briefly connects via Bluetooth
  for this (PIN from VictronConnect, default 000000, "PIN" button). On/off also works via the Cerbo GX.
- **Key and PIN are two different things:**
  - **Key** (Instant Readout, 32 characters): only for **reading** values from the broadcast packets, no connection.
    Needed for every Victron device.
  - **PIN** (6 digits, Bluetooth pairing): only for **switching** the Orion, because Victron accepts commands only over
    a real connection. Default `000000` – the panel uses it automatically. Only enter it if you set your own PIN in
    VictronConnect (**Product info → Bluetooth → PIN**). Disconnect VictronConnect meanwhile; the Orion talks to one
    device only.

### 🔋 Victron Cerbo GX

- On the GX enable **Settings → Services → MQTT** (plain, port 1883).
- Enter the GX IP address on the panel under **Einstellungen → Victron** or in the editor. The panel detects the
  portal ID itself; a password is only needed if one is set on the GX for the local network.
- The panel connects directly to the GX (its own MQTT connection, independent of the Zigbee2MQTT broker),
  subscribes only to the values it needs and keeps the GX publishing with a keepalive.
- Five tiles: **Solar** (PV power, charge state, yield today), **Grid** (power, voltage, current limit),
  **Charger** (Multi/Quattro or mains charger: state, switch, power), **Battery** (SOC, voltage, power,
  time to go) and **DC system** (load power).
- Read-only – switching (e.g. inverter mode) is not built in yet.

### ⚡ Votronic (S-BC via Bluetooth or Display Link via cable) *(beta, untested)*

- **Battery computer and Smart Shunt** (state of charge, voltage, current, remaining and nominal capacity, starter
  battery), **solar chargers SR/MPP** (PV power, voltage, current, charging phase, temperature), **chargers VBCS/VAC**
  and **DC-DC chargers VCC** (voltages, charging current, load, charging phase) – read-only.
- **Two ways**, each switchable and **off by default** – under **Einstellungen → Votronic** (panel and editor):
  - **Bluetooth Connector S-BC:** switch on, tap the S-BC that was found (or enter its address by hand). First pairing:
    **briefly press the button** on the S-BC; the panel pairs with the PIN (default **173928**) – both LEDs lit means it
    worked. Delivers battery computer and solar charger. Disconnect the Votronic app first.
  - **Display Link via cable:** a device's display socket (RJ11, 6-pin) to a free serial port: **pin 1 TXD → RX pin**,
    **pin 6 GND → GND**, leave pin 3 open, don't use pin 2 (VBAT+) as supply. 1000 baud, receive only. Measure the level
    first – above 3.3 V put a voltage divider in front.
- Tiles like Victron: **Votronic battery** (battery monitor), **Votronic solar**, **Votronic charger**, **Votronic DC-DC
  charger** – on the panel **"Kacheln anlegen"** creates them all at once. Serial command `votronic`.
- Protocol: [`docs/protokolle/votronic.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/votronic.md) (German).
