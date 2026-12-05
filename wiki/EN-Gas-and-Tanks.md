# Gas and tanks

### ⛽ Truma LevelControl

- The sensor only advertises every few minutes and allows **one connection at a time**. If the Truma app,
  Home Assistant or the Victron GX is connected, the panel retries on the next round.
- Scanning runs up to three minutes; polling interval 5 to 60 minutes (default 10).
- The last reading survives restarts.

### 🛢️ Mopeka

- Supported: Pro Check, Pro Plus, Pro Check Universal, Pro Check H2O, Lippert BottleCheck, Pro-200, TD40/TD200 and
  the older Standard sensors. The panel only listens – the Mopeka app keeps working.
- While scanning, briefly press the **sync button** on the sensor – it is then marked "Taste gedrückt".
- Choose the bottle type in the detail view: 6/11/14 kg (Europe), 20/30/40 lb (US) or custom values (mm, kg/l).

### ⚖️ Senso4s *(beta, untested)*

- The **Senso4s Basic / Plus** gas cylinder scale sits under the cylinder and broadcasts the level in % openly over
  Bluetooth (updated every 15 minutes). No pairing, no password, the Senso4s app keeps working.
- Set up the cylinder (tare weight, capacity) and the zeroing once in the **Senso4s app**.
- Set up like a Mopeka sensor: enable the **Mopeka** Bluetooth protocol, **Mopeka → Search** – the scale shows up as
  "Senso4s Basic" or "Senso4s Plus". Choose the cylinder size and the panel calculates the kg.
- Notices from the scale appear in the status: zeroing needed, setup error, batteries empty, on the Plus warnings
  about temperature, incline or motion.

### 💧 Simarine STRx tank sensors *(STR1 tested, STR2/STR3 beta)*

Simarine tank sensors **STR1** (analog), **STR2** (NMEA 2000) and **STR3** (RV-C) can broadcast their level over
Bluetooth. The panel only listens – no pairing, **no app key needed**.
The **STR1** has been tested successfully with a real sensor; STR2 and STR3 are still untested.

1. Set up the tank in the **Simarine Connect** app (height, capacity, fluid type, calibration).
2. For each sensor enable **Device Management → Broadcast Settings → Broadcast Mode** – **it is off by default**.
3. Choose the mode:
   - **Open** – level, capacity and fluid type readable by anyone. Nothing to enter; easiest for a first test.
   - **Low / Medium / High Security** – level encrypted. Every sensor has **its own key**: tap **Show Encryption Key**
     in the app and enter the **32 characters** when adding the sensor or later in the **PIN / password** field. The key is
     not the 4-digit device PIN of the app. In Medium/High the sensor does not send capacity and fluid type – the panel
     then shows the percentage only.
4. **Close the Simarine app / disconnect it from the sensor** – while a phone is connected the sensor does not broadcast.
5. On the panel **Batteries (BMS) → Search** (editor: Batteries tab). The sensor shows up as "Simarine STRx". Add it –
   tile with the level, details show the content in litres, fluid type and whether the broadcast is open or encrypted.

If there is no value, the status says why: broadcast off, key missing, key does not match. If you regenerate the key
in the Simarine app, enter the new one. Do not use it as the only measurement for safety-critical levels.
