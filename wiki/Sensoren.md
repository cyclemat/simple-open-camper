# 📡 Sensoren

**Einstellungen → Sensoren** am Panel · Reiter **Sensoren** im Editor

## Bedienung

- **Sensoren → Sensoren suchen** (am Panel) bzw. im Editor die **[Bluetooth-Suche](Bluetooth-Suche)**, gefundenen Sensor
  hinzufügen, Kachel aufs Panel ziehen.
- Verschlüsselte Sensoren: Schlüssel ins Feld **PIN / Passwort** eintragen.
- Die meisten Sensoren senden offen – das Panel hört nur mit, die App des Herstellers bleibt nutzbar.

## Unterstützte Geräte

| Gerät | Anbindung | Stand |
|---|---|---|
| [BTHome](Sensor-BTHome) (Shelly BLU, Xiaomi mit pvvx …) | Bluetooth, nur mithören | Beta, ungetestet |
| [Ruuvi und SwitchBot](Sensor-Ruuvi-SwitchBot) | Bluetooth, nur mithören | Beta, ungetestet |
| [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) (Govee, Inkbird, Xiaomi mit Bindkey, BM2, Junctek, LevelMate, Xantrex, SkyRC, Berger/HY) | Bluetooth | Beta, ungetestet |
| [Thetford iNDUS](Sensor-Thetford-iNDUS) | Bluetooth, kurze Verbindung | Beta, ungetestet |
| [Simarine STRx-Tanksensoren](Gas-Simarine) | Bluetooth, nur mithören | STR1 getestet, STR2/STR3 Beta |

## Sensoren am Kabel direkt am Panel *(ab 0.2.35, Beta, ungetestet)*

Dieselben Sensoren wie am Satelliten lassen sich auch direkt ans Panel hängen: **Einstellungen → Sensoren → Sensoren am
Kabel** → „+ Sensor“ (bis zu **16 Sensoren**, ab 0.2.36; vorher 8). Jeder Wert erscheint als eigenes Gerät unter
„Sensoren“ (Kacheln, Regeln, Home Assistant). Ab Werk ist kein Sensor eingerichtet; gemessen wird erst, wenn einer
eingetragen ist.

