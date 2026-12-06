# 🛰️ Connecting sensors and switches to a satellite

**Settings → Devices → [Satellites](EN-Satellites)**

All sensors and switches go to the satellite's GPIOs. Which pins your chip has free is shown in the satellite's web
UI; it warns about boot pins, boot button, LED and double use. **The GPIOs only tolerate 3.3 V** – never put 12 V
directly on a pin.

**DS18B20 temperature sensors** – up to 8 sensors in parallel on one GPIO. A **4.7 kΩ resistor** goes between 3.3 V
and the data line (once, not per sensor). In the web UI choose the GPIO, **search sensors**, and enter a name and
offset per sensor.

![DS18B20 on the satellite](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ds18b20.svg)

**Tank probes** – one GPIO per probe, the ground rod to GND (or to its own GPIO). No resistor needed, the pull-ups are
inside the chip. Details: [Tank probes](EN-Satellite-Tank-Probes).

![Tank probes on the satellite](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_tanksonden.svg)

**Level sensors XKC-Y25-NPN** *(beta)* – contactless on the outside of the tank: brown to +5…24 V, blue to GND,
yellow to a GPIO (internal pull-up). Never more than 3.3 V on the GPIO – measure first. Details: [Tank probes](EN-Satellite-Tank-Probes#contactless-level-sensors-xkc-y25-npn-beta).

**Relays, buttons, analog** – relay module on a GPIO (the module is usually powered with 5 V), contact or button
between GPIO and GND (internal pull-up), voltages through a voltage divider to an analog pin (ADC1, see
[chips and boards](EN-Satellite-Boards)). For analog you enter two points in the web UI (mV → value), e.g. 0 mV = 0 V
and 2600 mV = 15 V.

![Relays, buttons and analog on the satellite](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ein_ausgaenge.svg)

**MPU-6050 tilt sensor (spirit level)** – on I²C (SDA/SCL), picture and setup on the page
**[Spirit level](EN-Spirit-Level)**.

![MPU-6050 on the satellite](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_wasserwaage.svg)

*The labels in the pictures are in German.*

---

← Back to [Satellites](EN-Satellites)
