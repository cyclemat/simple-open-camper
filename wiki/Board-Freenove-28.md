# Freenove 2,8" Touch (FNK0104B)

Kürzel **FN-S3-2.8** · Stand: ***Beta*, noch nicht an echter Hardware getestet** · Firmware `freenove28-panel`
(Ordner `crowpanel146-sock32/`), im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/)
„Freenove 2,8" Touch (Beta)“ · Bezugsquelle: [bei Amazon](https://link.amazon/B06VUf9V0)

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
| Speicher | 8 MB PSRAM (Octal), 16 MB Flash |
| Display | 2,8", **320 × 240** (ILI9341 per SPI) |
| Touch | kapazitiv, FT6336U (I²C 0x38), keine Kalibrierung |
| Weiteres | microSD, Akkuanschluss mit Ladechip und Spannungsmessung, RGB-LED, USB-C, Codec ES8311 mit Lautsprecher |

**Volles Panel** mit allen Funktionen des runden Panels (Bluetooth-Geräte, Victron, Cerbo, Heizung am LIN-Bus,
Zigbee-Modul, Regeln, Broker, Tailscale, Home Assistant). Die Oberfläche zeigt **4 Kacheln je Bildschirm** (2 × 2):
**links/rechts wischen** = nächste vier Kacheln, **antippen** = Bedienseite (Heizung, Kühlbox, Power Station,
MultiPlus) bzw. die Werte des Geräts einzeln und groß (hoch/runter blättern). Danach kommt die Info-Seite. Kein
Einstellungsmenü am Display – eingerichtet wird im Browser (eigenes WLAN mit Captive Portal unter 4.3.2.1).

Gleiches Gerät gibt es auch als **Zusatzdisplay** und **Satellit mit Display** (Umgebungen `freenove28-remote` und
`freenove28` im Ordner `satellite/`, Oberfläche wie beim CYD).

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display (SPI2) | SCK **12**, MOSI **11**, MISO **13**, CS **10**, DC **46** | Reset am EN |
| Hintergrundlicht | **45** (PWM, High = an) | |
| Touch FT6336U | I²C SDA **16**, SCL **15**, INT **17**, Reset **18** | derselbe Bus wie der Codec ES8311 (0x18) |
| microSD (SDMMC) | **38–41, 47, 48** | |
| Akkumessung | **9** | Teiler 1:2, Stecker JP1 |
| RGB-LED (WS2812) | **42** | bleibt aus |
| USB | 19/20 | Log und Flashen |

## Für eigene Geräte

Frei ist der Stecker **„Expanded IO“**: **GPIO 2, 3, 14, 21** (3,3-V-Pegel; GPIO 3 ist ein Startpin).

- **Zigbee-Funkmodul (H2):** GPIO **21 (TX) / 14 (RX)**.
- **LIN** (Truma, Alde), RS485 o. Ä.: GPIO **2 und 3** bleiben dafür frei – Pins in der Weboberfläche eintragen.
- **CAN** *(Beta)*: über einen externen Transceiver (z. B. SN65HVD230, 3,3 V) an freien Pins – Pins in der Weboberfläche unter **RS485 / CAN** eintragen, ab Werk aus.
- **Noch nicht genutzt:** Lautsprecher (Codec ES8311).

Quelle der Werte: Freenove-Unterlagen (Schaltplan, Beispiele) – eigene Umsetzung.
