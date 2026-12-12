# CYD – „Cheap Yellow Display“ ESP32-2432S028R

Kürzel **CYD-ESP32-2.8** · Stand: **getestet** · kein Panel, sondern **Victron-Display**, **Satellit mit Anzeige** oder
**Zusatzdisplay**

[← Board-Infos](Board-Infos) · 🖨️ [Frontplatte zum Drucken](3D-Druck)

## Steckbrief

| | |
|---|---|
| Chip | klassischer ESP32 (WROOM), **ohne PSRAM** |
| Display | 2,8", 320 × 240 (ILI9341, je nach Charge ST7789) |
| Touch | resistiv, XPT2046 (eigener SPI-Bus) |
| Weiteres | microSD, RGB-LED, Lichtsensor, Lautsprecher-Anschluss |

## Firmware

| Umgebung (Ordner `satellite/`) | Wofür | Seite |
|---|---|---|
| `esp32-cyd` | Satellit mit eigener Anzeige im Stil des Panels | [Satelliten](Satelliten) |
| `esp32-cyd-remote` | Zusatzdisplay für ein Panel | [Satelliten](Satelliten) |
| `esp32-cyd-victron` / `esp32-cyd-victron-en` | eigenständiges Victron-Display | [Victron Edition](Victron-Display) |

Im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/): „CYD-Satellit 2,8"“ und „Zusatzdisplay CYD 2,8"“.

**CYDs mit ST7789-Display** *(Beta)*: Manche CYDs haben statt des ILI9341 einen ST7789. Den **CYD2USB** (USB-C,
ST7789 um 180° gedreht eingebaut) erkennt die normale Firmware selbst. Ist das Bild mit der normalen Firmware trotzdem
falsch (blass, falsche Farben, auf dem Kopf), die **Alternativ-Firmware „ST7789-Display“** nehmen – im Online-Flasher
„CYD-Satellit 2,8" – ST7789-Display“ bzw. „Zusatzdisplay CYD 2,8" – ST7789-Display“ (Umgebungen `esp32-cyd-st7789`,
`esp32-cyd-remote-st7789`). Das Victron-Display gibt es dafür im
[Victron-Beta-Flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/) als „CYD ST7789“ (ab der nächsten Version).
Danke an ulrichhorn76 für den Hinweis.

**CYD-Satellit** (ab 0.2.27): ein großer Programmbereich ohne Updater – Updates nur per USB im
[Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) („Nur Firmware“, Einstellungen bleiben).
**Zusatzdisplay** und **Victron-Display** behalten den großen Programmbereich mit kleinem Updater: Updates über die
Weboberfläche.

## Pinbelegung (von der Firmware genutzt)

| Funktion | GPIO | Hinweis |
|---|---|---|
| Display (SPI) | SCK **14**, MOSI **13**, MISO **12**, CS **15**, DC **2** | |
| Hintergrundlicht | **21** | |
| Touch XPT2046 (eigener SPI) | CLK **25**, MOSI **32**, MISO **39**, CS **33**, IRQ **36** | |
| RGB-LED | **4 / 16 / 17** | Low = an |

## Frei für eigene Geräte

Display, Touch, SD-Karte und RGB-LED belegen fast alle Pins – frei bleiben **GPIO 22** und **27** (Stecker CN1/P3)
und **GPIO 35** (nur Eingang). Für Sensoren an GPIOs deshalb besser einen eigenen [Satelliten](Satelliten) nehmen.
