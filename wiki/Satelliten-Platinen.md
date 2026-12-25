# 🛰️ Satelliten: Chips und Platinen

**Einstellungen → Geräte → [Satelliten](Satelliten)**

## Unterstützte Chips

Je Chip eine eigene Umgebung im PlatformIO-Menü:

| Umgebung | Chip / Board | Analog (ADC1) | I²C (Standard) | Hinweise |
|---|---|---|---|---|
| `satellite` | ESP32 (WROOM, esp32dev) | GPIO 32–39 | 21 / 22 | die meisten Pins, GPIO 34–39 nur Eingang |
| `satellite-c3` | ESP32-C3 (Super Mini, DevKitM-1) – [bei Amazon](https://link.amazon/B04vjKxhb) | GPIO 0–4 | 8 / 9 | klein, 13 freie Pins, Log über USB |
| `satellite-c3-oled` | ESP32-C3 mit 0,42"-OLED (ABrobot, 72 × 40) – [bei Amazon](https://link.amazon/B00lVYc7g) | GPIO 0–4 | 5 / 6 (mit dem OLED) | zeigt einen Sensorwert bzw. die Wasserwaage, siehe unten |
| `satellite-s3` | ESP32-S3 (DevKitC-1) | GPIO 1–10 | 8 / 9 | Log über die Buchse „UART“ |
| `satellite-c6` | ESP32-C6 (DevKitC-1, Super Mini) – [bei Amazon](https://link.amazon/B0gJnV7Pv) | GPIO 0–6 | 23 / 22 | Log über USB |

Alle brauchen mindestens 4 MB Flash. Das Web-IF zeigt nur die Pins, die der jeweilige Chip frei hat.

## ESP32-C3 mit OLED

Umgebung `satellite-c3-oled`. Das kleine Display zeigt beim Start abwechselnd einen Camper oder einen
Wohnwagen mit „S.O.C.“, danach **automatisch** – mit Lagesensor MPU-6050 eine **Wasserwaage in zwei Richtungen**
(Blase im Kreis, Neigung längs und quer), sonst die angeschlossenen Sensoren nacheinander (z. B. Temperatur), ohne
Sensor Name und Adresse des Satelliten. Fest einstellbar in der Weboberfläche (Karte „OLED“), ebenso Helligkeit und
Drehen. Der MPU-6050 kommt an dieselben Pins wie das OLED (SDA GPIO 5, SCL GPIO 6). Zum Schonen wird das OLED alle
20 Minuten kurz ganz schwarz und ganz weiß.

## 16-fach-Relaisplatine

Umgebung `satellite-relay16`, ESP32-WROOM-32E mit 2× 74HC595 –
[Relaisplatine bei Amazon](https://link.amazon/B0iiq4OLG), [USB-TTL-Wandler bei Amazon](https://link.amazon/B02ciSu8U):

- Die Platine hat **keinen USB-Anschluss** – zum Flashen brauchst du einen **USB-TTL-Wandler** mit 3,3-V-Pegel:
  TX des Wandlers an RX der Platine, RX an TX, GND an GND. Zum Flashen **IO0 beim Einschalten auf GND** halten
  (bzw. BOOT drücken), danach loslassen.
- Sie braucht eine **eigene 5-V-Versorgung** – der Wandler reicht dafür nicht (beim Schalten der Relais bricht
  sonst die Spannung ein bzw. die USB-Verbindung ab). GND von Platine und Wandler verbinden.
- Spätere Updates gehen über die Weboberfläche des Satelliten, ohne Wandler (die Relais-Platine behält dafür als
  einziger Satellit den kleinen Updater).
- **Schlanke Firmware (seit 0.2.28):** nur Relais, Eingänge, Temperaturfühler (DS18B20) und Tanksonden an den GPIOs
  sowie die „Weiteren Sensoren“. Keine Bluetooth-Sensoren (Truma, Mopeka, Victron), kein Hymer, keine Akkus, keine
  Heizung am LIN-Bus und kein IR – dafür einen zweiten Satelliten nehmen. Ans Panel geht es über WLAN (MQTT/UDP)
  oder RS485, Bluetooth nur zum Einrichten per Knopf.

## Waveshare 8-Relais-Platine (ESP32-S3-ETH-8DI-8RO) *(ab 0.2.65, Beta, ungetestet)*

Online-Flasher **„Waveshare 8-Relais“**, Umgebung `satellite-relay8` – [bei Amazon](https://link.amazon/B01SHrA2S):

- **ESP32-S3** (16 MB Flash, 8 MB PSRAM) mit **8 Relais** (je 1 Wechsler, bis 10 A bei 250 V AC bzw. 30 V DC),
  **8 Eingängen mit Optokoppler** (DI1–DI8), **isoliertem RS485**, Uhr (RTC), Summer und RGB-LED im
  Hutschienengehäuse. Versorgung **7–36 V** an der Schraubklemme (passt direkt ans 12-V-Bordnetz) oder 5 V über USB-C.
- **Flashen über USB-C** im Online-Flasher – kein USB-TTL-Wandler nötig. Updates ebenfalls über USB-C („Nur Firmware“
  behält die Einstellungen).
- Beim ersten Start legt der Satellit **„Relais 1“ bis „Relais 8“** als Schalter und **„Eingang 1“ bis „Eingang 8“**
  (GPIO 4–11) an. Die Relais hängen an einem I²C-Baustein (TCA9554), in der Weboberfläche erscheinen sie wie Pins.
  Ob ein Eingang mit anliegender Spannung „an“ zeigt, ist noch nicht geprüft – sonst beim Eingang **„Umkehren“** setzen.
- **RS485** (GPIO 17 TX / 18 RX) ist auf der Platine – damit lässt sich der Satellit per Kabel ans Panel hängen
  (RS485-Weg der Satelliten). Den 120-Ω-Abschluss gibt es per Steckbrücke.
- Nicht genutzt: **Ethernet** (W5500) – ans Panel geht es über WLAN (MQTT/UDP) oder RS485. Die Uhr und die SD-Fassung
  bleiben ebenfalls frei.
- Alle Funktionen eines normalen S3-Satelliten sind dabei (Bluetooth-Sensoren, Akkus, Zusatzsensoren …).
- ⚠️ **230 V an den Relais nur durch eine Elektrofachkraft** anschließen lassen.

## 4-Kanal-MOSFET-Platine *(Beta, ungetestet)*

diymore „DC 5-60V 4 Way MOS Switch Module“, ESP32-WROOM-32E –
[bei Amazon](https://link.amazon/B0bRpt0Lw):

- Umgebung `satellite` (normaler ESP32). In der Weboberfläche des Satelliten vier Ausgänge anlegen:
  **GPIO 16, 17, 26, 27** = Kanal 1–4 (aktiv High). Status-LED an GPIO 23. Belegung aus der Tasmota-Vorlage.
- Versorgung 5–60 V (empfohlen 12 V) oder 5 V über USB-C. N-Kanal-MOSFETs bis 60 V schalten den **Minuspol**
  (Low-Side): Verbraucher an Plus, sein Minus an die Ausgangsklemme.
- Weil es MOSFETs sind, lassen sich die Kanäle **dimmen und zu Farblichtern zusammenfassen** *(Beta)* – je Eintrag die
  „Art“ wählen, z. B. **4 × Dimmer einfarbig** (4 weiße Streifen), **RGB + Dimmer** (Farbstreifen und ein weißer) oder
  **RGBW** (ein Streifen, Weiß über den Weißkanal); für Warm-/Kaltweiß-Streifen „Warm-/Kaltweiß“ (2 Kanäle).
- Flashen: Meldet sich das Board nicht über USB-C, wie oben über die UART-Leiste mit USB-TTL-Wandler.

---

← Zurück zu [Satelliten](Satelliten)
