# Fehlersuche und Wartung

### 🛠 Wartung und Diagnose

- **🩺 [Diagnose-Seite](Diagnose) (am einfachsten):** Gerät per USB anschließen, im Browser (Chrome/Edge) „Verbinden“
  und „Bericht erstellen“ – die Datei an ein Issue hängen. Dazu Log, Absturz-Erkennung, alle Befehle als Knöpfe,
  Bildschirmfoto und Bus-Mitschnitt. *(ab 0.2.65)*
- **Debug-Log (Fehlersuche):** in der Weboberfläche einschalten (Panel: Editor → Einstellungen → Info; Satelliten,
  Victron-Display, Zusatzdisplays: Karte „Fehlersuche“), **ab Werk aus**. Schreibt alle Meldungen der Firmware mit
  Uhrzeit mit, dazu alle 60 s Speicher, WLAN und Verbindungen (MQTT, Cerbo …) und beim Start den Grund des letzten
  Neustarts (Absturz, Watchdog, Spannungseinbruch). Mit SD-Karte (P4, Waveshare, CYD mit Kartenslot) als Dateien
  `log-NNNNN.txt` (je bis 1 MB, die letzten 10; Panel: `panel/logs`, CYD: `logs`), sonst die letzten 8–64 KB im
  Arbeitsspeicher. Ansehen, herunterladen und löschen direkt im Browser. Ausgeschaltet belegt er keinen Speicher.
  Panels schreiben ab 0.2.29 außerdem einmal gut eine Minute nach dem Start (bzw. nach dem Einschalten des Logs)
  die Speichertabelle der Startschritte und alle Tasks mit Stack-Reserve ins Log – wie die Befehle `boot` und `tasks`,
  nur ohne Kabel. Die Warnung „Interner RAM knapp“ steht höchstens einmal pro Minute im Log, bei einem neuen
  Tiefstwert sofort.
- **Funkmodul (P4):** Der Funkchip ESP32-C6 (WLAN/Bluetooth, ESP-Hosted) hat eine eigene Firmware. Passt sie nicht zur
  Panel-Firmware, zeigen Editor → Einstellungen → Info und das Panel unter Info den Stand und den Knopf **Funkmodul
  aktualisieren**: Das Panel lädt die passende Datei aus dem Internet und schreibt sie selbst (etwa eine Minute), danach
  Neustart. Ohne Internet: Datei als `c6.bin` auf die SD-Karte, Knopf „Aus SD-Datei“. Keine Automatik. Der Online-Flasher
  kann den Funkchip nicht erreichen (er hängt hinter dem P4 am SDIO-Bus).
- `tools/embed_web.py` packt bei jedem Build den Editor gzip-komprimiert in die Firmware.
- `tools/upload_wait.py` wartet vor dem Hochladen auf Enter (`PANEL_UPLOAD_NOWAIT=1` schaltet es ab).
- `pio run -e check-all` baut zur Probe eine Variante mit **allen** Modulen (nicht zum Hochladen gedacht).
- **32 statt 16 Netzwerk-Sockets (P4 und rundes Panel)**: Die veröffentlichten Firmware-Dateien kommen seit 0.2.8 aus den
  Umgebungen `crowpanel-p4-sock32` und `crowpanel-146-sock32` (eigene Projektordner `p4-sock32/` und
  `crowpanel146-sock32/`). Webserver, eingebauter MQTT-Broker, Tailscale, Home Assistant und UDP teilen sich den
  Socket-Vorrat; mit 16 hing der Webserver bei vielen Diensten gleichzeitig. Die Socket-Zahl steckt in den fertig
  übersetzten Framework-Bibliotheken, darum übersetzt der **erste Build** sie neu (**1–2 Stunden**, eigener Paketordner,
  die normalen Umgebungen bleiben unberührt). Beim P4 werden dabei die Versionen der Funkchip-Bausteine festgehalten
  (`tools/pin_components.py`, sonst kein WLAN). Außerdem liegen dort der Bluetooth-Host-Speicher und (P4) die
  Netzwerkpuffer im PSRAM, der Bluetooth-Host-Task hat mehr Stapel, das runde Panel erlaubt 5 statt 3 gleichzeitige
  Bluetooth-Verbindungen. Die Umgebungen `crowpanel-p4` und `crowpanel-146` (16 Sockets, 3–4 Minuten Build) bleiben als
  Rückfall. Am P4 getestet, am runden Panel noch nicht *(Beta)* – macht es Probleme, gehen wir auf 16 zurück.
