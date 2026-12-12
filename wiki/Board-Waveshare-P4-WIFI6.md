# Waveshare ESP32-P4-WIFI6 (ohne Display)

Kürzel **WS-P4-WIFI6** · Stand: ***Beta*, noch nicht an echter Hardware getestet** (ab 0.2.38) · Firmware
`waveshare-p4-wifi6` (Chip-Revision v3.x) bzw. `waveshare-p4-wifi6-r1` (ältere Chips v1.x), im
[Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) **ein** Eintrag „Waveshare ESP32-P4-WIFI6 ohne
Display (Beta)“ mit der Auswahl **Chip Rev. 3** / **Chip Rev. < 3** · Bezugsquelle: [bei Amazon](https://link.amazon/B0geiYITl) · Hersteller-Seite:
[docs.waveshare.com/ESP32-P4-WIFI6](https://docs.waveshare.com/ESP32-P4-WIFI6)

[← Board-Infos](Board-Infos)

## Steckbrief

| | |
|---|---|
| Chip | ESP32-P4 mit Funkchip ESP32-C6 (WLAN 6, BLE 5) |
| Speicher | 32 MB PSRAM, 32 MB Flash |
| Bauform | Pico-Format, 2 × 20 Stiftleiste, USB-C (CH343, Konsole und Flashen) |
| Display | **keins** – MIPI-DSI-/Kamera-Stecker bleiben ungenutzt |
| Weiteres | microSD, Ton-Codec ES8311 mit Verstärker (noch nicht genutzt), Taste BOOT |

**Ein Panel ohne Bildschirm:** Die Oberfläche läuft unsichtbar weiter. Bedient wird über die **Weboberfläche** (Editor
und Live-Ansicht), die **App „S.O.C. Live“**, **Home Assistant** und **Zusatzdisplays** (z. B. das runde 1,46" oder ein
CYD) – die Kachel-Verteilung auf Zusatzdisplays geht wie bei jedem Panel. Alles andere kann es wie ein P4-Panel:
Bluetooth-Geräte, Victron, Zigbee-Modul, Regeln, Tailscale, Satelliten, RS485, CAN, LIN …

Dazu **Schalter am Kabel** und **Sensoren am Kabel** direkt an der Stiftleiste – Relais, Dimmer, Farblichter,
74HC595-Relaisplatinen, Klima-/Strom-/Tanksensoren, Kontakte. Siehe [Sensoren](Sensoren#schalter-am-kabel-direkt-am-panel-ab-0238-beta-ungetestet).

## Einrichten

1. Im [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) das Board wählen, die **Chip-Revision**
   auswählen und **„Komplett (neu einrichten)“** aufspielen. Welche Revision drin ist, zeigt der Flasher bzw. `esptool`
   beim Verbinden („Chip is ESP32-P4 (revision v3.1)“ = Rev. 3, „v1.0“/„v1.3“ = Rev. < 3). Startet die eine Datei nicht,
   die andere nehmen.
2. Das Board öffnet ein eigenes WLAN **„SOC-Panel-XXXX“**, Passwort **`panelsat`**. Mit dem Handy verbinden – die
   Einrichtungsseite öffnet sich von selbst, sonst **http://4.3.2.1** aufrufen.
3. Zugangspasswort für die Weboberfläche festlegen (ab Werk `panelsat`), Camp-WLAN eintragen. Danach ist das Board
   unter seiner Adresse im Camp-WLAN erreichbar.

### Wo finde ich das Board danach?

Ohne Display zeigt das Board seine Adresse nicht an. So findet man es im Camp-WLAN:

- **http://soc-panel.local** im Browser (bzw. der eigene Gerätename + `.local`, falls geändert) – klappt an PC, Mac,
  iPhone und den meisten Android-Handys.
- In der **Geräteliste des Routers** nach „soc-panel“ suchen (z. B. FRITZ!Box: Heimnetz → Netzwerk) und die Adresse
  dort ablesen. Tipp: im Router „immer dieselbe IP-Adresse zuweisen“ einschalten.
- Über das **USB-Kabel** (nächster Abschnitt): der Befehl `wifi` zeigt die Adresse.
- Findet man es gar nicht: 3-mal schnell aus- und einschalten – dann ist das eigene WLAN „SOC-Panel-…“ wieder da
  (**http://4.3.2.1**).

### WLAN über das USB-Kabel einrichten *(ab 0.2.38, Beta)*

Wer kein Handy zur Hand hat oder das Camp-WLAN ändern will, kann das WLAN auch über die serielle Konsole einrichten:
Board per **USB-C** an den PC, ein serielles Terminal öffnen (z. B. der Monitor in VS Code/PlatformIO, PuTTY, Arduino
Serial Monitor) mit **115200 Baud**, Zeilenende „Neue Zeile“. Dann eintippen:

| Befehl | Wirkung |
|---|---|
| `wifi` | Stand: Betriebsart, eingetragenes WLAN, verbunden?, **IP-Adresse**, Signal, eigenes WLAN, Adresse der Weboberfläche |
| `wifi scan` | WLAN-Netze in der Nähe auflisten (Name, Signal, gesichert/offen) |
| `wifi MeinWLAN geheim123` | mit dem WLAN „MeinWLAN“ und Passwort „geheim123“ verbinden |
| `wifi "Mein WLAN" geheim123` | WLAN-Name mit Leerzeichen in Anführungszeichen setzen |
| `wifi MeinWLAN` | offenes WLAN ohne Passwort |
| `wifi delete` | eingetragenes WLAN löschen |
| `wifi ?` | diese Hilfe |

Groß-/Kleinschreibung von Name und Passwort bleibt erhalten; das Passwort wird nie angezeigt. Nach ein paar Sekunden
mit `wifi` nachsehen, ob die Verbindung steht und welche Adresse das Board bekommen hat. Den Befehl gibt es in allen
Panels, nicht nur in diesem.

> Hinweis: Manche Terminals starten das Board beim Öffnen neu (DTR/RTS). Das schadet nicht – kurz warten, dann tippen.

**WLAN lässt sich bei diesem Gerät nicht ausschalten** (ohne Display käme man sonst nie wieder heran). Ist das
Camp-WLAN 3 Minuten nicht erreichbar, geht das eigene WLAN von selbst wieder an.

**Zurücksetzen ohne Display:**

| Was | Wirkung |
|---|---|
| **3-mal** schnell hintereinander aus- und einschalten (jeweils kürzer als 10 s laufen lassen) | eigenes WLAN „SOC-Panel-…“ sofort an |
| **5-mal** schnell hintereinander aus- und einschalten | Zugangspasswort und Passwort des eigenen WLANs zurück auf `panelsat`, Camp-WLAN vergessen |
| Taste **BOOT** im Betrieb **3 s** halten | eigenes WLAN sofort an |
| Taste **BOOT** im Betrieb **10 s** halten | wie 5-mal, danach Neustart |

Kacheln, Geräte, Regeln und alle anderen Einstellungen bleiben dabei erhalten.

## Von der Firmware belegt

| Funktion | GPIO | Hinweis |
|---|---|---|
| Funkchip ESP32-C6 (SDIO) | CLK **18**, CMD **19**, D0–D3 **14–17**, Reset **54** | wie beim Waveshare 4C |
| Funkchip ESP32-C6, weitere Leitung | **6** | fest verdrahtet |
| microSD (SDMMC) | CMD **44**, CLK **43**, D0 **39** (D1–D3 **40–42**), Strom **45** | Versorgung über LDO4 |
| Ton ES8311 + Verstärker | **9–13**, **53** | noch nicht genutzt, aber fest verdrahtet |
| 32-kHz-Quarz | **0**, **1** | |
| Taste BOOT | **35** | Startpin; im Betrieb zum Zurücksetzen (siehe oben) |
| Konsole UART0 (USB-C über CH343) | **37** TX, **38** RX | |
| I²C des Boards | SDA **7**, SCL **8** (an der Leiste) | Bus für I²C-Sensoren (SDA/SCL in der Weboberfläche leer lassen); weitere I²C-Geräte dürfen mit an den Bus |

## Frei belegbare Pins an der Leiste

25 GPIOs an der Stiftleiste plus zwei Lötpunkte auf der Unterseite. Alle Pins **3,3 V** – nie 5 V oder 12 V direkt
anlegen. Jeder Pin kann Ein- oder Ausgang sein; Analogeingänge (ADC) nur an den markierten Pins.

| GPIO | Seite | ADC | Beim Einschalten | Hinweis |
|---|---|---|---|---|
| **2** | links | – | ⚠ **High** (schwacher Pull-up) | JTAG MTCK |
| **3** | links | – | offen | JTAG MTDI |
| **4** | links | – | offen | JTAG MTMS |
| **5** | links | – | offen | JTAG MTDO |
| **20** | rechts | ✔ (ADC1) | offen | |
| **21** | rechts | ✔ (ADC1) | offen | |
| **22** | rechts | ✔ (ADC1) | offen | |
| **23** | rechts | ✔ (ADC1) | offen | |
| **24** | links | – | offen | USB D− des P4 – besser zuletzt nehmen |
| **25** | links | – | ⚠ **High** (USB-Pull-up) | USB D+ des P4 – besser zuletzt nehmen |
| **26** | rechts | – | offen | |
| **27** | rechts | – | offen | **Zigbee-Modul TX** (wenn Zigbee eingeschaltet) |
| **28** | links | – | offen | **Zigbee-Modul RX** (wenn Zigbee eingeschaltet) |
| **29** | links | – | offen | |
| **30** | links | – | offen | |
| **31** | links | – | offen | |
| **32** | rechts | – | offen | |
| **33** | rechts | – | offen | |
| **46** | rechts | – | offen | |
| **47** | rechts | – | offen | |
| **48** | rechts | – | offen | |
| **49** | links | ✔ (ADC2) | offen | |
| **50** | links | ✔ (ADC2) | offen | |
| **51** | links | ✔ (ADC2) | offen | |
| **52** | links | ✔ (ADC2) | offen | |
| **34** | Lötpunkt unten | – | ⚠ **Startpin** | beim Einschalten nicht nach Masse/High ziehen |
| **36** | Lötpunkt unten | – | ⚠ **Startpin** | beim Einschalten nicht nach Masse/High ziehen |

„Links/rechts“ = Seite der Stiftleiste laut Platinenaufdruck – vor dem Löten am eigenen Board nachsehen.
Die Weboberfläche zeigt dieselbe Liste in der Pin-Auswahl („Schalter am Kabel“) mit ⚠ und markiert Pins, die schon ein
anderes Modul nutzt. Das Panel lässt **keinen Pin doppelt** vergeben (Schalter, Sensoren, Zigbee, RS485, CAN, LIN, GPS,
Modem, Meshtastic, CC1101, Hobby, Votronic).

### Was passiert beim Einschalten? (unbestimmte Zustände)

Bis die Firmware startet und die Pins setzt, vergehen nach dem Einschalten **etwa 1–2 Sekunden** (geschätzt, nicht
gemessen). In dieser Zeit gilt laut **ESP32-P4-Datenblatt** (Tabelle „Pin-Übersicht“, Spalte „Reset“):

- **Fast alle Pins sind hochohmig („offen“, ohne Pull-up/-down).** Ein angeschlossener Eingang – etwa ein Relaismodul
  oder ein MOSFET – sieht dann einen **unbestimmten Pegel** und kann kurz schalten oder flackern.
- **GPIO 2** hat ab Werk einen **schwachen Pull-up** (JTAG) → liegt beim Start auf **High**.
- **GPIO 25** hat den **Pull-up des USB-Anschlusses** (D+) → liegt beim Start auf **High**.
- **GPIO 34 und 36** sind **Startpins** (Strapping): Ein fester Pegel beim Einschalten kann den Chip in einen anderen
  Startmodus bringen. Nur verwenden, wenn die angeschlossene Schaltung beim Einschalten nichts zieht.
- **GPIO 46–48** hängen laut Schaltplan an einer eigenen Versorgungsschiene des Chips (VDD_IO_5) – vermutlich wie die
  anderen 3,3 V, **nicht nachgemessen**.

**Empfehlungen:**

- Für **Relais, Pumpen, Heizungen** Pins **ohne ⚠** nehmen und einen **Pull-down (10 kΩ nach GND)** einlöten bzw. bei
  „aktiv Low“-Relaismodulen einen **Pull-up nach 3,3 V** – dann bleibt das Relais beim Start sicher aus.
- Relaismodule mit Optokoppler und festem Eingang (eingebauter Widerstand) sind die einfachste Lösung.
- Relaisplatinen mit **74HC595**: den **OE**-Pin anschließen und mit **Pull-up nach 3,3 V** versehen – dann bleiben alle
  Relais aus, bis die Firmware sie gesetzt hat.
- **GPIO 2 und 25** nur für Dinge, die beim Start kurz „High“ vertragen (Eingänge, LEDs).
- Der **Zustand nach dem Start** ist je Schalter einstellbar: aus (ab Werk), an oder wie zuletzt.

## Zigbee-Funkmodul

Das ESP32-H2-Funkmodul lässt sich an die Leiste hängen: **GPIO 27 → RX des Moduls**, **GPIO 28 ← TX des Moduls**,
dazu 3,3 V und GND. Ab Werk ist Zigbee **aus**, damit 27/28 frei bleiben – einschalten in der Weboberfläche unter
**Einstellungen → Zigbee**. Sind 27/28 schon von Schaltern/Sensoren belegt, meldet das Panel das und schaltet nicht ein.
Die Pins sind fest (Firmware), Einzelheiten unter [Zigbee](Zigbee).

## Für eigene Geräte

- **LIN** (Truma/Alde), **RS485**, **CAN** *(Beta)*, **GPS**, **Modem**, **Meshtastic**: Transceiver bzw. Modul an
  freie Pins, Pins in der Weboberfläche eintragen. Keine Vorbelegung.
- **I²C-Sensoren** an SDA 7 / SCL 8 – SDA/SCL in der Weboberfläche leer lassen.
- **Ton:** der ES8311-Codec ist verbaut, wird aber noch nicht angesteuert.
- **PWM:** bis zu **8** Dimmer-/Farblichtkanäle zusammen (LEDC des P4; kein Hintergrundlicht, das einen braucht).

## Noch nicht an Panels (nur am Satelliten)

IR-Sender/-Lernen, Ersatz für das Bedienteil der Trumatic C und der SmartShunt-Satellit gibt es bisher nur als
Satellit.

## Rückmeldung

Das Board ist **ungetestet**. Bitte alles als [GitHub-Issue](https://github.com/cyclemat/simple-open-camper/issues)
melden – besonders, ob es startet, welche Chip-Revision es hat, WLAN/Bluetooth, SD-Karte und wie sich die Pins beim
Einschalten wirklich verhalten.

Quellen: Waveshare-Schaltplan ESP32-P4-WIFI6, ESP32-P4-Datenblatt und Technisches Referenzhandbuch (Espressif).
