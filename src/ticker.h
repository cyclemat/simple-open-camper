// Lauftext-Kacheln (ab 0.2.50, Beta): eigene Kacheln mit einem Text, der durch die Kachel laeuft, fest steht oder
// blinkt – mit Farbe, Groesse, Tempo und Symbol. Angelegt im Webeditor (Geraeteliste -> „Lauftext anlegen“), auf jede
// Kachelseite ziehbar. Regeln aendern den Text mit der Aktion „Lauftext setzen“ (mit Platzhaltern wie {GPS} oder
// {Kachel}); der von einer Regel gesetzte Text gilt bis zum naechsten Neustart, danach wieder der eingestellte.
// Schluessel "txt:<Nummer>". NVS-Bereich "ticker": "ids" = "1,2,5", "t<Nummer>" = JSON je Lauftext.
// Ohne angelegte Lauftexte: kein Speicher, keine Arbeit (die Laufschrift selbst ist eine LVGL-Animation, kein Task).
#pragma once
#include <stdint.h>
#include <string>
#include <vector>

#ifndef WITH_TICKER
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_TICKER 0
#else
#define WITH_TICKER 1
#endif
#endif

#define TICKER_MAX 8
#define TICKER_TEXT_MAX 300   // Zeichen (UTF-8-Bytes) je Text

struct Ticker {
  uint8_t id = 0;
  std::string key;              // "txt:<id>"
  std::string name;             // Name in Listen/Regeln
  std::string text;             // eingestellter Text
  std::string live;             // aktueller Text (Regel), leer = eingestellter
  uint32_t color = 0xF3A43B;    // Schriftfarbe RGB
  uint32_t bg = 0;              // Hintergrund RGB, 0 = wie jede Kachel
  uint8_t speed = 3;            // 1 langsam … 5 schnell (nur laufend)
  uint8_t size = 1;             // 0 klein, 1 mittel, 2 gross, 3 riesig (wird auf die Kachelhoehe begrenzt)
  uint8_t mode = 0;             // 0 laeuft nach links, 1 steht (mittig, umbrochen), 2 blinkt (steht)
  std::string icon;             // Symbol links (Icon-ID), "" = keins
  const std::string &shown() const { return live.empty() ? text : live; }
};

#if WITH_TICKER
bool ticker_is_key(const std::string &key);
bool ticker_get(const std::string &key, Ticker &out);
std::vector<Ticker> ticker_all();
size_t ticker_count();
uint32_t ticker_version();                                     // aendert sich bei jeder Aenderung (Text, Einstellung)
std::string ticker_add(const Ticker &t, std::string &err);     // neuer Schluessel, "" = Fehler (err)
std::string ticker_save(const std::string &key, const Ticker &t);   // Einstellungen speichern; Fehlertext oder ""
bool ticker_remove(const std::string &key);
// Text setzen (Regel/App) – nur im RAM, nach einem Neustart gilt wieder der eingestellte. "" = zurueck zum eingestellten
bool ticker_set_text(const std::string &key, const std::string &text);
#else
inline bool ticker_is_key(const std::string &) { return false; }
inline size_t ticker_count() { return 0; }
#endif
