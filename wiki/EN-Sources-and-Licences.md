# Sources and licences

## 🧩 Protocols & related projects

The device protocols are based on these open projects. What was taken is the **protocol description** (byte
layout, constants, sequences) – the code here is an independent C++ implementation. Exceptions live in
`src/third_party/` (third-party code or data, unchanged with licence notice) and are marked below. Many thanks to the
authors!

| Module (file) | Reference | Licence of the reference | Used for |
|---|---|---|---|
| Truma LevelControl (`src/truma.cpp`) | [cyclemat/HAOS-Truma-Levelcontrol-Integration](https://github.com/cyclemat/HAOS-Truma-Levelcontrol-Integration) | GPL-3.0 | Password/RC4 key, measurement sequence |
| Mopeka (`src/mopeka.cpp`) | [esphome/esphome](https://github.com/esphome/esphome) – `mopeka_pro_check`, `mopeka_std_check` | GPL-3.0 (C++) / MIT (Python) | Pro/Standard packet layout, temperature compensation, echo evaluation, tank dimensions |
| | [Bluetooth-Devices/mopeka-iot-ble](https://github.com/Bluetooth-Devices/mopeka-iot-ble) | MIT | Model list, medium coefficients (air, water) |
| Truma CP Plus (`src/truma_cpplus.cpp`) | [danielfett/inetbox.py](https://github.com/danielfett/inetbox.py) | GPL-3.0 | LIN frames, diagnostic services, status buffers, encoding |
| | [Fabian-Schmidt/esphome-truma_inetbox](https://github.com/Fabian-Schmidt/esphome-truma_inetbox) | GPL-3.0 | Registration, buffer layouts, ESP32 timing |
| | [muccc/WomoLIN](https://github.com/muccc/WomoLIN) | see project | Early decoding of the Truma LIN protocol (via the two above) |
| Truma Combi direct (`src/truma_combi.cpp`) | [olivluca/TruMinus](https://github.com/olivluca/TruMinus) | GPL-3.0 | LIN master schedule, frames 0x02–0x07/0x16/0x1D, on/off and errors via diagnostics, fault reset, boiler boost |
| Truma iNet Box (`src/truma_inetbox.cpp`) | [Lorilonlon/truma-home-assistant-bridge](https://github.com/Lorilonlon/truma-home-assistant-bridge) | MIT | GATT services and characteristics, value encoding, role swap (panel advertises, box connects), pairing |
| Truma iNet X (`src/truma_inetx.cpp`) | [rpodgorny/hass-truma-inetx](https://github.com/rpodgorny/hass-truma-inetx) | GPL-3.0; its bundled protocol files come from [daaaaan/truma-inetx-ble](https://github.com/daaaaan/truma-inetx-ble) **without a licence** | GATT characteristics, transfer sequence, frames, topics/parameters |
| Alde (`src/alde.cpp`) | [daviddootson/alde_3030_plus](https://github.com/daviddootson/alde_3030_plus) | MIT | Bus layout, control and info frames, red bus (glycol/hot water) |
| | [holdestmade/esphome-alde-3020](https://github.com/holdestmade/esphome-alde-3020) | MIT | 3020 specifics, checksum detection, timing |
| | [darenshaw/truma-inet-x-to-alde-3020](https://github.com/darenshaw/truma-inet-x-to-alde-3020), [inetbox.py issue #28](https://github.com/danielfett/inetbox.py/issues/28) | GPL-3.0 / – | Notes on models and limits (3020 HE) |
| Hymer Connect (`src/hymer.cpp`, `src/hymer_tls.cpp`) | [Facetti/hymer-connect-ha-ble](https://github.com/Facetti/hymer-connect-ha-ble), [BetaHydri/hymer-connect-ha](https://github.com/BetaHydri/hymer-connect-ha) | MIT | GATT services, TLS profile, PIA frames, sensor maps; the seven subscription messages are taken verbatim |
| Tailscale (`src/tailscale.cpp`, `src/third_party/microlink/`) | [CamM2325/microlink](https://github.com/CamM2325/microlink) (includes wireguard-lwip, BSD-3-Clause) | MIT | Tailscale-compatible client, taken over unchanged (only settings instead of Kconfig) |
| Hobby (`src/hobby.cpp`) | [AndreasKirsten79/hobby-caravan-pi](https://github.com/AndreasKirsten79/hobby-caravan-pi) (with [paveltresnak/hobby-caravan-esphome-ble](https://github.com/paveltresnak/hobby-caravan-esphome-ble)) | not stated | protocol knowledge only: BLE service, login, fragments, commands |
| | [BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity](https://github.com/BastyJuice/Hobby_Caravan_Serial_2_CI-BUS_Connectivity) | MIT | CI-BUS serial: login, commands, variable table |
| Votronic (`src/votronic.cpp`) | [syssi/esphome-votronic](https://github.com/syssi/esphome-votronic) | Apache-2.0 | protocol knowledge: S-BC services, pairing PIN, Display Link frames; own code |
| WLED (`src/wled.cpp`) | [WLED – MQTT interface](https://kno.wled.ge/interfaces/mqtt/) | EUPL-1.2 (WLED) | Topics and commands |
| Cerbo GX (`src/cerbo.cpp`) | [victronenergy/dbus-flashmq](https://github.com/victronenergy/dbus-flashmq), [dbus API in the Victron wiki](https://github.com/victronenergy/venus/wiki/dbus) | see project | Topics, keepalive, value paths |
| Victron Smart Lithium, Smart BatteryProtect (`src/victron.cpp`) | [keshavdv/victron-ble](https://github.com/keshavdv/victron-ble) | Unlicense | Layout of records 0x05 and 0x09 |
| Gree air conditioners (`src/gree_proto.h`, `src/gree.cpp`) | [cmroche/greeclimate](https://github.com/cmroche/greeclimate) | GPL-3.0 | Sequence, encryption and keys, value names (protocol knowledge only) |
| | [tomikaa87/gree-remote](https://github.com/tomikaa87/gree-remote) | GPL-3.0 | Frames, meaning of the values (protocol knowledge only) |
| Batteries with BMS (`src/bms.cpp`) | [patman15/aiobmsble](https://github.com/patman15/aiobmsble) | Apache-2.0 | Detection, frames and values for Daly/Bulltron, JBD, JK, LiTime/Redodo, Eco-Worthy, ANT, Vatrer, Super B Epsilon V2, PowerBoozt/Wattstunde Nova |
| | [mr-manuel/venus-os_dbus-serialbattery](https://github.com/mr-manuel/venus-os_dbus-serialbattery) | AGPL-3.0 | Protocols JBD, JK-BMS (JK02), LiTime |
| CS-BATTERIES, SuperSense, AquaMeter (`src/bms.cpp`) | own analysis of the apps | – | CS-BATTERIES login (app key, password), SuperSense tank module |
| WattCycle (`src/bms.cpp`) | own analysis of the "WattCycle" app; [frabnet/esphome-wattcycle-ble](https://github.com/frabnet/esphome-wattcycle-ble) | – / no licence | protocol knowledge only (unlock, frames, registers 140/141/146); own code |
| Ruuvi (`src/bms.cpp`) | [ruuvi/ruuvi-sensor-protocols](https://github.com/ruuvi/ruuvi-sensor-protocols) | see project | Data formats 3, 5 and 6 (advertisements) |
| Simarine STRx (`src/bms.cpp`) | [Simarine/strx-ble-broadcast-protocol](https://github.com/Simarine/strx-ble-broadcast-protocol) | see project | Advertisements, metadata, AES-CCM encryption |
| Diesel heater (`src/bms.cpp`) | [Spettacolo83/diesel-heater-ble](https://github.com/Spettacolo83/diesel-heater-ble), [homeassistant-diesel-heater](https://github.com/Spettacolo83/homeassistant-diesel-heater), [mSoftMS/AirHeater-BLE](https://github.com/mSoftMS/AirHeater-BLE) | MIT | Frames AA55/AA66/ABBA, XOR key, commands, detection |
| Fridge (`src/bms.cpp`) | [klightspeed/BrassMonkeyFridgeMonitor](https://github.com/klightspeed/BrassMonkeyFridgeMonitor), [deeteeppg/bodega-bluetooth-le-hass](https://github.com/deeteeppg/bodega-bluetooth-le-hass) | MIT | Frames, status, commands |
| | Analysis of the IceCube / Plug-in Festivals app (user's document) | – | Set layout per model, bind |
| BTHome (`src/bms.cpp`) | [bthome.io](https://bthome.io), [Bluetooth-Devices/bthome-ble](https://github.com/Bluetooth-Devices/bthome-ble) | MIT | Object table, encryption |
| Senso4s (`src/mopeka.cpp`) | [ksanislo/senso4s_ble](https://github.com/ksanislo/senso4s_ble) | Apache-2.0 | Advertisements, error and warning codes |
| ArSilicii TTK bus (`src/rs485.cpp`) | [pkoevesdi/ars2mqtt](https://github.com/pkoevesdi/ars2mqtt) | no licence | protocol knowledge only: identifiers, command byte, replies (voltages, states); own code |
| SwitchBot (`src/bms.cpp`) | [OpenWonderLabs/SwitchBotAPI-BLE](https://github.com/OpenWonderLabs/SwitchBotAPI-BLE) | see project | Advertisements of the thermo-hygrometers |
| | Manufacturer documents or own analysis of the apps | – | Super B (older batteries), Power Quarry/Shentec |
| Renogy (`src/bms.cpp`) | [cyrils/renogy-bt](https://github.com/cyrils/renogy-bt) | GPL-3.0 | Modbus registers of charge controllers, DC-DC chargers, batteries, inverters |
| | [IAmTheMitchell/renogy-ble](https://github.com/IAmTheMitchell/renogy-ble) | Apache-2.0 | Device detection, Smart Shunt 300, Pro battery |
| Power stations (`src/bms_ps.inc`) | [Patrick762/bluetti-bt-lib](https://github.com/Patrick762/bluetti-bt-lib), [warhammerkid/bluetti_mqtt](https://github.com/warhammerkid/bluetti_mqtt) | MIT | Bluetti: Modbus registers, encryption of newer models |
| | [madninjaskillz/allpowers-ble](https://github.com/madninjaskillz/allpowers-ble) | MIT | Allpowers |
| | [Ylianst/ESP-FBot](https://github.com/Ylianst/ESP-FBot) | Apache-2.0 | BrightEMS (Fossibot, AFERIY, Sydpower): service, request, registers – own implementation |
| | [flip-dots/SolixBLE](https://github.com/flip-dots/SolixBLE) | MIT | Anker SOLIX: login, packets, field mapping per model |
| | [rabits/ha-ef-ble](https://github.com/rabits/ha-ef-ble) | Apache-2.0 | EcoFlow: login, encryption, data structures; **key table taken over** (`src/third_party/ecoflow/ef_keydata.h`) |
| Round panel (`src/board_crowpanel146.cpp`) | [Elecrow-RD/CrowPanel-1.46inch-HMI-ESP32-Rotary-Display](https://github.com/Elecrow-RD/CrowPanel-1.46inch-HMI-ESP32-Rotary-Display) | no licence stated | Pin assignment, display init commands |
| Waveshare 4" round (`src/board_p4_hw.cpp`, `src/board_p4_boards.cpp`) | [waveshareteam/ESP32-P4-WIFI6-Touch-LCD-XC](https://github.com/waveshareteam/ESP32-P4-WIFI6-Touch-LCD-XC), BSP `waveshare/esp32_p4_wifi6_touch_lcd_xc` | Apache-2.0 | Pin assignment, timings; **display init commands (JD9365) taken over** |

For the project licence see [Licence](EN-Sources-and-Licences#-licence). The licences of the references apply to their code, not to the
own implementation here. For the iNet X, the original
protocol analysis has no licence. This is not legal advice.

### 📚 Libraries, fonts and icons used

| Name | Source | Licence | Used for |
|---|---|---|---|
| LVGL 8.4 | [lvgl/lvgl](https://github.com/lvgl/lvgl) | MIT | UI of all panels and displays |
| ArduinoJson 7 | [bblanchon/ArduinoJson](https://github.com/bblanchon/ArduinoJson) | MIT | JSON (MQTT, web API, settings) |
| NimBLE-Arduino | [h2zero/NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) | Apache-2.0 | Bluetooth (Waveshare, round panel, satellites, Victron display) |
| esp-nimble-cpp | [h2zero/esp-nimble-cpp](https://github.com/h2zero/esp-nimble-cpp) | Apache-2.0 | Bluetooth on the P4 (via the C6 radio chip) |
| NMEA2000 (Timo Lappalainen) | [ttlappalainen/NMEA2000](https://github.com/ttlappalainen/NMEA2000) | MIT | NMEA 2000 – only in the `crowpanel-p4-n2k` firmware (boats) |
| LovyanGFX | [lovyan03/LovyanGFX](https://github.com/lovyan03/LovyanGFX) | FreeBSD (BSD-2-Clause) | Display driver for round panel and CYD |
| minimp3 | [lieff/minimp3](https://github.com/lieff/minimp3) | CC0 (public domain) | **included** in `src/third_party/minimp3/`: MP3 playback on the P4 |
| micro-ecc | [kmackay/micro-ecc](https://github.com/kmackay/micro-ecc) | BSD-2-Clause | **included** in `src/third_party/`: EcoFlow key exchange, Bluetooth pairing on the P4 |
| Arduino-ESP32 | [espressif/arduino-esp32](https://github.com/espressif/arduino-esp32) | LGPL-2.1 | Framework |
| ESP-IDF | [espressif/esp-idf](https://github.com/espressif/esp-idf) | Apache-2.0 | Framework, incl. MQTT, HTTP server, NimBLE stack |
| ESP-Hosted | [espressif/esp-hosted-mcu](https://github.com/espressif/esp-hosted-mcu) | see project | Wi-Fi/Bluetooth via the C6 (P4) |
| pioarduino | [pioarduino/platform-espressif32](https://github.com/pioarduino/platform-espressif32) | Apache-2.0 | PlatformIO platform |
| Inter | [rsms/inter](https://github.com/rsms/inter) | SIL OFL 1.1 | Font (converted in `src/fonts/`) |
| Phosphor Icons | [phosphor-icons/core](https://github.com/phosphor-icons/core) | MIT | Icons (`tools/gen_icons.py` or `tools/gen_icons.js`) |
| Material Design Icons | [Pictogrammers](https://pictogrammers.com/library/mdi/) | Apache-2.0 | Icon catalogue in the editor (“HA” button, fetched from the internet only on request) |



## 📜 Licence

**[PolyForm Noncommercial 1.0.0](https://github.com/cyclemat/simple-open-camper/blob/main/LICENSE)** – Copyright © 2026 cyclemat.

- ✅ **Allowed:** private use, modification and sharing – also for clubs, research and education, in each case
  without a commercial purpose.
- ❌ **Not allowed without a separate licence:** selling the firmware or devices running it, commercial installation
  or offering it as a service. **Commercial licences are granted by the copyright holder only** – please open an issue
  if you are interested.
- Parts in `src/third_party/` are under their own permissive licences (see [there](https://github.com/cyclemat/simple-open-camper/blob/main/src/third_party/README.md)).
- Contributions: see [CONTRIBUTING.md](https://github.com/cyclemat/simple-open-camper/blob/main/CONTRIBUTING.md).
- Versions previously distributed under GPL-3.0 remain GPL-3.0 for their recipients.



## 📄 Trademark notice

**Private, community-driven hobby project.**

- Not affiliated with Truma, Alde, Mopeka, Victron Energy, WLED, Shelly, Waveshare, Zigbee2MQTT, Ruuvi, SwitchBot,
  CS-BATTERIES, SuperSense (comworks), Simarine or the battery and power station makers mentioned.
- "Truma", "LevelControl", "iNet", "Alde", "Mopeka", "Victron", "WLED", "Shelly", "Ruuvi", "SwitchBot", "CS-BATTERIES",
  "SuperSense" and "Simarine" are trademarks or names of their
  respective owners and are only mentioned to describe compatibility.
- The project only connects to your own devices.
- Use at your own risk – especially when working on heating and gas systems.



<p align="center"><strong>CycleMat · Your lights. Your heating. Your panel.</strong></p>
