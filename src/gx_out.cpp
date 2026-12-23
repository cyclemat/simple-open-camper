// Panel-Werte an den Victron GX senden, Schalter/Heizungen vom GX bedienen (Beta): siehe gx_out.h
#include "gx_out.h"

#if WITH_GXOUT
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <string.h>
#include <vector>
#include "esp_heap_caps.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "alarm.h"        // ALARM_SAT_ID (Alarmanlage: am GX nur Anzeige)
#include "app_config.h"   // APP_EXTMEM_MIN
#include "bms.h"
#include "gps.h"          // GPS_SAT_ID (Wegfahr-Alarm: am GX nur Anzeige)
#include "i18n/i18n.h"
#include "layout.h"       // eigene Namen der Heizungs-Kacheln
#include "mopeka.h"
#include "panelsat.h"
#include "psram_alloc.h"
#include "sat_proto.h"
#include "settings.h"
#include "shelly.h"
#include "shelly_ble.h"
#include "truma.h"
#include "truma_heat.h"
#include "truma_inetx.h"     // inetx_light_is_key (Ambiente-Licht der Aventa)
#include "ui/ui_internal.h"  // ui_tile_switch/ui_tile_set, ui_heat_* – Befehle nur im loop-Task (LVGL)
#include "victron.h"
#include "vswitch.h"
#include "wled.h"
#include "z2m.h"
#include "zb_direct.h"

