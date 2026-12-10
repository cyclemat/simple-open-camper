# 🧩 ESPHome, Tasmota & Co. (MQTT-Discovery)

**Einstellungen → [MQTT](MQTT)**

Geräte, die sich am Broker per **Home-Assistant-Discovery** anmelden, zeigt das Panel automatisch an – ohne Home
Assistant. **Tasmota** geht auch ohne Zusatzeinstellung (eigene Tasmota-Discovery). Jedes Gerät erscheint in der
Geräteliste **wie ein Satellit** (eigene Gruppe mit seinem Namen); daraus Kacheln aufs Panel ziehen. Die Werte gehen
auch in Regeln, die App, die Live-Ansicht und auf Zusatzdisplays.

## Was geht

| Art | Kachel | Bedienen am Panel |
|---|---|---|
| Sensor | Wert + Einheit (oder Text) | – |
| Binärsensor | Tür/Fenster als „zu/offen“, sonst „An/Aus“ | – |
| Schalter, Sirene | An/Aus | Tippen schaltet |
| Lampe | An/Aus bzw. Helligkeit | Tippen schaltet; lang drücken: Helligkeit, Farbtemperatur, Farbe |
| Knopf, Szene | „Drücken“ | Tippen löst aus |
| Rollo, Markise, Ventil | Offen/Zu bzw. Position | Tippen: Auf · Stopp · Zu, Position |
| Klima, Heizung, Warmwasser, Luftbefeuchter | Ist-Wert, Soll und Betriebsart | Tippen: An/Aus, Sollwert −/+, Betriebsart |
| Lüfter | An/Aus bzw. Stufe in % | Tippen schaltet; lang drücken: Stufe, Betriebsart |
| Schloss | Verriegelt/Offen | Tippen verriegelt; Entriegeln nur nach Rückfrage |
| Zahl | Wert + Einheit | Tippen: Schieber und −/+ |
| Auswahl | aktuelle Auswahl | Tippen: Liste |
| Text | Text | Tippen: Text eingeben |

Die Sicherungen der Geräte bleiben dabei aktiv – das Panel schickt nur dieselben Befehle wie Home Assistant.
*(Beta: Rollo, Klima, Lüfter, Schloss, Zahl, Auswahl, Text, Knöpfe und Farbe/Helligkeit der Lampen sind noch nicht mit
echten Geräten getestet.)*

## Einrichten

1. Panel: **Einstellungen → MQTT → „Geräte aus MQTT-Discovery anzeigen“** (ab Werk aus; Präfix `homeassistant`,
   im Editor änderbar).
2. Gerät mit demselben Broker verbinden wie das Panel – im Camper am einfachsten mit dem **eingebauten Broker** des
   Panels. Beispiel für ESPHome:

   ```yaml
   mqtt:
     broker: 192.168.4.1        # IP des Panels (Panel-WLAN) bzw. seine Adresse im Netz
     username: !secret mqtt_user   # nur, wenn am Panel-Broker ein Benutzer gesetzt ist
     password: !secret mqtt_pass
   ```

   **Tasmota:** unter *Konfiguration → MQTT* den Broker eintragen – fertig. Relais, Lampen (Helligkeit,
   Farbtemperatur, Farbe), Rollos (Shutter) und Sensoren kommen über die Tasmota-eigene Discovery. Wer lieber das
   Home-Assistant-Format nutzt: `SetOption19 1` geht genauso.
3. Nach wenigen Sekunden steht unter dem Schalter „Gefunden: … Werte von … Geräten“.

## Gut zu wissen

- Eigene Satelliten und Zigbee2MQTT-Geräte werden übergangen (die kennt das Panel schon direkt); das Panel meldet aus
  Discovery-Geräten nichts weiter – kein Kreislauf.
- Wert-Vorlagen werden in der einfachen Form verstanden (`{{ value }}`, `{{ value_json.ENERGY.Power }}`,
  `{{ value_json['AM2301'].Temperature }}`); Rechnungen in Vorlagen nicht.
- Auch die neue geräteweise Discovery (`homeassistant/device/<id>/config`) wird gelesen.
- Höchstens 250 Werte aus der Discovery.

---

← Zurück zu [MQTT](MQTT)
