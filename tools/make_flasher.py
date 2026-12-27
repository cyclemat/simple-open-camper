#!/usr/bin/env python3
"""Erzeugt die Geraeteliste und die Manifeste fuer den lokalen Web-Flasher (flasher/index.html, ESP Web Tools).

Quellen je Geraet:
  release   – fertige Dateien aus dem GitHub-Build (release/*.bin, Updates in release/ota/, Stand in release/versionen.txt)
  lokal     – hier gebaute Dateien (release/lokal/<env>.bin bzw. <env>-update.bin, Stand in release/lokal/stand.txt,
              von tools/upload_wait.py nach jedem Build abgelegt)
Je Quelle zwei Arten:
  komplett  – Bootloader, Partitionen, Firmware (CYD zusaetzlich Updater) ab 0x0: neu einrichten, Einstellungen weg
  update    – nur die Firmware (0x10000) + Startauswahl (0xe000, boot_app0): Einstellungen bleiben
Ergebnis: flasher/gen/geraete.json und flasher/gen/m/*.json (nicht im Repo, wird beim Start neu erzeugt).
Aufruf: python tools/make_flasher.py   (macht tools/flasher.py automatisch)
"""
import json
import os
import re
import shutil

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GEN = os.path.join(ROOT, 'flasher', 'gen')
ONLINE = os.path.join(ROOT, 'flasher', 'online')   # fuer GitHub Pages (im Repo), nur Release- und Testdateien
# Testfassungen in release/test/: Geraet -> (komplett, update, Bezeichnung)
# Testfassungen aus release/test/ (je Geraet beliebig viele): Schluessel, Komplettdatei, Update-Datei, Bezeichnung
TESTS = {
}

# Sprachvarianten aus release/ (eigene Quelle je Sprache): Geraet -> [(Kuerzel, Datei, Bezeichnung)]
# Sprachfassungen je Geraet: Datei = <Basis>-<sprache>.bin (fehlt sie in release/, erscheint der Eintrag nicht)
_LN = (('en', 'English (Englisch)'), ('es', 'Español (Spanisch)'), ('fr', 'Français (Französisch)'))
def _langs(base):
    return [(k, '%s-%s.bin' % (base, k), l) for k, l in _LN]
LANGS = {did: _langs(base) for did, base in (
    ('p4', 'panel-crowpanel-p4'), ('p45', 'panel-crowpanel-p4-5'), ('p49', 'panel-crowpanel-p4'),
    ('p410', 'panel-crowpanel-p4'), ('p4n2k', 'panel-crowpanel-p4-n2k'), ('p4hoch', 'panel-crowpanel-p4-hoch'),
    ('rund', 'panel-crowpanel-146'),
    ('gj7', 'panel-guition-jc1060'), ('gj10', 'panel-guition-jc8012'), ('gj10r3', 'panel-guition-jc8012-r3'),
    ('ws4c', 'panel-waveshare-p4-4c'), ('ws4c1', 'panel-waveshare-p4-4c-r1'), ('ws7', 'panel-waveshare-7b'),
    ('ws43b', 'panel-waveshare-43b'), ('ws7800', 'panel-waveshare-7-800'), ('ec7s3', 'panel-crowpanel-s3-7'),
    ('fn28', 'panel-freenove-28'), ('vdcyd', 'victron-display-cyd'), ('vdcydst', 'victron-display-cyd-st7789'))}
# P4 seit 0.2.7 mit eigener Aufteilung: "Nur Firmware" schreibt Bootloader + Partitionstabelle mit (Einstellungen bleiben)
P4_UPD_EXTRA = [('p4-bootloader.bin', 0x2000), ('p4-partitionen.bin', 0x8000)]
P4_IDS = ('p4', 'p45', 'p49', 'p410', 'p4n2k', 'p4hoch')   # alle P4-Panels: gleiche Speicheraufteilung
# Freenove 2,8" seit 0.2.24-Korrektur mit 2 x 6 MB (partitions_p4.csv): "Nur Firmware" schreibt die Partitionstabelle mit
# (nvs bleibt an 0x9000 -> Einstellungen bleiben; Bootloader unveraendert)
UPD_EXTRA = {'fn28': [('fn28-partitionen.bin', 0x8000)]}
# Alle anderen S3-Panels seit 0.2.27 ebenfalls 2 x 6 MB (partitions_p4.csv): Partitionstabelle mitschreiben, das alte
# Dateisystem zieht beim ersten Start um (src/fs_migrate.*)
for _i in ('ws7', 'ws43b', 'ws7800', 'ec7s3', 'rund'):
    UPD_EXTRA[_i] = [('s3-partitionen.bin', 0x8000)]
