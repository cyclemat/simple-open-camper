# Board-Infos – Pinbelegung und Anschlüsse

Hier steht je Board, welche Pins die Firmware selbst braucht, welche Buchsen es gibt und was für eigene Geräte
(LIN für Truma/Alde, RS485, CAN, Hobby CI-BUS, Votronic, Zigbee-Funkmodul) frei bleibt. Welches Panel zu dir passt,
steht unter [Panels und Voraussetzungen](Panels-und-Voraussetzungen).

**Quelle** sind die Pin-Tabellen der Firmware (`src/app_config.h`, `src/board_p4_boards.cpp`,
`src/board_crowpanel146.cpp`, `src/board_fn28.cpp`), die wiederum aus den Schaltplänen und Beispielen der Hersteller
stammen. Was nur „laut Hersteller“ gilt, ist so gekennzeichnet – vor dem Löten am eigenen Board nachmessen.

## Panels

| Board | Chip | Bild | Stand | Seite |
|---|---|---|---|---|
| ⭐ Elecrow CrowPanel Advanced 7" (auch 9" und 10,1") | ESP32-P4 | 1024 × 600 | getestet (9"/10,1" Beta) | [CrowPanel Advanced 7" (P4)](Board-CrowPanel-Advanced-7-P4) |
| Elecrow CrowPanel Advanced 5" | ESP32-P4 | 800 × 480 | *Beta* | [CrowPanel Advanced 5" (P4)](Board-CrowPanel-Advanced-5-P4) |
| Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (rund 4") | ESP32-P4 | 720 × 720 | *Beta* | [Waveshare P4 rund 4"](Board-Waveshare-P4-4C) |
| Waveshare ESP32-P4-WIFI6 (Pico-Format, **ohne Display**) | ESP32-P4 | – (Weboberfläche, App, Zusatzdisplays) | *Beta* | [Waveshare P4-WIFI6 ohne Display](Board-Waveshare-P4-WIFI6) |
| Guition JC1060P470 (7") | ESP32-P4 | 1024 × 600 | *Beta* | [Guition JC1060P470](Board-Guition-JC1060P470) |
| Guition JC8012P4A1 (10,1") | ESP32-P4 | 1280 × 800 | *Beta* | [Guition JC8012P4A1](Board-Guition-JC8012P4A1) |
| Waveshare ESP32-S3-Touch-LCD-7B | ESP32-S3 | 1024 × 600 | getestet | [Waveshare 7B](Board-Waveshare-7B) |
| Waveshare ESP32-S3-Touch-LCD-4.3B | ESP32-S3 | 800 × 480 | *Beta* | [Waveshare 4.3B](Board-Waveshare-43B) |
| Waveshare ESP32-S3-Touch-LCD-7 (ohne B) | ESP32-S3 | 800 × 480 | *Beta* | [Waveshare 7" 800 × 480](Board-Waveshare-7-800) |
| Elecrow CrowPanel Advance 7" mit ESP32-S3 | ESP32-S3 | 800 × 480 | *Beta* | [CrowPanel Advance 7" (S3)](Board-CrowPanel-Advance-7-S3) |
| Elecrow CrowPanel 1,46" Rotary (rund) | ESP32-S3 | 360 × 360 | getestet | [CrowPanel 1,46" rund](Board-CrowPanel-146) |
| Freenove FNK0104B 2,8" Touch | ESP32-S3 | 320 × 240 | *Beta* | [Freenove 2,8"](Board-Freenove-28) |

## Weitere Geräte

| Board | Wofür | Seite |
|---|---|---|
| „Cheap Yellow Display“ ESP32-2432S028R (CYD) | Victron-Display, Satellit mit Anzeige, Zusatzdisplay | [CYD](Board-CYD) |
| ESP32, ESP32-C3, -S3, -C6, 16-fach-Relaisplatine | Satelliten | [Satelliten](Satelliten) |
| ESP32-H2 (Elecrow-Funkmodul) | Zigbee direkt – beim P4 umschaltbar auf Bluetooth-Funkteil *(Beta)* | [Zigbee](Zigbee) |

