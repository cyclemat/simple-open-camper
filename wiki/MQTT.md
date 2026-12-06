# 📨 MQTT

**Einstellungen → MQTT** am Panel · Reiter **MQTT** im Editor

## Bedienung

- **Broker** für Zigbee2MQTT: Server, Port, Benutzer, Basis-Topic – **oder** der **eingebaute Broker** des Panels
  (reicht bei P4 und rundem Panel, siehe [Panels und Voraussetzungen](Panels-und-Voraussetzungen)).
- **MQTT aus** = keine Zigbee2MQTT-Geräte, alles andere läuft weiter.
- **„Geräte aus MQTT-Discovery anzeigen“** (ab Werk aus): ESPHome, Tasmota & Co. ohne Home Assistant.
- SMHUB Nano als Zigbee-Hub: [Konfiguration → SMHUB Nano](Konfiguration#smhub-nano).
- Der Cerbo GX hat eine eigene MQTT-Verbindung, unabhängig von diesem Broker: [Cerbo GX](Victron-Cerbo-GX).
- Satelliten senden auf Wunsch zusätzlich per MQTT (mit Home-Assistant-Discovery): [Satelliten](Satelliten).

## Geräte über MQTT

| Gerät | Was |
|---|---|
| Zigbee2MQTT | Lampen und Schalter, auch große Netze |
| Shelly (Gen1 und Gen2+) | über denselben Broker; ohne WLAN geht es per [Bluetooth](Shelly-Bluetooth) |
| [ESPHome, Tasmota & Co.](ESPHome-Tasmota) | Sensoren, Binärsensoren, Schalter und Lampen per Home-Assistant-Discovery |
| [WLED](WLED) | LED-Streifen |

---

← Zurück zur [Startseite](Home)
