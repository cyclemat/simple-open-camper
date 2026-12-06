# 💧 Simarine STRx tank sensors

**Settings → [Sensors](EN-Sensors)** · Status: *STR1 tested, STR2/STR3 beta* · Connection: Bluetooth, listen only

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
5. On the panel **Sensors → Search sensors** (editor: Sensors tab). The sensor shows up as "Simarine STRx". Add it –
   tile with the level, details show the content in litres, fluid type and whether the broadcast is open or encrypted.

If there is no value, the status says why: broadcast off, key missing, key does not match. If you regenerate the key
in the Simarine app, enter the new one. Do not use it as the only measurement for safety-critical levels.

---

← Back to [Gas and tanks](EN-Gas-and-Tanks)
