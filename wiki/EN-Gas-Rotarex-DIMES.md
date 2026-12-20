# 🛢️ Rotarex DIMES

**Settings → Gas/Heating → [Gas and tanks](EN-Gas-and-Tanks)** · Status: *beta, untested* · Connection: Bluetooth, listen only

- The **Rotarex DIMES** (radio name "SRG-1-WAVE") measures the level of an LPG gas cylinder and broadcasts it openly
  over Bluetooth. No pairing, no password, the Rotarex app keeps working.
- Set up like a Mopeka sensor: enable the **Gas and tank sensors** Bluetooth protocol, then **Gas/heating → Gas and tank sensors → Search** (search time 3, 10 or 30 minutes) – the sensor shows up as
  "Rotarex DIMES". Choose the cylinder size and the panel calculates the kg.
- If the search does not find it (it transmits only rarely): in the web editor under **Gas/heating**, enter the
  **Bluetooth address (MAC)** under “Manually”, choose type “Rotarex DIMES” and press **Add** *(from 0.2.52, beta)*.
  The manufacturer's app shows the address. The value appears as soon as the sensor transmits again.

## Display: raw value or "like the app"

The sensor reports a **raw value**. The Rotarex app instead shows a converted value (EU curve). So each cylinder has
the switch **"Show like the app (EU)"**:

- **off** (factory default): the panel shows the sensor's **raw value**.
- **on**: the panel converts it like the app (`round(0.7 × raw + 14.07)`).

That way you can compare which value matches your cylinder.

- Battery and status appear in the tile. On a sensor error the status reads "level not readable".

---

← Back to [Gas and tanks](EN-Gas-and-Tanks)
