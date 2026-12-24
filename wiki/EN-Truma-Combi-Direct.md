# Truma Combi direct (beta)

**Settings → Gas/Heating → [Heating](EN-Heating)**

### 🔥 Truma Combi direct – without CP Plus *(beta, untested)*

*(Beta, not yet tested on a real Combi – feedback very welcome, e.g. as a
[GitHub issue](https://github.com/cyclemat/simple-open-camper/issues))*

Here the **panel replaces the CP Plus**: it is the "master" on the LIN bus itself and controls the Combi directly –
room heating, hot water, fan (eco/high) and energy type, plus room and water temperature, voltage, burner state and
faults. Meant for vehicles **without a CP Plus** or when the panel should be the only control panel. Two variants:
**Combi gas** and **Combi D (diesel)**. If you want to keep the CP Plus, use
[Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN) instead (there the panel registers as an iNet Box).

> **Basis and thanks:** master operation was worked out by **[olivluca/TruMinus](https://github.com/olivluca/TruMinus)**
> (proven on a Combi D; the gas variant is untested there too). Simple Open Camper only uses the protocol knowledge, the
> code is an own implementation (the original is GPL-3.0).

> ⚠️ **Important:** a LIN bus may only have **one** master. **The CP Plus must be unplugged.** If the panel hears another
> control panel on the bus before sending, it stays silent and reports it. Settings are – as with the CP Plus – made
> **only in the web interface**, not on the display.

**What you need**
- Panel firmware **0.2.24** or newer (in all panel firmwares with LIN, off by default).
- A **LIN transceiver** (TJA1020/TJA1021 module, [on Amazon](https://link.amazon/B0iOdFabL); MCP2025 similar) – **never** connect the LIN bus directly to the ESP32.
- An RJ12 cable (6P6C) to the Combi.

![Wiring Truma Combi direct](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/lin_combi_direkt.svg)

**1. Connect the transceiver as master**

| Transceiver | Connection |
|---|---|
| VBAT / VS | **+12 V** vehicle supply (fused) |
| GND | vehicle ground **and** panel GND |
| LIN | LIN line to the Combi (step 2) |
| RXD | panel **RX pin** (pull-up 4.7 kΩ to 3.3 V, usually already on ready-made modules) |
| TXD | panel **TX pin** |
| SLP / NSLP (MCP2025: CS) | **3.3 V** or a GPIO as **enable pin** |
| "Master" jumper / 1 kΩ | **close or fit** – here the panel is the master (see below: green TJA1021 module) |

**Green TJA1021 module** (terminals left **GND · LIN · INH · 12V**, right **GND · RX · SLP · TX**): it has no master
jumper – for master operation simply **connect the INH and LIN terminals with a wire**. The board already carries a 1 kΩ
resistor ("01B") and a diode for this. Check without power: measure the resistance between INH and LIN (both directions) –
a few hundred Ω up to about 1 kΩ in one direction = termination present. If both read "open", add **1 kΩ + a diode
(e.g. 1N4148, ring towards LIN) from 12V to LIN**. For CP Plus operation **leave INH unconnected**.

The pins are the same as for the CP Plus (table under [Truma CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN)),
e.g. CrowPanel P4: UART1 socket, RX GPIO 48, TX GPIO 47.

**2. LIN line to the Combi**
- RJ12 socket on the **Combi**: **pin 3 = LIN**, **pin 5 = ground**. **Unplug the CP Plus** (or don't connect it at all).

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

**3. Switch on in the web interface**
- Web interface → **Settings (gear) → Gas/Heating** → **"Heater on the LIN bus"**.
- Choose **Heater: Truma Combi direct (without CP Plus, beta)**, below it **Combi gas** or **Combi D (diesel)**.
- Check **UART**, **RX pin**, **TX pin** and the **enable pin** if used. Takes effect immediately, no restart.
- After switching on (and after every panel restart) the heater is **off** – it is only switched on by command.

**4. Check – what the status means** (line below "Combi direct")

| Status | Meaning | What to do |
|---|---|---|
| "Waiting for the Combi …" | the panel is sending, the Combi has not answered yet | wait a moment |
| "No response from the Combi (LIN)" | nothing comes back | **swap RX and TX**, check 12 V and ground at the transceiver, master jumper, RJ12 pins 3/5 |
| "A control panel is already sending on the LIN bus (CP Plus?) – please unplug it" | another master is on the bus | unplug the CP Plus – the panel only sends once the bus is free |
| "Fault on the LIN bus – is a CP Plus still connected?" | its own frames come back corrupted | CP Plus unplugged? Check the line |
| "OK" | connected | done |
| "Fault – reset it in the web interface" / "Fault, code …" | the Combi reports a fault | fix the cause ([Truma error texts](EN-Truma-Error-Texts)), then **"Reset fault"** |

**5. Operation**
- Same heater tile as with the CP Plus (device "Truma CP Plus" in the editor) – tapping opens:
  - **Heating** on/off, room temperature 5–30 °C, **eco/high**
  - **Ventilate** *(beta, untested)*: air circulation only, room heating off, **level 1–10** with the arrows (like
    "Vent" on the CP Plus)
  - **Boiler**: off, eco 40 °C, hot 60 °C, **boost** (up to 40 min or until the water is hot; room heating pauses until
    the water reaches 50 °C, then it continues with "hot")
  - **Energy**: gas, mix 900/1800 W, electric 900/1800 W (electric only on the Combi E)
- **"Reset fault"** (web interface or heater page, long press): Combi off, 10 s of silence on the bus – this resets the
  fault, afterwards it continues as set.
- Tip: set a page in the editor to **"Whole page: heater"** – it additionally shows burner state, frost protection,
  230 V and the Combi's state.

- **Decoking (Combi D only)** *(beta, untested)*: in the heater window (tap the tile) or in the web interface
  **"Decoke (45 min)"** – after confirming, the Combi D runs **45 minutes on diesel at level "high" with 30 °C** and
  then switches off. Against deposits in the burner after a lot of low-power operation. Cancel any time ("Cancel" or
  heater off). If the panel restarts meanwhile, it switches the heater off afterwards. On the Combi D E the energy is
  set to diesel only first. Open a window or roof vent if it gets too warm.

**Good to know**
- After switching off the panel keeps sending for 20 s (otherwise the Combi would start the boiler when shutting down).
- If the panel is missing (power off, restart), the Combi gets no more commands – like with an unplugged CP Plus.
- Only **one** heater runs on the LIN bus at a time (CP Plus, Combi direct **or** Alde).

---

← Back to [Heating](EN-Heating)
