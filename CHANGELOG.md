# Changelog – Simple Open Camper

Alle Firmwares (Panels, Satelliten, Victron-Display, Zigbee-Modul) tragen dieselbe Versionsnummer
(`src/soc_version.h`). Neueste Version oben. *Beta* = eingebaut, aber noch nicht an echter Hardware getestet.

## 0.2.73 – 2027-01-02

**Behoben**
- 🌀 **Lüfter (PC-Lüfter) am Satelliten: an manchen Boards kam kein PWM-Signal** *(Beta, von einem Tester an echtem
  ESP32-C3 gemeldet, Fix noch nicht bestätigt)*: Auf dem ESP32-C3 ließ sich die 25-kHz-PWM mit 10-Bit-Auflösung je nach
  LEDC-Takt nicht starten – dann blieb der Ausgang an allen Pins stumm. Jetzt wird die Auflösung absteigend
  (10 → 9 → 8 Bit) probiert und das Ergebnis ins serielle Log geschrieben (GPIO, Frequenz, Bit bzw. „PWM startet nicht“),
  damit sich so ein Fehler sofort erkennen lässt.
- 🌐 **Webinterface kippte nach dem Koppeln eines Bluetooth-Akkus in den Demo-Mode** *(von einem Tester gemeldet)*:
  `/api/devices` (und die übrigen Geräte-/Such-Abfragen) bauten die Antwort in einem String im knappen internen RAM
  auf – war der durch eine aktive Bluetooth-Verbindung belegt, kam eine leere/abgebrochene Antwort zurück und die
  Oberfläche zeigte nur noch Demo-Daten. Die Antworten werden jetzt direkt ins PSRAM serialisiert.
- 🔋 **Wattstunde Nova (Core/Base): verbunden, aber keine Werte** *(Beta, von einem Tester an echter Nova gemeldet, Fix
  noch nicht bestätigt)*: Die neuere Nova (App „WATTSTUNDE NOVA“) sendet und empfängt auf der Charakteristik **FFF6** –
  das Panel hat aber nur das ältere FFF1/FFF2 der PowerBoozt/Nova abonniert und bekam deshalb nie einen Datenrahmen.
  Jetzt wird zuerst FFF6 (Schreiben und Notify auf einer Charakteristik) versucht, sonst wie bisher FFF1/FFF2. Die
  Datenfelder (Zellen, Strom, Spannung, SoC, Temperatur, Zyklen, Kapazität) waren bereits richtig.

## 0.2.72 – 2027-01-02

**Neu**
- ☀️ **Victron SolarSense 750** *(Beta, an keinem Gerät getestet)*: Das Panel liest den Solar-Messfühler per Bluetooth mit
  – geschätzte Leistung der Anlage, Ertrag heute, Einstrahlung (W/m²) und Zelltemperatur. Er sendet unverschlüsselt,
  deshalb wird beim Einrichten kein Schlüssel abgefragt (Editor, Panel, Satellit, Victron-Display). In der
  Energiefluss-Übersicht zählt er nicht zur Solarleistung der Laderegler. Datenaufbau nach victron-ble (Unlicense),
  am PC mit einem echten Mitschnitt geprüft.
- 🔋 **Bluetooth-Akku (nur Ladestand)** *(Beta, im Panel an keinem Gerät getestet)*: neuer Akku-Typ für Akkus, deren
  Bluetooth-Modul kein BMS-Protokoll spricht und nur den Ladestand über den allgemeinen Bluetooth-Dienst (180F) meldet.
  Das Panel zeigt den Ladestand als Akku-Kachel (dazu Firmware und Seriennummer, wenn vorhanden), nutzbar in Regeln,
  Home Assistant und am Cerbo. Spannung und Strom gibt es bei solchen Akkus nicht. **LiFORCE LiFOHD** („PRINFI…“/
  „PRBASE…“) wird automatisch erkannt, andere Akkus mit diesem Dienst lassen sich von Hand zuordnen. Nur lesen.
  Wiki-Seite „Bluetooth-Akku (nur Ladestand)“.
- 🚐 **Truma iNet X (Bluetooth): Elektroblock und Gasflaschen** *(Beta, an keiner Anlage getestet)*: Das Panel liest jetzt
  auch die weiteren Werte, die ein iNet-X-Bedienteil kennt, und zeigt sie als Punkte unter „iNet X“ (für Kacheln,
  Regeln, Home Assistant): Frisch- und Abwasser, Aufbau- und Starterbatterie (Spannung, Ladestand), Solar-Ladestrom,
  Landstrom, Motor läuft (D+), Strom und Nennkapazität (mit Batterietyp) der Aufbaubatterie, 12-V-Versorgung,
  Hauptschalter, Abwasserheizung (nur Anzeige) sowie je Truma-LevelControl-Gasflasche Füllstand, Inhalt in kg, Temperatur und die
  Batterie des Sensors (benannt wie am Bedienteil). Die Schalter des Elektroblocks (Wasserpumpe, Innen-, Außenlicht)
  lassen sich schalten – ob das Bedienteil das annimmt, ist noch ungeprüft. Was eine Anlage nicht hat, erscheint nicht.
- 📐 **WitMotion-Neigungssensor für die Wasserwaage** *(Beta, an keinem Sensor getestet)*: WT901BLECL, BWT901BLECL5.0
  und WT9011DCL (Name „WT901BLE…“, die Sensoren der App „Level light“) lassen sich unter Sensoren → „Weitere
  Bluetooth-Geräte“ hinzufügen und als Sensor der Wasserwaage wählen. Das Panel nutzt den Beschleunigungssensor wie
  beim Ruuvi, die Einbaulage ist also beliebig. Neigung seitlich und vorn/hinten erscheinen auch als Punkte.

**Verbessert**
- 🚐 **Truma iNet X (Bluetooth): Verbindung stabiler, mehr Geräte gefunden** *(Beta, ungetestet)*: Hängt die Sitzung,
  meldet sich das Panel bis zu zweimal auf derselben Verbindung neu an, statt gleich zu trennen (manche Bedienteile
  nehmen nach dem Trennen erst wieder Verbindungen an, wenn sie stromlos waren). Nach der Geräteliste fragt das Panel
  zusätzlich die üblichen Adressen von Elektroblock, Klimaanlage und Gasflaschen ab, weil diese Geräte sich sonst nur
  bei einer Änderung melden. Klimaanlage „läuft“ nur noch, wenn sie wirklich läuft (nicht schon beim Warten), und Werte
  einer Klimaanlage, die sich erst später als solche zu erkennen gibt, landen nicht mehr bei der Heizung.
- 📡 **Truma iNet X über CAN: drei Betriebsarten** *(Beta, an keiner Hardware getestet)*: Statt nur „an/aus + Senden"
  lässt sich die Betriebsart jetzt fest wählen – **Mithören** (nur passiv zuhören, nichts auf den Bus), **Teilnehmer**
  (vollwertig neben der echten iNet‑Box: anmelden, lesen, bedienen) oder **Master** (das Panel ist selbst Broker +
  Bedienteil, sodass **keine iNet‑Box/kein iNet‑X‑Display** mehr nötig ist). Mithören ist ab Werk eingestellt und
  harmlos; Teilnehmer und Master senden nur mit zusätzlich gesetztem „Senden erlaubt" (ab Werk aus). Umschalten über
  `inetxcan mode listen|client|master`. Master ist vorerst ein Gerüst und verhält sich passiv, bis ein echter
  CAN‑Mitschnitt zeigt, wie die Geräte ohne iNet‑Box am Bus reden.
- 📡 **iNet X über CAN: Teilnehmer-Modus neu aufgebaut, damit das Schreiben ankommt** *(Beta, an keiner Hardware
  getestet)*: Die erste Fassung hätte der Broker nicht angenommen. Jetzt folgt der Ablauf dem des Truma-Diagnosewerkzeugs:
  Übertragung mit Handshake (RTS/CTS) an den Broker statt Rundruf, Antwort auf Sendungen an uns (Freigabe und
  Empfangsquittung), eigenes Lebenszeichen jede Sekunde, Adressanspruch, Anmeldung mit Aushandlung der
  Protokollversion, Vorstellen beim Broker, Geräte‑ und Parametersuche nacheinander, Abonnieren der gefundenen Themen.
  Geschrieben wird direkt an das Gerät, dem der Parameter gehört. Bitrate‑Suche beginnt bei 500 kbit/s (dann 250,
  1000, 125). Eigene Adresse und Kennung lassen sich seriell ändern (`inetxcan sa …`, `inetxcan name …`), die Übersicht
  `inetxcan` zeigt Broker, Version, Lebenszeichen und die letzten Ereignisse – und erkennt, wenn am Bus gar kein Broker
  läuft (dann wäre der Master-Betrieb nötig).

**Behoben**
- 📡 **iNet X über CAN (Teilnehmer): Vorstellen beim Broker und Geräte hinter dem Bedienteil** *(Beta, am PC gegen einen
  nachgebildeten Broker geprüft, nicht am echten Bus)*: Kam die Abfrage „stell dich vor“ des Brokers sehr schnell nach
  der Anmeldung, blieb sie unbeantwortet. Außerdem wurden nur Klimaanlagen (0x08..) und das Bedienteil nach ihren
  Werten gefragt – Heizung, Elektroblock und Gasflaschen wären nie abonniert worden. Jetzt werden alle Geräte der
  Geräteliste und zusätzlich die üblichen Adressen abgefragt.
- 🔋 **intAct Battery-Guard wurde bei der Suche nie automatisch erkannt**: Der Vergleich mit dem Gerätenamen
  „BLE-VoltageCheck“ konnte nie passen. Jetzt wird er erkannt. *(Beta, ungetestet)*

## 0.2.71 – 2026-12-31

**Neu**
- 📡 **Truma iNet X über CAN** *(Beta, an keiner Hardware getestet)*: Das Panel kann die iNet‑X‑Anlage direkt über den
  CAN‑Bus ansprechen – **ohne Bluetooth zur iNet‑Box**. Immer mitgebaut, aber **ab Werk aus**; nötig ist ein externer
  CAN‑Transceiver (z. B. SN65HVD230/TJA1051) an freien GPIOs. Reines Mithören ist harmlos; Anmelden, Lesen und Schalten
  passieren nur mit **„Senden erlaubt"** (ab Werk aus). Die Bitrate wird selbst erkannt (125/250/500 kbit/s) oder manuell
  gesetzt. Erste Stufe nur über serielle Befehle (`inetxcan …`): Stand ansehen, ein-/ausschalten, Senden freigeben,
  gefundene Geräte/Parameter (z. B. RVcore‑Schalter) auflisten, einen Parameter testweise schreiben. Web‑Oberfläche und
  die Kopplung von RVcore‑Schaltern/Batterie im Regel‑Editor folgen.

**Verbessert**
- 🔎 **SOC BT-Check 0.2.2: Standard-Bluetooth-Werte lesbar** *(am 01.01.2027 an einem LiFORCE-Akku mit einem Samsung
  S23 bestätigt)*: Antwortet kein Akku-Protokoll, deutet die App
  jetzt die allgemeinen Bluetooth-Dienste lesbar – Ladestand (2A19) sowie Hersteller, Modell, Firmware, Seriennummer
  und Hard-/Software aus dem Geräte-Informations-Dienst (180A). Das sind genau die „paar Werte", die auch eine
  generische Hersteller-App zeigt (z. B. beim LiFORCE-Akku, der kein BMS-Protokoll spricht). Sie stehen im Protokoll
  (`→ …`) und im Bericht unter „Standardwerte (Bluetooth)".
- 🩺 **CAN-Brücke erkennt eine Seite, die nicht sendet** *(Beta, nur P4)*: Empfängt eine Seite zwar, kann aber kaum
  senden (viele Fehlversuche, Dauer-Busfehler, Bus-aus), meldet die Brücke das jetzt im Klartext mit Hinweis auf die
  wahrscheinliche Ursache (CTX/CRX vertauscht oder TX-Leitung lose, GND/3V3 prüfen) – einmal sofort und in der
  Übersicht `canbruecke`, statt dass man die Zähler selbst deuten muss.

## 0.2.70 – 2026-12-29

**Neu**
- **CAN-Brücke mit zwei Anschlüssen** *(Beta, an keiner Hardware getestet, nur P4)*: Das Panel sitzt mit zwei
  Transceivern zwischen zwei CAN-Geräten (z. B. Bedienpult und Netzteil), reicht alles durch und zeigt je Kennung, von
  welcher Seite sie kommt – beim einfachen Mithören sieht man das nie. Start nur per Befehl
  (`canbruecke start <TX A> <RX A> <TX B> <RX B> [kbit]`), wird nicht gespeichert; Liste mit `canbruecke`. Solange sie
  läuft, hängen die CAN-Module (z. B. Swift/Sterling) als „virtueller Bus“ an der Brücke. Anleitung im Wiki „CAN-Bus“.
- 🔎 **SOC BT-Check (Android-App)** *(Beta – Suchen, Auslesen, Leseanfragen und Bericht an einem Samsung A55 mit einem Supervolt-Akku getestet; andere Handys und Geräte noch nicht)*: kleine App, die ein Bluetooth-Gerät (z. B. einen noch nicht unterstützten Akku) ausliest – Werbedaten, Dienste, lesbare Werte, mitgeschickte Meldungen – und alles als Textbericht zum Teilen weitergibt (WhatsApp, E-Mail, Discord). Ersetzt die Bildschirmfotos aus nRF Connect. Auf Wunsch (Schalter, nur bei Akkus) schickt sie die Leseanfragen von LiTime, JBD, JK und Daly und hält fest, ob eine Antwort kommt. Fertige App: `tools/soc-bt-check.apk`, Quellcode und Anleitung: `tools/bt-check/`.
- 🔋 **SOC BT-Check 0.2.0: Akku erkennen und Werte anzeigen** *(Beta – nur am PC mit Testdaten geprüft, an keinem Akku; für JBD mit einem echten Rahmen eines Supervolt-Akkus)*: mit dem Schalter „Akku erkennen und Werte anzeigen“ probiert die App die Leseanfragen aller Akku-Typen durch, die das Panel kennt (JBD, JK, Daly/Bulltron, LiTime, ANT, Berger, BT-Battery (PowerBoozt, Wattstunde Nova), Super-B, Power Quarry, Renogy (Akku, Pro, Smart Shunt), Eco-Worthy, Vatrer, Enerdrive/TBS, Offgridtec/Topband/Wattstunde, SmartBat, WattCycle, ECTIVE, intAct, CTEK, Büttner und Liontron), und zeigt bei einem Treffer Ladezustand, Spannung, Strom, Zellen, Temperaturen, Zyklen, Schalter und Schutzmeldungen laufend an. Oben steht der erkannte Typ, so wie er im Panel heißt. Reine Abfragen, geschaltet wird nichts. Antwortet kein bekannter Typ, schreibt die App vermutete Felder (Zellspannungen, Gesamtspannung) in den Bericht. Die Protokolle liegen als eigene Klassen in `tools/bt-check/src/…/proto/` und lassen sich einzeln nachpflegen.
- 🧭 **SOC BT-Check 0.2.1: breite Suche für unbekannte Akkus** *(Beta, ungetestet)*: antwortet kein bekannter Akku-Typ, schickt die App auf Nachfrage die Leseanfragen aller Protokolle (rund 30) an jeden Schreib-Eintrag des Geräts und hält jede Antwort im Bericht fest. In Dienste für Firmware-Updates wird nie geschrieben.
- 📖 **Wiki: neue Seite „SOC BT-Check“** (Deutsch und Englisch): Installieren, Gerät auslesen, Akku erkennen, breite Suche, Liste der Typen mit Teststand.
- 🩺 **Diagnose-Seite: neuer Reiter „Bluetooth-Gerät auslesen“** *(Beta, Oberfläche und Sprachen im Browser geprüft, an keinem Bluetooth-Gerät getestet)*: dasselbe ohne Installation direkt in Chrome auf Android (auch Chrome/Edge am PC/Mac) – für alle Bluetooth-Geräte, nicht nur Akkus. Gerät wählen, die Seite liest Dienste, Werte und mitgeschickte Daten und erstellt einen Bericht zum Teilen, Kopieren oder Speichern. Die Akku-Leseanfragen sind ein eigener Schalter mit Rückfrage. Grenzen des Browsers: nur Dienste aus einer festen Liste (erweiterbar), keine Bluetooth-Adresse, meist keine rohen Werbedaten – dafür gibt es die App. Online erst mit dem nächsten Release.

**Verbessert**
- 🚐 **Sargent EC480 (Swift/Sterling-CAN):** Fahrzeug- und Aufbaubatterie-Spannung werden jetzt angezeigt (Umrechnung an fünf Messpunkten eines Nutzers geprüft), der Batteriestrom hat jetzt ein Vorzeichen (laden/entladen) und stimmt auch beim Entladen. Testbefehl `swift schalte <n> blind kennung` sendet die Kennung des Bedienteils hinterher. Das EC480 wird auch ohne angestecktes Bedienteil erkannt. Neuer Testbefehl `swift schalte <1-9> blind` (schaltet ohne bekannten Zustand um, nur EC480). *(Beta, ungetestet)*

**Behoben**
- 🧱 Rundes Panel / rundes Zusatzdisplay / Freenove 2,8": Anzeige-Bibliothek LovyanGFX war fest auf 1.3.0 gepinnt; diese Version wurde aus der Paketquelle entfernt, der GitHub-Bau scheiterte. Jetzt wie beim Satelliten `^1.3.0` (baut mit 1.3.2).
- 📖 **Wiki „Fahrzeug Swift/Sterling“ – Aderfarben am Sargent-Stecker berichtigt:** Dort stand „Minus / Masse = Weiß“. Laut Sargent-Händlerunterlage (EC500 mit EC480/EC300) ist der Stecker 6-polig: 1 Plus (Rot), 2 Plus (**Weiß**), 3 Data H (Grün), 4 Data L (Gelb), 5 Minus (Blau), 6 Minus (Schwarz). Wer nach der alten Tabelle angeschlossen hat, bitte nachmessen. *(Von uns an keinem Fahrzeug nachgemessen.)*

## 0.2.69 – 2026-12-28

**Neu**
- 📡 **Satellit für ESP32-C5** *(Beta, nur kompiliert, an keinem Board getestet)*: neue Satelliten-Variante für das
  Waveshare ESP32-C5-Zero und das ESP32-C5-MINI-KIT (WLAN 6 auf 2,4 und 5 GHz). Umfang wie der C6-Satellit; CAN
  (Fahrzeug-CAN, Swift/Sterling) läuft dort über den neuen CAN-Treiber von Espressif. Das
  C5-Zero hat einen Antennen-Umschalter: in der Weboberfläche unter WLAN „Externe Antenne an der IPEX-Buchse“
  (ab Werk aus = Antenne auf der Platine). Kopplungs-Taste ist BOOT (GPIO 28). Im Online-Flasher unter
  „Satelliten und Zubehör“.
- 📡 **Satellit für das Waveshare ESP32-C5-WIFI6-KIT** *(Beta, nur kompiliert, an keinem Board getestet)*: eigene
  Variante `esp32-c5-wroom` für das große C5-Board (16/32 MB Flash, 8 MB PSRAM, mehr Pins): voller Umfang wie der
  S3-Satellit (mit Hymer und Debug-Log), Update auch über die Weboberfläche, eigene Pin-Tabelle (GPIO 0–10, 13,
  14, 23–26). Log und Flashen über die Buchse „UART“. Im Online-Flasher unter „Satelliten und Zubehör“.

