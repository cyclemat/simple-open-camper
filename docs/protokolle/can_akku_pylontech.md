# Akku am CAN-Bus – Wechselrichter-Protokoll (Pylontech/SMA/Victron)

Stand: 2026-12-05 · Umsetzung: `src/bms.cpp` (`cb_frame`, `cb_discovery`), Typ `BMS_CANBAT`, Schalter
`BMS_CANBAT_ON` (wirkt nur mit `WITH_CAN`) · *(Beta, an keinem Akku getestet)*

## Wofür

Viele LiFePO4-Akkus mit CAN-Anschluss melden ihre Werte dem Wechselrichter in diesem Quasi-Standard (Pylontech,
übernommen von SMA und Victron, auch von JK-, Seplos- und vielen Rack-Akkus angeboten). Das Panel liest nur mit.

Protokollwissen u. a. aus mr-manuel/venus-os_dbus-serialbattery (AGPL-3.0) – eigene Umsetzung, kein Code übernommen.

## Bus

- 500 kbit/s, 11-Bit-Kennungen, Werte Little Endian. Der Akku sendet etwa jede Sekunde.
- Das Panel läuft **nur mithörend** (TWAI Listen-Only): Es bestätigt keine Nachricht und sendet nichts.
  Folge: Ein anderer Teilnehmer (Wechselrichter, Cerbo GX, Laderegler) muss die Nachrichten bestätigen. Hängen nur
  Akku und Panel am Bus, wiederholt der Akku seine Nachricht mit Fehler und das Panel bekommt nichts.
  Viele Akkus senden außerdem erst, wenn der Wechselrichter sich meldet (Kennung 0x305).
- **„Panel antwortet wie ein Wechselrichter“** *(Beta)*: Schalter in der Weboberfläche (NVS „can“ `ir`,
  `CanConfig::inv_reply`, API `/api/can` `inv_reply`), ab Werk aus, Einschalten mit Rückfrage. Schaltet TWAI auf
  normal (bestätigt also alle Nachrichten) und sendet im CAN-Task jede Sekunde 0x305 mit 8 Byte 0. Ausschalten stellt
  wieder „nur mithören“ ein. Die Akku-Suche behält die Einstellung, wenn sie CAN einschaltet.
- Die Suche unter Akkus schaltet CAN ein (500 kbit/s, nur mithören), wenn es aus ist. Läuft CAN schon mit einer
  anderen Bitrate, bleibt sie und das Protokoll meldet es.
- **Pins:** CAN gibt es auf allen Panels (`WITH_CAN=1`, ESP32-S3 und ESP32-P4), die Pins sind in der Weboberfläche unter **RS485 / CAN**
  einstellbar (NVS „can“: `tx`, `rx`). Vorbelegt sind die eingebauten Anschlüsse (`CAN_DEF_TX/RX` in `app_config.h`):
  Waveshare 4.3B TX 15 / RX 16 (Schraubklemme), Waveshare 7" und 7B TX 20 / RX 19. Andere Boards: Pins eines externen
  Transceivers (z. B. SN65HVD230) eintragen.
- **Waveshare 7"/7B:** Der eingebaute CAN liegt auf den USB-Pins, die IO-Erweiterung schaltet um (EXIO5, high = CAN;
  `board_can_select`). Solange CAN läuft, geht die Buchse „USB“ nicht (Flashen und Log weiter über die Buchse „UART“, GPIO 43/44). Deshalb schaltet die Akku-Suche CAN dort **nicht** selbst
  ein (`CAN_USB_SHARED`), sondern meldet im Protokoll, dass man CAN in der Weboberfläche einschalten muss (mit
  Rückfrage). P4-Panels, Freenove und rundes CrowPanel: ohne
  eingebauten Anschluss, externer Transceiver an freien Pins.

## Nachrichten

| Kennung | Inhalt |
|---|---|
| 0x351 | [0..1] Ladespannung 0,1 V · [2..3] Ladestrom 0,1 A (int16) · [4..5] Entladestrom 0,1 A (int16) · [6..7] Entladespannung 0,1 V |
| 0x355 | [0..1] SoC % · [2..3] SoH % |
| 0x356 | [0..1] Spannung 0,01 V (int16) · [2..3] Strom 0,1 A (int16, + laden) · [4..5] Temperatur 0,1 °C (int16) |
| 0x359 | Pylontech: [0..1] Schutz (Akku hat abgeschaltet), [2..3] Warnungen, [4] Anzahl Module |
| 0x35A | SMA: [0..3] Alarme, [4..7] Warnungen, je 2 Bit (01 = aktiv) |
| 0x35C | [0] Bit 7 Laden erlaubt, Bit 6 Entladen erlaubt |
| 0x35E | Hersteller, 8 Zeichen ASCII |

Ausgewertet: Werte erst, wenn 0x355 und 0x356 da waren. Schutz aus 0x359 (Byte 0..1) oder ein aktiver Alarm aus
0x35A = Zustand „Alarm“; der Rohwert steht als Alarmcode in der Werteliste.

## Nicht ausgewertet (noch)

- 0x35F (Chemie, Version, Kapazität – je Hersteller unterschiedlich belegt), 0x370..0x373 (Zell-Minimum/-Maximum).
- Mehrere Akkus: Der Bus meldet die ganze Bank als einen Akku.
