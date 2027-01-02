# 📋 Unterstützte Geräte und Hersteller

Alle Geräte, die Simple Open Camper anzeigen oder bedienen kann – nach Bereich, mit Hersteller und **Weg**
(wie das Panel mit dem Gerät spricht). Stand 0.2.31.

**Stand:** *freigegeben* = ohne Beta-Kennzeichnung · *getestet* = an echter Hardware geprüft · *Beta* = eingebaut,
Rückmeldungen willkommen · *Beta, ungetestet* = nach Protokoll gebaut, noch an keinem Gerät geprüft · *Beta, ungetestet, unklar* = wird
erkannt, die Bedeutung der Werte ist aber noch nicht sicher – kann funktionieren oder braucht ein Debug-Log
(einschalten, Gerät hinzufügen, Log schicken; siehe [Fehlersuche](Fehlersuche)). Ein Gerät fehlt? → [Geräte ohne Unterstützung](Nicht-unterstuetzte-Geraete).

**Wege:**
- **BT mithören** – Bluetooth, das Gerät sendet offen, keine Verbindung (Hersteller-App bleibt nutzbar)
- **BT Verbindung** – Bluetooth mit Verbindung (Hersteller-App vorher schließen)
- **LIN / CI-BUS / RS485 / CAN / UART** – Kabel am Panel bzw. an einem [Satelliten](Satelliten), siehe
  [Kabelanschlüsse](Kabelanschluesse)
- **WLAN / MQTT** – über das Netzwerk · **Zigbee** – Zigbee2MQTT oder Funkmodul · **IR** – Infrarot über den IR-Satelliten

## ⛽ Gas und Tanks

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| Truma | LevelControl (Gasflaschen, bis 4) | BT Verbindung (kurz) | freigegeben | [Truma LevelControl](Gas-Truma-LevelControl) |
| Mopeka | Pro Check, Pro Plus, Pro Universal, H2O, Pro-200, TD40/TD200, Check Standard/XL, Lippert BottleCheck | BT mithören | freigegeben | [Mopeka](Gas-Mopeka) |
| Senso4s | Basic, Plus (Gasflaschen-Waage) | BT mithören | von Nutzer getestet | [Senso4s](Gas-Senso4s) |
| Gasolina | GSO-GCio4 (Gaso-1) | BT mithören | Beta, ungetestet | [Gasolina](Gas-Gasolina) |
| SkyRC / Berger | PTS01 (Berger Smart Level Gas) | BT mithören | Beta, ungetestet | [SkyRC PTS01](Gas-SkyRC-PTS01) |
| Rotarex | DIMES (SRG-1-WAVE, LPG-Flasche) | BT mithören | Beta, ungetestet | [Rotarex DIMES](Gas-Rotarex-DIMES) |
| Simarine | STR1, STR2, STR3 (Tanksensoren) | BT mithören | STR1 getestet, STR2/3 Beta | [Simarine](Gas-Simarine) |
| AquaMeter | Wasserzähler mit Tankinhalt | BT kurz verbinden | Beta, ungetestet | [AquaMeter](Gas-AquaMeter) |
| Garnet | SeeLevel II 709-BT/BTP3/BTP7 | BT mithören | Beta, ungetestet | [SeeLevel](Gas-SeeLevel) |
| comworks | SuperSense-Tankmodul (SSBT) | BT Verbindung | Beta, ungetestet, nur Victron-Edition | – |
| Victron | Tanks am Cerbo GX | WLAN / MQTT | freigegeben | [Cerbo GX](Victron-Cerbo-GX) |
| – | Edelstahl-Tanksonden, XKC-Y25 | Kabel am Satelliten | XKC-Y25 Beta | [Tanksonden](Satelliten-Tanksonden) |

