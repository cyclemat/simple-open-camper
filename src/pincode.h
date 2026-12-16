// Code zum Ausschalten am Panel (Ziffernblock, 4-8 Ziffern) – gemeinsam fuer Wegfahr-Alarm (gps.cpp) und
// Alarmanlage (alarm.cpp). Gespeichert wird nur SHA-256(8 Byte Zufalls-Salz + Code) im NVS ("pinh"/"pins" im
// Namensraum des Moduls), nie der Code selbst. Nach 5 falschen Eingaben gesperrt: 1, 2, 4, 8, 15 min.
// Keine eigene Sperre: der Aufrufer schuetzt die Felder mit seinem Mutex.
#pragma once
#include <stdint.h>
#include <string>

class Preferences;

struct PinCode {
  bool has = false;
  uint8_t hash[32] = {}, salt[8] = {};
  uint8_t fail = 0, locks = 0;
  uint32_t lock_ms = 0, lock_for = 0;

  void load(Preferences &p);                                   // beim Start (Namensraum offen, lesend reicht)
  std::string store(const char *ns, const std::string &pin);   // "" = Code entfernen; Fehlertext oder ""
  bool check(const std::string &pin, std::string *err);        // true = richtig (oder kein Code eingerichtet)
};

bool pincode_valid(const std::string &pin);                    // 4 bis 8 Ziffern
