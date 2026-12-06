# App „S.O.C. Live“ (Android)

### 📲 App „S.O.C. Live“ (Android) *(Beta)*

Das Panel aufs Handy – zu Hause, auf dem Campingplatz und unterwegs über Mobilfunk. Die App zeigt die Kacheln **genau
so, wie das Panel sie berechnet** (Werte, Farben, Pegel), quer über den ganzen Bildschirm.

<p><img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/app/live.png" width="49%" alt="S.O.C. Live – Kacheln wie am Panel"> <img src="https://github.com/cyclemat/simple-open-camper/raw/main/assets/app/detail.png" width="49%" alt="S.O.C. Live – alle Werte eines Akkus"></p>

- **Antippen** schaltet Licht und Steckdosen; bei Messwerten (Akku, Victron, Gas, Sensoren) öffnet sich ein
  Fenster mit **allen Werten** – beim Akku z. B. Ladezustand, Spannung, Strom, Leistung, Temperatur und Zellen.
- **Heizung antippen** *(ab 0.2.27, Beta)*: Werte und Bedienung wie am Panel – Ein/Aus, Solltemperatur, Stufe,
  Boiler, Energie (CP Plus, Combi direkt, iNet X, iNet Box, Alde, auch am Satelliten).
- **Lange drücken** auf ein dimmbares Licht: Helligkeit.
- **Tailscale ist eingebaut** – die Tailscale-App wird nicht gebraucht, kein offener Port am Router.
- Das Zugangspasswort des Panels gibst du einmal ein, die App merkt es sich (nur auf dem Handy).

> 🏪 **Noch nicht im App Store bzw. bei Google Play:** Das Veröffentlichen in den Stores kostet Geld (bei Apple
> 99 € im Jahr). Wir sind mit einem Partner dabei, die Apps dorthin zu bringen. Bis dahin gibt es sie hier zum
> Herunterladen.
>
> 🍏 **iPhone und iPad:** die App gibt es auch für Apple – siehe [iPhone und iPad](iPhone).

**Installieren und einrichten** · alle Versionen und Quellcode: [soc-live-android](https://github.com/cyclemat/soc-live-android)

1. [`soc-live.apk`](https://github.com/cyclemat/soc-live-android/releases/latest/download/soc-live.apk) aufs Handy laden und öffnen (Android 7 oder neuer, 64 Bit;
   „Installation aus unbekannten Quellen“ einmal erlauben).
2. Hinweise lesen und bestätigen.
3. **„Mit Tailscale anmelden“** – der Browser öffnet die Tailscale-Anmeldung, das Handy erscheint als **soc-live** in
   deinem Tailnet. Noch kein Konto? **„Tailscale-Konto erstellen“** (für private Nutzung kostenlos).
4. Die App **sucht das Panel im Tailnet** und verbindet sich; bei mehreren Panels tippst du es an.
   Voraussetzung: am Panel ist Tailscale an, mit demselben Konto (siehe [Tailscale](Tailscale)).
5. Beim ersten Mal fragt das Panel nach seinem Zugangspasswort – fertig.

**Ohne Tailscale** (nur im WLAN des Panels bzw. im selben Netz): beim ersten Start „Ohne Tailscale – nur im WLAN“ und
die Adresse eintragen (Panel-WLAN: `192.168.4.1`, sonst die IP aus Einstellungen → Netzwerk).

**Einstellungen:** Zurück-Taste **lange** drücken – Adresse, Tailscale an/aus, Panel neu suchen, Auth-Key (statt
Browser-Anmeldung), Bildschirm anlassen, Vollbild, gespeichertes Passwort löschen, von Tailscale abmelden.
Tailscale läuft nur, solange die App genutzt wird (nach 2 min im Hintergrund aus).
