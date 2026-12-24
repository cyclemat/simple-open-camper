# Waveshare ESP32-S3-Touch-LCD-4.3B

Kürzel **WS-S3-4.3B** · Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `waveshare-43b`
(auch `-en`/`-es`/`-fr`), im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
„Waveshare 4,3" (4.3B, Beta)“ mit Sprachauswahl · Bezugsquelle: [bei Amazon](https://link.amazon/B07nuFtvu)

[← Board-Infos](Board-Infos)

> 💡 **Läuft, aber wir empfehlen ein Panel mit ESP32-P4.** Dieses Panel hat einen ESP32-S3: Der interne Speicher ist
> knapp, WLAN und Bluetooth teilen sich einen Funkteil, und nicht alle Module laufen gleichzeitig. Auf dem P4 wird
> hauptsächlich entwickelt und getestet – neue Funktionen kommen dort zuerst und laufen dort am zuverlässigsten.
> Am besten das **[CrowPanel Advanced 7" (P4)](Board-CrowPanel-Advanced-7-P4)**, siehe
> [Panels und Voraussetzungen](Panels-und-Voraussetzungen).

Für den Camper interessant, weil es **direkt an 7–36 V** läuft und schon **RS485, CAN und je zwei galvanisch
getrennte Ein- und Ausgänge** an der Schraubklemme hat.

> ⚠️ Das 4.3B ist intern anders belegt als das 7B: Auf GPIO 15/16 liegt hier CAN, nicht die UART-Leiste, und die
> Erweiterungs-Pins für Eingänge und SD-Karte sind anders verteilt. Die Firmware des 7B läuft **nicht** auf dem 4.3B.

## Steckbrief

| | |
|---|---|
| Chip | ESP32-S3 (Modul ESP32-S3-WROOM-1-N16R8), 2 Kerne, 240 MHz – wie das 7B |
| Speicher | 16 MB Flash, 8 MB PSRAM |
| Display | 4,3" IPS, **800 × 480**, paralleles RGB, Touch GT911 (5 Punkte) |
| Versorgung | **7–36 V DC** oder USB-C 5 V; Anschluss für einen 3,7-V-Akku |
| RS485 | an der Schraubklemme, Senden/Empfangen schaltet von selbst um, 120-Ω-Abschluss per Schalter |
| CAN | an der Schraubklemme (Transceiver TJA1051), 120-Ω-Abschluss per Schalter |
| Ein-/Ausgänge | **2 Eingänge** (5–36 V, Optokoppler, Trockenkontakt oder NPN/PNP) und **2 Ausgänge** (Open Drain, bis 450 mA, 5–36 V) |
| Weiteres | SD-Karte, Uhrenchip PCF85063 mit Batteriefach, I²C-Klemme |

**Was drin ist:** die Panel-Oberfläche für 800 × 480 mit allen Modulen des 7B und der
[GX Display Emulation](GX-Display-Emulation). Die **zwei Eingänge und zwei Ausgänge** gibt es als Kacheln
*(Beta)*: in der Geräteliste unter **„Klemme“** – Eingänge DI0/DI1 als Zustand (z. B. Tür, Zündung oder
Landstrom-Kontakt), Ausgänge DO0/DO1 als Schalter. Seriell: `dio`, `do 0 ein`.

**Noch offen:** Helligkeit nur an/aus (die IO-Erweiterung kann kein PWM).

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display RGB | wie beim [7B](Board-Waveshare-7B): PCLK 7, DE 5, HSYNC 46, VSYNC 3, Daten 0–2, 10, 14, 17, 18, 21, 38–42, 45, 47, 48 | 16 MHz, ca. 40 Hz |
| I²C | SDA **8**, SCL **9** | Touch GT911, IO-Erweiterung CH422G |
| Touch-INT | **4** | |
| microSD (SPI) | MOSI **11**, SCK **12**, MISO **13** | CS über EXIO4 |
| RS485 (Schraubklemme) | RX **43**, TX **44** | vorbelegt, Modul ab Werk aus – Log deshalb nur über USB |
| CAN (Schraubklemme) | TX **15**, RX **16** | vorbelegt, ab Werk aus |
| USB | 19/20 | Log und Flashen |

**IO-Erweiterung CH422G:** EXIO0 Eingang DI0 · EXIO1 Touch-Reset · EXIO2 Licht an/aus · EXIO3 LCD-Reset · EXIO4 SD-CS ·
EXIO5 Eingang DI1 · OC0/OC1 = Ausgänge DO0/DO1.

## Für eigene Geräte

- **RS485** für Satelliten und Modbus-Geräte: Schraubklemme, in der Weboberfläche unter **RS485 / CAN** einschalten.
- **CAN** *(Beta)*: Schraubklemme, ebenfalls unter **RS485 / CAN** – z. B. für einen
  [Akku am CAN-Bus](Akku-CAN-Bus).
- **LIN** (Truma, Alde): **keine freien GPIOs** – GPIO 15/16 sind hier CAN. Wer CAN nicht braucht, kann diese Pins in
  der Weboberfläche unter Gas/Heizung eintragen (nur mit eigenem LIN-Transceiver, [bei Amazon](https://link.amazon/B0iOdFabL), nicht über die CAN-Klemme).

## Rückmeldung

An einem echten Gerät ist noch **nichts getestet** – Rückmeldungen bitte als
[GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues) (Bild, Touch, Licht, WLAN, Bluetooth, SD-Karte).

Quelle der Werte: Waveshares Beispiele zum ESP32-S3-Touch-LCD-4.3B.