- **Bluetooth und WLAN teilen sich die Antenne.** Der Dauerscan (Victron, Mopeka, Ruuvi …) lauscht deshalb nur 12–15 %
  der Zeit; neue Werte kommen etwa alle 5–10 s, die Kachel zeigt das Alter. Läuft keine Suche, hört das Panel nur noch
  auf die eingerichteten Geräte (Whitelist im Controller, bis 12 Geräte) – fremde Geräte auf dem Platz belasten es dann
  nicht mehr. Nach dem Start und alle 10 Minuten (falls ein Gerät fehlt) lauscht es eine Minute offen. Während der
  Editor oder die App benutzt wird, scannt der P4 sparsam weiter (5 %), die S3-Panels pausieren den Scan. *(Beta)*
- Nur nötig, wenn du Schriften, Icons oder den Editor änderst:

```sh
python3 tools/gen_icons.py     # Icons: lädt Phosphor-SVGs, rendert mit Chrome headless (oder node tools/gen_icons.js mit react-icons + sharp)
python3 tools/gen_fonts.py     # LVGL-Schriften aus Inter + Icons
python3 tools/build_editor.py  # web/editor.src.html -> web/editor.html
python3 tools/eagle_pins.py <schaltplan.sch>  # Pinbelegung aus einem Eagle-Schaltplan (z. B. neue CrowPanel-Revision)
```


#### 🐞 Fehler finden und melden

**1. Debug-Log einschalten** (siehe oben), den Fehler nachstellen und das Log im Browser herunterladen. Es zeigt auch,
warum das Panel zuletzt neu gestartet ist.

**Panel-Info-Kacheln** *(ab 0.2.63, Beta)*: Solange das Debug-Log an ist, liefert das Panel unter dem Gerät
**„Panel-Info“** eigene Werte für Kacheln und Regeln: **Laufzeit** (h), **Speicher frei (intern)**, **größter freier
Block (intern)**, **Tiefstwert frei seit Start (intern)**, **PSRAM frei** (KB), **WLAN-Signal** (dBm) und **Letzter
Neustart unerwartet** (an bei Absturz, Watchdog oder Spannungseinbruch; der Grund steht in der Unterzeile). So siehst
du die Stabilität direkt auf dem Display. Ist das Debug-Log aus, haben die Kacheln keine Werte (blass). Das Modul kostet
keinen zusätzlichen Speicher – es liest die Werte erst, wenn eine Kachel sie anzeigt.

**2. Serielle Konsole:** Panel mit dem USB-Kabel, über das auch geflasht wird, an den PC anschließen und ein Terminal mit
**115200 Baud** öffnen – z. B. den Serial Monitor von PlatformIO oder der Arduino IDE, PuTTY oder ein anderes
Terminalprogramm. Befehl eintippen, Enter drücken. Beim Öffnen des Ports kann das Panel neu starten, das ist normal.
Die Konsole zeigt alle Meldungen der Firmware live mit – auch dann, wenn das Display schwarz bleibt.

**Display oder Weboberfläche gehen nicht?** Dann das Debug-Log über die Konsole schalten: `log an` (bleibt auch nach
einem Neustart an), `log zeigen` gibt die letzten 8 KB aus, `log aus` schaltet es wieder ab. Mit SD-Karte liegen die
Dateien danach in `panel/logs` und lassen sich am PC lesen.