# C3/C6-Satelliten und SmartShunt seit 0.2.26 mit partitions_upd.csv (2944 KB + Updater): "Nur Firmware" schreibt
# Partitionstabelle und Updater mit (nvs bleibt -> Einstellungen bleiben)
UPD_EXTRA['shunt'] = [('sat-upd-partitionen.bin', 0x8000), ('updater-esp32-c3.bin', 0x2F0000)]
# Satelliten seit 0.2.27 mit partitions_max.csv (ein Programmbereich 4032 KB, kein Updater, Updates per USB):
# "Nur Firmware" schreibt die Tabelle mit (nvs bleibt -> Einstellungen bleiben)
for _i in ('sat32', 'satc3', 'satc3o', 'satc6', 'satc5', 'sats3', 'satcyd', 'satcydst'):
    UPD_EXTRA[_i] = [('sat-partitionen.bin', 0x8000)]
# Relais-Platine (kein USB): partitions_upd.csv mit Updater – einmal per Adapter umsteigen, danach Updates per WLAN
UPD_EXTRA['relay'] = [('sat-upd-partitionen.bin', 0x8000), ('updater-esp32.bin', 0x2F0000)]
for _i in P4_IDS:
    UPD_EXTRA[_i] = P4_UPD_EXTRA
# Weitere P4-Panels (eigener Bootloader je Board -> nur die Tabelle, Bootloader bleibt): seit 0.2.65 alle P4 mit
# 2 x 7 MB (partitions_p4_7m.csv) – "Nur Firmware" schreibt die Aufteilung mit, das Dateisystem zieht beim Start um
for _i in ('ws4c', 'ws4c1', 'gj7', 'gj10', 'gj10r3', 'wsp4w'):
    UPD_EXTRA[_i] = [('p4-partitionen.bin', 0x8000)]
# Geraete mit mehreren Chip-Revisionen unter EINEM Eintrag (Wunsch 2026-12-12): Geraet -> [(Schluessel, Datei ohne
# .bin, Bezeichnung, Umgebung lokal)]. Die erste Revision entspricht Datei/Umgebung aus DEVICES; Sprachfassungen je
# Revision <Datei>-en.bin usw. (fehlt eine Datei, erscheint die Auswahl nicht).
REVS = {
    'wsp4w': [('release', 'panel-waveshare-p4-wifi6', 'Chip Rev. 3 (v3.x)', 'waveshare-p4-wifi6'),
              ('r1', 'panel-waveshare-p4-wifi6-r1', 'Chip Rev. < 3 (v1.x)', 'waveshare-p4-wifi6-r1')],
}
# Waveshare 4C (ws4c, ws4c1) bewusst NICHT: neu, kein Umstieg noetig – und der Bootloader in release/ota/ ist fuer
# Chip-Revision < 3 (ws4c hat Revision 3)

