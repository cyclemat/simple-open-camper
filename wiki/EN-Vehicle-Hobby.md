# 🏕️ Hobby (HobbyConnect box or CI-BUS)

**Settings → [Vehicle](EN-Vehicle)** · Status: *beta, untested* · Connection: Bluetooth or cable

- For **Hobby** caravans and motorhomes: lights (switchable), leisure battery (voltage, current, state of charge,
  time left, temperature), fresh water, inside/outside temperature, shore power, heating, hot water, fridge,
  air conditioning, main switch – directly on the panel, no app and no cloud.
- **Two ways**, each switchable and **off by default** – under **Einstellungen → Fahrzeug** (Vehicle):
  - **HobbyConnect box via Bluetooth:** switch on, tap the box that was found. Disconnect the Hobby app on the phone
    first (the box only talks to one device).
  - **CI-BUS cable at the LSG** (replaces the box): RS232-to-TTL converter (e.g. MAX3232, **3.3 V**) on a free serial
    port; choose port (UART1, UART2 …) and RX/TX pin on the panel. 115200 baud; the panel fetches the value numbers
    from the LSG itself. Hobby's "Bluetooth module" cable set plus a plug for the serial side.
    Waveshare 7": UART header (GPIO 15/16). **Never connect RS232 (±12 V) directly to the ESP32!**
    Wiring: [below](#wiring-ci-bus).
- The values show up in the editor like the ports of a satellite **"Hobby"**; the leisure battery additionally as a
  **battery monitor tile**. On the panel **"Kacheln anlegen"** creates all tiles at once. The **main switch** only
  works over the cable – careful if the panel itself is behind the main switch.
- **Control heating, hot water and fridge** *(since 0.2.28, beta)*:
  - **Heating tile** like Truma/Alde: heating on/off, target temperature, hot water Eco (40 °C) / Hot (60 °C) / Boost
    (70 °C) for the **Truma**. If the vehicle has a heater on the CI-BUS instead (e.g. **Alde**), the tile controls
    heating, target, hot water on/boost, gas on/off and electric 1–3 kW. The tile appears by itself as soon as the box
    or LSG reports the heater; in the editor under the devices ("Heizung", vendor Hobby).
  - **Fridge:** the slider of the **"Kühlschrank"** tile sets level 1–5 (20 % per level). Plus four switches
    **"Kühlschrank Auto / Gas / 12 V / 230 V"** for the energy source (switching off = back to auto) and
    **"Kühlschrank Nachtmodus"** (night mode).
  - **Dimmers** (older box firmware with `LIGHT_DIM0…4`): stepless via the slider.
  - The Truma and fridge commands were verified on real hardware by another project; the CI-BUS heater (Alde) was not.
- `LIGHT_DUSCHE`/`LIGHT_WASCH` are swapped depending on the vehicle – just rename the tile. The serial command
  `hobby` lists all received values (unknown ones too) – please include it for other models.
- Protocol: [`docs/protokolle/hobby_ble_cibus.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/hobby_ble_cibus.md) (German).

## Wiring (CI-BUS)

![Wiring Hobby CI-BUS](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/hobby_cibus.svg)

![DB9 pinout on the RS232 converter](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/hobby_db9.svg)

**DB9 on the converter (standard RS232):** converter with a plug (male): LSG TX to pin 2, RX to pin 3, ground to
pin 5. Converter with a socket (female): LSG TX to pin 3, RX to pin 2, ground to pin 5. Nothing received: swap pins 2 and 3.

**Basic rules**

- The ESP32 pins only tolerate **3.3 V**. Never connect the bus directly: LIN (12 V) only through a
  **LIN transceiver** ([on Amazon](https://link.amazon/B0iOdFabL)), CI-BUS (RS232, ±12 V) only through an **RS232-to-TTL converter**.
- Connect **ground (GND)** of panel, converter and vehicle.
- The panel's **RX** goes to the converter's **output**, the panel's **TX** to its **input**. Nothing arrives?
  Swap RX and TX.
- Each device needs its **own serial port** (UART). UART0 is reserved for log/USB.

| Device | Bus and connector | Converter | Baud | Master | Setting |
|---|---|---|---|---|---|
| Hobby (CI-BUS) | RS232 at the LSG, Hobby wiring kit "Bluetooth-Modul" | RS232-to-TTL converter (MAX3232) | 115200 | LSG | on the panel: **Einstellungen → Fahrzeug** (Vehicle) |

**RS232-to-TTL converter for the Hobby CI-BUS** (e.g. MAX3232 module):

| Converter (TTL side) | Panel |
|---|---|
| VCC | **3.3 V** (not 5 V – otherwise 5 V reach the ESP32) |
| GND | GND |
| TXD (output) | RX pin |
| RXD (input) | TX pin |

The RS232 side (D-sub 9) goes to Hobby's "Bluetooth-Modul" wiring kit (TX, RX, ground of the LSG). The kit's pinout is
documented in [BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity](https://github.com/BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity).
Nothing arrives? Swap RX and TX on the RS232 side (null modem). Port and pins are chosen on the panel (no rebuild);
the status shows whether the LSG answers.

Free pins and sockets per panel: [Wired connections → pins per panel](EN-Wired-Connections).

---

← Back to [Vehicle](EN-Vehicle)
