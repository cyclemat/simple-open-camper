# SOC BT-Check (Android)

*(Beta – Suchen, Auslesen, Leseanfragen und Bericht an einem Handy mit einem Akku getestet / scanning, reading, read requests and the report tested on one phone with one battery)*

## Deutsch

Kleine Android-App, die ein Bluetooth-Gerät (z. B. einen Akku) ausliest und alles, was wir für die Einbindung ins
Panel brauchen, als Textbericht weitergibt – per WhatsApp, E-Mail oder Discord. Sie ersetzt die Bildschirmfotos aus
nRF Connect.

**Fertige App:** [`tools/soc-bt-check.apk`](../soc-bt-check.apk) – aufs Handy kopieren und installieren
(„Installation aus unbekannten Quellen“ erlauben). Ab Android 7.

**Bedienung**

1. Hersteller-App des Geräts schließen (die meisten Geräte lassen nur eine Verbindung zu).
2. „Geräte suchen“ tippen und dicht ans Gerät stellen – es steht dann oben in der Liste.
3. Gerät antippen. Die App liest Werbedaten, Dienste und lesbare Werte, schaltet alle Meldungen (Notify) ein und
   hört 15 Sekunden mit.
4. „Teilen“ tippen und den Bericht schicken.

**Schalter „Bekannte Leseanfragen probieren“:** nur bei Akkus einschalten. Die App schickt dann zusätzlich die
Leseanfragen von LiTime, JBD, JK und Daly an die Dienste `FFE0`, `FFF0` und `FF00` und hält fest, ob eine Antwort
kommt. Das sind reine Abfragen, die am Akku nichts ändern.

**Was im Bericht steht:** Name, Bluetooth-Adresse, Signalstärke, rohe Werbedaten, alle Dienste mit ihren Einträgen
und gelesenen Werten, alle empfangenen Meldungen mit Zeit. Die Adresse kannst du vor dem Teilen aus dem Text löschen.

**Selbst bauen:** `python tools/bt-check/build_apk.py` – ohne Gradle, nur mit Java 17 und den Android-Build-Tools
(Ordner über die Umgebungsvariable `SOC_ANDROID`, Einzelheiten oben im Skript).

## English

Small Android app that reads a Bluetooth device (e.g. a battery) and passes on everything we need to support it in
the panel as a text report – via WhatsApp, e-mail or Discord. It replaces the nRF Connect screenshots.

**Ready-made app:** [`tools/soc-bt-check.apk`](../soc-bt-check.apk) – copy to the phone and install (allow
"install from unknown sources"). Android 7 or newer.

**How to use**

1. Close the device's manufacturer app (most devices accept one connection only).
2. Tap "Scan for devices" and stand close to the device – it will be at the top of the list.
3. Tap the device. The app reads advertising data, services and readable values, enables all notifications and
   listens for 15 seconds.
4. Tap "Share" and send the report.

**Switch "Try known read requests":** enable for batteries only. The app then also sends the read requests of
LiTime, JBD, JK and Daly to the services `FFE0`, `FFF0` and `FF00` and records whether an answer arrives. These only
query data and change nothing on the battery.

**What the report contains:** name, Bluetooth address, signal strength, raw advertising data, all services with
their characteristics and read values, all received notifications with time. You can delete the address from the
text before sharing.

**Build it yourself:** `python tools/bt-check/build_apk.py` – without Gradle, only Java 17 and the Android build
tools (folder via the environment variable `SOC_ANDROID`, details at the top of the script).