# id, Bereich, Name, Beschreibung, Chip (ESP Web Tools), Datei im Release, Umgebung (lokal), Updater bei 0x2F0000
DEVICES = [
    ('p4', 'panel', 'CrowPanel Advanced 7"', 'ESP32-P4, 1024 × 600 – das große Panel mit allem (Zigbee-Modul, Regeln, Tailscale, '
     'Home Assistant Beta). Ab 0.2.7 neue Speicheraufteilung: einmal „Nur Firmware“ – Einstellungen bleiben, Kachel-Anordnung '
     'und Regeln vorher auf SD sichern. Funkchip ESP32-C6: Das Panel prüft dessen Firmware selbst und bietet das Update im '
     'Editor unter Einstellungen → Info an (Internet nötig)',
     'ESP32-P4', 'panel-crowpanel-p4.bin', 'crowpanel-p4', False),
    ('p45', 'panel', 'CrowPanel Advanced 5" (Beta)', 'ESP32-P4, 800 × 480 – eigene Firmware (Display per RGB statt MIPI-DSI, '
     'Licht über den STC8-Chip), Zigbee-Funkmodul im Steckplatz wie beim 7", Akkumessung. Beta: an echter Hardware noch nicht getestet',
     'ESP32-P4', 'panel-crowpanel-p4-5.bin', 'crowpanel-p4-5', False),
    ('p49', 'panel', 'CrowPanel Advanced 9" (Beta)', 'ESP32-P4, 1024 × 600 – nutzt die Firmware des 7" (laut Elecrow gleiche '
     'Platine V1.2). Beta: auf dem 9" noch nicht getestet',
     'ESP32-P4', 'panel-crowpanel-p4.bin', None, False),
    ('p410', 'panel', 'CrowPanel Advanced 10,1" (Beta)', 'ESP32-P4, 1024 × 600 – nutzt die Firmware des 7" (laut Elecrow gleiche '
     'Platine V1.2). Beta: auf dem 10,1" noch nicht getestet',
     'ESP32-P4', 'panel-crowpanel-p4.bin', None, False),
    ('p4n2k', 'panel', 'CrowPanel P4 7"/9"/10,1" NMEA2K Boots-Edition (Beta)', 'Eigene Firmware für Boote: alles '
     'wie beim normalen P4-Panel, dazu NMEA 2000 am CAN-Bus – Tanks, Batterien, Motoren, Tiefe, Fahrt, Wind, Temperaturen, '
     'Seite „Bootsinstrumente“ mit Windrose, Ankeralarm, Panel-Werte ins NMEA 2000 senden und Weitergabe ins WLAN '
     '(NMEA 0183, Signal K). Dazu ein CAN-Transceiver an zwei freien Pins. Updates immer mit dieser Datei, sonst ist '
     'NMEA 2000 wieder weg. Nicht NMEA-2000-zertifiziert. Beta: an keinem Boot getestet',
     'ESP32-P4', 'panel-crowpanel-p4-n2k.bin', 'crowpanel-p4-n2k', False),
    ('p4hoch', 'panel', 'CrowPanel P4 7"/9"/10,1" Hochkant (Beta)', 'ESP32-P4 – wie das normale P4-Panel, aber die '
     'Oberfläche läuft senkrecht (600 × 1024, Hochformat): dasselbe Panel wird im Bild um 90° gedreht. Für den Einbau '
     'des Displays hochkant. Ab Werk 7"; im Editor unter Einstellungen → Info → Board auf 9"/10,1" bzw. „umgedreht“ '
     '(wenn das Bild auf dem Kopf steht) umstellbar. Gleiche Speicheraufteilung wie das 7": einmal „Nur Firmware“ – '
     'Einstellungen bleiben. Beta: an echter Hardware noch nicht getestet',
     'ESP32-P4', 'panel-crowpanel-p4-hoch.bin', 'crowpanel-p4-hoch', False),
    ('ws4c', 'panel', 'Waveshare 4" rund (ESP32-P4, Beta)', 'ESP32-P4-WIFI6-Touch-LCD-4C, rund 720 × 720 – Oberfläche wie '
     'das runde Panel: eine große Kachel, links/rechts wischen = Gerät, hoch/runter = Werte; eingerichtet wird im Browser. '
     'Für Chip-Revision v3.x (darauf sind Waveshares Beispiele eingestellt). Startet sie nicht, hat das Board den älteren '
     'Chip v1.x: dann den Eintrag darunter nehmen. Ton noch aus. Beta: an echter Hardware noch nicht getestet',
     'ESP32-P4', 'panel-waveshare-p4-4c.bin', 'waveshare-p4-4c', False),
    ('ws4c1', 'panel', 'Waveshare 4" rund – älterer Chip v1.x (Beta)', 'Wie oben, aber für Boards mit ESP32-P4 der '
     'Chip-Revision v1.x. Beta: an echter Hardware noch nicht getestet',
     'ESP32-P4', 'panel-waveshare-p4-4c-r1.bin', 'waveshare-p4-4c-r1', False),
    ('wsp4w', 'panel', 'Waveshare ESP32-P4-WIFI6 ohne Display (Beta)', 'Kleines P4-Board im Pico-Format (2 × 20 Pins) ohne '
     'Display: bedient wird über Weboberfläche, App und Zusatzdisplays, eingerichtet im Browser (WLAN „SOC-Panel-…“, '
     'Passwort panelsat, Seite 4.3.2.1). 25 freie GPIOs an der Leiste plus I²C für Schalter/Relais, Sensoren, '
     'Zigbee-Modul, RS485, CAN … – Belegung und '
     'Startverhalten der Pins im Wiki. Chip-Revision wählen: Rev. 3 (v3.x) bzw. Rev. < 3 (v1.x) – steht im Protokoll von '
     'esptool („Chip is ESP32-P4 (revision v…)“); startet die eine nicht, die andere nehmen. Beta: an echter Hardware noch '
     'nicht getestet',
     'ESP32-P4', 'panel-waveshare-p4-wifi6.bin', 'waveshare-p4-wifi6', False),
    ('gj7', 'panel', 'Guition JC1060P470 7" (Beta)', 'ESP32-P4, 1024 × 600 – Display JD9165, Touch GT911, WLAN/Bluetooth '
     'über den ESP32-C6. Ab Werk für die V2; V1 (schwarze oder gelbe Platine) in der Weboberfläche unter Einstellungen → '
     'Info → Board umstellen. Kein Zigbee-Steckplatz, Ton noch aus. Beta: an echter Hardware noch nicht getestet',
     'ESP32-P4', 'panel-guition-jc1060.bin', 'guition-jc1060', False),
    ('gj10', 'panel', 'Guition JC8012P4A1 10,1" (Beta)', 'ESP32-P4, Oberfläche quer 1280 × 800 (das hochkant eingebaute '
     'Panel wird gedreht), Display JD9365, Touch GSL3680. Für V1 und V2 (ab Werk V2, V1 unter Einstellungen → Info → '
     'Board); für die V3 (neuer Chip) den Eintrag darunter nehmen. Kein Zigbee-Steckplatz, Ton noch aus. Beta: an echter Hardware noch '
     'nicht getestet',
     'ESP32-P4', 'panel-guition-jc8012.bin', 'guition-jc8012', False),
    ('gj10r3', 'panel', 'Guition JC8012P4A1 10,1" V3 (Beta)', 'Wie oben, aber für die Platine V3 mit ESP32-P4 der '
     'Chip-Revision v3.x. Startet sie nicht, hat das Board den älteren Chip: dann den Eintrag darüber nehmen. Beta: an '
     'echter Hardware noch nicht getestet',
     'ESP32-P4', 'panel-guition-jc8012-r3.bin', 'guition-jc8012-r3', False),
    ('ws7', 'panel', 'Waveshare 7" (7B)', 'ESP32-S3, 1024 × 600. Ab 0.2.27 neue Speicheraufteilung (2 × 6 MB): einmal „Nur Firmware“ hier im Online-Flasher – Einstellungen bleiben, Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start von selbst um (Beta). Updates über die App gehen danach wie gewohnt', 'ESP32-S3', 'panel-waveshare-7b.bin', 'waveshare-7b', False),
    ('ws43b', 'panel', 'Waveshare 4,3" (4.3B, Beta)', 'ESP32-S3-Touch-LCD-4.3B, 800 × 480 – läuft an 7–36 V, RS485 '
     '(GPIO 43/44), CAN und je 2 Ein-/Ausgänge. Ab 0.2.27 neue Speicheraufteilung (2 × 6 MB): einmal „Nur Firmware“ hier im Online-Flasher – Einstellungen bleiben, Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start von selbst um (Beta). Updates über die App gehen danach wie gewohnt. Beta: an echter Hardware noch nicht getestet',
     'ESP32-S3', 'panel-waveshare-43b.bin', 'waveshare-43b', False),
    ('ws7800', 'panel', 'Waveshare 7" mit 800 × 480 (ohne B, Beta)', 'ESP32-S3-Touch-LCD-7 – das 7" OHNE „B“ (800 × 480). '
     'RS485 an GPIO 15/16, CAN an GPIO 19/20 statt der Buchse „USB“ (Flashen über „UART“). Für das 7B (1024 × 600) den '
     'Eintrag oben nehmen. Ab 0.2.27 neue Speicheraufteilung (2 × 6 MB): einmal „Nur Firmware“ hier im Online-Flasher – Einstellungen bleiben, Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start von selbst um (Beta). Updates über die App gehen danach wie gewohnt. Beta: an echter Hardware noch nicht getestet',
     'ESP32-S3', 'panel-waveshare-7-800.bin', 'waveshare-7-800', False),
    ('ec7s3', 'panel', 'CrowPanel Advance 7" mit ESP32-S3 (Beta)', 'Elecrow DIS02170A, 800 × 480 – das 7" mit ESP32-S3 '
     '(nicht der P4!). Platine V1.0–V1.5, Licht und Touch über den Hilfs-Controller; SD-Karte nur mit Funktionsschalter auf '
     '„SD“. Ab 0.2.27 neue Speicheraufteilung (2 × 6 MB): einmal „Nur Firmware“ hier im Online-Flasher – Einstellungen bleiben, Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start von selbst um (Beta). Updates über die App gehen danach wie gewohnt. Beta: an echter Hardware noch nicht getestet',
     'ESP32-S3', 'panel-crowpanel-s3-7.bin', 'crowpanel-s3-7', False),
    ('ws7v', 'panel', 'Waveshare 7" – Victron-Edition', 'ESP32-S3, nur Victron/Gas/Akkus/Shelly (Beta)', 'ESP32-S3', None,
     'waveshare-7b-victron', False),
    ('rund', 'panel', 'CrowPanel 1,46" rund', 'ESP32-S3, 360 × 360 mit Drehknopf (inkl. Home Assistant Beta). Ab 0.2.27 neue Speicheraufteilung (2 × 6 MB): einmal „Nur Firmware“ hier im Online-Flasher – Einstellungen bleiben, Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start von selbst um (Beta). Updates über die App gehen danach wie gewohnt', 'ESP32-S3', 'panel-crowpanel-146.bin',
     'crowpanel-146', False),
    ('fn28', 'panel', 'Freenove 2,8" Touch (Beta)', 'Freenove FNK0104B (ESP32-S3), 320 × 240 – volles Panel mit allen '
     'Funktionen des runden Panels, 4 Kacheln je Bildschirm; eingerichtet wird im Browser. Beta: an echter Hardware noch '
     'nicht getestet. Ab 0.2.24 neue Speicheraufteilung (2 × 6 MB): „Nur Firmware“ behält die Einstellungen, '
     'Kachel-Anordnung und Regeln vorher sichern', 'ESP32-S3', 'panel-freenove-28.bin', 'freenove28-panel', False),
    ('sat32', 'sat', 'Satellit ESP32', 'ESP32 (z. B. DevKit, WROOM). Ab 0.2.27 ein großer Programmbereich: Updates nur noch per USB hier im Online-Flasher („Nur Firmware“ – Einstellungen bleiben)', 'ESP32', 'satellit-esp32.bin', 'esp32', False),
    ('satc3', 'sat', 'Satellit ESP32-C3', 'ESP32-C3 (z. B. Super Mini). Ab 0.2.27 ein großer Programmbereich: Updates nur noch per USB hier im Online-Flasher („Nur Firmware“ – Einstellungen bleiben)', 'ESP32-C3', 'satellit-esp32-c3.bin', 'esp32-c3', False),
    ('satc3o', 'sat', 'Satellit ESP32-C3 mit OLED', 'ESP32-C3 mit 0,42"-OLED (72 × 40). Ab 0.2.27 ein großer Programmbereich: Updates nur noch per USB hier im Online-Flasher („Nur Firmware“ – Einstellungen bleiben)', 'ESP32-C3', 'satellit-esp32-c3-oled.bin', 'esp32-c3-oled', False),
    ('satc6', 'sat', 'Satellit ESP32-C6', 'ESP32-C6. Ab 0.2.27 ein großer Programmbereich: Updates nur noch per USB hier im Online-Flasher („Nur Firmware“ – Einstellungen bleiben)', 'ESP32-C6', 'satellit-esp32-c6.bin', 'esp32-c6', False),
    ('satc5', 'sat', 'Satellit ESP32-C5 (Beta)', 'Waveshare ESP32-C5-Zero und ESP32-C5-MINI-KIT, WLAN 6 auf 2,4 und 5 GHz. Am C5-Zero lässt sich in der Weboberfläche die externe Antenne wählen. Updates per USB hier im Online-Flasher („Nur Firmware“ – Einstellungen bleiben). Beta: an keinem Board getestet', 'ESP32-C5', 'satellit-esp32-c5.bin', 'esp32-c5', False),
    ('satc5w', 'sat', 'Satellit Waveshare ESP32-C5-WIFI6-KIT (Beta)', 'Das große C5-Board (ESP32-C5-WROOM-1, 16/32 MB Flash, 8 MB PSRAM): mehr Pins, voller Umfang, Updates auch über die Weboberfläche. Flashen über die Buchse „UART“. Beta: an keinem Board getestet', 'ESP32-C5', 'satellit-esp32-c5-wifi6kit.bin', 'esp32-c5-wroom', False),
    ('sats3', 'sat', 'Satellit ESP32-S3', 'ESP32-S3 (DevKitC-1). Ab 0.2.27 ein großer Programmbereich: Updates nur noch per USB hier im Online-Flasher („Nur Firmware“ – Einstellungen bleiben)', 'ESP32-S3', 'satellit-esp32-s3.bin', 'esp32-s3', False),
    ('relay', 'sat', '16-Relais-Platine', 'ESP32 mit 2 × 74HC595. Ab 0.2.27 größerer Programmbereich mit Updater: einmal per USB-TTL-Adapter „Nur Firmware“ (Einstellungen bleiben), danach Updates wieder über die Weboberfläche', 'ESP32', 'satellit-relay16.bin', 'esp32-relay16', False),
    ('relay8', 'sat', 'Waveshare 8-Relais (ESP32-S3-ETH-8DI-8RO, Beta)', 'ESP32-S3 mit 8 Relais und 8 Eingängen (Optokoppler), RS485. Relais und Eingänge werden beim ersten Start angelegt. Flashen über USB-C. Beta: an keiner Platine getestet', 'ESP32-S3', 'satellit-relay8-ws.bin', 'esp32-s3-relay8', False),
    ('shunt', 'sat', 'SmartShunt-Satellit', 'ESP32-C3 Super Mini + INA228 (Beta). Ab 0.2.26 neue Speicheraufteilung mit Updater: einmal hier aufspielen („Nur Firmware“ behält die Einstellungen)', 'ESP32-C3', 'satellit-shunt-c3.bin', 'shunt-c3', False),
    ('satcyd', 'sat', 'CYD-Satellit 2,8"', 'ESP32-2432S028R mit Anzeige. Ab 0.2.27 ein großer Programmbereich: Updates nur noch per USB hier im Online-Flasher („Nur Firmware“ – Einstellungen bleiben)', 'ESP32', 'satellit-cyd.bin', 'esp32-cyd', False),
    ('rdcyd', 'sat', 'Zusatzdisplay CYD 2,8"', 'zeigt Kacheln des Hauptpanels', 'ESP32', 'zusatzdisplay-cyd.bin', 'esp32-cyd-remote', True),
    ('satcydst', 'sat', 'CYD-Satellit 2,8" – ST7789-Display', 'Alternativ-Firmware für CYDs mit ST7789- statt ILI9341-Display – nur, wenn das Bild mit der normalen Firmware nicht stimmt (blass, falsche Farben, auf dem Kopf). Der CYD2USB mit USB-C braucht sie nicht, den erkennt die normale Firmware selbst (Beta)', 'ESP32', 'satellit-cyd-st7789.bin', 'esp32-cyd-st7789', False),
    ('rdcydst', 'sat', 'Zusatzdisplay CYD 2,8" – ST7789-Display', 'Alternativ-Firmware für CYDs mit ST7789-Display, zeigt Kacheln des Hauptpanels (Beta)', 'ESP32', 'zusatzdisplay-cyd-st7789.bin', 'esp32-cyd-remote-st7789', True),
    ('rdrund', 'sat', 'Zusatzdisplay rund 1,46"', 'CrowPanel 1,46" als Zusatzdisplay', 'ESP32-S3', 'zusatzdisplay-146.bin', 'crowpanel-146-remote', False),
    # Victron-Display (CYD, eigenstaendig): seit 0.2.68 hier statt im frueheren Beta-Repo. Aufteilung partitions_upd.csv
    # wie bisher -> "Nur Firmware" braucht keine Tabelle; Updates gehen auch ueber die Weboberflaeche (Datei aus ota/)
    ('vdcyd', 'sat', 'Victron-Display CYD 2,8" (Victron Edition)', 'ESP32-2432S028R („Cheap Yellow Display“) als eigenständiges '
     'Display ohne Panel: Cerbo GX per WLAN, Victron-Geräte, Gas, Akkus und Power Stations per Bluetooth – als Kacheln, '
     'eingerichtet im Browser (WLAN „SOC-Victron-…“, Passwort panelsat, Seite 4.3.2.1). Deutsch oder Englisch. Updates: '
     'hier „Nur Firmware“ (Einstellungen bleiben) oder in der Weboberfläche des Displays die Datei aus release/ota/ '
     'hochladen. Bis 0.2.60 im eigenen Projekt „Victron Beta“ – Geräte von dort einfach hier aktualisieren',
     'ESP32', 'victron-display-cyd.bin', 'esp32-cyd-victron', True),
    ('vdcydst', 'sat', 'Victron-Display CYD 2,8" – ST7789-Display', 'Alternativ-Firmware für CYDs mit ST7789- statt '
     'ILI9341-Display – nur, wenn das Bild mit der normalen Firmware nicht stimmt (blass, falsche Farben, auf dem Kopf). Beta',
     'ESP32', 'victron-display-cyd-st7789.bin', 'esp32-cyd-victron-st7789', True),
    ('h2', 'sat', 'Funkmodul ESP32-H2 (Zigbee + Bluetooth)', 'Steckmodul für den P4 bzw. das runde Panel (eigener USB-Anschluss). Eine Firmware für beides: ab Werk Zigbee direkt; am P4 lässt es sich stattdessen als Bluetooth-Funkteil des Panels nutzen (Editor → RS485 → „H2-Steckplatz“, Beta) – das Panel schaltet das Modul selbst um, kein neues Aufspielen nötig', 'ESP32-H2',
     'zigbee-modul-h2.bin', None, False),
    ('btc3', 'sat', 'Bluetooth-Modul ESP32-C3 Super Mini (Beta)', 'Wird zum Bluetooth-Funkteil eines Panels (P4 und S3): Suche und Verbindungen (Akkus, Truma, Hymer, Victron, Sensoren) laufen über eine normale RX/TX-Leitung direkt Pin an Pin, der eigene Funkteil des Panels bleibt aus – mehr Funkzeit und Speicher für das WLAN. Ab Werk RX 20 / TX 21, andere Pins per USB-Befehl „pins RX TX“. Im Editor → RS485 → „Externes Bluetooth-Modul“ die Panel-Pins eintragen und einschalten. Beta: am CrowPanel 7" P4 getestet, an S3-Panels noch nicht', 'ESP32-C3', 'bt-modul-c3.bin', 'esp32-c3-btmod', False),
]
APP_OFFSET = 0x10000
OTADATA_OFFSET = 0xE000
UPDATER_OFFSET = 0x2F0000


