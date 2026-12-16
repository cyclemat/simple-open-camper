// Wetter vom Internet (Open-Meteo, https://open-meteo.com – Daten CC BY 4.0, kostenlos ohne Konto/Schluessel fuer
// nicht-kommerzielle Nutzung; nur die offene HTTP-Schnittstelle, kein fremder Code). Am Panel getestet (12/2026). Anlass: Issue #20.
//
// Standort: vom GPS-Empfaenger (gps.h), sonst von Hand (Breite/Laenge, im Webeditor auch per Ortssuche – die Suche
// laeuft im Browser, das Panel bekommt nur die Koordinaten). Vor dem Senden auf 2 Nachkommastellen gerundet (~1 km).
//
// Abruf alle 30 min, ausserdem wenn das Fahrzeug mehr als WEATHER_MOVE_KM weiter steht oder die Einstellung sich
// aendert; nach einem Fehler nach 2 bzw. 10 min erneut. Der Abruf laeuft in einem kurzlebigen Task, der sich danach
// beendet (Stapel 6 KB nur waehrend des Abrufs); die Antwort (~3 KB JSON) liegt im PSRAM.
// Verschluesselung: Panels mit TLS im PSRAM (APP_MBEDTLS_PSRAM: P4, rundes Panel, Freenove) holen per HTTPS, die
// S3-Panels per einfachem HTTP – eine TLS-Verbindung braeuchte dort ~40 KB internes RAM (Wunsch Nutzer 2026-12-15).
//
// Liefert die Werte wie die Anschluesse eines Satelliten "Wetter" (pt_ext.h) – Kacheln, Regeln, Platzhalter – und
// die ganze Seite "Wetter" (ui/ui_weatherpage.cpp). Ab Werk aus. Ausgeschaltet: kein Task, kein Puffer.
#pragma once
#include <ArduinoJson.h>
#include <math.h>
#include <stdint.h>
#include <string>
#include "app_config.h"

#ifndef WITH_WEATHER
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_WEATHER 0
#else
#define WITH_WEATHER 1
#endif
#endif

#define WEATHER_SAT_ID "Wetter"
#define WEATHER_DAYS 7
#define WEATHER_MOVE_KM 5

struct WeatherDay {
  int32_t t = 0;               // Tagesbeginn (Unix, Ortszeit des Standorts ueber utc_off)
  int16_t code = -1;           // WMO-Wettercode
  float tmax = NAN, tmin = NAN, rain = NAN, wind = NAN;
  int8_t prob = -1;            // Regenwahrscheinlichkeit %, -1 = unbekannt
  int32_t rise = 0, set = 0;   // Sonnenauf-/untergang (Unix)
};

struct WeatherData {
  bool on = false;             // eingeschaltet
  bool ok = false;             // Daten vorhanden und nicht aelter als 3 h
  int32_t age_s = -1;          // seit dem letzten erfolgreichen Abruf
  std::string place;           // Ortsname ("GPS-Standort", wenn vom GPS)
  bool gps = false;            // Standort kam vom GPS
  double lat = NAN, lon = NAN; // gerundeter Standort des letzten Abrufs
  int16_t code = -1;
  bool day = true;
  float temp = NAN, feel = NAN, hum = NAN, wind = NAN, gust = NAN, wdir = NAN, rain = NAN, press = NAN;
  int32_t utc_off = 0;         // Sekunden, Zeitzone des Standorts
  int ndays = 0;
  WeatherDay days[WEATHER_DAYS];
  std::string status;          // Zustand/Fehler fuer die Anzeige
};

const char *weather_code_text(int code);              // deutsch (mit tr() uebersetzen)
const char *weather_code_icon(int code, bool day);    // Symbol-ID ("cloud_rain") – icons.h / Editor
std::string weather_wind_dir(float deg);              // "NW"

#if WITH_WEATHER
void weather_begin();
void weather_loop();                                  // Hauptschleife: faellig? -> Abruf-Task starten
bool weather_enabled();
WeatherData weather_get();
uint32_t weather_version();                           // aendert sich mit jedem Abruf und jeder Einstellung
// Webserver /api/weather: GET {cfg:{on,src,lat,lon,place}, st:{…Daten…}}; POST {cfg:{…}} und/oder {refresh:true}
void weather_json(JsonObject out);
std::string weather_save(JsonObjectConst in);         // Fehlertext oder ""
std::string weather_debug();                          // serieller Befehl "wetter" (Text)
#else
inline void weather_begin() {}
inline void weather_loop() {}
inline bool weather_enabled() { return false; }
inline WeatherData weather_get() { return WeatherData(); }
inline uint32_t weather_version() { return 0; }
inline std::string weather_debug() { return ""; }
#endif