| Befehl | Was er zeigt bzw. tut |
|---|---|
| `help` | alle Befehle, die diese Firmware kennt |
| `debug` (auch `info`, `status`) | Firmware-Version, Laufzeit, **Grund des letzten Neustarts** (Absturz, Watchdog, Unterspannung), Speicher, WLAN mit Signalstärke und IP, MQTT, Verbindungen |
| `boot` | Speicherverbrauch beim Start, Schritt für Schritt |
| `tasks` | laufende Aufgaben mit ihrer Stapelreserve |
| `ramspur an`, dann `reboot`, nach etwa 1 min `ramspur` | nur ESP32-S3-Panels *(Beta)*: zeichnet **einen** Start auf und listet, wer wie viel internen Speicher belegt (Größe, Startschritt, Aufrufer) – für uns zur Fehlersuche, wenn der Speicher knapp ist. Ab Werk aus, schaltet sich nach dem einen Start selbst wieder ab; `ramspur aus` nimmt die Vormerkung zurück |
| `sockets` | belegte Netzwerkverbindungen |
| `ble` | zählt 20 Sekunden lang die Bluetooth-Geräte in der Nähe |
| `log`, `log an`, `log aus`, `log zeigen` | Debug-Log: Stand, ein-/ausschalten, die letzten 8 KB ausgeben |
| `rs485`, `can`, `can mit`, `can stop`, `dio`, `do 0 ein` | RS485, CAN und Ein-/Ausgänge (nur Boards und Firmwares mit diesen Modulen) |
| `votronic`, `hobby`, `hymer`, `vctl`, `rules` | Stand des jeweiligen Moduls |
| `touch` | rundes CrowPanel: 20 s lang Touch-Rohwerte |
| `lcd`, `lcd takt 14`, `lcd puffer 20`, `lcd sync pclk 0`, `lcd speichern`, `lcd zurück` | ESP32-S3-Panels (Waveshare, CrowPanel S3): Display-Timing ansehen und ohne neue Firmware ändern – der Pixeltakt wirkt sofort, Puffer und Flanken nach `lcd speichern` und Neustart; `lcd zurück` stellt die Vorgaben wieder her |
| `c6update`, `c6datei` | P4: Funkchip aus dem Internet bzw. von der SD-Karte aktualisieren |
| `screenshot` | Bildschirmfoto senden – abholen mit `tools/screenshot.py`, siehe [Werkzeuge](Werkzeuge) (ab 0.2.30) |
| `lin`, `lin assistent`, `lin mitschnitt`, `lin stop` | Truma CP Plus am LIN-Bus: Mitschnitt des Busses, siehe [LIN-Mitschnitt](Truma-LIN-Mitschnitt) (ab 0.2.41) |
| `zb …` | P4 mit Zigbee-Modul: Zigbee-Diagnose (`zb`, `zb list`, `zb diag` …) |
| `webpw` | Passwort der Weboberfläche auf `panelsat` zurücksetzen |
| `reboot` (`neustart`) | Neustart |

Satelliten, Victron-Display und Zusatzdisplays haben dafür in ihrer Weboberfläche die Karte „Fehlersuche“.

**3. Typische Fehlerbilder**