| Typ | Anschluss |
|---|---|
| Klima: BME280/BMP280, SHT3x/4x (auch SHT31-D), AHT20/AHT25/AHT30, SCD40/41 (CO₂) | I²C |
| **BME680** (Temperatur, Feuchte, Druck, Gaswiderstand – ohne Bosch-IAQ-Index) · **AGS10** (Luftqualität TVOC, braucht eigene I²C-Pins, Bus dann 10 kHz) · **BH1750 / GY-302** (Helligkeit in lx) *(ab 0.2.36)* | I²C |
| Strom: INA219/INA226 · genaue Spannungen: ADS1115 | I²C |
| **MPU-6050** (Neigung für die [Wasserwaage](Wasserwaage)) | I²C |
| **Uhrenmodul DS3231 / DS1307** – behält die Uhrzeit ohne Internet und ohne Strom *(ab 0.2.41)*, siehe [unten](#uhrenmodul-ds3231--ds1307-ab-0241-beta-ungetestet) | I²C |
| DHT22 · HX711-Wägezelle · Durchfluss (YF-S201) | GPIO |
| **DS18B20**-Temperaturfühler (bis 4 an einem Pin, 4,7 kΩ an 3,3 V) | GPIO (1-Wire) |
| **Analogeingang** (Spannung, über zwei Punkte frei umrechnen, eigene Einheit) | Analog-Pin |
| Tank: Ultraschall, Schwimmer mit Widerstandsgeber, Schwimmerschalter | GPIO / Analog-Pin |
| **Tank: Sonden** – Stangen je GPIO, kontaktlose XKC-Y25 oder Widerstandsleiter an einem Analog-Pin (alle 60 s gemessen) | GPIO / Analog-Pin |
| **Kontakt / Eingang** – Tür, Fenster, Schalter, Taster gegen GND (Anzeige „zu/offen“ oder „an/aus“), auch Touch-Taster **TTP223** (Pull-up aus, „Umkehren“ an). Spannungen wie 12 V nur über Optokoppler! | GPIO |

- **CrowPanel P4:** I²C-Sensoren an den I²C-Stecker **J13** (HY2.0: 1 SCL, 2 SDA, 3 3,3 V, 4 GND) – SDA/SCL leer lassen.
  Oder eigene Pins eintragen (zweiter Bus).
- **S3-Panels:** I²C an zwei freien GPIOs. Welche Pins frei sind, steht auf der Wiki-Seite des Boards – belegte Pins von
  Display, Touch, SD-Karte oder Funkchip stören das Panel.
- Nicht im runden 1,46″, im Freenove 2,8″ und in den Victron-Ausgaben (dort kein Platz bzw. keine freien Pins).

### Uhrenmodul DS3231 / DS1307 *(ab 0.2.41, Beta, ungetestet)*

Ohne Internet kennt das Panel die Uhrzeit nach einem Stromausfall nicht mehr – außer die Platine hat einen eingebauten
Uhrenchip (CrowPanel P4, Waveshare 7B). Für alle anderen gibt es das günstige **Uhrenmodul mit Knopfzelle**:

1. Modul an **VCC (3,3 V), GND, SDA, SCL** – an dieselben I²C-Pins wie die anderen Sensoren (CrowPanel P4: Stecker J13).
2. Einschalten: **am Display** unter Einstellungen → Anzeige → Uhrzeit → **„Uhrenmodul DS3231 / DS1307 (I²C)“** oder
   **in der Weboberfläche** unter Sensoren → „+ Sensor“ → Typ **Uhrenmodul**. Dort auch **Baustein** wählen:
   **DS3231** (z. B. ZS-042, genau, misst nebenbei die Temperatur) oder **DS1307** (Tiny RTC, ungenauer).
   Ohne passende I²C-Pins meldet das Panel, dass sie fehlen (S3-Panels: Pins in der Weboberfläche eintragen).
3. Fertig: Stellt sich die Uhr (Internet, Browser, von Hand, GPS), schreibt das Panel die Zeit ins Modul. Nach einem
   Neustart ohne Internet übernimmt es die Zeit daraus – unter Uhrzeit steht dann „(Uhrenmodul)“.

- Adresse **0x68**. Ein **MPU-6050** hat dieselbe Adresse – der muss dann auf **0x69** (AD0 an 3,3 V).
- Ein **eingebauter Uhrenchip hat Vorrang**; das Modul wird trotzdem mitgestellt.
- Stand die Uhr im Modul (Knopfzelle leer oder nie gestellt), stellt das Panel sie, sobald es die Uhrzeit kennt.
- **ZS-042:** lädt die Knopfzelle über Diode und 200-Ω-Widerstand. Mit einer normalen **CR2032** (nicht aufladbar)
  Diode oder Widerstand auslöten bzw. eine LIR2032 einsetzen.
- Am Satelliten geht es genauso (Typ in dessen Weboberfläche, wenn im Build eingeschaltet – ab Werk nur im Panel);
  Satelliten bekommen die Zeit aber ohnehin vom Panel.

### Wassertank über den Durchflusszähler *(ab 0.2.40, Beta, ungetestet)*

Der Durchflusszähler (YF-S201) kann zusätzlich den **Inhalt eines Wassertanks herunterzählen** – praktisch, wenn der
Tank keinen Füllstandsgeber hat. Den Zähler in die Leitung **hinter** dem Tank (zur Pumpe) setzen.

1. Einstellungen → Sensoren → Durchfluss: **Tankgröße** in Litern eintragen und speichern (0 = nur zählen wie bisher).
2. Es erscheint eine **Tank-Kachel** (Name des Sensors bzw. „Wassertank“) mit Prozent und „62,0 von 100 l“.
3. Nach dem Befüllen **„Tank voll“**, beim Nachfüllen mit dem Kanister **„Nachgefüllt …“** (Liter eingeben), zum
   Korrigieren **„Inhalt …“**. Die Knöpfe gibt es in der Weboberfläche und am Display.

**Verbrauch heute und Durchfluss live** *(ab 0.2.41, Beta)*: Die Impulse zählt der Zähler laufend; ausgewertet wird
jede Sekunde – der Durchfluss (l/min) ist damit fast live (Mittel über 2 s). Neu ist der Wert **„Verbrauch heute“** als
eigene Kachel (um Mitternacht beginnt er bei 0, der Vortag steht im Fenster als „Verbrauch gestern“). Der Tageswechsel
braucht die Uhrzeit – das Panel holt sie aus dem Internet (bzw. dem eingebauten Uhrenchip mancher Boards), Satelliten
bekommen sie ab 0.2.41 vom Panel; beides wird jede Minute gesichert und übersteht einen Neustart.

**Am Display:** Tank-, Verbrauchs- oder Durchfluss-Kachel antippen. Das Fenster zeigt Tankinhalt, Verbrauch heute,
gestern und gesamt, Durchfluss und Impulse je Liter. Dort lassen sich auch die **Tankgröße eingeben** (0 = kein Tank), der **Verbrauch auf 0**
setzen und die **Impulse je Liter** abgleichen (genau 10 l in einen Messbecher zapfen: neu = alt × gezählte Liter ÷ 10).

Geht am Panel und am Satelliten (dort in dessen Weboberfläche; am Panel-Display über MQTT/UDP/RS485, nicht über
Bluetooth). Der Inhalt wird jede Minute gesichert. Genauigkeit hängt am Zähler: „Impulse je Liter“ mit einem
Messbecher abgleichen.

### Lüfter (PC-Lüfter, temperaturgesteuert) *(ab 0.2.60, Beta, ungetestet)*

Typisch im Wohnwagen: Hinter dem **Absorber-Kühlschrank** staut sich im Sommer die Wärme, der Kühlschrank kühlt dann
kaum noch. Ein oder zwei **PC-Lüfter (12 V)** im Lüftungsgitter helfen – der Lüfter-Typ regelt sie nach einer
Temperatur, misst die Drehzahl und zeigt alles im Hauptpanel.

**Ab Werk ein ab 30 °C, voll ab 39 °C** – warum so früh, steht unten unter „Absorber-Kühlschrank“.

**Wo:** am **Satelliten** (Weboberfläche → Weitere Sensoren → „+ Sensor“ → Typ „Lüfter“) oder direkt am **Panel**
(Einstellungen → Sensoren → Sensoren am Kabel). Der Lüfter regelt **dort, wo er angeschlossen ist, selbst** – auch
wenn das Panel aus ist oder das WLAN fehlt (Satelliten haben keine Regeln, darum steckt die Regelung im Sensor).

**Einstellungen:**

| Feld | Bedeutung |
|---|---|
| Art | 4-polig (PWM-Ader), 3-polig oder 2-polig (beide über MOSFET) |
| Steuerung (PWM) an GPIO | 4-polig: blaue Ader; 3-/2-polig: Gate des MOSFET |
| Tacho an GPIO | Drehzahl (4- und 3-polig, leer = keiner) |
| Regeln nach Temperatur | Satellit: ein eigener Temperaturfühler (DS18B20, BME280 …); Panel: jede Temperatur im Panel |
| Ein ab / Volle Leistung ab | ab Werk 30 °C / 39 °C – dazwischen steigt die Leistung gleichmäßig; aus unter „Ein ab“ − 2 K |
| Mindestleistung | kleinste Leistung, wenn er läuft (4-polig 20 %, 3-/2-polig 40 %) |
| Anlaufzeit | so viele Sekunden erst volle Leistung, damit der Lüfter sicher anläuft (3-/2-polig 2 s) |
| PWM-Frequenz | 3-/2-polig: 25 kHz (leise) oder 100 Hz (für einfache MOSFET-Stufen) – 4-polig immer 25 kHz |
| Ausgang umkehren | wenn ein Transistor/Optokoppler das Signal umdreht |

**Anschluss 4-polig:** Gelb 12 V, Schwarz GND, **Blau (PWM)** direkt an den Steuer-GPIO, **Grün (Tacho)** an den
Tacho-GPIO mit **10 kΩ nach 3,3 V**. GND von Lüfter-Netzteil und ESP32 verbinden. Der Lüfter hängt dauernd an 12 V;
viele 4-polige Lüfter drehen bei 0 % noch langsam weiter (so gebaut).

![Lüfter 4-polig am Satelliten](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_4pol.svg)

**Anschluss 3-/2-polig:** **Logic-Level-MOSFET** (z. B. IRLZ44N, AO3400 – schaltet sicher mit 3,3 V) in der
**Minusleitung** des Lüfters: Source an GND, Drain an Schwarz, Gate über **100 Ω** an den Steuer-GPIO und **10 kΩ**
nach GND. **Freilaufdiode** (z. B. 1N5819) über den Lüfter (Kathode an +12 V). 3-polig: Tacho (Gelb/Grün) über
**1 kΩ** an den Tacho-GPIO, **10 kΩ nach 3,3 V**. Weil der MOSFET den Lüfter zerhackt, misst der Satellit die Drehzahl
alle 10 s in einem kurzen Fenster mit voller Leistung (0,3 s) – das hört man kaum.

![Lüfter 3-polig mit MOSFET](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_3pol.svg)

![Lüfter 2-polig mit MOSFET](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_2pol.svg)

**Im Panel** erscheinen je Lüfter:
- **Lüfter** – Schalter mit Leistung (dimmbar). Einstellen oder Ausschalten = **von Hand** (bleibt so, auch nach
  einem Neustart).
- **Lüfter Automatik** – wieder einschalten = der Lüfter regelt wieder nach der Temperatur.
- **Drehzahl** (U/min, mit Tacho), **Leistung** (%) und **Temperatur** als Werte.
- **Lüfter Störung** (mit Tacho): an, wenn der Lüfter 10 s lang bei Leistung > 0 nicht dreht. Er versucht dann alle
  30 s neu anzulaufen.

Fehlt die Temperatur länger als 1 min (Fühler ab, Satellit nicht erreichbar), läuft der Lüfter **voll** – lieber laut
als ein warmer Kühlschrank. Den Typ gibt es im Build als Schalter `fan` (`satellite/platformio.ini`, Abschnitt
`[sensors]`) bzw. `SENS_FAN`; ab Werk ist kein Lüfter eingerichtet.

#### Absorber-Kühlschrank: warum der Lüfter hilft

![Lüfter am Absorber-Kühlschrank](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_luefter_kuehlschrank.svg)

##### So funktioniert er

- Ein Heizelement (Gasflamme oder Heizstab) treibt ein Gemisch aus **Ammoniak, Wasser und Wasserstoff** durch die Rohre
  an der Rückseite. Es gibt keinen Kompressor und keine beweglichen Teile, darum läuft er lautlos.
- Die Wärme aus dem Innenraum **und** die Heizwärme müssen hinten oben am **Kondensator** (Kühlrippen) und am
  **Absorber** an die Luft abgegeben werden.
- Darum kühlt er nur so gut, wie die Luft hinter ihm die Wärme abtransportiert. **Je wärmer die Luft an den
  Kühlrippen, desto schlechter kühlt er** – oberhalb einer gewissen Temperatur kaum noch.

##### Warum er im Sommer schwächelt

- Kühlschränke sind für eine **Klimaklasse** gebaut: **N** bis etwa **32 °C**, **ST** bis etwa **38 °C**, **T** bis
  etwa **43 °C** Umgebungstemperatur. Viele Wohnwagen-Kühlschränke sind N oder ST.
- Hinter dem Kühlschrank ist es deutlich wärmer als im Raum: Heizwärme, Sonne auf der Wand, schlechter Luftzug. Steht
  die Luft dort bei 40–50 °C, schafft er die Innentemperatur nicht mehr – der Inhalt wird warm, obwohl er „läuft“.
- **Sonne auf der Kühlschrankseite** verschlimmert das stark. Wenn möglich, das Fahrzeug so stellen, dass die
  Lüftungsgitter im Schatten liegen.

##### Belüftung: der Kaminzug

- Ab Werk gibt es ein **unteres Gitter** (kühle Luft rein) und ein **oberes Gitter** (warme Luft raus) bzw. einen
  Dachkamin. Die warme Luft steigt hinter dem Kühlschrank von selbst nach oben – das ist der **Kaminzug**.
- Der Luftweg muss frei sein: nichts hinter den Kühlschrank stopfen, Dämmung nicht in den Schacht, Spalt zwischen
  Gerät und Wand nicht zubauen. Lücken neben oder über dem Gerät, durch die die Luft am Kondensator vorbeiströmt, mit
  Blech oder Dämmstreifen schließen – die Luft soll **durch die Kühlrippen** strömen.
- **Lüfter** helfen, wenn der Kaminzug nicht reicht. Am besten ins **obere** Gitter bzw. direkt über den Kondensator,
  **nach außen blasend**: Sie helfen dem Kaminzug statt gegen ihn zu arbeiten. Meist reichen ein oder zwei
  12-V-PC-Lüfter (80–120 mm).
- **Früh einschalten:** nicht erst bei 50 °C, sondern schon ab etwa **30 °C** hinter dem Gerät, volle Leistung bei
  etwa **39 °C**. So wird es gar nicht erst heiß. Genau das macht der Lüfter hier ab Werk.
- **Fühler** in den Luftstrom hinter dem Kühlschrank, oberhalb des Kondensators – nicht direkt an die Kühlrippen und
  nicht in die Nähe des Brenner-Kamins (dort misst er die Abgaswärme, nicht die Luft).

##### Weitere Tipps aus der Praxis

- **Waagerecht stehen:** Ein Absorber braucht eine fast waagerechte Lage (je nach Gerät etwa ±3°, neuere bis ±6°).
  Steht er lange schief, kühlt er schlecht oder gar nicht. Die **[Wasserwaage](Wasserwaage)** hilft beim Ausrichten.
- **Vorkühlen:** am Tag vor der Fahrt an 230 V einschalten und erst dann mit **schon kalten** Lebensmitteln
  befüllen. Ein Absorber braucht Stunden, um warmen Inhalt herunterzukühlen.
- **Nicht zu voll packen:** Die Luft im Innenraum muss an den Kühlrippen innen vorbeikommen.
- **12 V nur während der Fahrt:** Der 12-V-Betrieb hat keine Regelung und braucht viel Strom (oft 8–15 A). Im Stand
  auf Gas oder 230 V umschalten.
- **Winter:** Unter etwa 8–10 °C außen die **Winterabdeckungen** auf die Gitter setzen, sonst wird der Kondensator zu
  kalt und das Gefrierfach taut. Im Sommer die Abdeckungen unbedingt abnehmen.
- **Türdichtung** prüfen (ein Blatt Papier einklemmen – es sollte sich nur schwer herausziehen lassen) und das Gerät
  regelmäßig abtauen: Eis an den Innenrippen isoliert.
- **Gasbetrieb:** Brenner und Kamin verrußen mit der Zeit und die Flamme wird schwächer – Wartung gehört in
  Fachhände.

Diese Hinweise sind allgemeines Praxiswissen. Maßgeblich ist immer die Anleitung des Kühlschrank- bzw.
Fahrzeugherstellers (Lüftungsquerschnitte, zulässige Neigung, Winterabdeckung).

### Zusätzliche serielle Schnittstellen: SC16IS752 *(ab 0.2.36, Beta, ungetestet)*

Zu wenig UARTs? Ein **SC16IS752** am selben I²C-Bus bringt zwei weitere – bis zu **5 Bausteine = 10 UARTs**
(UART 10–19). Einrichten unter **Sensoren am Kabel** → „+ SC16IS752“: Adresse und Quarz eintragen, speichern. Danach
gibt es bei **GPS**, **Votronic (Kabel)** und **RS485** in der Auswahl „Schnittstelle“ zusätzlich UART 10–19. Die
eingebauten UARTs bleiben wie bisher nutzbar.

| Baustein | Kanal A | Kanal B |
|---|---|---|
| 1 | UART 10 | UART 11 |
| 2 | UART 12 | UART 13 |
| 3 | UART 14 | UART 15 |
| 4 | UART 16 | UART 17 |
| 5 | UART 18 | UART 19 |

- **Anschluss:** VCC an 3,3 V, GND, SDA, SCL wie die Sensoren. Das Gerät an TXA/RXA bzw. TXB/RXB des Bausteins.
- **Adresse** über A0/A1 (16 Möglichkeiten, 0x48–0x57): beide an VDD = 0x48, beide an GND = 0x4d – Tabelle in
  [docs/protokolle/sc16is752.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/sc16is752.md).
  Nicht dieselbe Adresse wie ein Sensor (ADS1115 hat ab Werk auch 0x48).
- **Quarz:** die meisten Platinen haben 14,7456 MHz (auf dem Quarz aufgedruckt), manche 1,8432 MHz.
- **Bis 38400 Baud.** Der Baustein wird über I²C abgefragt und puffert nur 64 Byte – für schnelle Datenströme
  (Hobby CI-BUS, RS485-Satelliten mit 115200 Baud) reicht das nicht, die bleiben an eingebauten UARTs.
- RS485-Wandler mit Richtungs-Pin: DE an einen GPIO des Panels.

### Software-UARTs (UART 20–23) *(ab 0.2.48, Beta, ungetestet)*

Ohne zusätzlichen Baustein: Das Panel kann bis zu **4 weitere serielle Schnittstellen in Software** bilden – über den
**RMT-Baustein** des Chips (eigentlich für Infrarot und LED-Streifen gedacht), der die Länge jedes Pegels misst bzw.
erzeugt. Nur an Panels mit **ESP32-P4** oder **ESP32-S3**.

- **Auswahl:** Bei **GPS**, **Votronic (Kabel)**, **RS485**, **Meshtastic** und **Büttner am N-BUS** gibt es unter
  „Schnittstelle“ zusätzlich **UART 20–23 (Software-UART 1–4)**. Die Pins stellst du wie bei den eingebauten UARTs in
  den **RX-/TX-Feldern des Geräts** ein – jeder freie GPIO geht. Nur Empfang (TX = -1) belegt nur einen Kanal.
- **Bis 19200 Baud.** Gedacht für langsame Geräte: GPS (9600), Votronic (1000), Modbus/RS485-Akkus (9600),
  N-BUS (19200). Meshtastic nur, wenn der serielle Ausgang am Gerät auf 9600/19200 gestellt ist. **Nicht** für Hobby CI-BUS, RS485-Satelliten oder das BT-Modul – die bleiben an
  eingebauten UARTs bzw. am SC16IS752.
- **Kostet nichts, solange er nicht benutzt wird:** Kanal und Puffer werden erst angelegt, wenn ein Gerät den
  Software-UART öffnet.
- **Grenzen:** 8 Datenbits, keine Parität, 1 Stoppbit (8N1). Während das Panel in den Flash schreibt (Einstellungen
  speichern, Update), können einzelne Bytes verloren gehen – Geräte, die ihre Daten ständig wiederholen (GPS,
  Votronic), merken davon nichts.
- **Prüfen:** serieller Befehl `softuart` zeigt je Software-UART Pins, Baud, empfangene/gesendete Bytes und
  Rahmenfehler. Viele Rahmenfehler = falsche Baudrate oder Leitung vertauscht.

| | eingebaute UARTs | SC16IS752 (UART 10–19) | Software-UART (UART 20–23) |
|---|---|---|---|
| Anzahl | P4: 4, S3: 2 frei | bis 10 | bis 4 |
| Pins | frei wählbar | am Baustein | frei wählbar |
| Geschwindigkeit | bis 115200 und mehr | bis 38400 | bis 19200 |
| Hardware | – | Platine am I²C | – |

### Funkmodul CC1101 *(ab 0.2.36, Beta, ungetestet – nur Grundlage)*

Ein CC1101-Funkmodul (z. B. **EBYTE E07-M1101D**, 433 MHz) lässt sich schon anschließen und einrichten:
Editor → Einstellungen → **Sensoren** → „Funkmodul CC1101“. Bisher erkennt das Panel das Modul, stellt die Frequenz ein
und hält es im Empfang (ASK/OOK). Als Lebenszeichen zeigt es die **Signalstärke** und die **Flanken am GDO0** – drückt
man in der Nähe eine Funk-Fernbedienung, steigen beide. **Geräte auswerten (Funksteckdosen, Wettersensoren …) und
Senden kommen später** auf dieser Grundlage.

| Modul | Panel |
|---|---|
| VCC | **3,3 V** (nicht 5 V!) |
| GND | GND |
| SCK, MISO (SO), MOSI (SI), CSN | freie GPIOs (eigener SPI-Bus) |
| GDO0 | freier GPIO (Empfangsdaten) |
| GDO2 | frei lassen (für später) |

- Frequenz 315 / 433,92 / 868,3 / 915 MHz – das E07-M1101D ist nur für **433 MHz** abgestimmt (Antenne).
- Ab Werk aus; Diagnose über den seriellen Befehl `cc1101`. Details:
  [docs/protokolle/cc1101.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/cc1101.md).

### Büttner / Dometic am N-BUS-Kabel *(ab 0.2.41, Beta, ungetestet)*

Werte von Büttner-/Dometic-Energietechnik (Akku **TEMPRA**) lassen sich **ohne Bluetooth und ohne Token** direkt am
N-BUS-Kabel mitlesen – über einen kleinen **LIN-Transceiver** (TJA1027/TJA1021, TJA1021-Modul z. B. [bei Amazon](https://link.amazon/B0iOdFabL)). Einschalten im Editor →
**Sensoren** → „Büttner / Dometic am N-BUS-Kabel“ (Schnittstelle + RX-Pin). Der Akku erscheint danach in der
Bluetooth-Suche unter „Akkus am Kabel“. Verdrahtung und Details:
**[Büttner / Dometic (TEMPRA)](Akku-Buettner)**.

## Schalter am Kabel direkt am Panel *(ab 0.2.38, Beta, ungetestet)*

Alles, was die GPIO-Karte eines Satelliten schaltet, geht jetzt auch direkt am Panel: **Einstellungen → Sensoren →
Schalter am Kabel** → „+ Schalter“ (bis zu **16 Schalter**). Jeder Schalter erscheint als Gerät unter **„Schalter“** –
als Kachel, in Regeln, in Home Assistant und auf Zusatzdisplays.

| Art | Anschluss |
|---|---|
| **Schalter / Relais** (an/aus), auch „aktiv Low“ für die üblichen Relaismodule | ein GPIO oder ein Relais der 74HC595-Platine |
| **Dimmer** (PWM, Helligkeit quadratisch wie am Satelliten) | ein GPIO |
| **Warm-/Kaltweiß** · **RGB** · **RGBW** | 2 / 3 / 4 GPIOs (PWM) |
| **Relaisplatine mit 74HC595** (8, 16, 24 oder 32 Relais) | DATA, CLK, LATCH und optional OE |

- Die **Pin-Auswahl** zeigt nur Pins, die am Board frei sind, mit Hinweis (z. B. „Leiste links“) – ⚠ = beim Start High
  oder Startpin. Pins, die schon ein anderes Modul nutzt (Sensoren, Zigbee, RS485, CAN, LIN, GPS …), sind gesperrt; das
  Panel nimmt keinen Pin doppelt.
- **Nach dem Start** je Schalter: aus (ab Werk), an oder wie zuletzt. Bis die Firmware läuft (etwa 1–2 s), sind die
  meisten Pins offen – für Relais einen Pull-down (bzw. bei aktiv Low einen Pull-up) vorsehen. Einzelheiten am Beispiel
  des [Waveshare ESP32-P4-WIFI6](Board-Waveshare-P4-WIFI6#was-passiert-beim-einschalten-unbestimmte-zustände).
- Dimmer und Farblichter brauchen echte GPIOs; zusammen höchstens so viele PWM-Kanäle, wie die Karte anzeigt (P4: 7,
  ohne Display 8).
- Ab Werk ist kein Schalter eingerichtet – kein Pin wird angefasst. In allen Panels außer den Victron-Ausgaben. Auf
  Panels mit Display sind nur wenige Pins frei – siehe die Seite des Boards.

## Sensoren per Kabel (über einen Satelliten)

Temperaturfühler, Tanksonden, Kontakte, Analogwerte und der Lagesensor für die Wasserwaage können auch an einem
**[Satelliten](Satelliten)** hängen – einem kleinen ESP32 irgendwo im Fahrzeug, praktisch, wenn der Sensor weit weg vom
Panel sitzt. Wie man sie anschließt: **[Satelliten: Anschließen](Satelliten-Anschliessen)**.

| Sensor | Bild |
|---|---|
| DS18B20-Temperaturfühler | [sat_ds18b20.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ds18b20.svg) |
| Tanksonden | [sat_tanksonden.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_tanksonden.svg) |
| Relais, Taster, Analog | [sat_ein_ausgaenge.svg](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/sat_ein_ausgaenge.svg) |
| MPU-6050 (Wasserwaage) | [Wasserwaage](Wasserwaage) |

Die **Wasserwaage** hat eine eigene Seite: **[Wasserwaage](Wasserwaage)**.

---

← Zurück zur [Startseite](Home)
