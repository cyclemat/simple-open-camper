# SOC BT-Check (Android)

*(Beta – Suchen, Auslesen und Bericht an einem Handy getestet. Die Akku-Erkennung mit Werte-Anzeige (ab 0.2.0) ist nur am PC mit Testdaten geprüft, an keinem Akku / scanning, reading and the report tested on one phone. Battery detection with the value display (from 0.2.0) is only checked on the PC with test data, on no battery)*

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

**Schalter „Akku erkennen und Werte anzeigen“:** nur bei Akkus einschalten. Die App probiert dann die Leseanfragen
aller Akku-Typen durch, die das Panel kennt, und zeigt bei einem Treffer die Werte laufend an: Ladezustand,
Spannung, Strom, Leistung, Kapazität, Zellspannungen, Temperaturen, Zyklen, Schalter und Schutzmeldungen. Oben steht,
als welcher Typ der Akku erkannt wurde – so heißt er auch im Panel. „Bericht“ trennt die Verbindung und zeigt den
Textbericht mit den erkannten Werten. Das sind reine Abfragen, geschaltet oder verstellt wird nichts.

Bekannte Typen: JBD, JK, Daly/Bulltron, LiTime, ANT, Berger, BT-Battery (PowerBoozt, Wattstunde Nova), Super-B, Power Quarry, Renogy (Akku, Pro, Smart Shunt), Eco-Worthy, Vatrer, Enerdrive/TBS, Offgridtec/Topband/Wattstunde, SmartBat, WattCycle, ECTIVE, intAct, CTEK, Büttner und Liontron.
Antwortet keiner, sucht die App in den empfangenen Daten nach Feldern, die wie Zellspannungen oder eine
Gesamtspannung aussehen, und schreibt sie als Vermutung in den Bericht.

**Breite Suche (ab 0.2.1):** antwortet kein bekannter Typ, bietet die App an, die Leseanfragen aller Protokolle an
jeden Schreib-Eintrag des Geräts zu schicken (rund 30 Anfragen, etwa zwei Minuten) und jede Antwort festzuhalten.
In Dienste für Firmware-Updates schreibt sie nie. Welche Anfragen das sind, zeigt `test/ListRequests.java`.

**Standardwerte (ab 0.2.2):** antwortet kein Akku-Protokoll, deutet die App die allgemeinen Bluetooth-Dienste
lesbar – Ladestand (2A19) sowie Hersteller, Modell, Firmware, Seriennummer, Hard-/Software aus dem
Geräte-Informations-Dienst (180A). Das sind genau die „paar Werte“, die auch eine allgemeine Hersteller-App zeigt.
Sie stehen im Protokoll (`→ …`) und im Bericht unter „Standardwerte (Bluetooth)“.

**Feld „Geräte-Code“:** nur nötig bei CTEK Battery Sense, Büttner und JBD-Akkus mit Passwort.

**Protokolle nachpflegen:** jedes Protokoll ist eine Klasse in `src/de/simpleopencamper/btcheck/proto/` (reines
Java, ohne Android) und steht in `ProtosA/B/C`. Prüfen am PC: `test/TestA.java`, `TestB.java`, `TestC.java`.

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

**Switch "Detect battery and show values":** enable for batteries only. The app then tries the read requests of
all battery types the panel knows and, on a match, shows the values live: state of charge, voltage, current, power,
capacity, cell voltages, temperatures, cycles, switches and protection messages. The top line says which type was
detected – the same name the panel uses. "Report" disconnects and shows the text report including the detected
values. These only query data; nothing is switched or changed.

Known types: JBD, JK, Daly/Bulltron, LiTime, ANT, Berger, BT-Battery (PowerBoozt, Wattstunde Nova), Super-B, Power Quarry, Renogy (battery, Pro, Smart Shunt), Eco-Worthy, Vatrer, Enerdrive/TBS, Offgridtec/Topband/Wattstunde, SmartBat, WattCycle, ECTIVE, intAct, CTEK, Büttner and Liontron.
If none answers, the app looks for fields in the received data that look like cell voltages or a pack voltage and
adds them to the report as guesses.

**Wide search (from 0.2.1):** if no known type answers, the app offers to send the read requests of all protocols
to every writable characteristic of the device (about 30 requests, roughly two minutes) and records every answer.
It never writes to firmware-update services. `test/ListRequests.java` lists the requests.

**Standard values (from 0.2.2):** if no battery protocol answers, the app decodes the generic Bluetooth services in a
readable way – battery level (2A19) plus manufacturer, model, firmware, serial and hard-/software from the Device
Information service (180A). These are exactly the "few values" a generic manufacturer app shows. They appear in the
log (`→ …`) and in the report under "Standard values (Bluetooth)".

**Field "Device code":** only needed for CTEK Battery Sense, Büttner and JBD batteries with a password.

**Adding protocols:** each protocol is one class in `src/de/simpleopencamper/btcheck/proto/` (plain Java, no
Android), listed in `ProtosA/B/C`. PC checks: `test/TestA.java`, `TestB.java`, `TestC.java`.

**What the report contains:** name, Bluetooth address, signal strength, raw advertising data, all services with
their characteristics and read values, all received notifications with time. You can delete the address from the
text before sharing.

**Build it yourself:** `python tools/bt-check/build_apk.py` – without Gradle, only Java 17 and the Android build
tools (folder via the environment variable `SOC_ANDROID`, details at the top of the script).