## 🔥 Heizung und Klima

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| Truma | Combi/VarioHeat über CP Plus | LIN | Beta (Anmeldung und Bedienung getestet) | [CP Plus am LIN-Bus](Truma-CP-Plus-LIN) |
| Truma | Combi ohne CP Plus | LIN | Beta, ungetestet | [Combi direkt](Truma-Combi-direkt) |
| Truma | Trumatic C 3402, C 4002, C 6002 (EH) – analoges Bedienteil ersetzen | Kabel am Bedienteil (Satellit) | Beta, ungetestet | [Trumatic C](Heizung-Trumatic-C) |
| Truma | iNet Box · iNet X | BT Verbindung | iNet Box Beta, iNet X freigegeben | [iNet Box](Truma-iNet-Box), [iNet X](Truma-iNet-X) |
| Truma | Aventa / Saphir (Klima) | über CP Plus (LIN) · Aventa 2. Gen. auch BT · Saphir auch IR | Beta | [Klimaanlage](Klimaanlage) |
| Alde | Compact 3020, 3030, 3030 Plus | LIN | Beta | [Alde](Heizung-Alde) |
| Vevor, Hcalory, HeaterCC, Booyood (Nordkapp) u. a. | Dieselheizungen (AirHeaterBLE, MVP2, Booyood V1–V2.1) | BT Verbindung | Nordkapp Air getestet, andere Beta | [Dieselheizung](Heizung-Diesel) |
| Autoterm / Planar | Air 2D, 4D | UART (5 V) oder BT-Adapter (Autoterm Connect 2) | Beta, ungetestet | [Autoterm](Heizung-Autoterm) |
| Webasto | Thermo Top, Air Top | W-Bus (Kabel) | Beta, ungetestet | [Webasto](Heizung-Webasto) |
| Dometic | FreshJet (FJX, FJZ, 1700 …) | BT Verbindung | Beta, ungetestet | [Klimaanlage](Klimaanlage) |
| Gree, auch unter anderen Marken (z. B. Berger) | Klimaanlagen mit WLAN (App „Gree+“) | WLAN, lokal | Beta, mit Berger Arktar Roof 3600 getestet | [Klimaanlage](Klimaanlage) |
| Airxcel | MaxxFan Deluxe (Dachlüfter) | IR | Beta, ungetestet | [IR-Satellit](Satelliten-IR) |

## 🔋 Akkus (BMS)

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| ANT | ANT-BMS | BT Verbindung | Beta, ungetestet | [ANT](Akku-ANT) |
| Berger | Berger LFP (JBD) · Berger (ASCII) | BT Verbindung | Beta, ungetestet | [Berger](Akku-Berger) |
| CREABEST | Lithium-Akkus (laufen als Power Quarry / Shentec) | BT Verbindung | von Nutzer getestet | [Power Quarry](Akku-Power-Quarry) |
| CS-BATTERIES | Smart Connect | BT Verbindung mit Anmeldung | Beta, ungetestet | [CS-BATTERIES](Akku-CS-BATTERIES) |
| Daly / Bulltron | Daly-BMS | BT Verbindung · RS485 | Teststand offen | [Daly / Bulltron](Akku-Daly-Bulltron) |
| Eco-Worthy (DCHOUSE) | Eco-Worthy-BMS | BT Verbindung | Beta, ungetestet | [Eco-Worthy](Akku-Eco-Worthy) |
| JBD / Xiaoxiang | JBD-BMS (in vielen Marken) | BT Verbindung · RS485 | von Nutzer getestet (Supervolt Polar) | [JBD](Akku-JBD) |
| JK | JK-BMS | BT Verbindung · RS485 | Teststand offen | [JK-BMS](Akku-JK) |
| LiTime, Redodo, PowerQueen | LiTime-BMS | BT Verbindung | von Nutzer getestet (Redodo, LiTime) | [LiTime](Akku-LiTime) |
| Liontron | EKOcast (neu) · ältere (JBD) | BT mithören · BT Verbindung | Beta, ungetestet | [Liontron](Akku-Liontron) |
| Offgridtec (Topband) | Akkus mit App „Offgridtec Akku Viewer“ | BT Verbindung (von Hand zuordnen) | Beta, ungetestet | [Offgridtec](Akku-Offgridtec) |
| Overkill Solar | BMS und Akkus (JBD) | BT Verbindung | Teststand offen | [JBD](Akku-JBD) |
| Power Quarry / Shentec | CBT-BMS (binär und ASCII) | BT Verbindung | VB037 und CREABEST getestet, andere Beta | [Power Quarry](Akku-Power-Quarry) |
| PowerBoozt / Wattstunde Nova | Akkus „BT-Battery“ | BT Verbindung | PowerBoozt getestet (200 Ah), Nova Beta | [PowerBoozt](Akku-PowerBoozt) |
| KA Solar (KickAss) | MPPT-Laderegler mit App „KA Solar“ (20 A, 40 A, In-Line) | BT Verbindung (von Hand zuordnen), Last schaltbar | Beta, ungetestet | [KA Solar](Akku-KA-Solar) |
| Renogy | Akkus (auch „Pro“), BT-1/BT-2, Laderegler Rover/Wanderer/Adventurer (auch mit eigenem BT), DC-DC-Lader, Wechselrichter, Smart Shunt 300/500 | BT Verbindung | DC-DC-Lader (MPPT), Smart Shunt, LiFePO4-Akkus getestet; Rest Beta | [Renogy](Akku-Renogy) |
| SmartBat | Akkus „SmartBat-A/B…“ (App „LiFePO4 Power“), u. a. Offgridtec | BT Verbindung | von Nutzer getestet | [SmartBat](Akku-SmartBat) |
| Super B | Epsilon u. a. | BT Verbindung mit Kopplung | Beta, ungetestet | [Super B](Akku-Super-B) |
| Supervolt | Polar (JBD) | BT Verbindung | von Nutzer getestet | [JBD](Akku-JBD) |
| Vatrer | Vatrer-Akkus | BT Verbindung | Beta, ungetestet | [Vatrer](Akku-Vatrer) |
| WattCycle | Akkus „WT…“/„XDZN…“ (App „WattCycle“) | BT Verbindung | von Nutzer getestet | [WattCycle](Akku-WattCycle) |
| Wattstunde (Topband) | Akkus mit App „WATTSTUNDE“ (nicht Nova) | BT Verbindung (von Hand zuordnen) | Beta, ungetestet | [Wattstunde](Akku-Wattstunde) |
| alle (Pylontech-/SMA-/Victron-Protokoll) | Akkus am CAN-Bus | CAN | Beta, ungetestet | [Akku am CAN-Bus](Akku-CAN-Bus) |
| Victron | Smart Lithium | BT mithören | freigegeben | [Victron per Bluetooth](Victron-Bluetooth) |

