// Virtuelle Schalter: Schalter ohne Geraet, nur im Panel. Als Kachel schaltbar, in Regeln als Ausloeser, Bedingung und
// Aktion nutzbar, erscheinen auch in Home Assistant und auf Zusatzdisplays (laufen ueber dieselbe Schnittstelle wie
// Shelly/WLED in z2m.cpp). Angelegt, umbenannt und geloescht werden sie im Web-Editor. Der Zustand bleibt ueber einen
// Neustart erhalten (NVS, Bereich "vsw"). Schluessel "vsw:<Nummer>". Ohne angelegte Schalter: kein Speicher, keine Arbeit.
#pragma once
#include <string>
#include <vector>
#include "z2m.h"

#define VSW_MAX 16

bool vsw_is_key(const std::string &key);
bool vsw_get(const std::string &key, ControlView &out);
void vsw_all(std::vector<ControlView> &out);
size_t vsw_count();
void vsw_toggle(const std::string &key);
void vsw_set_on(const std::string &key, bool on);
uint32_t vsw_devices_version();
uint32_t vsw_state_version();
std::string vsw_add(const std::string &name, std::string &err);   // neuer Schluessel, "" = Fehler (err)
bool vsw_remove(const std::string &key);
bool vsw_rename(const std::string &key, const std::string &name);
