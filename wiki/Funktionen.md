# Funktionen

## ✨ Funktionen

**Bedienung**
- 💡 **Kacheln** zeigen die echte Lichtfarbe (Farbe, Weißton, Helligkeitsbalken). Tippen schaltet, langes Drücken
  öffnet Helligkeit, Farbtemperatur, Sättigung und Farbrad – jeweils nur, wenn das Gerät es kann.
- 🗂️ **Mehrere Seiten** (Wischen oder Reiter), jede auf Wunsch mit eigenem Hintergrundbild (z. B. Grundriss).
- ✏️ **Web-Editor** unter `http://<panel>/`: Geräte per Drag & Drop anordnen, Größen, Symbole (Wohnen sowie Boot und Technik), Seiten,
  Hintergründe, Namen, Einstellungen, Firmware-Update übers WLAN. Ohne Panel-Verbindung startet er mit Demo-Daten.
- 🔒 **Zugangspasswort** für Editor und Weboberfläche – beim ersten Öffnen wird ein eigenes festgelegt.
- ⌨️ **Einstellungen am Panel** mit deutscher Bildschirmtastatur (QWERTZ, ä ö ü ß).
- 🌍 **Oberfläche auf Deutsch, Englisch, Spanisch oder Französisch** – für jedes Panel fertig im Online-Flasher (Sprache beim Gerät auswählen), weitere Sprachen leicht ergänzbar.
- 🌙 **Ruhezustand**: Abdunkeln, Schwarz (schont das LCD), dunkle Uhr oder hüpfendes Logo (eigenes PNG möglich).
- 💾 **Sicherung auf der SD-Karte**: Layout, Namen, alle Einstellungen, Sensoren, Logo und Hintergründe.
- 🕐 **Uhr von Hand stellen** für den Betrieb ohne Internet; sonst per Internet oder Browser.
- 🔋 **Akkuanzeige** in der Leiste (Ladestand, geschätzt: Akkubetrieb / lädt / USB voll).

**Geräte**
- 🐝 **Zigbee2MQTT** – Lampen und Schalter, auch große Netze
- 🔌 **Shelly** (Gen1 und Gen2+) über denselben Broker
- 🧩 **ESPHome, Tasmota & Co.** *(Beta)* – Geräte mit MQTT-Discovery erscheinen von selbst, wie Satelliten (Sensoren, Schalter, Lampen)
- 🌈 **WLED** über denselben Broker – Ein/Aus, Helligkeit, Farbe
- ⛽ **Truma LevelControl** per Bluetooth – bis zu vier Gasflaschen
- 🛢️ **Mopeka** per Bluetooth – bis zu vier Gas- und Tanksensoren
- ⚖️ **Senso4s** *(von Nutzer getestet)* – Gasflaschen-Waage Basic/Plus per Bluetooth, Füllstand in % und kg
- ⛽ **Gasolina** und **SkyRC PTS01 / Berger Smart Level Gas** *(Beta, ungetestet, ab 0.2.31)* – Ultraschall-Gassensoren
  per Bluetooth, eingerichtet wie Mopeka
- 📐 **SkyRC-Wasserwaage** und **Berger/HY Nivellier-Kreisel**, **Berger/HY Achslast-Waage**, **SkyRC-Batteriewächter**
  *(Beta, ungetestet, ab 0.2.31)* – unter [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth); Wasserwaage und
  Kreisel auch als Sensor der [Wasserwaage](Wasserwaage)
- ☀️ **Victron** per Bluetooth („Instant Readout“) – Solarregler, Batteriemonitor, Ladebooster
- ⚡ **Votronic** *(Beta)* – Batteriecomputer/Smart Shunt, Solarregler, Ladegeräte und Ladebooster per Bluetooth (S-BC) oder Kabel (Display-Link)
- 🔌 **RS485 und Modbus** *(Beta)* – Geräte per Kabel statt Funk: eigene Satelliten (Relais, Dimmer, Sensoren) werden von selbst gefunden, dazu Modbus-Relaisplatinen von Waveshare (P4 und rundes Panel)
- 🔋 **Victron Cerbo GX** (Venus OS) per MQTT – Solar, Netz/Landstrom, Ladegerät, Batterie (SOC) und DC-System
- 🔥 **Truma-Heizung** (Combi/VarioHeat) – über **CP Plus** (LIN-Bus), **iNet X** (Bluetooth) oder die klassische
  **iNet Box** (Bluetooth, *Beta*)
- ♨️ **Alde-Warmwasserheizung** (Compact 3020, 3030, 3030 Plus) über den LIN-Bus
- 🔋 **Akkus mit Bluetooth-BMS** – Super B, Power Quarry/Shentec, Daly/Bulltron, JBD/Xiaoxiang, CS-BATTERIES *(Beta)*,
  JK-BMS, LiTime/Redodo/PowerQueen, Renogy, Eco-Worthy, ANT, Vatrer, Berger *(Beta, ab 0.2.31)*: Ladezustand, Spannung, Strom, Temperatur, Zellen –
  nur lesen; Kopplungs-PIN bzw. Passwort aus der Hersteller-App möglich; dazu **Liontron mit EKOcast** *(Beta)*,
  **Akkus am CAN-Bus** (Pylontech/SMA/Victron-Protokoll, *Beta*) und **am RS485-Kabel** (JBD, Daly, JK, *Beta*)
