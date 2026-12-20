# 🐝 Zigbee direkt (Funkmodul ESP32-H2)

**Einstellungen → Zigbee** im Browser-Editor · Stand: *Beta, ungetestet* · nur P4 und rundes Panel

Zigbee-Geräte direkt am Panel – **ohne Zigbee2MQTT und ohne Broker** – über das Elecrow-Funkmodul **ESP32-H2**. Nur P4 und rundes Panel.

- **CrowPanel P4:** Das Modul steckt im Steckplatz und nutzt **UART3 / GPIO 27/28** – diese Pins dann nicht anderweitig verwenden ([Board-Infos: CrowPanel Advanced 7"](Board-CrowPanel-Advanced-7-P4)).
- **Rundes Panel 1,46":** Anschluss an die UART-Buchse hinten, siehe unten.

> 🔀 **Neu seit 0.2.35: Das Modul lässt sich umschalten** *(Beta)* – beim P4 macht das H2-Modul wahlweise **Zigbee**
> oder das **Bluetooth des Panels**. Eine Firmware für beides („Funkmodul ESP32-H2 (Zigbee + Bluetooth)“), das Panel
> schaltet das Modul selbst um, kein neues Aufspielen beim Wechsel. Siehe
> [H2-Modul als Bluetooth-Funkteil](#h2-modul-als-bluetooth-funkteil-statt-zigbee-beta).

## Was aufs Panel kommt *(Beta)*

Das Modul erkennt die Geräte über die Geräteliste von Zigbee2MQTT (rund 4700 Geräte, davon gut 800 Tuya). Am Panel:

| Gerät | Am Panel |
|---|---|
| Lampen, Steckdosen, Schalter | Kachel zum Schalten, Dimmen, Farbe; Leistung/Energie zusätzlich als eigene Werte |
| Sensoren (Temperatur, Feuchte, Luftdruck, Helligkeit, CO₂ …) | jeder Wert als eigene Kachel |
| Tür-/Fensterkontakt | Kachel „zu/offen“ |
| Bewegung, Wasser, Rauch, Gas | Kachel „An/Aus“ |
| Rollo / Markise | Kachel, antippen: Auf / Stopp / Zu und Position |
| Heizkörperthermostat | Kachel mit Ist-Temperatur, antippen: Sollwert −/+ und Betriebsart; Temperatur auch als eigene Kachel |
| Schloss | Kachel, Entriegeln nur nach Rückfrage |
| Lüfter | Kachel, Tippen schaltet, lange drücken: Stufe |
| Taster, Fernbedienungen | letzte Aktion als Wert (für Regeln) |
| einstellbare Werte (Zahlen, Auswahlen) | Bedienfenster mit Schieber bzw. Liste |

Alle Werte stehen in der Geräteliste unter **„Zigbee“** und lassen sich in Regeln und für Home Assistant nutzen.
Neue Sensoren, Rollos und Thermostate bekommen beim Anlernen von selbst eine Kachel für ihren Hauptwert.
Tuya-Geräte (die meisten Rollos und Heizkörperthermostate) laufen mit jeder Modul-Firmware; Standard-Zigbee-Rollos,
-Thermostate, -Schlösser und -Lüfter brauchen die **Zigbee-Modul-Firmware ab 1.1.0** (Online-Flasher →
„Funkmodul ESP32-H2 (Zigbee + Bluetooth)“, über die USB-C-Buchse des Moduls).

> **Nach dem Aufspielen per USB:** Das Modul einmal neu starten (RST-Taste am Modul drücken oder kurz stromlos machen),
> bevor es wieder im Panel arbeitet – sonst bleibt es am Panel stumm („Zigbee-Programm: unbekannt“).
> Ab Modul-Firmware 0.2.51 geht das Aktualisieren am P4 auch ohne USB: Einstellungen → Info → **Funkmodul (ESP32-H2)**
> → „Funkmodul aktualisieren“ (Netz und angelernte Geräte bleiben erhalten).

**Aqara/Xiaomi** *(Beta, ohne Aqara-Gerät getestet)*: Ab Modul-Firmware 1.1.0 werden auch die Herstellerdaten der
Aqara-Geräte gelesen (Akku, Temperatur/Feuchte/Luftdruck, Türkontakt, Wassermelder, Steckdosen-Leistung) und die
Klicks der Aqara-Taster (einfach/doppelt/dreifach/halten). Ältere Aqara-Geräte fallen manchmal aus dem Netz, wenn sie
über fremde Router laufen – dann nahe am Modul anlernen.

## Funkkanal *(Beta)*

Ab Werk sucht sich das Modul beim Anlegen des Netzes selbst einen Kanal. Unter **Einstellungen → Zigbee → Funkkanal**
lässt er sich fest einstellen: **Automatisch** oder Kanal **11–26**. Neben einem 2,4-GHz-WLAN sind meist **15, 20 und
25** am ruhigsten (zwischen den WLAN-Kanälen 1, 6 und 11). Das Panel fragt vor dem Umstellen nach. Das ganze Netz
wechselt mit: Geräte mit Dauerstrom sofort, Geräte mit Batterie beim nächsten Aufwachen – einzelne Geräte müssen
danach eventuell neu angelernt werden. Die Kanalwahl braucht die Zigbee-Firmware ab 1.0.0.

## Sendeleistung *(Beta, seit 0.2.34)*

Unter **Einstellungen → Zigbee → Sendeleistung** steht die aktuelle Sendeleistung des Moduls. Einstellbar ist
**Automatisch** oder ein fester Wert von **20 bis −24 dBm**. Höher = mehr Reichweite, aber mehr Störungen für WLAN und
Bluetooth in der Nähe. In der EU sind höchstens 20 dBm EIRP erlaubt – mit der mitgelieferten 3-dBi-Antenne also
**höchstens 17 dBm** einstellen (höhere Werte sind in der Auswahl als „über der EU-Grenze“ markiert). Zum Einstellen
braucht das Modul die Firmware ab 1.0.1.

## H2-Modul als Bluetooth-Funkteil statt Zigbee *(Beta)*

Beim P4 kann das H2-Modul im Steckplatz statt Zigbee auch das **Bluetooth des Panels** übernehmen – das WLAN hat den
Funkchip C6 dann für sich. Die Firmware „Funkmodul ESP32-H2 (Zigbee + Bluetooth)“ ab 1.1.0 enthält beides – einmal
aufspielen, danach **schaltet das Panel das Modul selbst um**: BT-Modul auf dem H2-Steckplatz einschalten und neu
starten = Bluetooth, ausschalten und neu starten = wieder Zigbee. Beides gleichzeitig geht nicht; angelernte
Zigbee-Geräte bleiben im Modul gespeichert. Einrichten: [RS485 → Externes Bluetooth-Modul](RS485).

- **Auf Bluetooth umschalten:** Editor → Einstellungen → RS485 → „Externes Bluetooth-Modul“ → Knopf
  **„H2-Steckplatz“** (trägt die Pins ein), einschalten, Panel neu starten.
- **Zurück auf Zigbee:** dort ausschalten und neu starten.
- Einmal die neue Firmware aufspielen (Online-Flasher, USB-C-Buchse des Moduls) – sie hat eine neue Speicheraufteilung
  mit zwei Programmbereichen. Startet das Bluetooth-Programm nicht sauber, kommt nach dem nächsten Neustart von selbst
  wieder Zigbee.
- Solange das Modul Bluetooth macht, gibt es am Panel kein Zigbee direkt.

## Verkabelung am runden Panel

**Zigbee-Funkmodul (ESP32-H2) am runden Panel** *(Beta, ungetestet)*: Das Modul ist für den 3,3-V-Steckplatz des P4
gebaut, die Buchse hinten am runden Panel liefert aber 5 V und 5-V-Pegel. Dazwischen gehören:

| Von der Buchse | Über | Zum H2-Modul |
|---|---|---|
| Pin 3 (5 V) | 3,3-V-Regler (z. B. AMS1117-3.3, HT7333) | 3V3 |
| Pin 4 (GND) | – | GND |
| Pin 2 (TX des Panels) | Pegelwandler 5 V → 3,3 V (z. B. BSS138-Modul) | RX des Moduls |
| Pin 1 (RX des Panels) | Pegelwandler 3,3 V → 5 V | TX des Moduls |

Danach im Browser-Editor **Einstellungen → Zigbee → „Zigbee-Modul verwenden“** einschalten (ab Werk aus) und Geräte
anlernen; dort lassen sie sich auch umbenennen, einstellen und entfernen. Neue Geräte bekommen von selbst eine Kachel.
Die Belegung stammt aus Elecrows Schaltplan – vor dem Löten nachmessen. **Nie 5 V oder 5-V-Pegel direkt an das H2!**

Zigbee über einen Hub mit Zigbee2MQTT: [MQTT](MQTT).

---

← Zurück zur [Startseite](Home)
