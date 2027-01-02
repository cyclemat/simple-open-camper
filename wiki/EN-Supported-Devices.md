# 📋 Supported devices and manufacturers

Every device Simple Open Camper can show or control – by area, with manufacturer and **link** (how the panel talks to
the device). Status 0.2.31.

**Status:** *released* = no beta label · *tested* = checked on real hardware · *beta* = built in, feedback welcome ·
*beta, untested* = built from the protocol, not yet checked on any device · *beta, untested, unclear* = detected,
but the meaning of the values is not certain yet – may work or needs a debug log (turn it on, add the device, send
the log; see [Troubleshooting](EN-Troubleshooting)). Device missing? →
[Unsupported devices](EN-Unsupported-Devices).

**Links:**
- **BT listen** – Bluetooth, the device broadcasts openly, no connection (vendor app keeps working)
- **BT connection** – Bluetooth with a connection (close the vendor app first)
- **LIN / CI-BUS / RS485 / CAN / UART** – cable at the panel or at a [satellite](EN-Satellites), see
  [Kabelanschlüsse](Kabelanschluesse) (German)
- **Wi-Fi / MQTT** – over the network · **Zigbee** – Zigbee2MQTT or radio module · **IR** – infrared via the IR satellite

## ⛽ Gas and tanks

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| Truma | LevelControl (gas cylinders, up to 4) | BT connection (short) | released | [Truma LevelControl](EN-Gas-Truma-LevelControl) |
| Mopeka | Pro Check, Pro Plus, Pro Universal, H2O, Pro-200, TD40/TD200, Check Standard/XL, Lippert BottleCheck | BT listen | released | [Mopeka](EN-Gas-Mopeka) |
| Senso4s | Basic, Plus (cylinder scale) | BT listen | tested by a user | [Senso4s](EN-Gas-Senso4s) |
| Gasolina | GSO-GCio4 (Gaso-1) | BT listen | beta, untested | [Gasolina](EN-Gas-Gasolina) |
| SkyRC / Berger | PTS01 (Berger Smart Level Gas) | BT listen | beta, untested | [SkyRC PTS01](EN-Gas-SkyRC-PTS01) |
| Rotarex | DIMES (SRG-1-WAVE, LPG cylinder) | BT listen | beta, untested | [Rotarex DIMES](EN-Gas-Rotarex-DIMES) |
| Simarine | STR1, STR2, STR3 (tank sensors) | BT listen | STR1 tested, STR2/3 beta | [Simarine](EN-Gas-Simarine) |
| AquaMeter | water meter with tank contents | BT short connections | beta, untested | [AquaMeter](EN-Gas-AquaMeter) |
| Garnet | SeeLevel II 709-BT/BTP3/BTP7 | BT listen | beta, untested | [SeeLevel](EN-Gas-SeeLevel) |
| comworks | SuperSense tank module (SSBT) | BT connection | beta, untested, Victron edition only | – |
| Victron | tanks on the Cerbo GX | Wi-Fi / MQTT | released | [Cerbo GX](EN-Victron-Cerbo-GX) |
| – | stainless tank probes, XKC-Y25 | cable at a satellite | XKC-Y25 beta | [Tank probes](EN-Satellite-Tank-Probes) |

## 🔥 Heating and air conditioning

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| Truma | Combi/VarioHeat via CP Plus | LIN | beta (login and control tested) | [CP Plus on the LIN bus](EN-Truma-CP-Plus-LIN) |
| Truma | Combi without CP Plus | LIN | beta, untested | [Combi direct](EN-Truma-Combi-Direct) |
| Truma | Trumatic C 3402, C 4002, C 6002 (EH) – replace analogue control panel | cable at the control panel (satellite) | beta, untested | [Trumatic C](EN-Heater-Trumatic-C) |
| Truma | iNet Box · iNet X | BT connection | iNet Box beta, iNet X released | [iNet Box](EN-Truma-iNet-Box), [iNet X](EN-Truma-iNet-X) |
| Truma | Aventa / Saphir (air con) | via CP Plus (LIN) · Aventa 2nd gen. also BT · Saphir also IR | beta | [Air conditioning](EN-Air-Conditioning) |
| Alde | Compact 3020, 3030, 3030 Plus | LIN | beta | [Alde](EN-Heater-Alde) |
| Vevor, Hcalory, HeaterCC, Booyood (Nordkapp) and others | diesel heaters (AirHeaterBLE, MVP2, Booyood V1–V2.1) | BT connection | Nordkapp Air tested, others beta | [Diesel heater](EN-Heater-Diesel) |
| Autoterm / Planar | Air 2D, 4D | UART (5 V) or BT adapter (Autoterm Connect 2) | beta, untested | [Autoterm](EN-Heater-Autoterm) |
| Webasto | Thermo Top, Air Top | W-Bus (cable) | beta, untested | [Webasto](EN-Heater-Webasto) |
| Dometic | FreshJet (FJX, FJZ, 1700 …) | BT connection | beta, untested | [Air conditioning](EN-Air-Conditioning) |
| Gree, also rebranded (e.g. Berger) | air conditioners with Wi-Fi ("Gree+" app) | Wi-Fi, local | beta, tested with Berger Arktar Roof 3600 | [Air conditioning](EN-Air-Conditioning) |
| Airxcel | MaxxFan Deluxe (roof fan) | IR | beta, untested | [IR satellite](EN-Satellite-IR) |