- ⚡ **Power Stations** per Bluetooth – Bluetti, Allpowers, Anker SOLIX, EcoFlow, BrightEMS (Fossibot, AFERIY, Sydpower): Ladestand, Leistung, AC-/DC-Ausgang schalten
- 💧 **SuperSense-Tankmodul** *(Beta)* – bis zu vier Tanksensoren per Bluetooth
- 💧 **Simarine STRx** *(STR1 getestet, STR2/STR3 Beta)* – Tanksensoren STR1/STR2/STR3 per Bluetooth-Broadcast, offen oder verschlüsselt
- 📐 **[Wasserwaage](Wasserwaage)** *(mit MPU-6050 getestet, Ruuvi Beta)* – Wohnwagen (Seite und Stützrad in cm) oder Reisemobil (Keilhöhe je Rad), Sensor: Satellit
  mit MPU-6050 oder Ruuvi Tag; Nullpunkt und Einbaulage nur im Editor, mit Assistent
- 🔊 **Ton & Musik** *(Beta, nur P4)* – Warn- und Hinweistöne und Ansagen per Regel über den Lautsprecher-Anschluss;
  MP3-Musik von der SD-Karte gibt es als **Gimmick** obendrauf
- 🌡️ **Klima-Sensoren** *(Beta)* – **Ruuvi** Tag/Air und **SwitchBot** Meter/Meter Plus/Outdoor Meter: Temperatur,
  Luftfeuchte, Luftdruck, beim Ruuvi Air auch CO₂ und Feinstaub; das Panel hört nur mit, keine Kopplung
- 🔥 **Dieselheizung** *(Beta)* – Vevor/Hcalory, HeaterCC/AirHeater: anzeigen und bedienen (ein/aus, Stufe, Temperatur)
- 🧊 **Kühlbox** *(Beta)* – Alpicool, IceCube/Plug-in Festivals, Bodega u. a.: anzeigen und bedienen (ein/aus, Soll je Zone)
- 📡 **BTHome** *(Beta)* – Shelly BLU (Tür, Bewegung, Taster, H&T), Xiaomi mit pvvx-Firmware u. v. a., auch verschlüsselt
- 🐝 **Zigbee direkt** *(Beta, P4 und rundes Panel)* – mit dem ESP32-H2-Funkmodul ganz ohne Zigbee2MQTT: Geräte anlernen,
  Lampen, Steckdosen (mit Leistung und Verbrauch), Schalter und Sensoren als Kacheln; beim P4 lässt sich das Modul
  auf **Bluetooth-Funkteil umschalten** (gleiche Firmware)
- 📲 **App „S.O.C. Live“** *(Beta, Android)* – das Panel aufs Handy, Tailscale eingebaut: Kacheln wie am Panel, antippen schaltet bzw. zeigt alle Werte
- 📱 **Live-Ansicht** – das Panel im Browser bzw. am Handy bedienen (`/live`), mit Passwort
- 🔐 **Tailscale** *(Beta, P4 und rundes Panel)* – Editor und Weboberfläche von unterwegs, ohne offenen Port und ohne
  Cloud: Panel per Link-Anmeldung ins eigene Tailnet
- 🧩 **[Regeln](Regeln)** *(Beta, P4, rundes Panel, Freenove 2,8")* – Automationen mit grafischen Bausteinen (Blockly) im
  Editor, z. B. Bewegungslicht, Licht per Taster, Dimmen per Taster, Akku-Warnung
- 🔘 **Virtuelle Schalter** *(Beta)* – Schalter ohne Gerät (z. B. „Nachtmodus“) für Kacheln, Regeln und Home Assistant
- 📱 **Nachrichten aufs Handy über ntfy** (am CrowPanel P4 getestet) – kostenlose App ohne Konto; was gemeldet wird,
  legen die [Regeln](Regeln#nachrichten-aufs-handy-ntfy) fest (Wiederholsperre, Nachtruhe)
- 🚽 **Thetford iNDUS** *(Beta, ungetestet)* – Grau-/Schwarzwasser, Kartuschen und Meldungen per Bluetooth, siehe [Sensoren](Sensoren)

**Drei Betriebsarten**

| Modus | Beschreibung |
|---|---|
| Netzwerk | Panel und Hub im Camp-WLAN |
| Router | Panel öffnet ein eigenes WLAN mit DHCP; der SMHUB Nano bucht sich ein, das Panel findet den Broker automatisch |
| Kombi | Eigenes WLAN für den Hub **und** Camp-WLAN, mit Internet-Weiterleitung (NAT) |
