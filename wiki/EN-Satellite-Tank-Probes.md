# 💧 Tank probes on a satellite

**Settings → Devices → [Satellites](EN-Satellites)**

Several stainless steel rods of different lengths in the tank plus a shared ground rod. When water touches a probe it
conducts to ground; the highest step with contact is shown (e.g. 20 / 40 / 60 / 80 / 100 %).

- **One GPIO per probe** – the simplest way. The ground rod goes to GND or to its own GPIO.
  For modules with a transistor there is "contact = high".
- **Resistor ladder on one analog pin** – all probes on one pin through resistors. In the web UI you enter the
  measured voltage for each step; the satellite picks the closest one.
- **Against corrosion** the probes are only powered briefly while measuring (own interval, default 60 s) and are
  unpowered otherwise. Each probe is read three times, the majority wins.
- If a higher probe is wet and a lower one dry, the satellite reports the value as **implausible** – usually a dirty
  rod or a wiring fault.

## Contactless level sensors (XKC-Y25-NPN) *(Beta)*

The sensors are stuck to the **outside** of the tank wall (plastic up to about 20 mm) and report whether there is
water behind it – nothing inside the tank, no corrosion. Several sensors on top of each other give the level steps; the
panel shows **one** tank with % (the value of the highest sensor that reports water).

- **Setup:** add a tank, connection **"Füllstandssensoren XKC-Y25 (kontaktlos)"**, choose the **number of sensors**
  (1–8). Each sensor gets a free GPIO and a suggested percentage (with 4 sensors 25 / 50 / 75 / 100 %) – both can be
  changed. Sensor 1 is the lowest.
- **Wiring:** brown to +5…24 V, blue to GND (common ground with the satellite), yellow to the GPIO. The output is an
  NPN transistor to ground; the satellite's internal pull-up is enough.
- **Important:** never more than 3.3 V on the GPIO. Measure before connecting, without the GPIO: if yellow shows the
  supply voltage against GND, the sensor has its own pull-up – then put a diode in between (cathode towards the
  sensor, e.g. 1N4148).
- **Signal with water:** the default is "Low". If a sensor reports exactly the wrong way round (some versions invert
  the logic via the black wire), switch to "High – Logik vertauscht".
- In the web UI the tank's line shows live which sensors report water (●) and which don't (○).

---

← Back to [Satellites](EN-Satellites)