## 🔋 Batteries (BMS)

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| ANT | ANT BMS | BT connection | beta, untested | [ANT](EN-Battery-ANT) |
| Berger | Berger LFP (JBD) · Berger (ASCII) | BT connection | beta, untested | [Berger](EN-Battery-Berger) |
| CREABEST | lithium batteries (run as Power Quarry / Shentec) | BT connection | tested by a user | [Power Quarry](EN-Battery-Power-Quarry) |
| CS-BATTERIES | Smart Connect | BT connection with login | beta, untested | [CS-BATTERIES](EN-Battery-CS-BATTERIES) |
| Daly / Bulltron | Daly BMS | BT connection · RS485 | test status open | [Daly / Bulltron](EN-Battery-Daly-Bulltron) |
| Eco-Worthy (DCHOUSE) | Eco-Worthy BMS | BT connection | beta, untested | [Eco-Worthy](EN-Battery-Eco-Worthy) |
| JBD / Xiaoxiang | JBD BMS (inside many brands) | BT connection · RS485 | tested by a user (Supervolt Polar) | [JBD](EN-Battery-JBD) |
| JK | JK BMS | BT connection · RS485 | test status open | [JK BMS](EN-Battery-JK) |
| LiTime, Redodo, PowerQueen | LiTime BMS | BT connection | tested by a user (Redodo, LiTime) | [LiTime](EN-Battery-LiTime) |
| Liontron | EKOcast (new) · older (JBD) | BT listen · BT connection | beta, untested | [Liontron](EN-Battery-Liontron) |
| Offgridtec (Topband) | batteries with the "Offgridtec Akku Viewer" app | BT connection (assign by hand) | beta, untested | [Offgridtec](EN-Battery-Offgridtec) |
| Overkill Solar | BMS and batteries (JBD) | BT connection | test status open | [JBD](EN-Battery-JBD) |
| Power Quarry / Shentec | CBT BMS (binary and ASCII) | BT connection | VB037 and CREABEST tested, others beta | [Power Quarry](EN-Battery-Power-Quarry) |
| PowerBoozt / Wattstunde Nova | "BT-Battery" batteries | BT connection | PowerBoozt tested (200 Ah), Nova beta | [PowerBoozt](EN-Battery-PowerBoozt) |
| KA Solar (KickAss) | MPPT charge controllers with the "KA Solar" app (20 A, 40 A, in-line) | BT connection (assign by hand), load switchable | beta, untested | [KA Solar](EN-Battery-KA-Solar) |
| Renogy | batteries (also "Pro"), BT-1/BT-2, charge controllers Rover/Wanderer/Adventurer (also with built-in BT), DC-DC chargers, inverters, Smart Shunt 300/500 | BT connection | DC-DC charger (MPPT), Smart Shunt, LiFePO4 batteries tested; rest beta | [Renogy](EN-Battery-Renogy) |
| SmartBat | batteries "SmartBat-A/B…" ("LiFePO4 Power" app), incl. Offgridtec | BT connection | tested by a user | [SmartBat](EN-Battery-SmartBat) |
| Super B | Epsilon and others | BT connection with pairing | beta, untested | [Super B](EN-Battery-Super-B) |
| Supervolt | Polar (JBD) | BT connection | tested by a user | [JBD](EN-Battery-JBD) |
| Vatrer | Vatrer batteries | BT connection | beta, untested | [Vatrer](EN-Battery-Vatrer) |
| WattCycle | batteries "WT…"/"XDZN…" ("WattCycle" app) | BT connection | tested by a user | [WattCycle](EN-Battery-WattCycle) |
| Wattstunde (Topband) | batteries with the "WATTSTUNDE" app (not Nova) | BT connection (assign by hand) | beta, untested | [Wattstunde](EN-Battery-Wattstunde) |
| all (Pylontech/SMA/Victron protocol) | batteries on the CAN bus | CAN | beta, untested | [Battery on the CAN bus](EN-Battery-CAN-Bus) |
| Victron | Smart Lithium | BT listen | released | [Victron via Bluetooth](EN-Victron-Bluetooth) |

