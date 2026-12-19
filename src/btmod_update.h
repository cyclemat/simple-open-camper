// Firmware-Update des externen BT-Moduls (ESP32-C3 Super Mini) ueber die HCI-Leitung (nur RX/TX, kein BOOT/EN-Pin).
// Das Abbild kommt von der SD-Karte (/sd/btmod.bin) ODER aus dem Internet (oeffentliche Flasher-Seite); danach schickt
// btmod_hci_fw_update das Modul in seinen Kabel-Updater (app1) und spielt es ueber dieselbe Leitung ein (src/updcable/).
#pragma once
#include <string>
#include "btmod.h"

#if WITH_BTMOD_HCI
#define WITH_BTMOD_UPDATE 1
// source: 0 = aus dem Internet (oeffentliches App-Abbild), 1 = von der SD-Karte (/sd/btmod.bin). false + err = ging nicht.
bool btmod_update_start(int source, std::string &err);
// Stand fuer die Weboberflaeche: {"state":0..3,"msg":"...","sd":bool,"busy":bool} (0 Leerlauf, 1 laeuft, 2 fertig, 3 Fehler)
void btmod_update_info_json(std::string &out);
int btmod_update_state();
#else
#define WITH_BTMOD_UPDATE 0
inline bool btmod_update_start(int, std::string &err) {
  err = "BT-Modul-Update in dieser Firmware nicht enthalten";
  return false;
}
inline void btmod_update_info_json(std::string &out) { out = "{\"state\":0}"; }
inline int btmod_update_state() { return 0; }
#endif
