# Elecrow CrowPanel 1,46" Rotary (rund)

Kürzel **EC-S3-1.46** · Stand: **getestet** · Firmware `crowpanel-146` (Ordner `crowpanel146/`), als Zusatzdisplay
`crowpanel-146-remote`, im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) „CrowPanel 1,46" rund“ bzw. „Zusatzdisplay rund 1,46"“ · Bezugsquelle: [bei Amazon](https://link.amazon/B02xEzSrj)

[← Board-Infos](Board-Infos)

> 💡 **Läuft, aber wir empfehlen ein Panel mit ESP32-P4.** Dieses Panel hat einen ESP32-S3: Der interne Speicher ist
> knapp, WLAN und Bluetooth teilen sich einen Funkteil, und nicht alle Module laufen gleichzeitig. Auf dem P4 wird
> hauptsächlich entwickelt und getestet – neue Funktionen kommen dort zuerst und laufen dort am zuverlässigsten.
> Am besten das **[CrowPanel Advanced 7" (P4)](Board-CrowPanel-Advanced-7-P4)**, siehe
> [Panels und Voraussetzungen](Panels-und-Voraussetzungen).

## Steckbrief

| | |
|---|---|
| Chip | ESP32-S3R8 |
| Speicher | 8 MB PSRAM, 16 MB Flash |
| Display | rund, **360 × 360**, SPI |
| Bedienung | Touch, **Drehknopf mit Taster**, **LED-Ring** (8 LEDs) |
| Weiteres | keine SD-Karte |

Kleines Panel bzw. Zusatzdisplay mit **einer Kachel je Bildschirm**: drehen oder links/rechts wischen = nächstes Gerät,
drücken oder antippen = schalten, hoch/runter = Werte des Geräts. Kein Einstellungsmenü am Display – eingerichtet wird
im Browser (eigenes WLAN mit Captive Portal unter 4.3.2.1).

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display (SPI) | **3, 9, 10, 11**, Reset **14** | |
| Hintergrundlicht | **46** (PWM) | |
| Versorgung Display/Peripherie | **1, 2** | High = an |
| Touch | I²C **6/7**, INT **5**, Reset **13** | eigener Bus |
| Drehknopf | A **45**, B **42**, Taster **41** | Taster aktiv Low |
| LED-Ring (WS2812) | Daten **48**, Versorgung **17** | |
| Betriebs-LED | **40** | |
| USB | 19/20 | Log und Flashen |

## Buchsen

| Buchse | Pins | Nutzung |
|---|---|---|
| **UART-Buchse J34** (hinten) | 1 = RX (**GPIO 44**), 2 = TX (**GPIO 43**), 3 = 5 V, 4 = GND | Zigbee-Funkmodul (UART2) **oder** RS485-Anschluss 2 |
| **I²C-Buchse J36** | 1 = SCL (**GPIO 39**), 2 = SDA (**GPIO 38**), 5 V, GND | eigener Bus (der Touch hängt an 6/7): Vorbelegung für **LIN** und **RS485-Anschluss 1** (RX 38, TX 39) |

Beide Buchsen haben laut Elecrow-Schaltplan **Pegelwandler mit Pull-up auf 5 V** und eine 5-V-Versorgung – Geräte mit
3,3-V-Pegel brauchen ggf. einen Regler bzw. Pegelwandler. Anschluss des Zigbee-Moduls mit Bild:
[Kabelanschlüsse](Kabelanschluesse).

## Für eigene Geräte

- **LIN** (Truma, Alde): vorbelegt auf J36 (UART1, RX 38 / TX 39), LIN-Transceiver nötig ([bei Amazon](https://link.amazon/B0iOdFabL)).
- **RS485:** Anschluss 1 = J36, Anschluss 2 = J34 (dann ohne Zigbee-Modul).
- **Zigbee-Funkmodul (H2):** J34, einschalten im Editor unter Einstellungen → Zigbee.
- **CAN** *(Beta)*: über einen externen Transceiver (z. B. SN65HVD230, 3,3 V) an freien Pins – Pins in der Weboberfläche unter **RS485 / CAN** eintragen, ab Werk aus.