## ⚡ Strom, Solar, Laden

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| Victron | SmartSolar MPPT, SmartShunt/BMV, Orion Smart/XS, Phoenix Inverter Smart, Blue Smart/Phoenix Smart Charger, Smart BatteryProtect, SolarSense 750 | BT mithören (Orion: auch schalten) | freigegeben (Orion schalten, Phoenix und SolarSense: Beta) | [Victron per Bluetooth](Victron-Bluetooth) |
| Victron | Cerbo GX mit MultiPlus/Quattro, Solar, Ladegeräte, Relais | WLAN / MQTT | freigegeben | [Cerbo GX](Victron-Cerbo-GX) |
| Votronic | Batteriecomputer, Smart Shunt, Solarregler SR/MPP, Ladegeräte VBCS/VAC, Ladebooster VCC | BT Verbindung (S-BC) · Kabel (Display-Link) | Beta, ungetestet | [Votronic](Votronic) |
| EPEVER | Tracer (MPPT), iPower (Wechselrichter) | RS485 (Modbus) | Beta, ungetestet | [Solar/Wechselrichter](Solar-Modbus) |
| SRNE, SunGoldPower, PowMr | Wechselrichter-Lader | RS485 (Modbus) | Beta, ungetestet | [Solar/Wechselrichter](Solar-Modbus) |
| Xantrex | Freedom X / XC | BT Verbindung | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| Junctek | KG-F / KH-F (Batteriewächter) | BT Verbindung | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| SkyRC | BatterySense, BatMonitor, BVM02, BVM48, CarCell | BT Verbindung | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| – | BM2 (Starterbatterie) | BT mithören | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |

## 🔌 Power Stations

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| Allpowers | Power Stations | BT Verbindung | Beta, ungetestet | [Allpowers](PS-Allpowers) |
| Anker | SOLIX C300, C800, C1000 (auch Gen 2), F2600, F3800 | BT Verbindung | Beta, ungetestet | [Anker SOLIX](PS-Anker-SOLIX) |
| Bluetti | Power Stations | BT Verbindung | Beta, ungetestet | [Bluetti](PS-Bluetti) |
| Fossibot, AFERIY, Sydpower, ABOK | App „BrightEMS“ | BT Verbindung | Beta, ungetestet | [BrightEMS](PS-BrightEMS) |
| EcoFlow | Delta 2, River 2, River 3, Delta 3 | BT Verbindung mit Anmeldung | Beta, ungetestet | [EcoFlow](PS-EcoFlow) |
| Renogy | Renogy 500 (am BT-1/BT-2), PEX | BT Verbindung | Renogy 500 getestet, PEX Beta | [Renogy](PS-Renogy) |