def read_versions():
    rel, lok = {}, {}
    p = os.path.join(ROOT, 'release', 'versionen.txt')
    if os.path.exists(p):
        for line in open(p, encoding='utf-8'):
            m = re.match(r'(\S+)\s+(\S+)', line)
            if m:
                rel[m.group(1)] = m.group(2)
    p = os.path.join(ROOT, 'release', 'lokal', 'stand.txt')
    if os.path.exists(p):
        for line in open(p, encoding='utf-8'):
            parts = re.split(r'\s{2,}', line.strip())
            if len(parts) >= 3:
                lok[parts[0]] = (parts[1], parts[2])
    return rel, lok


def manifest(name, version, chip, parts, erase):
    # erase=True (Komplett): immer alles loeschen. erase=False (Update): esp-web-tools muss FRAGEN (Haekchen ab Werk
    # aus) – ohne Abfrage loescht esp-web-tools bei Geraeten ohne Improv IMMER den ganzen Flash (Einstellungen weg).
    return {
        'name': name,
        'version': version,
        'new_install_prompt_erase': not erase,
        'new_install_improv_wait_time': 0,
        'builds': [{'chipFamily': chip, 'parts': [{'path': p, 'offset': o} for p, o in parts]}],
    }


def test_sources(did):
    """Vorhandene Testfassungen aus release/test/ fuer dieses Geraet."""
    return [x for x in TESTS.get(did, []) if os.path.exists(os.path.join(ROOT, 'release', 'test', x[1]))]


