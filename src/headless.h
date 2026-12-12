// Geraet ohne Display (UI_HEADLESS, Waveshare ESP32-P4-WIFI6): Zuruecksetzen ohne Bildschirm – wie bei Satelliten.
//   Mehrfach-Reset: schnell hintereinander aus/ein (jeweils unter 10 s gelaufen)
//     3x = Panel-WLAN zum Einrichten sofort an (4.3.2.1)
//     5x = Zugangspasswort und Passwort des Panel-WLANs zurueck auf "panelsat", Camp-WLAN vergessen (Panel-WLAN
//          geht damit von selbst an)
//   Taste BOOT (GPIO 35) im Betrieb: 3 s halten = Panel-WLAN an, 10 s halten = wie 5x
// Einstellungen, Kacheln und Geraete bleiben in beiden Faellen erhalten.
#pragma once
#include "app_config.h"

#if UI_HEADLESS
void headless_boot_check();   // in setup() nach settings_load(): Einschaltzaehler pruefen
void headless_loop();         // Zaehler nach 10 s loeschen, Taste BOOT abfragen
#else
inline void headless_boot_check() {}
inline void headless_loop() {}
#endif
