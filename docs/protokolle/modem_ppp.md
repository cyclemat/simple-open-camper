# Mobilfunk-Modem über PPP (esp_modem)

`src/modem.cpp` nutzt die PPP-Bibliothek des Arduino-Frameworks (`PPP.h`, darunter Espressifs `esp_modem`,
Apache-2.0) – kein eigener AT-Parser.

## Ablauf einer Sitzung

1. `PPP.setApn/setPin/setPins/setResetPin`, `PPP.begin(Modell, UART, Baud)`: AT-Sync (mit Reset-Pin bis 50 s), PIN prüfen.
   **Achtung:** `PPP.end()` vergisst die Pins – vor jedem `begin()` neu setzen.
2. Antwortet das Modem nicht und ist ein Einschalt-Pin eingetragen: PWRKEY 300 ms drücken, 12 s warten, erneut.
   Nicht vorher drücken – bei laufendem Modem schaltet derselbe Druck es aus.
3. Auf Netzanmeldung warten (`PPP.attached()`, bis 3 min), Netzbetreiber und Signal (`AT+CSQ`: dBm = −113 + 2·CSQ).
4. `PPP.mode(ESP_MODEM_MODE_CMUX)` – Daten und AT-Befehle gleichzeitig (Signal weiter abfragbar); geht das nicht,
   reiner Datenmodus.
5. Online: alle 60 s Signal/Netz; 2 min ohne Verbindung → `PPP.end()` und neu.

Fehlschläge: 30 s, dann doppelt so lange, höchstens 5 min.

Modelle: SIMCom A76xx/SIM7600 → `PPP_MODEM_SIM7600` (gleicher Befehlssatz), Quectel → `PPP_MODEM_BG96`,
SIM7070/7080/7000 → `PPP_MODEM_SIM7070`, sonst `PPP_MODEM_GENERIC`.

## Weg ins Internet

ESP-IDF wählt die Standard-Schnittstelle nach Vorrang (WLAN vor PPP). `modem_loop()` steuert alle 5 s nach:
*Ersatz* = PPP nur, wenn das Camp-WLAN keine Adresse hat; *immer* = PPP. Beim Umschalten wird der DNS-Server der
gewählten Schnittstelle gesetzt (lwIP kennt nur globale DNS-Server; gemerkt bei `PPP_GOT_IP` bzw. `WIFI_STA_GOT_IP`).
Ohne WLAN startet `PPP_GOT_IP` auch den Zeitabgleich (SNTP).

## Task

Einmal angelegt (Stapel 6 KB im PSRAM, schreibt nie ins Flash), wartet, solange das Modem aus ist. Neue Einstellungen
starten eine neue Sitzung (Generationszähler) – eine hängende alte endet von selbst.
