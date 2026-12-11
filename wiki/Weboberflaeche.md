# Weboberfläche – Überblick

Das Panel liefert seine Weboberfläche selbst aus. Sie ist zugleich **Editor** (Layout bauen) und **Einstellungen**.
Aufrufen: im Browser die Adresse des Panels öffnen (steht am Panel unter Einstellungen → Info, z. B.
`http://192.168.0.85/`), im Panel-WLAN `http://4.3.2.1/`. Beim ersten Öffnen vergibst du ein eigenes
Zugangspasswort.

Diese Seite folgt dem Aufbau der Weboberfläche: oben die Kopfleiste, darunter Geräte, Panel und Eigenschaften, dazu
die Einstellungen mit ihren Reitern und die Regeln. Zu jedem Reiter gibt es einen Link auf die ausführliche Seite.

![Aufbau der Weboberfläche](https://raw.githubusercontent.com/cyclemat/simple-open-camper/main/docs/bilder/menue_weboberflaeche.svg)

## Kopfleiste

| Knopf | Wirkung |
|---|---|
| **Rückgängig** (Strg+Z) | letzte Änderung am Layout zurücknehmen |
| **Einstellungen** | Einstellungen mit allen Reitern (siehe unten) |
| **Regeln** | Automatik: wenn … und falls … dann … – siehe **[Regeln](Regeln)** (P4, rundes Panel, Freenove) |
| **Speichern** (Strg+S) | Layout ans Panel schicken. Erst dann ändert sich das Panel. |

Daneben zeigt ein Punkt, ob die Weboberfläche mit dem Panel verbunden ist. Wurde am Panel selbst etwas geändert,
während der Editor offen war, fragt der Editor beim Speichern, welche Version gelten soll.

**Am Handy** sind die Bereiche untereinander, unten ist eine Leiste mit **Geräte · Panel · Einstellungen · Regeln**.
Tipp: Handy quer halten, dann wird das Panel größer.

## ① Geräte

Links stehen alle Geräte, die das Panel kennt: Zigbee-Lampen und -Schalter, Gasflaschen, Akkus, Victron, Heizung,
Sensoren, Satelliten … Mit dem Suchfeld findest du sie schnell. **Ziehen** legt ein Gerät als Kachel auf die aktuelle
Seite des Panels (oder antippen → hinzufügen). Neue Geräte richtest du in den **Einstellungen** ein; danach erscheinen
sie hier.

**Virtuelle Schalter** *(Beta, seit 0.2.33)*: Ganz unten in der Liste legst du Schalter ohne Gerät an (z. B.
„Nachtmodus“, bis 16), benennst sie um oder löschst sie. Sie lassen sich als Kachel antippen, in den [Regeln](Regeln)
als Auslöser, Bedingung und Aktion nutzen (auch ohne Kachel) und erscheinen in [Home Assistant](Home-Assistant) als
Schalter. Der Zustand bleibt nach einem Neustart erhalten.

## ② Panel

Die Mitte zeigt das Panel in Originalgröße mit allen **Seiten**.

- **Kachel verschieben:** ziehen. **Größe:** am Rand ziehen oder in den Eigenschaften eine Vorgabe wählen
  (Kompakt, Standard, Breit, Hoch, Groß). Das **Raster** unter dem Panel (aus, 4, 8, 16 px) hilft beim Ausrichten.
- **Seiten:** neue Seite anlegen, umbenennen (Doppelklick), löschen. Am Panel wechselst du die Seiten über die Reiter
  in der Kopfleiste bzw. durch Wischen.
- **Langes Drücken** auf eine Kachel öffnet – wie am Panel – ihre Regler (Helligkeit, Farbe, Heizung …).
- Frei verschieben und Größe ziehen geht nur am PC. „Auf freien Platz setzen“ sucht automatisch eine Lücke.

## ③ Eigenschaften

Rechts stehen die Einstellungen der gewählten Kachel: **Name** auf dem Panel, **Symbol** (eingebaute oder eigene,
siehe [Symbole](Symbole)), **Größe**, **Farbe/Anzeige** (je nach Gerät, z. B. Füllstand als Balken), **Verschieben**
auf eine andere Seite und **Von der Seite entfernen**. Das Gerät selbst bleibt dabei erhalten.

## ④ Einstellungen

Die Reiter heißen wie im Einstellungsmenü des Panels. Es erscheinen nur die Reiter, die deine Firmware kann.

| Reiter | Was du dort einstellst | Ausführlich |
|---|---|---|
| **Netzwerk** | Panel-WLAN (eigenes Netz, Name, Kanal, Passwort), Camp-WLAN (Panel als Teilnehmer), Zugangspasswort der Weboberfläche, **Tailscale** (Fernzugriff), **Nachrichten aufs Handy (ntfy)**, **Home Assistant** (Zugangscode für die Integration) | [Netzwerk](Netzwerk), [Installation](Installation), [Tailscale](Tailscale), [Regeln → ntfy](Regeln#nachrichten-aufs-handy-ntfy), [Home Assistant](Home-Assistant) |
| **MQTT** | Broker für Zigbee2MQTT (Server, Port, Benutzer, Basis-Topic) **oder** eingebauter Broker; ESPHome, Tasmota & Co. per Discovery. MQTT aus = keine Zigbee2MQTT-Geräte, alles andere läuft weiter. | [MQTT](MQTT), [ESPHome, Tasmota & Co.](ESPHome-Tasmota), [WLED](WLED) |
| **Anzeige** | Ruhezustand (Starten nach …, Anzeige), eigenes Logo, LED-Ring (rundes Panel, Warnen ab … %), eigene Symbole, Kopfleiste an/aus, Netzwerkname des Panels | [Anzeige](Anzeige), [Startbild](Startbild), [Symbole](Symbole) |
| **Geräte** | **Satelliten** (suchen, einrichten, Passwort, vergessen) und **Zusatzdisplays** | [Satelliten](Satelliten) |
| **Gas/Heizung** | Truma LevelControl, Mopeka und andere Gas-/Tanksensoren; Heizung: Truma CP Plus, Combi direkt, iNet Box, Alde, Dieselheizung | [Gas und Tanks](Gas-und-Tanks), [Heizung](Heizung), [CP Plus](Truma-CP-Plus-LIN), [Combi direkt](Truma-Combi-direkt), [iNet Box](Truma-iNet-Box) |
| **Victron** | Victron-Geräte per Bluetooth (Schlüssel), Cerbo GX im Netz | [Victron](Victron), [GX Display Emulation](GX-Display-Emulation) |
| **Votronic** | Votronic S-BC per Bluetooth | [Votronic](Votronic) |
| **RS485** | Geräte per Kabel (Modbus), Anschluss 1/2 | [RS485](RS485), [CAN-Bus](CAN-Bus) |
| **Bluetooth-Suche** | eine Suche für alle Bluetooth-Geräte (Akkus, Batteriewächter, Laderegler, Power Stations, Sensoren, Kühlboxen, Heizungen, Victron), nach Art gruppiert; nicht erkannte Geräte von Hand zuordnen | [Bluetooth-Suche](Bluetooth-Suche), [Akkus (BMS)](Akkus) |
| **Akkus & Energie** | eingerichtete Akkus, Batteriewächter und Laderegler (PIN, Entfernen) | [Akkus (BMS)](Akkus) |
| **Power Stations** | tragbare Powerstations (z. B. EcoFlow) | [Power Stations](Power-Stations) |
| **Sensoren** | BTHome, Ruuvi, SwitchBot, Thetford iNDUS | [Sensoren](Sensoren) |
| **Kühlbox** | Kompressor-Kühlboxen per Bluetooth | [Kühlbox](Kuehlbox) |
| **Fahrzeug** | Hymer Connect, Hobby | [Fahrzeug](Fahrzeug) |
| **Wasserwaage** | Sensor, Fahrzeug, Maße, Nullpunkt, Einbaulage (Assistent) | [Wasserwaage](Wasserwaage) |
| **Ton & Musik** | Lautsprecher, Hinweistöne, Musik von der SD-Karte (P4) | [Ton & Musik](Ton-und-Musik) |
| **Shelly (BT)** | Shelly-Geräte per Bluetooth | [Shelly per Bluetooth](Shelly-Bluetooth) |
| **Zigbee** | Zigbee-Modul direkt am Panel (ohne Zigbee2MQTT): Geräte anlernen | [Zigbee](Zigbee), [Kabelanschlüsse](Kabelanschluesse) |
| **Sicherung** | Sicherung auf der SD-Karte anlegen, einspielen, löschen | siehe unten |
| **Info** | Firmware, Adresse, Speicher, Funkmodul, Firmware-Update, Neustart, Debug-Log | [Fehlersuche und Wartung](Fehlersuche) |

### Sicherung

Mit microSD-Karte im Panel (FAT32 oder exFAT): **Jetzt sichern** legt im Ordner `panel/backup` eine Sicherung an
– Layout, Namen, Einstellungen **inklusive WLAN- und MQTT-Passwörtern**, Gasflaschen, Victron-Schlüssel, Logo und
Hintergründe. **Einspielen** stellt sie wieder her, **Löschen** entfernt sie. Die Karte deshalb nicht herumliegen
lassen. Ohne Karte liegen Hintergründe im internen Speicher und Sicherungen sind nicht möglich.

> ⚠️ Die **[Regeln](Regeln)** sind in der Sicherung derzeit **nicht** enthalten.

### Info

Zeigt Firmware-Version, Adresse, Netzwerk- und MQTT-Status, Speicher, letzten Startgrund, Dateisystem, SD-Karte und
Laufzeit. Hier spielst du eine **Firmware-Datei** ein (Einstellungen bleiben), startest das Panel neu, lädst die
Geräteliste neu und schaltest das **Debug-Log** ein (siehe [Fehlersuche](Fehlersuche)). Bei P4-Panels steht hier
auch das **Funkmodul** (ESP32-C6) – passt seine Firmware nicht, aktualisiert das Panel es auf Knopfdruck.

**Board umstellen** *(Beta, nur P4, seit 0.2.34)*: Passen Bild oder Touch nicht, weil die Platine eine andere Revision
hat (z. B. Guition V1/V2), wählst du hier das passende Board. Angeboten werden nur Boards mit gleichem Display-Format
und gleicher Funkchip-Anbindung, damit das WLAN nach dem Neustart weiterläuft.

**Bluetooth-Vorfilter im Funkchip** *(Beta, nur P4, an keinem Panel getestet)*: Mit der eigenen C6-Firmware
[soc-c6-hosted](https://github.com/cyclemat/soc-c6-hosted) lässt der Funkchip nur noch die Bluetooth-Pakete der
eingerichteten Geräte (bis 64) zum P4 durch – das entlastet den P4 und hebt die 12er-Grenze der Whitelist auf. Beim
Suchen und Koppeln lässt er alles durch. Aufspielen: Datei als `c6.bin` auf die SD-Karte, dann hier unter
**Funkmodul** → „Aus SD-Datei c6.bin“. Das Panel erkennt die Firmware selbst; mit der Original-Firmware bleibt alles wie
bisher. Zustand: serieller Befehl `c6filter`.
