# Meshtastic – Nachrichten übers LoRa-Mesh

**Einstellungen → [Netzwerk](Netzwerk)** · *ab 0.2.36, Beta, an keinem Gerät getestet*

Ein [Meshtastic](https://meshtastic.org)-Gerät am Panel (z. B. Heltec V3, LilyGO T-Beam, RAK WisBlock, Station G2)
schickt Nachrichten aus den **Regeln** ins LoRa-Mesh – an dein Handgerät bzw. Handy mit der Meshtastic-App oder an alle
in einem Kanal. **Ohne Internet und ohne Mobilfunk**, Reichweite je nach Gelände bis zu mehreren Kilometern.
Nur Panels, nicht Satelliten/Victron Edition.

## Anschluss

**Per Kabel (UART):** TX des Meshtastic-Geräts an den RX-Pin des Panels, RX an den TX-Pin, GND verbinden. Am
Meshtastic-Gerät (App → Einstellungen → Module → **Seriell**): Seriell an, Modus **PROTO**, gleiche Baudrate
(z. B. 115200), RX/TX-Pins des Geräts wählen. Auch die SC16IS752-UARTs 10–19 gehen (bis 38400 Baud).

**Per WLAN (TCP):** Meshtastic-Gerät mit WLAN (z. B. Heltec V3) im selben Netz, Adresse eintragen, Port 4403.

## Einrichten

1. Editor → **Einstellungen → Netzwerk → Meshtastic (LoRa-Funk, Beta)** einschalten, Anschluss wählen, **Speichern**.
2. „Stand“ zeigt **Verbunden**, dein Gerät und die **Geräte im Mesh** (aus der Geräteliste des Meshtastic-Geräts).
3. **Standard-Ziel:** Name oder `!Kennung` eines Geräts (Auswahlliste), leer = alle im gewählten Kanal.
4. **Testnachricht** senden.

## In Regeln

Aktion **Meshtastic-Nachricht an** … **Text** …: „an“ = Name oder `!Kennung`, leer = Standard-Ziel, `*` = alle im
Kanal. Platzhalter wie bei allen Nachrichten – siehe [Regeln → Werte im Text](Regeln#aktionen-dann), z. B.
`Wegfahr-Alarm! {GPS-Karte}`.

**Funkzeit schonen:** gleiche Nachricht an dasselbe Ziel höchstens einmal pro Minute, höchstens 30 Nachrichten pro
Stunde, 3 s Abstand. Nachrichten an ein bestimmtes Gerät werden bestätigt (ACK), an alle nicht.

## Positionen *(ab 0.2.48, Beta, ungetestet)*

Meshtastic-Geräte mit GPS (z. B. LilyGO T-Beam, T-Echo, RAK mit GPS-Modul, Handy mit Meshtastic-App) melden ihre
Position ins Mesh. Das Panel liest sie mit – aus der Geräteliste beim Verbinden und aus jeder Positionsmeldung.

**1. Eigenes Gerät als GPS des Panels:** Hat dein Meshtastic-Gerät am Panel ein GPS, brauchst du kein extra GPS-Modul.
Editor → **Fahrzeug → GPS-Empfänger** → **Quelle: „Meshtastic-Gerät (GPS im Gerät)“**. Dann laufen Standort, Uhrzeit,
„Fährt“, Wegfahr-Alarm, Wetter-Standort und `{GPS}`-Platzhalter wie mit einem [GPS-Modul](Fahrzeug-GPS). Das Panel
fragt die Position alle 30 s beim Gerät ab – die Anfrage bleibt im Gerät, kostet **keine Funkzeit**.

**2. Andere Geräte verfolgen:** unter **Knoten verfolgen** bis zu 8 Geräte (Name oder `!Kennung`) eintragen. Je Gerät
gibt es in der Geräteliste unter **„Meshtastic“** zwei Werte:
- **Name des Geräts** – Position (mit Alter der Meldung), „an“, solange die Position jünger als 30 min ist.
- **Abstand Name** – Abstand in m mit Richtung („1,2 km NO · vor 3 min“).

Bezugspunkt ist die GPS-Position des Panels, ohne GPS die des eigenen Meshtastic-Geräts. Beispiele: zweites Fahrzeug
im Konvoi, Handgerät beim Wandern, Tracker am Fahrrad oder am Hund – Regel „**Abstand größer 500 m** → Nachricht“.

**Gut zu wissen:**
- Wie oft ein Gerät seine Position sendet, stellst du **am Meshtastic-Gerät** ein (App → Einstellungen → Position,
  ab Werk alle 15 min bzw. „Smart Position“ beim Bewegen). Kurze Abstände kosten Funkzeit im Mesh.
- Geräte ohne GPS können eine **feste Position** haben – die zeigt das Panel genauso.
- Manche Geräte schicken die Position nur grob (Kanal-Einstellung „Positionsgenauigkeit“).
- Geschwindigkeit und Richtung rechnet das Panel aus zwei Meldungen, wenn das Gerät sie nicht mitschickt.

Diagnose: serieller Befehl `mesh` (Stand, Geräteliste), `mesh <Text>` sendet eine Testnachricht.
Technik: [docs/protokolle/meshtastic.md](https://github.com/cyclemat/simple-open-camper/blob/main/docs/protokolle/meshtastic.md).

---

← Zurück zu [Netzwerk](Netzwerk)
