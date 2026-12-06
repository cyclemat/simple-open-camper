# Startbild

**Einstellungen → [Anzeige](Anzeige)**

### 🖼️ Startbild

Beim Start zeigt das Panel ein Startbild mit einem **Ladebalken** darüber *(Beta)*: Statuszeile, Prozent und – auf
den großen Panels – die Schritte WLAN, MQTT, Geräte und Oberfläche. Der Fortschritt ist echt (ein Schritt ist erst
fertig, wenn WLAN bzw. MQTT wirklich verbunden sind, jeweils mit Zeitgrenze); danach verschwindet das Bild von selbst
und der Speicher wird wieder frei. Antippen überspringt. Standard ist `assets/splash.jpg` (rund: `splash_round.jpg`
bzw. `splash_720.jpg`, 800 × 480: `splash_800.jpg`); eine eigene **`splash.jpg`** im Projektordner hat beim Bauen Vorrang. Das Bild als JPEG „baseline“ speichern (nicht „progressive“), am besten 1024×600 –
größere Bilder werden um 1/2, 1/4 oder 1/8 verkleinert.

### 📤 Eigenes Startbild hochladen *(seit 0.2.28, Beta)*

Ohne neu zu bauen: **Einstellungen → Anzeige → Startbild → Bild wählen …**

1. Ein beliebiges Bild wählen (Foto, Logo, Grafik – JPG, PNG, WebP).
2. **Größe:** „Bildschirm ausfüllen“ schneidet überstehende Ränder ab, „Ganz zeigen“ setzt das Bild mittig auf die
   gewählte **Hintergrundfarbe** (gut für Logos). Die Vorschau zeigt genau, was das Panel zeigt.
3. **Startbild übernehmen** – der Browser bringt das Bild auf die Bildschirmgröße und schickt es als JPEG ans Panel.
   Es erscheint ab dem **nächsten Start**.

- Gespeichert wird es auf der **SD-Karte** (`panel/splash.jpg`), ohne Karte im Panel. Man kann die Datei auch am PC
  auf die Karte legen – sie muss dann ein JPEG „baseline“ in genau der Bildschirmgröße sein.
- Unten im Bild liegt beim Start der Ladebalken – wichtige Teile des Bilds lieber in die Mitte oder nach oben.
- **Eingebautes Bild nehmen** löscht das eigene wieder. Ist die Datei kaputt, kommt automatisch das eingebaute Bild.
- Das eigene Startbild kommt mit in die **Sicherung** auf der SD-Karte.
- Nur an den Panels (Waveshare, P4, rund, Freenove) – nicht an den CYD-Zusatzdisplays und Satelliten.

---

← Zurück zu [Anzeige](Anzeige)
