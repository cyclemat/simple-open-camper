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
| Zigbee2MQTT | Lampen und Schalter, auch große Netze; dazu Sensoren, Kontakte, Bewegungsmelder, Rollos, Thermostate, Lüfter, Schlösser und Einstellwerte (Gruppe „Zigbee2MQTT“ in der Geräteliste, *Beta*) |
| Shelly (Gen1 und Gen2+) | über denselben Broker; ohne WLAN geht es per [Bluetooth](Shelly-Bluetooth) |
| [ESPHome, Tasmota & Co.](ESPHome-Tasmota) | per Home-Assistant-Discovery bzw. Tasmota-Discovery: Sensoren, Schalter, Lampen mit Helligkeit/Farbe, Rollos, Klima, Lüfter, Schlösser, Knöpfe, Zahlen, Auswahlen |
| [WLED](WLED) | LED-Streifen |

## Eigene MQTT-Topics

*(Beta, ab 0.2.52 – noch nicht an echter Hardware getestet)*

Damit wird der Broker zur Drehscheibe im Camper: Du trägst beliebige Topics ein, und das Panel macht daraus
**Kacheln** und **Werte für Regeln** – ganz ohne Home Assistant, Zigbee2MQTT oder Discovery. Gedacht für alles, was
einfach nur auf ein Topic schreibt: ESPEasy, eigene ESP-Basteleien, Tasmota ohne Discovery, Node-RED, Skripte.

**Einrichten:** Weboberfläche → **Einstellungen → MQTT → Eigene MQTT-Topics → + Topic**, dann **Topics speichern**.
Bis zu 16 Einträge. Jeder Eintrag erscheint danach in der Geräteliste unter **MQTT-Topics** und lässt sich wie jedes
andere Gerät auf eine Seite ziehen.

| Feld | Bedeutung |
|---|---|
| **Name** | Name der Kachel |
| **Art** | **Wert** (Zahl oder Text anzeigen) oder **Schalter** (an/aus, antippbar) |
| **Topic** | das Topic, auf dem die Werte ankommen – genau ausgeschrieben, die Platzhalter `+` und `#` gehen nicht |
| **JSON-Pfad** | leer = der ganze Inhalt ist der Wert. Bei JSON der Weg zum Wert, siehe unten |
| **Einheit** | nur bei Wert: wird hinter der Zahl gezeigt (`°C`, `V`, `A`, `W`, `%` …) |
| **Befehls-Topic** | nur bei Schalter: dorthin schreibt das Panel beim Schalten. Leer = dasselbe wie das Zustands-Topic |
| **Inhalt an / aus** | nur bei Schalter: was beim Ein- bzw. Ausschalten gesendet wird (ab Werk `ON` / `OFF`). Kommt genau dieser Inhalt auf dem Zustands-Topic an, zeigt die Kachel an bzw. aus; außerdem gelten `1`/`0`, `true`/`false`, `on`/`off` |
| **Befehl beim Broker merken (retain)** | der Broker hebt den letzten Befehl auf – sinnvoll für Geräte, die zwischendurch schlafen |

**JSON-Pfad – bewusst einfach:** Namen mit Punkt getrennt, Listenplätze in eckigen Klammern, gezählt ab 0.

| Nachricht | Pfad | Ergebnis |
|---|---|---|
| `21.5` | *(leer)* | 21,5 |
| `{"Temperature": 21.5}` | `Temperature` | 21,5 |
| `{"DS18B20": {"Temperature": 5.4}}` | `DS18B20.Temperature` | 5,4 |
| `{"sensors": [{"val": 12.6}, {"val": 3}]}` | `sensors[0].val` | 12,6 |
| `{"POWER": "ON"}` | `POWER` | ON (Text bzw. Schalter an) |

Filter, Sternchen und Suche über alle Ebenen (voller JSONPath) gibt es nicht – das wäre für das Panel zu schwer.

**Beispiel Tasmota-Steckdose ohne Discovery:** Art *Schalter*, Zustands-Topic `stat/steckdose/POWER`, Befehls-Topic
`cmnd/steckdose/POWER`, Inhalt an `ON`, aus `OFF`.

**In den [Regeln](Regeln):**
- Auslöser **MQTT-Topic … meldet** – löst bei *jeder* Nachricht aus, auch wenn sich der Wert nicht ändert (Taster);
  mit einem Wert im Feld „gleich“ nur bei genau diesem Inhalt.
- Auslöser **Gerät … ändert sich** und der Wert **Wert von Gerät** – wie bei jeder Kachel, z. B. für „Temperatur
  größer als 8“ in der Bedingung. Das geht auch ohne Kachel auf einer Seite.
- Aktion **MQTT senden an** … **Inhalt** … – schreibt auf ein beliebiges Topic; `{Name einer Kachel}` im Inhalt wird
  durch deren Wert ersetzt. So lassen sich auch Werte des Panels (Akku, Gas, Temperaturen) an andere Geräte weitergeben.

**Gut zu wissen**
- Nachrichten über 8 KB werden übergangen. Texte werden auf 48 Zeichen gekürzt, die Kachel zeigt 16.
- Das Panel meldet nie von sich aus zurück, was es empfangen hat. Eine Regel, die auf ein Topic schreibt, das sie
  selbst auslöst, läuft aber im Kreis – das musst du selbst vermeiden.
- Ohne Verbindung zum Broker schlägt Schalten und „MQTT senden“ fehl (Hinweis am Panel bzw. Fehler an der Regel).
- Fehlersuche: serieller Befehl `mqttuser` zeigt alle Einträge mit dem letzten Wert und einem Hinweis, wenn der
  JSON-Pfad nicht passt.
- Speicher: Die Nachrichten und die JSON-Auswertung liegen im PSRAM, nicht im knappen internen Speicher.

---

← Zurück zur [Startseite](Home)