namespace {

typedef std::basic_string<char, std::char_traits<char>, PsramAllocator<char>> PsStr;

// JSON nur ueber PSRAM (ohne PSRAM normaler Heap)
struct JAlloc : ArduinoJson::Allocator {
  void *allocate(size_t n) override {
    void *p = heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return p ? p : malloc(n);
  }
  void deallocate(void *p) override { heap_caps_free(p); }
  void *reallocate(void *p, size_t n) override {
    void *q = heap_caps_realloc(p, n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    return q ? q : realloc(p, n);
  }
};
JAlloc s_ja;
// Kleine Stuecke (std::string der Eintraege) waehrenddessen ebenfalls ins PSRAM (P4: sonst intern)
struct ExtMem {
  ExtMem() { heap_caps_malloc_extmem_enable(16); }
  ~ExtMem() { heap_caps_malloc_extmem_enable(APP_EXTMEM_MIN); }
};

// Arten der Auswahl. Schalter und Heizungen werden am GX Schalterkarten (Katalog k "sw"), Melder GenericInputs (k "in"),
// die GPS-Position des Panels ein GPS-Dienst (k "gps", hoechstens einer je Panel).
enum Kind : uint8_t { K_TANK = 0, K_TEMP = 1, K_BAT = 2, K_SW = 3, K_HEAT = 4, K_IN = 5, K_GPS = 6, K_COUNT = 7 };
const char *const KIND_NAME[K_COUNT] = {"tank", "temp", "bat", "sw", "heat", "in", "gps"};
// id am GX: w<n> Tank, t<n> Temperatur, b<n> Akku, s<n> Schalter, h<n>_<teil> Heizung, i<n> Melder, p<n> GPS
const char KIND_ID[K_COUNT] = {'w', 't', 'b', 's', 'h', 'i', 'p'};

// GPS: fester Schluessel (kein Geraet dahinter – Quelle ist gps_info(): GPS-Modul am Kabel, Meshtastic oder Handy; nie
// eine Position vom GX oder von NMEA 2000). Die Position selbst geht mit "fix":1, solange das Panel sie als aktuell
// fuehrt (Modul 10 s, Meshtastic 15 min, Handy 24 h – gps.cpp). Geschwindigkeit und Kurs nur, wenn die Position an der
// Quelle hoechstens so alt ist (sonst wuerde ein altes Meshtastic-Paket jede Sekunde als aktuelle Fahrt gemeldet).
// 90 s: Meshtastic fragt alle 30 s nach – so flattern Geschwindigkeit/Kurs nicht, auch wenn eine Antwort fehlt.
const char *const GPS_KEY = "gps";
const int32_t GPS_MOVE_MAX_AGE_S = 90;

const uint32_t TICK_MS = 1000, ST_MS = 5000, FULL_MS = 60000, HB_MS = 30000;
const uint32_t CMD_MAX_AGE_MS = 3000;   // aeltere Befehle vom GX verfallen (z. B. nach einem Haenger)
const uint32_t FAST_MS = 5000;          // nach einem Befehl so lange jede Sekunde Geaendertes senden
const uint32_t RESYNC_MS = 6000;        // danach den echten Zustand des bedienten Eintrags einmal sicher senden
const size_t ST_CHUNK = 900;   // Werte-Nachrichten klein halten (MQTT-Ausgangspuffer 512 B, Rest gestueckelt)
const char *NBSP = "\xE2\x80\xAF";   // schmales Leerzeichen vor Einheiten

// Melder: Zustandstexte (Index = Wert am GX, 1 = ausgeloest/offen/an). Texte mit '/' uebersetzt der GX selbst
// (gui-v2 GenericInput: /closed /open /off /on /no /yes /ok /alarm), sonst geht der Panel-Text (tr) mit.
struct Lbl {
  const char *gx[2];   // nullptr = Panel-Text
  const char *ui[2];   // Editor und Panel (deutsch, tr)
};
const Lbl LBL[] = {
    {{"/closed", "/open"}, {"zu", "offen"}},       // 0 Tuer, Fenster, Kontakt
    {{"/off", "/on"}, {"Aus", "An"}},              // 1 an/aus
    {{nullptr, nullptr}, {"Ruhe", "Bewegung"}},    // 2 Bewegungsmelder
    {{"/ok", "/alarm"}, {"OK", "Alarm"}},          // 3 Wasser, Rauch, Gas
    {{"/no", "/yes"}, {"Nein", "Ja"}},             // 4 nein/ja
};
const uint8_t LBL_N = sizeof(LBL) / sizeof(LBL[0]);

struct Ent {
  uint8_t n = 0;          // feste Nummer 1..GXOUT_MAX (bleibt beim Entfernen anderer Eintraege)
  uint8_t k = K_TANK;
  uint8_t fluid = 1;      // Tank: Victron FluidType 0..11 (8 = Fluessiggas)
  uint8_t tt = 2;         // Temperatur: TemperatureType 0..6 (2 = allgemein)
  uint8_t ro = 0;         // Schalter/Heizung: am GX nur anzeigen (Editor oder Sperrgrund beim Speichern)
  uint8_t dim = 0;        // Schalter: dimmbar (am GX Typ 2)
  uint8_t lbl = 0;        // Melder: Zustandstexte (LBL)
  uint16_t cap = 0;       // Tank: Liter (Gas: kg); Akku: Ah; 0 = unbekannt bzw. aus der Quelle
  std::string key, name;
  std::string hk;         // Temperatur: Feuchte-Punkt dazu; Melder: Punkt "Akku schwach" (JSON "bk") – optional
  std::string g;          // Schalter/Heizung/Melder: Gruppe = Karte am GX (leer = Panel bzw. Name der Heizung)
};

// Heizung: was das Bedienteil kann (bestimmt die Teile im Katalog). Gemerkt, solange das Bedienteil einmal Status
// gemeldet hat – eine getrennte Heizung baut so keinen neuen Katalog (der Treiber legt dann die Karten neu an).
enum : uint8_t { EN_NONE = 0, EN_TRUMA = 1, EN_INETX = 2, EN_ALDE = 3 };
struct HeatCap {
  uint8_t n = 0;
  std::string key;
  bool bt = false;             // Dieselheizung im Akku-Modul ("bms:<mac>"): Soll-°C und Stufe
  bool aircon = false, diesel = false, water_hot = true;
  uint8_t steps = 0;           // >0: Sollwert ist eine Stufe 1..steps
  uint8_t modes = 0, fans = 0;
  uint8_t water = 0;           // Bits der waehlbaren TrumaWater (0 = kein Boiler)
  uint8_t en = EN_NONE;
  float step = 1;              // Schrittweite der Solltemperatur
  const char *mode[5] = {"", "", "", "", ""};
  const char *fan[6] = {"", "", "", "", "", ""};
  uint32_t sig = 0;
};

SemaphoreHandle_t s_mtx = nullptr;
std::vector<Ent> s_ent;          // unter s_mtx
uint32_t s_freed = 0;            // unter s_mtx: seit dem Start freigewordene Nummern (Bit n-1) – nur zuletzt neu vergeben
volatile bool s_on = false;      // Einstellung "Werte an den GX senden"
volatile bool s_ctl = false;     // Einstellung "Bedienung vom GX erlauben" (NVS "gxctl", ab Werk aus)
volatile bool s_vrm = false;     // Einstellung "Schalter auch in VRM zeigen" (ab Werk aus: nur lokal am GX)
volatile bool s_dirty = true;    // Auswahl/Schalter geaendert: Katalog neu senden

// nur loop()
bool s_reg = false;              // retained Katalog liegt am GX (NVS "reg") -> beim Ausschalten abmelden
bool s_unreg_sent = false;
bool s_cat_due = true;
bool s_listening = false;        // soc/<host>/set beim Cerbo-Task angefordert
uint32_t s_tick_ms = 0, s_st_ms = 0, s_full_ms = 0, s_hb_ms = 0;
uint32_t s_hash[GXOUT_MAX + 1];  // zuletzt gesendete Werte je Nummer (FNV-1a), 0 = noch nie
uint8_t s_cells[GXOUT_MAX + 1];  // Akku: Zellenzahl im Katalog
uint16_t s_capah[GXOUT_MAX + 1]; // Akku: Kapazitaet im Katalog
uint32_t s_lk = 0;               // Schalter (Bit n-1): Panel verlangt gerade Rueckfrage/Code -> im Katalog "lock"
uint32_t s_cat_mask = 0;         // Nummern (Bit n-1), die im zuletzt gesendeten Katalog stehen
uint32_t s_cat_key[GXOUT_MAX + 1];   // je Nummer: Art+Schluessel im zuletzt gesendeten Katalog (key_hash)
uint32_t s_cat_rev = 0;          // Revision des zuletzt gesendeten Katalogs ("r"; der Treiber schickt sie in jedem Befehl)
uint32_t s_fast_until = 0;       // nach einem Befehl: Werte jede Sekunde (0 = nicht)
uint32_t s_gps_ms = 0;           // GPS zuletzt in einer Werte-Nachricht (auch im schnellen Takt hoechstens alle ST_MS)
uint32_t s_resync_mask = 0, s_resync_ms = 0;
std::vector<HeatCap, PsramAllocator<HeatCap>> s_hc;   // nur Heizungen (nur loop())
char s_host[8] = "";             // Topic-Teil: letzte 6 Stellen der MAC

// Status (deutsch, tr() bei der Ausgabe); von loop() geschrieben, vom Webserver gelesen (Zeiger auf feste Texte)
const char *volatile s_status = "Aus";
volatile uint32_t s_sent_ms = 0, s_sent_n = 0;
volatile uint8_t s_cat_items = 0;            // Katalog-Eintraege (Plaetze am GX)
volatile bool s_cat_cut = false;             // nicht alles passte in den Katalog
volatile uint8_t s_parts[GXOUT_MAX + 1];     // Plaetze je Nummer (Heizung: 0 = noch unbekannt), fuer den Webserver
// Befehle vom GX (Zaehler und letzte Meldungen fuer Debug/Editor; Text von loop() geschrieben)
volatile uint32_t s_cmd_ok = 0, s_cmd_rej = 0, s_cmd_ms = 0, s_rej_ms = 0;
char s_cmd_last[72] = "", s_rej_last[72] = "";
uint32_t s_rej_log_ms = 0;

struct Lock {
  Lock() { xSemaphoreTake(s_mtx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(s_mtx); }
};

bool starts(const std::string &s, const char *p) { return s.rfind(p, 0) == 0; }
uint32_t bit_of(uint8_t n) { return n >= 1 && n <= 32 ? 1u << (n - 1) : 0; }
bool ctl_on() { return WITH_GXOUT_CTL && s_ctl && s_on; }

// ---------------------------------------------------------------- Herkunft (kein Kreislauf)
// Werte, die vom GX bzw. von Victron kommen oder ueber Bruecken vom GX stammen koennen, gehen nie an den GX.
bool from_gx(const std::string &k) {
  static const char *const NO[] = {
      CERBO_KEY_PREFIX,        // Kacheln des GX (cerbo.cpp)
      "gx:", "gxov:",          // Victron-Uebersicht (ui_gxov.cpp)
      VICTRON_KEY_PREFIX,      // Victron Instant Readout (Bluetooth, auch ueber Satelliten)
      SATSHUNT_KEY_PREFIX,     // SmartShunt-Satellit (VE.Direct)
      "satio:GX/",             // Ein-/Ausgaenge des GX (panelsat.cpp GX_SAT_ID)
      "satio:NMEA 2000/",      // GX gibt Tanks/Batterien/Temperaturen auf NMEA 2000 aus (n2k.h N2K_SAT_ID)
      "satio:RV-C/",           // dito RV-C (rvc.h RVC_SAT_ID)
      "satio:HA/",             // Home Assistant hat oft die Victron-Integration (ha_link.h HA_SAT_ID)
      "satio:MQTT/",           // MQTT-Discovery: Broker kann der GX sein (mqtt_disco.h MQD_SAT_ID)
      "satio:MQTT-Topics/",    // eigene Topics, z. B. N/<portal>/… des GX (mqtt_user.h MQU_SAT_ID)
  };
  for (const char *p : NO)
    if (starts(k, p)) return true;
  return false;
}

// SmartShunt-Satellit: seine Punkte analog51..60 sind Victron-Werte (VE.Direct)
bool shunt_point(const std::string &key) {
  if (!starts(key, SATIO_KEY_PREFIX)) return false;
  size_t a = strlen(SATIO_KEY_PREFIX), s = key.find('/', a);
  if (s == std::string::npos || key.compare(s + 1, 6, "analog") != 0) return false;
  int idx = atoi(key.c_str() + s + 7);
  if (idx < 51 || idx > 60) return false;
  VictronInfo v;
  return panelsat_victron_get(SATSHUNT_KEY_PREFIX + key.substr(a, s - a), v);
}

// "bms:<mac>#<suffix>" -> Grundschluessel und Suffix
std::string base_of(const std::string &key, std::string *suffix = nullptr) {
  size_t h = key.find('#');
  if (suffix) *suffix = h == std::string::npos ? "" : key.substr(h + 1);
  return h == std::string::npos ? key : key.substr(0, h);
}

// Lampen und Schaltkanaele (ControlView: Zigbee2MQTT, Shelly, Shelly BLE, WLED, virtuelle Schalter, Zigbee direkt,
// Ambiente-Licht der Aventa). Nie Victron/MultiPlus (ui_tile_set 'm'/'l') – solche Schluessel passen hier nicht.
bool ctl_key(const std::string &k) {
  return starts(k, "0x") || shelly_is_key(k) || shb_is_key(k) || wled_is_key(k) || vsw_is_key(k) || zbd_is_key(k) ||
         inetx_light_is_key(k);
}
const char *ctl_src(const std::string &k) {
  if (starts(k, "0x")) return "Zigbee2MQTT";
  if (shelly_is_key(k)) return "Shelly";
  if (shb_is_key(k)) return "Shelly BLE";
  if (wled_is_key(k)) return "WLED";
  if (vsw_is_key(k)) return tr("Virtueller Schalter");
  if (zbd_is_key(k)) return "Zigbee";
  if (inetx_light_is_key(k)) return "Truma iNet X";
  return "";
}

// Passt die Art zur Quelle? (Akkus nur aus dem Akku-Modul, Temperaturen nicht von Gas-Sensoren, Schalter nur
// Satelliten-Punkte und Lampen, Heizungen nur Heizungs-Kacheln und Dieselheizungen im Akku-Modul, Melder nur Punkte)
bool kind_fits(const std::string &key, uint8_t k) {
  if (k == K_GPS || key == GPS_KEY) return k == K_GPS && key == GPS_KEY;
  std::string suf;
  bool bms = starts(key, BMS_KEY_PREFIX);
  base_of(key, &suf);
  if (k == K_SW) return starts(key, SATIO_KEY_PREFIX) || ctl_key(key);
  if (k == K_HEAT) {
    if (truma_heat_is_key(key)) return true;
    if (!bms || !suf.empty()) return false;
    BmsInfo b;   // bekanntes Geraet: nur eine Dieselheizung (Befehle pruefen das ausserdem noch zweimal)
    return !bms_get(key, b) || b.dev == BMS_DEV_HEATER;
  }
  if (k == K_IN) return starts(key, SATIO_KEY_PREFIX);
  if (k == K_BAT) return bms && suf.empty();
  if (k == K_TEMP) return starts(key, SATIO_KEY_PREFIX) || (bms && (suf.empty() || suf[0] == 'k'));
  return starts(key, SATIO_KEY_PREFIX) || starts(key, MOPEKA_KEY_PREFIX) || starts(key, TRUMA_KEY_PREFIX) ||
         (bms && !suf.empty() && suf[0] >= '1' && suf[0] <= '4');
}

// Warum ein Schalter am GX nur angezeigt wird ("" = bedienbar; deutsch, tr bei der Ausgabe). Am GX gibt es weder
// Rueckfrage noch Code, und ui_tile_switch umgeht die Rueckfragen der Kachel – deshalb hier und bei jedem Befehl.
const char *lock_why(const std::string &key, const SatPoint *p) {
  if (starts(key, SATIO_KEY_PREFIX ALARM_SAT_ID "/")) return "Alarmanlage – nur am Panel";
  if (starts(key, SATIO_KEY_PREFIX GPS_SAT_ID "/")) return "Wegfahr-Alarm – nur am Panel";
  // Mastervolt-Lader/Wechselrichter (masscombi.h MASSCOMBI_SAT_ID, masterbus.h MBUS_SAT_ID): am Panel mit Rueckfrage
  if (starts(key, "satio:Mass Combi/") || starts(key, "satio:MasterBus/")) return "Lader/Wechselrichter – nur am Panel";
  if (starts(key, "satio:Starlink/")) return "Bewegt die Antenne – nur am Panel";   // starlink.h STARLINK_SAT_ID
  if (p) {
    if (p->ctl == SPC_LOCK) return "Schloss – nur am Panel";
    if (p->pin_off) return "Am Panel nur mit Code";
    if (p->confirm_off) return "Am Panel nur mit Rückfrage";
  }
  return "";
}
// Bedienart, die am GX als Schalter geht (Knopf, Rollo, Klima, Zahl, Auswahl, Text: anderes Bedienmodell)
bool sw_ctl_ok(const SatPoint &p) { return p.ctl == SPC_NONE || p.ctl == SPC_FAN || p.ctl == SPC_LOCK; }

// Melder: aktiv (Wert 1 am GX) = offen/an/ausgeloest. Wie die Kachel: SC_ONOFF an = aktiv, sonst Kontakt (an = zu).
bool in_active(const SatPoint &p) { return p.cls == SC_ONOFF ? p.on : !p.on; }

std::string lower(const std::string &s) {
  std::string r = s;
  for (auto &c : r)
    if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
  return r;
}
bool has(const std::string &s, const char *w) { return s.find(w) != std::string::npos; }

// Vorschlag Fluessigkeit (Victron FluidType) aus dem Namen
uint8_t fluid_guess(const std::string &name) {
  std::string n = lower(name);
  if (has(n, "schwarz") || has(n, "black") || has(n, "wc") || has(n, "toilet") || has(n, "kassette") || has(n, "cassette") || has(n, "fäkal")) return 5;
  if (has(n, "grau") || has(n, "grey") || has(n, "gray") || has(n, "abwasser") || has(n, "waste")) return 2;
  if (has(n, "gas") || has(n, "propan") || has(n, "lpg") || has(n, "butan")) return 8;
  if (has(n, "diesel")) return 7;
  if (has(n, "benzin") || has(n, "petrol") || has(n, "gasoline")) return 6;
  if (has(n, "kraftstoff") || has(n, "fuel") || has(n, "sprit")) return 0;
  return 1;
}
// Vorschlag Temperaturart (Victron TemperatureType) aus dem Namen
uint8_t tt_guess(const std::string &name) {
  std::string n = lower(name);
  if (has(n, "gefrier") || has(n, "freez")) return 6;
  if (has(n, "kühl") || has(n, "fridge") || has(n, "kuehl")) return 1;
  if (has(n, "außen") || has(n, "aussen") || has(n, "outdoor") || has(n, "outside")) return 4;
  if (has(n, "boiler") || has(n, "warmwasser") || has(n, "water")) return 5;
  if (has(n, "akku") || has(n, "batter")) return 0;
  if (has(n, "innen") || has(n, "raum") || has(n, "wohn") || has(n, "indoor") || has(n, "inside")) return 3;
  return 2;
}
// Vorschlag Zustandstexte eines Melders (LBL) aus Klasse und Namen
uint8_t lbl_guess(const std::string &name, uint8_t cls) {
  if (cls != SC_ONOFF) return 0;   // Kontakt: zu/offen
  std::string n = lower(name);
  if (has(n, "wasser") || has(n, "water") || has(n, "leck") || has(n, "leak") || has(n, "rauch") || has(n, "smoke") ||
      has(n, "gas") || has(n, "kohlenmonoxid") || has(n, "carbon") || has(n, "alarm") || has(n, "sabotage") || has(n, "tamper"))
    return 3;
  if (has(n, "beweg") || has(n, "motion") || has(n, "occupan") || has(n, "anwesen") || has(n, "presen") || has(n, "präsenz"))
    return 2;
  return 1;
}

// UTF-8-sicher auf max Byte kuerzen
std::string cut(std::string s, size_t max) {
  if (s.size() > max) {
    size_t n = max;
    while (n && ((unsigned char)s[n] & 0xC0) == 0x80) n--;
    s.resize(n);
  }
  return s;
}
// UTF-8-sicher kuerzen und Leerzeichen am Rand entfernen
std::string field(JsonObjectConst x, const char *k, size_t max) {
  std::string s = x[k] | "";
  while (!s.empty() && (unsigned char)s.back() <= ' ') s.pop_back();
  size_t a = 0;
  while (a < s.size() && (unsigned char)s[a] <= ' ') a++;
  s.erase(0, a);
  return cut(s, max);
}

int kind_of(const char *s) {
  for (int i = 0; i < K_COUNT; i++)
    if (s && !strcmp(s, KIND_NAME[i])) return i;
  return -1;
}

// ---------------------------------------------------------------- Heizung: Faehigkeiten
uint32_t cap_sig(const HeatCap &c) {
  uint32_t h = 2166136261u;
  auto mix = [&h](uint32_t x) { h = (h ^ x) * 16777619u; };
  auto str = [&mix](const char *s) {
    for (; s && *s; s++) mix((uint8_t)*s);
    mix(0);
  };
  mix(c.bt); mix(c.aircon); mix(c.diesel); mix(c.water_hot); mix(c.steps); mix(c.modes); mix(c.fans); mix(c.water);
  mix(c.en); mix((uint32_t)lroundf(c.step * 10));
  for (int i = 0; i < c.modes; i++) str(c.mode[i]);
  for (int i = 0; i < c.fans; i++) str(c.fan[i]);
  return h ? h : 1;
}

void cap_of(const TrumaHeatInfo &h, HeatCap &c) {
  c.bt = false;
  c.aircon = h.aircon;
  c.diesel = h.diesel;
  c.water_hot = h.water_hot;
  c.steps = h.steps;
  c.modes = h.mode_count > 5 ? 5 : h.mode_count;
  c.fans = h.fan_count > 6 ? 6 : h.fan_count;
  for (int i = 0; i < 5; i++) c.mode[i] = i < c.modes && h.mode_names[i] ? h.mode_names[i] : "";
  for (int i = 0; i < 6; i++) c.fan[i] = i < c.fans && h.fan_names[i] ? h.fan_names[i] : "";
  c.water = h.has_water ? (uint8_t)((1 << TW_OFF) | (1 << TW_ECO) | (h.water_hot ? 1 << TW_HOT : 0) | (h.water_boost ? 1 << TW_BOOST : 0)) : 0;
  // wie build_controls in ui_heat.cpp: Alde getrennt, iNet Box ohne, Combi ohne E ohne, iNet X nur Elektrostufe
  c.en = h.energy_style == HES_ALDE ? EN_ALDE
         : h.energy_style == HES_NONE || (h.energy_style == HES_TRUMA && !h.has_el) ? EN_NONE
         : h.energy_writable ? EN_TRUMA
                             : EN_INETX;
  c.step = truma_heat_step(h);
  c.sig = cap_sig(c);
}

const HeatCap &cap_bt() {   // Dieselheizung im Akku-Modul: fest Soll-°C (8..36) und Stufe (1..10)
  static HeatCap c;
  if (!c.sig) {
    c.bt = true;
    c.sig = cap_sig(c);
  }
  return c;
}

// Stufenschalter am GX: Stufen 1..max, die Karte zeigt hoechstens 7 – mehr Stufen gehen als Schieberegler (Typ 7).
// Der hat kein Ein/Aus: dann bekommt die Heizung dafuer einen eigenen Teil "on".
const int GX_STEPS_MAX = 7;
bool split_on(const HeatCap &c) { return !c.bt && c.steps > GX_STEPS_MAX; }

int cap_parts(const HeatCap &c) {
  if (c.bt) return 2;
  return 1 + split_on(c) + (c.modes > 1) + (c.fans > 0) + (c.water != 0) +
         (c.en == EN_TRUMA || c.en == EN_INETX ? 1 : c.en == EN_ALDE ? 2 : 0);
}

// Boiler: waehlbare Stufen in der Reihenfolge der Panel-Knoepfe
uint8_t water_list(uint8_t bits, TrumaWater *out) {
  uint8_t n = 0;
  for (int w = TW_OFF; w <= TW_BOOST; w++)
    if (bits & (1 << w)) out[n++] = (TrumaWater)w;
  return n;
}
const char *water_name(const HeatCap &c, TrumaWater w) {
  switch (w) {
    case TW_ECO: return c.water_hot ? tr("Eco") : tr("An");
    case TW_HOT: return tr("Heiß");
    case TW_BOOST: return tr("Boost");
    default: return tr("Aus");
  }
}
// Energie wie die Panel-Knoepfe: 0 Gas, 1 Mix 900, 2 Mix 1800, 3 Elektro 900, 4 Elektro 1800 (iNet X: nur 0..2)
const TrumaEnergy EN_E[5] = {TE_GAS, TE_MIX, TE_MIX, TE_ELECTRIC, TE_ELECTRIC};
const uint16_t EN_P[5] = {0, 900, 1800, 900, 1800};

// Heizungs-Faehigkeiten dieser Auswahl (nullptr = noch nie Status gemeldet)
const HeatCap *cap_find(const Ent &e) {
  if (e.k != K_HEAT) return nullptr;
  if (starts(e.key, BMS_KEY_PREFIX)) return &cap_bt();
  for (auto &c : s_hc)
    if (c.n == e.n && c.key == e.key) return &c;
  return nullptr;
}
// Aus dem aktuellen Status merken; true = neu oder geaendert (Katalog neu senden)
bool cap_learn(const Ent &e, const TrumaHeatInfo &h) {
  HeatCap c;
  cap_of(h, c);
  c.n = e.n;
  c.key = e.key;
  for (auto &x : s_hc)
    if (x.n == e.n && x.key == e.key) {
      if (x.sig == c.sig) return false;
      x = c;
      return true;
    }
  s_hc.push_back(c);
  return true;
}

// ---------------------------------------------------------------- Einstellungen <-> JSON
void to_json(const Ent &e, JsonObject o) {
  o["n"] = e.n;
  o["k"] = KIND_NAME[e.k];
  o["key"] = e.key;
  o["name"] = e.name;
  if (e.k == K_TANK) o["fluid"] = e.fluid;
  if (e.k == K_TEMP) o["tt"] = e.tt;
  if ((e.k == K_TANK || e.k == K_BAT) && e.cap) o["cap"] = e.cap;
  if (e.k == K_TEMP && !e.hk.empty()) o["hk"] = e.hk;
  if (e.k == K_SW) o["dim"] = (bool)e.dim;
  if (e.k == K_SW || e.k == K_HEAT) o["ro"] = (bool)e.ro;
  if (e.k == K_IN) {
    o["lbl"] = e.lbl;
    if (!e.hk.empty()) o["bk"] = e.hk;
  }
  if ((e.k == K_SW || e.k == K_HEAT || e.k == K_IN) && !e.g.empty()) o["g"] = e.g;
}

// Beim Speichern: Auswahl mit dem Geraet abgleichen (dimmbar, Sperrgrund, belegte Plaetze). Nicht gefunden
// (offline, Satellit weg) = wie gewaehlt. Laeuft im Webserver-Task: nur Abfragen, keine LVGL-Funktionen.
std::string live_check(Ent &e, int &places) {
  places = 1;
  if (e.k == K_SW) {
    if (starts(e.key, SATIO_KEY_PREFIX)) {
      SatPoint p;
      if (panelsat_point_get(e.key, p)) {
        if (p.kind != SP_SWITCH || !sw_ctl_ok(p)) return "Dieser Punkt lässt sich am GX nicht als Schalter zeigen.";
        e.dim = p.bri >= 0 && p.ctl != SPC_LOCK;
        if (*lock_why(e.key, &p)) e.ro = 1;
      }
    } else {
      ControlView v;
      if (z2m_get(e.key, v)) e.dim = v.has_bri;
    }
    if (*lock_why(e.key, nullptr)) e.ro = 1;
  } else if (e.k == K_IN) {
    SatPoint p;
    if (panelsat_point_get(e.key, p) && p.kind != SP_INPUT) return "Dieser Punkt ist kein Melder.";
  } else if (e.k == K_HEAT) {
    if (starts(e.key, BMS_KEY_PREFIX)) {
      BmsInfo b;
      if (bms_get(e.key, b) && b.dev != BMS_DEV_HEATER) return "Dieses Gerät ist keine Heizung.";
      places = 2;
    } else {
      TrumaHeatInfo h;
      if (ui_heat_get(e.key, h) && h.has) {
        HeatCap c;
        cap_of(h, c);
        places = cap_parts(c);
      }
    }
  }
  return "";
}

// Liste lesen und pruefen; Fehlertext (deutsch) oder "".
// strict (Speichern aus dem Editor): jeder Fehler bricht ab, Geraete werden abgeglichen, Plaetze gezaehlt.
// Sonst (Laden beim Start): Unbekanntes ueberspringen statt alles zu verwerfen (z. B. nach einem Downgrade).
// avoid: Nummern (Bit n-1), die neue Eintraege nur bekommen, wenn keine andere mehr frei ist (eben noch benutzt:
// ein Befehl vom GX fuer die alte Karte darf nie das neue Geraet treffen).
std::string from_json(JsonArrayConst a, std::vector<Ent> &out, bool strict, uint32_t avoid = 0) {
  if (strict && a.size() > GXOUT_MAX) return "Zu viele Werte (höchstens 32).";
  bool used[GXOUT_MAX + 1] = {};
  int places = 0;
  for (JsonObjectConst x : a) {
    if (out.size() >= GXOUT_MAX) break;
    Ent e;
    int k = kind_of(x["k"] | "");
    if (k < 0) {
      if (strict) return "Ungültige Art.";
      continue;
    }
    e.k = (uint8_t)k;
    if (e.k == K_GPS) {   // GPS des Panels: fester Schluessel, hoechstens einmal
      if (!WITH_GPS) continue;   // Firmware ohne GPS (z. B. Sicherung von einem anderen Panel): still weglassen
      bool twice = false;
      for (auto &o : out) twice = twice || o.k == K_GPS;
      if (twice) {
        if (strict) return "Höchstens eine GPS-Position je Panel.";
        continue;
      }
      e.key = GPS_KEY;
    } else {
      e.key = field(x, "key", 96);
    }
    if (e.k != K_GPS && !gx_out_key_allowed(e.key)) {
      if (strict) return "Dieser Wert stammt vom GX oder von Victron – er wird nie an den GX gesendet.";
      continue;
    }
    if (!kind_fits(e.key, e.k)) {
      if (strict) return "Diese Art passt nicht zum gewählten Wert.";
      continue;
    }
    bool dup = false;
    for (auto &o : out) dup = dup || (o.key == e.key && o.k == e.k);
    if (dup) continue;
    e.name = field(x, "name", 40);
    int fl = x["fluid"] | 1, tt = x["tt"] | 2;
    long cap = x["cap"] | 0L;
    e.fluid = (uint8_t)(fl >= 0 && fl <= 11 ? fl : 1);
    e.tt = (uint8_t)(tt >= 0 && tt <= 6 ? tt : 2);
    e.cap = (uint16_t)((e.k == K_TANK || e.k == K_BAT) && cap > 0 && cap <= 65000 ? cap : 0);
    if (e.k == K_TEMP) {
      e.hk = field(x, "hk", 96);
      if (!e.hk.empty() && (!starts(e.hk, SATIO_KEY_PREFIX) || !gx_out_key_allowed(e.hk))) {
        if (strict) return "Dieser Wert stammt vom GX oder von Victron – er wird nie an den GX gesendet.";
        e.hk.clear();
      }
    }
    if (e.k == K_SW || e.k == K_HEAT || e.k == K_IN) e.g = field(x, "g", 32);
    if (e.k == K_SW || e.k == K_HEAT) e.ro = (x["ro"] | false) ? 1 : 0;
    if (e.k == K_SW) e.dim = (x["dim"] | false) ? 1 : 0;
    if (e.k == K_IN) {
      int lb = x["lbl"] | 0;
      e.lbl = (uint8_t)(lb >= 0 && lb < LBL_N ? lb : 0);
      e.hk = field(x, "bk", 96);
      if (!e.hk.empty() && (!starts(e.hk, SATIO_KEY_PREFIX) || !gx_out_key_allowed(e.hk) || e.hk == e.key)) {
        if (strict) return "Ungültiger Punkt für „Akku schwach“.";
        e.hk.clear();
      }
    }
    int pl = 1;
    if (strict) {
      std::string err = live_check(e, pl);
      if (!err.empty()) return err;
    }
    places += pl;
    int n = x["n"] | 0;
    e.n = n >= 1 && n <= GXOUT_MAX && !used[n] ? (uint8_t)n : 0;
    if (e.n) used[e.n] = true;
    out.push_back(std::move(e));
  }
  if (strict && places > GXOUT_MAX) return "Zu viele Einträge: Am GX gibt es höchstens 32 Plätze (eine Heizung belegt bis zu 6).";
  for (auto &e : out)   // neue Eintraege: kleinste freie, moeglichst nicht eben freigewordene Nummer
    for (int pass = 0; !e.n && pass < 2; pass++)
      for (int n = 1; n <= GXOUT_MAX; n++)
        if (!used[n] && (pass || !(avoid & bit_of((uint8_t)n)))) {
          used[n] = true;
          e.n = (uint8_t)n;
          break;
        }
  return "";
}

bool save_cfg(const std::vector<Ent> &v, bool on) {
  JsonDocument d(&s_ja);
  JsonArray a = d["items"].to<JsonArray>();
  for (auto &e : v) to_json(e, a.add<JsonObject>());
  PsStr s;
  serializeJson(d, s);
  Preferences p;
  if (!p.begin("gxout", false)) return false;
  bool ok = p.putBool("on", on) > 0;
  if (v.empty()) p.remove("cfg");
  else ok = p.putBytes("cfg", s.data(), s.size()) == s.size() && ok;
  p.end();
  return ok;
}

// Eigener Namensraum "gxctl", nicht in der Sicherung (backup.cpp): Bedienung vom GX ("ctl"), auch in VRM ("vrm") und
// Anmeldung am GX ("reg"). Ein Wiederherstellen schaltet Bedienung/VRM so nie still ein und vergisst nie einen
// retained Katalog am GX (sonst meldet sich das Panel nie mehr ab).
const char *NS_LOCAL = "gxctl";
bool save_ctl(bool ctl, bool vrm) {
  Preferences p;
  if (!p.begin(NS_LOCAL, false)) return false;
  bool ok = p.putBool("ctl", ctl) > 0;
  ok = p.putBool("vrm", vrm) > 0 && ok;
  p.end();
  return ok;
}

void save_reg(bool reg) {
  Preferences p;
  if (!p.begin(NS_LOCAL, false)) return;
  p.putBool("reg", reg);
  p.end();
}

// ---------------------------------------------------------------- Werte lesen
bool sat_get(const std::string &key, SatPoint &p) {
  return starts(key, SATIO_KEY_PREFIX) && !from_gx(key) && !shunt_point(key) && panelsat_point_get(key, p) && p.ok &&
         isfinite(p.value);
}
bool bms_fresh(const std::string &key, BmsInfo &b) { return bms_get(key, b) && b.has && b.age_s <= 300; }
bool mop_get(const std::string &key, MopekaInfo &m) {
  return (mopeka_get(key, m) || panelsat_mopeka_get(key, m)) && m.has && m.age_s <= 1800;
}
bool tru_get(const std::string &key, TrumaInfo &t) {
  return (truma_get(key, t) || panelsat_truma_get(key, t)) && t.has_reading;
}

float temp_c(const SatPoint &p) {   // MQTT-Discovery/HA koennen °F liefern
  return p.unit.find('F') != std::string::npos ? (p.value - 32.0f) * 5.0f / 9.0f : p.value;
}

struct Num {
  PsStr *s;
  bool first = true;
  void add(const char *k, double v, int dec) {
    if (!isfinite(v)) return;
    char b[48];
    snprintf(b, sizeof(b), "%s\"%s\":%.*f", first ? "" : ",", k, dec, v);
    first = false;
    *s += b;
  }
  void raw(const char *k, const char *v) {
    *s += first ? "\"" : ",\"";
    *s += k;
    *s += "\":";
    *s += v;
    first = false;
  }
};

// Werte eines Tanks/Sensors/Akkus als JSON-Objekt ("{}" = gerade kein gueltiger Wert -> am GX ungueltig).
// cells/capah: Akku-Angaben fuer den Katalog (0 = unbekannt).
void frag(const Ent &e, PsStr &out, uint8_t &cells, uint16_t &capah) {
  out = "{";
  Num w{&out};
  cells = 0;
  capah = e.cap;
  std::string suf;
  std::string base = base_of(e.key, &suf);
  if (e.k == K_TANK) {
    float pct = NAN;
    SatPoint p;
    BmsInfo b;
    MopekaInfo m;
    TrumaInfo t;
    if (starts(e.key, SATIO_KEY_PREFIX)) {
      if (sat_get(e.key, p) && (p.kind == SP_TANK || p.cls == SC_LEVEL)) pct = p.value;
    } else if (starts(e.key, BMS_KEY_PREFIX)) {
      int c = atoi(suf.c_str()) - 1;
      if (c >= 0 && c < BMS_TANKS && bms_fresh(base, b) && b.dev == BMS_DEV_TANK && b.tank_pct[c] >= 0) pct = b.tank_pct[c];
    } else if (starts(e.key, MOPEKA_KEY_PREFIX)) {
      if (mop_get(e.key, m)) pct = m.percent;
    } else if (starts(e.key, TRUMA_KEY_PREFIX)) {
      if (tru_get(e.key, t)) pct = t.percent;
    }
    if (isfinite(pct)) w.add("l", pct < 0 ? 0 : pct > 100 ? 100 : pct, 1);
  } else if (e.k == K_TEMP) {
    SatPoint p;
    BmsInfo b;
    if (starts(e.key, SATIO_KEY_PREFIX)) {
      if (sat_get(e.key, p) && p.cls == SC_TEMP) w.add("t", temp_c(p), 1);
    } else if (bms_fresh(base, b)) {
      if (suf.empty() && b.dev == BMS_DEV_CLIMATE) {
        w.add("t", b.temp, 1);
        w.add("h", b.hum, 1);
        w.add("p", b.press, 1);
      } else if (!suf.empty() && suf[0] == 'k' && b.dev == BMS_DEV_FRIDGE) {
        int z = atoi(suf.c_str() + 1) - 1;
        if (z >= 0 && z < 2 && z < b.fr_zones && b.fr_cur[z] != -128) w.add("t", b.fr_cur[z], 1);
      }
    }
    if (!e.hk.empty() && !w.first) {   // Feuchte nur zusammen mit einer Temperatur
      SatPoint h;
      if (sat_get(e.hk, h) && h.cls == SC_HUMIDITY) w.add("h", h.value < 0 ? 0 : h.value > 100 ? 100 : h.value, 1);
    }
  } else if (e.k == K_GPS) {
    // {"lat","lon","alt","kmh","crs","sat","fix":1} bzw. ohne aktuelle Position nur {"fix":0}. Unbekanntes (NaN) fehlt.
    // Rundung: Breite/Laenge 6 Stellen (~0,1 m), sonst 1 Stelle – im Stand aendert sich so nur das Rauschen.
    // g.age_s taugt nicht als Alter (Meshtastic/Handy erneuern es jede Sekunde) – g.src_age_s ist das echte.
    bool fix = false;
#if WITH_GPS
    GpsInfo g = gps_info();
    fix = g.fix && isfinite(g.lat) && isfinite(g.lon) && fabs(g.lat) <= 90 && fabs(g.lon) <= 180;
    bool fresh = g.src_age_s >= 0 && g.src_age_s <= GPS_MOVE_MAX_AGE_S;   // Geschwindigkeit/Kurs nur von frischer Position
    if (fix) {
      w.add("lat", g.lat, 6);
      w.add("lon", g.lon, 6);
      w.add("alt", g.alt, 1);
      if (fresh) w.add("kmh", g.kmh < 0 ? 0 : g.kmh, 1);
      if (fresh && isfinite(g.course)) {
        double c = fmod((double)g.course, 360.0);
        w.add("crs", c < 0 ? c + 360 : c, 1);
      }
      if (g.used >= 0) w.add("sat", g.used, 0);
    }
#endif
    w.add("fix", fix ? 1 : 0, 0);
  } else {
    BmsInfo b;
    if (bms_get(base, b)) {   // auch ohne frische Werte: Zellenzahl/Kapazitaet fuer den Katalog
      cells = (uint8_t)(b.cells_mv.size() > 32 ? 32 : b.cells_mv.size());
      if (!capah && b.capacity_ah > 0 && b.capacity_ah <= 65000) capah = (uint16_t)b.capacity_ah;
    }
    if (b.has && b.age_s <= 300) {
      float soc = b.soc >= 0 && b.soc <= 100 ? (float)b.soc : NAN;
      w.add("soc", soc, 0);
      if (b.dev == BMS_DEV_PSTATION) {
        if (isfinite(b.ps_in_w) && isfinite(b.ps_out_w)) w.add("p", b.ps_in_w - b.ps_out_w, 0);
      } else {
        w.add("v", b.volt, 2);
        w.add("i", b.amp, 2);
        if (isfinite(b.volt) && isfinite(b.amp)) w.add("p", b.volt * b.amp, 0);
      }
      w.add("t", b.temp, 1);
      int32_t ttg = b.ttg_s > 0 ? b.ttg_s : (b.remain_min > 0 ? b.remain_min * 60 : -1);
      if (ttg > 0) w.add("ttg", ttg, 0);
      if (capah && isfinite(soc)) {
        double rem = capah * soc / 100.0;
        w.add("rem", rem, 1);
        w.add("ah", rem - capah, 1);   // verbraucht (negativ wie bei Victron)
      }
      if (!b.cells_mv.empty()) {
        out += w.first ? "\"c\":[" : ",\"c\":[";
        w.first = false;
        for (size_t i = 0; i < b.cells_mv.size() && i < 32; i++) {
          char c[12];
          snprintf(c, sizeof(c), "%s%.3f", i ? "," : "", b.cells_mv[i] / 1000.0);
          out += c;
        }
        out += "]";
      }
    }
  }
  out += "}";
}

uint32_t fnv(const PsStr &s) {
  uint32_t h = 2166136261u;
  for (char c : s) h = (h ^ (uint8_t)c) * 16777619u;
  return h ? h : 1;
}

std::string topic(const char *what) { return std::string("soc/") + s_host + "/" + what; }

std::string ent_id(const Ent &e) { return std::string(1, KIND_ID[e.k]) + std::to_string(e.n); }

std::string ent_name(const Ent &e) {
  if (!e.name.empty()) return e.name;
  if (e.k == K_GPS) return tr("GPS-Position");   // gibt es nur einmal: ohne Nummer
  static const char *const DEF[K_COUNT] = {"Tank", "Temperatur", "Akku", "Schalter", "Heizung", "Melder", "GPS-Position"};
  return std::string(tr(DEF[e.k])) + " " + std::to_string(e.n);
}

// Stueck "<id>":{…} beginnen bzw. abschliessen
struct Piece {
  PsStr &out;
  std::string id;
  Num w{nullptr};
  Num &begin(const char *part = nullptr) {
    out += out.empty() ? "\"" : ",\"";
    out += id.c_str();
    if (part) {
      out += "_";
      out += part;
    }
    out += "\":{";
    w = Num{&out};
    return w;
  }
  void end() { out += "}"; }
};

// Schalter: {"s":0|1,"d":%} – nicht erreichbar = {} (am GX bleibt der letzte Zustand, Status vom Treiber)
void sw_piece(const Ent &e, PsStr &out) {
  Piece pc{out, ent_id(e)};
  Num &w = pc.begin();
  if (starts(e.key, SATIO_KEY_PREFIX)) {
    SatPoint p;
    if (panelsat_point_get(e.key, p)) {
      // Sperrgrund merken: aendert er sich (z. B. Rueckfrage am E-Block eingeschaltet), Katalog neu senden
      uint32_t b = bit_of(e.n);
      bool lk = *lock_why(e.key, &p) != 0;
      if (lk != ((s_lk & b) != 0)) {
        s_lk = lk ? (s_lk | b) : (s_lk & ~b);
        s_cat_due = true;
      }
      if (p.ok && p.kind == SP_SWITCH) {
        w.add("s", p.on ? 1 : 0, 0);
        if (e.dim && p.bri >= 0) w.add("d", p.bri, 0);
      }
    }
  } else {
    ControlView v;
    if (z2m_get(e.key, v) && v.known && v.online) {
      w.add("s", v.on ? 1 : 0, 0);
      int b = v.bri_pct();
      if (e.dim && v.has_bri && b >= 0) w.add("d", b > 100 ? 100 : b, 0);
    }
  }
  pc.end();
}

// Melder: {"v":0|1,"st":0} – st 1 = nicht erreichbar (Fehler am GX), 2 = Akku des Melders schwach
void in_piece(const Ent &e, PsStr &out) {
  Piece pc{out, ent_id(e)};
  Num &w = pc.begin();
  SatPoint p;
  if (panelsat_point_get(e.key, p) && p.ok && p.kind == SP_INPUT) {
    w.add("v", in_active(p) ? 1 : 0, 0);
    SatPoint b;
    bool low = !e.hk.empty() && panelsat_point_get(e.hk, b) && b.ok && b.on;
    w.add("st", low ? 2 : 0, 0);
  } else {
    w.add("st", 1, 0);
  }
  pc.end();
}

// Heizung: alle Teile; lernt dabei die Faehigkeiten (Katalog neu, wenn geaendert). busy = Bedienteil uebertraegt
// gerade einen Befehl -> nicht senden (sonst springt der Regler am GX zurueck).
void heat_piece(const Ent &e, PsStr &out, bool &busy) {
  Piece pc{out, ent_id(e)};
  if (starts(e.key, BMS_KEY_PREFIX)) {   // Dieselheizung (Bluetooth)
    BmsInfo b;
    bool ok = bms_fresh(e.key, b) && b.dev == BMS_DEV_HEATER;
    Num &w = pc.begin("set");
    if (ok) {
      if (b.ht_on >= 0) w.add("s", b.ht_on == 1 ? 1 : 0, 0);
      if (b.ht_set > 0) w.add("d", b.ht_set, 0);
      w.add("m", b.temp, 1);
    }
    pc.end();
    Num &l = pc.begin("lvl");
    if (ok) {
      if (b.ht_on >= 0) l.add("s", b.ht_on == 1 ? 1 : 0, 0);
      if (b.ht_level > 0) l.add("d", b.ht_level, 0);
    }
    pc.end();
    return;
  }
  TrumaHeatInfo h;
  bool got = ui_heat_get(e.key, h);
  if (got && h.has && cap_learn(e, h)) s_cat_due = true;
  const HeatCap *c = cap_find(e);
  if (!c) return;   // noch nie Status: (noch) nicht im Katalog
  bool ok = got && h.has && h.connected;
  busy = ok && h.busy;
  if (split_on(*c)) {   // viele Stufen: Ein/Aus als eigener Teil, "set" ist dann ein Schieberegler ohne Ein/Aus
    Num &w = pc.begin("on");
    if (ok) w.add("s", h.heat_on ? 1 : 0, 0);
    pc.end();
  }
  {
    Num &w = pc.begin("set");
    if (ok) {
      if (!split_on(*c)) w.add("s", h.heat_on ? 1 : 0, 0);
      w.add("d", h.room_target, c->steps ? 0 : 1);
      if (!c->steps) w.add("m", h.room_actual, 1);
    }
    pc.end();
  }
  if (c->modes > 1) {
    Num &w = pc.begin("mode");
    if (ok && h.heat_mode < c->modes) w.add("d", h.heat_mode, 0);
    pc.end();
  }
  if (c->fans > 0) {
    Num &w = pc.begin("fan");
    if (ok && h.fan < c->fans) w.add("d", h.fan, 0);
    pc.end();
  }
  if (c->water) {
    Num &w = pc.begin("water");
    TrumaWater wl[4];
    uint8_t nw = water_list(c->water, wl);
    for (uint8_t i = 0; ok && i < nw; i++)
      if (wl[i] == h.water) w.add("d", i, 0);
    pc.end();
  }
  if (c->en == EN_TRUMA || c->en == EN_INETX) {
    Num &w = pc.begin("en");
    if (ok) {
      int sel = c->en == EN_TRUMA ? (h.energy == TE_GAS || h.el_power == 0 ? 0 : (h.energy == TE_MIX ? 1 : 3) + (h.el_power >= 1800 ? 1 : 0))
                                  : (h.el_power >= 1800 ? 2 : h.el_power ? 1 : 0);
      w.add("d", sel, 0);
    }
    pc.end();
  } else if (c->en == EN_ALDE) {
    Num &g = pc.begin("gas");
    if (ok) g.add("s", h.energy == TE_GAS || h.energy == TE_MIX ? 1 : 0, 0);
    pc.end();
    Num &w = pc.begin("el");
    if (ok) w.add("d", h.el_power / 1000 > 3 ? 3 : h.el_power / 1000, 0);
    pc.end();
  }
}

// Werte eines Eintrags als fertiges Stueck "<id>":{…} (Heizung: mehrere, durch Komma getrennt; "" = keins)
void piece(const Ent &e, PsStr &out, uint8_t &cells, uint16_t &capah, bool &busy) {
  out.clear();
  cells = 0;
  capah = e.cap;
  busy = false;
  if (e.k == K_SW) sw_piece(e, out);
  else if (e.k == K_IN) in_piece(e, out);
  else if (e.k == K_HEAT) heat_piece(e, out, busy);
  else {
    PsStr f;
    frag(e, f, cells, capah);
    out = "\"";
    out += ent_id(e).c_str();
    out += "\":";
    out += f;
  }
}

// Katalog-Plaetze dieser Auswahl (Heizung: 0 = Faehigkeiten noch unbekannt)
int cat_parts(const Ent &e) {
  if (e.k != K_HEAT) return 1;
  const HeatCap *c = cap_find(e);
  return c ? cap_parts(*c) : 0;
}

std::vector<Ent> copy_cfg() {
  Lock l;
  return s_ent;
}

bool sw_locked(const Ent &e) { return e.ro || *lock_why(e.key, nullptr) || (s_lk & bit_of(e.n)); }

// Katalog-Eintraege einer Heizung (eine Karte am GX: Gruppe = Name der Heizung)
void heat_cat(const Ent &e, const HeatCap &c, JsonArray a) {
  std::string g = cut(e.g.empty() ? ent_name(e) : e.g, 32);
  std::string id = ent_id(e) + "_";
  bool lock = e.ro;
  auto item = [&](const char *part, const char *name, int t) {
    JsonObject o = a.add<JsonObject>();
    o["id"] = id + part;
    o["k"] = "sw";
    o["n"] = name;
    o["t"] = t;
    o["g"] = g;
    if (lock) o["lock"] = true;
    return o;
  };
  // Stufen 1..max: bis 7 Stufenschalter (Typ 4), sonst Schieberegler (Typ 7, ohne Ein/Aus)
  auto steps = [](JsonObject o, int max) {
    if (max > GX_STEPS_MAX) {
      o["t"] = 7;
      o["min"] = 1;
      o["step"] = 1;
      o["dec"] = 0;
    }
    o["max"] = max;
  };
  if (c.bt) {
    JsonObject s = item("set", tr("Temperatur"), 3);
    s["min"] = 8;
    s["max"] = 36;
    s["step"] = 1;
    s["dec"] = 0;
    s["unit"] = "°C";
    steps(item("lvl", tr("Stufe"), 4), 10);   // Ein/Aus hat "set"
    return;
  }
  const char *hname = c.aircon ? tr("Klima") : tr("Heizung");
  if (split_on(c)) item("on", hname, 1);
  {
    JsonObject s = item("set", split_on(c) ? tr("Stufe") : hname, c.steps ? 4 : 3);
    if (c.steps) {
      steps(s, c.steps);
    } else {
      s["min"] = 5;
      s["max"] = 30;
      s["step"] = c.step;
      s["dec"] = c.step < 1 ? 1 : 0;
      s["unit"] = "°C";
    }
  }
  if (c.modes > 1) {
    JsonObject o = item("mode", tr("Modus"), 6);
    JsonArray l = o["labels"].to<JsonArray>();
    for (int i = 0; i < c.modes; i++) l.add(tr(c.mode[i]));
  }
  if (c.fans > 0) {
    JsonObject o = item("fan", tr("Lüfter"), 6);
    JsonArray l = o["labels"].to<JsonArray>();
    for (int i = 0; i < c.fans; i++) l.add(tr(c.fan[i]));
  }
  if (c.water) {
    JsonObject o = item("water", tr("Boiler"), 6);
    JsonArray l = o["labels"].to<JsonArray>();
    TrumaWater wl[4];
    uint8_t nw = water_list(c.water, wl);
    for (uint8_t i = 0; i < nw; i++) l.add(water_name(c, wl[i]));
  }
  if (c.en == EN_TRUMA) {
    JsonObject o = item("en", tr("Energie"), 6);
    JsonArray l = o["labels"].to<JsonArray>();
    const char *N[5] = {c.diesel ? "Diesel" : "Gas", "Mix 900 W", "Mix 1800 W", "Elektro 900 W", "Elektro 1800 W"};
    for (int i = 0; i < 5; i++) l.add(tr(N[i]));
  } else if (c.en == EN_INETX) {
    JsonObject o = item("en", tr("Energie"), 6);
    JsonArray l = o["labels"].to<JsonArray>();
    static const char *const N[3] = {"Elektro aus", "900 W", "1800 W"};
    for (int i = 0; i < 3; i++) l.add(tr(N[i]));
  } else if (c.en == EN_ALDE) {
    item("gas", tr("Gas"), 1);
    JsonObject o = item("el", tr("Elektro"), 6);
    JsonArray l = o["labels"].to<JsonArray>();
    static const char *const N[4] = {"Aus", "1 kW", "2 kW", "3 kW"};
    for (int i = 0; i < 4; i++) l.add(tr(N[i]));
  }
}

// Art und Schluessel eines Eintrags (welches Geraet hinter einer Nummer steht)
uint32_t key_hash(const Ent &e) {
  uint32_t h = (2166136261u ^ (uint8_t)KIND_ID[e.k]) * 16777619u;
  for (char c : e.key) h = (h ^ (uint8_t)c) * 16777619u;
  return h ? h : 1;
}

// Katalog bauen und ablegen; hoechstens GXOUT_MAX Eintraege (was nicht passt, fehlt am GX – Status meldet es)
bool put_cat(const std::vector<Ent> &v) {
  JsonDocument d(&s_ja);
  d["v"] = 1;
  d["name"] = g_settings.hostname.length() ? g_settings.hostname.c_str() : "Simple Open Camper";
  d["ctl"] = ctl_on();         // Treiber gibt Schalter am GX nur dann frei
  d["vrm"] = (bool)s_vrm;      // Schalter/Melder auch in VRM (sonst nur GX-Display, Remote Console im LAN)
  JsonArray a = d["items"].to<JsonArray>();
  int used = 0;
  uint32_t mask = 0;
  uint32_t keys[GXOUT_MAX + 1] = {};
  bool cutoff = false;
  for (auto &e : v) {
    int np = cat_parts(e);
    s_parts[e.n] = (uint8_t)np;
    if (!np) continue;
    if (used + np > GXOUT_MAX) {
      cutoff = true;
      continue;
    }
    used += np;
    mask |= bit_of(e.n);
    keys[e.n] = key_hash(e);
    if (e.k == K_HEAT) {
      heat_cat(e, *cap_find(e), a);
      continue;
    }
    JsonObject o = a.add<JsonObject>();
    o["id"] = ent_id(e);
    o["k"] = e.k == K_SW ? "sw" : KIND_NAME[e.k];
    o["n"] = ent_name(e);
    if (e.k == K_TANK) {
      o["fluid"] = e.fluid;
      if (e.cap) o["cap"] = e.cap;
    } else if (e.k == K_TEMP) {
      o["tt"] = e.tt;
    } else if (e.k == K_BAT) {
      o["cells"] = s_cells[e.n];
      if (s_capah[e.n]) o["cap"] = s_capah[e.n];
    } else if (e.k == K_SW) {
      o["t"] = e.dim ? 2 : 1;
      if (!e.g.empty()) o["g"] = e.g;
      if (sw_locked(e)) o["lock"] = true;
    } else if (e.k == K_GPS) {
      // nur id, k, n: der Treiber legt com.victronenergy.gps.soc_<host>_<id> an (Geraetenummer 60 – eine GPS-Maus
      // am GX hat Vorrang, solange sie eine Position hat)
    } else {   // K_IN: GenericInput, diskret (Wert 0/1 = Index in labels)
      o["t"] = 0;
      if (!e.g.empty()) o["g"] = e.g;
      JsonArray l = o["labels"].to<JsonArray>();
      const Lbl &lb = LBL[e.lbl < LBL_N ? e.lbl : 0];
      for (int i = 0; i < 2; i++) l.add(lb.gx[i] ? lb.gx[i] : tr(lb.ui[i]));
    }
  }
  PsStr s;
  serializeJson(d, s);
  // Revision = Pruefsumme des Inhalts samt der Geraete hinter den Nummern (gleicher Katalog -> gleiche Revision, auch
  // nach einem Neustart). Der Treiber schickt sie in jedem Befehl mit; cmd_exec lehnt Befehle zu einem anderen ab.
  uint32_t rev = fnv(s);
  for (int n = 1; n <= GXOUT_MAX; n++) rev = (rev ^ keys[n]) * 16777619u;
  rev &= 0x7FFFFFFF;
  if (!rev) rev = 1;   // 0 = noch kein Katalog
  d["r"] = rev;
  s.clear();
  serializeJson(d, s);
  if (!cerbo_out_put(CERBO_OUT_CAT, topic("cat").c_str(), s.data(), s.size())) return false;
  s_cat_items = (uint8_t)used;
  s_cat_mask = mask;
  memcpy(s_cat_key, keys, sizeof(s_cat_key));
  s_cat_rev = rev;
  s_cat_cut = cutoff;
  return true;
}

void note_sent() {
  s_sent_ms = millis() | 1;
  s_sent_n = s_sent_n + 1;
}

// Abmelden: leerer retained Katalog (Treiber entfernt die Geraete); erst wenn er uebergeben ist, gilt es
void unregister_tick() {
  s_cat_due = true;   // beim Wiedereinschalten Katalog neu senden
  if (!s_reg) {
    s_unreg_sent = false;
    return;
  }
  if (!cerbo_configured()) {   // GX ausgetragen: cerbo.cpp hat beim alten GX schon abgemeldet (falls verbunden)
    s_reg = false;
    s_unreg_sent = false;
    save_reg(false);
    return;
  }
  if (!cerbo_connected()) {
    s_status = "Abmelden wartet auf den GX …";
    return;
  }
  if (!s_unreg_sent) {
    if (cerbo_out_put(CERBO_OUT_CAT, topic("cat").c_str(), "", 0)) s_unreg_sent = true;
    s_status = "Melde ab …";
  } else if (cerbo_out_idle()) {
    s_reg = false;
    s_unreg_sent = false;
    save_reg(false);
    s_status = "Abgemeldet";
    log_i("GX: Panel-Werte abgemeldet");
  }
}

// ---------------------------------------------------------------- Befehle vom GX (nur loop-Task)
// Soll das Panel soc/<host>/set abonnieren? Nur wenn Werte gesendet werden und die Bedienung erlaubt ist.
void listen_tick() {
#if WITH_GXOUT_CTL
  bool want = ctl_on() && cerbo_configured();
  // jede Sekunde: billig (gleiches Topic kehrt sofort zurueck); fehlgeschlagenes Abonnieren holt in_pump (cerbo.cpp) nach
  if (want || s_listening) cerbo_out_listen(want ? topic("set").c_str() : "");
  if (want == s_listening) return;
  s_listening = want;
  log_i("GX: Befehle vom GX %s", want ? "werden angenommen" : "abbestellt");
#endif
}

struct Cmd {
  char id[25] = "";
  char f = 0;        // 's' Ein/Aus, 'd' Wert
  double v = NAN;
  bool has_r = false;
  uint32_t r = 0;    // Katalog-Revision, zu der die Karte am GX gehoert
};

void cmd_reject(const char *id, const char *why) {
  s_cmd_rej = s_cmd_rej + 1;
  s_rej_ms = millis() | 1;
  snprintf(s_rej_last, sizeof(s_rej_last), "%s: %s", id && *id ? id : "?", why);
  uint32_t now = millis();
  if (!s_rej_log_ms || now - s_rej_log_ms >= 1000) {   // bei einer Flut hoechstens eine Zeile je Sekunde
    s_rej_log_ms = now | 1;
    log_w("GX-Befehl %s abgelehnt: %s", id && *id ? id : "?", why);
  }
}

// {"id":"s3","s":1} bzw. {"id":"h2_set","d":21.5} lesen; false = unbrauchbar (why gesetzt)
bool cmd_parse(const char *buf, size_t len, Cmd &c, const char *&why) {
  JsonDocument d(&s_ja);
  if (deserializeJson(d, buf, len) || !d.is<JsonObject>()) {
    why = "kein gültiges JSON";
    return false;
  }
  const char *id = d["id"] | "";
  size_t il = strlen(id);
  if (!il || il >= sizeof(c.id)) {
    why = "ungültige id";
    return false;
  }
  for (size_t i = 0; i < il; i++) {
    char ch = id[i];
    if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_')) {
      why = "ungültige id";
      return false;
    }
  }
  memcpy(c.id, id, il + 1);
  bool hs = !d["s"].isNull(), hd = !d["d"].isNull();
  if (hs == hd) {
    why = "genau eines von s und d erwartet";
    return false;
  }
  if (hs) {
    if (d["s"].is<bool>()) c.v = d["s"].as<bool>() ? 1 : 0;
    else if (d["s"].is<int>()) c.v = d["s"].as<int>();
    if (c.v != 0 && c.v != 1) {
      why = "s muss 0 oder 1 sein";
      return false;
    }
    c.f = 's';
  } else {
    if (!d["d"].is<double>()) {
      why = "d ist keine Zahl";
      return false;
    }
    c.v = d["d"].as<double>();
    if (!isfinite(c.v)) {
      why = "d ist keine Zahl";
      return false;
    }
    c.f = 'd';
  }
  if (!d["r"].isNull()) {
    if (!d["r"].is<uint32_t>()) {
      why = "ungültige Katalog-Revision";
      return false;
    }
    c.has_r = true;
    c.r = d["r"].as<uint32_t>();
  }
  return true;
}

// ganze Zahl in lo..hi?
bool int_in(double v, int lo, int hi, int &out) {
  if (fabs(v - lround(v)) > 0.01 || v < lo - 0.01 || v > hi + 0.01) return false;
  out = (int)lround(v);
  return true;
}

// Schalter wie Antippen am Panel (ui_tile_switch/ui_tile_set), vorher alle Sperren erneut pruefen
bool exec_sw(const Ent &e, const Cmd &c, std::string &why) {
  if (starts(e.key, SATIO_KEY_PREFIX)) {
    SatPoint p;
    if (!panelsat_point_get(e.key, p) || !p.ok) {
      why = "Gerät nicht erreichbar";
      return false;
    }
    if (p.kind != SP_SWITCH || !(p.ctl == SPC_NONE || p.ctl == SPC_FAN)) {
      why = "kein bedienbarer Schalter";
      return false;
    }
    const char *lk = lock_why(e.key, &p);   // live: pin_off/confirm_off koennen sich mit dem Zustand aendern
    if (*lk) {
      why = lk;
      return false;
    }
    if (c.f == 's') {
      if (ui_tile_switch(e.key, c.v != 0, &why)) return true;
      if (why.empty()) why = "Schalten fehlgeschlagen";
      return false;
    }
    int pct;
    if (!e.dim || p.bri < 0) {
      why = "nicht dimmbar";
      return false;
    }
    if (!int_in(c.v, 0, 100, pct)) {
      why = "Helligkeit außerhalb 0–100";
      return false;
    }
    if (!ui_tile_set(e.key, 'b', pct)) {
      why = "Dimmen fehlgeschlagen";
      return false;
    }
    return true;
  }
  if (*lock_why(e.key, nullptr)) {
    why = lock_why(e.key, nullptr);
    return false;
  }
  ControlView v;
  if (!z2m_get(e.key, v)) {
    why = "Gerät nicht gefunden";
    return false;
  }
  if (!v.online) {
    why = "Gerät nicht erreichbar";
    return false;
  }
  if (c.f == 's') {
    if (ui_tile_switch(e.key, c.v != 0, &why)) return true;
    if (why.empty()) why = "Schalten fehlgeschlagen";
    return false;
  }
  int pct;
  if (!e.dim || !v.has_bri) {
    why = "nicht dimmbar";
    return false;
  }
  if (!int_in(c.v, 0, 100, pct)) {
    why = "Helligkeit außerhalb 0–100";
    return false;
  }
  if (!ui_tile_set(e.key, 'b', pct)) {
    why = "Dimmen fehlgeschlagen";
    return false;
  }
  return true;
}

// Heizung wie die Knoepfe der Panel-Oberflaeche (ui_heat.cpp) – nur An/Aus, Soll, Modus, Luefter, Boiler, Energie.
// Nie: Entkoken, Fehler-Reset, Zeitschaltung, Uhr, Koppeln, Einstellungen.
bool exec_heat(const Ent &e, const char *part, const Cmd &c, std::string &why) {
  const HeatCap *cp = cap_find(e);
  if (!cp) {
    why = "Heizung hat noch keinen Status gemeldet";
    return false;
  }
  const HeatCap &cap = *cp;
  int x;
  if (cap.bt) {   // Dieselheizung (Bluetooth) wie das Fenster der Kachel (ui_victron.cpp)
    BmsInfo b;
    if (!bms_fresh(e.key, b) || b.dev != BMS_DEV_HEATER) {
      why = "Heizung nicht erreichbar";
      return false;
    }
    bool set = !strcmp(part, "set"), lvl = !strcmp(part, "lvl");
    if (!set && !lvl) {
      why = "unbekannter Teil";
      return false;
    }
    if (c.f == 's') {
      if (bms_heater_cmd(b.mac, 0, c.v != 0 ? 1 : 0)) return true;
    } else if (!int_in(c.v, set ? 8 : 1, set ? 36 : 10, x)) {
      why = set ? "Solltemperatur außerhalb 8–36 °C" : "Stufe außerhalb 1–10";
      return false;
    } else if (bms_heater_cmd(b.mac, set ? 2 : 1, x)) {
      return true;
    }
    why = b.ht_err ? "Heizung meldet einen Fehler – nur Ausschalten" : "Befehl nicht angenommen";
    return false;
  }
  TrumaHeatInfo h;
  if (!ui_heat_get(e.key, h) || !h.has) {
    why = "Noch kein Status vom Bedienteil";
    return false;
  }
  HeatCap now;
  cap_of(h, now);
  if (now.sig != cap.sig) {   // Auswahl am GX passt nicht mehr (Katalog folgt im naechsten Takt)
    why = "Heizung hat sich geändert";
    return false;
  }
  float t = isnan(h.room_target) ? 20 : h.room_target;
  if (!strcmp(part, "set")) {
    if (c.f == 's') {   // wie h_onoff_cb
      ui_heat_cmd_heat(e.key, c.v != 0, t, h.heat_mode);
      return true;
    }
    float nt;
    if (cap.steps) {
      if (!int_in(c.v, 1, cap.steps, x)) {
        why = "Stufe außerhalb des Bereichs";
        return false;
      }
      nt = (float)x;
    } else {
      if (c.v < 5 - 0.01 || c.v > 30 + 0.01) {
        why = "Solltemperatur außerhalb 5–30 °C";
        return false;
      }
      nt = roundf((float)c.v / cap.step) * cap.step;
      nt = nt < 5 ? 5 : nt > 30 ? 30 : nt;
    }
    // Ein/Aus bleibt, wie es ist (am Panel schaltet ein neuer Sollwert ein – am GX soll der Regler nicht einschalten)
    ui_heat_cmd_heat(e.key, h.heat_on, nt, h.heat_mode);
    return true;
  }
  if (!strcmp(part, "on")) {   // eigenes Ein/Aus bei vielen Stufen (split_on), wie h_onoff_cb
    if (!split_on(cap) || c.f != 's') {
      why = "unbekannter Teil";
      return false;
    }
    ui_heat_cmd_heat(e.key, c.v != 0, t, h.heat_mode);
    return true;
  }
  if (!strcmp(part, "gas")) {   // Alde-artig: Gas an/aus (wie h_alde_gas_cb)
    if (cap.en != EN_ALDE || c.f != 's') {
      why = "unbekannter Teil";
      return false;
    }
    uint16_t p = h.el_power;
    bool gas = c.v != 0;
    ui_heat_cmd_energy(e.key, gas ? (p ? TE_MIX : TE_GAS) : (p ? TE_ELECTRIC : TE_NONE), p);
    return true;
  }
  if (c.f != 'd') {
    why = "hier nur Auswahl (d)";
    return false;
  }
  if (!strcmp(part, "mode") && cap.modes > 1) {   // wie h_mode_cb: Modus waehlen schaltet ein
    if (!int_in(c.v, 0, cap.modes - 1, x)) {
      why = "Modus außerhalb der Liste";
      return false;
    }
    ui_heat_cmd_heat(e.key, true, t, (uint8_t)x);
    return true;
  }
  if (!strcmp(part, "fan") && cap.fans > 0) {
    if (!int_in(c.v, 0, cap.fans - 1, x)) {
      why = "Lüfterstufe außerhalb der Liste";
      return false;
    }
    ui_heat_cmd_fan(e.key, (uint8_t)x);
    return true;
  }
  if (!strcmp(part, "water") && cap.water) {
    TrumaWater wl[4];
    uint8_t nw = water_list(cap.water, wl);
    if (!int_in(c.v, 0, nw - 1, x)) {
      why = "Boiler-Stufe außerhalb der Liste";
      return false;
    }
    ui_heat_cmd_water(e.key, wl[x]);
    return true;
  }
  if (!strcmp(part, "en") && (cap.en == EN_TRUMA || cap.en == EN_INETX)) {
    if (!int_in(c.v, 0, cap.en == EN_TRUMA ? 4 : 2, x)) {
      why = "Energie außerhalb der Liste";
      return false;
    }
    ui_heat_cmd_energy(e.key, EN_E[x], EN_P[x]);
    return true;
  }
  if (!strcmp(part, "el") && cap.en == EN_ALDE) {   // wie h_alde_el_cb
    if (!int_in(c.v, 0, 3, x)) {
      why = "Elektrostufe außerhalb 0–3";
      return false;
    }
    uint16_t p = (uint16_t)(x * 1000);
    bool gas = h.energy == TE_GAS || h.energy == TE_MIX;
    ui_heat_cmd_energy(e.key, p ? (gas ? TE_MIX : TE_ELECTRIC) : (gas ? TE_GAS : TE_NONE), p);
    return true;
  }
  why = "unbekannter Teil";
  return false;
}

// Einen Befehl pruefen und ausfuehren (loop-Task). Alles wird live erneut geprueft – der Katalog allein schuetzt nicht.
void cmd_exec(const std::vector<Ent> &v, const Cmd &c) {
  if (!ctl_on()) return cmd_reject(c.id, "Bedienung vom GX ist am Panel aus");
  // id zerlegen: <Art><Nummer>[_<Teil>]
  const char *p = c.id + 1;
  int n = 0;
  while (*p >= '0' && *p <= '9' && n <= GXOUT_MAX) n = n * 10 + (*p++ - '0');
  const char *part = *p == '_' ? p + 1 : p;
  if (n < 1 || n > GXOUT_MAX || (*p && *p != '_')) return cmd_reject(c.id, "unbekannte id");
  const Ent *e = nullptr;
  for (auto &x : v)
    if (x.n == n && KIND_ID[x.k] == c.id[0]) e = &x;
  if (!e || !(s_cat_mask & bit_of(e->n))) return cmd_reject(c.id, "nicht im Katalog");
  uint32_t now = millis();
  // Abgelehnt: echten Zustand gleich zuruecksenden, damit der GX nicht den abgelehnten Wert zeigt
  auto reject = [&](const char *why) {
    s_hash[e->n] = 0;
    s_fast_until = (now + FAST_MS) | 1;
    cmd_reject(c.id, why);
  };
  // Gehoert die Karte am GX noch zu diesem Geraet? Eine Nummer kann nach dem Speichern einem anderen Eintrag gehoeren:
  // Revision des Katalogs (vom Treiber) und Geraet hinter der Nummer (gesendeter Katalog) muessen passen.
  if (!c.has_r) return reject("Treiber soc-gx zu alt (ab v0.5)");
  if (c.r != s_cat_rev || key_hash(*e) != s_cat_key[e->n]) return reject("Katalog wurde geändert");
  if (e->k != K_SW && e->k != K_HEAT) return reject("nur Anzeige");
  if ((e->k == K_SW) != (*p == 0)) return reject("unbekannte id");
  if (e->ro) return reject("am Panel auf „Nur anzeigen“ gestellt");
  if (!gx_out_key_allowed(e->key) || !kind_fits(e->key, e->k)) return reject("Quelle nicht erlaubt");
  std::string why;
  bool ok = e->k == K_SW ? exec_sw(*e, c, why) : exec_heat(*e, part, c, why);
  if (!ok) return reject(why.c_str());
  char val[24];
  if (c.f == 's') snprintf(val, sizeof(val), "%s", c.v != 0 ? "an" : "aus");
  else snprintf(val, sizeof(val), "%g", c.v);
  s_cmd_ok = s_cmd_ok + 1;
  s_cmd_ms = now | 1;
  snprintf(s_cmd_last, sizeof(s_cmd_last), "%s (%s) %s", c.id, cut(ent_name(*e), 32).c_str(), val);
  log_i("GX-Befehl %s \"%s\": %s", c.id, ent_name(*e).c_str(), val);
  s_fast_until = (now + FAST_MS) | 1;   // Rueckmeldung schnell an den GX (0 = nicht schnell)
  s_resync_mask |= bit_of(e->n);
  s_resync_ms = now + RESYNC_MS;
}

// Befehle aus der Warteschlange des Cerbo-Tasks holen und ausfuehren (jede loop-Runde; billig, solange keiner wartet)
void cmd_pump() {
#if WITH_GXOUT_CTL
  char buf[260];
  size_t len;
  uint32_t age;
  if (!cerbo_out_cmd_take(buf, sizeof(buf), len, age)) return;
  ExtMem x;
  Cmd c[8];
  int nc = 0;
  int guard = 0;
  do {
    Cmd m;
    const char *why = "";
    if (!cmd_parse(buf, len, m, why)) cmd_reject(m.id, why);
    else if (age > CMD_MAX_AGE_MS) cmd_reject(m.id, "zu alt");
    else {
      // gleiche id und gleiches Feld in dieser Runde: nur der letzte Wert zaehlt – und zwar an seiner Stelle in der
      // Reihenfolge (d=50, s=0, d=80 -> s=0, d=80: am Ende an mit 80 %)
      int j = 0;
      while (j < nc && !(c[j].f == m.f && !strcmp(c[j].id, m.id))) j++;
      if (j < nc) {
        for (int k = j + 1; k < nc; k++) c[k - 1] = c[k];
        nc--;
      }
      if (nc < 8) c[nc++] = m;
    }
  } while (++guard < 8 && cerbo_out_cmd_take(buf, sizeof(buf), len, age));
  if (!nc) return;
  std::vector<Ent> v = copy_cfg();
  for (int i = 0; i < nc; i++) cmd_exec(v, c[i]);
#endif
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
bool gx_out_key_allowed(const std::string &k) {
  if (k.empty() || k.size() > 96 || from_gx(k)) return false;
  return starts(k, SATIO_KEY_PREFIX) || starts(k, BMS_KEY_PREFIX) || starts(k, MOPEKA_KEY_PREFIX) || starts(k, TRUMA_KEY_PREFIX) ||
         truma_heat_is_key(k) || ctl_key(k);
}

bool gx_out_on() { return s_on; }

void gx_out_begin() {
  if (!s_mtx) s_mtx = xSemaphoreCreateMutex();
  snprintf(s_host, sizeof(s_host), "%06llx", (unsigned long long)((ESP.getEfuseMac() >> 24) & 0xFFFFFF));   // MAC-Bytes 4..6
  ExtMem x;
  Preferences p;
  std::string js;
  bool on = false, reg = false, vrm = false, ctl = false;
  bool old_reg = false, old_keys = false;   // aeltere Staende: "reg" (und kurz "vrm") lagen in "gxout"
  if (p.begin("gxout", true)) {
    on = p.getBool("on", false);
    old_keys = p.isKey("reg") || p.isKey("vrm");
    old_reg = p.getBool("reg", false);
    if (size_t n = p.isKey("cfg") ? p.getBytesLength("cfg") : 0) {
      js.resize(n);
      p.getBytes("cfg", &js[0], n);
    }
    p.end();
  }
  // Dort entfernen (auch nach dem Wiederherstellen einer alten Sicherung). "vrm" wird bewusst nicht uebernommen:
  // aus einer Sicherung darf es nie still einschalten, ab Werk aus ist der sichere Stand.
  if (old_keys && p.begin("gxout", false)) {
    p.remove("reg");
    p.remove("vrm");
    p.end();
  }
  if (p.begin(NS_LOCAL, true)) {
    ctl = p.getBool("ctl", false);
    vrm = p.getBool("vrm", false);
    reg = p.getBool("reg", false);
    p.end();
  }
  if (old_reg && !reg) {   // angemeldet ist sicherer als vergessen (sonst bleibt ein retained Katalog am GX stehen)
    reg = true;
    save_reg(true);
  }
  if (!js.empty()) {
    JsonDocument d(&s_ja);
    std::vector<Ent> v;
    if (!deserializeJson(d, js) && from_json(d["items"].as<JsonArrayConst>(), v, false).empty()) {
      Lock l;
      s_ent = std::move(v);
    }
  }
  s_on = on;
  s_reg = reg;
  s_vrm = vrm;
  s_ctl = WITH_GXOUT_CTL && ctl;
  s_dirty = true;
  s_status = on ? "Warte auf den GX …" : "Aus";
  if (on || reg)
    log_i("GX: Panel-Werte senden %s, %u Einträge%s%s", on ? "an" : "aus", (unsigned)s_ent.size(), reg ? ", am GX angemeldet" : "",
          s_ctl ? ", Bedienung vom GX erlaubt" : "");
}

void gx_out_loop() {
  if (!s_mtx) return;
  cmd_pump();   // Befehle vom GX gleich ausfuehren (nicht erst im Sekundentakt)
  uint32_t now = millis();
  if (now - s_tick_ms < TICK_MS) return;
  s_tick_ms = now;
  listen_tick();
  if (s_resync_mask && (int32_t)(now - s_resync_ms) >= 0) {   // bediente Eintraege: echten Zustand sicher senden
    for (int n = 1; n <= GXOUT_MAX; n++)
      if (s_resync_mask & bit_of(n)) s_hash[n] = 0;
    s_resync_mask = 0;
  }
  bool want;
  {
    Lock l;
    want = s_on && !s_ent.empty();
  }
  if (!want) {
    unregister_tick();
    if (!s_reg && !s_unreg_sent) s_status = s_on ? "Keine Werte ausgewählt" : "Aus";
    return;
  }
  s_unreg_sent = false;
  if (!cerbo_configured()) {
    s_status = "Kein GX eingetragen";
    return;
  }
  if (!cerbo_connected()) {
    s_status = "GX nicht verbunden";
    return;
  }
  if (cerbo_out_take_fresh()) s_cat_due = true;   // (wieder) verbunden: alles neu
  bool prune = false;
  if (s_dirty) {
    s_dirty = false;
    s_cat_due = true;
    prune = true;
    memset(s_hash, 0, sizeof(s_hash));
    memset(s_cells, 0, sizeof(s_cells));   // Nummern koennen jetzt zu anderen Akkus gehoeren
    memset(s_capah, 0, sizeof(s_capah));
    s_lk = 0;
  }
  bool fast = s_fast_until && (int32_t)(s_fast_until - now) > 0;
  if (s_fast_until && !fast) s_fast_until = 0;   // sonst nach 2^31 ms Umlauf dauerhaft "schnell"
  uint32_t st_iv = fast ? TICK_MS : ST_MS;
  bool full = s_cat_due || !s_full_ms || now - s_full_ms >= FULL_MS;
  bool hb = !s_hb_ms || now - s_hb_ms >= HB_MS;
  if (!full && now - s_st_ms < st_iv && !hb) return;

  ExtMem x;
  if (full || now - s_st_ms >= st_iv) {
    std::vector<Ent> v = copy_cfg();
    if (prune) {   // Heizungen, die nicht mehr (unter dieser Nummer) gewaehlt sind, vergessen
      for (size_t i = 0; i < s_hc.size();) {
        bool keep = false;
        for (auto &e : v) keep = keep || (e.k == K_HEAT && e.n == s_hc[i].n && e.key == s_hc[i].key);
        if (keep) i++;
        else s_hc.erase(s_hc.begin() + i);
      }
      if (s_hc.empty()) std::vector<HeatCap, PsramAllocator<HeatCap>>().swap(s_hc);
    }
    // Werte zuerst lesen (ausserhalb jeder Sperre): Zellenzahl/Kapazitaet der Akkus, Faehigkeiten der Heizungen und
    // Sperrgruende der Schalter gehoeren in den Katalog
    std::vector<PsStr, PsramAllocator<PsStr>> fr(v.size());
    bool busy[GXOUT_MAX] = {};
    for (size_t i = 0; i < v.size() && i < GXOUT_MAX; i++) {
      uint8_t cells;
      uint16_t capah;
      piece(v[i], fr[i], cells, capah, busy[i]);
      if (v[i].k == K_BAT) {
        uint8_t n = v[i].n;
        // Zellenzahl nur bei echter Aenderung uebernehmen (getrennter Akku meldet keine Zellen -> nicht neu anlegen)
        if ((cells && cells != s_cells[n]) || capah != s_capah[n]) {
          if (cells) s_cells[n] = cells;
          s_capah[n] = capah;
          s_cat_due = true;
        }
      }
    }
    if (s_cat_due) {
      if (!put_cat(v)) return;   // Warteschlange voll/kein Speicher: naechster Takt
      s_cat_due = false;
      full = true;
      if (!s_reg) {
        s_reg = true;
        save_reg(true);
      }
    }
    // Werte: Teilnachrichten bis ST_CHUNK Byte
    PsStr msg;
    std::vector<uint8_t> part;   // Nummern in msg (Pruefsumme erst nach erfolgreicher Uebergabe merken)
    bool fail = false, any = false;
    auto flush = [&]() {
      if (msg.empty()) return;
      msg += "}";
      if (cerbo_out_put(CERBO_OUT_ST, topic("st").c_str(), msg.data(), msg.size())) any = true;
      else {
        fail = true;
        for (uint8_t n : part) s_hash[n] = 0;
      }
      msg.clear();
      part.clear();
    };
    for (size_t i = 0; i < v.size() && i < GXOUT_MAX; i++) {
      uint8_t n = v[i].n;
      // nicht im Katalog; Heizung: Befehl vom GX noch unterwegs (nur kurz nach einem Befehl, sonst haengt nichts fest)
      if (fr[i].empty() || (busy[i] && fast) || !(s_cat_mask & bit_of(n))) continue;
      uint32_t h = fnv(fr[i]);
      if (!full && h == s_hash[n]) continue;
      // GPS: Position rauscht im Stand in der letzten Stelle – auch im schnellen Takt nach einem Befehl hoechstens alle
      // ST_MS senden (Pruefsumme bleibt alt, kommt also im naechsten normalen Takt). Nur im schnellen Takt drosseln
      // (der normale laeuft ohnehin nur alle ST_MS) und mit Spielraum: s_gps_ms = now | 1 liegt bis 1 ms zu spaet,
      // genau 5000 ms spaeter waere es sonst 4999 und GPS kaeme erst nach 10 s.
      bool gps = v[i].k == K_GPS;
      if (gps && fast && !full && s_gps_ms && now - s_gps_ms < ST_MS - TICK_MS / 2) continue;
      if (gps) s_gps_ms = now | 1;
      if (!msg.empty() && msg.size() + fr[i].size() + 2 > ST_CHUNK) flush();
      msg += msg.empty() ? "{" : ",";
      msg += fr[i];
      s_hash[n] = h;
      part.push_back(n);
    }
    flush();
    s_st_ms = now;
    if (full) s_full_ms = fail ? 0 : now;   // nicht alles angekommen: naechstes Mal wieder alles
    if (any) note_sent();
    s_status = fail ? "Warteschlange voll – sende später" : s_cat_cut ? "Zu viele Einträge – einige fehlen am GX" : "Verbunden, sendet";
  }
  if (hb) {
    char b[16];
    snprintf(b, sizeof(b), "%lu", (unsigned long)(now / 1000));
    if (cerbo_out_put(CERBO_OUT_HB, topic("hb").c_str(), b, strlen(b))) s_hb_ms = now;
  }
}

void gx_out_status(JsonObject o) {
  o["on"] = (bool)s_on;
  o["ctl"] = (bool)(WITH_GXOUT_CTL && s_ctl);
  o["status"] = tr(s_status);
  uint32_t sent = s_sent_ms;
  o["sent_ago"] = sent ? (int32_t)((millis() - sent) / 1000) : -1;
  o["items"] = (unsigned)s_cat_items;
  o["reg"] = s_reg;
}

void gx_out_json(JsonObject o) {
  if (!s_mtx) return;
  gx_out_status(o);
  o["max"] = GXOUT_MAX;
  o["host"] = s_host;
  o["cerbo"] = cerbo_configured();
  o["connected"] = cerbo_connected();
  o["sent"] = (uint32_t)s_sent_n;
  o["vrm"] = (bool)s_vrm;
  o["ctl_build"] = (bool)WITH_GXOUT_CTL;   // 0 = Firmware ohne Bedienung vom GX (nur Anzeige)
  o["cut"] = (bool)s_cat_cut;
  {   // Befehle vom GX
    JsonObject c = o["cmd"].to<JsonObject>();
    CerboCmdInfo ci;
    cerbo_out_cmd_info(ci);
    uint32_t now = millis(), okm = s_cmd_ms, rjm = s_rej_ms;
    c["listen"] = ci.subscribed;   // soc/<host>/set beim GX abonniert
    c["ok"] = (uint32_t)s_cmd_ok;
    c["rej"] = (uint32_t)s_cmd_rej;
    c["drop"] = ci.dropped;
    c["last"] = s_cmd_last;
    c["last_ago"] = okm ? (int32_t)((now - okm) / 1000) : -1;
    c["rej_last"] = s_rej_last;
    c["rej_ago"] = rjm ? (int32_t)((now - rjm) / 1000) : -1;
  }
  {   // Melder: waehlbare Zustandstexte (Index = "lbl")
    JsonArray l = o["lbls"].to<JsonArray>();
    for (uint8_t i = 0; i < LBL_N; i++) {
      JsonArray t = l.add<JsonArray>();
      t.add(tr(LBL[i].ui[0]));
      t.add(tr(LBL[i].ui[1]));
    }
  }
  std::vector<Ent> v = copy_cfg();
  JsonArray it = o["sel"].to<JsonArray>();
  int used = 0;
  for (auto &e : v) {
    JsonObject x = it.add<JsonObject>();
    to_json(e, x);
    x["id"] = ent_id(e);
    int np = e.k == K_HEAT ? (starts(e.key, BMS_KEY_PREFIX) ? 2 : s_parts[e.n]) : 1;
    x["parts"] = np;   // Heizung: 0 = noch unbekannt (meldet noch keinen Status)
    used += np;
    if (e.k == K_SW) {   // Sperrgrund jetzt (Satelliten-Punkt) bzw. fest (Quelle)
      SatPoint p;
      const char *why = starts(e.key, SATIO_KEY_PREFIX) && panelsat_point_get(e.key, p) ? lock_why(e.key, &p) : lock_why(e.key, nullptr);
      if (*why) x["why"] = tr(why);
    }
  }
  o["used"] = used;   // belegte Katalog-Plaetze (Heizung mit unbekannten Teilen zaehlt 0)
  // Moegliche Werte (ausserhalb jeder Sperre; Punktlisten fragen andere Module ab)
  JsonArray c = o["cands"].to<JsonArray>();
  JsonArray hum = o["hums"].to<JsonArray>();
  char b[64];
  auto cand = [&](const std::string &key, uint8_t k, const std::string &name, const std::string &src, const std::string &val) {
    JsonObject x = c.add<JsonObject>();
    x["key"] = key;
    x["k"] = KIND_NAME[k];
    x["name"] = name;
    x["src"] = src;
    x["val"] = val;
    return x;
  };
  auto pct_txt = [&](float p) {
    snprintf(b, sizeof(b), "%d%s%%", (int)lroundf(p), NBSP);
    return std::string(b);
  };
  auto dec_txt = [&](float f, int dec, const char *unit) {
    snprintf(b, sizeof(b), "%.*f%s%s", dec, f, NBSP, unit);
    for (char *q = b; *q; q++)
      if (*q == '.') *q = ',';
    return std::string(b);
  };
  // Punkte (Satelliten, Sensoren am Kabel, Bluetooth-Sensoren, Zigbee, Fahrzeug-Busse …)
  std::vector<SatPoint> pts = panelsat_point_list();
  // Melder: Punkt "Akku schwach" desselben Geraets vorschlagen (Zigbee: "<Geraet> Akku schwach")
  auto batt_low_of = [&](const SatPoint &q) -> std::string {
    size_t a = strlen(SATIO_KEY_PREFIX), s = q.key.find('/', a);
    if (s == std::string::npos) return "";
    std::string sat = q.key.substr(0, s + 1);
    for (auto &x : pts) {
      if (x.kind != SP_INPUT || x.key == q.key || !starts(x.key, sat.c_str())) continue;
      for (const char *suf : {"Akku schwach", tr("Akku schwach")}) {
        size_t sl = strlen(suf);
        if (x.name.size() <= sl || x.name.compare(x.name.size() - sl, sl, suf) != 0) continue;
        std::string dev = x.name.substr(0, x.name.size() - sl);   // "<Geraet> "
        if (dev.size() > 1 && starts(q.name, dev.c_str())) return x.key;
      }
    }
    return "";
  };
  for (auto &p : pts) {
    if (!gx_out_key_allowed(p.key)) continue;
    size_t a = strlen(SATIO_KEY_PREFIX), s = p.key.find('/', a);
    std::string src = s == std::string::npos ? p.sat : p.key.substr(a, s - a);
    if (p.kind == SP_SWITCH) {   // Schalter (Licht, Steckdose, Pumpe …); Rollo/Klima/Zahl/Auswahl/Knopf/Text nicht
      if (!sw_ctl_ok(p)) continue;
      std::string val = !p.ok ? std::string("–") : !p.on ? std::string(tr("Aus")) : p.bri >= 0 ? pct_txt(p.bri) : std::string(tr("An"));
      JsonObject x = cand(p.key, K_SW, p.name, src, val);
      x["dim"] = p.bri >= 0 && p.ctl != SPC_LOCK;
      const char *why = lock_why(p.key, &p);
      if (*why) {
        x["lock"] = true;
        x["why"] = tr(why);
      }
      continue;
    }
    if (p.kind == SP_INPUT) {   // Melder/Kontakte (nur Anzeige am GX)
      if (p.ctl != SPC_NONE) continue;
      uint8_t lb = lbl_guess(p.name, p.cls);
      JsonObject x = cand(p.key, K_IN, p.name, src, p.ok ? std::string(tr(LBL[lb].ui[in_active(p) ? 1 : 0])) : std::string("–"));
      x["lbl"] = lb;
      std::string bk = batt_low_of(p);
      if (!bk.empty()) x["bk"] = bk;
      continue;
    }
    if (p.ctl != SPC_NONE) continue;
    bool tank = p.kind == SP_TANK || (p.cls == SC_LEVEL && p.unit == "%");
    if (tank) {
      if (shunt_point(p.key)) continue;
      JsonObject x = cand(p.key, K_TANK, p.name, src, p.ok ? pct_txt(p.value) : std::string("–"));
      if (p.sc_kind == 2 && isfinite(p.sc_cap) && p.sc_cap > 0) {   // Durchfluss-Tank: Tankgroesse in l
        x["fluid"] = fluid_guess(p.name);
        x["cap"] = (int)lroundf(p.sc_cap);
      } else if (p.sc_kind <= 1 && isfinite(p.sc_cap) && p.sc_cap > 0) {   // Gasflaschen-Waage: Fuellmenge kg
        x["fluid"] = 8;
        x["cap"] = (int)lroundf(p.sc_cap);
      } else {
        x["fluid"] = fluid_guess(p.name);
      }
    } else if (p.cls == SC_TEMP) {
      JsonObject x = cand(p.key, K_TEMP, p.name, src, p.ok ? dec_txt(temp_c(p), 1, "°C") : std::string("–"));
      x["tt"] = tt_guess(p.name);
    } else if (p.cls == SC_HUMIDITY) {
      JsonObject x = hum.add<JsonObject>();
      x["key"] = p.key;
      x["name"] = p.name;
      x["src"] = src;
    }
  }
  std::vector<SatPoint>().swap(pts);
  // Lampen und Schaltkanaele (Zigbee2MQTT, Shelly, WLED, virtuelle Schalter, Zigbee direkt …)
  for (auto &w : z2m_all()) {
    if (!gx_out_key_allowed(w.key)) continue;
    int bp = w.bri_pct();
    std::string val = !w.known || !w.online ? std::string("–") : !w.on ? std::string(tr("Aus")) : w.has_bri && bp >= 0 ? pct_txt((float)bp) : std::string(tr("An"));
    JsonObject x = cand(w.key, K_SW, w.name, ctl_src(w.key), val);
    x["dim"] = w.has_bri;
  }
  // Heizungen und Klimaanlagen (Panel und Satelliten)
  std::vector<TrumaHeatInfo> heats = ui_heat_list();
  if (!heats.empty()) {
    Layout lay = layout_get();
    for (auto &h : heats) {
      if (!gx_out_key_allowed(h.key)) continue;
      std::string val = !h.has ? h.status
                        : h.heat_on ? std::string(tr("An")) + "  ·  " + ui_heat_target_text(h, h.room_target)
                                    : std::string(tr("Aus"));
      JsonObject x = cand(h.key, K_HEAT, ui_heat_label(lay, h), h.sat.empty() ? h.source : h.sat, val);
      int np = 0;
      if (h.has) {
        HeatCap hc;
        cap_of(h, hc);
        np = cap_parts(hc);
      }
      x["parts"] = np;   // 0 = noch unbekannt
    }
  }
  // Akku-Modul: Akkus, Power Stations, Tankmodule, Klima-Sensoren, Kuehlboxen, Dieselheizungen (auch an Satelliten)
  for (auto &d : bms_list()) {
    std::string src = d.sat.empty() ? std::string(tr("Bluetooth")) : d.sat;
    if (!gx_out_key_allowed(d.key)) continue;
    if (d.dev == BMS_DEV_BATTERY || d.dev == BMS_DEV_SHUNT || d.dev == BMS_DEV_PSTATION) {
      std::string val = d.soc >= 0 ? pct_txt((float)d.soc) : std::string("–");
      if (isfinite(d.volt)) val += "  ·  " + dec_txt(d.volt, 2, "V");
      JsonObject x = cand(d.key, K_BAT, d.name, src, val);
      if (d.capacity_ah > 0) x["cap"] = d.capacity_ah;
      if (!d.cells_mv.empty()) x["cells"] = (int)d.cells_mv.size();
    } else if (d.dev == BMS_DEV_TANK) {
      int cnt = 0;
      for (int k = 0; k < BMS_TANKS; k++) cnt += d.tank_pct[k] >= 0;
      for (int k = 0; k < BMS_TANKS; k++) {
        if (d.tank_pct[k] < 0 && !(d.tank_names == 1 && k < 3)) continue;
        std::string nm = d.tank_names == 1 ? std::string(tr(vic_tank_name(1, k))) : cnt > 1 ? d.name + " " + std::to_string(k + 1) : d.name;
        JsonObject x = cand(d.key + "#" + std::to_string(k + 1), K_TANK, nm, src, d.tank_pct[k] >= 0 ? pct_txt((float)d.tank_pct[k]) : std::string("–"));
        int fl = fluid_guess(nm);
        if (d.tank_names == 1) fl = k == 0 ? 5 : k == 1 ? 2 : 1;   // iNDUS: Schwarz-, Grau-, Frischwasser
        else if (d.tank_kind >= 0) fl = d.tank_kind == 1 ? 1 : d.tank_kind == 2 ? 2 : d.tank_kind == 3 ? 5 : d.tank_kind == 4 ? 0 : fl;   // Simarine
        x["fluid"] = fl;
        if (d.tank_names == 1 && k < 2 && d.in.vol[k] > 0) x["cap"] = d.in.vol[k];
        else if (isfinite(d.tank_cap_l) && d.tank_cap_l > 0) x["cap"] = (int)lroundf(d.tank_cap_l);
      }
    } else if (d.dev == BMS_DEV_CLIMATE) {
      if (!isfinite(d.temp) && d.has) continue;   // Sensor ohne Temperatur (z. B. Tuerkontakt)
      JsonObject x = cand(d.key, K_TEMP, d.name, src, isfinite(d.temp) ? dec_txt(d.temp, 1, "°C") : std::string("–"));
      x["tt"] = tt_guess(d.name);
    } else if (d.dev == BMS_DEV_FRIDGE) {
      int zones = d.fr_zones > 0 ? (d.fr_zones > 2 ? 2 : d.fr_zones) : 1;
      for (int z = 0; z < zones; z++) {
        std::string nm = zones > 1 ? d.name + " " + std::to_string(z + 1) : d.name;
        JsonObject x = cand(d.key + "#k" + std::to_string(z + 1), K_TEMP, nm, src,
                            d.fr_cur[z] != -128 ? dec_txt((float)d.fr_cur[z], 0, "°C") : std::string("–"));
        x["tt"] = 1;
      }
    } else if (d.dev == BMS_DEV_HEATER) {   // Dieselheizung: am GX Soll-°C und Stufe
      std::string val = d.ht_err ? "E" + std::to_string(d.ht_err)
                        : d.ht_on == 1 ? std::string(tr("An")) + (d.ht_set > 0 ? "  ·  " + std::to_string(d.ht_set) + NBSP + "°C" : std::string())
                        : d.ht_on == 0 ? std::string(tr("Aus"))
                                       : std::string("–");
      JsonObject x = cand(d.key, K_HEAT, d.name, src, val);
      x["parts"] = 2;
    }
  }
  // Gasflaschen und Tanks per Bluetooth (am Panel und an Satelliten)
  std::vector<std::string> seen;
  auto once = [&](const std::string &k) {
    for (auto &s : seen)
      if (s == k) return false;
    seen.push_back(k);
    return true;
  };
  auto mop = [&](const MopekaInfo &m, const std::string &src) {
    if (!once(m.key) || !gx_out_key_allowed(m.key)) return;
    JsonObject x = cand(m.key, K_TANK, m.name.empty() ? std::string(tr("Gasflasche")) : m.name, src, m.has ? pct_txt((float)m.percent) : std::string("–"));
    x["fluid"] = m.medium == MOP_PROPANE ? 8 : 1;
    if (m.capacity > 0) x["cap"] = (int)lroundf(m.capacity);
  };
  auto tru = [&](const TrumaInfo &t, const std::string &src) {
    if (!once(t.key) || !gx_out_key_allowed(t.key)) return;
    JsonObject x = cand(t.key, K_TANK, t.name.empty() ? std::string(tr("Gasflasche")) : t.name, src, t.has_reading ? pct_txt((float)t.percent) : std::string("–"));
    x["fluid"] = 8;
    x["cap"] = t.has_reading && t.percent > 5 && t.kg > 0 ? (int)lroundf(t.kg * 100.0f / t.percent) : 11;
  };
  for (auto &m : mopeka_list()) mop(m, "Mopeka");
  for (auto &t : truma_list()) tru(t, "Truma LevelControl");
  for (auto &m : panelsat_mopeka_list()) mop(m, panelsat_via_text(m.key));
  for (auto &t : panelsat_truma_list()) tru(t, panelsat_via_text(t.key));
#if WITH_GPS
  {   // GPS des Panels (Modul am Kabel, Meshtastic oder Handy) – nie eine Position vom GX oder von NMEA 2000
    GpsInfo g = gps_info();
    std::string val;
    if (!gps_cfg().on) val = tr("GPS ist aus");
    else if (!g.fix || !isfinite(g.lat) || !isfinite(g.lon)) val = tr("Keine GPS-Position");
    else {
      snprintf(b, sizeof(b), "%.5f° / %.5f°", g.lat, g.lon);
      for (char *q = b; *q; q++)
        if (*q == '.') *q = ',';
      val = b;
    }
    cand(GPS_KEY, K_GPS, tr("GPS-Position"), tr("GPS des Panels"), val);
  }
#endif
}

std::string gx_out_set(JsonObjectConst o) {
  if (!s_mtx) return "Modul nicht gestartet.";
  ExtMem x;
  bool has_items = o["items"].is<JsonArrayConst>();
  std::vector<Ent> v;
  if (has_items) {
    uint32_t avoid;   // eben noch benutzte Nummern nicht gleich neu vergeben (Befehle fuer die alte Karte am GX)
    {
      Lock l;
      avoid = s_freed;
      for (auto &e : s_ent) avoid |= bit_of(e.n);
    }
    std::string err = from_json(o["items"].as<JsonArrayConst>(), v, true, avoid);
    if (!err.empty()) return err;
  }
  bool on = o["on"].is<bool>() ? o["on"].as<bool>() : (bool)s_on;
  bool ctl = o["ctl"].is<bool>() ? o["ctl"].as<bool>() : (bool)s_ctl;
  bool vrm = o["vrm"].is<bool>() ? o["vrm"].as<bool>() : (bool)s_vrm;
  if (!WITH_GXOUT_CTL) ctl = false;
  std::vector<Ent> copy;
  {
    Lock l;
    if (has_items) {
      uint32_t old = s_freed, now_used = 0;
      for (auto &e : s_ent) old |= bit_of(e.n);
      s_ent.swap(v);
      for (auto &e : s_ent) now_used |= bit_of(e.n);
      s_freed = old & ~now_used;
    }
    copy = s_ent;
  }
  bool was = s_on, was_ctl = s_ctl, was_vrm = s_vrm;
  s_ctl = ctl;   // vor s_on: Einschalten mit Bedienung gilt erst vollstaendig
  s_vrm = vrm;
  s_on = on;
  if (has_items || on != was || ctl != was_ctl || vrm != was_vrm) s_dirty = true;   // Katalog (ctl/vrm) neu senden
  if (on && !was) s_status = "Warte auf den GX …";
  if (ctl != was_ctl) log_i("GX: Bedienung vom GX %s", ctl ? "erlaubt" : "aus");
  // Flash schreiben ausserhalb der Sperre
  bool ok = save_cfg(copy, on);
  if (ctl != was_ctl || vrm != was_vrm) ok = save_ctl(ctl, vrm) && ok;
  if (!ok) return "Speichern fehlgeschlagen (Einstellungsspeicher voll?) – gilt nur bis zum Neustart.";
  return "";
}

void gx_out_debug(const char *arg) {
  if (!s_mtx) return;
  if (arg && *arg) {
#if WITH_GXOUT_CTL
    if (!strncmp(arg, "set ", 4)) {   // Test: Befehl wie vom GX einspielen (gleiche Pruefungen, auch "Bedienung erlaubt")
      const char *j = arg + 4;
      Cmd c;
      const char *why = "";
      if (!cmd_parse(j, strlen(j), c, why)) {
        log_printf("gxout set: %s\n", why);
        cmd_reject(c.id, why);
        return;
      }
      if (!c.has_r) {   // Test am Panel: ohne "r" gilt der zuletzt gesendete Katalog
        c.has_r = true;
        c.r = s_cat_rev;
      }
      ExtMem x;
      std::vector<Ent> v = copy_cfg();
      uint32_t ok0 = s_cmd_ok;
      cmd_exec(v, c);
      log_printf("gxout set %s: %s\n", c.id, s_cmd_ok != ok0 ? "ausgeführt" : s_rej_last);
      return;
    }
#endif
    log_printf("gxout                     Zustand, Werte und Befehle vom GX\n");
    if (WITH_GXOUT_CTL) log_printf("gxout set {\"id\":\"s1\",\"s\":1}  Befehl wie vom GX testen (Bedienung muss erlaubt sein)\n");
    return;
  }
  std::vector<Ent> v = copy_cfg();
  uint32_t sent = s_sent_ms, now = millis();
  log_printf("GX-Ausgabe (Beta): %s, Status \"%s\", Topics soc/%s/…, am GX angemeldet: %s\n", s_on ? "an" : "aus", s_status, s_host,
             s_reg ? "ja" : "nein");
  log_printf("  Cerbo %s, %u Einträge gewählt, Katalog mit %u Plätzen%s (Revision %lu), %lu Mal gesendet, zuletzt vor %ld s\n",
             cerbo_connected() ? "verbunden" : (cerbo_configured() ? "nicht verbunden" : "nicht eingetragen"), (unsigned)v.size(),
             (unsigned)s_cat_items, s_cat_cut ? " (zu viele – einige fehlen)" : "", (unsigned long)s_cat_rev, (unsigned long)s_sent_n,
             sent ? (long)((now - sent) / 1000) : -1L);
  CerboCmdInfo ci;
  cerbo_out_cmd_info(ci);
  log_printf("  Bedienung vom GX: %s%s, VRM: %s, Topic %s (%s), wartend %u, verworfen %lu\n",
             WITH_GXOUT_CTL ? (s_ctl ? "erlaubt" : "aus") : "nicht eingebaut", s_ctl && !s_on ? " (Senden ist aus)" : "",
             s_vrm ? "ja" : "nur lokal", ci.want.empty() ? "–" : ci.want.c_str(), ci.subscribed ? "abonniert" : "nicht abonniert",
             (unsigned)ci.queued, (unsigned long)ci.dropped);
  log_printf("  Befehle: %lu ausgeführt%s%s, %lu abgelehnt%s%s\n", (unsigned long)s_cmd_ok, s_cmd_ok ? ", zuletzt " : "",
             s_cmd_ok ? s_cmd_last : "", (unsigned long)s_cmd_rej, s_cmd_rej ? ", zuletzt " : "", s_cmd_rej ? s_rej_last : "");
  ExtMem x;
  for (auto &e : v) {
    PsStr f;
    uint8_t cells;
    uint16_t capah;
    bool busy;
    piece(e, f, cells, capah, busy);
    std::string extra = e.hk.empty() ? "" : (e.k == K_IN ? " Akku: " : " + ") + e.hk;
    if (e.k == K_SW && sw_locked(e)) extra += " [nur Anzeige]";
    if (e.k == K_HEAT) extra += " [" + std::to_string(cat_parts(e)) + " Plätze" + (e.ro ? ", nur Anzeige" : "") + "]";
    if (!(s_cat_mask & bit_of(e.n))) extra += " [nicht im Katalog]";
    log_printf("  %-4s %-4s \"%s\"  %s%s  -> %s%s\n", ent_id(e).c_str(), KIND_NAME[e.k], ent_name(e).c_str(), e.key.c_str(),
               extra.c_str(), f.empty() ? "–" : f.c_str(), busy ? " (Befehl unterwegs)" : "");
  }
}

#endif   // WITH_GXOUT