## Auf einen Blick: was ist frei?

| Panel | LIN (Truma/Alde) | RS485 | CAN *(Beta)* | Zigbee-Funkmodul (H2) |
|---|---|---|---|---|
| CrowPanel Advanced 7"/9"/10,1" (P4) | vorbelegt: UART1-Buchse **48 RX / 47 TX** | Wandler an UART1-Buchse oder Steckleiste J7, Pins eintragen | externer Transceiver, freie Pins selbst eintragen | Steckplatz, **27 TX / 28 RX** |
| CrowPanel Advanced 5" (P4) | vorbelegt: UART-Buchse **48 RX / 47 TX** (DIP auf UART) | wie LIN | externer Transceiver, freie Pins selbst eintragen | Steckplatz, **31 TX / 32 RX** |
| Waveshare P4 rund 4" | Pins selbst eintragen (Buchsen noch nicht geprüft) | Pins selbst eintragen | externer Transceiver, freie Pins selbst eintragen | kein Steckplatz |
| Waveshare P4-WIFI6 ohne Display | 25 freie GPIOs an der Leiste – Pins selbst eintragen | wie LIN | externer Transceiver, freie Pins selbst eintragen | an der Leiste, **27 TX / 28 RX** (ab Werk aus) |
| Waveshare 7B | vorbelegt: UART-Leiste **15 RX / 16 TX** (Schalter auf UART) | dieselbe Leiste (Schalter auf RS485) – **nur eins von beiden** | eingebaut, **20 TX / 19 RX**, teilt sich die Pins mit USB | – |
| Waveshare 4.3B | keine freien Pins | Schraubklemme, **43 RX / 44 TX** vorbelegt | eingebaut, Schraubklemme, **15 TX / 16 RX** | – |
| Waveshare 7" 800 × 480 | keine freien Pins | vorbelegt **16 RX / 15 TX** | eingebaut, **20 TX / 19 RX**, teilt sich die Pins mit USB | – |
| CrowPanel Advance 7" (S3) | keine freien Pins | keine freien Pins | kein eingebauter Anschluss, keine freien Pins | Steckplatz vorhanden, noch nicht genutzt |
| CrowPanel 1,46" rund | vorbelegt: I²C-Buchse J36 **38 RX / 39 TX** | Anschluss 1 = J36 (**38/39**), Anschluss 2 = J34 (**44/43**) | externer Transceiver, freie Pins selbst eintragen | UART-Buchse J34 **44 RX / 43 TX** |
| Freenove 2,8" | Stecker „Expanded IO“ **GPIO 2/3** | „Expanded IO“ | externer Transceiver, freie Pins selbst eintragen | „Expanded IO“ **21 TX / 14 RX** |

## Gilt für alle Boards

- **Pegel:** Alle GPIOs haben **3,3 V**, wo nichts anderes steht – nie 5 V oder 12 V direkt anlegen. Die 5-V-Pins der
  Steckleisten sind nur zur Versorgung.
- **Startpins** (beim Einschalten nicht nach Masse ziehen): ESP32-S3 GPIO 0, 3, 45, 46; ESP32-P4 GPIO 34–38.
- **LIN** (Truma CP Plus, Alde) braucht immer einen **LIN-Transceiver** (TJA1020/TJA1021/MCP2025, z. B. [bei Amazon](https://link.amazon/B0iOdFabL)), **RS485** einen
  RS485-Wandler, **CAN** einen CAN-Transceiver (z. B. SN65HVD230, 3,3 V) – außer das Board hat ihn schon eingebaut.
- **Schnittstelle und Pins** für LIN, Hobby CI-BUS, Votronic, RS485 und CAN wählt man in der Weboberfläche; das Panel
  prüft, ob sie schon ein anderes Modul nutzt. Die Vorbelegung oben ist nur der Vorschlag.
- Verkabelung mit Bildern: [Kabelanschlüsse](Kabelanschluesse) · Sensoren an Satelliten: [Satelliten](Satelliten).
