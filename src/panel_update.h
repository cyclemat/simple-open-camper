// Online-Update der Panel-Firmware selbst (ueber das Internet, alle Panels mit Dual-OTA app0/app1).
// Das Panel laedt seine passende Datei release/ota/<SOC_OTA_NAME>.bin von der oeffentlichen Flasher-Seite und schreibt
// sie per esp_ota direkt in den freien Programmbereich (streamend, kein PSRAM-Umweg), danach Neustart. Faellt es aus,
// bleibt der alte Bereich bootfaehig. Geprueft wird nur EINMAL AM TAG (kurzer Task, der sich danach wieder beendet –
// kein Dauer-Task im RAM); installiert wird NUR auf Knopfdruck. SOC_OTA_NAME setzt das Pre-Skript tools/pio_ota_name.py
// je Umgebung aus release_local.py (genauer Release-Dateiname, z. B. "panel-crowpanel-p4"); fehlt er (Test-/Sonderbau),
// ist das Online-Update aus.
#pragma once
#include <string>

#if defined(SOC_OTA_NAME) && !defined(PANEL_SATELLITE)
#define WITH_PANEL_UPDATE 1
struct PanelUpdInfo {
  int state;          // 0 Leerlauf, 1 laeuft, 2 fertig, 3 Fehler
  bool avail;         // online liegt eine neuere Version
  std::string online; // online gesehene Version (z. B. "0.2.51"), leer = noch nicht geprueft
  std::string msg;    // Fortschritt/Fehlertext
};
PanelUpdInfo panel_update_get();                // Stand fuer die Panel-Oberflaeche
void panel_update_tick();                       // im Haupt-Loop aufrufen: billiger Zeitvergleich, legt bei Bedarf den Pruef-Task an
void panel_update_check_now();                  // Pruefung sofort anstossen (serieller Befehl)
bool panel_update_start(std::string &err);      // Update jetzt laden + schreiben + Neustart (Knopf)
void panel_update_info_json(std::string &out);  // {"state":0..3,"avail":bool,"online":"0.2.xx","msg":"...","busy":bool}
int panel_update_state();
#else
#define WITH_PANEL_UPDATE 0
inline void panel_update_tick() {}
inline void panel_update_check_now() {}
inline bool panel_update_start(std::string &err) {
  err = "Online-Update in dieser Firmware nicht enthalten";
  return false;
}
inline void panel_update_info_json(std::string &out) { out = "{\"state\":0,\"avail\":false}"; }
inline int panel_update_state() { return 0; }
#endif
