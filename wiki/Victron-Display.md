# Victron Edition (eigene Firmware)

**Gehört zu [Victron](Victron)** · eigene Firmware

## 📟 Victron Edition (eigene schlanke Firmware)

Für alle, die nur **Victron, Gas und Akkus** sehen wollen, gibt es die **Simple Open Camper – Victron Edition**,
eine schlanke Firmware für das 2,8"-Display
ESP32-2432S028R („Cheap Yellow Display“, CYD-ESP32-2.8, rund 15 €): Cerbo GX per WLAN, Victron-Geräte, Truma LevelControl, Mopeka,
Akkus mit Bluetooth-BMS und Power Stations, dazu als Beta SuperSense, Simarine STRx, Ruuvi und SwitchBot – als Kacheln, ohne großes
Panel. **Deutsch oder Englisch.** Dieselbe Firmware gibt es auch für das Waveshare 7" mit Einstellungen am Bildschirm.
MultiPlus und Orion XS/Smart lassen sich dort auch bedienen (Orion: Ein/Aus und Ladestrom, Beta).

- **⚡ [Web-Flasher](https://cyclemat.github.io/simply-open-camper-victron-beta/)** – im Browser (Chrome/Edge) aufspielen,
  Sprache dort wählen
- Code, Anleitung und fertige Dateien: [simply-open-camper-victron-beta](https://github.com/cyclemat/simply-open-camper-victron-beta)
- Hier im Projekt: Umgebungen `satellite-cyd-victron` (Deutsch) und `satellite-cyd-victron-en` (Englisch)

### 📐 Wasserwaage am CYD *(ab 0.2.35, Beta, ungetestet)*

Die einzige neue Funktion, die das CYD noch bekommt. Sensor: ein **MPU-6050** (GY-521) direkt am Stecker **CN1** oder
ein **Ruuvi Tag** per Bluetooth.

| CN1 am CYD | MPU-6050 |
|---|---|
| 3,3 V | VCC |
| GND | GND |
| GPIO 27 | SDA |
| GPIO 22 | SCL |

Weboberfläche → **Wasserwaage**: einschalten, Sensor und Fahrzeug wählen, Maße eintragen, auf ebenem Platz den
**Nullpunkt** setzen und mit dem **Assistenten** die Einbaulage bestimmen. **Anzeige drehen** (0°/90°/180°/270°), wenn
das Display quer oder kopfüber eingebaut ist. Am Display die Kachel „Wasserwaage“ antippen = Vollbild mit Draufsicht und
Libelle, antippen schließt. Mehr zur Wasserwaage: [Wasserwaage](Wasserwaage).

---

← Zurück zu [Victron](Victron)