## 🌡️ Sensoren, Wasserwaage, Waage

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| Ruuvi | Ruuvi Tag, Ruuvi Air | BT mithören | Beta, ungetestet | [Ruuvi und SwitchBot](Sensor-Ruuvi-SwitchBot) |
| SwitchBot | Meter, Meter Plus, Outdoor Meter | BT mithören | Beta, ungetestet | [Ruuvi und SwitchBot](Sensor-Ruuvi-SwitchBot) |
| Shelly, Xiaomi (pvvx/ATC) u. v. a. | BTHome v2 (Shelly BLU Tür/Bewegung/Taster/H&T …) | BT mithören | Beta, ungetestet | [BTHome](Sensor-BTHome) |
| Govee | H5072, H5075, H5074, H5179, H5101, H5102, H5177 | BT mithören | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| Inkbird | IBS-TH, IBS-TH2, ITH-11-B/13-B/21-B | BT mithören | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| Xiaomi | Original-Firmware mit Bindkey (LYWSD03MMC, MJWSD05MMC …) | BT mithören | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| Thetford | iNDUS (Toilette, Grau-/Schwarzwasser) | BT Verbindung (kurz) | Beta, ungetestet | [Thetford iNDUS](Sensor-Thetford-iNDUS) |
| LevelMate | LevelMate Pro | BT Verbindung | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| SkyRC / Berger | RVLevel, RVbalance (Wasserwaage) | BT Verbindung | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth), [Wasserwaage](Wasserwaage) |
| HY / Berger | Nivellier-Kreisel (RVLeveler, HY_EasyLevel) · Achslast-Waage (Berger Smart Scale) | BT Verbindung | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| WitMotion | WT901BLECL, BWT901BLECL5.0, WT9011DCL (Neigungssensor, Wasserwaage) | BT Verbindung | Beta, ungetestet | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth), [Wasserwaage](Wasserwaage) |
| HY / Berger | Reifendrucksensor (nur Rohwerte) | BT mithören | Beta, ungetestet, unklar | [Weitere Bluetooth-Geräte](Sensor-Weitere-Bluetooth) |
| – | MPU-6050 (Wasserwaage), DS18B20, Analog, Kontakte | Kabel am Satelliten | MPU-6050 getestet | [Satelliten: Anschließen](Satelliten-Anschliessen) |

## 🧊 Kühlboxen

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| Alpicool, IceCube / Plug-in Festivals, Bodega, Brass Monkey u. a. | Kompressor-Kühlboxen (Alpicool-Protokoll) | BT Verbindung | Beta, ungetestet | [Kühlbox](Kuehlbox) |
| Truma | Cooler C44, C69 | BT Verbindung | Beta, ungetestet | [Kühlbox](Kuehlbox) |
| Dometic | CFX3, CFX5 | BT Verbindung (Kopplung) | Beta, ungetestet | [Kühlbox](Kuehlbox) |
| Engel | MT35, MT45 | BT Verbindung | Beta, ungetestet | [Kühlbox](Kuehlbox) |
| Iceco | Kompressor-Kühlboxen mit BT | BT Verbindung | Beta, ungetestet | [Kühlbox](Kuehlbox) |
| Dometic | Kühlschrank RC10 / RCL10.4 (Kompressor, schalten mit Freigabe), RM / RML 10.4T (nur lesen) | CI-BUS (LIN) | Beta, ungetestet | [Kühlbox](Kuehlbox) |
| Thetford | Kühlschrank N3000 / N4000 / T2000 am CI-BUS (nur lesen) | CI-BUS (LIN) | Beta, ungetestet | [Kühlbox](Kuehlbox) |