## ⚡ Power, solar, charging

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| Victron | SmartSolar MPPT, SmartShunt/BMV, Orion Smart/XS, Phoenix Inverter Smart, Blue Smart/Phoenix Smart Charger, Smart BatteryProtect, SolarSense 750 | BT listen (Orion: also switching) | released (Orion switching, Phoenix and SolarSense: beta) | [Victron via Bluetooth](EN-Victron-Bluetooth) |
| Victron | Cerbo GX with MultiPlus/Quattro, solar, chargers, relays | Wi-Fi / MQTT | released | [Cerbo GX](EN-Victron-Cerbo-GX) |
| Votronic | battery computer, Smart Shunt, solar controllers SR/MPP, chargers VBCS/VAC, boosters VCC | BT connection (S-BC) · cable (display link) | beta, untested | [Votronic](EN-Votronic) |
| EPEVER | Tracer (MPPT), iPower (inverter) | RS485 (Modbus) | beta, untested | [Solar/inverter](EN-Solar-Modbus) |
| SRNE, SunGoldPower, PowMr | inverter-chargers | RS485 (Modbus) | beta, untested | [Solar/inverter](EN-Solar-Modbus) |
| Xantrex | Freedom X / XC | BT connection | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| Junctek | KG-F / KH-F (battery monitor) | BT connection | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| SkyRC | BatterySense, BatMonitor, BVM02, BVM48, CarCell | BT connection | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| – | BM2 (starter battery) | BT listen | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |

## 🔌 Power stations

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| Allpowers | power stations | BT connection | beta, untested | [Allpowers](EN-PS-Allpowers) |
| Anker | SOLIX C300, C800, C1000 (also Gen 2), F2600, F3800 | BT connection | beta, untested | [Anker SOLIX](EN-PS-Anker-SOLIX) |
| Bluetti | power stations | BT connection | beta, untested | [Bluetti](EN-PS-Bluetti) |
| Fossibot, AFERIY, Sydpower, ABOK | "BrightEMS" app | BT connection | beta, untested | [BrightEMS](EN-PS-BrightEMS) |
| EcoFlow | Delta 2, River 2, River 3, Delta 3 | BT connection with login | beta, untested | [EcoFlow](EN-PS-EcoFlow) |
| Renogy | Renogy 500 (on BT-1/BT-2), PEX | BT connection | Renogy 500 tested, PEX beta | [Renogy](EN-PS-Renogy) |

## 🌡️ Sensors, spirit level, scale

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| Ruuvi | Ruuvi Tag, Ruuvi Air | BT listen | beta, untested | [Ruuvi and SwitchBot](EN-Sensor-Ruuvi-SwitchBot) |
| SwitchBot | Meter, Meter Plus, Outdoor Meter | BT listen | beta, untested | [Ruuvi and SwitchBot](EN-Sensor-Ruuvi-SwitchBot) |
| Shelly, Xiaomi (pvvx/ATC) and many more | BTHome v2 (Shelly BLU door/motion/button/H&T …) | BT listen | beta, untested | [BTHome](EN-Sensor-BTHome) |
| Govee | H5072, H5075, H5074, H5179, H5101, H5102, H5177 | BT listen | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| Inkbird | IBS-TH, IBS-TH2, ITH-11-B/13-B/21-B | BT listen | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| Xiaomi | original firmware with bindkey (LYWSD03MMC, MJWSD05MMC …) | BT listen | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| Thetford | iNDUS (toilet, grey/black water) | BT connection (short) | beta, untested | [Thetford iNDUS](EN-Sensor-Thetford-iNDUS) |
| LevelMate | LevelMate Pro | BT connection | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| SkyRC / Berger | RVLevel, RVbalance (spirit level) | BT connection | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth), [Spirit level](EN-Spirit-Level) |
| HY / Berger | leveling sensor (RVLeveler, HY_EasyLevel) · axle-load scale (Berger Smart Scale) | BT connection | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| WitMotion | WT901BLECL, BWT901BLECL5.0, WT9011DCL (tilt sensor, spirit level) | BT connection | beta, untested | [More Bluetooth devices](EN-Sensor-More-Bluetooth), [Spirit level](EN-Spirit-Level) |
| HY / Berger | tyre pressure sensor (raw values only) | BT listen | beta, untested, unclear | [More Bluetooth devices](EN-Sensor-More-Bluetooth) |
| – | MPU-6050 (spirit level), DS18B20, analog, contacts | cable at a satellite | MPU-6050 tested | [Satellites: wiring](EN-Satellite-Wiring) |

