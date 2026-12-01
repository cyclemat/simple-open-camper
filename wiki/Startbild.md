# Startbild

### 🖼️ Startbild

Beim Start zeigt das Panel ein Startbild mit einem **Ladebalken** darüber *(Beta)*: Statuszeile, Prozent und – auf
den großen Panels – die Schritte WLAN, MQTT, Geräte und Oberfläche. Der Fortschritt ist echt (ein Schritt ist erst
fertig, wenn WLAN bzw. MQTT wirklich verbunden sind, jeweils mit Zeitgrenze); danach verschwindet das Bild von selbst
und der Speicher wird wieder frei. Antippen überspringt. Standard ist `assets/splash.jpg` (rund: `splash_round.jpg`
bzw. `splash_720.jpg`, 800 × 480: `splash_800.jpg`); eine eigene **`splash.jpg`** im Projektordner hat beim Bauen Vorrang. Das Bild als JPEG „baseline“ speichern (nicht „progressive“), am besten 1024×600 –
größere Bilder werden um 1/2, 1/4 oder 1/8 verkleinert.

---
*Diese Seite wird aus der [README](https://github.com/cyclemat/simple-open-camper) erzeugt (`tools/make_wiki.py`) – Änderungen bitte dort.*