## 🚐 Fahrzeug und Bordtechnik

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| Hymer, Bürstner, Dethleffs, Eriba, LMC, Carado … | Hymer Connect (SCU) | BT Verbindung | Beta, ungetestet | [Hymer Connect](Fahrzeug-Hymer) |
| Hobby | HobbyConnect-Box · CI-BUS | BT Verbindung · CI-BUS | Beta, ungetestet | [Hobby](Fahrzeug-Hobby) |
| Nordelettronica | NE185, NE355 (E-Block) | RS485 | Beta, ungetestet | [Nordelettronica](E-Block-Nordelettronica) |
| CBE | DS-300 (E-Block, statt Bedienteil PC-100/PC-200/PC220) | I²C, nur P4 | Beta, ungetestet | [CBE DS-300](E-Block-CBE-DS300) |
| CARAWATER | ISP 10/15/20 (Wasserpumpe) | BT Verbindung | Beta, ungetestet | [CARAWATER](Wasserpumpe-CARAWATER) |
| Lippert | OneControl (WLAN-Gateway) | WLAN | Beta, ungetestet | [Lippert OneControl](Fahrzeug-Lippert-OneControl) |
| – | RV-C (Wohnmobil-CAN) | CAN | Beta, ungetestet | [RV-C](Fahrzeug-RV-C) |
| – | NMEA 2000 (Boote: Plotter, Tanks, Motoren, Wind, Tiefe) | CAN, nur Boots-Edition (P4) | Beta, ungetestet | [NMEA 2000](NMEA2000-Boote) |
| Starlink | Schüssel (lokal, ohne Cloud) | WLAN | Beta, ungetestet | [Starlink](Fahrzeug-Starlink) |
| u-blox u. a. | GPS-Module NEO-6M, NEO-7M, NEO-M8N, ATGM336H (NMEA) | Kabel (UART) | Beta, ungetestet | [GPS-Empfänger](Fahrzeug-GPS) |
| VW, Ford, PSA, Mercedes, Toyota, Hyundai/Kia u. a. | Basisfahrzeug: Türen, Zündung, Motor, Werte (Signale aus opendbc + Mitschnitt-Assistent) | CAN, nur mitlesen | Beta, ungetestet | [Fahrzeug-CAN](Fahrzeug-CAN) |
| Open-Meteo | Wetter (jetzt + 7 Tage, ganze Seite und Werte) | Internet | getestet | [Wetter](Fahrzeug-Wetter) |

## 💡 Licht, Schalter, Smart Home

| Hersteller | Geräte | Weg | Stand | Seite |
|---|---|---|---|---|
| alle Zigbee-Hersteller | Lampen, Schalter, Steckdosen, Sensoren über Zigbee2MQTT | Zigbee (über MQTT) | freigegeben | [MQTT](MQTT) |
| alle Zigbee-Hersteller | dasselbe ohne Zigbee2MQTT, mit ESP32-H2-Funkmodul (P4, rundes Panel) | Zigbee direkt | Beta, ungetestet | [Zigbee](Zigbee) |
| Shelly | Gen1, Gen2+ | WLAN / MQTT | freigegeben | [MQTT](MQTT) |
| Shelly | Gen2, Gen3, Gen4 | BT Verbindung | Beta, ungetestet | [Shelly (BT)](Shelly-Bluetooth) |
| iPixel Color (No-Name) | LED-Pixelanzeigen 16×16 … 640×64 (Lauftext, GIF, Bilder) | BT Verbindung | Beta, ungetestet | [LED-Anzeigen](LED-Anzeige-iPixel) |
| ESPHome, Tasmota, OpenMQTTGateway | Geräte mit Home-Assistant-Discovery | WLAN / MQTT | Beta | [ESPHome, Tasmota & Co.](ESPHome-Tasmota) |
| WLED | LED-Streifen | WLAN / MQTT | freigegeben | [WLED](WLED) |
| Waveshare | Modbus RTU Relay (8/16/32 Kanäle) | RS485 | Beta | [RS485 und Modbus](RS485) |
| Simple Open Camper | Satelliten (Relais, Dimmer, Sensoren, IR) | WLAN · Bluetooth · RS485 | freigegeben | [Satelliten](Satelliten) |
| Home Assistant | Geräte und Werte in beide Richtungen | WLAN / MQTT | Beta | [Home Assistant](Home-Assistant) |

---

← Zurück zur [Startseite](Home)