def build_online(rel, boot):
    """Geraeteliste + Manifeste fuer den Online-Flasher (GitHub Pages): https://<user>.github.io/<repo>/flasher/"""
    # Ohne PlatformIO-Framework (GitHub-Lauf): die schon im Repo liegende Startauswahl weiterverwenden
    keep = None
    old_boot = os.path.join(ONLINE, 'boot_app0.bin')
    if not os.path.exists(boot) and os.path.exists(old_boot):
        keep = open(old_boot, 'rb').read()
    if os.path.isdir(ONLINE):
        shutil.rmtree(ONLINE)
    os.makedirs(os.path.join(ONLINE, 'm'))
    have_boot = os.path.exists(boot) or keep is not None
    if os.path.exists(boot):
        shutil.copyfile(boot, os.path.join(ONLINE, 'boot_app0.bin'))
    elif keep is not None:
        open(old_boot, 'wb').write(keep)
    up = '../../../'   # von flasher/online/m/ zum Repo-Wurzelordner
    boot_part = [(up + 'flasher/online/boot_app0.bin', OTADATA_OFFSET)] if have_boot else []
    out = []
    for did, sec, name, desc, chip, relf, env, updater in DEVICES:
        dev = {'id': did, 'sec': sec, 'name': name, 'desc': desc, 'chip': chip, 'src': []}
        def rel_src(key, label, f):
            if not f or not os.path.exists(os.path.join(ROOT, 'release', f)):
                return
            v = rel.get(f, '?')
            s = {'key': key, 'label': label, 'version': v}
            mk = 'm/%s-%s-komplett.json' % (did, key)
            json.dump(manifest(name, v, chip, [(up + 'release/' + f, 0)], True), open(os.path.join(ONLINE, mk), 'w'))
            s['komplett'] = mk
            if os.path.exists(os.path.join(ROOT, 'release', 'ota', f)) and did not in ('h2', 'h2bt'):
                extra = []
                ex = UPD_EXTRA.get(did, [])
                if ex and all(os.path.exists(os.path.join(ROOT, 'release', 'ota', x)) for x, _ in ex):
                    extra = [(up + 'release/ota/' + x, o) for x, o in ex]
                mk = 'm/%s-%s-update.json' % (did, key)
                json.dump(manifest(name, v, chip, extra + boot_part + [(up + 'release/ota/' + f, APP_OFFSET)], False),
                          open(os.path.join(ONLINE, mk), 'w'))
                s['update'] = mk
            dev['src'].append(s)
        if did in REVS:
            for rk, base, rl, _env in REVS[did]:
                rel_src(rk, rl + ' · Deutsch', base + '.bin')
                for lk, lf, ll in _langs(base):
                    rel_src(rk + '-' + lk, rl + ' · ' + ll, lf)
        else:
            rel_src('release', 'Deutsch' if did in LANGS else 'Aktuelle Version', relf)
            for lk, lf, ll in LANGS.get(did, []):
                rel_src('release-' + lk, ll, lf)
        for key, full, upd, label in test_sources(did):
            s = {'key': key, 'label': label, 'version': 'Test'}
            mk = 'm/%s-%s-komplett.json' % (did, key)
            json.dump(manifest(name + ' (Test)', 'Test', chip, [(up + 'release/test/' + full, 0)], True), open(os.path.join(ONLINE, mk), 'w'))
            s['komplett'] = mk
            if os.path.exists(os.path.join(ROOT, 'release', 'test', upd)):
                mk = 'm/%s-%s-update.json' % (did, key)
                json.dump(manifest(name + ' (Test)', 'Test', chip, boot_part + [(up + 'release/test/' + upd, APP_OFFSET)], False),
                          open(os.path.join(ONLINE, mk), 'w'))
                s['update'] = mk
            dev['src'].append(s)
        if dev['src']:
            out.append(dev)
    json.dump({'devices': out}, open(os.path.join(ONLINE, 'geraete.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    print('Online-Flasher: %d Geräte (flasher/online/)' % len(out))


def add_sources(dev, did, rk, rl, relf, env, updater, rel, lok, have_boot):
    """Quellen "GitHub-Release" und "Lokal gebaut" einer Firmware fuer den lokalen Flasher (rk/rl: Chip-Revision)."""
    name, chip = dev['name'], dev['chip']
    sfx = '-' + rk if rk and rk != 'release' else ''
    lab = rl + ' · ' if rl else ''
    up = '../../../'   # Pfade relativ zum Manifest (flasher/gen/m/) -> Projektordner
    upd_lokal = os.path.join(ROOT, 'release', 'lokal', 'esp32-updater@0x2F0000.bin')
    upd_rel = os.path.join(ROOT, 'release', 'ota', 'updater-esp32.bin')
    if relf and os.path.exists(os.path.join(ROOT, 'release', relf)):
        v = rel.get(relf, '?')
        s = {'key': 'release' + sfx, 'label': lab + 'GitHub-Release', 'version': v}
        mk = 'm/%s-release%s-komplett.json' % (did, sfx)
        json.dump(manifest(name, v, chip, [(up + 'release/' + relf, 0)], True), open(os.path.join(GEN, mk), 'w'))
        s['komplett'] = mk
        ota = os.path.join(ROOT, 'release', 'ota', relf)
        if os.path.exists(ota) and did not in ('h2', 'h2bt'):
            parts = ([(up + 'flasher/gen/boot_app0.bin', OTADATA_OFFSET)] if have_boot else []) + [(up + 'release/ota/' + relf, APP_OFFSET)]
            mk = 'm/%s-release%s-update.json' % (did, sfx)
            json.dump(manifest(name, v, chip, parts, False), open(os.path.join(GEN, mk), 'w'))
            s['update'] = mk
        dev['src'].append(s)
    if env and os.path.exists(os.path.join(ROOT, 'release', 'lokal', env + '.bin')):
        v, when = lok.get(env, ('?', ''))
        s = {'key': 'lokal' + sfx, 'label': lab + 'Lokal gebaut', 'version': v, 'when': when}
        parts = [(up + 'release/lokal/%s.bin' % env, 0)]
        if updater and os.path.exists(upd_lokal):
            parts.append((up + 'release/lokal/esp32-updater@0x2F0000.bin', UPDATER_OFFSET))
        elif updater and os.path.exists(upd_rel):
            parts.append((up + 'release/ota/updater-esp32.bin', UPDATER_OFFSET))
        mk = 'm/%s-lokal%s-komplett.json' % (did, sfx)
        json.dump(manifest(name, v, chip, parts, True), open(os.path.join(GEN, mk), 'w'))
        s['komplett'] = mk
        if os.path.exists(os.path.join(ROOT, 'release', 'lokal', env + '-update.bin')):
            parts = ([(up + 'flasher/gen/boot_app0.bin', OTADATA_OFFSET)] if have_boot else []) + \
                    [(up + 'release/lokal/%s-update.bin' % env, APP_OFFSET)]
            mk = 'm/%s-lokal%s-update.json' % (did, sfx)
            json.dump(manifest(name, v, chip, parts, False), open(os.path.join(GEN, mk), 'w'))
            s['update'] = mk
        dev['src'].append(s)


def main():
    if os.path.isdir(GEN):
        shutil.rmtree(GEN)
    os.makedirs(os.path.join(GEN, 'm'))
    # Startauswahl (otadata mit app0): sorgt dafuer, dass nach einem Netz-Update (app1) wieder app0 startet
    boot = os.path.join(os.path.expanduser('~'), '.platformio', 'packages', 'framework-arduinoespressif32', 'tools',
                        'partitions', 'boot_app0.bin')
    have_boot = os.path.exists(boot)
    if have_boot:
        shutil.copyfile(boot, os.path.join(GEN, 'boot_app0.bin'))
    rel, lok = read_versions()
    out = []
    for did, sec, name, desc, chip, relf, env, updater in DEVICES:
        dev = {'id': did, 'sec': sec, 'name': name, 'desc': desc, 'chip': chip, 'src': []}
        if did in REVS:
            for rk, base, rl, renv in REVS[did]:
                add_sources(dev, did, rk, rl, base + '.bin', renv, updater, rel, lok, have_boot)
        else:
            add_sources(dev, did, '', '', relf, env, updater, rel, lok, have_boot)
        out.append(dev)
    json.dump({'devices': out}, open(os.path.join(GEN, 'geraete.json'), 'w', encoding='utf-8'), ensure_ascii=False, indent=1)
    n = sum(1 for d in out if d['src'])
    print('Flasher: %d von %d Geräten mit Firmware (flasher/gen/)' % (n, len(out)))
    build_online(rel, boot)


if __name__ == '__main__':
    main()