**Verbessert**
- ⚡ **Schneller und sparsamer** *(Beta, am P4 7" und Waveshare 7B gelaufen, Tempo nicht verglichen)*: Die Kacheln werden
  je Durchlauf nur noch einmal aufgefrischt (vorher bis zu sechsmal); Werte vom Cerbo GX lösen nur bei echter
  Änderung ein Auffrischen aus; die Abfrage einzelner Punkte (Cerbo, MQTT, RS485, Hobby, Hymer, Home Assistant) baut
  nicht mehr für jede Kachel die ganze Liste neu; Texte und Farben werden nur gesetzt, wenn sie sich ändern (gilt für
  alle Seiten); Heizung, Gas, Victron und Detailfenster kopieren nicht mehr das ganze Layout für einen Namen; die
  Auswahllisten für Zusatzdisplays und Regeln entstehen nur noch, wenn die Weboberfläche sie abfragt. Speicher: P4 ohne
  Ausnahme-Tabellen in unseren Quellen (kleinere Firmware), kleinere Stacks für Webserver und Zigbee2MQTT am P4,
  Zigbee-Empfangspuffer (4 KB) erst beim Start des Moduls.
- 🧠 **S3-Panels: rund 21 KB mehr freier Arbeitsspeicher** *(Beta, nur am Waveshare 7B getestet)*: Der
  Zeilenpuffer des Displays ist ab Werk 5 statt 10 Zeilen groß. Am 7B gemessen: internes RAM frei 58 → 79 KB, Bild
  bleibt ruhig. An 4.3B, 7" (800×480) und CrowPanel S3 ungetestet – falls das Bild dort zittert: serieller Befehl
  `lcd puffer 10`, `lcd speichern`, Neustart.

## 0.2.68 – 2026-12-27

**Neu**
- ⏱️ **Befehl `perf`** *(Beta)*: misst über die serielle Konsole 10 Sekunden lang (oder `perf 30`) das Tempo der
  Hauptschleife – Zeit für LVGL, Oberfläche und Rest, Durchläufe je Sekunde, neu gezeichnete Bildpunkte. Damit
  lassen sich zwei Firmwares vergleichen. Kostet ohne Messung nichts. Auch als Knopf auf der Diagnose-Seite.
- 🩺 **Victron-Display (CYD): Diagnose-Befehle über USB** *(Beta, am CYD ausprobiert)*: `info`, `tasks`, `boot`, `log`,
  `ble`, `wlan`, `webpw`, `neustart`, `hilfe` wie an Panels und Satelliten – damit lassen sich Speicher und
  Stack-Reserven auch am Victron-Display ablesen (Victron-Beta #12).
- 📟 **Victron Edition (CYD) jetzt im Hauptprojekt** *(Beta)*: Das Victron-Display hatte bis 0.2.60 ein eigenes
  Repository mit eigenem Flasher und eigenem Versionsstand. Ab jetzt läuft alles hier – ein Projekt, ein
  Online-Flasher (Bereich „Satelliten und Zubehör“ → „Victron-Display CYD 2,8"“, Deutsch/Englisch, auch für
  ST7789-Displays), eine Versionsnummer, Anleitung im Wiki (Seite „Victron Edition“). Am Display ändert sich nichts.
  Geräte aus dem alten Projekt: im Online-Flasher „Nur Firmware“ (Einstellungen bleiben) oder die Datei aus
  `release/ota/` in der Weboberfläche hochladen. Die Dateien heißen `victron-display-cyd.bin`, `…-en.bin`,
  `…-st7789.bin` und `…-st7789-en.bin`. Die eigene Victron-Firmware fürs Waveshare 7" gibt es nicht mehr als fertige
  Datei – dort die normale Panel-Firmware nehmen. Die Export-Werkzeuge fürs alte Repository sind entfernt.
- 🧪 **Swift/Sterling: `swift sendetest`** *(Beta, ungetestet)*: prüft am Tisch, ob das Sendesignal den CAN-Baustein
  erreicht (Satellit bzw. Panel vom Fahrzeug-Bus abgezogen, 120 Ω zwischen CANH und CANL). Meldet „Bus bleibt an“
  (Sendeweg in Ordnung) oder „Bus aus“ (TX-Pin, Lötstelle, Versorgung). Läuft Verkehr am Bus, lehnt der Test ab – am
  Fahrzeug sendet er nie.

**Verbessert**
- ⚖️ **Senso4s von Nutzer getestet**: Die Gasflaschen-Waage aktualisiert ihren Wert mit dem Suchen in Schüben
  (alle 5 Minuten 15 Sekunden) von allein – in Wiki und Geräteliste jetzt „von Nutzer getestet“ statt „Beta,
  ungetestet“ (Victron-Beta #2).
- 🧠 **CYD (Satellit mit Anzeige und Victron-Display): 6 KB mehr freier Arbeitsspeicher** *(am Victron-Display gemessen)*: Der
  Zeichenpuffer der Anzeige ist halb so groß (10 statt 20 Zeilen). Am CYD mit Cerbo GX und Bluetooth-Akku sind
  im Betrieb jetzt 35 statt 28 KB frei.

**Behoben**
- 🧯 **Debug-Log konnte ein Gerät in eine Startschleife bringen** *(Beta, ungetestet)*: Reichte der Speicher mit
  eingeschaltetem Log nicht (CYD mit Cerbo GX und Bluetooth-Gerät, Victron-Beta #12), stürzte das Gerät ab und
  startete das Log bei jedem Start wieder mit – es half nur neu aufspielen. Jetzt startet es nach zwei Abstürzen
  in Folge ohne Log und schaltet den Schalter aus; Geräte ohne Zusatzspeicher starten das Log gar nicht erst, wenn
  zu wenig Speicher frei ist.

## 0.2.67 – 2026-12-26

**Neu**
- 🔥 **RV-C: Heizung und Warmwasser mitlesen** *(Beta, an keinem Gerät getestet)*: Hydronik-Heizungen wie die
  Timberline 1.0 am RV-C-Bus – Warmwasser (Betriebsart, Soll, Wassertemperatur, Brenner, Heizstab, Übertemperatur,
  Zündfehler, Netz/12 V), Thermostat-Zonen (Betriebsart, Heiz-/Kühl-Soll, Lüfter), Heizung (Betriebsart,
  Wärmequelle, Gebläse), Umwälzpumpe (an/Test, Störung) und die Diagnose aller RV-C-Geräte (Warnung/Störung mit
  Fehlercode). Nur lesen – Bedienen erst, wenn die Befehle gesichert sind. Belegung nach dem WomoNET-Wiki; Wiki
  „RV-C“ mit Aufruf für Mitschnitte.

**Behoben**
- **Wattstunde NOVA Core wird beim Suchen erkannt** *(Beta, ungetestet)*: Er wirbt als „<Seriennummer> Nova“ mit Dienst
  FFF0 und der eigenen MAC als Herstellerdaten – bisher kannte die Suche nur den Namen „BT-Battery“ (Issue #42).
- **„Nicht erkannte Bluetooth-Geräte“ bei vielen Geräten in der Nähe** *(Beta)*: Die Liste nahm nur die ersten 24
  Geräte auf – weit entfernte Akkus fielen hinter Thermometern und Lampen heraus. Jetzt verdrängt ein Gerät mit
  typischem Akku-Dienst (FFF0/FFE0/FF00) bzw. stärkerem Signal den schwächsten Eintrag.

## 0.2.66 – 2026-12-26

**Neu**
- **CAN FD zum Selbstbauen** *(Beta, an keinem Modul getestet, in keiner fertigen Firmware)*: eigenes Modul für einen
  Zusatzbaustein Microchip MCP2518FD am SPI-Bus (bis 64 Byte je Nachricht, Datenteil bis 8 Mbit/s) – der CAN-Anschluss
  des ESP32 kann nur klassisches CAN. Nur mit Build-Schalter `WITH_CANFD` (P4: Umgebung `crowpanel-p4-canfd`), ab Werk
  aus, hört nur mit (sendet, bestätigt und stört nichts). Senden nur mit einem zweiten Schalter `WITH_CANFD_TX` und
  danach einzeln in der Weboberfläche erlaubt. Einrichten unter RS485 / CAN → CAN FD, ansehen mit `canfd` und im
  Bus-Mitschnitt der Diagnose-Seite (`mitschnitt canfd`). Anleitung im Wiki „CAN-Bus“.
- 🧊 **Kühlschrank am CI-BUS: eigener Anschluss, Dometic dazu** *(Beta, an keinem Kühlschrank getestet)*: Der CI-BUS
  hat jetzt einen eigenen Anschluss (eigene Schnittstelle, eigene Pins, eigenes LIN-Modul) und läuft **gleichzeitig**
  mit der Heizung per Kabel (Truma CP Plus/Combi, Alde). Neu: **Dometic RC10 / RCL10.4** (Kompressor) – an/aus,
  Versorgung, Betriebsart, Kühlstufe, Kompressor, Tür, Fehlercode; **Schalten** (an/aus, Stufe 1–5, Normal/Silent/
  Turbo) nur mit „Schalten erlauben“ (Rückfrage) und nur, wenn das Panel den Bus führt; der Befehl wird am Zustand
  geprüft und bis zu dreimal wiederholt. **Dometic RM / RML 10.4T** (Absorber): an/aus, Energie (Auto/Gas/12 V/
  230 V und gerade genutzte Quelle), Kühlstufe, Tür, Türrahmenheizung, Störung; Schalten (an/aus, Energie, Stufe)
  ebenfalls nur mit „Schalten erlauben“ (Belegung aus einer ungeprüften Liste). **Weitere Geräte am CI-BUS (nur
  lesen, einzeln einschaltbar, auch ohne Kühlschrank):** Dometic-Wechselrichter, -Solarregler, -Ladegerät,
  -Klimaanlage und Truma Aventa/Saphir. **Truma Aventa/Saphir am CI-BUS auch bedienen** (Klima-Kachel „Truma Klima
  (CI-BUS)“ und Gruppe „Truma CI“: an/aus, Lüften/Kühlen/Heizen/Auto, Soll, Lüfter, Licht) – nur mit „Schalten
  erlauben“, Befehl 0x08 wird am Zustand geprüft. Einstellungen/Schutzgrenzen von Wechselrichter und
  Ladegerät werden bewusst nicht gesendet. Dometic-Klimaanlage nur Anzeige – **Mitschnitte gesucht** (Anleitung im Wiki „Kühlbox“). **„Gerät am Bus erkennen“** (Befehl `cibus suchen`): LIN-Diagnose zeigt
  Hersteller, Funktion und Variante der Geräte am Bus. Thetford zieht vom
  LIN-Platz auf den CI-BUS-Anschluss um (Einstellung wird beim ersten Start übernommen). Hört nur mit, wenn ein
  Bordpanel Master ist. Einrichten unter Gas/Heizung → „Kühlschrank am CI-BUS“, serieller Befehl `cibus`.
  Protokollwissen Dometic RC10 aus Morett85 und toluen-kodekrets (MIT), Absorber nur als Wissen (GPL);
  docs/protokolle/cibus.md. Wiki „Kühlbox“ mit Anschlussschema (zwei LIN-Module).
- 🛰️ **CI-BUS auch am Satelliten** *(Beta, an keinem Gerät getestet)*: Kühlschrank (Dometic, Thetford), weitere
  Dometic-Geräte und die Truma-Klimaanlage lassen sich jetzt auch an einen Satelliten anschließen (alle Satelliten mit
  Heizung per Kabel, nicht die Display-Satelliten). Einrichten in der Weboberfläche des Satelliten unter „Kühlschrank am
  CI-BUS“; am Panel erscheinen die Werte unter dem Satelliten, die Truma-Klimaanlage auch als Klima-Kachel. Schalten,
  Kühlstufe und Betriebsart gehen vom Panel aus wie am Panel selbst (nur mit „Schalten erlauben“ am Satelliten).
  Konsole: `cibus`, `cibus suchen`. Am ESP32-C3/C6 gibt es nur eine freie Schnittstelle – Heizung per Kabel und
  CI-BUS dort nur einzeln. Dafür übertragen Satelliten jetzt auch, was sich an einem Wert einstellen lässt (Zahl,
  Auswahl) und welche Schalter nur nach Rückfrage ausgehen – das gilt auch für Swift/Sterling „Versorgung“.
- 🔌 **CBE DS-300: Kühlschrank schalten** *(Beta, an keinem Fahrzeug getestet)*: optional ein drittes Relais
  (4-Kanal-Modul) für das Kühlschrank-Relais im DS-300 (Stecker 17 Pin 4 bekommt +12 V von Pin 15). Immer an NO –
  Panel aus oder defekt = Kühlschrank aus; der Zustand bleibt über einen Neustart erhalten. Ab Werk kein Ausgang
  eingestellt (E-Block → Relais → „Kühlschrank (Pin 4, +12 V)“). Erscheint als Schalter „Kühlschrank“ unter „CBE“.
- **Diagnose-Seite: CI-BUS im Bus-Mitschnitt** *(Beta)*: eigener Knopf „CI-BUS“ (LIN 19200); bei LIN und CI-BUS
  zeigt das Ergebnis jede Kennung mit ID, Paritäts- und Prüfsummen-Prüfung (klassisch/erweitert) und – beim CI-BUS –
  der Bedeutung bekannter Rahmen (Kühlschrank-Zustand/-Befehl, Wechselrichter, Solar, Lader, Klima, Alde, Wecken),
  LIN-Diagnose-Anfragen/-Antworten mit Hersteller-Namen, Schlafbefehl; dazu Kennungen aus dem Ford Nugget
  (Hella-Batteriesensor, Eberspächer, Zentralelektronik) und der Hinweis, dass Kennungen je Fahrzeug vergeben werden.
  Alle vier Sprachen.

**Verbessert**
- **Swift/Sterling am Sargent EC480** *(Beta, ungetestet)*: nach einem zweiten Mitschnitt mit Notizen (Leo) sind
  **Tankheizung**, **Wasserpumpe** und **Versorgung** (aus nur nach Rückfrage) schaltbar, der **Batteriestrom** wird
  angezeigt. Am EC480 keine falschen Temperaturen mehr aus `083` (die Innentemperatur kommt dort nicht über den Bus).
  `swift schalte` kennt 1–9.
- **Satellit: Diagnose-Befehle wie am Panel** *(Beta)*: Die USB-Konsole aller Satelliten (vorher nur mit Swift/Sterling
  und dann nur `swift`) versteht jetzt `info`, `tasks`, `boot`, `log [an|aus|zeigen]`, `can [mit|stop]`, `swift`,
  `fahrzeug`, `hymer`, `inetbox`, `ble`, `renogy scan`, `wlan`, `webpw`, `neustart`, `hilfe` – soweit das Modul im
  Satelliten steckt – und den **Bus-Mitschnitt** der Diagnose-Seite (CAN, LIN, RS485, NMEA). Satelliten mit Display
  reichen alles außer `lcd …` weiter. Vorher meldete die Diagnose-Seite am Satelliten „Keine Antwort – Firmware zu alt“.
- **Wiki E-Block CBE DS-300:** weitere Pins des 16-poligen Steckers (D+, 230-V-Signal, Starterbatterie, Kühlschrank-Relais) und Steckertyp (AMPMODU MOD II); eigenes Anschlussbild (Relais, ADS1115, Stecker 17/J9), Links zum Original-Schaltplan bei WomoNET.
- **Truma Combi direkt (ab 2018):** Das Log nennt einmal die von der Combi gemeldete Brenner- und Heizstab-Leistung und
  warnt, wenn das nicht zur Einstellung „Combi E“ passt.
- **Log nennt Gerät und Treiber:** Bluetooth-Zeilen tragen Name, Treiber und Adress-Ende (z. B. „Akku Heck [JBD · …EE:FF]“),
  Trennungen nennen den Grund im Klartext. CAN-Module (MasterBus, NMEA 2000, RV-C, Swift/Sterling, Akku am CAN) und
  serielle Module (GPS, Mass Combi, Meshtastic, N-BUS, Votronic, RS485) melden beim Start, über welche Schnittstelle
  und welche Pins sie laufen. `info` listet die eingerichteten Bluetooth-Geräte; die Diagnose-Seite ergänzt Zeilen mit
  bekannter Adresse um den Gerätenamen.

## 0.2.65 – 2026-12-26

**Neu**
- **Diagnose-Seite im Browser** *(Beta)*: neben dem Online-Flasher unter `…/simple-open-camper/diagnose/` (Chrome/Edge,
  USB, Deutsch/Englisch/Spanisch/Französisch). „So geht’s“ in drei Schritten für Einsteiger, Live-Log mit Filter und
  farbigen Fehlern, alle Diagnose-Befehle als Knöpfe in Gruppen (Updates mit Rückfrage), Absturz-Erkennung, „Bericht erstellen“ (info/boot/tasks + Log, private Angaben unkenntlich) und
  Bildschirmfoto als PNG. Im README und im Flasher verlinkt.
- **Bus-Mitschnitt-Assistent für CAN, NMEA 2000, LIN, RS485 und NMEA 0183** *(Beta, an keinem Bus getestet)*: auf der
  Diagnose-Seite Bus und Zahl der Signale/Tasten wählen, 10 s Ruhe aufnehmen, dann Signal 1, 2 … einzeln betätigen –
  die Seite nennt je Signal die Kennung, das Byte und das Bit (NMEA 0183: das Feld), das sich nur dabei ändert, und
  speichert Ergebnis und Rohdaten. Sechs Zeilen für Vergleichswerte (z. B. Temperatur, Batteriespannung, Füllstand
  am Original-Bedienteil) kommen mit ins Ergebnis, damit sich diese Werte in den Daten finden lassen. Neuer serieller Befehl `mitschnitt can|lin|rs485|nmea` (meldet nur Änderungen,
  nennt die benutzte Schnittstelle). Das Panel hört nur mit: CAN läuft währenddessen „nur mithören“, an der seriellen
  Leitung wird nur ein RX-Pin auf eine freie UART gelegt (auch am Pin eines laufenden Moduls möglich).
- **Waveshare 8-Relais-Platine als Satellit** *(Beta, ungetestet)*: ESP32-S3-ETH-8DI-8RO mit 8 Relais (am
  I²C-Baustein TCA9554), 8 Eingängen mit Optokoppler und RS485. Eigene Firmware im Online-Flasher („Waveshare
  8-Relais“, Umgebung `satellite-relay8`); Relais und Eingänge werden beim ersten Start angelegt. Wiki: Satelliten →
  Chips und Platinen.

**Verbessert**
- **P4: Speicheraufteilung 2 × 7 MB** *(Beta)*: Die Firmware der Waveshare-4"-Panels und der NMEA-2000-Edition war
  seit 0.2.56 größer als der 6-MB-Programmbereich und startete nicht mehr. Alle P4-Panels bekommen deshalb 2 × 7 MB
  Programm (Dateisystem 1,9 statt 3,9 MB). Einmal im Online-Flasher „Nur Firmware“ aufspielen: Die Einstellungen
  bleiben, Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start von selbst um. Updates über die App gehen mit der
  alten Aufteilung weiter, solange die Firmware unter 6 MB bleibt; sonst meldet das Panel, dass einmal der
  Online-Flasher nötig ist.
- **Startbild kleiner**: Die eingebauten Startbilder sind stärker gepresst (JPG-Qualität 10, beim großen Panel 39 statt 169 KB; Originale unter `assets/original/`) – mehr
  Platz für neue Funktionen. Ein eigenes Startbild von der SD-Karte hat wie bisher Vorrang.
- **Waveshare 4.3B: genauere Startmessung** (Issue #16): Der Befehl `boot` zeigt beim 4.3B den Startbild-Schritt in
  Teilen (Schalter, SD-Karte, Bild, erstes Zeichnen), um den fehlenden internen Speicher zu finden. Nur beim 4.3B,
  ohne Wirkung auf den Betrieb.

**Behoben**
- **P4-Firmware auf Englisch, Spanisch und Französisch blieb schwarz** (Issue #40): Seit 0.2.61 waren die
  Sprachvarianten der CrowPanel-P4-Firmware größer als der 6-MB-Programmbereich und starteten nach dem Flashen nicht.
  Die Übersetzungen liegen jetzt gepackt in der Firmware und werden beim Start ins PSRAM entpackt (rund 75 KB
  kleiner). Die deutsche Firmware war nicht betroffen.
- **Größenprüfung beim Bauen auch für die Panels**: Eine Firmware, die nicht in ihren Programmbereich passt, bricht
  den Bau jetzt mit einer Fehlermeldung ab, statt veröffentlicht zu werden (bisher nur bei den Satelliten).
- **Bildschirmfoto über USB startete das Panel neu**: Schrieb Bluetooth während der Übertragung Meldungen ins Log
  (z. B. eine fehlgeschlagene Akku-Verbindung), griff nach 5 s der Watchdog. Während des Bildschirmfotos ist die
  Log-Ausgabe jetzt kurz stumm; eingestreute Log-Zeilen verderben das Bild auch nicht mehr.

## 0.2.64 – 2026-12-25

**Verbessert**
- **Swift/Sterling: Sargent EC480** *(Beta)*: Die ältere Anlage EC480 schaltet anders als die EC6xx (Kennung `00A`
  statt `00B`, ohne Dimmer- und Heizungsnachrichten). S.O.C. erkennt das jetzt von selbst und schaltet Innen- und
  Vorzeltlicht wie das Original-Bedienteil. Neu ist der Schalter „Fahrzeugbatterie gewählt“ (Batterie-Wahl wie am
  Bedienteil). Grundlage ist ein Mitschnitt eines Nutzers; Schalten selbst ist noch ungetestet.

**Behoben**
- **Satellit: irreführende Meldung beim Schalten**: Scheiterte ein Schaltbefehl, weil das Schalten nicht erlaubt war
  oder der Zustand fehlte, stand im Debug-Log „Nonce veraltet“. Jetzt steht dort der echte Grund.

## 0.2.63 – 2026-12-25

**Neu**
- **Panel-Info-Kacheln** *(Beta, Issue #32)*: Solange das Debug-Log an ist, gibt es unter „Panel-Info“ Werte für
  Kacheln und Regeln: Laufzeit, freier interner Speicher, größter freier Block, Tiefstwert seit dem Start, freies PSRAM,
  WLAN-Signal und „Letzter Neustart unerwartet“ (Absturz, Watchdog, Spannungseinbruch; Grund in der Unterzeile). Ohne
  Debug-Log keine Werte. Kein Task, kein Puffer – die Werte werden erst beim Anzeigen gelesen. Im Build abschaltbar
  (`WITH_PANEL_INFO`).
- **Fingerabdruck für die automatische Erkennung** *(Beta)*: Die Liste „Nicht erkannte Bluetooth-Geräte“ zeigt hinter
  der Hersteller-ID die ersten Bytes der Herstellerdaten. Beim Zuordnen von Hand schreibt das Panel eine Zeile
  „Fingerabdruck: …“ ins Protokoll (Typ, Name, Dienste, Hersteller-ID, Daten, Dienstdaten, MAC-Anfang) – zum Einschicken,
  damit wir die Erkennung erweitern können ([#39](https://github.com/cyclemat/simple-open-camper/issues/39)).

**Verbessert**
- **Automatische Erkennung erweitert** *(Beta, Merkmale aus aiobmsble, Apache-2.0)*: Topband-Akkus (Offgridtec,
  Wattstunde u. a.) werden an Dienst FFE0 mit Hersteller-ID 0x0000/0xFFFF ohne Dienstdaten erkannt, JK-BMS mit
  geändertem Namen an der Hersteller-ID 0x0B65/0x4B4A, Daly zusätzlich am Namen „LC???S-…“. Der Topband-Treiber nimmt
  jedes Nicht-Hex-Zeichen als Rahmenstart (für weitere Topband-Marken).

## 0.2.62 – 2026-12-25

**Neu**
- **Wattstunde-Akkus (App „WATTSTUNDE“)** *(Beta, an keinem Akku getestet)*: Der Typ „Offgridtec / Topband /
  Wattstunde“ liest jetzt auch die Rahmen der Wattstunde-Akkus (Startzeichen 0xE8 statt `m`; dieselbe
  Topband-Technik). Vorher kam von diesen Akkus kein gültiger Rahmen an. Zuordnung weiter von Hand (kein fester Name).
  Neue Wiki-Seite „Wattstunde“. Wattstunde Nova („BT-Battery“) läuft wie bisher über „PowerBoozt / Wattstunde Nova“.
- **KA Solar / KickAss MPPT** *(Beta, an keinem Regler getestet)*: Neuer Bluetooth-Treiber für die MPPT-Laderegler
  mit der App „KA Solar“ (Modbus über FFE0/FFE1). Batterie (SoC, Spannung, Ladestrom, Temperatur), Solar (Spannung,
  Leistung), Last, Ladephase, Fehler im Klartext, Ertrag heute/gesamt, Modell und Firmware. Der **Lastausgang** lässt
  sich am Panel in der Detailansicht ein- und ausschalten (mit Rückfrage, wie in der App). PV-Leistung aus einem
  Register, das die App nicht liest (Vermutung; sonst Ladeleistung). Zuordnung von Hand (kein fester Name).
  Einstellungen, Werksreset und Ausgleichsladung bewusst nicht. Neue Wiki-Seite „KA Solar“.

## 0.2.61 – 2026-12-24

**Neu**
- **Shelly-Messgeräte per Bluetooth** *(Beta, an keinem Shelly getestet; Victron-Beta #10)*: Shelly PM Mini und EM
  (Leistung, Strom, Spannung, Energie) sowie die Messwerte der Plus Uni (Spannung, Eingänge, Zähler, Temperatur) erscheinen
  am Panel als eigene Werte unter **„Shelly BT“** – für Kacheln und Regeln, auch bei Geräten ohne Schaltkanal. Der Editor
  zeigt sie in der Shelly-Liste. Die Werte der Plus Uni stehen nur noch an der ersten Kanal-Kachel (vorher an jeder).
- **Shelly per WLAN (MQTT): Leistung und Energie an der Kachel** *(Beta)*: Gen2+ (`apower`/`aenergy`, z. B. Plus 1PM)
  und Gen1 mit Messung (`relay/N/power`, `relay/N/energy`, z. B. Shelly 1PM, 2.5, Plug S).
- **Senso4s** *(Beta, Victron-Beta #2)*: Ist eine Senso4s-Waage eingerichtet, sucht das Gerät alle 5 Minuten 15 Sekunden
  lang aktiv – die Werte kommen nicht immer beim passiven Lauschen an.
- **PowerBoozt- und Wattstunde-Nova-Akkus** *(PowerBoozt an einem 200-Ah-Akku getestet, Nova Beta)*: Akkus, die sich als
  „BT-Battery“ melden, werden bei der Suche erkannt und liefern Ladezustand, Spannung, Strom, Temperatur, Zyklen,
  Nennkapazität, Zellspannungen und Alarme. Nur lesen, keine PIN.
- **Gree-Klimaanlagen im WLAN** *(Beta: mit einer Berger Arktar Roof 3600 getestet)*: Klimaanlagen mit der App „Gree+“
  erscheinen als Kachel „Klima“ – Ein/Aus, Modus, Soll 16–30 °C, Lüfter und Raumtemperatur; Schlafmodus, Licht und
  LED-Licht als eigene Schalter. Viele Geräte stammen von Gree und werden unter anderen Marken verkauft. Direkt im WLAN,
  ohne Cloud. Einrichten unter Gas/Heizung, ab Werk aus.
- **ArSilicii-Elektroblöcke (TTK-Bus)** *(Beta, an keinem Fahrzeug getestet)*: neuer RS485-Modus „ArSilicii“ für
  Elektroblöcke mit TTK-Bus (z. B. CP5L24, AL-BK20, Bedienteil CP5-TTK; italienische Reisemobile wie Rimor, Giottiline).
  Am Panel hängt dafür ein LIN-Modul (TJA1021) statt eines RS485-Wandlers. Das Panel hört mit und zeigt Aufbau- und
  Starterbatterie, Frisch- und Grauwasser, Landstrom, Sicherung, Überlauf sowie Licht, Außenlicht und Pumpe – als
  Kacheln und auf der Seite „E-Block“. Mit der Option „Bedienteil ersetzen“ (Bedienteil abgesteckt) ist das Panel selbst
  Master und schaltet Licht, Außenlicht und Pumpe. Für andere Blöcke (z. B. „S-TTK“) gibt es einen **Mitschnitt** über
  die serielle Konsole (Ausgabe auch im Debug-Log): `ars assistent` führt Schritt für Schritt durch (Licht, Pumpe, Tasten …),
  `ars mitschnitt [roh]` schreibt frei mit.
  Protokollwissen aus ars2mqtt (nur Wissen, eigene Umsetzung). Wiki: E-Blocks → ArSilicii.
- **Truma iNet X mit Dieselheizung** *(Beta)*: Neuer Schalter in der Weboberfläche unter Gas/Heizung, damit als Energie
  „Diesel“ statt „Gas“ angezeigt wird. Ändert nur die Beschriftung.

**Behoben**
- **RS485-Optionen wurden nicht gespeichert** *(Beta)*: Wurde nur eine Option umgeschaltet (z. B. „Schalten erlauben“
  bei Nordelettronica oder „Last-Ausgang schalten erlauben“ bei Solar), blieb die Einstellung unverändert – das Panel
  verglich die Optionen nicht. Jetzt wird gespeichert und der Anschluss neu gestartet.
- **Seite „E-Block“ mit Swift/Sterling am Satelliten** *(Beta)*: Kam der Swift/Sterling-CAN über einen Satelliten, blieb
  die ganze Seite leer („Kein E-Block eingerichtet“) – sie kannte nur den CAN direkt am Panel. Jetzt zeigt sie auch die
  Werte und Lichter vom Satelliten (Editor-Vorschau ebenso).
- **Satellit: Wasserwaage (MPU-6050) antwortet nicht mehr**: Der Satellit fragte den Sensor weiter alle 100 ms ab und
  füllte das Log mit I²C-Fehlern. Jetzt meldet er nach 3 s „MPU-6050 antwortet nicht mehr“ und versucht es jede Minute neu.
- **Shelly per Bluetooth: Schalten scheitert an der Kopplung** *(Beta, an keinem Shelly getestet; Victron-Beta #15)*:
  Neuere Shelly-Firmwares (z. B. 2.0.3) verlangen eine gekoppelte, verschlüsselte Verbindung und lehnen außerhalb des
  Kopplungsmodus neue Kopplungen ab. Neu: Knopf **„Koppeln“** beim Shelly (erst in der Shelly-App die Bluetooth-Kopplung
  starten, dann drücken); eine gespeicherte Kopplung wird gleich beim Verbinden genutzt; klare Meldung „nicht gekoppelt“
  statt „nicht erreichbar – in Reichweite?“; beim Entfernen wird auch die Kopplung gelöscht; Antippen schickt den
  gewünschten Zustand statt „Umschalten“ (kein An-Aus-An mehr bei langsamer Verbindung). Kopplungsstand im Debug-Log.
- **iNet X entkoppeln löschte unter Umständen alle Bluetooth-Kopplungen** (auch Shelly, Super B, Hymer). Jetzt nur noch
  die des iNet X.
- **Victron-Display: „Andere Bluetooth-Geräte in der Nähe“** *(Beta)*: Nicht erkannte Akkus lassen sich wie am Panel von
  Hand einem Typ zuordnen (JBD, JK, Daly …); Daly wird zusätzlich am Namen „DALY…“ erkannt (Issue #11).
- **Victron-Export**: fehlende Kopfdateien (`psram_alloc.h`, `app_config.h`, `pt_ext.h`, `wsens.h`, `sat_sens.h`) werden
  mitkopiert – daran scheiterte der Bau der Victron-Beta 0.2.57.
- **CYD ohne SD-Karte**: versucht die Karte für das Debug-Log nur noch dreimal statt alle 30 s (jeder Versuch belegte den
  SPI-Bus, Victron-Beta #12).
- **Uhr der Satelliten-Displays**: Wochentag in der eingestellten Sprache statt immer Deutsch.
- **Victron am GX senden**: Heizungen werden zusätzlich beim Auswählen auf den Gerätetyp geprüft (Befehle prüften das schon).

**Verbessert**
- **Mehr Bluetooth-Kopplungen**: Panels und Satelliten merken sich jetzt 10 statt 3 gekoppelte Geräte (iNet X, Hymer,
  Super B, Shellys mit neuer Firmware …). Vorher fiel beim vierten Gerät die älteste Kopplung heraus.
- **SD-Sicherung** enthält jetzt auch Regeln, Akkus/Bluetooth-Geräte, Benachrichtigungen, Wasserwaage, RS485, Sensoren am
  Kabel, virtuelle Schalter, Wetter, Ton, Zigbee-Kacheln und Shelly per Bluetooth. Nicht dabei: Freigaben zum Steuern,
  Kopplungen, Alarm-Code. Ältere Sicherungen ohne Regeln lassen vorhandene Regeln beim Einspielen stehen.
- **Info-Seite im Editor**: „Dateisystem 16 KB belegt von 3968 KB“ statt „16 von 3968 KB“.

## 0.2.60 – 2026-12-24

**Neu**
- **Lüftersteuerung für PC-Lüfter** *(Beta, an keinem Lüfter getestet)*: Neuer Sensortyp „Lüfter“ am Satelliten und
  unter „Sensoren am Kabel“ am Panel – z. B. für den Lüfter hinter dem Kühlschrank. 4-polige Lüfter über die PWM-Ader,
  3- und 2-polige über einen MOSFET. Regelt selbst nach einer Temperatur (ein ab / volle Leistung ab, ab Werk 30 / 39 °C
  für Absorber-Kühlschränke, Mindestleistung, 2 K Hysterese), Anlaufzeit mit voller Leistung für 3-/2-polige Lüfter, Drehzahl über die Tacho-Ader (3-polig im
  kurzen Messfenster), Meldung „Störung“, wenn er nicht dreht. Im Hauptpanel: Lüfter (Leistung einstellbar oder aus =
  von Hand, bleibt gespeichert), „Automatik“, Drehzahl, Leistung und Temperatur. Fehlt die Temperatur, läuft er voll.
  Ab Werk kein Lüfter eingerichtet; im Build abschaltbar (`fan` bzw. `SENS_FAN`).

**Behoben**
- **H2-Funkmodul als BT-Modul: Update über das Panel** *(Beta, am Gerät noch nicht getestet)*: Lief das H2 als
  Bluetooth-Funkteil, bot „Info“ nur den Knopf für das C3-BT-Modul an – der passt beim H2 nicht („Modul meldet sich
  nicht im Updater“). Jetzt startet derselbe Knopf das Panel einmal in einen Update-Start: Bluetooth bleibt dabei aus,
  das H2 wird auf Zigbee umgeschaltet, beide Programme des Moduls werden aktualisiert (nur was wirklich neuer ist) und
  danach startet das Panel normal – das H2 läuft dann wieder als BT-Modul. Dauer etwa 3 bis 5 Minuten. Mit SD-Karte
  („Aus SD-Datei“) braucht es `zigbee-modul-h2.bin` und `h2-bt-programm.bin`.
- **H2-Funkmodul: Versionsanzeige**: Das Bluetooth-Programm des H2 beantwortet die Versionsabfrage jetzt selbst. Vorher
  stand unter „Info“ beim H2 immer „älter als 0.2.43“. Wirkt, sobald das Modul das neue Bluetooth-Programm hat.

**Verbessert**
- **Swift/Sterling: Mitschnitt über USB** *(Beta)*: Neuer serieller Befehl `swift mit [alle] [Sekunden]` an Panel und
  Satellit – zeigt die Nachrichten auf dem CAN-Bus direkt in der Konsole am PC (Befehle `00B` jedes Mal, sonst nur
  Änderungen), endet von selbst und listet am Ende alle Kennungen. `swift` zeigt zusätzlich den letzten Schaltversuch
  (gesendet oder warum nicht) und die CAN-Zähler, `swift schalte <1-5>` schaltet von der Konsole aus. Damit lässt sich
  klären, warum das Schalten am Sargent EC480 nicht reagiert. Läuft nur auf Befehl.
- **Swift/Sterling am Satelliten: Rohdaten in der Weboberfläche** *(Beta)*: Die Karte „Swift/Sterling-CAN“ zeigt unter
  „Rohdaten vom Bus“ die zuletzt empfangenen Bytes je Nachricht. Fehlt ein Wert (z. B. die Außentemperatur), sieht man
  dort, was der Wohnwagen tatsächlich sendet. Am Panel gibt es dafür weiter den seriellen Befehl `swift`.
- **Swift/Sterling von einem Nutzer getestet**: Am Sargent EC480 (am Satelliten) laufen die Werte; die Außentemperatur
  fehlt dort noch (wird anhand der Rohdaten geklärt), Lichter schalten ist noch ungetestet.

## 0.2.59 – 2026-12-23

**Neu**
- **Swift/Sterling-CAN jetzt auch an den Satelliten** *(Beta, an keinem Wohnwagen getestet)*: Ein CAN-fähiger Satellit
  (ESP32, C3, C6) kann die Sargent-Elektrik eines Swift/Sterling-Wohnwagens am CAN-Bus mitlesen und die Werte (Batterien,
  Ströme, Temperaturen, Luftfeuchte, Warnungen, Heizungszustand, Lichter) als Punkte ans Hauptpanel weitergeben – dort
  als Kacheln, in Regeln und als Melder der Alarmanlage, wie bei jedem Satelliten. Einrichtung in der Satelliten-
  Weboberfläche (Karte „Swift/Sterling-CAN“, RX/TX des CAN-Transceivers, 125 kbit/s). Genau wie am Panel lassen sich
  **Innen-, Vorzelt- und Eingangslicht sowie die zwei Dimmer schalten und dimmen** – aber nur, wenn „Lichter schalten
  und dimmen erlauben“ gesetzt ist (ab Werk aus; sonst wird nur mitgelesen). Der CAN-Bus des Satelliten gehört dabei
  Swift/Sterling allein – Fahrzeug-CAN und Swift/Sterling nicht gleichzeitig.

## 0.2.58 – 2026-12-23

**Verbessert**
- **Victron-Übersicht auf dem CrowPanel Advanced 5" (800 × 480)** *(Beta, an echter 5"-Hardware noch nicht getestet;
  nach Vorlagen von wec-iis, #31/#33/#34)*: Auf dem kleinen 800 × 480-Panel überlappten sich in der Victron-Übersicht
  lange Texte (Sensornamen wie „NIVI Temp Innen“, Akku-Werte, Füllstände). Namen werden jetzt sauber ein- bzw.
  zweizeilig gekürzt, der Batterie-Ring zeigt Spannung/Strom/Leistung zweizeilig, und die Quellenzeile („Cerbo GX“,
  „Bluetooth“) erscheint nur noch, wenn es verschiedene Quellen gibt. Betrifft **ausschließlich** den 5"-Build
  (`crowpanel-p4-5`); alle anderen Panels – auch die Waveshare-800 × 480-Modelle – bleiben unverändert.

## 0.2.57 – 2026-12-22

**Neu**
- **RAM-Spur in den S3-Panels** *(Beta, an echter Hardware noch nicht geprüft)*: Der serielle Befehl `ramspur an`
  zeichnet beim nächsten Start einmal auf, wer internen Speicher anfordert (Größe, Startschritt, Task, Aufrufer);
  `ramspur` gibt die Liste aus, `ramspur aus` nimmt die Vormerkung zurück. Hilft bei Speicherproblemen wie am
  Waveshare 4.3B (#16), ohne Sonder-Firmware. Ab Werk aus und nur für diesen einen Start; sonst kostet sie keinen
  Speicher (die Umleitungen rufen nur das Original auf, etwa 1 KB Code im IRAM). Bisher nur im Selbstbau.

**Behoben**
- **CYD 2,8": Touch tot nach Einschalten des Debug-Logs** (Victron-Beta #12) *(Beta, an keinem CYD getestet)*: Touch
  und SD-Kartenslot teilten sich im Chip denselben SPI-Baustein. Jede Suche nach einer Speicherkarte (ohne Karte alle
  30 s) hängte dem Touch den Dateneingang ab – das Bild lief weiter, Antippen ging nicht mehr. Der Touch läuft jetzt
  über Software-SPI an denselben Pins (nichts umstecken). Betrifft Victron-Display und CYD-Zusatzdisplay.

## 0.2.56 – 2026-12-22

**Neu**
- **Panel-Werte an den Victron GX senden** *(Beta – noch nicht alles getestet: bisher nur mit Simulator am Cerbo, noch
  nicht mit echtem Panel)*: Einstellungen → Victron → Karte
  „An Victron GX senden“. Ausgewählte Tanks und Gasflaschen, Temperaturen (auf Wunsch mit Luftfeuchte) und Akkus des
  Panels erscheinen am GX-Display, in der Remote Console und in VRM als eigene Geräte. Nur Anzeige: Das Panel schickt nie
  Ladegrenzen oder Steuerwerte, ein Panel-Akku wird nie BMS für DVCC. Ab Werk aus; braucht den Treiber „soc-gx“ auf dem
  GX. Werte, die vom GX oder von Victron stammen, lassen sich nicht auswählen, und das Panel liest die eigenen Geräte
  nicht vom GX zurück (kein Kreislauf). Beim Ausschalten meldet sich das Panel am GX ab. Serieller Befehl `gxout`.
  Akkus legt der Treiber nur an, wenn am GX der Batteriemonitor fest gewählt ist (nicht „Automatisch“) – so wird ein
  Panel-Akku nie Batteriemonitor des GX. Tanks, Temperaturen und Akkus gehen auch mit der normalen Venus-OS-Version
  (getestet mit v3.72).
- **Schalter, Heizungen und Melder am Victron GX** *(Beta, nicht an echter Hardware getestet)*: In derselben Karte lassen
  sich jetzt auch Lichter und Schalter (Zigbee, Shelly, WLED, virtuelle Schalter, Satelliten …), Heizungen (Truma,
  Alde, iNet X, Dieselheizung per Bluetooth …) sowie Tür-/Fensterkontakte, Wasser- und Bewegungsmelder auswählen. Am
  GX erscheinen sie als Schalterkarten bzw. als Eingänge (nur Anzeige), auf Wunsch nach Karten gruppiert. **Das geht
  zurzeit nur mit Venus OS v3.90-beta21 oder neuer** (am GX Update-Kanal „Beta“); unter v3.72 fehlen sie. Eine Heizung belegt je Bedienelement (Temperatur, Modus,
  Lüfter, Boiler, Energie) einen der 32 Plätze, bis zu 6; der Editor zählt mit.
  **Bedienung vom GX** nur mit eigenem Schalter „Bedienung vom GX erlauben“ (ab Werk aus, mit Rückfrage, wie „Auch in
  VRM zeigen“ nicht in der Sicherung): Dann lassen sich die Karten am GX-Display und in der Remote Console schalten; das
  Panel prüft jeden Befehl selbst (Alter, Auswahl, Katalog-Revision, Sperren) und führt ihn wie ein Antippen aus. Eine
  eben frei gewordene Gerätenummer wird nicht gleich neu vergeben. Schalter, die am Panel eine Rückfrage oder einen
  Code brauchen (z. B. Alarmanlage, Lader/Wechselrichter), und Einträge mit „Am GX nur anzeigen“ bleiben am GX gesperrt.
  In VRM erscheinen die Schalter nur mit dem zusätzlichen Schalter „Auch in VRM zeigen“. Braucht den Treiber soc-gx ab
  v0.5. Serieller Befehl `gxout` zeigt die Befehle vom GX, `gxout set {…}` spielt einen zum Test ein.
- **GPS-Position an den Victron GX** *(Beta, nicht an echter Hardware getestet)*: In derselben Karte lässt sich die
  GPS-Position des Panels (GPS-Modul am Kabel, Meshtastic oder Handy) auswählen – höchstens eine je Panel, nur Anzeige.
  Am GX erscheint ein GPS-Gerät mit Position, Geschwindigkeit, Kurs, Höhe und Satelliten; ist der GX mit VRM verbunden,
  geht die Position auch dorthin (Karte, Verlauf, Geofence). Gesendet wird die Position, solange sie am Panel gilt
  (GPS-Modul höchstens 10 s alt, Meshtastic bis 15 min, Handy bis 24 h nach der letzten Meldung), sonst „kein Fix“;
  Geschwindigkeit und Kurs nur von einer höchstens 90 s alten Position. Im Stand höchstens alle 5 s. Eine GPS-Maus
  am GX hat Vorrang. Positionen vom GX oder vom NMEA 2000 gehen nie zurück an den GX. Geht auch mit der normalen Venus-OS-Version; braucht den Treiber soc-gx ab v0.5.
  Wiki: Node-RED-Hinweise (ungetestet) und Simulator zum Testen ohne Panel.

**Verbessert**
- **Mehr freier Arbeitsspeicher auf den ESP32-S3-Panels** (gemessen am Waveshare 7B: nach dem Start 65 statt 41 KB frei,
  Tiefstwert beim Start 17 statt 8 KB): Warteschlangen werden erst bei Bedarf angelegt, Tabellen der Victron-Übersicht,
  der Sensoren am Kabel und des Fahrzeug-CAN sowie der Stapel des Satelliten-Empfangs liegen im PSRAM.
- **RAM-Spur** (nur für Entwickler, Selbstbau mit `SOC_RAMSPUR=1`): Der Befehl `ramspur` listet jede Anforderung an
  internem Speicher mit Größe, Startschritt und Aufrufer. Release-Firmwares enthalten das nicht.

**Behoben**
- **Zwei Panels am selben MQTT-Broker warfen sich gegenseitig hinaus**: Die Client-ID für den Cerbo GX und für
  Zigbee2MQTT/Home Assistant wurde aus dem Herstellerteil der MAC-Adresse gebildet und war damit auf allen Panels gleich.
  Jetzt nimmt sie die gerätespezifischen Bytes.
- **Schnittstelle blockiert, obwohl das Gerät nie eingerichtet wurde**: Votronic oder Hobby „am Kabel“ eingeschaltet, aber
  ohne eingetragenen Pin, hielten trotzdem eine serielle Schnittstelle frei – das BT-Modul fand dann keine mehr. Außerdem
  übernehmen Votronic und Hobby nie mehr die Schnittstelle, die das BT-Modul schon nutzt.
- **Neustart-Schleife mit BT-Modul ohne freie Schnittstelle** (seit 0.2.54): War das BT-Modul eingeschaltet, aber
  keine serielle Schnittstelle mehr frei (GPS, Modem, Votronic … belegen sie), startete Bluetooth nicht – der
  Verbindungsaufbau zu eingerichteten Bluetooth-Geräten lief trotzdem los und das Panel stürzte wenige Sekunden nach
  dem Start ab. Jetzt bleibt Bluetooth in diesem Fall einfach aus; der Grund steht unter RS485/CAN beim BT-Modul.

## 0.2.55 – 2026-12-21

**Neu**
- **Mastervolt MasterBus** *(Beta, an keinem Mastervolt-Gerät getestet; nur lesen)*: Das Panel hängt sich an den
  MasterBus (CAN, 250 kbit/s) und zeigt die Messwerte der Geräte – CombiMaster, ChargeMaster, MasterShunt, MLI Ultra,
  DC Distribution und andere. Die Geräte beschreiben ihre Werte selbst (Namen, Einheiten, Auswahltexte); alles steht
  in der Geräteliste unter „MasterBus“. Messwerte gibt es nur auf Anfrage, deshalb muss „Geräte abfragen (Panel
  sendet)“ eingeschaltet werden; ohne Mastervolt-Bedienpanel am Bus sendet das Panel auch dessen Lebenszeichen.
  Mit dem eigenen Schalter „Geräte schalten (Panel sendet)“ (ab Werk aus, mit Rückfrage) bedient das Panel, was ein
  Gerät selbst als bedienbar meldet – wie ein EasyView ohne Anmeldung: Wechselrichter, Lader, Landstromgrenze,
  DC-Kanäle; danach liest es zurück. Einstellungen und Grenzwerte der Geräte ändert das Panel nie. Einstellungen →
  RS485 / CAN → CAN-Bus, serieller Befehl
  `masterbus`. Protokollwissen aus dem Projekt keesverruijt/masterbus (Apache-2.0), eigene Umsetzung.
- **Mastervolt Mass Combi am seriellen Anschluss** *(Beta, an keinem Gerät getestet)*: Ältere Mass Combi
  ohne MasterBus lassen sich über die serielle Buchse (QRS232, 19200 Baud) lesen – Batteriespannung und Ladestrom,
  Netz-Eingang, Ausgang, Landstrom, Lader/Wechselrichter an, Störung, Ladephase. Das Panel fragt nur vier
  Messwert-Register ab oder hört nur mit. Mit dem eigenen Schalter „Steuern erlauben“ (ab Werk aus, mit Rückfrage)
  lassen sich Lader und Wechselrichter schalten und die Landstromgrenze ändern – wie an der Original-Fernbedienung;
  Einstellungen wie Ladespannungen ändert das Panel nie. Nur über einen galvanisch
  getrennten Pegelwandler anschließen (5 V, Masse = Batterie-Minus). Einstellungen → Sensoren, serieller Befehl
  `masscombi`. Belegt ist das Protokoll nur am Mass Combi 12/2200-100.
- **Weboberfläche: GX-Einstellungen in der Live-Ansicht** *(Beta, am Gerät ungetestet)*: Auf einer Seite
  „Victron-Übersicht“ zeigt der Reiter „Einstellungen“ jetzt das Menü des Cerbo GX wie am Panel – Bereiche durchblättern,
  Schalter, Auswahl und Zahlen ändern. Alles außer den Anzeige-Einstellungen des GX fragt vorher nach. Die Werte des GX
  holt das Panel nur, solange der Reiter offen ist.
- **Iceco-Kühlboxen** *(Beta, an keinem Gerät getestet)*: Kompressor-Kühlboxen von Iceco mit Bluetooth – Ist- und
  Soll-Temperatur je Zone, an/aus, ECO und Bordspannung; Ein/Aus und Soll −22 … +10 °C bedienen. Weil schon das
  Verbinden eine ausgeschaltete Box einschaltet, bleibt das Panel dauerhaft verbunden. Iceco-App vorher trennen.
  Protokollwissen aus dem Projekt jeremyroe/HA-Iceco-Integration (MIT), eigene Umsetzung.

**Verbessert**
- **Weboberfläche: Verbindungssymbole in der Vorschau-Leiste zeigen den echten Zustand** – das WLAN- und das
  MQTT-Symbol neben der Uhr sind grün, wenn verbunden, rot bei einem Fehler und blass, wenn ausgeschaltet
  (mit Hinweistext beim Darüberfahren).

**Behoben**
- **Bluetooth: nach jedem Start rund 3,5 Minuten kein Empfang** *(Beta – am Gerät noch nicht bestätigt; Issue #7, #19,
  #28)*: Der Filter auf die eingerichteten Geräte (Whitelist) bekam die Adressen seit 0.2.8 in verdrehter
  Byte-Reihenfolge und ließ deshalb gar nichts durch – bis ein Wächter ihn nach zwei Minuten abschaltete. Jetzt stehen
  die richtigen Adressen drin. Ein verbundener Akku (sendet dann keine Werbepakete) gilt nicht mehr als „verstummt“;
  mit Hobby, Votronic, FreshJet, CARAWATER oder iPixel hört das Panel weiter alle Geräte. Mit eingeschaltetem
  Debug-Log stehen die gefilterten Adressen im Log.
- **Wasser- und Akku-Fenster zeigen das gewählte Symbol** *(Issue #30)*: Im Fenster, das sich beim Antippen öffnet,
  stand immer das feste Symbol (Badewanne bzw. Geräteart) statt des im Editor gewählten Symbols der Kachel.

## 0.2.54 – 2026-12-20

**Behoben**
- **Neustart-Schleife mit GPS und BT-Modul zugleich**: Das BT-Modul sucht sich seine serielle Schnittstelle selbst
  (von oben, am P4 zuerst UART4) und kannte dabei GPS, Meshtastic, Modem und N-BUS nicht. Lag eines davon auf
  derselben Schnittstelle, riss das BT-Modul ihm den Treiber weg und das Panel stürzte nach jedem Start ab. Jetzt
  weicht das BT-Modul aus, fasst eine belegte Schnittstelle nicht mehr an, und GPS, Meshtastic, Modem, N-BUS und die
  Heizung am Kabel lehnen die Schnittstelle des BT-Moduls ab.
- **Debug-Log ohne Speicherkarte brauchte zu viel Arbeitsspeicher** (Victron-Beta #12) *(Ursache vermutet, nicht
  nachgestellt)*: Geräte ohne PSRAM (Victron-Display CYD, kleine Satelliten) sammelten ohne Karte bis zu 16 KB im
  internen Speicher und waren danach im WLAN nicht mehr erreichbar. Jetzt höchstens 2 KB; das Log steht weiter im
  Ringpuffer und lässt sich in der Weboberfläche ansehen.

**Verbessert**
- **BT-Modul zeigt seine Schnittstelle**: In der Statuszeile steht jetzt, welche serielle Schnittstelle das Modul
  belegt (z. B. „UART4“).
- **Wiki Swift / Sterling**: Aderfarben der Sargent-Datenleitung und wie man sie vor dem Anklemmen nachmisst.

## 0.2.53 – 2026-12-20

**Neu**
- **Swift- und Sterling-Wohnwagen am CAN-Bus** *(Beta, an keinem Wohnwagen getestet)*: Das Panel liest den Bus der
  Sargent-Elektrik mit (125 kbit/s): Fahrzeug- und Aufbaubatterie, Ströme (Batterie, Solar, Landstrom), Innen- und
  Außentemperatur, Luftfeuchte, Pumpe, Landstrom, Warnungen (Frost, Batterien, Überstrom) und den Zustand der
  Alde-Heizung (Sollwert, Elektro-Stufe, Gas, Warmwasser, Störungen). Alles steht in der Geräteliste unter „Swift“ und
  als ganze Seite **„E-Block“**. Innen-, Vorzelt- und Eingangslicht sowie die beiden Dimmer lassen sich schalten –
  nur, wenn „Lichter schalten und dimmen (Panel sendet)“ eingeschaltet ist; ab Werk liest das Panel nur mit. Die
  Heizung wird nur angezeigt. Einstellungen → RS485 / CAN → CAN-Bus, serieller Befehl `swift`.
  Protokollwissen aus [holdestmade/swift-sterling-caravan-canbus-esphome](https://github.com/holdestmade/swift-sterling-caravan-canbus-esphome)
  (ohne Lizenz – nur das Wissen, eigene Umsetzung).

**Verbessert**
- **Kopfleiste ausgeblendet = mehr Platz** *(am Gerät noch nicht geprüft)*: Mit „Nur das Einstellungs-Symbol zeigen“
  dürfen Kacheln jetzt bis ganz nach oben in den Bereich der Leiste – am Panel und im Webeditor (dort verschwindet die
  Leiste in der Vorschau; die Seiten-Reiter bleiben klein oben links zum Umschalten). Wird die Leiste wieder
  eingeschaltet, liegen nach oben geschobene Kacheln hinter ihr, bis man sie herunterzieht.
- **Seite „E-Block“**: Werte zeigen ihre eigene Einheit (bisher immer Volt); bei vielen Werten rollt die Seite
  senkrecht, statt die Karten zu stauchen.

## 0.2.52 – 2026-12-20

**Neu**
- **Eigene MQTT-Topics** *(Beta, noch nicht an echter Hardware getestet)*: Unter Einstellungen → MQTT lassen sich
  bis zu 16 beliebige Topics eintragen. Jedes wird ein Gerät in der Liste („MQTT-Topics“) und damit **Kachel**: als
  **Wert** (Zahl oder Text, bei JSON über einen einfachen Pfad wie `DS18B20.Temperature` oder `sensors[0].val`) oder
  als **Schalter** (Zustands-Topic, Befehls-Topic, Inhalt für an/aus, auf Wunsch retain). Ohne Home Assistant,
  Zigbee2MQTT oder Discovery – für ESPEasy, Tasmota, eigene Basteleien. Serieller Befehl `mqttuser`.
- **Regeln mit MQTT** *(Beta)*: neuer Auslöser „MQTT-Topic … meldet“ (löst bei jeder Nachricht aus, auf Wunsch nur
  bei einem bestimmten Inhalt) und neue Aktion „MQTT senden an … Inhalt …“ (mit `{Name einer Kachel}` als
  Platzhalter, auf Wunsch retain). Die Werte der eigenen Topics sind auch ohne Kachel in Bedingungen nutzbar.

**Behoben**
- **Online-Update der Panel-Firmware fehlte in 0.2.51**: Der Abschnitt „Panel-Firmware“ (Einstellungen → Info) mit dem
  Knopf „Aus dem Internet aktualisieren“ war wegen eines Fehlers im Bau-Skript in keiner veröffentlichten Firmware
  enthalten. Jetzt wird er mitgebaut *(Beta, am Gerät noch nicht getestet)*. Wer 0.2.51 hat, muss einmal noch auf dem
  bisherigen Weg (Flasher oder Datei im Editor) aktualisieren.
- **Funkmodul (ESP32-H2)**: „Online-Update: Aktuell“ erschien schon, bevor das Panel online nachgesehen hatte – jetzt
  steht dort bis zur ersten Prüfung „Noch nicht geprüft“.
- **Funkchip (C6)**: Bei geöffneter Info-Seite fragte das Panel jede Sekunde den Funkchip nach einem Update und schrieb
  jedes Mal eine Warnung ins Protokoll. Die Antwort wird jetzt einmal geholt und gemerkt.

**Verbessert**
- **Panel auf Spanisch und Französisch**: rund 480 Texte, die bisher deutsch erschienen (Meldungen, Zustände,
  Gerätenamen von Starlink, GPS, Meshtastic, Modem, Kühlschrank, Heizung …), sind übersetzt; dazu 40 fehlende
  englische. Diagnosezeilen der seriellen Konsole bleiben deutsch.
- **Rotarex DIMES wurde nie erkannt** (Issue #25) *(Beta, am echten Sensor ungetestet)*: Der Sensor sendet mit derselben
  Hersteller-Kennung (0xFFFF) wie unsere Satelliten; der Satelliten-Zweig stand davor und verwarf jedes Paket – die Suche
  konnte ihn in 0.2.50 und 0.2.51 nicht finden. Jetzt wird zuerst auf Rotarex geprüft. Wer den Sensor ersatzweise bei den
  Bluetooth-Geräten (z. B. als „Dometic CFX“) eingetragen hat: Er wird dort nicht mehr verbunden und zeigt den Hinweis,
  ihn zu entfernen und unter Gas einzurichten; in der Handzuordnung taucht er nicht mehr auf.
- **Gas- und Tanksensoren statt „Mopeka“**: Die Rubrik und der Bluetooth-Protokoll-Schalter heißen jetzt „Gas- und
  Tanksensoren“ (Mopeka, Rotarex DIMES, Senso4s, Gasolina, SkyRC). **Suchdauer wählbar** (3, 10 oder 30 Minuten) mit
  Restzeit und „Suche beenden“ – für Sensoren, die nur selten senden. Vor dem Modell steht „Mopeka“ nur noch bei
  Mopeka-Sensoren.
- **Fehlende Zeichen am Display**: Der Pfeil „→“ in Menüpfaden, das tiefgestellte „₂“ in „CO₂“, die Kreise der
  Tanksonden-Anzeige und das französische „œ“ fehlen in der Panel-Schrift und erschienen als Lücke – ersetzt durch
  „>“, „CO2“, „•/–“ und „oe“.
- **Im Editor gewähltes Symbol gilt jetzt auch für Bluetooth-Kacheln** (AquaMeter, Akkus, Votronic …, Issue #30) – bisher
  zeigte das Panel dort immer das feste Symbol. Wer dort früher ein Symbol gewählt hat, sieht es jetzt.
- **Victron-Übersicht → Füllstände** (Issue #30) *(am Gerät ungetestet)*: Der AquaMeter zeigt dort die Liter, und
  Füllstand-Kacheln lassen sich antippen (öffnet das Fenster des Geräts; nicht bei Tanks des Cerbo GX).
- **Gas-/Tanksensor von Hand eintragen** *(Beta, an keinem Sensor getestet)*: Im Web-Editor unter Gas/Heizung per
  Bluetooth-Adresse und Typ – für Sensoren, die so selten senden, dass die Suche sie nicht erwischt (Rotarex DIMES).
- **Basis-Topic von Zigbee2MQTT** (Issue #29): Ein leeres Feld bedeutet die Vorgabe – das Feld zeigt sie jetzt als
  Platzhalter und nach dem Speichern an; `+` und `#` werden abgelehnt, Schrägstriche am Rand entfernt.
- **Speicher-Status am P4**: eigene Zeile für die interne Reserve, „gesamt“ zählt sie nicht mehr doppelt.
- Spanisch/Französisch: „Durchfluss“ war nicht übersetzt.
- **Weboberfläche: „Speichern“ lässt die Einstellungen offen.** Das Einstellungsfenster schließt nach dem Speichern
  nicht mehr von selbst (nur noch, wenn das Panel dafür neu starten muss).
- **Panel-Online-Update installiert nur noch eine neuere Version**: Ist das Panel schon aktuell, meldet der Knopf
  „Die Panel-Firmware ist aktuell“ und lädt nichts. Vorher holte er die veröffentlichte Firmware auch bei gleichem Stand
  noch einmal – ein Testbau wurde so durch die ältere Release-Fassung ersetzt.
- **Speicher (P4): Schutz gegen leeren internen Speicher** *(Beta)*: Empfangene WLAN-Daten liegen jetzt im PSRAM statt
  intern, und 48 KB interner Speicher bleiben für die Treiber (Funkchip, Display) reserviert. Vorher konnte viel
  Netzverkehr den internen Speicher fast leeren – der Funkchip antwortete dann nicht mehr, WLAN und Bluetooth fielen aus.
- **Wächter für den Funkchip** *(P4, Beta)*: Antwortet der WLAN-/Bluetooth-Chip länger als 2 Minuten nicht, startet das
  Panel einmal neu (nicht in den ersten 5 Minuten, nie zweimal hintereinander).
- **Bedienung bleibt flüssig, wenn der WLAN-Funkchip nicht antwortet** *(P4, Beta)*: Name und Signalstärke des WLANs
  werden nicht mehr bei jedem Bildaufbau und jeder Web-Anfrage beim Funkchip erfragt (je 5 s Wartezeit bei Ausfall).
  Die Update-Prüfungen für Panel und Zigbee-Modul laufen nicht mehr gleichzeitig.
- **MQTT ab Werk**: Ein neues Panel mit eingebautem Broker (P4) startet ihn von selbst und nutzt ihn – Geräte können
  sich sofort mit dem Panel verbinden. Panels ohne eingebauten Broker starten mit ausgeschaltetem MQTT (einschalten
  unter Einstellungen → MQTT). Schon eingerichtete Panels behalten ihre Einstellung.
- **MQTT ohne Zigbee2MQTT-Zwang**: Der Starthinweis „Kein MQTT-Broker eingerichtet“ erscheint nicht mehr – MQTT ist
  kein Muss. Die Statuszeile der Weboberfläche sagt nur noch „MQTT verbunden“ (mit Zahl der schaltbaren Geräte, wenn
  es welche gibt) statt „Zigbee2MQTT meldet sich nicht“; ist MQTT aus oder nicht eingerichtet, steht dort „MQTT aus“
  bzw. „MQTT nicht eingerichtet“ ohne roten Punkt. Unter Info heißt die Zeile „MQTT“, der Zusatz „(Bridge offline)“
  entfällt. Läuft Zigbee2MQTT am Broker, nutzt das Panel es weiter von selbst.
- **Funkmodul-Update über die Leitung am echten Gerät getestet** (P4 + ESP32-H2, 0.2.50 → 0.2.51, Zigbee-Netz blieb
  erhalten). Der Fortschritt steht jetzt auch im seriellen Protokoll; `h2upd status` zeigt den Stand, ohne ein Update
  zu starten.
- Wiki Zigbee: Hinweis, das Funkmodul nach dem Aufspielen per USB einmal neu zu starten.
- **Speicher (P4)**: Die Puffer der beiden MQTT-Verbindungen (Broker 6 KB, Cerbo GX 1,5 KB) liegen jetzt im PSRAM
  statt im internen Speicher *(am Gerät noch nicht nachgemessen)*. Nachrichten der eigenen MQTT-Topics und deren
  JSON-Auswertung laufen ebenfalls über PSRAM.
- Editor: Text-Werte von MQTT-Geräten erscheinen in der Vorschau als Wert der Kachel (wie am Panel).

## 0.2.51 – 2026-12-19

> ⚠️ **Testphase – bitte lesen:** Die neuen Flash-/Update-Funktionen dieser Version sind **ganz frisch und noch nicht
> an echter Hardware durchgetestet** (*Beta*): das Aktualisieren des **Zigbee-Funkmoduls (ESP32-H2)**, des
> **Bluetooth-Moduls** und des **Panels** über die Leitung bzw. online sowie der **Funkchip-Lader (C6)**. Auch die
> neuen Einträge im Online-Flasher (u. a. das H2-Funkmodul) sind Test-Einträge. Bitte mit Bedacht einsetzen, am besten
> vorher eine Sicherung/SD anlegen, und Fehler melden. *Hinweis zum H2-Modul: Das erste Aufspielen der update-fähigen
> Firmware geht noch per USB und löscht einmalig das Zigbee-Netz (Geräte danach neu koppeln) – ab dann bleiben Netz und
> Geräte bei jedem Update über die Leitung erhalten.*

**Neu**
- **Zigbee-Funkmodul (ESP32-H2) per Knopfdruck aktualisieren (nur P4)** *(Beta)*: Das Zigbee-Funkmodul am P4 trägt zwei
  Programme – das Zigbee-Programm und (umschaltbar) ein Bluetooth-Funkteil. Beide lassen sich jetzt direkt vom Panel
  über das Kabel (RX/TX, ohne Reset-Pin) aktualisieren. Unter Einstellungen → Info → Funkmodul (ESP32-H2) und im
  Webeditor unter Info stehen beide Versionen; einmal am Tag wird (nur online) nach neuer Firmware geschaut. Der Knopf
  **„Funkmodul aktualisieren“** bringt **beide Programme in einem Rutsch** auf ihren neuesten Stand – jedes aber nur,
  wenn es dafür wirklich eine neuere Version gibt. Technisch läuft das über Kreuz: erst wird aus dem laufenden Zigbee
  das Bluetooth-Programm geschrieben, dann bootet das Modul kurz ins Bluetooth-Programm und schreibt von dort das
  Zigbee-Programm, danach zurück – jedes Abbild wird vorher geprüft, der jeweils andere Bereich bleibt lauffähig.
  Zigbee ist dabei etwa zwei Minuten unterbrochen, das Panel läuft weiter. Seriell: `h2upd`, `h2upd sd`, `h2upd check`.
  Wirkt erst, wenn das Modul einmal die neue Komplett-Datei mit dem Update-Empfänger bekommen hat (sonst meldet es
  „Firmware zu alt“). **Wichtig beim Umstieg:** Dieses eine erste Aufspielen der update-fähigen Firmware geht noch per
  USB und **löscht das Zigbee-Netz** – die gekoppelten Geräte müssen danach einmal neu angelernt werden. **Ab dann**
  bleiben Netz und Geräte bei jedem weiteren Update über die Leitung erhalten (es wird nur das Programm geschrieben,
  die Einstellungen bleiben). / **Important when switching over:** this one-time first flash of the update-capable
  firmware still goes over USB and **wipes the Zigbee network** – paired devices have to be re-added once. **From then
  on**, the network and devices are kept across every further over-the-wire update.
- **Eigene Funkchip-Firmware per Knopfdruck laden (nur P4)** *(Beta)*: Das CrowPanel P4 funkt WLAN und Bluetooth über
  einen eigenen ESP32-C6-Funkchip. Unter Einstellungen → Info → Funkmodul (und im Webeditor unter Info) gibt es jetzt
  den Knopf **„Unsere Funkchip-Firmware laden“**: das Panel lädt unsere eigene C6-Firmware (mit abschaltbarem Bluetooth
  und Bluetooth-Vorfilter) aus dem Internet und schreibt sie selbst in den Funkchip – ohne SD-Karte, nur auf Knopfdruck,
  danach Neustart. So bekommt man die passende Funkchip-Firmware auch dann, wenn der Online-Flasher den C6 nicht
  erreicht. Seriell: `c6soc`.
- **BT-Modul-Firmware per Knopfdruck aktualisieren (nur P4 mit externem BT-Modul)** *(Beta)*: Nutzt ein CrowPanel P4 den
  externen ESP32-C3-Super-Mini als Bluetooth-Funkteil (über RX/TX), lässt sich dessen Firmware jetzt direkt vom Panel
  über das Kabel neu einspielen – ohne das Modul abzuklemmen. Unter Einstellungen → Info → BT-Modul (und im Webeditor
  unter Info) gibt es die Knöpfe **„Modul-Firmware aktualisieren“** (lädt das Abbild aus dem Internet) und **„Aus
  SD-Datei btmod.bin“** (von der SD-Karte). Während des Updates ist Bluetooth kurz aus, danach läuft das Modul wieder
  normal. Seriell: `btmodupd` (aus dem Internet) bzw. `btmodupd sd`.
- **Panel aktualisiert sich selbst aus dem Internet** *(Beta)*: Das Panel sucht **einmal am Tag** nach einer neuen
  Firmware (nur wenn online) und zeigt unter Einstellungen → Info → Panel-Firmware und im Webeditor „Update verfügbar:
  0.2.xx". Mit dem Knopf **„Aus dem Internet aktualisieren"** lädt es die passende Firmware (je Board und Sprache
  automatisch) selbst herunter und installiert sie in den freien Programmbereich (etwa eine Minute), danach Neustart –
  **ohne SD-Karte und ohne PC**, die Einstellungen bleiben erhalten. Fällt das Update aus, startet das Panel wieder mit
  der alten Firmware. Aktualisiert wird nur auf Knopfdruck (die Prüfung läuft nicht dauerhaft im Speicher). Seriell:
  `panelupd` bzw. `panelupd check`.
- **Kleine Displays (5″): Kachelnamen zweizeilig** *(Beta)*: neuer Schalter unter Einstellungen → Anzeige. Ist er an,
  brechen lange Kachelnamen auf vollen Kacheln auf zwei Zeilen um und werden eine Schriftstufe kleiner geschrieben,
  statt mit „…“ abgeschnitten zu werden – gedacht für kleine 5″-Panels mit derselben Auflösung wie die 7″/10″. Ab Werk
  aus; 7″- und 10″-Displays bleiben unverändert. Reines Umschalten der Darstellung, kein neues Flashen nötig.

**Behoben**
- **Rotarex DIMES (Gasflaschen-Füllstand) wurde nicht gefunden** *(Beta)*: Die Erkennung hing allein daran, dass der
  Bluetooth-Stack die 128-Bit-Dienst-UUID als „Dienst“ meldet – auf manchen Panels (P4 über den C6-Funkchip) kam das
  nicht durch. Jetzt wird der Sensor auf drei Wegen erkannt: UUID als Dienst, UUID direkt im Werbepaket, oder über
  seinen Namen „SRG-1-WAVE“ (in der Suche). Ein einmal von Hand eingetragener Rotarex wird außerdem auch ohne UUID
  gelesen – und sein Gerät ist dann in der Bluetooth-Whitelist freigeschaltet. Im Debug-Log steht zu jedem Gerät mit
  Hersteller-ID 0xFFFF, ob der Rotarex erkannt wurde (zur Fehlersuche).
- **Victron-Übersicht/Füllstände: Klima-Kacheln mit langem Namen überlappten** *(Beta)*: Bei Temperatur-/Klimasensoren
  mit langem Namen (z. B. „NIVI Temp Innen“) brach der Name in eine zweite Zeile um und lag über der Unterzeile
  („Luftfeuchte“) – besonders auf kleinen Displays zu sehen. Der Name wird jetzt auf eine Zeile begrenzt und notfalls
  mit „…“ gekürzt.
- **Wetter-Seite: Sonnenaufgang/-untergang brach mitten in der Uhrzeit um** *(Beta)*: „08:08 – 16:18“ passte in schmalen
  Kacheln nicht in eine Zeile und brach mitten in der Zahl um. Der Wert wird jetzt bei Platzmangel eine Schriftstufe
  kleiner und auf eine Zeile festgenagelt.

## 0.2.50 – 2026-12-18

**Neu**
- **GPS-Standort vom Handy** *(Beta)*: neue GPS-Quelle „Handy (App S.O.C. Live)“. Die App S.O.C. Live (Android und iPhone, ab 0.2.50) schickt
  auf Knopfdruck „GPS erneuern“ bzw. beim Öffnen den Standort des Handys ans Panel – für Wetter-Standort, Uhrzeit und
  `{GPS}` in Regeln, ohne GPS-Modul. Gilt 24 Stunden; „Fährt“ und Wegfahr-Alarm gibt es damit nicht. Ist GPS aus,
  schaltet es sich mit dieser Quelle selbst ein.
- **LED-Anzeigen (iPixel Color)** *(Beta, an keiner Anzeige getestet)*: die LED-Pixelanzeigen der App „iPixel Color“
  (16 × 16 bis 640 × 64 Pixel) direkt per Bluetooth bedienen. Kachel am Panel antippen: **Lauftext** eintippen (Farbe,
  Bewegung, Tempo), **GIF-Animationen und Bilder von der SD-Karte** (Ordner `panel/ipixel`) senden, Helligkeit, an/aus,
  Uhr. **Gruppen** (z. B. Augen links + rechts) bekommen alles gemeinsam und starten gleichzeitig; Seiten-Dateien
  `name_links.gif` / `name_rechts.gif`. Editor: Einstellungen → **LED-Anzeigen** (suchen, einrichten, PIN, senden,
  Dateien hochladen). Regel-Aktion **„LED-Anzeige“** (Lauftext mit `{Kachel}`-Platzhaltern, Datei, an/aus, Uhr).
  Serieller Befehl `ipixel` (mit Rohbefehl und Mitschnitt der Antworten). Nur kurze Verbindungen zum Senden, keine
  eigene Aufgabe; Puffer nur während des Sendens im PSRAM. Nicht auf dem runden 1,46"-Panel und den Satelliten.
- **Rotarex DIMES (Gasflaschen-Füllstand)** *(Beta, an keinem Sensor getestet)*: der LPG-Füllstandssensor Rotarex DIMES
  (SRG-1-WAVE) wird im Mopeka-Modul mitgelesen – rein aus den Werbepaketen, keine Verbindung. Füllstand, Batterie und
  Flaschengröße als eigene Kachel. Pro Flasche gibt es den Schalter **„Anzeige wie App (EU)“**: aus zeigt den Rohwert
  des Sensors, ein rechnet ihn wie die Hersteller-App um (EU-Kurve). Einrichten über Einstellungen → Gas/Heizung → Mopeka.
- **Diagnose-Bericht auf SD-Karte**: neuer serieller Befehl `report` (bzw. `bericht`) schreibt den internen RAM, den
  Start-Verlauf und die Stack-Reserve jeder Task als eigene Datei nach `panel/diagnose/` auf die SD-Karte – zum Aufspüren
  von Speicher-Engpässen, ohne serielles Kabel.

**Behoben**
- **Debug-Log verlor beim Start Zeichen** („… Zeichen verloren“): Die Durchflusszähler fragten beim Start für jeden
  der 16 Steckplätze gespeicherte Werte ab, auch für leere – jeder fehlende Wert schrieb eine Fehlerzeile (bis ~7 KB),
  der Zwischenpuffer lief über. Jetzt werden nur vorhandene Werte gelesen.

## 0.2.49 – 2026-12-17

**Behoben**
- **Kopfleiste: letzter Reiter abgeschnitten** (Issue #22): Die Seiten-Reiter hatten eine feste Breite – im Hochformat
  wurde der letzte Reiter („Meteo“) abgeschnitten, obwohl bis zu den Statussymbolen Platz war. Die Reiter reichen jetzt
  bis kurz vor Uhr und Symbole (auch quer etwas mehr Platz).

## 0.2.48 – 2026-12-17

**Neu**
- **Software-UARTs** (Beta, an keinem Gerät getestet): bis zu 4 zusätzliche serielle Schnittstellen ohne Zusatz-
  Baustein (UART 20–23), gebildet mit dem RMT-Baustein des ESP32-P4/-S3. Wählbar bei GPS, Votronic (Kabel), RS485,
  Meshtastic und Büttner am N-BUS; Pins wie gewohnt in den RX-/TX-Feldern der Weboberfläche. Bis 19200 Baud, 8N1 –
  für langsame Geräte (GPS, Votronic, Modbus). Kanal und Puffer werden nur angelegt, solange ein Gerät ihn nutzt.
  Serieller Befehl `softuart` zeigt Bytes und Rahmenfehler.
- **Meshtastic: Positionen** (Beta, an keinem Gerät getestet): Das Panel liest die Positionen aller Knoten mit
  (Geräteliste und Positionsmeldungen). (1) Hat das eigene Meshtastic-Gerät GPS, kann es das GPS-Modul ersetzen:
  Fahrzeug → GPS-Empfänger → Quelle „Meshtastic-Gerät“ – Standort, Uhrzeit, Fährt, Wegfahr-Alarm und Wetter-Standort
  wie mit einem Modul. (2) Bis zu 8 andere Knoten verfolgen: Position und Abstand mit Richtung als Werte „Meshtastic“
  (Kachel, Regeln wie „Abstand größer 500 m → Nachricht“). Geschwindigkeit/Richtung aus zwei Meldungen, wenn das Gerät
  sie nicht schickt.
- **Fahrzeug-CAN an Satelliten** (Beta, an keinem Fahrzeug getestet): ESP32-, C3-, C3-OLED-, C6- und S3-Satelliten
  lesen das Fahrzeug-CAN mit (CAN-Transceiver z. B. SN65HVD230 an zwei freien GPIOs) und geben Zündung, Türen,
  Tempo usw. als eigene Punkte ans Panel weiter (`input201`…, `analog201`…, `temp201`…) – über MQTT, UDP, RS485 oder
  Bluetooth, für Kacheln, Regeln und die Alarmanlage. Nur mithören, nie senden. Die Hersteller-Dateien stecken fest in
  der Satelliten-Firmware (keine SD-Karte nötig); Karte „Fahrzeug-CAN“ in der Satelliten-Weboberfläche mit Pins,
  Fahrzeugwahl, Werten und Mitschnitt-Assistent (eigene Signale im Einstellungsspeicher). Nicht bei CYDs und der
  16-Relais-Platine.

**Behoben**
- **Shelly per Bluetooth ließ sich ohne MQTT nicht schalten** (Victron-Beta #15): Live-Ansicht, Display und Regeln
  meldeten „Keine Verbindung zum MQTT-Broker.“, obwohl Shellys per Bluetooth gar keinen Broker brauchen.
- **Shelly per Bluetooth: Verbindung** (Beta): Schlägt die Verbindung fehl, obwohl der Shelly gerade gesendet hat,
  versucht das Panel es sofort ein zweites Mal. Das Debug-Log nennt jetzt NimBLE-Fehler, Dauer, Adresstyp und das
  zuletzt empfangene Signal; die Statuszeile sagt, wenn seit dem Start gar kein Funksignal vom Shelly ankam.

## 0.2.47 – 2026-12-17

**Neu**
- **Fahrzeug-CAN** (Beta, an keinem Fahrzeug getestet): Das Panel liest am CAN-Bus des Basisfahrzeugs Zündung,
  Motor, Türen, Schiebetüren, Heckklappe, Motorhaube, Zentralverriegelung, Handbremse, Rückwärtsgang und Werte wie
  Drehzahl, Tempo, Tank und Kilometerstand mit – **nur mitlesen**, es sendet nie etwas auf den Fahrzeugbus. Die
  Signale stehen je Hersteller in Textdateien auf der SD-Karte (`/panel/fahrzeug/`, Repo-Ordner `FahrzeugSD_Files`:
  VW-Konzern, Ford, PSA, Mercedes, Toyota, Hyundai/Kia u. a., aus opendbc, MIT-Lizenz); das Panel lädt per Index nur den
  gewählten Typ. Für Fahrzeuge ohne Datei (Ducato, Sprinter, Transit …) gibt es einen **Mitschnitt-Assistenten**
  (Weboberfläche und seriell `fahrzeug`), der Ein/Aus-Signale selbst findet und in `eigene.txt` speichert. Werte
  erscheinen unter „Fahrzeug“ – als Kacheln, in Regeln und als Türmelder in der Alarmanlage.
  Einstellungen → Fahrzeug → Fahrzeug-CAN. Werkzeug `tools/opendbc_export.py` erzeugt die Dateien neu.
  **Fiat Ducato / Citroën Jumper / Peugeot Boxer** (X290 und X250, Karosserie-CAN 50 kbit/s) in `fiat.txt` – von
  Hand aus zwei am Fahrzeug gemessenen MIT-Projekten übertragen (rene-o, danderik88); X290 mit Zündung und Türen
  einzeln, X250 nur Sammelmeldung „Tür offen“.
  Wiki: ausführliche Anleitung **Fahrzeug-CAN mitschneiden** (Bus finden, Tipps je Signal, Kandidaten deuten,
  Ergebnisse teilen) und Issue-Vorlage „Fahrzeug-Signale“ zum Einsenden.
- CAN-Bus: zusätzlich 50 und 100 kbit/s.

**Behoben**
- Victron-Geräte verschwanden nach 2–3 Minuten („kein Empfang“) und kamen erst nach etwa 10 Minuten kurz wieder
  (Issue #19): Der Wächter, der die Bluetooth-Whitelist abschaltet, wenn Geräte nicht mehr durchkommen, griff nie –
  sein Zeitmesser begann bei jedem kurzen Scan-Halt (Akku-Verbindung, Abfragen) von vorn. Jetzt zählt die ganze
  Whitelist-Phase. Ursache, warum die Whitelist die Victron-Pakete nicht durchlässt, ist weiter offen (Beta).
- Web-Editor englisch: Beim Wetter-Ort stand „Width“/„Longitude“ statt „Latitude“/„Longitude“ (jetzt Breiten-/Längengrad).

**Verbessert**
- SmartBat-Akkus (u. a. Offgridtec): von einem Nutzer getestet – Wiki entsprechend.
- GPS: Im Stand zeigten billige Module durch das Positions-Zittern teils noch Geschwindigkeit an. Unter **10 km/h**
  zeigt das Panel jetzt immer 0 km/h, „Fährt“ gilt ab 10 km/h (bisher 8).

## 0.2.46 – 2026-12-16

**Neu**
- **Simulator** im Browser: https://cyclemat.github.io/simple-open-camper/simulator/ – die Panel-Ansicht (und der
  Web-Editor) mit Beispieldaten, die sich bewegen: Victron-Übersicht, Heizung (bedienbar), Wasserwaage, Wetter,
  Grundriss, E-Block, Alarmanlage. Deutsch und Englisch, nichts wird gespeichert. Ohne Panel ausprobieren.
- Regel-Vorlagen für den Wegfahr-Alarm (GPS): „Wegfahr-Alarm Licht“ (Licht 5 Minuten an, sobald das Fahrzeug
  wegbewegt wird) sowie „abends scharf“ (22:00) / „morgens aus“ (07:00). Im Regel-Editor unter **Vorlagen**, sobald
  das Panel einen GPS-Empfänger hat. Die Kacheln „Wegfahr-Alarm“ und „Wegfahr-Alarm scharf“ müssen auf einer Seite
  liegen.
- Wegfahr-Alarm mit Code (Beta): Unter Fahrzeug → GPS einen Code (4–8 Ziffern) einrichten – dann lässt sich der Alarm
  am Panel nur noch über einen Ziffernblock ausschalten (nach 5 falschen Codes gesperrt, 1 bis 15 min). Gespeichert
  wird nur eine Prüfsumme. Webinterface, App und Regeln brauchen keinen Code.
- Alarmanlage (Beta): neuer Reiter **Einstellungen → Alarmanlage**. Melder sind die Geräte, die das Panel schon kennt –
  Fenster-/Türkontakte (Kabel, Satellit, Zigbee, MQTT), Bewegungs- und Erschütterungsmelder, Gas-/Rauch-/CO-Melder und
  der GPS-Wegfahr-Alarm; Ausgänge Sirene außen, Sirene innen und Licht. Modi **Abwesend** und **Nacht** (je Melder
  wählbar), Verlassen- und Betreten-Zeit (verzögerte Tür), Alarmdauer (ab Werk 180 s), Alarmspeicher, Nachricht aufs
  Handy mit Kartenlink. Gasmelder gelten immer (Sirene innen, kein Licht), am Panel ohne Code leise schaltbar.
  Scharfschalten wird verweigert, solange ein Fenster offen ist (das Panel nennt es). Ausschalten am Panel nur mit Code
  über den Ziffernblock; beim Betreten erscheint er von selbst. Kacheln „Alarm Abwesend“, „Alarm Nacht“, „Alarm“ und
  „Gasalarm“; serieller Befehl `alarm`. Nur Panels mit Regeln (P4, rundes 1,46"). Wiki: Alarmanlage.
- Ganze Seite „Alarmanlage“ (Beta): im Editor unter **Inhalt der Seite**. Großer Zustand (aus, scharf, Countdown,
  ALARM in Rot, Gasalarm, Alarmspeicher), große Knöpfe Abwesend / Nacht / Ausschalten (mit Code über den Ziffernblock) /
  Leise bei Gasalarm und alle Melder mit Zustand – offene zuerst. Quer und hochkant, auch in der Live-Ansicht.
- Kachel-Art „Nur Wert“ (Beta): im Editor unter **Darstellung** – die Kachel zeigt nur den großen Wert (z. B. 62 %,
  13,30 V, 21,5 °C) ohne Rahmen, Symbol und Namen und wächst mit der Kachel. Knappe Werte rot, eingeschaltete Lichter
  in ihrer Farbe. Für jede Kachelart, nicht auf dem runden Panel.

**Verbessert**
- Wetter (Open-Meteo) ist nicht mehr Beta – am Panel getestet, läuft.
- Das Startbild zeigt jetzt die Firmware-Version (klein über dem Ladebalken) – auf allen Panels und Zusatzdisplays.
- „Nur Symbol“ geht jetzt für jede Kachel – auch Gasflaschen, Victron, Akkus, Heizung, Sensoren und Schalter von
  Satelliten, Kabel, Zigbee direkt oder MQTT (bisher nur Zigbee2MQTT-Lichter/-Schalter; im Grundriss ließ sich die
  Darstellung deshalb oft nicht umstellen). Farbe wie die normale Kachel, Antippen öffnet bzw. schaltet dasselbe.
- GPS: Im Stand zeigte die Geschwindigkeit durch das normale Positions-Zittern 1–3 km/h. Solange das Fahrzeug steht,
  wird bis 5 km/h jetzt 0 km/h angezeigt (Losfahren erkennt das Panel weiter ab 8 km/h).

**Behoben**
- Web-Editor: Bei GPS-Empfänger, Mobilfunk-Modem und Meshtastic sprangen Baudrate, Pins und Schnittstelle vor dem
  **Speichern** wieder auf den alten Wert zurück (der Abschnitt lädt sich alle paar Sekunden neu) – z. B. stand die
  Baudrate immer wieder auf „automatisch“. Ungespeicherte Eingaben bleiben jetzt bis zum Speichern stehen.

## 0.2.45 – 2026-12-16

**Neu**
- Grundriss (Beta): neue Seitenart für Kastenwagen, Wohnmobil und Wohnwagen – das Fahrzeug von oben im Neon-Stil mit
  Bereichen (Fahrerhaus, Sitzgruppe, Küche, Bad, Bett …), die Kacheln der Seite liegen darauf. Ein Bereich leuchtet in
  der Lichtfarbe, sobald ein eingeschaltetes Licht darin liegt. Im Web-Editor: Fahrzeug, Länge/Breite und Aufteilung
  wählen, Vorlage übernehmen, Bereiche verschieben, größer/kleiner ziehen, umbenennen und ergänzen (bis 16). Quer und
  hochkant, auch in der Live-Ansicht. Am Panel noch nicht getestet.

**Behoben**
- Web-Editor: GPS-Empfänger, Mobilfunk-Modem und Meshtastic ließen sich nicht einschalten – der Schalter meldete
  „RX-/TX-Pin einstellen“, die Pin-Felder erschienen aber erst nach dem Einschalten. Jetzt erscheinen die Felder,
  Pins eintragen und **Speichern** schaltet ein.

## 0.2.44 – 2026-12-16

**Neu**
- Wetter (Issue #20): Das Panel holt das Wetter für den Standort von Open-Meteo.com (kostenlos, ohne Konto) – als
  ganze Seite „Wetter“ (jetzt mit Temperatur, Wetterlage, Wind, Böen, Luftfeuchte, Luftdruck, Sonne, dazu die nächsten
  7 Tage; quer und hochkant, auch in der Live-Ansicht) und als Werte in der Geräteliste „Wetter“ für Kacheln und Regeln.
  Standort vom GPS-Empfänger oder von Hand (Ortssuche im Web-Editor), vor dem Senden auf etwa 1 km gerundet. Abruf
  alle 30 min bzw. nach einigen Kilometern Fahrt; P4-Panels per HTTPS, S3-Panels per HTTP (spart ~40 KB internes RAM).
  Ab Werk aus, ausgeschaltet ohne Speicherbedarf. Einstellungen → Fahrzeug → Wetter, serieller Befehl `wetter` (*Beta*).
- Sieben Wetter-Symbole (Wolke, heiter, Regen, Schnee, Gewitter, Nebel) – auch als Kachel-Symbole wählbar.
- Absturzstelle im Debug-Log: Stürzt eine Firmware ab, merkt sie sich, wo (Programmadresse, Rücksprünge, Task,
  Laufzeit, Kennung der Firmware). Nach dem Neustart steht das oben im Debug-Log und beim seriellen Befehl `debug`.
  Damit lassen sich Abstürze aus eingesandten Logs genau einer Stelle im Quelltext zuordnen. Alle Panels und
  Satelliten, kostet etwa 170 Byte RAM (*Beta*).

- Hochkant-Firmware (P4): Die ganzen Seiten **Wasserwaage**, **Heizung**, **E-Block** und **Bootsinstrumente** gibt
  es jetzt auch im Hochformat (Issue #22) – bisher waren sie dort gar nicht wählbar, nur die Victron-Übersicht.
  Eigene Anordnung: Wasserwaage mit Draufsicht und Libelle untereinander, Heizung mit Raum/Boiler/Energie
  untereinander (bei Platzmangel senkrecht schiebbar), E-Block mit Schaltern und Werten je zwei nebeneinander,
  Bootsinstrumente mit Windrose oben und Karten darunter (Ankerfenster ebenso). Vorschau und Live-Ansicht im
  Web-Editor passend dazu (*Beta*, am Gerät ungetestet).

**Behoben**
- Absturz, wenn eine Seite „Victron-Übersicht“ in der Live-Ansicht im Browser offen war (Issue #21). Vermutete
  Ursache: Der Stack der Hauptschleife reichte nicht, wenn sie zusätzlich die Übersicht für den Browser aufbereitete.
  P4-Panels haben dafür jetzt 12 statt 8 KB; wird die Reserve trotzdem knapp, steht das im Debug-Log (*Beta*,
  Ursache noch nicht belegt).

## 0.2.43 – 2026-12-14

**Behoben**
- Tailscale: Nach dem Wechsel ins Ausweich-WLAN (oder in ein anderes Netz mit neuer IP) war das Panel über Tailscale
  nicht mehr erreichbar (Issue #14). Tailscale wurde nur einmal gestartet und behielt die Wege aus dem alten Netz.
  Jetzt startet es bei einem Netzwechsel neu (*Beta*, Ursache vermutet, am Gerät ungetestet).
- Victron-Übersicht: Das Orion XS (DC-DC-Lader) stand bei den DC-Verbrauchern, und ein Tippen öffnete kein Fenster
  (Issue #18). DC-Lader laden die Batterie und bekommen jetzt wie bei Victron einen eigenen Kasten „DC-Lader“ links
  unten – mit Solar zusammen je halbe Höhe, jeder mit eigener Leitung zur Batterie. Jede Zeile (Solarregler, Orion)
  öffnet beim Antippen ihr eigenes Fenster – am Panel und in der Live-Ansicht im Browser.
- Hochkant-Firmware (P4): Die Seite „Victron-Übersicht“ blieb schwarz, weil sie im Hochformat gar nicht eingebaut war
  (Issue #15). Jetzt mit eigener Anordnung: Übersicht (AC oben, Wechselrichter und Batterie über die ganze Breite, Solar/
  DC-Lader/DC-Verbraucher unten), Kurzinfo (Karten 2 × 2 unter dem Ring) und Füllstände (je drei nebeneinander), auch in
  der Live-Ansicht (*Beta*, am Gerät ungetestet).
- Bluetooth: Victron-Geräte meldeten nach wenigen Minuten „kein Empfang“, bis man die Suche startete oder lange
  wartete (Issue #19). Vermutete Ursache: Die Geräteliste (Whitelist) im Funkchip ließ ihre Pakete nicht mehr durch.
  Der Wächter merkte das bisher nur, wenn gar nichts mehr ankam. Jetzt schaltet er die Liste bis zum Neustart auch
  dann ab, wenn ein Gerät verstummt, das kurz vorher noch sendete (*Beta*).
- Satelliten: Ging das WLAN kurz weg (oder wechselte das Panel-WLAN im Kombi-Modus den Kanal), kamen sie nicht mehr
  ins Netz zurück und blieben in ihrem Einrichtungs-WLAN (Issue #14). Ursache: Fand der Satellit das Netz beim ersten
  Neuversuch nicht („kein Zugangspunkt“), versuchte es die WLAN-Bibliothek nie wieder. Jetzt wählt er sich ohne
  Verbindung alle 15 s neu ein – auch bei offenem Einrichtungs-WLAN (*Beta*).
- Waveshare 4.3B (S3): Im Router-Modus startete das Panel neu, weil beim Start kein interner Speicher mehr frei war
  und RS485 seine Sperre nicht anlegen konnte (Issue #16). RS485 bleibt dann aus, statt abzustürzen. Zur Ursachensuche
  meldet jedes S3-Panel beim Start im Log, nach welchem Schritt weniger als 40 KB intern frei sind. Die eigentliche
  Speicherknappheit ist noch nicht behoben (*Beta*, am 4.3B ungetestet).
- Waveshare 7B: Nach dem Einschalten bleibt das Display ab und zu schwarz, obwohl die Firmware läuft. Das Panel wartet
  jetzt beim Start auf den Hilfs-Chip (CH32V003). Ursache: Der Chip bestätigt Schaltbefehle beim Start manchmal, setzt
  Display-Versorgung, Reset oder Hintergrundlicht aber nicht. Die Firmware liest die tatsächlichen Pegel jetzt zurück
  und schreibt bei Abweichung nach; ein Wächter prüft das zusätzlich alle 5 Sekunden. Neuer serieller Befehl `exio`
  (Zustand mit Zähler, `exio neu` / `exio licht` / `exio reset`) zum Eingrenzen (*Beta*).

**Verbessert**
- Cerbo GX: Brennstoffzellen (z. B. EFOY), DC-Generatoren und DC-Quellen werden gelesen und erscheinen wie
  Lichtmaschinenregler im Kasten „DC-Lader“ der Victron-Übersicht (*Beta*, an keinem Gerät getestet). AC-Generatoren
  am MultiPlus zeigt der Kasten „AC-Eingang“ wie bisher als „Generator“.
- Satelliten mit Ausweich-WLAN: In der Betriebsart Netzwerk (z. B. Router an Bord) gibt das Panel beim Einrichten
  jetzt auch sein Ausweich-WLAN mit. Panel und Satelliten bleiben im selben Netz – das Panel entscheidet: Es ruft alle
  10 s ein Lebenszeichen ins eigene WLAN; hört ein Satellit es 60 s nicht, wechselt er ins andere Netz. Satelliten
  müssen dafür einmal neu eingerichtet werden (Panel und Satellit ab 0.2.43, *Beta*).
- Externes BT-Modul (ESP32-C3 Super Mini als Funkteil, P4): Das Panel zeigt die Firmware des Moduls unter
  Einstellungen → Info und in der Weboberfläche beim BT-Modul. Module vor 0.2.43 erscheinen als „älter als 0.2.43“
  (*Beta*).
- Hochkant-Firmware (CrowPanel P4, *Beta*): Das Einstellungsmenü am Panel hat jetzt oben eine Leiste mit allen
  Bereichen (zum Wischen) und darunter den Inhalt in voller Breite – vorher war es mit der Leiste links auf gut ein
  Drittel der Breite gequetscht. Fenster (Gas, Victron, Eingabe, Router-Hinweis) passen in die schmalere Breite.
  Die vier WLAN-Betriebsarten stehen hochkant untereinander. Der serielle Befehl `screenshot` funktioniert jetzt auch
  hochkant. Die Quer-Firmwares sind unverändert.

## 0.2.42 – 2026-12-14

**Behoben**
- Router-Modus: Das Panel startete beim Waveshare 4.3B in einer Neustart-Schleife (Absturz im WLAN-Treiber beim Start
  des Panel-WLANs, Issue #16). Der Ländercode (Kanäle 1–13) wird jetzt vor dem WLAN-Start gesetzt statt mitten hinein.
  Am 7B geprüft, am 4.3B noch nicht.
- Router-Modus: Die Hinweise nannten fest den „SMHUB Nano“. Sie sprechen jetzt allgemein von Handy, Satelliten oder
  Zigbee-Hub.

## 0.2.41 – 2026-12-13

**Neu**
- 📱 **P4 im Hochformat (Hochkant)** *(Beta, an echter Hardware ungetestet; Wunsch aus Issue #15)*: eigene Firmware
  „CrowPanel P4 7"/9"/10,1" Hochkant“ im Online-Flasher – für Panels, die senkrecht eingebaut sind. Die Oberfläche
  läuft im Hochformat (600 × 1024) und wird im Bild um 90° auf das quer verbaute Panel gedreht (gleiche Technik wie
  beim Guition 10,1"). Steht das Bild auf dem Kopf, im Editor unter Einstellungen → Info → Board auf „umgedreht“
  stellen; dort auch 9"/10,1" wählbar. Gleiche Speicheraufteilung wie das normale 7" (einmal „Nur Firmware“,
  Einstellungen bleiben). Der Touch wird mitgedreht (GT911).
- 📶 **Ausweich-WLAN** *(Beta, ungetestet; Umfrage Issue #14)*: zweites Netz (z. B. mobiler Router) im Editor unter
  Netzwerk. Ist das Camp-WLAN 30 s weg, wechselt das Panel dorthin; zurück geht es von selbst – ohne Dauer-Suche, nur
  kurze gezielte Nachsehen nach 2, 5, 10, 20 und dann alle 30 Minuten. Serieller Befehl `wifi2`. Ab Werk aus, eigenes
  Modul (Build-Schalter `WITH_WIFI2`).
- ❄️ **Truma Aventa am CP Plus: Licht und Klimaautomatik** *(Beta, an keiner Aventa getestet; Protokollwissen aus
  havanti/esphome-truma)*: dimmbare Kachel „Aventa-Licht“ (Stufe 1–5) und – wenn das CP Plus sie meldet (ACC = ON) –
  die Kachel „Truma Klimaautomatik (CP Plus)“ mit Soll 18–25 °C. Heizung und Klimaanlage gemeinsam über dasselbe
  CP Plus (Panel als iNet Box).
- 🔍 **LIN-Mitschnitt-Assistent** *(Beta, an keinem Bus getestet)*: serieller Befehl `lin assistent` führt Schritt für
  Schritt durch die Aventa-Einstellungen am CP Plus (je Schritt `1` + Enter) und zeigt, welche Bytes sich auf dem Bus
  ändern – damit wir die Sprache CP Plus ↔ Aventa entschlüsseln können (Ziel: Aventa auch ohne CP Plus). Dazu
  `lin`, `lin mitschnitt`, `lin stop`. Hört nur zu, Speicher nur während des Mitschnitts. Wiki-Seite
  „Truma LIN-Mitschnitt“ mit Anleitung zum Einsenden.
- 🔥 **Autoterm Air 2D/4D über den originalen Bluetooth-Adapter** *(Beta, an keiner Heizung getestet)*: Adapter der
  App „Autoterm Connect 2“ („BLE pult“, „PU-28“) wird als Dieselheizung erkannt – Ein/Aus, Stufe 1–10,
  Solltemperatur, Zustand, Phase, Flammfühler, Spannung, Fehler mit Text. Entsperren, Pumpe füllen und Gebläse-Test
  bewusst nicht (umgehen Schutzfunktionen).
- 🔋 **Büttner / Dometic Energietechnik auslesen – zwei Wege** *(Beta, an keinem Gerät getestet; nur lesen)*: Akku
  TEMPRA und weitere Geräte liefern Ladezustand, Spannung, Strom, Temperatur, Zellspannungen, Gesundheit, Kapazität,
  Zustand und Fehler. Nur Lesebefehle – Netz schalten, Ladeprofile/Grenzwerte ändern und alles rund um die Firmware
  sind bewusst nicht eingebaut (umgehen Schutzfunktionen). Beide Wege ab Werk aus.
  - **Über Bluetooth** (Telit Terminal I/O): das Gerät wird in der Bluetooth-Suche erkannt. Die Anmeldung braucht das
    Zugriffs-Token der Original-App (einmal mitschneiden und im Feld „PIN“ eintragen).
  - **Über das N-BUS-Kabel** (LIN 19200, passiv mithören): kein Bluetooth und **kein Token** nötig. Nötig ist ein
    LIN-Transceiver (TJA1027/TJA1021) am RX-Pin – das Panel hört nur mit und sendet nie. Einschalten im Editor unter
    Sensoren → „Büttner / Dometic am N-BUS-Kabel“; der Akku erscheint dann in der Bluetooth-Suche unter „Akkus am
    Kabel“. Serieller Befehl `nbus`. Wiki-Seite „Büttner / Dometic am Kabel (N-BUS)“ mit Verdrahtung.
- 🔋 **CTEK Battery Sense** *(Beta, an keinem Gerät getestet; nur lesen)*: der 12-V-Batteriewächter wird in der
  Bluetooth-Suche erkannt und liefert Spannung, Temperatur und einen grob aus der Spannung geschätzten Ladezustand.
  Zum Freischalten einmal den **Aufkleber-Code** des Geräts ins Feld „PIN" eintragen. Das Panel verbindet nur kurz,
  liest und trennt wieder (damit der CTEK seine Historie weiterführt). Ab Werk aus. Wiki-Seite „CTEK Battery Sense".
- ☀️ **ECTIVE / Olys / Antarion Solar** *(Beta, an echter Hardware ungetestet)*: die Bluetooth-MPPT-Laderegler der
  ECTIVE DSC-/SC-Serie (und die baugleichen Olys- und Antarion-Regler) werden erkannt (Name „Solar regulator") bzw.
  von Hand hinzugefügt. Das Panel liest jetzt **die Live-Werte** – PV-Spannung/-Leistung, Batteriespannung, Ladestrom,
  Lastseite, geladene Energie und den Ladezustand (Protokoll aus der ECTIVE-Solar-App herausgearbeitet, eigene
  Umsetzung). Zeigt die Kachel falsche Werte, schneidet der serielle Befehl `ective` die Roh-Antwort mit. Ab Werk aus.
- 🔋 **WATTSTUNDE-Akkus** *(Beta, ungetestet)*: Die WATTSTUNDE-App nutzt dieselbe Topband-Bluetooth-Technik wie
  Offgridtec (Dienst FFE0/FFE4/FFE6). WATTSTUNDE-Akkus lassen sich darum mit dem vorhandenen **Offgridtec/Topband**-
  Treiber einbinden – der Auswahlpunkt heißt jetzt „Offgridtec / Topband / Wattstunde". Wiki-Seite ergänzt.
- 🔋 **intAct Battery-Guard GL10** *(Beta, ungetestet)*: der Bluetooth-Batteriewächter (Name „BLE-VoltageCheck")
  wird erkannt und zeigt **Batteriespannung**, Batterietyp (6/12/24 V) und einen groben Ladezustand. Reiner
  Spannungssender, nur lesen, ab Werk aus. Wiki-Seite „intAct Battery-Guard".
- 🔋 **Enerdrive ePRO / TBS Dashboard**: Zwei Wege. Die **TBS Omnicharge Solar**-Laderegler sprechen innen das
  Renogy/SRNE-Modbus-Protokoll – sie lassen sich darum **direkt als „Renogy Laderegler" von Hand hinzufügen** und
  zeigen sofort Werte. Die QuickLink-Geräte (**ePRO Plus, Expert Modular, Omnicharge2/DC**) werden über den
  TBS-Dienst `65333333-…` ausgewertet *(Beta, an keinem Gerät getestet)*: als „Enerdrive / TBS Dashboard" hinzufügen,
  das Panel zeigt Spannung, Strom, SoC, SoH, Temperatur und Restlaufzeit. Nur Lesen (keine Reset-/Schreibbefehle).
  Serieller Befehl `tbs` für die Diagnose. Wiki-Seite erklärt beides. Ab Werk aus.
- 🕒 **Uhrenmodul DS3231 / DS1307** *(Beta, an keinem Modul getestet)*: behält die Uhrzeit ohne Internet und ohne Strom.
  Einschalten am Display (Einstellungen → Anzeige → Uhrzeit) oder in der Weboberfläche (Sensoren → Typ Uhrenmodul,
  Baustein wählbar, I²C-Pins wie die anderen Sensoren). Jedes Stellen der Uhr wird ins Modul geschrieben, ohne Internet
  kommt die Zeit beim Start daraus; ein eingebauter Uhrenchip hat Vorrang. DS3231 zeigt zusätzlich die Temperatur.
  Ab Werk aus.

**Verbessert**
- 💧 **Durchflusszähler: Verbrauch heute und Durchfluss live** *(Beta, ungetestet)*: eigener Zähler (YF-S201, Panel und
  Satellit) wertet jede Sekunde aus statt alle 10 s (Durchfluss = Mittel über 2 s; gezählt wird jeder Impuls wie
  bisher), neuer Wert/Kachel „Verbrauch heute“ (Mitternacht = 0, Vortag als „Verbrauch gestern“ im Fenster, übersteht
  Neustarts). Fenster zeigt heute, gestern und gesamt.
- 🕒 **Satelliten bekommen die Uhrzeit vom Panel** *(Beta, ungetestet)*: Uhrzeit und Zeitzone alle 5 Minuten (und
  sofort bei einem neuen Satelliten) über UDP, MQTT und RS485 – bisher hatten nur die Fern-Displays eine Uhr. Nötig für
  „Verbrauch heute“ am Satelliten und die Uhr der Satelliten-Displays.
- 💧 **AquaMeter: eigene Kacheln für Durchfluss, heute, gestern** *(Beta, ungetestet)*: Werte in der Geräteliste unter
  „AquaMeter“; solange Wasser läuft, fragt das Panel alle 5 s statt alle 20 s nach.
- ❄️ **Aventa-Lüfter wie in der Truma-App**: Lüfterstufe bei ausgeschalteter Klimaanlage schaltet „Lüften“ ein,
  Lüfter „Auto“ schaltet den Auto-Modus ein.
- 🔥 **Autoterm am Kabel: Fehler mit Text und Phase** *(Beta, ungetestet)*: Zustand zeigt die Phase (Vorglühen,
  Zündung, Heizen …), bei einer Störung „Fehler 13: keine Zündung“ usw. (Texte aus der Autoterm-App, DE/EN/ES/FR).
- 🔥 **CP Plus erkennt die Combi 6 D selbst** *(Beta)*: Ist unter „Heizung am CP Plus“ nichts angegeben, meldet der CP Plus
  aber eine Combi 6 D, zeigt das Panel „Diesel“ statt „Gas“ und bietet das Entkoken an. Gas-Heizungen zeigen es
  weiterhin nicht.
- 🧠 **S3-Panels: mehr freier interner Speicher** *(Beta, ungetestet)*: Zigbee2MQTT- und Webserver-Task bekommen am S3
  kleinere Stacks (nach Messung, rund 5,5 KB mehr frei). Anlass: Mit Bluetooth, Zigbee2MQTT und Cerbo GX war der
  interne RAM voll, und der Cerbo verband nicht mehr. P4 unverändert.

**Behoben**
- ⚡ **Cerbo GX blieb bei „Verbinde mit …“ hängen** *(Beta, ungetestet)*: Fehlt der interne Speicher für die
  MQTT-Verbindung, zeigt das Panel jetzt „Zu wenig Speicher – neuer Versuch in 1 min“ und versucht es jede Minute neu.
  Die automatische GX-Suche wiederholt nach so einem Fehlstart erst nach 10 Minuten.

## 0.2.40 – 2026-12-13

**Neu**
- 💧 **Wassertank über den Durchflusszähler** *(Beta, ungetestet; Idee aus Issue #15)*: Durchflusszähler (YF-S201) mit
  Tankgröße zählt den Tankinhalt herunter → Tank-Kachel mit % und Litern. „Tank voll“, „Nachgefüllt …“ (Kanister) und
  „Inhalt …“ in der Weboberfläche (Panel und Satellit) und am Display.
- 💧 **Wasserzähler am Display bedienen** *(Beta, ungetestet)*: Tank-, Verbrauchs- oder Durchfluss-Kachel antippen →
  Fenster mit Tankinhalt, Verbrauch gesamt, Durchfluss und Impulsen je Liter; dort auch **Tankgröße eingeben** (0 = kein
  Tank), **Verbrauch auf 0** (mit Rückfrage) und **Impulse je Liter** abgleichen – am Panel und für Zähler an Satelliten
  (über MQTT/UDP/RS485, nicht Bluetooth; Satellit braucht ebenfalls 0.2.40).
- 💧 **AquaMeter-Wasserzähler** per Bluetooth *(Beta, an keinem Gerät getestet)*: wird am Namen erkannt (sonst von Hand
  zuordnen). Tank-Kachel mit %, „63,4 von 100 l“ und Reserve-Warnung; im Fenster Durchfluss, Verbrauch heute/gestern
  und die Knöpfe Tank voll / Nachgefüllt … / Inhalt … / Tankgröße … / Reserve …. Kalibrierung bleibt in der App.
  Wiki-Seite „AquaMeter“.

**Behoben**
- 🌍 **Bildschirmschoner-Datum** (Issue #15): Wochentag und Monat waren in der englischen, spanischen und französischen
  Firmware deutsch – jetzt übersetzt und in der Reihenfolge der Sprache („Saturday, December 12“, „Sábado, 12 de
  diciembre“, „Samedi 12 décembre“).

## 0.2.39 – 2026-12-12

**Neu**
- 🖨️ **3D-Druck: Frontplatten** *(Beta, noch nicht alle gedruckt/geprüft)*: neuer Ordner `3d-print/` mit STL- und
  OpenSCAD-Dateien für CYD 2,8" sowie Elecrow CrowPanel Advanced P4 7", 9" und 10,1" (Glas bündig, Maße anpassbar).
- 🔋 **WattCycle-Akkus** („WT…“/„XDZN…“, App „WattCycle“) *(Beta, an keinem Akku getestet)*: werden an Herstellerdaten
  bzw. Namen erkannt. Ladezustand, Spannung, Strom, Temperatur, Zyklen, Nennkapazität, Gesundheit, alle Zellspannungen,
  Lade-/Entlade-MOSFET und Alarme, Firmware/Seriennummer. Nur lesen. Wiki-Seite „WattCycle“.

## 0.2.38 – 2026-12-12

**Neu**
- 🧩 **Waveshare ESP32-P4-WIFI6 ohne Display** *(Beta, an echter Hardware ungetestet)*: kleines P4-Board im Pico-Format
  als Panel ohne Bildschirm – bedient über Weboberfläche, App „S.O.C. Live“, Home Assistant und Zusatzdisplays
  (Kachel-Verteilung wie bei jedem Panel). Einrichten im Browser (WLAN „SOC-Panel-…“, Passwort `panelsat`, 4.3.2.1).
  **WLAN lässt sich hier nicht ausschalten**; zurücksetzen ohne Display: 3 × schnell aus/ein = eigenes WLAN an, 5 × =
  Passwörter zurück und Camp-WLAN vergessen, oder Taste BOOT 3 s / 10 s. Zigbee-Modul an GPIO 27/28 der Leiste (ab Werk
  aus). Im Online-Flasher **ein** Eintrag mit Auswahl **Chip Rev. 3** / **Chip Rev. < 3**, je Deutsch und Englisch.
  Wiki-Seite mit allen frei belegbaren Pins und ihrem Verhalten beim Einschalten.
- 🔌 **Schalter am Kabel direkt am Panel** *(Beta, ungetestet)*: alles, was die GPIO-Karte eines Satelliten schaltet,
  jetzt auch an jedem Panel – bis zu 16 Schalter: Relais (auch aktiv Low), Dimmer, Warm-/Kaltweiß, RGB, RGBW und
  Relaisplatinen mit 74HC595 (8–32 Relais). Zustand nach dem Start je Schalter (aus/an/wie zuletzt). Erscheinen als
  Geräte unter „Schalter“ (Kacheln, Regeln, Home Assistant, Zusatzdisplays). Weboberfläche: Einstellungen → Sensoren →
  „Schalter am Kabel“. Ab Werk kein Schalter eingerichtet. Nicht in den Victron-Ausgaben.
- 📶 **WLAN über das USB-Kabel einrichten** *(Beta, ungetestet)*: neuer serieller Befehl `wifi` in allen Panels –
  `wifi` zeigt Stand und IP-Adresse, `wifi scan` listet Netze, `wifi <Name> <Passwort>` verbindet (Namen mit
  Leerzeichen in „…“), `wifi delete` löscht. Passwort wird nie angezeigt. Gedacht vor allem für Panels ohne Display.

**Verbessert**
- 📌 **Pins werden nicht mehr doppelt vergeben** *(Beta)*: Schalter, Sensoren am Kabel, Zigbee-Modul, RS485, CAN, LIN,
  GPS, Modem, Meshtastic, CC1101, Hobby und Votronic prüfen beim Speichern gegeneinander und gegen die Pins des Boards;
  die Weboberfläche nennt, wer den Pin schon nutzt.

## 0.2.37 – 2026-12-12

**Neu**
- ⚖️ **Gasflaschen-Waage am Panel bedienen** (HX711 unter „Sensoren am Kabel“) *(Beta, ungetestet)*: Kachel der Waage
  antippen öffnet ein Fenster mit Füllstand, Gasmenge, Gewicht und Leergewicht. **Flaschengröße** wählen (5, 8, 11,
  33 kg oder eigene), **„Flasche gewechselt“** mit der neuen vollen Flasche drücken – das Panel misst das Gewicht und
  merkt sich daraus das Leergewicht. Für eine angebrochene Flasche **„Leergewicht …“** von Hand eingeben (steht auf der
  Flasche). Mehrere Waagen (z. B. zwei Flaschen) gehen – jede mit eigenen Pins und eigenem Fenster. Tara und
  Kalibrieren bleiben in der Weboberfläche.
  **Auch für Waagen an einem Satelliten:** Das Panel schickt den Befehl per MQTT, UDP oder RS485 (nicht über
  Bluetooth), die neuen Werte kommen mit der nächsten Meldung des Satelliten. Panel **und** Satellit brauchen 0.2.37.
- 🔥 **Truma Trumatic C (C 3402, C 4002, C 6002, C 6002 EH): analoges Bedienteil durch einen Satelliten ersetzen**
  *(Beta, an keiner Heizung getestet)*: Belegung nach Trumas Schnittstellenbeschreibung des Bedienteils (34000-10100).
  Relais K1 „Ein“ (X2-9/10 → X2-4) und K2 „Winter“ (→ X2-7) statt Schiebeschalter, **Raumtemperatur 5–30 °C** wie
  die Skala des Drehknopfs über fünf per PhotoMOS überbrückte Widerstände (Drehknopf bei 5/10/…/30 °C nachmessen),
  Boiler 40/60 °C per PhotoMOS, gelbe/rote Lampe und „Spannung an X2-4“ über Optokoppler. Am Panel eine
  Heizungskachel (Winter = Heizung an, Boiler Eco 40 °C / Heiß 60 °C, Sommer = nur Boiler). Ab Werk aus; nach einem
  Neustart bleibt die Heizung aus. Wiki-Seite „Heizung Trumatic C“ mit Schaltplänen und Messanleitung. Nicht in den
  CYD-Satelliten, der Relaisplatine und dem SmartShunt (Platz). Panel **und** Satellit brauchen 0.2.37.
- ❄️ **EisEx-Knopf auf der Heizungsseite** (Truma DuoControl / MonoControl CS) *(Beta, am Gerät ungetestet)*: Im Editor
  bei der ganzen Seite „Heizung“ einen **EisEx-Schalter** wählen – ein beliebiges schaltbares Gerät (Satelliten-Relais,
  Zigbee, Shelly, WLED, virtueller Schalter). Die Seite zeigt dann oben rechts **EisEx an/aus**; nicht erreichbar =
  halbe Deckkraft. Geht auch, wenn (noch) keine Heizung eingerichtet ist. Ohne Auswahl bleibt alles wie bisher.

**Verbessert**
- 🖼️ **Hintergrundbild im Editor zoomen und verschieben** *(Beta)*: Bisher wurde das Bild immer auf Bildschirmgröße
  gebracht und mittig beschnitten. Jetzt mit Auswahl **Größe** (Bildschirm ausfüllen / Ganz zeigen mit
  Hintergrundfarbe / auf Bildschirmgröße strecken), **Zoom** 100–400 % (auch per Mausrad) und Ausschnitt per Ziehen in
  der Vorschau (Maus oder Finger), Knopf **„Mittig ausrichten“**. Das Panel bekommt wie bisher ein JPEG in genau seiner
  Bildschirmgröße (der Editor steckt in der Firmware, kommt also mit dem Update auf 0.2.37).

**Behoben**
- 🖼️ **Hintergrundbild für ganze Seiten im Editor**: Auf Heizungsseite, Victron-Übersicht, Wasserwaage, E-Block und
  Bootsinstrumenten tat „Bild wählen“ / „Entfernen“ in den Seiten-Eigenschaften nichts (der Knopf war zwar da, aber
  nicht verbunden). Über Einstellungen → Anzeige → „Hintergrundbilder“ ging es schon. *(am Gerät ungetestet)*
- 📝 **Debug-Log: Speicher-Übersicht abgeschnitten** (Issue #12, Log von Maik): Die einmalige Übersicht „Interner RAM
  beim Start“ und die Taskliste (rund 5 KB) liefen durch einen Zwischenpuffer von 1 KB – mitten in der Tabelle fehlten
  Zeilen, die Zustandszeile meldete „… Zeichen verloren“. Der Block geht jetzt direkt ins Log. *(am Gerät ungetestet)*

## 0.2.36 – 2026-12-11

**Neu**
- 🔋 **Offgridtec-Akkus** (App „Offgridtec Akku Viewer“, BMS von Topband) *(Beta, ungetestet)*: Ladezustand, Spannung,
  Strom, Temperatur, Zyklen, Kapazität, Zellspannungen (bis 16) und Alarme (Temperatur, Überstrom, Spannung,
  Kurzschluss). Das Panel hört nur zu, der Akku sendet von selbst. Der Akku hat keinen festen Namen – in der
  Bluetooth-Suche unter „Nicht erkannte Bluetooth-Geräte“ als „Offgridtec / Topband“ zuordnen. Nicht im Mini-Display
  (CYD). Protokoll: `docs/protokolle/offgridtec_topband.md`.
- 🔋 **SmartBat-Akkus** („SmartBat-A…“/„SmartBat-B…“, App „LiFePO4 Power“) *(Beta, ungetestet)*: werden am Namen
  erkannt. Ladezustand, Spannung, Strom, Temperatur, Zyklen, Nennkapazität, bei „SmartBat-B“ auch die Zellspannungen.
  Die Verschlüsselung leitet das Panel aus dem Namen ab, kein Passwort nötig. Nicht im Mini-Display (CYD).
  Protokoll: `docs/protokolle/smartbat.md`.
- 🛰️ **GPS-Empfänger am Kabel** (u-blox NEO-6M, NEO-7M, NEO-M8N und andere NMEA-Module) *(Beta, ungetestet)*:
  Editor → Einstellungen → Fahrzeug → GPS-Empfänger. Liefert die Uhrzeit ohne Internet, Geschwindigkeit, Höhe,
  Fahrtrichtung, Satelliten, Standort (mit Kartenlink) und „Fährt“ als Werte des Geräts „GPS“ für Kacheln und Regeln.
  **Wegfahr-Alarm:** scharf geschaltet merkt er sich den Abstellort und meldet sich mit Ton und Nachricht aufs Handy,
  wenn das Fahrzeug weiter als der eingestellte Radius wegbewegt wird. Baudrate wird automatisch gesucht; mit
  angeschlossenem TX-Pin erkennt das Panel den Modultyp und kann beim NEO-M8 Galileo einschalten. Ab Werk aus, nur
  Panels (nicht Satelliten/Victron Edition). Protokoll: `docs/protokolle/gps_nmea_ubx.md`.
- 🔌 **Zusätzliche serielle Schnittstellen mit SC16IS752** *(Beta, ungetestet)*: bis zu 5 Bausteine am I²C-Bus der
  „Sensoren am Kabel“ = 10 weitere UARTs (UART 10–19), Adresse und Quarz einstellbar. GPS, Votronic (Kabel) und RS485
  können sie als Schnittstelle nutzen (bis 38400 Baud); die eingebauten UARTs bleiben wie bisher.
  Protokoll: `docs/protokolle/sc16is752.md`.

- 📡 **Neue Sensoren am Kabel** *(Beta, ungetestet)*: **BME680** (Temperatur, Feuchte, Druck, Gaswiderstand – ohne
  den IAQ-Index der geschlossenen Bosch-Bibliothek), **BH1750 / GY-302** (Helligkeit), **AGS10** (Luftqualität TVOC;
  verträgt nur langsamen I²C, an eigenen Pins läuft der Bus dann mit 10 kHz). Vorerst nur am Panel.
- 📻 **Funkmodul CC1101** (z. B. EBYTE E07-M1101D, 433 MHz) *(Beta, ungetestet, nur Grundlage)*: Editor → Einstellungen →
  Sensoren. Das Panel erkennt das Modul am SPI-Bus (eigene Pins), stellt die Frequenz ein (315/433,92/868,3/915 MHz) und
  hält es im Empfang; angezeigt werden Signalstärke und Flanken am GDO0 als Lebenszeichen. Geräte auswerten und Senden
  kommen später auf dieser Grundlage. Ab Werk aus, serieller Befehl `cc1101`. Protokoll: `docs/protokolle/cc1101.md`.
- 📶 **Mobilfunk-Modem als Internetzugang** (LTE, z. B. SIMCom A7670E, SIM7600, Quectel EC25/EG25, SIM7070)
  *(Beta, ungetestet)*: Editor → Einstellungen → Netzwerk. Internet über SIM-Karte – als Ersatz ohne Camp-WLAN oder
  immer. Einschalt-Pin (PWRKEY), Reset, Flusssteuerung, APN und SIM-PIN einstellbar; Anzeige von Netz, Signal und
  Adresse. Nutzt die PPP-Bibliothek des Frameworks (esp_modem). 5G-Module nur mit UART-Anschluss. Nicht im runden
  1,46" und im Freenove 2,8". Serieller Befehl `modem`. Wiki: Mobilfunk-Modem.
- 📡 **Meshtastic** *(Beta, ungetestet)*: Meshtastic-Gerät per Kabel (Serial-Modul PROTO, auch UART 10–19) oder WLAN
  (TCP 4403) am Panel. Neue Regel-Aktion **„Meshtastic-Nachricht an …“** – an ein Gerät im Mesh (Name oder !Kennung)
  oder an alle im Kanal, ohne Internet. Geräteliste, Testnachricht, zuletzt empfangene Nachricht; Schutz der Funkzeit
  (gleiche Nachricht 1×/min, max. 30/h). Serieller Befehl `mesh`. Protokoll: `docs/protokolle/meshtastic.md`.
- 🧩 **Neue Platzhalter in Regel-Nachrichten:** `{GPS}` (Position), `{GPS-Karte}` (Kartenlink), `{GPS-Tempo}`,
  `{GPS-Höhe}`, `{Uhrzeit}`, `{Datum}` – und Werte von Geräten ohne Kachel über ihren Schlüssel.

**Verbessert**
- 🌐 Webserver: Platz für 128 statt 112 Adressen (neue Module).
- 📡 **Sensoren am Kabel: 16 statt 8 Sensoren** am Panel (Satelliten bleiben bei 8).
- 📡 Typ „AHT20“ heißt jetzt „AHT20/AHT25/AHT30“ (gleicher Treiber); Hinweis zum Touch-Taster TTP223 beim Typ
  „Kontakt / Eingang“.

**Behoben**
- 🛰️ **Starlink ausschalten konnte die Weboberfläche hängen lassen:** Beim Beenden der Abfrage blieb eine interne
  Sperre gesetzt.
- 🖥️ **Lange Namen auf Kacheln überdeckten Symbol und Wert** (Issue #9, Fotos vom Waveshare 7″ 800×480): Namen wie
  „Liontron EKOcast“ oder „Kühlschrank Feuchte“ brachen in eine zweite Zeile um und wuchsen nach oben über Symbol und
  großen Wert. Der Name bleibt jetzt einzeilig und endet bei Platzmangel mit „…“ (alle Panels mit Kacheln).
- 🔋 **Akku-Fenster, Zeile „Zellen“: Kästchen statt Zeichen** – ein doppelt kodiertes Δ (das es in der Schrift ohnehin
  nicht gibt). Jetzt „3,350–3,352 V · 2 mV“. Ebenso repariert: „…“ und „ %“ bei Geräten aus MQTT (Rollo, Lüfter).
- 🧩 **Automatisch anordnen auf 800×480** (Waveshare 7″/4.3B, CrowPanel 5″): 4 Kacheln je Reihe statt 3 – rechts
  blieb ein Viertel des Bildschirms leer. Gilt für neu angeordnete Seiten; vorhandene Layouts bleiben, wie sie sind.
- 🖥️ **Freenove 2,8″ (2×2-Raster), Victron-Beta Issue #15** *(am Gerät ungetestet)*:
  - Unterzeilen wurden wortweise gekürzt: Die Akku-Kachel zeigte „13,77 V · …“ statt der (negativen) Leistung, das
    Thermometer „86 % · Tür…“. Jetzt werden zuerst die Trenner schmaler, dann wird Zeichen für Zeichen gekürzt (auf
    allen Panels mit Kacheln).
  - Das Symbol lag über dem Namen (z. B. Ladegerät „Hero Charger“). Der Name sitzt jetzt tiefer, der Rand ist schmaler.
  - Datenseiten: Bezeichnungen wie „Netzstrom (230 V)“ brachen um, lange Werte wie „vor 3 Min., Signal schwach“
    liefen unten aus dem Bild. Jetzt gilt die volle Breite, und der Wert wird bei Bedarf kleiner.
- 🌐 **Live-Ansicht beim Freenove:** Antippen jeder Kachel öffnete immer die Werte der ersten Kachel links oben.
- 🌡️ **Klimasensoren (BTHome, Ruuvi, SwitchBot) zeigten zwischendurch „kein Empfang“:** Viele senden nur alle paar
  Minuten (z. B. Xiaomi mit BTHome alle 5 min). Als „kein Empfang“ gelten sie jetzt erst nach 15 min ohne Wert
  (vorher 2 min).

## 0.2.35 – 2026-12-10

**Neu**
- 📡 **Funkmodul ESP32-H2: Zigbee und Bluetooth in einer Firmware** *(Beta, ungetestet)*: Im Online-Flasher gibt es nur
  noch „Funkmodul ESP32-H2 (Zigbee + Bluetooth)“. Das Panel schaltet das Modul selbst um – BT-Modul auf dem
  H2-Steckplatz einschalten und neu starten = Bluetooth-Funkteil, ausschalten und neu starten = Zigbee. Kein neues
  Aufspielen mehr beim Wechsel, angelernte Zigbee-Geräte bleiben im Modul. Einmal die neue Firmware aufspielen (neue
  Speicheraufteilung mit zwei Programmbereichen). Startet das Bluetooth-Programm nicht sauber, kommt nach dem nächsten
  Neustart von selbst wieder Zigbee.
- 🖼️ **Hintergrundbild auch für ganze Seiten** (Heizung, Wasserwaage, Victron-Übersicht, E-Block, Boot): im Editor
  Seite antippen → „Hintergrund“, mit demselben Regler „Abdunkeln“ wie bei Kachelseiten.
- 🌍 **Alle Panels in allen Sprachen**: Jedes Panel gibt es jetzt auf Deutsch, Englisch, Spanisch und Französisch –
  im Online-Flasher als eigene Auswahl je Gerät (neu u. a. Waveshare 7B/4.3B/7″ 800×480, CrowPanel S3 7″, Freenove 2,8″,
  rundes 1,46″ Englisch, Guition, Waveshare 4C). Der Extra-Eintrag „Waveshare 4.3B – English“ entfällt, Englisch ist
  jetzt eine Auswahl beim 4.3B.
- 🐝 **Zigbee-Geräteliste bei jedem Release aktuell**: Die Treiberliste des Funkmoduls wird bei jedem Release aus der
  neuesten Zigbee2MQTT-Version erzeugt (jetzt 26.141.0: 4759 Geräte statt 4672).
- 🐝 **Zigbee direkt: alle Werte aufs Panel, Rollo/Thermostat/Schloss/Lüfter bedienen** *(Beta, ungetestet)*:
  - Jeder Wert eines angelernten Geräts erscheint jetzt als eigener Punkt in der Geräteliste (Gruppe „Zigbee“) und
    lässt sich als Kachel, in Regeln, in der Live-Ansicht und für Home Assistant nutzen: Temperatur, Feuchte,
    Luftdruck, Helligkeit, CO₂, Leistung/Spannung/Strom/Energie von Steckdosen, Akku, Kontakte (zu/offen), Bewegung,
    Wasser, Rauch, Aktionen von Tastern. Bisher gab es nur Kacheln für Lampen und Steckdosen.
  - **Rollos, Thermostate, Schlösser und Lüfter** bekommen dieselben Bedienfenster wie bei Zigbee2MQTT (Auf/Stopp/Zu
    und Position, Sollwert −/+ und Betriebsart, Stufe; Entriegeln nur nach Rückfrage). Einstellbare Werte (Zahlen,
    Auswahlen, Ein/Aus) lassen sich am Panel ändern.
  - Neu angelernte Sensoren, Rollos und Thermostate bekommen von selbst eine Kachel für ihren Hauptwert (einmal je
    Gerät; nach dem Update auch die schon angelernten).
  - Tuya-Geräte (die meisten Rollos und Heizkörperthermostate) gehen mit der bisherigen Zigbee-Modul-Firmware. Für
    Standard-Zigbee-Geräte (Rollo, Thermostat, Schloss, Lüfter) braucht es die **Zigbee-Modul-Firmware 1.1.0**.
  - **Aqara/Xiaomi** *(Beta, ohne Aqara-Gerät getestet)*: Das Funkmodul (1.1.0) liest jetzt die Herstellerdaten der
    Aqara-Geräte – Akku, Temperatur/Feuchte/Luftdruck, Türkontakt, Wassermelder, Steckdosen-Leistung – und die Klicks
    der Aqara-Taster (einfach/doppelt/dreifach/halten, beim Doppeltaster links/rechts/beide).
- 🖥️ **Guition JC8012P4A1 V3** (10,1″, ESP32-P4 Chip-Revision 3) *(Beta, ungetestet)*: eigene Firmware
  `guition-jc8012-r3` (Projekt `p4-rund4`), sonst wie `guition-jc8012`; Anzeige-Werte wie bei der V2 angenommen.
  Im Online-Flasher als eigener Eintrag, Wiki ergänzt.
- 📏 **ADS1115 als Zusatzsensor am Satelliten** *(Beta, ungetestet)*: vier genaue Analogeingänge (16 Bit) über I²C –
  die eingebauten Analogeingänge des ESP32 sind ungenau. Je Kanal ein Faktor für den Spannungsteiler (0 = Kanal aus)
  und „Abgleichen“ mit dem Multimeterwert. Build-Schalter `ads1115` in `satellite/platformio.ini`.
- 🌡️ **Sensoren am Kabel jetzt auch direkt am Panel** *(Beta, ungetestet)*: dieselben Zusatzsensoren wie am Satelliten
  (BME280/BMP280, SHT3x/4x, AHT20, SCD40/41, INA219/226, ADS1115, DHT22, HX711, Ultraschall, Durchfluss, Schwimmer) –
  Weboberfläche → Einstellungen → Sensoren → „Sensoren am Kabel“. I²C beim P4 am I²C-Stecker (wie der E-Block) oder an
  eigenen Pins (zweiter Bus), bei den S3-Panels an eigenen Pins. Werte erscheinen als Geräte unter „Sensoren“ (Kacheln,
  Regeln, Home Assistant). Gemessen wird in einem kleinen eigenen Task, der erst startet, wenn ein Sensor eingerichtet
  ist. Nicht im runden 1,46″, im Freenove 2,8″ und in den Victron-Ausgaben (Flash bzw. keine freien Pins).
  - 📐 **MPU-6050 für die Wasserwaage direkt am Panel** *(Beta, ungetestet)*: neuer Typ „MPU-6050 (Neigung für die
    Wasserwaage)“ unter „Sensoren am Kabel“ – beim CrowPanel P4 einfach an den I²C-Stecker J13 (1 SCL, 2 SDA, 3 3,3 V,
    4 GND). Danach bei der Wasserwaage als Sensor „MPU-6050 (Sensoren am Kabel)“ wählen. Einbaulage beliebig, auch
    senkrecht an der Wand (erst Nullpunkt setzen, dann den Assistenten). Gelesen wird alle 0,2 s, nur wenn eingerichtet.
  - 🌡️ **DS18B20, Analogeingänge, Tanksonden und Kontakte jetzt auch direkt am Panel** *(Beta, ungetestet)*: die Anschlüsse,
    die es bisher nur auf der GPIO-Karte des Satelliten gab, als neue Typen unter „Sensoren am Kabel“ –
    DS18B20 (bis 4 Fühler an einem Pin, nach Adresse sortiert, ohne Warten gemessen), Analogeingang (zwei Punkte
    umrechnen, eigene Einheit, „jetzt = Punkt 1/2“) und Tank mit Sonden (Stangen je GPIO mit optionaler Masse-Stange,
    kontaktlose XKC-Y25 oder Widerstandsleiter an einem Analog-Pin mit „übernehmen“ je Stufe; alle 60 s und nur kurz
    bestromt), Kontakt/Eingang (Tür, Schalter, Taster gegen Masse, entprellt, Anzeige „zu/offen“ oder „an/aus“; dann
    wird alle 20 ms abgefragt, sonst bleibt der Takt bei 0,2 s).
- ⛵ **NMEA 2000 für Boote – eigene Firmware `crowpanel-p4-n2k`** (CrowPanel Advanced 7″/9″/10,1″, Deutsch und
  Englisch) *(Beta, an keinem Boot getestet)*: liest am CAN-Bus mit (CAN-Transceiver an zwei frei wählbaren Pins) –
  Tanks, Batterien (Spannung, Strom, Ladestand, Restzeit), Motoren (Drehzahl, Temperaturen, Öldruck, Verbrauch,
  Stunden), Tiefe, Fahrt, Kurs, Wind, Temperaturen, Luftfeuchte, Luftdruck und Schalterbänke (nur Anzeige). Die Werte
  erscheinen als Gerät „NMEA 2000“ (Kacheln, Regeln, Home Assistant). Das Panel hört nur mit und sendet nichts. Im
  Editor zeigt eine Liste, welche Nachrichten am Bus ankommen. Build-Schalter `custom_n2k` in
  `p4-sock32/platformio.ini`; die normalen Firmwares bleiben ohne. Mehrteilige Nachrichten über die
  NMEA2000-Bibliothek von Timo Lappalainen (MIT). Nicht NMEA-2000-zertifiziert.
  - **Seite „Bootsinstrumente“** (Seiten-Art im Webeditor): Windrose mit scheinbarem und wahrem Wind (Bug oben,
    Steuerbord grün, Backbord rot), dazu Tiefe, Fahrt, Kurs, wahrer Wind, Wassertemperatur/Luftdruck und Ruderlage.
  - **Ankeralarm**: „Anker hier setzen“ nimmt die GPS-Position vom NMEA 2000 (129025/129029), Radius einstellbar
    (Panel und Weboberfläche, auch „Abstand + 10 m“). Länger als 10 s außerhalb des Kreises oder 30 s ohne Position →
    Alarmton alle 4 s, Hinweis und Handy-Nachricht (falls eingerichtet); Ton abstellbar, Anker bleibt nach einem
    Neustart gesetzt. Punkte „Ankeralarm“ und „Abstand zum Anker“ für Regeln und Home Assistant.
  - **Panel-Werte ins NMEA 2000 senden** (ab Werk aus, wirkt nach Neustart): das Panel meldet sich als Anzeigegerät
    am Bus an (Address Claim) und sendet frei gewählte Panel-Werte alle 2,5 s als Tank (127505), Batterie
    (127508/127506), Temperatur (130312/130316) oder Luftfeuchte (130313) – z. B. Bluetooth-Tanks oder den SmartShunt
    für den Kartenplotter. Werte vom NMEA 2000 selbst werden nie zurückgesendet.
  - **Weitergabe ins WLAN** (ab Werk aus): NMEA 0183 per TCP und UDP auf Port 10110 (OpenCPN, Navionics, Aqua Map,
    Signal-K-Server) und ein Signal-K-Datenstrom (WebSocket auf Port 3000, z. B. WilhelmSK, KIP) mit Navigation,
    Wind, Tiefe, Tanks und Batterien.

- 🧩 **MQTT: alle Gerätearten der Discovery, Tasmota ohne Zusatzeinstellung, Zigbee2MQTT-Sensoren** *(Beta, ungetestet)*:
  - **Discovery (ESPHome, Tasmota & Co.)** kennt jetzt neben Sensoren, Binärsensoren, Schaltern und Lampen auch
    Knöpfe, Szenen, Zahlen, Auswahlen, Texte, Rollos/Markisen/Ventile, Klima/Heizung/Warmwasser/Luftbefeuchter,
    Lüfter, Schlösser und Sirenen, dazu die geräteweise Discovery (`homeassistant/device/…`). Lampen lassen sich jetzt
    auch dimmen und in Farbe/Farbtemperatur stellen (ESPHome JSON-Schema und Tasmota-Standardschema).
  - **Tasmota** wird auch über seine eigene Discovery erkannt (Werkseinstellung, kein `SetOption19` nötig): Relais,
    Lampen mit Helligkeit/Farbtemperatur/Farbe, Rollos (Shutter) und alle Sensoren.
  - **Zigbee2MQTT**: neben Lampen und Schaltern erscheinen jetzt auch Sensoren (Temperatur, Feuchte, Akku …),
    Tür-/Fensterkontakte, Bewegungs- und Wassermelder, Rollos, Thermostate, Lüfter, Schlösser und einstellbare Werte –
    als Gruppe „Zigbee2MQTT“ in der Geräteliste. Beim ersten Start nach dem Update holt das Panel die Geräteliste
    einmal neu.
  - **Bedienfenster am Panel**: Rollo Auf/Stopp/Zu und Position, Klima An/Aus, Sollwert −/+ und Betriebsart, Lüfter
    Stufe und Betriebsart, Zahl mit Schieber und −/+, Auswahl als Liste, Text über die Tastatur. Schloss: Entriegeln
    nur nach Rückfrage. Kacheln zeigen Position, Ist-/Sollwert, Stufe bzw. Auswahl. Live-Ansicht/Zusatzdisplays/Regeln
    können auf/zu bzw. an/aus; die Web-Schnittstelle nimmt Rollo-, Sollwert- und Auswahl-Befehle an
    (`{"point":…,"set":…,"value":…}`).
  - Die Sicherungen der Geräte bleiben aktiv – das Panel schickt dieselben Befehle wie Home Assistant.
- 📐 **Wasserwaage im Victron-Display (CYD)** *(Beta, ungetestet)*: Sensor MPU-6050 direkt am Stecker CN1 (3,3 V,
  GND, GPIO 27 = SDA, GPIO 22 = SCL; neues Modul `level_mpu`, Build-Schalter `WITH_LEVEL_MPU`, ab Werk aus) oder Ruuvi
  Tag. Kachel „Wasserwaage“, antippen = Vollbild mit Draufsicht und Libelle (drehbar), Einrichtung in der Weboberfläche
  des Displays (Sensor, Fahrzeug, Maße, Nullpunkt, Assistent). Einzige Ausnahme von „keine neuen Funktionen fürs CYD“.

**Verbessert**
- 🧩 **Tür-/Fensterkontakte aus der MQTT-Discovery** zeigen jetzt richtig „offen/zu“ (in Home Assistant heißt „an“
  bei Türen „offen“); andere Binärsensoren (Bewegung, Wasser …) zeigen „An/Aus“ statt „zu/offen“.
- 📐 **Libelle liegt wie das Fahrzeug daneben** *(Beta)*: Steht die Deichsel bzw. das Fahrerhaus in der Draufsicht links,
  zeigt jetzt auch die Libelle „Deichsel/Front“ links und „Heck“ rechts (bisher oben/unten) – die Blase wandert passend
  dazu. Gilt für die ganze Wasserwaagen-Seite (auch gedreht 90°/180°/270°), das Kachel-Fenster, das Victron-CYD und die
  Vorschau im Editor.
- 📐 **Wasserwaage als ganze Seite drehbar** *(Beta, ungetestet)*: Libelle und Fahrzeug-Draufsicht lassen sich um
  0°, 90°, 180° oder 270° drehen (im Uhrzeigersinn) – für ein quer oder verkehrt herum eingebautes Panel, damit man
  sieht, wohin sich das Fahrzeug wirklich neigt. Webeditor → Seite „Wasserwaage“ → „Libelle und Fahrzeug drehen“.
  Hochkant wird die Draufsicht kleiner, die Beschriftungen bleiben aufrecht.

**Behoben**
- 🛠️ **Firmware für Waveshare 4.3B und Waveshare 7" (800×480) ließ sich nicht bauen**: Einige Schalter standen in der
  Bau-Konfiguration doppelt mit verschiedenen Werten; seit 0.2.35 bricht der Bau daran ab. Jetzt steht jeder Wert nur
  noch einmal drin (gilt auch für CrowPanel S3 7" und die 4.3B-Victron-Edition).

## 0.2.34 – 2026-12-09

**Neu**
- 🖥️ **Guition JC1060P470** (7″, 1024 × 600, ESP32-P4) *(Beta, ungetestet)*: eigene Firmware `guition-jc1060`
  (Display-Treiber JD9165, Touch GT911, WLAN/Bluetooth über den C6 mit gedrosseltem SDIO-Takt). Ab Werk für die V2;
  V1 (schwarze Platine) und V1 mit gelber Platine (Touch gespiegelt) lassen sich in der Weboberfläche umstellen.
  Kein Zigbee-Steckplatz, Ton noch aus. Display-Werte aus ESPHome (MIT).
- 🖥️ **Guition JC8012P4A1** (10,1″, ESP32-P4) *(Beta, ungetestet)*: eigene Firmware `guition-jc8012`, Oberfläche
  quer mit 1280 × 800 (das hochkant eingebaute Panel wird gedreht), Display-Treiber JD9365, Touch GSL3680. Ab Werk V2,
  V1 in der Weboberfläche umstellbar; die V3 (neuer Chip) folgt später. Die Firmware-Tabelle des Touch-Chips wird
  beim Bauen aus Guitions Paket geladen (ohne Lizenz, daher nicht im Repository). Victron-Übersicht als ganze Seite
  gibt es in dieser Größe noch nicht.
- ⚙️ **Board umstellen** in der Weboberfläche (Einstellungen → Info, nur P4) *(Beta)*: andere Revision derselben Platine
  wählen (z. B. Guition V1/V2), wenn Bild oder Touch nicht passen; angeboten werden nur Boards mit gleichem Display-Format
  und gleicher Funkchip-Anbindung, damit das WLAN nach dem Neustart weiterläuft.
- 📶 **Zigbee-Sendeleistung einstellbar** (Einstellungen → Zigbee, H2-Funkmodul) *(Beta)*: Automatisch oder
  20 … −24 dBm, Hinweis auf die EU-Grenze (mit der 3-dBi-Antenne höchstens 17 dBm). Braucht Modul-Firmware 1.0.1.
- 📖 Wiki: neue Seiten **Guition JC1060P470** und **Guition JC8012P4A1** (DE/EN), Board-Infos und README ergänzt.

**Behoben**
- 📐 **Ganze Seite „Wasserwaage“ und „E-Block“ fehlten in Live-Ansicht, App und Editor** (Issue #10): Beim Laden des
  Layouts hat die Weboberfläche die Seitenart verworfen – die Seite erschien als leere Kachelseite, und nach dem
  nächsten Speichern im Editor auch am Panel. Seitenart einmal im Editor wieder einschalten, falls sie schon weg ist.

## 0.2.33 – 2026-12-08

**Neu**
- 🔋 **Renogy-Powerstations** (Renogy 500 „RPS5080AA-PCS-G1“ am BT-1/BT-2, Phoenix; RNGRPS…: PEX *(Beta)*): eigene
  Geräteart unter **Power Stations** statt „Laderegler“ – Ladestand, Eingang/Ausgang gesamt, AC-/Solar-/USB-C-Eingang,
  AC-/12-V-/USB-Ausgang, Restzeit, Temperatur. **AC, 12 V (DC) und USB schaltbar** (Panel, Web, Satellit). An einer
  Renogy 500 getestet; schon eingerichtete Geräte stellen sich beim nächsten Abruf selbst um. Feldbelegung aus der
  Renogy-App 1.10.86 (eigene Umsetzung).
- 🔘 **Virtuelle Schalter** *(Beta)*: Schalter ohne Gerät (z. B. „Nachtmodus“), im Editor in der Geräteliste unter
  **Virtuelle Schalter** anlegen, umbenennen und löschen (bis 16). Als Kachel antippbar, in **Regeln** als Auslöser,
  Bedingung und Aktion (auch ohne Kachel), in Home Assistant als Schalter. Der Zustand bleibt nach einem Neustart erhalten.
- 🔋 **Renogy Smart Shunt 500** (RNGSHUNT500…) *(Beta)*: Spannung, Strom, Ladestand, Kapazität, Temperatur, Zyklen.
- 🔍 **Gemeinsame Bluetooth-Suche** im Editor *(Beta)*: neuer Reiter **Bluetooth-Suche** – eine Suche für Akkus,
  Batteriewächter, Laderegler, Power Stations, Sensoren, Kühlboxen, Heizungen und Victron, nach Art gruppiert; nicht
  erkannte Geräte dort von Hand zuordnen. Der Reiter **Akkus (BMS)** heißt jetzt **Akkus & Energie** und ist in
  Akkus / Batteriewächter / Laden unterteilt; die Fachreiter zeigen nur noch die eingerichteten Geräte.
- 💡 **Truma Aventa: Ambiente-Licht** *(Beta, an keiner Aventa getestet)*: als dimmbare Lampe „Aventa-Licht“ (Kachel,
  Regeln, Home Assistant), sobald die Aventa ihr Licht meldet. Helligkeit (LightStep) ungeprüft.
- 📖 Wiki: neue Seite **Renogy-Power-Stations**, Renogy-Seite um Smart Shunt 500 und Laderegler mit eigenem Bluetooth
  ergänzt, Bluetooth-Suche, virtuelle Schalter (Weboberfläche, Regeln) und Aventa-Licht beschrieben (DE/EN).
- 🔍 Serieller Befehl **`renogy scan`**: liest die Register eines Renogy-Geräts roh ins Protokoll (Diagnose für
  unbekannte Geräte, bleibt dauerhaft drin).

**Verbessert**
- 🔋 **Renogy-Erkennung wie die Renogy-App** *(Beta)*: Laderegler und DC-DC-Lader mit eingebautem Bluetooth
  (RNGRCC…, RNGRCB…, RNGRBC21…, REGO), Akkus mit eingebautem Bluetooth und alle Wechselrichter-Namen werden erkannt;
  am BT-1/BT-2 ohne Modellantwort wird ein Wechselrichter gesucht (Adresse FF/01/20); alle RBC… gelten als DC-DC-Lader.
- 🔋 Renogy-Akkus: Stromauflösung (0,1 A / 0,01 A) je Modell wie in der Renogy-App statt nach dem Namen *(Beta)*.
- 🔋 Renogy-Laderegler: Ladephasen 9–14 (Bulk, Absorption, Ausgleich, Erhaltung …) werden angezeigt *(Beta)*.
- 🔋 Renogy-DC-DC-Lader (DC-DC + MPPT): **Ladeleistung** aus Register 0x0109, Solarleistung aus Spannung × Strom *(Beta)*.
- ❄️ **Truma iNet X / Aventa: stabilere Anmeldung** *(Beta)*: Geräteliste beim Vermittler holen und jedes Gerät einzeln
  abfragen (statt Rundruf, der die Verbindung mit Antworten zuschüttet), Themen in Paketen zu 10 abonnieren, jede
  Teil-Nachricht quittieren – nach den Erkenntnissen aus omc69/Truma-Aventa2-HomeAssistant-Integration (MIT).

**Behoben**
- 🔋 Bluetooth-Kacheln (Akkus, Renogy, Power Stations …) wurden bei jedem Abruf kurz halb durchsichtig („kein
  Empfang“), bis der erste neue Wert kam – sie bleiben jetzt mit den letzten Werten deckend.

## 0.2.32 – 2026-12-08

**Neu**
- 🔌 **E-Block CBE DS-300 direkt am P4-Panel** *(Beta, an keinem Fahrzeug getestet)*: ersetzt das Bedienteil
  (PC-100/PC-200/PC220) am 16-poligen Stecker 17 – ein PCF8574 schaltet über zwei Relais die 12-V-Verbraucher
  (Ausschalten nur nach Rückfrage) und die Wasserpumpe, ein ADS1115 (optional ein zweiter) misst Temperaturfühler,
  Tanksonden (Frisch-/Grauwasser), Spannungen und Ein/Aus-Eingänge. Einstellungen → **E-Block** im Editor, Werte als
  Kacheln unter „CBE“ und als **ganze Seite „E-Block“** (Panel und Live-Ansicht). Ausfallsicher: in Ruhe bleibt alles
  an. Belegung und Schaltung von [danderik88/cbe-ds300-esphome-panel](https://github.com/danderik88/cbe-ds300-esphome-panel)
  (MIT) – Anleitung im Wiki unter **E-Blocks → CBE DS-300**.
- 🔌 **Nordelettronica (NE185/NE355) gehört jetzt auch zu den E-Blocks**: erscheint auf der ganzen Seite „E-Block“
  (Licht innen/außen und Pumpe als große Schalter) und im Editor-Reiter „E-Block“ (Einrichtung weiter unter RS485).
- 📖 Wiki: neue Rubrik **E-Blocks** (CBE DS-300, Nordelettronica – Seite umgezogen, alter Link führt weiter) und
  Abschnitt „Bedienteil NE187 ersetzen“ (Vorspannung, Kaltstart) und Anschlussbild nach Ehuntabi/nordelettronica-ne185-rs485.
- 📡 **Zigbee-Kanal frei wählbar** *(Beta)*: im Web-Interface unter Einstellungen → Zigbee → **Funkkanal**
  (Automatisch oder 11–26, mit Rückfrage). Das ganze Netz wechselt den Kanal; Geräte mit Dauerstrom ziehen gleich
  mit, Geräte mit Batterie beim nächsten Aufwachen. Der Kanal bleibt nach einem Neustart erhalten. Hinweis: neben den
  WLAN-Kanälen 1/6/11 sind 15, 20 und 25 am ruhigsten.
- 📟 **Alternativ-Firmware für CYDs mit ST7789-Display** *(Beta)*: CYD-Satellit und Zusatzdisplay CYD gibt es
  zusätzlich als „ST7789“-Fassung (Online-Flasher, `satellit-cyd-st7789.bin`, `zusatzdisplay-cyd-st7789.bin`) – für CYDs,
  deren ST7789 nicht wie beim CYD2USB gedreht ist. Die normale Firmware erkennt den CYD2USB weiter selbst. Danke an
  ulrichhorn76 (Victron-Beta Issue #18).
- 📶 **P4: Bluetooth-Vorfilter im Funkchip** *(Beta, an keinem Panel getestet)*: Mit der eigenen C6-Firmware
  [soc-c6-hosted](https://github.com/cyclemat/soc-c6-hosted) filtert der ESP32-C6 die Bluetooth-Werbepakete schon vor
  der Leitung zum P4 – nur noch die der eingerichteten Geräte (bis 64) kommen durch. Das entlastet den P4 und hebt die
  12er-Grenze der Whitelist auf; WLAN-Funkzeit spart es nicht. Beim Suchen und Koppeln lässt der C6 alles durch.
  Das Panel erkennt die Firmware selbst – mit der Original-Firmware bleibt alles wie bisher. Aufspielen: Datei als
  `c6.bin` auf die SD-Karte, Editor → Info → Funkmodul → „Aus SD-Datei c6.bin“. Zustand: serieller Befehl `c6filter`.
- 📶 **Bluetooth am Panel ausschalten** *(Beta)*: Editor → Info → Funkmodul. Das Panel startet Bluetooth dann gar
  nicht; beim P4 hat der Funkchip die ganze Funkzeit für das WLAN (geht mit Original- und eigener C6-Firmware). Wirkt
  nach einem Neustart.
- 🔌 **Externes Bluetooth-Modul als Funkteil – für alle Panels** *(Beta)*: Ein ESP32-C3 Super Mini mit der neuen
  Firmware „BT-Modul“ (Online-Flasher → Satelliten und Zubehör → „Bluetooth-Modul ESP32-C3 Super Mini“) übernimmt das
  ganze Bluetooth des Panels: Suche UND Verbindungen (Akkus, Truma, Hymer, Victron, Sensoren) laufen als HCI über eine
  normale RX/TX-Leitung, Pin an Pin ohne Wandler (460800 Baud). Der eigene Funkteil des Panels bleibt dann aus – beim
  P4 hat der C6 die ganze Funkzeit für das WLAN, beim S3 startet der eingebaute Bluetooth-Teil gar nicht (spart
  internen Speicher). Editor → RS485 → „Externes Bluetooth-Modul“: Panel-Pins eintragen, einschalten, neu starten;
  Pins am Modul per USB-Befehl `pins RX TX` (ab Werk RX 20 / TX 21). Getestet am CrowPanel 7" P4 (IO53/IO54 der
  Erweiterungsleiste): Suche, Akku mit PIN-Kopplung, Umschalten zurück auf den C6. S3-Panels und das runde Panel noch
  nicht getestet. Nach dem Wechsel haben gekoppelte Geräte eine andere Panel-Adresse vor sich – Akkus koppeln von
  selbst neu, andere Geräte (z. B. Hymer, iNet X) evtl. einmal neu koppeln.
- 🧪 **Satelliten-Firmware per Kabel und automatische Baudrate** *(nur Theorie, an keinem Gerät getestet)*: Panel
  überträgt eine Satelliten-Firmware über RS485 an genau einen Satelliten (Knopf „Firmware“ unter Einstellungen →
  RS485), Satelliten suchen die Baudrate selbst. Einzelheiten und Warnhinweise im Wiki (RS485).
- 📶 **H2-Modul als Bluetooth-Funkteil im P4** *(Beta, an keinem Panel getestet)*: neue Firmware für das ESP32-H2-Modul
  im Steckplatz (Projekt `h2-bt/`) – statt Zigbee macht der H2 dann das Bluetooth des Panels (reiner BLE-Controller,
  HCI über die Leitung zum Panel, 460800 Baud), das WLAN im C6 hat seine Funkzeit für sich. Datei
  per USB-C am Modul aufspielen (Online-Flasher → Satelliten und Zubehör →
  „Bluetooth-Funkmodul ESP32-H2“), im Editor → RS485 → „H2-Steckplatz“; Zigbee und
  BT-Modul gehen nur abwechselnd (gleiche Leitung).

**Verbessert**
- 📡 **Zigbee-Modul (ESP32-H2): eigene Firmware 1.0.0 im eigenen Repo**
  [zigbee-h2-coordinator](https://github.com/cyclemat/zigbee-h2-coordinator) – dieselbe Firmware wie im
  open-simple-HA Display, hier als Untermodul `zigbee-h2/` (nach dem Klonen `git submodule update --init`). Das
  Protokoll zum Panel ist dort in der README beschrieben. Das Modul meldet seine eigene Version (`fw 1.0.0`).
- 📡 **Zigbee-Steckdosen schalten zuverlässiger** *(Beta)*: nicht bestätigte Ein/Aus-Befehle werden bis zu dreimal
  wiederholt, dabei wird die Netzadresse des Geräts neu erfragt (wie bei Zigbee2MQTT).
- 📡 **Messwerte-Abfrage je Steckdose einstellbar**: in den Einstellungen des Geräts „measurement poll interval“
  (0–3600 s, 0 = nie).
- 📡 **Warnung bei sehr schwachem Zigbee-Empfang** *(Beta)*: ist das stärkste Netzgerät 10 min lang schwächer als
  −88 dBm, meldet das Modul „Antenne am Funkmodul prüfen“ (im Zigbee-Protokoll).
- 🔋 **AFERIY/BrightEMS-Powerstations: Ausgangsleistung vollständig** (Issue #4) *(Beta, am Log geprüft)*: die
  Gesamtleistung zählt jetzt AC, DC und USB zusammen (vorher fehlte bei eingeschaltetem AC der DC-Anteil), dazu
  AC-Ausgang und DC-Ausgang einzeln. Zugeordnet nach dem Log mit 60-W-Lampe an AC, Handy an USB und Einspeisung.
- 💾 **Backup auf die SD-Karte**: schlägt das Anlegen des Ordners fehl, nennt die Meldung jetzt den Grund (z. B. zu
  wenig Arbeitsspeicher), das Debug-Log zusätzlich Fehlercode und freien Speicher (Issue #9).
- 📝 Debug-Log: die Warnung „Interner RAM knapp“ wiederholt sich bei dauerhaft knappem Speicher nur noch alle
  10 min (neuer Tiefstwert weiter sofort) (Issue #9).

**Behoben**
- 📡 Der Taub-Wächter des Zigbee-Moduls zählt nur noch Netzgeräte: Bewegungsmelder mit Batterie kamen auch bei fast
  taubem Empfänger durch und verdeckten den Fehler.
- 👆 **Kacheln mit Füllstand ließen sich nur oberhalb des Füllstands antippen** (Akku, Powerstation, Gas, Tank;
  Issue #4): die farbige Fläche nahm das Antippen weg. Jetzt reagiert die ganze Kachel.
- 🌗 **Live-Ansicht und Apps: Heizungsseite im hellen Modus kaum lesbar** (Issue #11): die Karte ist dunkel wie am
  Panel, die Schrift kam aber aus dem hellen Farbschema. Jetzt in beiden Modi lesbar.
- 📱 **Live-Ansicht hochkant (iPhone-/Android-App): Seiten-Reiter sprangen beim Schieben zurück an den Anfang**
  (Issue #11) – die Leiste wurde bei jeder Aktualisierung neu gezeichnet. Jetzt nur bei Änderungen, die Position
  bleibt. Wirkt mit dem Panel-Update, die Apps bleiben gleich.
- 🛠️ **Selbst bauen: „mbedtls/aes.h: No such file or directory“** – die pioarduino-Plattform „stable“ ist seit
  19.11.2026 Arduino 4.0 (ESP-IDF 6.1), damit bricht der Build ab. Alle platformio.ini nehmen jetzt fest die
  getestete 55.03.312 (Victron-Beta Issue #18).
- 🔋 **Akku: gespeicherte Kopplung scheitert** (z. B. nach dem Wechsel zwischen eigenem Funkteil und BT-Modul – andere
  Bluetooth-Adresse): beim nächsten Versuch löscht das Panel die alte Kopplung und koppelt neu (mit PIN), statt immer
  wieder zu scheitern. Getestet mit Super B Epsilon.
- 🛡️ Kopplung löschen bei Hymer, iNet Box und FreshJet fasst Bluetooth nur noch an, wenn es läuft (vorsorglich: war
  Bluetooth nie gestartet, griff das Löschen auf den nicht gestarteten Stack zu).

## 0.2.31 – 2026-12-06

**Neu**
- ⛽ **Gasolina und SkyRC PTS01 (Berger Smart Level Gas)** *(Beta, ungetestet)*: zwei weitere Ultraschall-Sensoren
  für Gasflaschen, eingerichtet wie Mopeka (Gas/Heizung → Mopeka → Suchen). Beide senden offen, das Panel hört nur
  mit. Gasolina: Füllhöhe, Batterie, Signal. PTS01: Füllhöhe (mit Temperaturausgleich für Propan), Temperatur,
  Batterie.
- 📐 **SkyRC-Wasserwaage (RVLevel/RVbalance) und Berger/HY Nivellier-Kreisel (App „Berger Smart“)** *(Beta,
  ungetestet)*: unter Sensoren → „Weitere Bluetooth-Geräte“ hinzufügen. Neigung längs/quer und Akku stehen unter
  „BT-Geräte“, beim HY-Kreisel auch der Ausgleich je Ecke in cm und die Temperatur. Beide lassen sich als Sensor
  der **Wasserwaage** wählen.
- 🔋 **SkyRC-Batteriewächter** (BatterySense, BatMonitor, BVM02, BVM48, CarCell) *(Beta, ungetestet)*: Spannung
  und Temperatur unter „Weitere Bluetooth-Geräte“.
- ⚖️ **Berger/HY Achslast-Waage** (Berger Smart Scale) *(Beta, ungetestet)*: Gewicht des gewählten Rads, Rad-Nummer
  und Akku unter „Weitere Bluetooth-Geräte“.
- 🔋 **Berger-Akku mit ASCII-Protokoll** (App „Berger“) *(Beta, ungetestet)*: Ladezustand, Spannung, Strom,
  Temperatur, Zyklen, Nennkapazität, Zellspannungen. Der Akku hat keinen festen Namen – unter Akkus suchen und bei
  „Andere Bluetooth-Geräte in der Nähe“ als „Berger (ASCII)“ zuordnen.
- 🛞 **Berger/HY Reifendruck** *(Beta, ungetestet, unklar)*: die Sensoren werden erkannt, das Panel zeigt aber nur
  Rohwerte (Spannung, Druck, Temperatur, Beschleunigung), weil die Umrechnung noch nicht bekannt ist. Mit
  eingeschaltetem Debug-Log landen die Rohdaten im Log.

**Verbessert**
- 🔗 **Weitere Bluetooth-Geräte reihum** *(Beta, ungetestet)*: Junctek, LevelMate, Xantrex, SkyRC und Berger/HY
  brauchen eine Verbindung, das Panel hält aber nur eine gleichzeitig. Bisher blieb das erste Gerät dauerhaft dran
  und die anderen kamen nie zum Zug. Jetzt wechselt es reihum (jedes Gerät etwa 1 Minute, der Sensor der
  Wasserwaage 5 Minuten); der SkyRC-Batteriewächter wird alle 2 Minuten kurz gelesen. Ein Gerät, das nicht
  antwortet, wird mit wachsendem Abstand erneut versucht.
- 🔗 **Bluetooth-Platz für Powerstations und Akkus**: die weiteren Bluetooth-Geräte verbinden sich nur noch, wenn danach
  noch ein Bluetooth-Platz frei bleibt. Powerstations, Akkus (BMS) und Victron-Bedienung kommen so weiter durch.
- 🐞 **Debug-Log für unklare Geräte**: bei Gasolina, SkyRC PTS01, SkyRC-Geräten, Berger/HY und Berger (ASCII)
  schreibt das Panel mit eingeschaltetem Debug-Log die Rohdaten mit (gedrosselt). Damit lassen sich die
  Umrechnungen an echten Geräten prüfen.
- 📲 **Android-App „S.O.C. Live“ im eigenen Repository**: Quellcode und Download liegen jetzt unter
  [soc-live-android](https://github.com/cyclemat/soc-live-android) (Releases). `release/soc-live.apk` im Hauptprojekt entfällt; das Wiki
  verlinkt die neue Adresse. Der Quellcode ist zum Ansehen und Selbstbauen da, eine eigene Veröffentlichung der App
  ist laut Lizenz nicht erlaubt.
- 🔋 **Berger LFP** (App „Berger LFP“, JBD-BMS) *(Beta, ungetestet)*: Namen „11608…“/„BER11608…“ werden als JBD
  erkannt, die Variante mit Dienst FFF0 und vertauschten Kanälen (Schreiben FFF1, Notify FFF2) wird versucht.
- 📄 Protokolle: `docs/protokolle/berger_skyrc_gasolina.md`.

## 0.2.30 – 2026-12-06

**Neu**
- 📐 **Wasserwaage als ganze Seite** *(Beta)*: Im Editor eine Seite auf „Ganze Seite: Wasserwaage“ stellen – das
  Panel zeigt dann groß den nächsten Schritt („Rechts 2,5 cm anheben“) in Grün/Bernstein/Rot, die Neigung längs und
  quer, die Draufsicht mit Zentimetern an den Rädern bzw. am Stützrad und die Libelle. Live-Ansicht und App zeigen
  dieselbe Seite mit echten Werten (jede Sekunde neu). Für Panels ab 800 Pixel Breite (nicht rund, nicht
  Victron-Edition). Ist die Wasserwaage nicht eingerichtet, steht dort ein Hinweis.

**Verbessert**
- 📱 **App „S.O.C. Live“ hochkant auch für ganze Seiten** *(Beta)*: Victron-Übersicht, Heizungsseite und Wasserwaage
  werden hochkant nicht mehr als kleines Querbild in der Mitte gezeigt, sondern füllen die Breite: Victron-Kurzinfo,
  Übersicht, Füllstände und Meldungen untereinander mit den Reitern fest unten, die Heizung mit den Funktionstasten
  unter den Werten, die Wasserwaage mit Draufsicht und Libelle untereinander. Neu in `release/soc-live.apk`;
  iPhone-App ab 0.2.30.
- 🖼️ **Hintergrundbilder auch in den Einstellungen** *(Beta)*: Einstellungen → Anzeige → „Hintergrundbilder“ zeigt
  alle Seiten mit Vorschau; je Seite „Bild wählen“, „Ersetzen“ und „Entfernen“ (gleicher Dialog wie im Editor:
  zuschneiden, abdunkeln). Jede Seite kann ihr eigenes Bild haben. Victron-Übersicht und Heizungsseite haben keinen
  Hintergrund und fehlen deshalb in der Liste. Bisher ging das nur im Editor über die Seiten-Eigenschaften.
- 📸 **Bildschirmfoto für alle Panels** *(Beta)*: In der Weboberfläche unter Einstellungen → Info → „Bildschirmfoto
  herunterladen“ (BMP, ohne Kabel). Über USB mit dem seriellen Befehl `screenshot` – bisher nur in der Victron-Edition
  und der Display-Testfirmware, jetzt auf allen Panels mit Bildspeicher (nicht CrowPanel 1,46" und Freenove 2,8").
  Die Daten gehen jetzt lauflängenkodiert und auf der Schnittstelle zurück, über die der Befehl kam, damit es auch über
  USB-Seriell-Wandler mit 115200 Baud in vertretbarer Zeit geht.
- 🧰 **`tools/screenshot.py` neu** *(Beta)*: sucht die seriellen Schnittstellen selbst und lässt eine auswählen,
  speichert als PNG im Bilder-Ordner des Benutzers (Windows auch bei verschobenem Ordner, macOS `~/Pictures`, Linux
  XDG-Bilderordner) und fragt, wohin, wenn es den nicht gibt. Neue Wiki-Seite „Werkzeuge“ (DE/EN).

## 0.2.29 – 2026-12-06

**Neu**
- 🔥 **CP Plus: welche Combi verbaut ist** *(Issue #5)*: Einstellungen → Gas/Heizung → Heizung am LIN-Bus →
  „Heizung am CP Plus“ (Combi, Combi E, Combi D, Combi D E). Ohne Elektro-Heizstab zeigt die Bedienung kein Mix und
  Elektro, bei Diesel „Diesel“ statt „Gas“. Ab Werk „Nicht angegeben“ – alles wie bisher.

- 📐 **Wasserwaage im Browser wie am Panel** *(Beta, Issue #1)*: Draufsicht mit Zentimetern an den Rädern bzw. am
  Stützrad und Libelle – in den Einstellungen unter „Wasserwaage“ und in Live-Ansicht und App beim Antippen der
  Kachel (frischt sich jede Sekunde auf).

- 🍏 **Live-Ansicht auf dem iPhone-Home-Bildschirm** *(Beta)*: Safari → Teilen → „Zum Home-Bildschirm“ legt die
  Live-Ansicht jetzt mit Wohnwagen-Symbol und Namen „S.O.C. Live“ ab und startet ohne Adressleiste (Android-Chrome
  genauso, per Manifest). Die Anmeldung bleibt nach dem Schließen erhalten (bis zum Neustart des Panels). Anleitung
  mit Tailscale für unterwegs: Wiki-Seite „iPhone“.

**Behoben**
- 📊 **Victron-Übersicht und Heizung als ganze Seite in der Live-Ansicht** *(Beta, Issue #10)*: Browser und App zeigten
  dort nur eine Vorschau ohne Werte, die Reiter ließen sich nicht bedienen. Jetzt mit echten Werten wie am Panel:
  Kurzinfo, Übersicht, Füllstände und Meldungen (mit Quittieren); Kasten antippen zeigt alle Werte. Die
  GX-Einstellungen bleiben am Panel. Eine Seite „Heizung“ zeigt die Heizung mit Werten und Bedienung.
- 🔌 **AFERIY P300 (BrightEMS): Ausgangsleistung** *(Beta, Issue #4)*: zeigte immer 0 W, weil die P300 sie nicht in
  Register 20 meldet. Die DC-Ausgangsleistung kommt jetzt aus Register 39/8 (nur wenn 20 leer ist und beide
  zusammenpassen – Fossibot bleibt wie bisher). AC folgt, sobald ein Log mit AC-Verbraucher da ist.
- 🔋 **Liontron-Akku und Bluetooth-Whitelist** *(Beta, Issue #9)*: Mit Whitelist kamen die Werbepakete des Liontron
  (EKOcast) nicht an; das Panel fiel erst nach 2 Minuten auf „alle Geräte hören“ zurück. Ist ein Liontron-Akku
  eingerichtet, hört das Panel jetzt gleich ohne Whitelist.
- 🔥 **Heizung in Weboberfläche, Live-Ansicht und App** *(Issue #5)*: An/Aus sind jetzt zwei Knöpfe, hervorgehoben
  ist der jetzige Zustand – der einzelne Knopf „Heizung an“ sah bei ausgeschalteter Heizung wie eine Anzeige aus.
  Die Temperatur-Knöpfe gehen in den Schritten, die das Bedienteil kann: Truma (CP Plus, iNet, Combi direkt) 1 °C,
  Alde 0,5 °C – bisher „±0,5°“, das Bedienteil rundete auf ganze Grad. Am Panel genauso.
- 📝 **Debug-Log: „Interner RAM knapp“ nicht mehr jede Sekunde** – höchstens einmal pro Minute, bei einem neuen
  Tiefstwert sofort (Issue #9).

**Verbessert**
- 🔄 **Live-Ansicht übernimmt Änderungen selbst** *(Beta)*: Werden am Panel oder im Editor Kacheln, Seiten,
  Hintergründe oder eigene Symbole geändert, holt eine offene Live-Ansicht (Browser und App „S.O.C. Live“) den
  neuen Stand von allein – bisher erst nach dem Neuladen der Seite.
- ⚡ **Weboberfläche startet schneller** *(Beta)*: Das Panel schickt die Seite mit einer Kennung. Browser und App
  laden sie nur nach einem Firmware-Update neu, sonst kommt nur ein kurzes „unverändert“ – spürbar vor allem
  über Tailscale von unterwegs. Die App „S.O.C. Live“ nutzt das ab Version 0.2.29 (neu in `release/soc-live.apk`).
- 📱 **App „S.O.C. Live“ hochkant lesbar** *(Beta, Issue #11)*: Hochkant stehen die Kacheln jetzt in Originalgröße
  untereinander (meist zwei nebeneinander) und lassen sich scrollen, statt dass das ganze Panel winzig verkleinert
  wird; die Seiten-Reiter bleiben oben. Quer bleibt alles wie am Panel. Victron-Übersicht, Heizungsseite sowie
  runde und Raster-Displays werden weiter als Ganzes gezeigt. Die Android-App dreht sich dafür jetzt auch auf
  Panel-Seiten hochkant (bisher fest quer). Neu in `release/soc-live.apk`; iPhone-App ab 0.2.30.
- 🔍 **Debug-Log mit Speicherübersicht**: Panels schreiben einmal gut eine Minute nach dem Start (bzw. nach dem
  Einschalten des Logs) die Speichertabelle der Startschritte und alle Tasks mit Stack-Reserve ins Log – wie `boot`
  und `tasks` an der Konsole, nur ohne Kabel. Hilft bei knappem internem RAM (Issue #9).

## 0.2.28 – 2026-12-06

**Neu**
- 🖼️ **Eigenes Startbild** *(Beta, an keinem Panel getestet)*: Einstellungen → Anzeige → Startbild – beliebiges Bild
  wählen, „Bildschirm ausfüllen“ oder „Ganz zeigen“ mit Hintergrundfarbe; der Browser bringt es auf die
  Bildschirmgröße. Liegt auf der SD-Karte (`panel/splash.jpg`), ohne Karte im Panel, und kommt mit in die Sicherung.
  Kaputte Datei = eingebautes Bild. Nur Panels, nicht die CYD-Zusatzdisplays. Die SD-Karte wird dafür jetzt vor dem
  Startbild eingebunden.
- 💧 **Satellit: kontaktlose Füllstandssensoren XKC-Y25-NPN** *(Beta, an keinem Sensor getestet)*: Neuer Anschluss
  bei den Tanks. Anzahl Sensoren (1–8) wählen, jeder bekommt einen GPIO und einen Prozentwert (Vorschlag gleichmäßig
  verteilt, freie GPIOs werden vorbelegt). Am Panel erscheint ein Tank mit dem Wert des höchsten Sensors mit Wasser.
  Signal „Low bei Wasser“ (Standard) oder vertauscht.
- 🏕️ **Hobby: Heizung, Boiler und Kühlschrank bedienen** *(Beta, an keiner Box getestet)*: Truma über die
  HobbyConnect-Box bzw. das LSG als Heizungskachel (ein/aus, Soll, Boiler Eco/Heiß/Boost); alternativ die Heizung am
  CI-BUS (Alde-artig: Gas, Elektro 1–3 kW, Boiler/Boost). Kühlschrank: Stufe 1–5 über den Regler, Energiequelle
  Auto/Gas/12 V/230 V und Nachtmodus als Schalter. Dimmer `LIGHT_DIMn` stufenlos. Befehle nach lukx/esphome-fendt-caravan
  (nur Protokollwissen).
- ♨️ **Alde hinter dem Truma iNet X** *(Beta, an keiner Alde getestet)*: Das Panel erkennt eine Alde Compact
  3020/3030 am iNet X (Gerät 0x0404) und zeigt die Alde-Bedienung – Soll, Boiler an/Boost, Gas an/aus, Elektro
  1–3 kW, Außentemperatur. Protokollwissen aus darenshaw/truma-inet-x-to-alde-3020.
- ❄️ **Truma-Klimaanlage (Aventa, Saphir) am CP Plus** *(Beta, an keiner Klimaanlage getestet)*: eigene Kachel
  „Klima“ – ein/aus, Modus Lüften/Kühlen/Heizen/Auto, Soll 16–31 °C, Lüfter Niedrig/Mittel/Hoch/Nacht/Auto. Über dieselbe
  LIN-Leitung wie die Heizung, das Boiler-Soll bleibt erhalten. Protokollwissen aus havanti/esphome-truma.
- ⏲️ **CP Plus: Zeitschaltung** *(Beta)*: In der Weboberfläche (Gas/Heizung → CP Plus) die tägliche Zeitschaltung
  einstellen – Start, Stopp, Raum-Soll, Stufe, Boiler.
- ❄️ **Klima-Kachel** (Grundlage für weitere Klimaanlagen): Die Heizungskachel kann jetzt auch Klimaanlagen –
  Schneeflocke, Modi, Lüfterstufen, ohne Boiler; am Panel (Fenster und Heizungsseite), in Weboberfläche/Live-Ansicht und
  über Satelliten.
- 🧊 **Truma Cooler C44 / C69** *(Beta, an keiner Box getestet)*: Kompressor-Kühlboxen von Truma per Bluetooth – Ein/Aus,
  Innentemperatur, Soll −22 … +10 °C je Zone (C69: zwei Zonen). Erscheint als Kühlbox-Kachel. Weil der Bluetooth-Name
  nicht sicher bekannt ist, lässt sich die Box in der Weboberfläche unter Kühlbox → „Andere Bluetooth-Geräte“ von Hand
  zuordnen. Protokollwissen aus havanti/esphome-truma.
- 🔥 **Combi D: Entkoken** *(Beta, an keiner Combi D getestet)*: Knopf im Heizungsfenster und in der Weboberfläche –
  45 Minuten Diesel auf Stufe „Hoch“ bei 30 °C, danach aus (mit Bestätigung, jederzeit abbrechbar; nach einem
  Neustart des Panels wird die Heizung ausgeschaltet).
- ❄️ **Truma Aventa 2. Generation per Bluetooth (iNet X)** *(Beta, an keiner Aventa getestet)*: eigene Klima-Kachel –
  ein/aus, Modus Auto/Kühlen/Heizen/Lüften, Soll 16–30 °C, Lüfter Auto/Niedrig/Mittel/Hoch/Nacht, Innentemperatur. Über
  ein iNet-X-Bedienteil oder die eigene Bluetooth-Schnittstelle der Aventa (gleiche Kopplung wie beim iNet X).
  Protokollwissen aus omc69/Truma-Aventa2-HomeAssistant-Integration (MIT).
- ❄️ **Dometic FreshJet per Bluetooth** *(Beta, an keinem Gerät getestet)*: Dachklimaanlagen FJX/FJZ/1700 („SHE_…“) als
  Klima-Kachel – ein/aus, Kühlen/Heizen/Lüften/Auto, Soll 16–31 °C, Lüfter Niedrig/Mittel/Hoch/Turbo/Auto,
  Innentemperatur. Einrichten in der Weboberfläche (Gas/Heizung), Kopplung über + und − am Gerät. Neue Wiki-Seite
  „Klimaanlage“. Protokollwissen aus prebsit/dometic-fjx7-ha, sjoram/esphome-dometic-ble, icodeforyou/ha-dometic-ddm (MIT).
- 🧊 **Dometic CFX3 / CFX5** *(Beta, an keiner Box getestet)*: Kompressor-Kühlboxen von Dometic per Bluetooth (mit
  Kopplung, Dauerverbindung) als Kühlbox-Kachel – Ein/Aus, Innentemperatur und Soll je Fach, Spannung. Protokollwissen
  aus icodeforyou/ha-dometic-ddm und philippe-a11y/home-assistant-dometic-cfx (MIT).
- 🔥 **Hcalory TB3 / HBU1S („MVP2“)** *(Beta, an keiner Heizung getestet)*: Dieselheizungen mit Dienst BD39 werden jetzt
  verbunden – Ein/Aus, Temperatur-/Stufenbetrieb, Soll, Stufe, Spannung, Temperaturen; PIN ab Werk 0000. Protokollwissen
  aus Justinwb86/hcalory-tb3-ble und Acropolis9064/hcalory-hbu1s-ble-control (MIT).
- 🔥 **Autoterm Air 2D/4D (Planar) per Kabel** *(Beta, an keiner Heizung getestet)*: neue Wahl unter Gas/Heizung →
  Heizung per Kabel (Panel und Satellit) – UART mit 5-V-Pegelwandler, wahlweise ohne Bedienteil oder mit
  durchgeschleiftem Original-Bedienteil. Ein/Aus, Temperatur-/Leistungsbetrieb, Lüften, Leistungsstufe, Spannung.
  Wiki-Seite mit Verkabelung. Protokollwissen aus timokovanen/esphome-autoterm (Apache-2.0).
- 🚐 **Nordelettronica NE185/NE355 per RS485** *(Beta, an keinem Fahrzeug getestet)*: neuer RS485-Modus für den
  Elektroblock italienischer Reisemobile (Bedienteil NE187/NE334/NE274) – Frisch- und Grauwasser, Aufbau- und
  Starterbatterie, Landstrom, Licht innen/außen und Wasserpumpe als Werte unter „RS485“. Ab Werk nur mithören; mit
  „Schalten erlauben“ auch Licht/Pumpe schalten. Wiki-Seite mit Verkabelung. Protokollwissen aus
  Ehuntabi/nordelettronica-ne185-rs485 (CC0), class142/ne-rs485 und Smando87/ne274.
- 🔥 **Webasto am W-Bus** *(Beta, an keiner Heizung getestet)*: Thermo Top, Air Top u. a. mit LIN-Transceiver unter
  Gas/Heizung → Heizung per Kabel (Panel und Satellit) – Standheizen oder Lüften für eine einstellbare Laufzeit,
  Aus, Zustand, Temperatur, Spannung, Heizleistung, Fehlerspeicher. Wiki-Seite mit Verkabelung. Protokollwissen aus
  libwbus (BSD) und Moki38/webasto-wbus (MIT).
- 🧊 **Engel-Kühlboxen MT35/MT45** *(Beta, an keiner Box getestet)*: per Bluetooth (Dienst 0x1000) – Ist- und
  Soll-Temperatur, Kompressor, Spannung; Soll −20 … +10 °C einstellbar. Protokollwissen aus
  IamSierraCharlie/ha-engel-fridge (MIT).
- 💧 **CARAWATER-Wasserpumpe ISP 10/15/20** *(Beta, an keiner Pumpe getestet)*: per Bluetooth unter Fahrzeug – Pumpe
  ein/aus, Druckstufe 1–3, Wasserdruck, Durchfluss, Wasser heute, Spannung, Strom, Temperatur als Werte „CARAWATER“
  in der Geräteliste. Protokollwissen aus toms2k84/Blackforest-Vanlife-SmartCamper (MIT).
- **Weitere Wertequellen** (intern, `pt_ext.h`): eigenständige Module erscheinen ohne Einzelanpassung wie die
  Anschlüsse eines Satelliten in der Geräteliste (Werte, Schalter).
- 📡 **IR-Satellit** *(Beta, an keinem Gerät getestet)*: ein Satellit mit IR-LEDs (über Transistor, in alle Richtungen)
  ersetzt Infrarot-Fernbedienungen im ganzen Wohnwagen – neue Karte „IR-Sender“ in der Weboberfläche des Satelliten,
  Geräte erscheinen am Panel als Kachel „Klima“. Wiki-Seite mit Bauteilen und Schaltplan. Nur ESP32-C3, -S3 und -C6 –
  beim klassischen ESP32 reicht der schnelle Speicher (IRAM) nicht.
- 🌀 **MaxxFan Deluxe per IR** *(Beta)*: Ein/Aus, Abluft/Zuluft/Umluft (Deckel zu)/Auto mit Soll-Temperatur, Tempo
  10–100 %. Protokollwissen aus brown-studios/esphome-maxxfan-protocol und mcgyver78/dbus-maxxfan (beide MIT).
- 🎓 **IR-Tasten anlernen** *(Beta)*: mit einem IR-Empfänger (TSOP38238/VS1838B) am Satelliten bis zu 6 Tasten einer
  beliebigen Fernbedienung aufnehmen – z. B. **Truma Saphir** ohne CP Plus, dessen Code nicht entschlüsselt ist. Am
  Panel als Schalter (mit An- und Aus-Code) oder Taster; Codes kompakt im Satelliten gespeichert, Empfangspuffer nur
  während des Anlernens.
- 🚐 **Lippert OneControl** *(Beta, an keinem Gateway getestet)*: über das WLAN-Gateway (TCP 192.168.1.1:6969) unter
  Fahrzeug – Lichter, Wasserpumpe, Boiler und Tankheizung schalten, Frisch-/Grau-/Schwarzwasser und Gastank in %, als
  Werte „OneControl“ in der Geräteliste. Markise, Stützen, Slide-out und Generator werden bewusst nicht geschaltet.
  Protokollwissen aus manos/HomeAssistant-Lippert-OneControl-Integration (MIT).
- 🚐 **RV-C (Wohnmobil-CAN)** *(Beta, an keinem Fahrzeug getestet)*: am CAN-Bus (250 kbit/s) Batterien (Spannung,
  Strom, Ladestand, Temperatur), Tanks, Raumtemperaturen und Dimmer-Lichter als Werte „RV-C“; Lichter schalten und
  dimmen nur, wenn ausdrücklich erlaubt. Eigene Umsetzung nach der öffentlichen RV-C-Spezifikation.
- **Weitere Wertequellen** können jetzt auch dimmen (intern, `pt_ext.h`).
- 💧 **Garnet SeeLevel II 709-BT/BTP3/BTP7** *(Beta, an keinem Gerät getestet)*: Tanks, Temperaturen und Batterie
  per Bluetooth mithören (keine Verbindung) unter Fahrzeug, als Werte „SeeLevel“. Protokollwissen aus
  TechBlueprints/victron-seelevel-python (Apache-2.0).
- 🧊 **Thetford-Kühlschrank am CI-Bus** *(Beta, an keinem Kühlschrank getestet, nur lesen)*: N3000/N4000/T2000 über
  die Kabel-Schnittstelle (LIN 19200) – Energiequelle, Störung, Kühlstufe, D+, Netz- und Bordspannung als Werte
  „Thetford“; hört mit, wenn schon ein Bordpanel abfragt. Nur Protokollwissen aus skrebber/thetford (GPL), eigener Code.
- 📡 **Weitere Bluetooth-Geräte** *(Beta, an keinem Gerät getestet)* unter Sensoren: **Govee**- und
  **Inkbird**-Thermometer, **Xiaomi** mit Original-Firmware (Bindkey), **BM2**-Batteriewächter, **Junctek KG-F/KH-F**
  (Spannung, Strom, Leistung, Restkapazität), **LevelMate Pro** (Neigung) und **Xantrex Freedom X/XC**
  (Wechselrichter-Lader, Werte und ein/aus) – suchen, antippen, Werte unter „BT-Geräte“. Protokollwissen aus govee-ble, inkbird-ble, xiaomi-ble, bmx-ble, ha-junctek-ble, home-assistant-levelmate
  (MIT/Apache).
- ☀️ **Solar-Laderegler und Wechselrichter am RS485** *(Beta, an keinem Gerät getestet)*: neuer Modus
  „Solar/Wechselrichter“ für **EPEVER Tracer** (PV, Batterie, Last, Ladestand, Ertrag, Last-Ausgang schalten),
  **EPEVER iPower** (Ausgang, Batterie, ein/aus) und **SRNE/SunGoldPower/PowMr** (Ladestand, PV, Netz, Ausgang, Zustand).
- 🛰️ **Starlink lokal** *(Beta, an keiner Schüssel getestet)*: unter Fahrzeug – Download, Upload, Latenz,
  Paketverlust, Hindernisse, Ausrichtung, Laufzeit, GPS, Online/Ausfallgrund und Warnungen als Werte „Starlink“;
  Verstauen/Ausfahren nur, wenn erlaubt. Direkt per gRPC (HTTP/2) an 192.168.100.1, ohne Cloud. Feldnummern aus
  ewilken/starlink-rs (MIT/Apache).
- 📖 **Wiki: Geräte ohne Unterstützung** – Carbest VanVent, Renogy ONE, Mastervolt MasterBus, EcoFlow Wave 2/3, Schaudt
  EBL und Redarc mit Grund (nur Cloud, kein Datenbus, Protokoll unbekannt) und dem, was stattdessen geht.
- 🔥 **Weitere Heizungsquellen** (intern): neue gemeinsame Anbindung `heat_ext.h` – zusätzliche Heizungen bekommen
  dieselbe Heizungskachel, Vollbildseite, Weboberfläche und Satelliten-Weiterleitung.

**Behoben**
- ♨️ **Alde an einem Satelliten:** Die Knöpfe „Gas“ und „Elektro“ im Heizungsfenster am Panel gingen immer an eine
  Alde am Panel selbst statt an die Heizung am Satelliten (beim Durchsehen gefunden, nicht beobachtet).
- 🔥 **Panel-Einstellungen → Heizung:** Heizungen an Satelliten standen dort fälschlich als „Truma iNet X (Bluetooth)“
  (beim Durchsehen des Codes gefunden, nicht beobachtet); sie stehen jetzt nur noch bei den Satelliten.
- 💧 **Satellit:** Die Belegung (Tanks, Fühler, Schalter, Eingänge …) wird jetzt als Blob gespeichert. Als Text durfte
  sie höchstens 4000 Byte lang sein – mit 16 Relais und langen Namen konnte das Speichern still scheitern (berechnet,
  nicht beobachtet). Alte
  Einstellungen werden übernommen; nach einem Zurückflashen auf eine ältere Version ist die Belegung neu einzurichten.

**Verbessert**
- 🔌 **16-fach-Relaisplatine schlank**: nur noch Relais, Eingänge, Temperatur- und Tankfühler und die Weiteren
  Sensoren – ohne Bluetooth-Sensoren, Hymer, Akkus, LIN-Heizung und IR (passt so auch sicher in den Speicher).
- 🔥 **CP Plus C3** *(Beta)*: Die Anmeldung als iNet Box klappt jetzt auch bei schlafendem Bedienteil („ja, ich habe
  etwas“ bis zum Abholen, 20 s bis zum nächsten Versuch, Puffer immer 40 Byte, Kennungen wie die Original-Box). Die Uhr
  wird am C3 nicht gestellt (nimmt sie nicht an). Nach havanti/esphome-truma.
- 🔥 **Combi 6 H5.00.00:** Der einmalige Fehlwert 31,1 °C / 50 °C nach dem Aufwachen des Busses wird ausgeblendet,
  0,0 °C bei Raum und Wasser gilt als „noch keine Daten“.
- 🔋 **Liontron** *(Beta, an keinem Akku getestet)* (#9): Das Panel wertet jetzt auch Lade- und Entladefreigabe, die
  Schutzmeldungen (Zelle/Akku zu hoch oder zu tief, zu warm, zu kalt, Überstrom, Sperre – als Alarmcode) und das
  Skalierungsbit großer Akkus aus (Strom und Kapazität dann in 0,1 statt 0,01). Firmware-Stand, PIN-Status und
  Schutzmeldungen stehen im Protokoll. Herausgefunden aus der Liontron-Android-App (nur Protokollwissen).
- 🔋 **Liontron:** Kommen keine Werte, fragt das Panel jetzt auch, ob die Liontron-App getrennt ist. Die Angabe „die
  Liontron-App darf offen bleiben“ bei 0.2.27 war zu pauschal: Die Android-App 1.6 stört beim Anschauen nicht, setzt man darin aber die
  PIN oder entsperrt den Akku, verbindet sie sich, und solange sie offen ist, sendet der Akku nichts.

## 0.2.27 – 2026-12-05

**Neu**
- 🔋 **Liontron-Akkus mit EKOcast** *(Beta, an keinem Akku getestet)* (#9): Die Suche unter **Akkus** findet sie wie
  die anderen Akkus. Das Panel liest die Werte nur mit, die der Akku per Bluetooth aussendet – keine Verbindung, kein
  Passwort. Die Liontron-App vorher trennen: Solange sie verbunden ist, sendet der Akku nichts. Angezeigt werden Ladezustand, Spannung, Strom, Leistung, Restzeit,
  Kapazität, Zyklen und Zellspannungen. Die Temperatur fehlt bewusst: Der Akku sendet laut Liontron im Funk einen
  festen Wert, keinen Messwert. Nach dem von Liontron veröffentlichten EKOcast-Protokoll
  (`docs/protokolle/liontron_ekocast.md`). Ältere Liontron-Akkus mit JBD-BMS laufen wie bisher als „JBD“.
- 🔋 **Akku am CAN-Bus** *(Beta, an keinem Akku getestet)*: Akkus, die mit dem Wechselrichter per
  CAN sprechen (Protokoll Pylontech/SMA/Victron, 500 kbit/s – das können viele LiFePO4-Akkus mit CAN-Anschluss),
  erscheinen bei der Suche unter **Akkus** als „Akku am CAN-Bus“. Die Suche schaltet CAN dafür ein (500 kbit/s, nur
  mithören). Angezeigt werden Ladezustand, Gesundheit, Spannung, Strom, Leistung, Temperatur, Lade- und
  Entladegrenze, Freigaben und Alarme. Das Panel sendet nichts auf den Bus – deshalb muss ein anderes Gerät die
  Nachrichten bestätigen (Wechselrichter, Cerbo GX). Hängen nur Akku und Panel am Bus, gibt es dafür unter
  **RS485 / CAN** den Schalter **„Panel antwortet wie ein Wechselrichter“** (ab Werk aus, mit Rückfrage): Das Panel
  bestätigt dann die Nachrichten und sendet jede Sekunde das Lebenszeichen eines Wechselrichters (0x305) – viele Akkus
  senden erst damit.
  `docs/protokolle/can_akku_pylontech.md`.
- 🔋 **Akku am RS485-Kabel** *(Beta, an keinem Akku getestet)*: Neuer Modus **„Akku (BMS)“** für einen
  RS485-Anschluss. Ein Akku mit **JBD-, Daly- oder JK-BMS** hängt mit seiner RS485- bzw. UART-Buchse am Panel; das
  Panel erkennt das Protokoll selbst (JBD und Daly 9600 Baud, JK 115200 Baud) und fragt alle 5 s ab. Bei der Suche
  unter **Akkus** erscheint er als „Akku an RS485“. Angezeigt werden Ladezustand, Spannung, Strom, Leistung,
  Temperatur, Zyklen, Kapazität, Restzeit, Zellspannungen, Lade-/Entlade-Freigabe und Alarme. Je Anschluss ein Akku,
  beide Anschlüsse dürfen gleichzeitig im Akku-Modus laufen. Es wird nur gelesen. `docs/protokolle/rs485_akku.md`.
- 🔌 **CAN-Bus auf allen Panels** *(Beta, ungetestet)*: In der Weboberfläche heißt der Reiter jetzt
  **„RS485 / CAN“**, mit Schalter, Bitrate, TX/RX-Pin, Stand und Empfangszähler. Vorbelegt sind die eingebauten
  Anschlüsse: Waveshare 4.3B TX 15 / RX 16, Waveshare 7" und 7B TX 20 / RX 19. Beim 7"/7B teilt sich CAN die Pins mit
  der Buchse „USB“ – solange CAN läuft, geht sie nicht (Flashen und Log weiter über die Buchse „UART“); deshalb ab Werk aus, Einschalten nur mit Rückfrage, und die Akku-Suche
  schaltet ihn dort nicht selbst ein. Andere Boards: Pins eines eigenen CAN-Transceivers (z. B. SN65HVD230) eintragen.
  Das gilt auch für die P4-Panels, das Freenove 2,8" und das runde CrowPanel (ohne eingebauten Anschluss, Pins frei
  wählbar).
- 🛰️ **Satelliten können jetzt alle Geräte wie das Panel** *(Beta, ungetestet)*: Ein Satellit nimmt dem Panel Arbeit
  ab – was an ihm hängt, erscheint am Panel **wie ein eigenes Gerät** (gleiche Kacheln, alle Werte) und lässt sich dort
  **bedienen**.
  - **Akkus, Power Stations und mehr per Bluetooth:** Akkus mit eigenem BMS, Renogy-Laderegler/-Lader/-Wechselrichter,
    Power Stations (AC-/DC-Ausgang schalten), China-Dieselheizung (Ein/Aus, Stufe, Soll), Kompressor-Kühlbox
    (Ein/Aus, Soll), Ruuvi, SwitchBot, BTHome und Simarine. Einrichten in der Weboberfläche des Satelliten (Karte
    „Akkus, Power Stations, Heizung, Kühlbox und Sensoren“, Haken unter „Bluetooth-Geräte auswerten“, ab Werk aus). Nur
    Satelliten mit ESP32-C3, -C6 und -S3 – beim klassischen ESP32 (WROOM, 16-Relais-Platine, CYD) reicht der interne
    schnelle Speicher (IRAM) dafür nicht.
  - **Heizung am LIN-Bus:** Truma CP Plus, Truma Combi direkt und Alde Compact am Satelliten (Karte „Heizung am
    LIN-Bus“, ab Werk aus). Am Panel erscheint sie als Heizungskachel mit Bedienseite – wie eine Heizung am Panel. 
  - **Protokoll:** neue Typen `bms` und `heat`, dazu **ein** Gerätebefehl für alle Module (`{"dev":…,"id":…,"op":…}`)
    auf allen Wegen – MQTT, UDP (verschlüsselt, Einmal-Nonce) und RS485 (mit Quittung). Neue Geräte-Module brauchen
    künftig nur einen neuen Typ, kein neues Paketformat. RS485-Zeilen dürfen jetzt 1200 statt 700 Zeichen lang sein.
  - Am Panel stehen solche Geräte in den Einstellungen unter „An Satelliten“ bzw. mit dem Namen des Satelliten;
    Einrichten, PIN und Entfernen gehen in der Weboberfläche des Satelliten.
  - Panel und Satellit brauchen beide 0.2.27.
- ⚠️ **Truma-Fehler im Klartext** *(Beta, an keinem Panel getestet)*: Meldet die Truma-Heizung eine Störung oder
  Warnung mit Nummer (CP Plus, Combi direkt, iNet X – auch am Satelliten), zeigt das Heizungsfenster und die
  Heizungsseite **„Was bedeutet das?“**: Bedeutung, was man selbst tun kann und Hinweise für die Werkstatt. Die Texte
  liegen als Datei auf der **SD-Karte** (`panel/truma-fehler-de.txt`), nicht in der Firmware. Ohne Datei legt das
  Panel eine kleine Beispieldatei mit zwei Nummern an; eine vorhandene Datei bleibt unangetastet. Die vollständige
  Datei (8 Sprachen) erzeugt **`tools/truma_fehlertexte.py`** aus den Daten der Truma Diagnostic Suite auf dem eigenen
  Rechner – die Texte sind © Truma und deshalb nicht im Projekt. Gesucht wird über einen Index auf der Karte
  (Binärsuche, nur die eine Zeile wird gelesen) – kein Arbeitsspeicher dauerhaft belegt. Wiki: „Truma-Fehlertexte“.
  **Fertige freie Dateien** (Deutsch und Englisch, rund 70 Codes, eigene Kurzbeschreibungen) liegen zum Herunterladen
  in `TrumaSD_Files/` (`truma-fehler-de.txt`, `truma-fehler-en.txt`) – einfach nach `panel/` auf die SD-Karte kopieren.

**Verbessert**
- 📱 **Heizung in der Live-Ansicht und der App bedienen** *(Beta, nicht am Gerät getestet)* (#5): Heizung antippen
  öffnet jetzt dieselben Werte und Knöpfe wie im Editor – Ein/Aus, Solltemperatur bzw. Lüftungsstufe, Stufe, Boiler
  und Energie; das Fenster frischt sich selbst auf. Vorher zeigte es nur die Werte. Die App „S.O.C. Live“ zeigt die
  Live-Ansicht des Panels und kann das damit ohne eigenes Update.
- 🔥 **Heizungsseite aufgeräumt** *(nicht am Gerät getestet)*: Bei „Raum“ und „Boiler“ sitzt der Ein/Aus-Knopf jetzt
  quadratisch neben der Temperatur, darunter die Solltemperatur (‹ 21,0 °C ›) und darunter die Stufen (Eco, High,
  Boost bzw. Eco 40°, Heiß 60°, Boost). Vorher liefen die Bedienelemente auf schmaleren Bildschirmen (P4)
  übereinander. Der Boiler-Knopf schaltet aus bzw. auf Eco.
- 💾 **Alle S3-Panels mit 2 × 6 MB** *(Beta, nicht am Gerät getestet)*: Waveshare 7B, 4.3B, 7" 800 × 480, CrowPanel
  Advance 7" (S3) und das runde CrowPanel 1,46" bekommen dieselbe Speicheraufteilung wie P4 und Freenove (2 × 6 MB
  Programm statt 2 × 4 MB, Dateisystem 3,9 statt 7,9 MB) – das runde Panel war mit 97–99 % fast voll. Umstieg einmal
  mit **„Nur Firmware“** im Online-Flasher: Die Einstellungen bleiben, und **Kachel-Anordnung, Regeln und Bilder ziehen
  beim ersten Start von selbst ins neue Dateisystem um** (`src/fs_migrate.cpp` liest das alte Dateisystem an seiner
  alten Stelle). Updates über die App gehen mit der alten Aufteilung weiter, solange die Firmware hineinpasst; sonst
  sagt das Panel, dass einmal der Online-Flasher nötig ist.
- 💾 **Satelliten mit dem ganzen Speicher** *(nicht am Gerät getestet)*: Satellit ESP32 (WROOM), C3, C3 mit OLED, C6,
  S3 und der CYD-Satellit bekommen einen einzigen großen Programmbereich (4032 KB statt 1,9 MB bzw. 2,9 MB + Updater) –
  Platz für mehr Funktionen. **Updates gehen dafür nur noch per USB** im Online-Flasher („Nur Firmware“, die
  Einstellungen bleiben); die Weboberfläche des Satelliten sagt das. Der Umstieg ist ebenfalls einmal „Nur Firmware“.
  Ausnahmen: Die **16-Relais-Platine** (kein USB-Anschluss) bekommt den großen Bereich mit Updater, Updates gehen dort
  weiter über die Weboberfläche; SmartShunt, Zusatzdisplays und Victron-Display bleiben wie sie sind.
- 🔍 **Diagnose für BrightEMS-Power-Stations (AFERIY u. a.)** (#4): Bei eingeschaltetem Debug-Log schreibt das Panel
  jede Abfrage ins Log (Ladezustand-Register, Leistung rein/raus, Schalterbits, Restzeit, Signalstärke, Dauer der
  Verbindung), dazu alle Register beim ersten Mal, danach alle 10 Minuten und wenn sich ein Schalter ändert. Ohne
  Antwort steht im Log, was gesendet und was empfangen wurde. Im Debug-Log erscheinen außerdem alle kurzen
  Bluetooth-Verbindungen der Akkus und Power Stations, nicht nur die erste und die fehlgeschlagenen.
- 📖 **Wiki statt langer README:** Die README zeigt jetzt oben den Online-Flasher und nur noch das Wichtigste, alles
  andere steht im Wiki. Neu im Wiki: **Board-Infos** mit einer Seite je Board (Pinbelegung, Buchsen, freie Pins für
  LIN, RS485, CAN und Zigbee) und das **Handbuch auf Englisch**.

**Behoben**
- 📶 **Bluetooth „kein Empfang“ (P4)** *(Beta, nicht am Gerät getestet)* (#7): Seit das Panel im Ruhebetrieb nur noch
  die eingerichteten Geräte hört (Whitelist im Bluetooth-Controller), kam laut Debug-Log bei einem P4 gar kein Paket
  mehr an (0 Pakete/min). Kommt mit Whitelist 2 Minuten lang nichts an, schaltet das Panel sie jetzt bis zum Neustart
  ab und hört wieder alle Geräte; das Debug-Log meldet das.

## 0.2.26 – 2026-12-05

**Neu**
- 💬 **Discord-Server** für Hilfe (Deutsch und Englisch), Austausch und Beta-Tests:
  [discord.gg/wvPvU5Mc6G](https://discord.gg/wvPvU5Mc6G) – Link auch oben in der README.
- 🔥 Truma Combi direkt: **Combi ab 2018** (Gas und Diesel) *(Beta)* – das Panel erkennt beim Start per Produkt-ID,
  welche Combi dran ist, und spricht die neuere mit ihren eigenen Rahmen an (Befehl, Temperaturen, Spannung, Zustände,
  Fehlernummer wie „Störung, Code 504“ bzw. „Warnung, Code …“). Erkennung und Lesen an einer Combi-Gas-Steuerplatine
  von 2018 geprüft; Heizen/Boiler/Lüften an einer kompletten Heizung **noch ungetestet**. Ältere Combis wie bisher.
- 📟 **CYD mit USB-C („CYD2USB“, ESP32-2432S028 mit Micro-USB + USB-C)** für Satellit, Zusatzdisplay und
  Victron-Display: Das Display wird beim Start erkannt. Der neuere CYD hat statt des ILI9341 einen ST7789-kompatiblen
  Chip (Panel TPM408-2.8) – mit dem alten Treiber war das Bild farblos, gespiegelt und gedreht. Jetzt stimmen Lage,
  Farben und Touch. Die Erkennung steht im Debug-Log („Display: Kennung …“). Am CYD2USB geprüft; leichte waagerechte
  Schlieren bleiben (Eigenschaft des Panels, per Einstellung nicht zu beheben). Alte CYDs wie bisher.
  Für die Fehlersuche lassen sich Display-Werte über die serielle Schnittstelle live ändern (`lcd test`, `lcd ui`,
  `lcd hell`, `lcd spi`, `lcd inv`, `lcd rot`, `lcd <Befehl> <Daten>` in hex; nichts wird gespeichert).
- 🇬🇧 **Waveshare 4.3B auf Englisch** (Victron-Beta #13): volle Firmware `waveshare-43b-en` mit der
  **Speicheraufteilung des P4** (2 × 6 MB Programm statt 2 × 4 MB – die 4-MB-Bereiche waren zu über 90 % voll).
  Einstellungen bleiben beim Umstieg erhalten, die **Kachel-Anordnung vorher sichern** (das Dateisystem liegt neu und
  ist danach leer). *(Beta, am Gerät noch ungetestet)*
- 🇬🇧 **CrowPanel Advanced P4 auf Englisch** (7"/9"/10,1" und 5"): im Online-Flasher als Sprache „English“ neben
  Deutsch, Spanisch und Französisch (Victron-Beta #17).

**Verbessert**
- **Satelliten ESP32-C3, C3-OLED, C6 und SmartShunt-C3:** neue Speicheraufteilung wie beim CYD – 2944 KB für die
  Firmware plus kleiner Updater statt zwei Firmware-Plätzen mit je 1,9 MB. Die Firmware war seit 0.2.24 zu groß für
  den alten Platz und startete aus dem Flasher nicht. **Einmal im Online-Flasher aufspielen** („Nur Firmware“ behält
  die Einstellungen), danach gehen Updates wieder über die Weboberfläche. Ein Update von 0.2.24 über die Weboberfläche
  lehnt der Satellit ab (passt nicht) und läuft unverändert weiter. Beim **C6** ist der Updater größer: dort
  2880 KB Firmware + 1088 KB Updater. *(Beta – Updater auf C3/C6 noch ungetestet)*
- **Englische Übersetzung vollständig** (vorher fehlten rund 840 Texte, u. a. in den Einstellungen am Panel, bei
  Akkus, Power Stations, Sensoren, Satelliten, Zigbee und Hymer – sie erschienen auf Deutsch).
- Debug-Log: Die Zustandszeile (jede Minute) zeigt jetzt auch Bluetooth – ob das Panel lauscht (mit/ohne Whitelist),
  wie viele Pakete je Minute ankommen (davon Victron) und mit wie vielen Geräten es verbunden ist. Zur Fehlersuche bei
  „kein Empfang“ (#7).
- Debug-Log: Das „Protokoll (für die Fehlersuche)“ von Akkus, Power Stations und Dieselheizung steht jetzt
  vollständig im Debug-Log (bisher nur die Zeilen, die mit „Dieselheizung“ beginnen), ebenso die Meldungen der iNet Box
  und die Erkennung der Combi.

**Behoben**
- Dieselheizung Booyood/Nordkapp (V2.1) *(Beta)*: zeigte dauerhaft **Fehler E1** und ließ sich deshalb **nicht
  einschalten** (#4). Die Heizung meldet im Status immer die Fehlertabelle mit, ohne Fehlercode – das wurde als Fehler
  gelesen. Jetzt zählt nur ein echter Fehlercode; ist wirklich ein Fehler aktiv, steht „Einschalten gesperrt“ im
  Protokoll. Meldet die Heizung keine Spannung, steht dort „–“ statt 0,0 V.
- Truma Combi direkt: fälschliche **„Störung auf dem LIN-Bus“** (#5) – das erste Byte nach dem Break kam besonders
  am P4 verfälscht zurück. Das Panel wartet jetzt nach dem Break kurz und sucht seinen Rahmen im ganzen Echo des
  Transceivers. An einer Combi im Modus „Combi direkt“ geprüft.
- Truma iNet Box per Bluetooth: Die **Meldung der Box war abgeschnitten** („Warnung Leider gibt es die Warn“, #5) und
  Umlaute fielen weg. Jetzt kommt der ganze Satz mit Umlauten; auf der Heizungsseite bricht er um. Jede neue Meldung
  steht auch im Protokoll. *(An einer Box noch nicht geprüft.)*
- Freenove 2,8" (Panel und Satellit): **Touch war um 180° verdreht** – ein Tippen links oben landete rechts unten
  (Victron-Beta #15). *(Am Gerät noch nicht geprüft.)*
- Kacheln auf kleinen Displays: Ein langer Name wie „Wechselrichter“ brach in eine zweite Zeile um und lag dann über
  Symbol und Wert; die Unterzeile endete schon am Wortende („Externe…“). Name und Unterzeile werden jetzt Zeichen für
  Zeichen auf eine Zeile gekürzt („Wechselri…“, „Externe Steue…“) (#15).
- Shelly per Bluetooth *(Beta)*: Manche Shellys (z. B. Plus RGBW PM) antworteten nicht. Das Panel schreibt die Anfrage
  jetzt nur noch einmal (mit Bestätigung, wenn der Shelly das anbietet), wartet auf die Antwortlänge auch per
  Benachrichtigung und bis zu 8 s. Bleibt die Antwort aus, steht im Debug-Log, woran es lag (Methode, MTU, Größe,
  Verbindung) (#15). *(Am Gerät noch nicht geprüft.)*

## 0.2.25 – 2026-12-04

**Neu**
- 📱 **Nachrichten aufs Handy über ntfy** (am CrowPanel P4 getestet) – kostenlose App „ntfy“ (Android/iPhone, ohne Konto) installieren,
  Kanal abonnieren, denselben Kanal in der Weboberfläche eintragen (Einstellungen → Netzwerk). Was gemeldet wird,
  legen die **Regeln** fest: neue Aktion „Nachricht aufs Handy“ (normal / wichtig / dringend / leise), Vorlage
  „Akku unter 20 %“. Eigener ntfy-Server und Zugangsschlüssel möglich, Wiederholsperre, Nachtruhe (still zustellen,
  dringende weiter mit Ton), Testnachricht. Das Panel braucht dafür Internet; die verschlüsselte Verbindung besteht
  nur während des Sendens. Build-Schalter `WITH_NOTIFY` (P4, rundes Panel, Freenove), zur Laufzeit ab Werk aus.
- 🚽 **Thetford iNDUS per Bluetooth** *(Beta, ungetestet)* – Sanitärsystem mit Grau-/Schwarzwassertank: Füllstände
  (auch Frischwasser mit Wandler-Modul), Meldung im Klartext (Tank voll, Kartusche leer, Frost …), Kartuschen,
  Versorgungsspannung, Tage bis zum Entleeren. Nur lesen; das Panel verbindet sich jede Minute kurz, die
  Thetford-App kann dazwischen verbinden. Einrichten: beide Spültasten 5 s halten (blaue LED blinkt), dann unter
  Sensoren suchen. Protokoll aus der Thetford-App rekonstruiert (docs/protokolle/thetford_indus_ble.md).

**Verbessert**
- Regeln: In „Meldung auf dem Panel“ und „Nachricht aufs Handy“ wird `{Name einer Kachel}` durch ihren aktuellen
  Wert ersetzt, z. B. „Akku {Bordbatterie}“.
- Dieselheizung Booyood/Nordkapp (V2.1) *(Beta)*: Für die Fehlersuche schreibt das Panel die Statusantwort ins
  Protokoll, wenn sich An/Aus oder der Fehler ändert, und die Antwort der Heizung auf Ein/Aus/Ändern. Alle Meldungen
  der Dieselheizung stehen jetzt auch im Debug-Log (vorher nur im Bluetooth-Protokoll der Weboberfläche).
- Bau-Runde prüft die echte Größe jeder Firmware gegen ihren Speicherbereich.
- P4-Panels: Bluetooth hört jetzt immer voll mit (15 %). Bisher wurde es gedrosselt, sobald die Weboberfläche, die
  App oder Home Assistant das Panel abfragte – bei dauerhaft offener App zeigten Victron/Simarine dann oft
  „kein Empfang“ (#7).
- Truma Combi direkt *(Beta)*: Auswahl **Combi / Combi E / Combi D / Combi D E**. Ohne „E“ (kein Elektro-Heizstab)
  gibt es keine Energieauswahl mehr und das Panel sendet nie „Elektro“; bei der Combi D steht „Diesel“ statt „Gas“.
  Bisherige Einstellungen gelten als „ohne E“.
- Truma Combi direkt *(Beta, ungetestet)*: neuer Modus **Lüften** neben Eco/Hoch – nur Umluft, Raumheizung aus,
  Stufe 1–10 mit den Pfeilen (Bedienfenster, Heizungsseite, Editor).
- Truma iNet Box: **Lüften wird nicht unterstützt** – die Box bekommt „Vent“ vom CP Plus nicht gemeldet und nimmt es
  nicht an (an einer echten Box mit allen Stufen geprüft); steht jetzt in Anleitung und Wiki. Neuer serieller
  Diagnosebefehl `inetbox` (alle Werte der Box roh).
- Truma **CP Plus am LIN-Bus** und **iNet Box per Bluetooth**: an echter Hardware bestätigt (Anmeldung/Kopplung und
  Bedienung, Issue #5) – Anleitung angepasst, dazu der Hinweis: am LIN-Bus nur eine „iNet Box“ (Panel **oder** echte Box).

**Behoben**
- Online-Flasher: **„Nur Firmware (Update)“ hat alle Einstellungen gelöscht** (der Flasher-Baustein löscht ohne
  Nachfrage immer den ganzen Speicher; die Einstellung war bei uns verdreht). Jetzt fragt er „Erase device?“ –
  ohne Häkchen bleiben die Einstellungen. „Komplett“ löscht wie gedacht immer. (Seit 2026-12-03 online.)
- CrowPanel P4 *(Beta-Korrektur, in Erprobung)*: Bild wurde zwischendurch **blau, danach Neustart**. Der Bildschirm
  bekam sein Bild nicht schnell genug aus dem PSRAM („underrun“), wenn gleichzeitig viel auf den Speicherbus zugriff.
  Der Bildnachschub hat jetzt auf dem Speicherbus Vorrang (AXI-QoS).
- Freenove 2,8" *(Beta)*: 0.2.24 startete nicht – die Firmware war größer als ihr 4-MB-Speicherbereich. Das Freenove
  hat jetzt die Aufteilung des P4 (2 × 6 MB); „Nur Firmware“ im Online-Flasher schreibt die neue Aufteilung mit,
  Einstellungen bleiben, Kachel-Anordnung und Regeln vorher sichern.
- Freenove 2,8" *(Beta)*: Der **Web-Editor zeigte ein rundes Display** – jetzt 320 × 240 eckig mit 2 × 2 Kacheln
  je Bildschirm wie am Gerät (Antippen wählt die Kachel, ‹ › blättert). Am Gerät lagen auf der Info-Seite Überschrift,
  WLAN-Name und Passwort übereinander (jetzt untereinander), das Startbild war zu klein und „WLAN verbinden“ stieß
  an die Prozentanzeige, Kacheln ohne Füllung (z. B. Temperatur) waren vom Hintergrund nicht zu unterscheiden.
  (Rückmeldung aus Victron Edition Issue #15.)
- Truma Combi direkt *(Beta)*: meldete „Am LIN-Bus sendet schon ein Bedienteil“, obwohl keins angeschlossen war.
  Als fremder Master zählen jetzt nur echte LIN-Köpfe (Sync 0x55 + gültige Kennung), keine einzelnen Störbytes
  oder Weckimpulse der Combi mehr. Was beim Lauschen ankommt, steht im seriellen Log. Ursache war ein offener
  RX-Eingang (nichts angeschlossen): Er hat jetzt einen Pull-up (auch beim CP Plus) und bleibt ruhig.

## 0.2.24 – 2026-12-02

**Neu**
- 🔥 **Klassische Truma iNet Box per Bluetooth** *(Beta, ungetestet)* – für Anlagen mit CP Plus und iNet Box, ganz
  ohne Kabel: Das Panel gibt sich wie die Truma-App aus, die Box verbindet sich zum Panel (koppeln mit der
  Bluetooth-Taste an der Box). Solltemperatur, Gebläse Eco/High, Warmwasser (Aus/40 °C/60 °C/Boost), Raum- und
  Wassertemperatur, Spannung, Warnungen/Störungen. Schalter `inetbox` unter `[truma]`, zur Laufzeit ab Werk aus
  (Einstellungen → Gas und Heizung). Protokollwissen aus
  [truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge) (MIT), eigene Umsetzung.
- ⚡ **BrightEMS-Power-Stations** *(Beta, ungetestet)* – alles, was mit der App BrightEMS läuft: Fossibot F2400/F3600
  (Pro), AFERIY P210/P310 (wohl auch P300), Sydpower N052/N066, ABOK. Ladestand, Leistung rein/raus, Restzeit, AC- und
  DC-Ausgang schalten. Protokollwissen aus [ESP-FBot](https://github.com/Ylianst/ESP-FBot) (Apache-2.0), eigene
  Umsetzung (Issue #4).
- 🔌 **Phoenix-Wechselrichter am GX schalten** *(Beta, ungetestet)* – hängt ein Phoenix per VE.Direct an einem Cerbo GX
  bzw. Venus OS, lässt er sich jetzt auch über den GX (MQTT) **Ein / Aus / ECO** schalten, wie bisher per Bluetooth.
  GX, VRM und Panel zeigen denselben Stand; Bluetooth ist dafür nicht nötig. Anzeige „ECO – Wechselrichter an“ auch
  über den GX (Victron Edition Issue #12).
- 💡 **Shelly Plus RGBW PM per Bluetooth** *(Beta, ungetestet)* – neben `light:N` (Modus „Light“, 4 Dimmer) jetzt auch
  die Bausteine `rgb:N` / `rgbw:N` (Farbmodus): Ein/Aus und Helligkeit, Kachel in der Farbe des Lichts
  (Victron Edition Issue #15).
- 🖥️ **Freenove 2,8" Touch (FNK0104B, ESP32-S3)** *(Beta, ungetestet)* – als **Zusatzdisplay** (`freenove28-remote`)
  und als **Satellit mit Display** (`freenove28`), gleiche Oberfläche wie das CYD. Mit 8 MB PSRAM und 16 MB Flash viel
  Platz (zwei App-Bereiche à 6,25 MB, Updates über die Weboberfläche ohne Updater), kapazitiver Touch (keine
  Kalibrierung), microSD für den Debug-Log, RGB-LED als Ampel des Zusatzdisplays. Frei: Stecker „Expanded IO“
  (GPIO 2, 3, 14, 21). Pinbelegung aus den Freenove-Unterlagen, eigene Umsetzung (Victron Edition Issue #15).
- 🖥️ **Freenove 2,8" Touch als volles Panel** (`freenove28-panel`) *(Beta, ungetestet)* – alle Funktionen des runden
  Panels auf 320 × 240: **4 Kacheln je Bildschirm** (2 × 2), links/rechts wischen blättert, antippen öffnet die
  Bedienseite bzw. die Werte des Geräts; eingerichtet wird im Browser. SD-Karte (SDMMC), Akkumessung, Zigbee-Funkmodul
  am Stecker „Expanded IO“ (GPIO 21 TX / 14 RX). Im Online-Flasher „Freenove 2,8" Touch (Beta)“.
- 🔥 **Truma Combi direkt – ohne CP Plus** *(Beta, ungetestet)* – das Panel ersetzt das CP Plus und steuert die Combi
  am LIN-Bus selbst (Master). Wählbar **Combi Gas** oder **Combi D (Diesel)** (Weboberfläche → Gas/Heizung → Heizung am
  LIN-Bus). Heizung, Eco/Hoch, Boiler mit Boost, Energie, Störung zurücksetzen; gleiche Kachel wie beim CP Plus. Sendet
  nicht, solange ein anderes Bedienteil am Bus ist. Protokollwissen aus olivluca/TruMinus (GPL-3.0), eigene Umsetzung.

- 🔥 **Dieselheizung: Booyood V2.1** *(Beta, ungetestet)* – Heizungen mit der App „Booyood“ (z. B. **Nordkapp**), die das
  neue Protokoll „FE AA“ sprechen (doppelt verschlüsselt, Anmeldung mit PIN), werden erkannt und lassen sich schalten:
  Ein/Aus, Stufe, Solltemperatur, Status mit Phase, Spannung, Gehäuse- und Raumtemperatur, CO. Bisher meldete das
  Panel „keine gültige Antwort“ (Issue #4).
**Verbessert**
- 🧊 **Kühlbox als eigener Menüpunkt** – Kühlschränke und Kühlboxen stehen am Panel und im Editor jetzt unter
  „Kühlbox“, nicht mehr gemeinsam mit der Dieselheizung unter Gas/Heizung.
- 🖼️ **Neue Startbilder** für 1024 × 600, 800 × 480 und 320 × 240 (CYD, Freenove).
- Victron Edition: Shelly per Bluetooth (Kacheln, Weboberfläche) steht jetzt auch im Hauptprojekt – war bisher nur im
  Beta-Repo; Reifendruck (Beta, ab Werk aus) ist in der Victron Edition eingebaut. Export: `user_icons.h` und
  `shelly_ble.cpp` ergänzt, Alpha-Filter abschaltbar (`VB_TPMS=0`).
- 🔥 **Truma iNet Box ohne Heizung** *(Beta)*: Hängt (noch) keine Heizung am LIN-Bus der Box, bietet sie keinen
  Heizungsdienst an – das Panel trennte dann und koppelte im Sekundentakt neu. Jetzt bleibt die Box gekoppelt und
  verbunden, die Kachel zeigt „Box verbunden – keine Heizung erkannt“, und das Panel sucht jede Minute neu; Geräte
  ganz ohne Truma-Dienste werden weiter abgewiesen. Im Fehlerfall nennt das Log Adresse und Dienste der Gegenstelle.
- 🔥 **Truma iNet Box: Modus „Nur bei Bedarf verbinden“** *(Beta, ab Werk aus)* – die Box hält nur eine Verbindung;
  solange das Panel verbunden ist, kommt die Truma-App nicht dran. Eingeschaltet (Weboberfläche → Gas/Heizung → iNet Box)
  verbindet sich das Panel nur alle 5–60 Minuten kurz zum Abfragen, solange die Heizungsseite offen ist und zum
  Schalten; dazwischen ist die Box frei für die App.

**Behoben**
- **Große Panels: Seitenwechsel per Wischen auf ganzen Seiten** – auf der Victron-Übersicht (und der neuen
  Heizungsseite) ließ sich nicht mehr wegwischen, die Geste kam nicht an. Jetzt wertet das Panel sie wie beim runden
  Panel am Bildschirm aus (getestet am CrowPanel Advanced 7").
- 🔥 **Truma CP Plus am LIN-Bus: Anmeldung blieb hängen** *(Beta)* – das CP Plus zeigte dauerhaft „APP“, das Panel
  „Warte auf Anmeldung“. Vermutete Ursache: Das Panel fragte die Anmeldung bei jeder Abfrage des CP Plus neu an.
  Jetzt einmal anfragen und erst nach 5 s wieder, wie die offenen Nachbauten (Issue #5, noch nicht bestätigt).
- Shelly per Bluetooth: lehnt ein Shelly das Schreiben mit Bestätigung ab („Senden fehlgeschlagen“), wird es ohne
  Bestätigung wiederholt; der Status nennt die Fehlernummer.
- 📐 **Wasserwaage:** Grad- und Minuszeichen erschienen als „Â°“ bzw. „â“ mit Kästchen, die Unterzeile lag über dem
  Namen. Zeichen korrigiert (auch das schmale Leerzeichen vor „%“ bei der Dimmer-Helligkeit), die Unterzeile der Victron-,
  Heizungs- und Sensor-Kacheln bleibt jetzt einzeilig; auf der Wasserwaagen-Kachel steht unten nur, was zu tun ist,
  längs/quer in der Detailansicht (Issue #1).

## 0.2.23 – 2026-12-02

**Neu**
- 🔥 **Heizung am LIN-Bus in der Weboberfläche einschalten** *(Beta, ungetestet)* – Truma CP Plus und Alde Compact sind
  jetzt in allen Panel-Firmwares eingebaut (ab Werk aus). Unter **Gas/Heizung → Heizung am LIN-Bus** wählt man die
  Heizung, Schnittstelle, RX-, TX- und Freigabe-Pin (bei Alde auch Modell, Baudrate, Prüfsumme und roten Bus) – wirkt
  sofort, ohne Neustart und ohne eigenen Build. Das Panel prüft, ob Schnittstelle oder Pins schon RS485, Hobby, Votronic
  oder das Zigbee-Modul nutzen. Vorbelegung: P4 UART1-Buchse (RX 48 / TX 47), 7B UART-Leiste (15/16), rundes Panel J36. Anleitung: README „Truma CP Plus“ bzw. Wiki.
- 🖥️ **Serieller Befehl `lcd`** *(Beta, ungetestet)* – ESP32-S3-Panels (Waveshare 7B, 4.3B, 7" 800 × 480, CrowPanel
  S3): Display-Timing ansehen und bei Flackern ohne neue Firmware ändern. `lcd takt 14` setzt den Pixeltakt sofort
  (8–30 MHz), `lcd puffer N` und `lcd sync pclk|hsync|vsync 0|1` wirken nach `lcd speichern` und Neustart, `lcd zurück`
  stellt die Vorgaben wieder her. Gespeichert im NVS, nur gültige Werte werden übernommen.
- 🔘 **Waveshare 4.3B: Ein- und Ausgänge als Kacheln** *(Beta, ungetestet)* – in der Geräteliste unter „Klemme“:
  Eingänge DI0/DI1 als Zustand, Ausgänge DO0/DO1 als Schalter (wie die Anschlüsse eines Satelliten).

**Verbessert**
- 🔌 **RS485: „Anschluss 1/2“ statt „Bus 1/2“** – mit Erklärung im Editor, warum es zwei gibt (Satelliten und Modbus
  sprechen verschiedene Sprachen). Anschluss 2 ab Werk auf UART2 und Modbus, damit sich die beiden nicht im Weg stehen.
- 🔌 **Rundes Panel: zweiter RS485-Anschluss an der I²C-Buchse J36** *(Beta, ungetestet)* – Anschluss 1 ab Werk J36
  (RX 38, TX 39), Anschluss 2 die UART-Buchse J34 (RX 44, TX 43). Nutzt das Zigbee-Modul dieselbe Schnittstelle oder
  dieselben Pins, startet der RS485-Anschluss nicht und das Panel zeigt den Grund.

**Behoben**
- 🔥 **CP Plus auf dem CrowPanel P4 ließ sich nicht einschalten** – in den P4-Firmwares war CP Plus/Alde nicht mit eingebaut (Issue #5). Jetzt in allen Panel-Firmwares enthalten und in der Weboberfläche einschaltbar.

## 0.2.22 – 2026-11-30

**Neu**
- 🔋 **GX Display Emulation – Victron-Übersicht als ganze Seite** *(Beta; Waveshare 7" und Elecrow CrowPanel P4 7",
  voll und Victron Edition; Lesen am echten GX getestet, Schreiben und Füllstände noch ungetestet)* – im
  Webeditor je Seite „Ganze Seite: Victron-Übersicht“. Statt der Kacheln zeigt das Panel dann die Übersicht wie am
  Victron GX (GUI v2, eigene Umsetzung im Panel-Design): AC-Eingang mit Eingangslimit, Wechselrichter/Lader mit Zustand
  und Modus, AC-Verbraucher, Solar (Ertrag heute, bis 3 Regler), Batterie mit Füllstand von unten, Spannung, Strom,
  Leistung und Restzeit, DC-Verbraucher (bis 3 DC-DC-Lader). Laufende Punkte auf den Leitungen zeigen den Energiefluss.
  Werte vom Cerbo GX, ohne GX von den Bluetooth-Geräten. Antippen öffnet das Detailfenster (dort Limit und Schalter).
  Kacheln der Seite bleiben gespeichert. Schalter `WITH_GXOV` (Vorgabe: alle eckigen Panels mit 1024 × 600, also auch
  9"/10,1" mit der 7"-Firmware, die runden Panels und alle mit 800 × 480). Wiki-Seite „GX Display Emulation“ mit
  Screenshots, Texte der Seite in en/es/fr.
  **Runde Panels** *(Beta, ungetestet)*: eigene Kreis-Ansichten als ein Eintrag der Kachelfolge (Editor: „Victron-Übersicht
  am runden Display“), hoch/runter wechselt den Bereich – Kurzinfo (Ladestand-Ring am Displayrand, ringsum Solar, Netz,
  AC, DC), Übersicht als Kompass (Batterie in der Mitte, Energiefluss sternförmig), je Tank/Sensor ein Bildschirm
  (Kreis füllt sich von unten), Meldungen (Rand in der Farbe der Meldung, Knopf drücken = quittieren; der LED-Ring
  pulsiert rot bei offener GX-Meldung) und Einstellungen als Drehliste (drehen = blättern, drücken = ändern, lang =
  zurück; ohne Knopf oben/unten tippen). Rückfrage vor riskanten Änderungen als eigener Kreis-Dialog.
  Untere Leiste wie am GX: **Kurzinfo** (Ring mit Ladestand, Solar, AC-Eingang mit Anteil am Limit, AC-/DC-Verbraucher,
  vier Füllstände), **Übersicht**, **Füllstände** (Tanks mit Füllung von unten in der Farbe des Inhalts – Frischwasser,
  Gas und Kraftstoff unter 15 % rot, Abwasser nicht –, darunter Temperatursensoren; vom GX und vom Panel: Gas von
  Truma/Mopeka, Bluetooth-Tankmodule und Klimasensoren). Im Webeditor lassen sich einzelne Tanks/Sensoren abwählen.
  **Meldungen**: Alarme, Warnungen und Infos des GX mit Gerät und Uhrzeit, Reiter „Aktiv“/„Verlauf“, einzeln oder
  alle quittieren (schreibt an den GX), rote Zahl an der Leiste. **Einstellungen** des GX wie in GUI v2: links die
  Bereiche (Allgemein, Konnektivität, VRM, Integrationen, System-Setup), rechts die Seite mit Schaltern, Auswahllisten,
  Zahlen (Dialog mit −/+) und Anzeigen; ein Punkt erscheint nur, wenn der GX ihn liefert. Alles außer den
  Anzeige-Einstellungen des GX fragt vor dem Senden nach. Das Panel abonniert nur die Werte der offenen Seite.
  Menü erzeugt von `tools/gen_gx_menu.py` aus Victron GUI v2 (nur Texte, Pfade, Optionen; Lizenzhinweis in
  `src/gxmenu/LICENSE-victron.txt`), Texte Deutsch/Englisch (auch es/fr) im Panel-Wörterbuch. Noch nicht dabei:
  Seiten einzelner Geräte, Knöpfe mit Aktionen (z. B. Neustart), Texteingaben.
- 🖥️ **Waveshare ESP32-S3-Touch-LCD-4.3B** (WS-S3-4.3B) *(Beta, ohne Gerät ungetestet)* –
  neue Umgebungen `waveshare-43b` und `waveshare-43b-victron`: 800 × 480 (Werte aus Waveshares Beispiel, 16 MHz),
  IO-Erweiterung CH422G (eigener Treiber, Hintergrundlicht nur an/aus, keine Akku-Messung), Touch GT911, SD-Karte, Uhr,
  RS485 auf Bus 1 mit GPIO 43/44 vorbelegt, je 2 Ein-/Ausgänge (serielle Befehle `dio`, `do 0 ein`), Startbild 800 × 480.
  Log-Ausgaben dort über USB, weil GPIO 43/44 RS485 sind.
- 🖥️ **Waveshare ESP32-S3-Touch-LCD-7 mit 800 × 480** (WS-S3-7, das 7" **ohne B**) *(Beta, ohne Gerät
  ungetestet)* – neue Umgebung `waveshare-7-800`: Bildschirm, Touch und CH422G wie beim 4.3B,
  RS485 auf Bus 1 mit GPIO 15/16 vorbelegt, kein CAN (liegt auf den USB-Pins), keine Ein-/Ausgänge, keine LIN-Pins
  voreingestellt, Log wie beim 7B über die UART-Buchse.
- 🌐 **Online-Flasher:** Waveshare 4.3B, Waveshare 7" (800 × 480) und CrowPanel Advance 7" S3 als Beta-Einträge.
- 🖥️ **Elecrow CrowPanel Advance 7" mit ESP32-S3** (EC-S3-7, DIS02170A, 800 × 480) *(Beta, ohne Gerät ungetestet)* –
  neue Umgebung `crowpanel-s3-7` (bisher „nicht unterstützt“): Firmware des 7B mit Oberfläche für 800 × 480, Display
  nach Elecrows Beispiel (16 MHz, Sync 4/8/8), Touch und Hilfs-Controller an I²C GPIO 15/16, Licht und Touch-Reset über
  den STC8 (V1.2–V1.5, Version wird erkannt) bzw. PCA9557 (V1.0), SD-Karte an GPIO 4/5/6 (Funktionsschalter auf „SD“).
  Keine LIN-Pins voreingestellt, Funkmodul und Ton noch nicht genutzt.
- 📟 **GX Display Emulation auch auf 800 × 480** *(Beta, ungetestet)* – Waveshare 4.3B, Waveshare 7" (800 × 480) und
  CrowPanel Advanced 5": alle Maße rechnen sich auf die Bildbreite um, kleinere Schriften; Webeditor-Vorschau passend.
- 🔌 **CAN-Bus als allgemeine Grundlage** *(Beta)* – `src/can.*`, Schalter `WITH_CAN` (nur Boards mit CAN-Pins, zuerst
  das 4.3B), ab Werk aus und nur mithören; Bitrate 125–1000 kbit/s, andere Module können Nachrichten abonnieren und
  senden; serieller Befehl `can` (Stand, Mitschnitt der letzten 16 Nachrichten). Noch ohne feste Anwendung.
- 📐 **Schmale Kopfleiste** *(Beta, ungetestet)* – Webeditor → Einstellungen → Anzeige: „Nur das Einstellungs-Symbol
  zeigen“ (wie im open-simple-HA Display). Ohne Seitenreiter, Uhr und Statussymbole, das Hintergrundbild reicht bis
  oben; Seiten wechseln per Wischen, unten zeigen Punkte die Seite (nicht auf der Victron-Übersicht, die hat ihre
  eigene Leiste).

**Verbessert**
- 🚀 **Startbild mit Ladebalken** *(Beta, ungetestet)* – unten über dem Startbild ein Feld mit Statuszeile, Prozent und
  Balken (auf den großen Panels mit den Schritten WLAN, MQTT, Geräte, Oberfläche). Der Fortschritt ist echt: Ein Schritt
  ist erst fertig, wenn WLAN bzw. MQTT wirklich verbunden sind – jeweils mit Zeitgrenze, damit das Panel ohne WLAN nicht
  hängen bleibt. Danach verschwindet das Bild von selbst (vorher fest 6 s); Antippen oder der Drehknopf überspringt
  (der Knopf schaltet dabei nichts darunter). Wie im HA Display. Auch das **runde Zusatzdisplay** (CrowPanel 1,46")
  bekommt Startbild und Ladebalken wie das runde Hauptpanel (bisher ohne Startbild) – Schritte dort: WLAN,
  Hauptpanel, Kacheln, Oberfläche.
- 📖 Doku/Wiki „Fehlersuche“: neuer Abschnitt **Fehler finden und melden** – serielle Befehle (`debug`, `boot`,
  `log an` …), Debug-Log ohne Display über die Konsole, typische Fehlerbilder (Flackern, Neustarts) und was in ein
  GitHub-Issue gehört.
- 🖼️ **Neue Startbilder** für alle Auflösungen (1024 × 600, 800 × 480, rund 720 und 360, CYD 320 × 240) – eigene
  Neon-Szene mit dem CM-Logo statt des alten Logos (vorläufig, neue Bilder folgen).
- ✅ **Simarine STR1** am echten Sensor erfolgreich getestet (STR2/STR3 weiter Beta, ungetestet).
- ✅ **Wasserwaage** mit Satellit und MPU-6050 erfolgreich getestet (mit Ruuvi Tag weiter Beta, ungetestet).
- 🖥️ Victron-Edition (Waveshare 7"): Quellcode jetzt auch im Victron-Repo (Ordner `waveshare/`, eigenes Projekt mit
  eigenem Paketordner) – erzeugt von `tools/export_victron_ws7.py` (ohne Alpha-Funktionen).

**Behoben**
- Victron-Edition (Waveshare 7") baute mit dem Farblicht nicht mehr (`panelsat.cpp` ohne `z2m.h`); Hinweistext
  „Licht am Satelliten“ nur noch in Firmwares mit Satelliten.

## 0.2.11 – 2026-11-29

**Neu**
- 🌈 **Farblicht am Satelliten** *(Beta, ungetestet)* – je Schalter wählbare Art: Schalter, Dimmer einfarbig,
  **Warm-/Kaltweiß** (2 Kanäle), **RGB** (3) oder **RGBW** (4, Weiß über den eigenen Weißkanal). Je Farbe ein GPIO mit PWM,
  z. B. 4-Kanal-MOSFET-Platine als 4 × Weiß, RGB + Weiß oder RGBW. Weboberfläche des Satelliten: „+ Farblicht“, Farbe und
  Farbtemperatur testen. Panel: langes Drücken öffnet das Lampenfenster mit Farbrad bzw. Farbtemperatur, das Symbol
  leuchtet in der Lichtfarbe; Zusatzdisplays ebenso. Home Assistant: als Licht mit Helligkeit und Farbe bzw.
  Farbtemperatur. **Auch einfarbige Dimmer erscheinen in HA jetzt als Licht mit Helligkeit** statt als Schalter (der
  alte Schalter-Eintrag wird entfernt, aus `switch.…` wird `light.…`); Relais bleiben Schalter. Alle Wege: MQTT (`{"switch":"switch1","hs":[30,80]}` / `"ct":250`), RS485, UDP und Bluetooth
  (neuer 20-Byte-Farbbefehl, Zustand mit Helligkeit und Farbe im Werbepaket). Ältere Panels sehen ein Farblicht als Dimmer.
- ⭕ **Waveshare ESP32-P4-WIFI6-Touch-LCD-4C (rund 4", 720 × 720)** *(Beta, an echter Hardware noch nicht getestet)* –
  Oberfläche wie das runde 1,46"-Panel, doppelt so groß (eine große runde Kachel, links/rechts = Gerät, hoch/runter =
  Werte, Einrichten im Browser). Display JD9365 per MIPI-DSI (Startbefehle aus der Waveshare-BSP, Apache-2.0), Touch
  GT911, Funkchip C6, SD-Karte. Zwei Firmwares wegen der Chip-Revision: `panel-waveshare-p4-4c.bin` (ESP32-P4 v3.x,
  de/es/fr, eigener Ordner `p4-rund4/` mit eigenem Framework) und `panel-waveshare-p4-4c-r1.bin` (älterer Chip v1.x).
  Neue Schriften und Symbole in doppelter Größe (`tools/gen_fonts.py --nur-2x`, Symbole 64/88 px), Startbild 720 × 720.
  Ton (ES8311) und Zigbee-Modul noch nicht.

**Verbessert**
- 🔌 **Phoenix Inverter Smart: Ein / Aus / ECO** *(Beta)* – das Panel wartet nach dem Umschalten auf die Meldung des
  gewünschten Modus (der Wechselrichter meldet anfangs noch den alten); neuer Zustand „ECO – Wechselrichter an“, wenn
  er im ECO-Modus gerade Last versorgt. Die ersten Antworten je Verbindung landen zur Fehlersuche im Debug-Log.
- 📖 Doku: 4-Kanal-MOSFET-Platine (diymore, ESP32-WROOM-32E) als Satellit mit Pinbelegung und Bezugsquelle; neuer
  Link für die 16-fach-Relaisplatine.
- 💾 Satellit ESP32-C6: Der Flash ist voll, deshalb schreibt er über USB nur noch Fehlermeldungen (keine Warnungen mehr).

## 0.2.10 – 2026-11-29

**Neu**
- 🔌 **Phoenix Inverter Smart per Bluetooth** *(Beta, ungetestet)* – Victron-Datensatz 0x03 („Instant Readout“):
  Kachel „Wechselrichter“ mit AC-Leistung (VA), Zustand, AC-Spannung/-Strom und Batteriespannung – wie die anderen
  Victron-Geräte mit dem Schlüssel aus VictronConnect hinzufügen. **Ein / Aus / ECO** im Bedienfenster der Kachel (Panel,
  Zusatzdisplays, Victron-Display) – wie beim Orion per kurzer Bluetooth-Verbindung mit der PIN aus VictronConnect.
- 🔌 **RS485: Geräte per Kabel** *(Beta, an echter Hardware noch nicht getestet)* – am P4 und am runden Panel ein
  RS485-Wandler an einer seriellen Schnittstelle (Vorgabe: UART-Buchse hinten; Schnittstelle, RX, TX und wahlweise ein
  Richtungs-Pin sind wählbar). Zwei Busse, je Bus ein Modus, ab Werk aus (Editor → Einstellungen → RS485):
  - **Satelliten** – eigenes Protokoll (JSON-Zeilen mit Prüfsumme, 115200 Baud, das Panel fragt reihum ab). Satelliten
    werden von selbst gefunden und aufgenommen; Sensoren, Schalter und Dimmer erscheinen wie bei WLAN in der Geräteliste.
    Schalten mit Quittung und Wiederholung. Am Satelliten: Weboberfläche → Wege zum Panel → „RS485-Kabel zum Panel“
    (alle Chip-Varianten, läuft ohne WLAN).
  - **Modbus RTU** – vorerst Waveshare „Modbus RTU Relay“ (8/16/32 Kanäle). Eine neu angesteckte Platine meldet sich auf
    Adresse 1, bekommt vom Panel die nächste freie Adresse (2–8) und erscheint mit ihren Relais unter „RS485“. Immer nur
    eine neue Platine auf einmal anstecken.
  `/api/rs485`, serieller Befehl `rs485`, Build-Schalter `-DWITH_RS485=0`.
- 💡 **Dimmer am Satelliten** *(Beta)* – ein Schalter-Ausgang kann als „Dimmer (PWM)“ laufen (MOSFET/LED-Treiber, nicht
  für Relais). Kachel zeigt die Helligkeit, langes Drücken öffnet den Regler (rundes Panel: Stufen 25/50/75/100 %).
  Über RS485, MQTT (`{"switch":"switch1","bri":40}` auf `…/cmd`) und UDP; `/api/satellites` nimmt `{"switch":…,"bri":…}`.
- 🔘 **Kachel-Art „Nur Symbol“** *(Beta)* – aus dem open-simple-HA Display übernommen: im Editor bei Lampen und Schaltern
  unter „Darstellung“ einschalten. Ohne Rahmen und Text, das Symbol füllt die Kachel und wächst mit (ab 40 × 40 Pixel);
  Farbe = Zustand, Antippen und langes Drücken wie gewohnt. Für Grundrisse als Seitenhintergrund. Nicht auf dem runden Panel.
- 🏠 **Symbolkatalog von Home Assistant** *(Beta)* – Knopf „HA“ in der Symbolauswahl des Editors durchsucht die Material
  Design Icons (englische Namen wie hinter `mdi:`); das gewählte Symbol wird als eigenes Symbol `mdi-<name>` aufs Panel
  geladen (Browser braucht Internet). Platz für eigene Symbole 32 → 96 je Panel.
- 🖥️ **Elecrow CrowPanel Advanced 5" (ESP32-P4, 800 × 480)** *(Beta, an echter Hardware noch nicht getestet)* –
  eigene Firmware-Variante `panel-crowpanel-p4-5.bin` (de/es/fr, Umgebung `crowpanel-p4-5`), eigener Eintrag im
  Online-Flasher. Display parallel per RGB (statt MIPI-DSI), Hintergrundlicht und Verstärker über den Hilfs-Controller
  STC8 (I2C 0x2F), Funkchip C6 an GPIO 49–54. Oberfläche und Editor richten sich nach der Bildschirmgröße (der Editor
  liest sie aus `/api/info`); automatische Kachel-Verteilung 3 × 3 statt 5 × 4. Zigbee-Funkmodul im Steckplatz wie beim 7" (dort GPIO 31/32 statt
  27/28). Akkuspannung (Akku an J3) über den STC8 in der Kopfleiste.
- 🖥️ **CrowPanel Advanced 9" und 10,1"** *(Beta, ungetestet)* – laut Elecrow gleiche Platine wie der 7" (V1.2): Die
  7"-Firmware sollte darauf laufen. Eigene Einträge im Online-Flasher, README mit Bezugsquellen.
- 📖 **Doku: CrowPanel Advance 7" mit 800 × 480** – Hinweis im Board-Vergleich (README/Wiki): Dieses Panel hat einen
  ESP32-S3 statt des P4 und wird nicht unterstützt; Gegenüberstellung mit dem 5".
- 🔌 **Shelly Plus Uni per Bluetooth: Messwerte** *(Beta, ungetestet)* – Spannung, Temperatur-/Feuchtefühler
  (DS18B20/DHT22), Eingänge und Impulszähler erscheinen in der Unterzeile der Uni-Kacheln. Victron-Edition (Waveshare 7"):
  Shelly per Bluetooth jetzt eingebaut (ab Werk aus, Einstellungen → Shelly (BT)).

**Behoben**
- Englisch: Wechselrichter hießen „Inverting“ statt „Inverter“ (Gerätename und Zustand waren dasselbe Wort). Der
  Zustand heißt jetzt „Wechselrichter an“ / „Inverting“ (auch Spanisch/Französisch).

## 0.2.9 – 2026-11-26

**Neu**
- ⚓ **Symbole für Boote und Technik** (Wunsch eines Nutzers) – 22 neue Kachel-Symbole im Editor, eigene Gruppe „Boot und
  Technik“ unter den Wohn-Symbolen: Anker, Boot, Segelboot, Motor, Kraftstoff, Wellen (Bilgepumpe), Wasser, Dusche, WC,
  Rohr/Ventil, Kompass, Leuchtturm, Rettungsring, Sirene, Funk, Wind, Markise, Leiter, Fisch, Taschenlampe, Solar, Kühlen.
  Radar und Propeller gibt es im Phosphor-Satz nicht (Ersatz: Funk bzw. Motor). Alle Panels und Zusatzdisplays
  (Symbolschriften neu erzeugt, ~45 KB mehr Flash je Panel).
- 🖼️ **Eigene Symbole** *(Beta)* – PNG-Dateien als Kachel-Symbole: Hochladen im Editor (Symbolauswahl **+** oder Einstellungen →
  Anzeige → Eigene Symbole, der Browser bringt das Bild auf 96 × 96 Pixel) oder Dateien im Ordner `icons` auf der SD-Karte
  (P4, Waveshare). Durchsichtiger Hintergrund oder schwarz auf weiß; das Panel zeigt sie in der Kachelfarbe wie die
  eingebauten. Je Symbol 3,5 KB PSRAM, kein interner RAM; bis zu 32. Technik: PNG-Dekoder (lodepng aus LVGL, nur
  Dekoder) und eine Laufzeit-Schrift mit Rückfall auf die eingebaute Symbolschrift. `/api/icons`, `/api/icon?name=`.
  Zusatzdisplays und App zeigen stattdessen das automatische Symbol. Wiki-Seite „Symbole für Kacheln“.
- 📶 **Funkmodul-Update am P4 per Knopf** *(Beta)* – der Funkchip ESP32-C6 (WLAN/Bluetooth, ESP-Hosted) hat eine eigene
  Firmware. Passt sie nicht zur Panel-Firmware, zeigen Editor → Einstellungen → Info und das Panel unter Info den Stand
  („2.12.3 – passend wäre 2.12.13“) und den Knopf **Funkmodul aktualisieren**: Das Panel lädt die Datei aus dem Internet und
  schreibt sie selbst in einem eigenen Task (etwa eine Minute), danach Neustart. Ohne Internet: `c6.bin` auf der SD-Karte,
  Knopf „Aus SD-Datei“. Keine Automatik. `POST /api/c6`, Stand in `/api/info` „c6“. Der Online-Flasher kann den Funkchip
  nicht erreichen (er hängt per SDIO hinter dem P4), darum macht es das Panel. Serielle Befehle `c6update`/`c6datei`
  blockieren nicht mehr.
- 🛠️ **Symbol-Generator ohne Node:** `python tools/gen_icons.py` lädt die Phosphor-SVGs, rendert sie mit Chrome headless und
  baut Schriften und Editor-Pfade (Ersatz für `tools/gen_icons.js`).

**Verbessert**
- 📖 **README: Anschlüsse und freie GPIOs am CrowPanel P4** (Wunsch eines Nutzers) – aus dem Eagle-Schaltplan V1.2 ausgelesen:
  GPIO-Steckleiste J7 (GPIO 2/3/4/5/25, 49–54 mit ADC, 3V3/5 V/GND), Buchsen UART1 (GPIO 48/47), I2C (46/45, Pegelwandler),
  UART3-IN (34/33, 5-V-Pegel), Modul-Steckplatz, Lautsprecher, SD, USB, Kamera, STC8-Leiste; dazu alle fest belegten GPIOs
  und was die Firmware davon schon nutzen kann. Deutsch und Englisch, Wiki-Seite „Panels und Voraussetzungen“.

## 0.2.8 – 2026-11-24

**Neu**
- ⚡ **Votronic** *(Beta, ungetestet)* – eigener Menüpunkt **Einstellungen → Votronic** (Panel und Editor), zwei Wege,
  ab Werk aus: **Bluetooth Connector S-BC** (Batteriecomputer/Smart Shunt und Solarregler, Kopplung mit PIN 173928) und
  **Display-Link per Kabel** (RJ11, 1000 Baud: Solarregler, Ladegeräte VBCS/VAC, Ladebooster VCC, Batteriecomputer).
  Kacheln wie Victron (`vot:bat`, `vot:solar`, `vot:charger`, `vot:booster`), „Kacheln anlegen“, serieller Befehl
  `votronic`, `/api/votronic`. P4, rundes Panel, Waveshare (nicht in der Victron-Edition). Protokollwissen aus
  syssi/esphome-votronic (Apache-2.0), [`docs/protokolle/votronic.md`](docs/protokolle/votronic.md).
- 🔌 **Orion XS / Orion Smart bedienen** *(Beta, ungetestet)* – Kachelfenster wie beim MultiPlus: **Ein/Aus** und
  **Ladestrom (max.)** mit −/+. Zwei Wege: **per Bluetooth direkt** (kurze Verbindung mit der PIN aus VictronConnect,
  ab Werk 000000 – Knopf „PIN“ im Fenster; Register 0x0200 Gerätemodus und 0xEDF0 maximaler Ladestrom wie im
  offiziellen Orion-XS-HEX-Dokument) oder **über den Cerbo GX** (Ein/Aus über `dcdc/<n>/Mode`, wenn der GX einen Schalter
  meldet). Auch auf Zusatzdisplays. Die Notfall-Rückladung lässt sich (noch) nicht starten – Victron hat dafür keinen
  Befehl veröffentlicht. Serieller Befehl `vctl`.
- 📐 **Wasserwaage** *(Beta, ungetestet)* – Kachel „Wasserwaage“ für **Wohnwagen** (welche Seite wie viele cm anheben,
  Stützrad hoch/runter) oder **Reisemobil** (Keilhöhe je Rad, rot wenn höher als die Auffahrkeile). Sensor: Satellit mit
  MPU-6050 oder Ruuvi Tag (Beschleunigung aus Datenformat 5, jetzt ausgewertet). Detailfenster mit Draufsicht und Libelle.
  Einrichten nur im Editor (Einstellungen → Wasserwaage): Fahrzeugmaße, Nullpunkt, Einbaulage (Kante nach vorne/rechts/
  hinten/links, links/rechts vertauscht) und ein **Assistent**, der die Einbaulage selbst bestimmt (Front anheben, optional
  rechte Seite). Wo der Sensor sitzt, ist egal. P4, rundes Panel, Waveshare. `/api/level`.
- 🔊 **Ton & Musik** *(Beta, nur P4; Musik am P4 V1.2 mit Lautsprecher getestet)* – Kern sind **Warn- und Hinweistöne**,
  die Musikwiedergabe ist nur ein **Gimmick** (Teil der Warnton-Abspielfunktion). MP3-Wiedergabe von der SD-Karte (Ordner `music`) über den
  Lautsprecher-Anschluss des CrowPanel, Kachel „Musik“ (kurz tippen = Abspielen/Pause, lang = Player-Fenster; *Test:* „CampAmp“
  im Retro-Stil mit Laufzeit, Spektrum-Balken, Lauftext, kbps/kHz, Lautstärke, Spulen, Zufall, Wiederholen, Titelliste). Hinweistöne (Gong, Piepton, Alarm) und eigene Ansagen (Ordner `sounds`), Musik wird
  dafür kurz angehalten. Neue Regel-Aktionen „Ton abspielen“ und „Musik“ (z. B. Wecker, Gas-Warnung, Klingel).
  Editor: Einstellungen → Ton & Musik (ab Werk aus). Decoder minimp3 (CC0). Audio-Task mit Stapel im PSRAM, Puffer
  nur während der Wiedergabe. `/api/audio`.
- 🔌 **32 statt 16 Netzwerk-Sockets** (P4 und rundes Panel) – die veröffentlichten Firmware-Dateien kommen jetzt aus den
  Umgebungen `crowpanel-p4-sock32` und `crowpanel-146-sock32` (eigene Projektordner `p4-sock32/`, `crowpanel146-sock32/`).
  Webserver, Broker, Tailscale, Home Assistant und UDP teilen sich den Vorrat; mit 16 hing der Webserver nach einer
  Minute („error in accept (23)“). Der erste Build übersetzt die Framework-Bibliotheken neu (1–2 h); beim P4 hält
  `tools/pin_components.py` die Versionen der Funkchip-Bausteine fest (esp_hosted 2.12.13, esp_wifi_remote 1.6.4).
  Dazu Bluetooth-Host-Speicher und (P4) lwIP-Netzwerkpuffer im PSRAM, größerer Host-Stapel, rundes Panel 5 statt 3
  Bluetooth-Verbindungen; beim runden Panel ist BLE-Mesh abgeschaltet (ungenutzt, ließ den Neubau scheitern).
  **P4 getestet** (ein Abend mit Tailscale, Musik, App, Editor; 0.2.8 danach 1 h stabil mit 150 KB internem RAM
  frei statt 75 KB); **rundes Panel ungetestet**
  *(Beta)*. Die 16-Socket-Umgebungen `crowpanel-p4` / `crowpanel-146` bleiben als Rückfall baubar. Macht es Probleme,
  gehen wir dorthin zurück.

**Verbessert**
- ✏️ **Umbenennen gilt nur noch für das Panel** – Editor und Panel schicken keine neuen Namen mehr an Zigbee2MQTT
  (der Bereich „In Zigbee2MQTT umbenennen“, das Häkchen am Panel und `/api/rename` sind entfernt). Zigbee2MQTT und Home
  Assistant behalten ihre Namen.
- 📖 README: Unterschied zwischen Instant-Readout-Schlüssel (lesen) und Bluetooth-PIN (Orion schalten) erklärt.
- 🧠 **Verschlüsselung (TLS) im PSRAM** (P4 und rundes Panel) – mit verbundenem Tailscale blieben am P4 nur ~15 KB
  interner Speicher, Bluetooth und Funkchip fielen aus. Jetzt mit Tailscale, Musik, App und Editor gleichzeitig
  ~110 KB intern frei.
- 🌐 **Webserver hängt nicht mehr bei vielen Anfragen** – der Editor schickt seine Anfragen nacheinander (eine
  Verbindung statt bis zu sechs), der Webserver hält höchstens 3 Verbindungen und schließt bei einer vierten die älteste.
- 🔍 Diagnose: serielle Befehle `sockets` (belegte Netzwerk-Sockets mit Gegenstelle) und `log`/`log zeigen`, Zustandszeile
  des Debug-Logs mit „Sockets n/16“, bei fast vollem Vorrat Liste ins Log.
- 📡 **Bluetooth und WLAN kommen sich weniger in die Quere** *(Beta)* – beide teilen sich die Antenne. Der Dauerscan für
  Victron lauscht nur noch 15 % statt 30 % der Zeit (ein Wert alle ~7 statt ~3 s, die Kachel zeigt das Alter), das bringt
  WLAN-Durchsatz für Editor und App. Beim P4 läuft der Scan während Editor/App-Zugriffen sparsam weiter (5 %) statt zu
  pausieren – die Werte in der App bleiben nicht mehr stehen.
- 🎯 **Nur bekannte Geräte hören** *(Beta)* – läuft keine Suche oder Kopplung, bekommt der Bluetooth-Controller eine
  Liste der eingerichteten Geräte (bis 12) und verwirft alle anderen Werbepakete, bevor sie den Prozessor erreichen
  (beim P4 schon im Funkchip). Auf vollen Plätzen sind das leicht 100 Pakete pro Sekunde weniger. Nach dem Start und
  alle 10 Minuten (wenn ein Gerät fehlt) hört das Panel eine Minute offen. Mit mehr als 12 Geräten wie bisher.
- 🧠 Bluetooth-Host-Speicher (~25 KB) und beim P4 die lwIP-Netzwerkpuffer (bis 64 KB je Verbindung) im PSRAM, größerer
  Host-Stapel – siehe „32 Sockets“ oben (nur in diesen Umgebungen, weil es einen Framework-Neubau braucht).

**Behoben**
- Kacheln **Musik**, **Wasserwaage** und **Votronic** zeigten am Panel „nicht verfügbar“ (Kachelart wurde nicht erkannt).

## 0.2.7 – 2026-11-22

**Neu**
- 🧩 **ESPHome, Tasmota & Co.** (MQTT-Discovery) *(Beta)* – Geräte, die sich per Home-Assistant-Discovery am Broker melden,
  erscheinen auf dem Panel wie Satelliten (eine Gruppe je Gerät): Sensoren, Binärsensoren, Schalter, Lampen (ein/aus).
  Ohne Home Assistant, mit dem eingebauten Broker. Eigene Satelliten und Zigbee2MQTT werden übergangen. Einstellungen →
  MQTT, ab Werk aus. P4, rundes Panel, Waveshare. Getestet am P4 mit einem Gerät im ESPHome-Format.
- 🏠 **Home Assistant** *(Beta)* – Integration [simple-open-camper-HA-Integration](https://github.com/cyclemat/simple-open-camper-HA-Integration)
  (MIT, HACS): HA verbindet sich per WebSocket mit dem Panel (`/api/ha`, Zugangscode, auch über Tailscale). HA übernimmt
  nur ausgewählte Panel-Werte, das Panel zeigt nur ausgewählte HA-Entitäten (wie ein Satellit „Home Assistant“). Am Panel:
  Einstellungen → Netzwerk → Home Assistant. P4, rundes Panel, Waveshare.

**Verbessert**
- 🌍 Spanisch und Französisch für die Panel-Oberfläche vollständig (1603 Texte, auch Shelly per Bluetooth, Zigbee,
  Regeln, Sensoren, Heizung/Kühlbox, Hobby, Debug-Log). Veraltete Einträge aus den Wörterbüchern entfernt.
- 🌍 **P4 und rundes Panel auch auf Spanisch und Französisch** als fertige Firmware (Online-Flasher: Español /
  Français). Der Web-Editor ist bei diesen Sprachen englisch. Umgebungen `crowpanel-p4-es/-fr`, `crowpanel-146-es/-fr`.
- 💾 **P4: neue Speicheraufteilung** (`partitions_p4.csv`: 2 × 6 MB Programm statt 2 × 4 MB, Dateisystem 3,9 MB) – die
  Firmware passte nicht mehr in 4 MB. Umstieg einmal per Online-Flasher „Nur Firmware (Update)“: Einstellungen bleiben,
  Dateisystem (Kachel-Anordnung, Regeln, Bilder) ist danach leer – vorher auf SD sichern. Update über die Weboberfläche
  geht erst nach dem Umstieg (vorher „Datei zu groß“).
- 🧹 Testfassungen (`release/test/`) und ältere Firmware-Dateien (`release/vorher/`) entfernt.

## 0.2.6 – 2026-11-21

**Neu**
- 📱 **Live-Ansicht** unter `http://<panel>/live`: das Panel im Browser bedienen – gleiche Seiten und Kacheln, Werte alle
  1,5 s, Antippen schaltet, lange drücken = Helligkeit. Mit Zugangspasswort, am Handy „Zum Startbildschirm“ wie eine
  App, über Tailscale auch von unterwegs. Knopf „Live“ im Editor.
- ⚡ **Lokaler Web-Flasher** fürs Hauptprojekt (`flasher.bat`): Bereiche „Panels“ und „Satelliten und Zubehör“, je Gerät
  GitHub-Release oder lokal gebaut, „Nur Firmware“ (Einstellungen bleiben) oder „Komplett“.
- 🔐 **Tailscale am P4** *(Beta)* – das Panel kommt per [microlink](https://github.com/CamM2325/microlink) (MIT) ins
  Tailnet: Editor und Weboberfläche von unterwegs unter der 100.x-Adresse bzw. dem Namen (MagicDNS). Anmeldung per Link
  oder Auth-Key (bleibt im Panel), ab Werk aus – Editor: Einstellungen → Netzwerk → Tailscale. Getestet: direkt im
  WLAN, Editor über Tailnet-IP und -Namen erreichbar.
- 🔌 Debug-Log auch am Bildschirm schaltbar (Einstellungen → Info), dort auch GitHub-Adresse und „Unterstütze das Projekt“.
- 🔌 **Shelly per Bluetooth** *(Beta, ungetestet)* – Shelly Gen2/Gen3/Gen4 (Plus, Pro, Mini …) ohne WLAN und ohne Broker
  schalten und ablesen (Schalter, Licht/Dimmer, Leistung, Energie), Passwort am Shelly wird unterstützt. P4, rundes Panel
  und Waveshare; eigener Menüpunkt „Shelly (BT)“ am Panel und im Editor, ab Werk aus. Kurze Verbindungen: Stand alle
  30 s, Schalten sofort. Gen1 hat kein Bluetooth (dafür Shelly über MQTT).
- 🔐 Tailscale auch am runden Panel *(Beta)*; Tailnet-Adresse am Panel jetzt unter Einstellungen → Netzwerk.
- 🧩 Regeln (Blockly) und eingebauter MQTT-Broker jetzt auch am runden Panel – einrichten im Browser-Editor.
- 📲 **Android-App „S.O.C. Live“** *(Beta)* – das Panel aufs Handy (`release/soc-live.apk`): **Tailscale eingebaut**
  (Anmeldung im Browser, App sucht das Panel im Tailnet – ohne Tailscale-App), Kacheln genau wie am Panel (quer, ganzer
  Bildschirm), Antippen schaltet bzw. zeigt alle Werte, Passwort wird gemerkt. Alternativ direkt im WLAN.
- 📱 Live-Ansicht zeigt die Kacheln jetzt so, wie das Panel sie berechnet (`GET /api/live`), inkl. Akku, Victron, Gas,
  Heizung; Antippen einer Messwert-Kachel öffnet ein Fenster mit allen Werten.

**Behoben** (Live/App)
- Webserver: verschwundene Gegenstellen (Handy weg) belegten Verbindungen, bis keine neue mehr ging (Editor vom PC
  nicht mehr erreichbar) – jetzt TCP-Keepalive, frei nach ~45 s.

**Geändert**
- Panel → Einstellungen → Geräte: Liste nach Herkunft gruppiert (Zigbee2MQTT, Zigbee eingebaut, Shelly MQTT, Shelly
  Bluetooth, WLED) – vorher stand alles unter „Zigbee2MQTT“. Fehlt ein Gerät, heißt es nur bei Zigbee2MQTT-Geräten
  „nicht in Zigbee2MQTT“, sonst „nicht verfügbar“ (Panel und Editor).
- Zusatzdisplay (CYD): Abruf der Geräteliste beim Hauptpanel ohne die große HTTP-Bibliothek (passte sonst nicht mehr in
  den schnellen Programmspeicher). Hauptpanels müssen dafür nicht neu.
- Satellit ESP32-C6: ohne Hymer und ohne Debug-Log – Flash war voll. Hymer-Satellit mit ESP32, C3 oder S3.

**Behoben**
- Debug-Log: Neustart-Schleife, wenn er beim Start schon an war (Zustandszeile fragte Module vor deren Start ab).
- Eingebauter MQTT-Broker: kein Hinweis „MQTT-Broker eintragen“ mehr, keine Suche nach fremden Brokern im Router-Modus;
  Hinweis heißt jetzt „Kein MQTT-Broker eingerichtet“ (ohne Zigbee2MQTT).
- Hymer erscheint im Log/Status nur noch, wenn es eingeschaltet ist.
- P4: Akkumessung an GPIO 49 – Dämpfung griff nicht („Pin is not configured as analog channel“).
- 🐞 **Debug-Log auf allen Geräten** – in der Weboberfläche ein- und ausschaltbar, ab Werk aus: alle Meldungen mit
  Uhrzeit, alle 60 s Speicher/WLAN/Verbindungen, Grund des letzten Neustarts. Dateien auf der SD-Karte (P4, Waveshare,
  CYD mit Kartenslot), sonst im Arbeitsspeicher; ansehen, herunterladen und löschen im Browser.
- 🐝 **Zigbee direkt am runden Panel** *(Beta, ungetestet)* – ESP32-H2-Funkmodul an der UART-Buchse hinten (GPIO 43/44,
  UART2; 3,3-V-Regler und Pegelwandler nötig, siehe README), ab Werk aus. Einschalten, anlernen, umbenennen,
  einstellen und entfernen im Browser-Editor (Einstellungen → Zigbee) – das geht jetzt auf allen Panels auch dort.

## 0.2.5 – 2026-11-20

**Neu**
- 🔋 **SmartShunt-Satellit** *(Beta)* – ESP32-C3 Super Mini + INA228 + externer Shunt (50–2000 A): Spannung, Strom,
  Leistung, Ladezustand (Peukert, Ladewirkungsgrad, automatische Vollerkennung), Restzeit, Historie, Alarme;
  eigenes Projekt `shunt/`, ohne Bluetooth-Sensoren. Siehe `docs/smartshunt.md` und `shunt/README.md`
  (Schaltplan, Pinout Super Mini).
- 🔌 **VE.Direct-Ausgabe** am SmartShunt-Satelliten (Text-Protokoll, 19200 Baud, TX/RX-Pins des Super Mini) mit
  einstellbarer Produkt-ID – ab Werk eigene Kennung 0xA38F.
- 🔋 **SmartShunt als Batteriewächter-Kachel** auf allen Panels (Schlüssel `satshunt:<Satellit>`): Spannung, Strom,
  Leistung, Ladezustand, Verbraucht, Restzeit – wie ein Victron SmartShunt (Kachel, Detailfenster, Editor-Liste).

- 🏕️ **Hobby** *(Beta, ungetestet)* – Wohnwagen/Reisemobile von Hobby direkt am Panel: über die **HobbyConnect-Box
  per Bluetooth** oder per **Kabel am LSG (CI-BUS, RS232-Wandler, Hardware-UART und Pins wählbar)**; beide Wege ab Werk
  aus. Lichter schaltbar, Bordbatterie als Batteriewächter-Kachel, Wasser, Temperaturen, Heizung, Kühlschrank, Klima,
  Hauptschalter (nur Kabel); Knopf „Kacheln anlegen“; serieller Befehl `hobby`.

**Verbessert**
- **Editor wie das Panel:** Einstellungen mit **Seitenleiste** (Netzwerk, MQTT, Anzeige, Geräte, Gas/Heizung, Victron,
  Akkus, Power Stations, Sensoren, Fahrzeug, Zigbee, Sicherung, Info) statt Reitern; Satelliten und Zusatzdisplays
  zusammen unter **Geräte**, Hymer und **Hobby** unter **Fahrzeug** (Hobby jetzt auch im Browser einstellbar,
  `/api/hobby`), neue Seite **Zigbee** (Stand, Anlernen, Geräteliste). **Regeln** haben einen eigenen Knopf oben
  neben „Einstellungen“.
- **Editor am Handy:** dieselbe Seite passt sich an schmale Bildschirme an – unten eine Leiste **Geräte · Panel ·
  Einstellungen · Regeln**; Geräte antippen setzt sie aufs Panel bzw. zeigt die Kachel, unter „Panel“ Vorschau, Seiten
  und Kacheln als Liste mit den Eigenschaften darunter, Dialoge als Vollbild. Frei verschieben bleibt dem PC vorbehalten.
- **Rundes Panel (CrowPanel 1,46"):** eigene **Bedienseite** für Dieselheizung, Kühlbox und Power Station (Kachel
  antippen; Drehknopf oder −/+ stellt Stufe/Solltemperatur, Ein/Aus bzw. AC/DC), lange Werte und Namen werden
  kleiner statt abgeschnitten, die Zeile darunter darf zwei Zeilen haben, Meldungen passen in den Kreis.
- README (DE/EN): neuer Abschnitt **Kabelanschlüsse** – LIN-Transceiver (CP Plus, Alde inkl. Master-Widerstand),
  RS232-TTL-Wandler für den Hobby-CI-BUS, Steckerbelegung, Pins je Panel. Englische README: Hobby-Abschnitt ergänzt,
  Hymer-Pfad korrigiert (Einstellungen → Fahrzeug).
- **Eigene Rubriken statt alles unter „Akkus“:** neuer Menüpunkt/Editor-Reiter **„Sensoren“** (Ruuvi, SwitchBot,
  BTHome, Simarine, SuperSense-Tank); **Dieselheizung und Kühlbox** stehen unter **Gas/Heizung** – jeweils mit eigener
  Suche. Bis zu **12** Bluetooth-Geräte (Akkus, Sensoren …) statt 6 auf den großen Panels.
- Einstellungen: linke Leiste scrollt jetzt (feste Zeilenhöhe statt immer kleiner werdender Punkte); „Hymer“ heißt
  jetzt **„Fahrzeug“** (Hymer Connect und Hobby).
- Victron-Edition (Waveshare): kein Hinweis auf das Zigbee-Modul mehr im Programm.

**Behoben**
- GitHub-Build: NimBLE-Arduino fest auf 2.5.2 (neuere Version baut mit diesem Framework nicht).

## 0.2.4 – 2026-11-19

**Neu**
- 🔋 **Akku-Fenster** (Kachel lange drücken): nur die Werte, die der Akku wirklich liefert – Spannung, Strom,
  Leistung, Restzeit, Temperatur, Zyklen, Gesundheit, Kapazität (Rest/Nenn), Zellen min–max mit Δ, Alarmcode,
  Zustand – und alle **Zellen als Kästchen**, höchste orange, niedrigste blau umrandet.
- 🔋 **Zellspannungen** jetzt auch bei JK-BMS, ANT, Eco-Worthy, Renogy-Akku und Vatrer.
- Rundes Panel: je Zelle eine Datenseite. CYD: Akku-Übersicht scrollbar, mit allen Zellen.
- 🔥 **Dieselheizung** *(Beta)* – Vevor/Hcalory (AA55/AA66, auch verschlüsselt), HeaterCC/AirHeater (ABBA):
  Zustand, Stufe/Soll, Innen-/Brennkammertemperatur, Spannung, Fehler; ein/aus, Stufe ±, Temperatur ±.
- 🧊 **Kühlbox** *(Beta)* – Alpicool, IceCube/Plug-in Festivals, Bodega, Brass Monkey: Ist/Soll je Zone, Spannung;
  ein/aus, Soll ±.
- 📡 **BTHome** *(Beta)* – Shelly BLU, Xiaomi mit pvvx-Firmware u. v. a.: Temperatur/Feuchte bzw. Zustand
  (Tür, Bewegung, Nässe, Taster), auch verschlüsselt.
- ⚖️ **Senso4s** *(Beta)* – Gasflaschen-Waage Basic/Plus per Bluetooth (wie Mopeka): Füllstand in % und kg,
  Hinweise (Nullabgleich, Einstellfehler, Batterien leer, Warnungen beim Plus).

**Geändert**
- Im Kachel-Fenster eines Akkus gibt es keine Knöpfe „PIN“ und „Entfernen“ mehr – das geht nur noch über die
  Einstellungen.

## 0.2.3 – 2026-11-19

**Neu**
- 💧 **Simarine STRx-Tanksensoren** *(Beta)* – STR1/STR2/STR3 per Bluetooth-Broadcast, offen oder verschlüsselt
  (AES-CCM) mit dem Schlüssel des Sensors aus der Simarine-App; Füllstand, Inhalt in Litern, Tankart.

**Verbessert**
- PIN-/Passwort-Felder nehmen bis zu 32 Zeichen an (Simarine-Schlüssel).
- GitHub-Build legt die Firmware auch beim Start von Hand nach `release/`.

## 0.2.1 – 2026-11-19

**Neu**
- 🌡️ **Klima-Sensoren** *(Beta)* – **Ruuvi** Tag/Air (Temperatur, Feuchte, Luftdruck, CO₂, Feinstaub, Batterie) und
  **SwitchBot** Meter/Meter Plus/Outdoor Meter (Temperatur, Feuchte, Batterie). Nur Mithören, keine Kopplung.
- 🔋 **CS-BATTERIES** *(Beta)* – JBD-BMS mit Anmeldung: App-Key automatisch, eigenes Passwort im Feld „PIN / Passwort“.
- 🔋 **JBD-Akkus**: Zellspannungen, weitere Dienstvariante FFE0.
- 🐝 **Zigbee direkt** (P4 mit ESP32-H2): Lampen, Steckdosen (mit Leistung, Spannung, Strom, Verbrauch) und Schalter
  als Kacheln; neue Geräte bekommen automatisch eine Kachel. Taster und Fernbedienungen, eigene Gerätenamen.
- 🧩 **Regeln** mit grafischen Bausteinen (Blockly) im Editor, mit Vorlagen (Bewegungslicht, Licht per Taster, Dimmen).
- 📟 **Victron-Display**: Mopeka, SuperSense-Tankmodul *(Beta)*; Edition für das **Waveshare 7"** mit Einstellungen am
  Bildschirm, Shelly und eingebautem MQTT-Broker.
- 🔧 Serielle Befehle `zb refresh`, `zb trace`, `zb diag` zur Fehlersuche am Zigbee-Modul.

**Verbessert**
- Schalten mit festem An/Aus statt Umschalten – Kachel und Lampe laufen nicht mehr auseinander.
- MQTT-Befehle über eigene Sendeaufgabe – kein Hängen der Oberfläche bei schlechtem WLAN.
- Nach Neustart oder Stromausfall fragt das Panel den Zustand der Zigbee-Geräte von selbst neu ab.
- PIN-/Passwort-Felder nehmen auch Buchstaben an.
- Kachel zeigt bei Geräten am Zigbee-Modul „nicht verfügbar“ statt „nicht in Zigbee2MQTT“.

**Behoben**
- Regel-Vorlage „Bewegungslicht“ ließ sich nicht speichern („Ungültiges JSON“).
- Bewegungslicht flackerte (Melder meldet mehrmals je Sekunde).
- Steckdosen mit unvollständigem Treiber lieferten keine Werte.
- Zigbee-Treiberliste: Generator brach an einem Gerät ab.

## 0.2.0 – 2026-11-16

**Neu**
- Satelliten per Knopf einrichten (Bluetooth, verschlüsselt), Zusatzdisplays, eingebauter MQTT-Broker (P4).
- Rundes Panel CrowPanel 1,46" mit Drehknopf und LED-Ring.
- Akkus mit Bluetooth-BMS und Power Stations, Kopplungs-PIN.
- Victron-Display auf Englisch, Web-Flasher.

## Frühere Versionen (0.0.x – 0.1.x)

Panel mit Zigbee2MQTT, Shelly, WLED, Truma LevelControl, Mopeka, Victron (Bluetooth und Cerbo GX), Truma-Heizung,
Alde, Satelliten, Victron-Display für das CYD.
