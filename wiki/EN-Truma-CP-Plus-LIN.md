# Truma CP Plus on the LIN bus

**Settings → Gas/Heating → [Heating](EN-Heating)**

### 🔥 Truma CP Plus on the LIN bus

*(beta – tested on a real CP Plus: registration and control work, commands take a moment. Feedback welcome in
[issue #5](https://github.com/cyclemat/simple-open-camper/issues/5))*

> **Only one "iNet Box" on the LIN bus:** if a real iNet Box is also connected to the same bus, both answer the same
> requests and interfere (the panel then shows "Waiting for registration …" now and then). Better connect a real box
> to the panel over [Bluetooth](EN-Truma-iNet-Box).

The panel is wired to the LIN bus of the Truma heater and registers with the **CP Plus as an "iNet Box"**. It then shows
room and water temperature, operating state and faults, and switches heating, hot water and energy source
(gas/mix/electric) – without the Truma app and without a cloud. The CP Plus stays master and fully usable.

> **Based on and thanks to:** others decoded the Truma LIN protocol – without these projects this would not exist.
> Original: **[danielfett/inetbox.py](https://github.com/danielfett/inetbox.py)** (Raspberry Pi/Python) and
> **[Fabian-Schmidt/esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox)** (ESP32/ESPHome),
> both building on **[muccc/WomoLIN](https://github.com/muccc/WomoLIN)**. Simple Open Camper only uses the protocol
> knowledge; the code is an own implementation (the originals are GPL-3.0). If you only want Home Assistant, the
> ESPHome project is the way to go.

> ⚠️ **Important:** the LIN heater is switched on and set up **only in the web interface** (browser on phone or PC →
> panel address), **not on the display**. The settings on the display only show the heater status.

**What you need**
- Panel firmware **0.2.23** or later – CP Plus is included in **all** panel firmwares (off by default), no own build
  needed. Update via the web interface or the [online flasher](https://cyclemat.github.io/simple-open-camper/flasher/);
  settings are kept.
- A **LIN transceiver**, e.g. a ready-made TJA1020/TJA1021 module ([on Amazon](https://link.amazon/B0iOdFabL); MCP2025 works similarly). **Never** connect the LIN
  bus directly to the ESP32 – it carries 12 V.
- An RJ12 cable (6P6C) or an RJ12 splitter for the Truma bus.

![Wiring CP Plus on the LIN bus](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_cpplus.svg)

**1. Connect the transceiver**

| Transceiver | Connect to |
|---|---|
| VBAT / VS | **+12 V** vehicle supply (fused) |
| GND | vehicle ground **and** panel GND |
| LIN | LIN wire to the Combi (step 2) |
| RXD | panel **RX pin** (open drain: 4.7 kΩ pull-up to 3.3 V, usually already on ready-made modules) |
| TXD | panel **TX pin** |
| SLP / NSLP (MCP2025: CS) | **3.3 V** – otherwise the transceiver sleeps. Or a GPIO entered as **Enable pin** |
| jumper "Master" / 1 kΩ | **leave open** – with the CP Plus, the CP Plus is the master (green TJA1021 module: **leave INH unconnected**) |

Which pins on the panel:

| Panel | Connector | RX | TX | Preset |
|---|---|---|---|---|
| CrowPanel P4 7" / 9" / 10.1" | **UART1 socket**: pin 1 RX, pin 2 TX, pin 3 3.3 V (fine for SLP), pin 4 GND | GPIO 48 | GPIO 47 | yes (UART2) |
| CrowPanel P4 5" | UART socket (DIP switch to "UART") | GPIO 48 | GPIO 47 | yes (UART2) |
| Waveshare 7B | UART header (switch to "UART") | GPIO 15 | GPIO 16 | yes (UART2) |
| Round panel 1.46" | I²C socket J36 (SDA/SCL) – measure the level first | GPIO 38 | GPIO 39 | yes (UART1) |
| other panels | free GPIOs | free choice | free choice | no |

**2. LIN wire to the heater**
- RJ12 socket on the **Combi**: **pin 3 = LIN**, **pin 5 = ground**. Or loop in with an RJ12 splitter between Combi and
  CP Plus – the CP Plus stays connected.

**RJ12 pinout on the Truma bus**

![RJ12 pinout](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/rj12_truma.svg)

| Pin | Signal | Connect to |
|---|---|---|
| 1, 2, 4, 6 | – | do not connect |
| **3** | **LIN** | **LIN** on the transceiver |
| **5** | **ground (GND)** | **GND** on the transceiver |

- **Counting:** plug with the **contacts facing you**, **latch away from you**, **cable pointing down** – then **pin 1 is
  on the left**. In the socket it is mirrored.
- **No 12 V on the socket** – the transceiver gets its 12 V from the vehicle supply (with a fuse).
- ⚠️ **Crossed cables:** many RJ12 phone cables are crossed (pin *n* → pin *7 − n*). At the other end LIN is then on
  **pin 4** and ground on **pin 2**. Use a straight (1:1) cable or measure at the device.
- **Measure before connecting:** pin 5 ↔ chassis = continuity; pin 3 ↔ pin 5 = roughly battery voltage at rest,
  fluctuating with data traffic.

**3. Switch on in the web interface** (not on the display – the setting does not exist there)
- Open the panel's web interface in a browser (the IP address is shown on the display under Settings → Info) → **Settings (gear) → Gas/Heating** → at the bottom **"Heating on the LIN bus"**.
- Choose **Heating: Truma CP Plus**.
- Check or enter **UART** (UART1, UART2 …), **RX pin**, **TX pin** and, if used, **Enable pin (SLP/EN)** (-1 = unused).
  Every change applies **at once** – no restart, no new firmware.
- **Heater on the CP Plus** *(from 0.2.29)*: which Combi is installed – Combi, Combi E, Combi D or Combi D E. Without
  an electric heating element the controls hide Mix and Electric; with diesel the button says "Diesel" instead of
  "Gas". Default "Not specified" = all energy types as before.

**4. Register at the CP Plus**
- Run **PR SET → Init** once on the CP Plus (menu via the rotary knob). The CP Plus searches for new devices and
  registers the panel as iNet Box. This takes up to a minute.

**5. Check – what the status means** (same page, line below "CP Plus"; the panel shows these texts in German)

| Status | Meaning | What to do |
|---|---|---|
| green "Interface running" (below the selection) | UART and pins are set up | – |
| red: "… already used by RS485 / Hobby / Votronic / Zigbee module" | UART or pins already in use | choose another UART/pins |
| red: "These pins do not exist or are used twice" | invalid pins | check the pins |
| "Keine Verbindung zum CP Plus (LIN)" | nothing arrives on the RX pin | **swap RX and TX** (in the web interface), check 12 V and ground at the transceiver, SLP at 3.3 V, RJ12 pins 3/5 |
| "Warte auf Anmeldung … PR SET > Init" | the bus works, the CP Plus does not know the panel yet | **PR SET → Init** on the CP Plus |
| "Warte auf Status …" | registered, first status coming | wait a moment |
| "OK" | connected | done |
| "Störung, Code …" | the heater reports a fault | tap **"What does this mean?"** ([Truma error texts](EN-Truma-Error-Texts)) or look up the code in the Truma manual |

**6. Use it**
- In the editor the heater appears as device **"Truma CP Plus"** – drag it onto the panel. Tapping opens room
  temperature (5–30 °C), mode (Eco/High/Boost), hot water (off/eco 40 °C/hot 60 °C/boost) and energy source (gas, mix,
  electric 900/1800 W).
- **Air conditioner (Aventa, Saphir) on the CP Plus** *(since 0.2.28, beta, not tested on an air conditioner)*: if the
  CP Plus reports an air conditioner, the editor additionally shows the device **"Klima"** (Truma Klima (CP Plus)) with
  its own tile (snowflake). Tapping: A/C on/off, mode **ventilate / cool / heat / auto**, target 16–31 °C (whole
  degrees), fan **low / medium / high / night / auto** (always auto in auto mode). The hot water stays as it is. No
  extra cable – same LIN wire. The air conditioner must be registered on the CP Plus (PR SET → Init).
  - *From 0.2.41:* choosing a fan level while the A/C is off switches on **ventilate**; fan "auto" switches on auto mode
    (like the Truma app).
  - **Aventa light** *(from 0.2.41, beta)*: dimmable tile "Aventa-Licht" (level 1–5 = 20–100 %), also in rules.
  - **CP Plus auto climate** *(from 0.2.41, beta)*: with **ACC = ON** in the CP Plus service menu, the CP Plus controls
    heating and A/C itself ("AUTO"). If the CP Plus reports it, the extra tile **"Truma auto climate (CP Plus)"**
    appears: on/off and target **18–25 °C**.
  - Heater and A/C both go through the CP Plus – the panel works **as an iNet Box**. So: **no real iNet Box at the
    same time** on the LIN bus (both would answer). With **Combi direct** (panel replaces the CP Plus) there is no A/C.
  - **Aventa without a CP Plus?** The language between CP Plus and Aventa is still missing. If you have an Aventa on a
    CP Plus, you can help decode it with the [LIN capture assistant](EN-Truma-LIN-Capture) *(from 0.2.41)*.
- **Timer** *(since 0.2.28, beta)*: in the web interface under **Gas/Heating → CP Plus** switch the CP Plus timer on
  and off: start, stop, room temperature (or off), level Eco/High/Boost and hot water. The CP Plus then heats every day
  in this period. Its clock must be right for that.
- **CP Plus C3** *(since 0.2.28, beta)*: registration now also works while the control panel is asleep. The C3 needs up
  to 20 seconds for it. The panel does not set the clock on a C3, because the C3 does not accept it.
- **Combi 6 (H5.00.00):** the one-off wrong value 31.1 °C / 50 °C after the bus wakes up is hidden; 0.0 °C for room
  and water counts as "no data yet".
- The panel sets the **clock** on the CP Plus 30 seconds after registration and once a day afterwards (button
  "Uhr ans CP Plus" in the settings).
- To switch off: **Heating: Off** – the panel releases the pins at once.

**Good to know**
- Only **one** heater runs on the LIN bus at a time (CP Plus **or** Alde). For Alde see [Alde](EN-Heater-Alde).

---

← Back to [Heating](EN-Heating)
