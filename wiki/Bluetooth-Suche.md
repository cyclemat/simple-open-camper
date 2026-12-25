# 🔍 Bluetooth-Suche

**Weboberfläche → Einstellungen → Bluetooth-Suche** (seit 0.2.33). Eine Suche für alle Bluetooth-Geräte:
Akkus, Batteriewächter, Laderegler, Power Stations, Sensoren, Kühlboxen, Heizungen und Victron. Eingerichtet wird hier;
danach steht das Gerät in seinem eigenen Reiter (Akkus & Energie, Power Stations, Sensoren, Kühlbox, Gas/Heizung,
Victron).

## So kommst du hin

1. Die Adresse des Panels im Browser öffnen (steht am Panel unter Einstellungen → Info, im Panel-WLAN
   `http://4.3.2.1/`) und anmelden.
2. Oben auf **Einstellungen**.
3. Links in der Seitenleiste **Bluetooth-Suche** (Lupen-Symbol, unter „Gas/Heizung“).

Am Handy steht die Seitenleiste als Leiste oben – zur Seite wischen bis „Bluetooth-Suche“.

Die Seite gibt es nur, wenn die Firmware die Bluetooth-Geräte enthält (bei allen Panels so; die Victron Edition hat
eine eigene Weboberfläche).

## Suchen und hinzufügen

1. **„Bluetooth-Geräte auswerten“** einschalten. Ohne diesen Schalter sucht und verbindet das Panel keine Akkus,
   Power Stations, Sensoren, Kühlboxen oder Dieselheizungen. Victron-Geräte erscheinen in der Liste, solange Victron
   im Reiter Victron nicht ausgeschaltet ist.
2. **Die App des Herstellers am Handy schließen.** Die meisten Geräte sprechen nur mit einem Gerät gleichzeitig –
   solange das Handy verbunden ist, findet das Panel sie oft nicht.
3. **„Bluetooth-Geräte suchen“** antippen. Die Suche dauert etwa eine Minute (Victron bis zu drei Minuten), die Liste
   füllt sich nach und nach.
4. Die Treffer stehen nach Art gruppiert da: **Akkus, Batteriewächter, Laden** (Laderegler, Ladebooster,
   Wechselrichter), **Power Stations, Sensoren, Kühlbox, Dieselheizung, Victron**. Jede Zeile zeigt Name, Typ,
   Bluetooth-Adresse und Signal (stark / mittel / schwach).
5. **Hinzufügen** – fertig. Name, PIN und Entfernen gibt es danach im Reiter des Geräts.
   „Schon eingerichtet“ heißt: das Gerät ist bereits dabei.

**Victron** braucht zusätzlich den Schlüssel aus der App VictronConnect – siehe [Victron per Bluetooth](Victron-Bluetooth).

## Nicht erkannt? Von Hand zuordnen

Ganz unten steht **„Nicht erkannte Bluetooth-Geräte in der Nähe“** (aufklappen). Das sind Geräte, die das Panel
gehört, aber keinem Typ zugeordnet hat. So ordnest du eins zu:

1. Das richtige Gerät finden:
   - **Name** – oft steht derselbe Name in der App des Herstellers.
   - **Signal** – das Gerät dicht an das Panel bringen bzw. das Panel ans Gerät: „stark“ ist meist das richtige.
   - **Dienste** und **Hersteller** – die Kennungen aus dem Funk (z. B. `ffe0`, `fff0`, `ff00`); auf den Geräteseiten
     im Wiki steht, welchen Dienst ein Gerät hat.
   - Notfalls das Gerät kurz aus- und wieder einschalten und schauen, welcher Eintrag verschwindet und wiederkommt.
2. Rechts den **Typ** wählen. Welches BMS in einem Akku steckt, verrät oft die App: „Xiaoxiang“ = JBD,
   „JK BMS“ = JK, „Smart BMS“ = Daly. Viele Akkus anderer Marken haben innen ein JBD-, Daly- oder JK-BMS.
3. **Hinzufügen.** Kommen danach keine Werte, das Gerät wieder entfernen und den nächsten Typ probieren – das
   Protokoll (siehe unten) zeigt, ob das Gerät antwortet.

Nur von Hand zuzuordnen sind z. B. [KA Solar](Akku-KA-Solar), [Berger (ASCII)](Akku-Berger) und Truma Cooler –
sie haben keinen festen Namen. [Offgridtec](Akku-Offgridtec) und [Wattstunde](Akku-Wattstunde) (Topband-BMS) erkennt
das Panel ab 0.2.63 *(Beta)* meist an ihren Werbedaten; sonst ebenfalls von Hand.

### Fingerabdruck – hilf, die Erkennung zu verbessern

Ab 0.2.63 *(Beta)* zeigt die Liste hinter **Hersteller** auch die ersten Bytes der Herstellerdaten. Ordnest du ein Gerät
von Hand zu, schreibt das Panel eine Zeile **„Fingerabdruck: …“** ins Protokoll (Typ, Name, Dienste, Hersteller-ID,
Daten, Dienstdaten, Anfang der MAC-Adresse). Läuft das Gerät danach mit dem gewählten Typ, schick uns diese Zeile in
einem Kommentar im [Issue #39](https://github.com/cyclemat/simple-open-camper/issues/39) – damit erkennt das Panel das Gerät in
einer der nächsten Versionen von selbst. Die Zeile enthält nur den Anfang der MAC-Adresse (Hersteller), nicht die ganze.

Die Zuordnung von Hand gibt es **nur in der Weboberfläche**, nicht am Panel.

## Am Panel selbst

Am Bildschirm gibt es die Suche je Rubrik: **Einstellungen → Akkus (BMS) → Suchen** (ebenso Power Stations,
Sensoren, Kühlbox, Victron). Dort erscheinen nur erkannte Geräte.

## Protokoll für die Fehlersuche

Unter **„Protokoll (für die Fehlersuche)“** stehen die letzten Meldungen: verbunden, was gesendet und was empfangen
wurde, Fehler. Hilft bei der Frage „antwortet das Gerät überhaupt?“. Für mehr: [Debug-Log](Fehlersuche) einschalten.

## Häufige Fragen

- **Gerät taucht nicht auf:** eingeschaltet? Hersteller-App geschlossen (auch im Hintergrund)? Näher heran? Manche
  Geräte werben nur kurz nach dem Einschalten.
- **Gefunden, aber keine Werte:** PIN nötig? (im Reiter des Geräts eintragen) – Typ von Hand falsch gewählt? –
  Protokoll ansehen.
- **Wie viele Geräte?** Bis zu 12 Akkus, Power Stations, Sensoren, Kühlboxen und Dieselheizungen zusammen je Panel
  (Victron und Gas-Sensoren zählen extra). Die meisten verbindet das Panel nur kurz (alle 20 s) und wechselt reihum.

---

Siehe auch: [Akkus (BMS)](Akkus) · [Power Stations](Power-Stations) · [Sensoren](Sensoren) · [Kühlbox](Kuehlbox) ·
[Victron](Victron) · [Weboberfläche – Überblick](Weboberflaeche)
