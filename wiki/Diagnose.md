# 🩺 Diagnose-Seite

**[➜ Diagnose-Seite öffnen](https://cyclemat.github.io/simple-open-camper/diagnose/)** – läuft direkt im Browser
(Google Chrome oder Microsoft Edge am PC oder Mac), ohne Download und ohne Installation. Nichts wird hochgeladen:
alles bleibt auf deinem Rechner. Die Seite gibt es auf Deutsch, Englisch, Spanisch und Französisch. *(Beta, ab 0.2.65)*

## So geht's (wenn etwas nicht läuft)

1. Panel bzw. Satellit mit dem **USB-Kabel** an den Computer anschließen (dasselbe Kabel wie zum Flashen).
2. Auf **„Verbinden“** drücken und im Fenster das Gerät auswählen (meist „USB-SERIAL CH340“, „CP210x“ oder
   „USB JTAG/serial debug unit“).
3. **„Bericht erstellen“** drücken, dann **„Als Datei speichern“** – und die Datei mit einer kurzen Beschreibung
   (was hast du gemacht, was ist passiert?) auf [GitHub](https://github.com/cyclemat/simple-open-camper/issues) oder
   in [Discord](https://discord.gg/wvPvU5Mc6G) schicken.

Der Bericht enthält Zustand, Speicher, Startschritte, Aufgaben und die letzten Log-Zeilen. **MAC-Adressen,
WLAN-Namen, IP-Adressen und Gerätenamen werden unkenntlich gemacht** – lies ihn trotzdem kurz durch, bevor du ihn
veröffentlichst.

> Geht „Verbinden“ nicht: Ist der Anschluss in einem anderen Programm offen (z. B. Monitor in VS Code, ein zweiter
> Tab mit Flasher oder Diagnose)? Dieses erst schließen. Safari und Firefox können kein USB im Browser.

## Was die Seite sonst kann

Das brauchst du nur, wenn wir dich darum bitten:

- **Log** – alle Meldungen des Geräts live, Fehler rot, Warnungen orange, Neustarts blau. Filter, „Nur Fehler“,
  Speichern als Textdatei.
- **Absturz erkannt** – stürzt das Gerät ab (Watchdog, Guru Meditation …), erscheint ein roter Kasten mit dem
  Ausschnitt rund um den Absturz. Danach „Bericht erstellen“.
- **Befehle** – alle Diagnose-Befehle als Knöpfe, nach Themen geordnet (Allgemein, Netz, Bluetooth, Kabel & Busse,
  Fahrzeug/Heizung/Energie, Display, Updates). Auf dem Knopf steht, was er tut; Updates und Zurücksetzen fragen vorher
  nach. Manche Befehle gibt es nur mit dem passenden Modul – sonst antwortet das Gerät „Unbekannter Befehl“.
- **Bildschirmfoto** – holt das Bild, das das Panel gerade zeigt, und speichert es als PNG (dauert 5–80 s).
- **Bus-Mitschnitt** – siehe unten.

## Bus-Mitschnitt (CAN, NMEA 2000, LIN, RS485, NMEA 0183) *(Beta)*

Findet heraus, welche Nachricht auf einem Bus zu welcher Taste bzw. welchem Signal gehört – Grundlage, um ein neues
Gerät einzubauen. **Das Panel hört nur mit und sendet nichts auf den Bus.**

1. Bus wählen und einstellen:
   - **CAN / NMEA 2000:** CAN muss in der Weboberfläche unter **Einstellungen → CAN** eingeschaltet und mit Pins
     eingetragen sein. Bitrate wählen (NMEA 2000: fest 250 kbit/s).
   - **LIN, RS485, NMEA 0183:** nur den **RX-Pin** des Transceivers (z. B. LIN-Modul, RS485-Wandler) und die Baudrate
     angeben. Es geht auch der Pin eines Moduls, das gerade läuft. Das Panel braucht dafür eine freie serielle
     Schnittstelle – sind alle belegt, kurz ein Modul ausschalten.
2. **Anzahl der Signale/Tasten** eintragen und ihnen Namen geben (z. B. „Licht innen“, „Pumpe“).
3. **„Mitschnitt starten“** – zuerst 10 s **Ruhe**: nichts anfassen. So lernt die Seite, was sich von selbst ändert
   (Zähler, Messwerte).
4. Dann für jedes Signal: **einschalten, 2 s warten, ausschalten – 2- bis 3-mal**, danach „Weiter“.
5. Am Ende zeigt die Seite je Signal die **Kennung, das Byte und das Bit** (bei NMEA 0183 das Feld), das sich nur
   dabei geändert hat. **„Ergebnis speichern“** und **„Rohdaten speichern“** und beides an uns schicken.

Im Log steht beim Start, über welche Schnittstelle mitgehört wird (z. B. „UART3 RX 21 8N1“ oder „CAN TX 20 RX 19“).
Von Hand geht es auch über die serielle Konsole: `mitschnitt can [kbit]`, `mitschnitt lin <rx> [baud]`,
`mitschnitt rs485 <rx> [baud] [8e1]`, `mitschnitt nmea <rx> [baud]`, `mitschnitt stop`.

## Bluetooth-Gerät auslesen *(Beta, ab 0.2.70)*

Für **alle Bluetooth-Geräte, die das Panel noch nicht kennt** – Akkus, Heizungen, Laderegler, Sensoren, Gasmesser …
Die Seite verbindet sich direkt mit dem Gerät, liest Dienste, Werte und mitgeschickte Daten und macht daraus einen
Bericht, mit dem wir das Gerät einbauen können. Das ersetzt die Bildschirmfotos aus nRF Connect.

**[➜ Reiter „Bluetooth-Gerät auslesen“ öffnen](https://cyclemat.github.io/simple-open-camper/diagnose/#bt)** – geht
mit **Chrome auf Android** und mit Chrome oder Edge am PC/Mac (nicht iPhone/iPad, nicht Firefox).

1. Hersteller-App des Geräts ganz schließen und dicht ans Gerät stellen.
2. **„Gerät wählen und auslesen“** drücken und im Fenster das Gerät antippen.
3. Etwa 20 Sekunden warten, dann **„Teilen“** drücken und den Bericht per WhatsApp, Discord oder GitHub schicken.

- **Schalter „Leseanfragen bekannter Akkus senden“** – nur bei Akkus einschalten. Die Seite schickt dann zusätzlich
  die Leseanfragen von LiTime, JBD, JK und Daly und hält fest, ob eine Antwort kommt. Das sind reine Abfragen.
- **Grenzen des Browsers:** Er zeigt nur Dienste aus einer festen Liste gängiger Dienste (weitere lassen sich im Feld
  darunter eintragen), keine Bluetooth-Adresse und meist keine rohen Werbedaten.
- **Android-App „SOC BT-Check“** – sieht alles (auch Adresse, Werbedaten und unbekannte Dienste) und erstellt
  denselben Bericht: [`tools/soc-bt-check.apk`](https://github.com/cyclemat/simple-open-camper/tree/beta/tools)
  von Hand installieren. Quellcode: `tools/bt-check/`. *(Beta, an einem Handy getestet)*
  Ab App-Version 0.2.0 erkennt sie mit dem Schalter „Akku erkennen und Werte anzeigen“ die Akku-Typen, die das
  Panel kennt, und zeigt die Werte laufend an. *(Beta, nur am PC mit Testdaten geprüft)* Anleitung:
  [SOC BT-Check](BT-Check).

Siehe auch: [Fehlersuche und Wartung](Fehlersuche) · [Werkzeuge](Werkzeuge)
