# Installation und Flashen

## 📦 Installation

1. VS Code und PlatformIO installieren, diesen Ordner öffnen (Pfad ohne Leerzeichen, z. B. `C:\zp\simply-open-camper`).
2. Board über die USB-C-Buchse **„UART“** anschließen – dort kommen auch die Logs an.
3. Umgebung wählen: `waveshare-7b`, `crowpanel-p4` oder `crowpanel-146` (im PlatformIO-Menü), dann
   **PlatformIO: Upload**. Beim Waveshare dauert der **erste Build 10–20 Minuten**, weil das Arduino-Framework mit
   eigenen Einstellungen neu gebaut wird (XIP aus PSRAM gegen Bildflackern, NAT für den Kombi-Modus).
4. Vor dem Hochladen fragt das Terminal nach **Enter** – Zeit zum Anstecken.
5. Danach führt das Panel durch die Einrichtung.
6. Beim ersten Öffnen des Editors (`http://<panel>/`) ein eigenes **Zugangspasswort** festlegen (ab Werk
   `panelsat`). Vergessen? Am Panel unter **Einstellungen → Netzwerk** zurücksetzen (rundes Panel: seriell `webpw`).

> ⚠️ **Alle P4-Panels: Funkchip-Firmware dringend aktualisieren!** WLAN und Bluetooth laufen beim P4 über einen
> eigenen Funkchip (ESP32-C6) mit **eigener Firmware**. Das Flashen oben betrifft nur das Panel – der Funkchip
> behält die Firmware, mit der das Board ausgeliefert wurde, und die ist oft alt und passt nicht zur
> Panel-Firmware. **Deshalb gleich nach dem ersten Flashen** (und nach größeren Panel-Updates wieder nachsehen):
> am Panel unter **Einstellungen → Info → Funkmodul** bzw. im Editor unter **Info** den Knopf **„Unsere
> Funkchip-Firmware laden“** drücken. Das Panel holt die passende Funkchip-Firmware aus dem Internet und schreibt
> sie selbst (etwa eine Minute, WLAN muss verbunden sein, Strom nicht trennen), danach startet es neu. Eine
> veraltete Funkchip-Firmware kann WLAN-Abbrüche und fehlende Bluetooth-Geräte verursachen; außerdem lässt sich
> Bluetooth damit nicht abschalten. Der Online-Flasher kann den Funkchip nicht erreichen. Mehr dazu:
> [Weboberfläche](Weboberflaeche), [Fehlersuche](Fehlersuche).

### 📁 Fertige Firmware ohne neu zu bauen

**⚡ [Online-Flasher](https://cyclemat.github.io/simple-open-camper/flasher/) (am einfachsten):** im Browser öffnen (Chrome oder Edge am PC), Gerät per USB anschließen,
Firmware wählen – ohne Download und ohne Installation. Bereiche **Panels** und **Satelliten und Zubehör**, je Gerät
**„Nur Firmware (Update)“** (Einstellungen bleiben) oder **„Komplett (neu einrichten)“**; P4 und rundes Panel
zusätzlich auf **Español** und **Français**.

> ⚠️ **Alle S3-Panels ab 0.2.27: neue Speicheraufteilung** *(Beta)* – Waveshare 7B, 4.3B, 7" 800 × 480, CrowPanel
> Advance 7" (S3) und das runde CrowPanel 1,46" bekommen wie P4 und Freenove 2 × 6 MB Programm statt 2 × 4 MB (das
> Dateisystem wird dafür kleiner: 3,9 statt 7,9 MB). Einmal mit dem Online-Flasher **„Nur Firmware (Update)“**
> aufspielen – das schreibt die neue Aufteilung mit. Die **Einstellungen bleiben**, und **Kachel-Anordnung, Regeln und
> Bilder ziehen beim ersten Start von selbst um** (das Panel liest das alte Dateisystem und schreibt es neu; der erste
> Start dauert dadurch etwas länger). Sicherheitshalber vorher trotzdem sichern (Einstellungen → Sicherung auf SD).
> Updates über die App gehen auch mit der alten Aufteilung weiter, solange die Firmware hineinpasst – sonst meldet das
> Panel, dass einmal der Online-Flasher nötig ist.

> ⚠️ **P4 ab 0.2.65: Speicheraufteilung 2 × 7 MB** *(Beta)* – die Firmware wuchs über 6 MB (Waveshare 4", NMEA-2000-
> Edition, Sprachversionen). Einmal mit dem Online-Flasher **„Nur Firmware (Update)“** aufspielen – das schreibt die neue
> Aufteilung mit. Die **Einstellungen bleiben**, **Kachel-Anordnung, Regeln und Bilder ziehen beim ersten Start von
> selbst um** (das Dateisystem wird dafür kleiner: 1,9 statt 3,9 MB). Sicherheitshalber vorher sichern (Einstellungen →
> Sicherung auf SD). Updates über die App gehen mit der alten Aufteilung weiter, solange die Firmware unter 6 MB bleibt –
> sonst meldet das Panel, dass einmal der Online-Flasher nötig ist.

> ⚠️ **P4 ab 0.2.7: neue Speicheraufteilung** (2 × 6 MB Programm statt 2 × 4 MB, die Firmware passte nicht mehr).
> Einmal mit dem Online-Flasher **„Nur Firmware (Update)“** aufspielen – das schreibt die neue Aufteilung mit,
> die **Einstellungen bleiben** (WLAN, Geräte, Passwörter). Das **Dateisystem ist danach leer**: Kachel-Anordnung,
> Regeln, Hintergrund- und Logo-Bilder vorher sichern (Einstellungen → Sicherung auf SD) und danach zurückspielen.
> Ein Update über die Weboberfläche lehnt ein P4 mit alter Aufteilung mit „Datei zu groß“ ab – dann einmal per USB.

**Web-Flasher auf dem eigenen Rechner:** Doppelklick auf **`flasher.bat`** im Projektordner (bzw. `python tools/flasher.py`).
Das startet einen kleinen Webserver nur für diesen Rechner und öffnet **http://localhost:8765/flasher/** – mit den
Bereichen **Panels** und **Satelliten und Zubehör**. Je Gerät wählbar: Firmware aus dem **GitHub-Release** oder die
hier **lokal gebaute** (neuester Stand), und **„Nur Firmware (Update)“** (Einstellungen bleiben) oder **„Komplett (neu
einrichten)“** (alles gelöscht). Gerät per USB anschließen, Knopf drücken, Anschluss wählen – Chrome oder Edge am PC.

Jeder Build legt seine Dateien zusätzlich in **`release/lokal/`** ab (nicht im Git) – je Umgebung immer nur die
neueste:

| Datei | Wofür |
|---|---|
| `<umgebung>.bin` | Komplettdatei (Bootloader, Partitionen, App) – mit esptool ab Adresse `0x0` schreiben. **Löscht die Einstellungen** (nur für neue Geräte) |
| `<umgebung>-update.bin` | nur die App – für Updates über die Weboberfläche des Geräts, oder per USB an Adresse `0x10000` (Einstellungen bleiben) |
| `esp32-updater@0x2F0000.bin` | kleiner Updater der 4-MB-Geräte, an die angegebene Adresse |
| `stand.txt` | Version und Zeitpunkt je Umgebung |

Beispiele: neues Gerät `esptool --port COM11 write-flash 0x0 release/lokal/esp32-relay16.bin`,
eingerichtetes Gerät (Einstellungen behalten) `esptool --port COM11 write-flash 0x10000 release/lokal/esp32-relay16-update.bin`
