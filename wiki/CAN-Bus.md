# 🔌 CAN-Bus

**Einstellungen → [RS485 / CAN](RS485)** (Reiter der Weboberfläche) · Stand: *Beta, ungetestet*

Im selben Reiter der Weboberfläche (**RS485 / CAN**) steht der Abschnitt **CAN-Bus** – auf allen Panels
(ESP32-S3 und ESP32-P4):

- **Schalter** (ab Werk aus), **Bitrate** (125k, 250k, 500k, 1M), **TX-/RX-Pin**, Stand und Empfangszähler.
- **Nur mithören** ist ab Werk an: Das Panel sendet und bestätigt nichts und kann so keinen bestehenden Bus stören.
- **Panel antwortet wie ein Wechselrichter** *(Beta, ab Werk aus, Einschalten mit Rückfrage)*: für einen Akku, der
  allein mit dem Panel am Bus hängt. Das Panel bestätigt dann die Nachrichten des Akkus und sendet jede Sekunde das
  Lebenszeichen eines Wechselrichters (Kennung 0x305, Pylontech-Protokoll); viele Akkus senden erst damit. **Nicht**
  einschalten, wenn ein Wechselrichter, Cerbo GX oder anderes Gerät mit dem Akku spricht. Die Bitrate muss stimmen
  (meist 500 kbit/s), sonst stört das Panel den Bus.
- **Pins:** vorbelegt, wo das Board einen eingebauten Anschluss hat – Waveshare 4.3B TX 15 / RX 16 (Schraubklemme),
  Waveshare 7" und 7B TX 20 / RX 19. Andere Boards: Pins eines eigenen CAN-Transceivers eintragen (z. B. SN65HVD230,
  3,3 V; CANH/CANL an den Bus, 120-Ω-Abschluss an beiden Enden des Busses). Freie Pins je Board: [Board-Infos](Board-Infos).
- **Waveshare 7"/7B:** Der eingebaute CAN liegt auf den USB-Pins. Solange CAN läuft, ist die Buchse **„USB“** (USB
  des ESP32-S3) ohne Funktion – deshalb fragt die Weboberfläche vor dem Einschalten nach. Flashen und Log gehen weiter
  über die Buchse **„UART“**, Updates auch über die Weboberfläche.
- Wofür: [Akku am CAN-Bus](Akku-CAN-Bus) (Pylontech/SMA/Victron-Protokoll), [RV-C](Fahrzeug-RV-C) (Wohnmobil-CAN), [NMEA 2000](NMEA2000-Boote) (Boote, nur Boots-Edition).

---

← Zurück zu [RS485 und Modbus](RS485)