## 🧊 Cool boxes

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| Alpicool, IceCube / Plug-in Festivals, Bodega, Brass Monkey and others | compressor cool boxes (Alpicool protocol) | BT connection | beta, untested | [Cool box](EN-Fridge) |
| Truma | Cooler C44, C69 | BT connection | beta, untested | [Cool box](EN-Fridge) |
| Dometic | CFX3, CFX5 | BT connection (pairing) | beta, untested | [Cool box](EN-Fridge) |
| Engel | MT35, MT45 | BT connection | beta, untested | [Cool box](EN-Fridge) |
| Iceco | Compressor cool boxes with BT | BT connection | beta, untested | [Cool box](EN-Fridge) |
| Dometic | fridge RC10 / RCL10.4 (compressor, switching when allowed), RM / RML 10.4T (read only) | CI-BUS (LIN) | beta, untested | [Cool box](EN-Fridge) |
| Thetford | fridge N3000 / N4000 / T2000 on the CI-BUS (read only) | CI-BUS (LIN) | beta, untested | [Cool box](EN-Fridge) |

## 🚐 Vehicle and on-board systems

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| Hymer, Bürstner, Dethleffs, Eriba, LMC, Carado … | Hymer Connect (SCU) | BT connection | beta, untested | [Hymer Connect](EN-Vehicle-Hymer) |
| Hobby | HobbyConnect box · CI-BUS | BT connection · CI-BUS | beta, untested | [Hobby](EN-Vehicle-Hobby) |
| Nordelettronica | NE185, NE355 (e-block) | RS485 | beta, untested | [Nordelettronica](EN-E-Block-Nordelettronica) |
| CBE | DS-300 (e-block, instead of the PC-100/PC-200/PC220 control panel) | I²C, P4 only | beta, untested | [CBE DS-300](EN-E-Block-CBE-DS300) |
| CARAWATER | ISP 10/15/20 (water pump) | BT connection | beta, untested | [CARAWATER](EN-Water-Pump-CARAWATER) |
| Lippert | OneControl (Wi-Fi gateway) | Wi-Fi | beta, untested | [Lippert OneControl](EN-Vehicle-Lippert-OneControl) |
| – | RV-C (RV CAN) | CAN | beta, untested | [RV-C](EN-Vehicle-RV-C) |
| – | NMEA 2000 (boats: plotters, tanks, engines, wind, depth) | CAN, Boat Edition only (P4) | beta, untested | [NMEA 2000](EN-NMEA2000-Boats) |
| Starlink | dish (local, no cloud) | Wi-Fi | beta, untested | [Starlink](EN-Vehicle-Starlink) |
| u-blox and others | GPS modules NEO-6M, NEO-7M, NEO-M8N, ATGM336H (NMEA) | cable (UART) | beta, untested | [GPS receiver](EN-Vehicle-GPS) |
| VW, Ford, PSA, Mercedes, Toyota, Hyundai/Kia and others | base vehicle: doors, ignition, engine, values (signals from opendbc + capture assistant) | CAN, listen only | beta, untested | [Vehicle CAN](EN-Vehicle-CAN) |
| Open-Meteo | weather (now + 7 days, full page and values) | internet | tested | [Weather](EN-Vehicle-Weather) |

## 💡 Lights, switches, smart home

| Manufacturer | Devices | Link | Status | Page |
|---|---|---|---|---|
| all Zigbee makers | lights, switches, plugs, sensors via Zigbee2MQTT | Zigbee (via MQTT) | released | [MQTT](EN-MQTT) |
| all Zigbee makers | the same without Zigbee2MQTT, with ESP32-H2 radio module (P4, round panel) | Zigbee direct | beta, untested | [Zigbee](EN-Zigbee) |
| Shelly | Gen1, Gen2+ | Wi-Fi / MQTT | released | [MQTT](EN-MQTT) |
| Shelly | Gen2, Gen3, Gen4 | BT connection | beta, untested | [Shelly (BT)](EN-Shelly-Bluetooth) |
| iPixel Color (no-name) | LED pixel displays 16×16 … 640×64 (scrolling text, GIF, pictures) | BT connection | beta, untested | [LED displays](EN-LED-Display-iPixel) |
| ESPHome, Tasmota, OpenMQTTGateway | devices with Home Assistant discovery | Wi-Fi / MQTT | beta | [ESPHome, Tasmota & Co.](EN-ESPHome-Tasmota) |
| WLED | LED strips | Wi-Fi / MQTT | released | [WLED](EN-WLED) |
| Waveshare | Modbus RTU Relay (8/16/32 channels) | RS485 | beta | [RS485 and Modbus](EN-RS485) |
| Simple Open Camper | satellites (relays, dimmers, sensors, IR) | Wi-Fi · Bluetooth · RS485 | released | [Satellites](EN-Satellites) |
| Home Assistant | devices and values both ways | Wi-Fi / MQTT | beta | [Home Assistant](EN-Home-Assistant) |

---

← Back to the [home page](EN-Home)
