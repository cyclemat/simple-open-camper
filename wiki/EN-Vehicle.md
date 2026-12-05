# Hymer and Hobby

### 🚐 Hymer Connect

- For Erwin Hymer Group vehicles with **HYMER Connect** (Hymer, Bürstner, Dethleffs, Eriba, LMC, Carado …): lights,
  main switch, water pump, battery, lithium BMS, fresh/grey water, solar, shore power, outside temperature – directly
  over Bluetooth from the SCU, **no cloud**.
- On the panel enable "Hymer Connect" under **Einstellungen → Fahrzeug** (Vehicle), tap **Hymer koppeln** and then press
  **CONNECTION** on the control panel in the vehicle (3 minutes). On a satellite the same works in its web UI.
- The values show up in the editor like the ports of a satellite named **"Hymer"** and can be dragged onto the panel;
  lights and switches toggle with a tap.
- Bluetooth only – a cable connection to the SCU is not provided.
- **Not yet tested on a real SCU** – feedback very welcome.

### 🏕️ Hobby (HobbyConnect box or CI-BUS) *(beta, untested)*

- For **Hobby** caravans and motorhomes: lights (switchable), leisure battery (voltage, current, state of charge,
  time left, temperature), fresh water, inside/outside temperature, shore power, heating, hot water, fridge,
  air conditioning, main switch – directly on the panel, no app and no cloud.
- **Two ways**, each switchable and **off by default** – under **Einstellungen → Fahrzeug** (Vehicle):
  - **HobbyConnect box via Bluetooth:** switch on, tap the box that was found. Disconnect the Hobby app on the phone
    first (the box only talks to one device).
  - **CI-BUS cable at the LSG** (replaces the box): RS232-to-TTL converter (e.g. MAX3232, **3.3 V**) on a free serial
    port; choose port (UART1, UART2 …) and RX/TX pin on the panel. 115200 baud; the panel fetches the value numbers
    from the LSG itself. Wiring: see [Wired connections](EN-Wired-Connections).
- The values show up in the editor like the ports of a satellite **"Hobby"**; the leisure battery additionally as a
  **battery monitor tile**. On the panel **"Kacheln anlegen"** creates all tiles at once. The **main switch** only
  works over the cable – careful if the panel itself is behind the main switch.
- `LIGHT_DUSCHE`/`LIGHT_WASCH` are swapped depending on the vehicle – just rename the tile. The serial command
  `hobby` lists all received values (unknown ones too) – please include it for other models.
- Protocol: [`docs/protokolle/hobby_ble_cibus.md`](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/hobby_ble_cibus.md) (German).