- **Display flackert oder zeigt Bildfehler** (vor allem Waveshare mit ESP32-S3):
  - Nur bei **niedriger Helligkeit**? Dann ist es das Hintergrundlicht – Helligkeit etwas höher stellen.
  - Nur auf Seiten mit **Hintergrundbild** oder vielen Kacheln? Der ESP32-S3 liest das Bild ständig aus dem PSRAM;
    viel gleichzeitige Arbeit (WLAN, Bluetooth, Bild) kann ihn kurz ausbremsen. Testweise ohne Hintergrundbild.
  - **Streifen, verschobenes Bild oder Neustarts** zusammen mit Flackern: oft die Stromversorgung – Netzteil mit
    5 V und mindestens 2 A, kurzes, gutes USB-Kabel. `debug` zeigt nach einem Neustart „Unterspannung“.
  - Bitte melden mit: Gerät und Platinenrevision, Firmware-Version, **Video** (Handy, gern in Zeitlupe), Helligkeit,
    betroffene Seite (mit/ohne Hintergrundbild) und der Ausgabe von `debug`.
  - **Selbst probieren** (ESP32-S3-Panels): `lcd` zeigt das Timing. `lcd takt 14` senkt den Pixeltakt sofort (Vorgabe
    16 MHz bzw. 7B 22,9 MHz) – wird es besser, mit `lcd speichern` behalten. Danach `lcd puffer 20` (mehr Puffer) und
    die Flanken (`lcd sync pclk 0`) ausprobieren, jeweils `lcd speichern` und `reboot`. Stimmt das Bild nicht mehr:
    `lcd zurück`. Bitte den Wert, der hilft, mit der Ausgabe von `lcd` melden.
- **Panel startet neu:** `debug` zeigt den Grund (Absturz, Watchdog, Unterspannung). Debug-Log einschalten und das Log
  mit dem Neustart mitschicken.
- **Gerät erscheint nicht oder Werte bleiben aus:** `ble` (ist das Gerät in Reichweite?), `debug` (WLAN-Signal in dBm,
  MQTT verbunden?).
- **Weboberfläche nicht erreichbar oder Passwort vergessen:** `debug` zeigt die IP-Adresse, `webpw` setzt das Passwort
  zurück.

**4. Fehler melden:** als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues). Bitte dabei:

- Gerät (Kürzel aus der Tabelle oben, z. B. `WS-S3-7B`) und Platinenrevision
- Firmware-Version (Editor → Einstellungen → Info oder `debug`)
- was passiert, was du erwartet hast und wie man es nachstellen kann
- bei Anzeigefehlern ein Foto oder Video
- das Debug-Log bzw. die Ausgabe von `debug` und `boot`

Vor dem Hochladen WLAN-Namen, IP-Adressen außerhalb des Heimnetzes und Zugangsdaten unkenntlich machen.

## ⚠ Bekannte Einschränkungen

| Problem | Stellschraube |
|---|---|
| Bild flackert/driftet | `LCD_PCLK_HZ` in `src/app_config.h` auf 21 oder 18 MHz senken |
| Touch gespiegelt/gedreht | `TOUCH_SWAP_XY`, `TOUCH_INVERT_X/Y` in `src/app_config.h` |
| Bounce-Buffer-Artefakte | `LCD_BOUNCE_BUFFER_PX` auf 0 setzen |
| Kein MQTT im Router-Modus | Am Nano „Allow External“ an? Läuft der Broker? Status steht unter **Info** |
| SD-Karte wird nicht erkannt | FAT32/exFAT formatieren, Panel neu starten; notfalls `SD_FREQ_KHZ` senken |
| Panel startet bei großen Zigbee-Netzen neu | Log über „UART“ ansehen; „Interner RAM knapp“ zeigt, wo es eng wird |
| Kein Log am PC | Kabel an die Buchse **„UART“**, nicht an „USB“ |
| Umlaute fehlen | `python3 tools/gen_fonts.py` erneut ausführen |
| `IncompatiblePlatform … 6.2.0-post.1` | Im PlatformIO-Python `pioarduino==6.2.0` installieren (pioarduino-Issue #563) |
| `whitespace character in project paths` | Projekt in einen Pfad ohne Leerzeichen legen |

- Die Platine meldet nicht, ob USB-Strom anliegt – die Anzeige „USB / Akku“ ist eine Schätzung aus dem
  Spannungsverlauf. Einen Uhrenchip hat die 7B nicht; ohne Internet geht die Zeit bei Stromausfall verloren.
- Die UART-Stiftleiste der 7B teilt sich die Schnittstelle mit RS485 (Umschalter auf der Platine).
