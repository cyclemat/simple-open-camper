// Wetter vom Internet (Open-Meteo) – siehe weather.h
#include "weather.h"
#include <Arduino.h>
#include <string.h>

// Wettercodes (WMO 4677, wie Open-Meteo sie liefert) – auch ohne WITH_WEATHER (Editor-Vorschau, Kacheln)
const char *weather_code_text(int c) {
  switch (c) {
    case 0: return "Klar";
    case 1: return "Überwiegend klar";
    case 2: return "Teilweise bewölkt";
    case 3: return "Bedeckt";
    case 45: return "Nebel";
    case 48: return "Nebel mit Reif";
    case 51: return "Leichter Nieselregen";
    case 53: return "Nieselregen";
    case 55: return "Starker Nieselregen";
    case 56: case 57: return "Gefrierender Nieselregen";
    case 61: return "Leichter Regen";
    case 63: return "Regen";
    case 65: return "Starker Regen";
    case 66: case 67: return "Gefrierender Regen";
    case 71: return "Leichter Schneefall";
    case 73: return "Schneefall";
    case 75: return "Starker Schneefall";
    case 77: return "Schneegriesel";
    case 80: return "Leichte Regenschauer";
    case 81: return "Regenschauer";
    case 82: return "Heftige Regenschauer";
    case 85: return "Leichte Schneeschauer";
    case 86: return "Schneeschauer";
    case 95: return "Gewitter";
    case 96: case 99: return "Gewitter mit Hagel";
    default: return "–";
  }
}

const char *weather_code_icon(int c, bool day) {
  if (c == 0) return day ? "sun" : "moon";
  if (c == 1 || c == 2) return day ? "cloud_sun" : "cloud_moon";
  if (c == 3) return "cloud";
  if (c == 45 || c == 48) return "cloud_fog";
  if ((c >= 71 && c <= 77) || c == 85 || c == 86) return "cloud_snow";
  if (c >= 95) return "cloud_bolt";
  if (c >= 51) return "cloud_rain";
  return "cloud";
}

std::string weather_wind_dir(float deg) {
  if (isnan(deg)) return "";
  static const char *D[] = {"N", "NO", "O", "SO", "S", "SW", "W", "NW"};
  int i = (int)lroundf(fmodf(deg + 360.0f, 360.0f) / 45.0f) % 8;
  return D[i];
}

#if WITH_WEATHER
#include <Preferences.h>
#include <mutex>
#include <time.h>
#include "esp_http_client.h"
#include "esp_heap_caps.h"
#if APP_MBEDTLS_PSRAM
#include "esp_crt_bundle.h"
#endif
#include "net.h"
#include "modem.h"
#include "gps.h"
#include "pt_ext.h"
#include "sat_proto.h"
#include "i18n/i18n.h"

namespace {

const uint32_t EVERY_MS = 30UL * 60 * 1000;   // regelmaessig
const uint32_t RETRY1_MS = 2UL * 60 * 1000;   // nach dem ersten Fehler
const uint32_t RETRY_MS = 10UL * 60 * 1000;   // nach weiteren Fehlern
const int32_t STALE_S = 3 * 3600;             // aelter = nicht mehr "ok"
const size_t BODY_MAX = 16 * 1024;

struct Cfg {
  bool on = false;
  uint8_t src = 0;             // 0 = GPS, wenn es eine Position hat, sonst von Hand; 1 = immer von Hand
  double lat = NAN, lon = NAN;
  std::string place;
};

std::mutex s_mtx;
Cfg s_cfg;
WeatherData s_d;               // letzte Daten (ohne on/ok/age – die setzt weather_get)
uint32_t s_ok_ms = 0;          // letzter erfolgreicher Abruf
uint32_t s_try_ms = 0;         // letzter Versuch
uint8_t s_fails = 0;
bool s_force = true;
uint32_t s_ver = 1;
uint32_t s_check_ms = 0;
TaskHandle_t s_task = nullptr;
// Auftrag an den Abruf-Task
double s_req_lat = NAN, s_req_lon = NAN;
bool s_req_gps = false;
std::string s_req_place;
uint32_t s_lines_ok = 0, s_lines_err = 0;

double round2(double v) { return round(v * 100.0) / 100.0; }

double dist_km(double la1, double lo1, double la2, double lo2) {
  const double R = 6371.0, k = M_PI / 180.0;
  double dla = (la2 - la1) * k, dlo = (lo2 - lo1) * k;
  double a = sin(dla / 2) * sin(dla / 2) + cos(la1 * k) * cos(la2 * k) * sin(dlo / 2) * sin(dlo / 2);
  return 2 * R * atan2(sqrt(a), sqrt(1 - a));
}

void load() {
  Preferences p;
  if (!p.begin("weather", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.src = p.getUChar("src", 0);
  s_cfg.lat = p.getDouble("lat", NAN);
  s_cfg.lon = p.getDouble("lon", NAN);
  s_cfg.place = p.getString("pl", "").c_str();
  p.end();
}

void save() {
  Preferences p;
  if (!p.begin("weather", false)) return;
  p.putBool("on", s_cfg.on);
  p.putUChar("src", s_cfg.src);
  p.putDouble("lat", s_cfg.lat);
  p.putDouble("lon", s_cfg.lon);
  p.putString("pl", s_cfg.place.c_str());
  p.end();
}

float fnum(JsonVariantConst v) { return v.isNull() ? NAN : v.as<float>(); }

// Antwort von Open-Meteo auswerten; false + err bei Fehler
bool parse(const char *body, size_t len, WeatherData &d, std::string &err) {
  JsonDocument doc;
  if (deserializeJson(doc, body, len)) {
    err = "Antwort unlesbar";
    return false;
  }
  if (doc["error"] | false) {
    err = std::string("Open-Meteo: ") + (doc["reason"] | "Fehler");
    return false;
  }
  JsonObjectConst c = doc["current"];
  if (c.isNull()) {
    err = "Antwort ohne aktuelle Werte";
    return false;
  }
  d.utc_off = doc["utc_offset_seconds"] | 0;
  d.code = c["weather_code"] | -1;
  d.day = (c["is_day"] | 1) != 0;
  d.temp = fnum(c["temperature_2m"]);
  d.feel = fnum(c["apparent_temperature"]);
  d.hum = fnum(c["relative_humidity_2m"]);
  d.wind = fnum(c["wind_speed_10m"]);
  d.gust = fnum(c["wind_gusts_10m"]);
  d.wdir = fnum(c["wind_direction_10m"]);
  d.rain = fnum(c["precipitation"]);
  d.press = fnum(c["pressure_msl"]);
  JsonObjectConst dl = doc["daily"];
  JsonArrayConst t = dl["time"];
  d.ndays = 0;
  for (size_t i = 0; i < t.size() && i < WEATHER_DAYS; i++) {
    WeatherDay &w = d.days[d.ndays++];
    w.t = t[i] | 0;
    w.code = dl["weather_code"][i] | -1;
    w.tmax = fnum(dl["temperature_2m_max"][i]);
    w.tmin = fnum(dl["temperature_2m_min"][i]);
    w.rain = fnum(dl["precipitation_sum"][i]);
    w.wind = fnum(dl["wind_speed_10m_max"][i]);
    JsonVariantConst pr = dl["precipitation_probability_max"][i];
    w.prob = pr.isNull() ? -1 : (int8_t)(pr.as<int>());
    w.rise = dl["sunrise"][i] | 0;
    w.set = dl["sunset"][i] | 0;
  }
  return true;
}

bool fetch(double lat, double lon, WeatherData &d, std::string &err) {
  char url[640];
  snprintf(url, sizeof(url),
           "%s://api.open-meteo.com/v1/forecast?latitude=%.2f&longitude=%.2f"
           "&current=temperature_2m,relative_humidity_2m,apparent_temperature,is_day,precipitation,weather_code,"
           "pressure_msl,wind_speed_10m,wind_direction_10m,wind_gusts_10m"
           "&daily=weather_code,temperature_2m_max,temperature_2m_min,precipitation_sum,precipitation_probability_max,"
           "wind_speed_10m_max,sunrise,sunset&timezone=auto&timeformat=unixtime&forecast_days=%d",
           APP_MBEDTLS_PSRAM ? "https" : "http", lat, lon, WEATHER_DAYS);
  esp_http_client_config_t cfg = {};
  cfg.url = url;
  cfg.method = HTTP_METHOD_GET;
  cfg.timeout_ms = 15000;
  cfg.buffer_size = 1024;
  cfg.buffer_size_tx = 1024;
#if APP_MBEDTLS_PSRAM
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
#endif
  esp_http_client_handle_t c = esp_http_client_init(&cfg);
  if (!c) {
    err = "kein Speicher";
    return false;
  }
  char *buf = nullptr;
  size_t n = 0;
  bool ok = false;
  esp_err_t r = esp_http_client_open(c, 0);
  if (r != ESP_OK) {
    err = std::string("keine Verbindung (") + esp_err_to_name(r) + ")";
  } else {
    esp_http_client_fetch_headers(c);
    int st = esp_http_client_get_status_code(c);
    buf = (char *)heap_caps_malloc(BODY_MAX + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
    if (!buf) buf = (char *)malloc(BODY_MAX + 1);
    if (!buf) {
      err = "kein Speicher";
    } else {
      int k;
      while (n < BODY_MAX && (k = esp_http_client_read(c, buf + n, BODY_MAX - n)) > 0) n += k;
      buf[n] = 0;
      if (st == 200) ok = parse(buf, n, d, err);
      else if (st >= 400 && st < 500 && n) parse(buf, n, d, err);   // Grund steht im JSON ("reason")
      if (!ok && err.empty()) err = "Server meldet " + std::to_string(st);
    }
  }
  esp_http_client_close(c);
  esp_http_client_cleanup(c);
  if (buf) free(buf);
  return ok;
}

void task(void *) {
  double lat, lon;
  bool gps;
  std::string place;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    lat = s_req_lat;
    lon = s_req_lon;
    gps = s_req_gps;
    place = s_req_place;
  }
  WeatherData d;
  std::string err;
  bool ok = fetch(lat, lon, d, err);
  {
    std::lock_guard<std::mutex> l(s_mtx);
    s_try_ms = millis();
    if (ok) {
      d.lat = lat;
      d.lon = lon;
      d.gps = gps;
      d.place = place;
      d.status = "";
      s_d = d;
      s_ok_ms = s_try_ms ? s_try_ms : 1;
      s_fails = 0;
      s_lines_ok++;
    } else {
      s_d.status = err;
      if (s_fails < 255) s_fails++;
      s_lines_err++;
      log_w("Wetter: %s", err.c_str());
    }
    s_ver++;
    s_task = nullptr;
  }
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- Werte wie ein Satellit (pt_ext.h)
std::vector<SatPoint> wx_points() {
  std::vector<SatPoint> r;
  WeatherData d = weather_get();
  if (!d.on) return r;
  bool has = d.ndays > 0;
  auto add = [&](SatPointKind k, uint8_t idx, const char *name, uint8_t cls, const char *unit, float v, bool ok) {
    SatPoint p;
    p.kind = k;
    p.idx = idx;
    p.id = sat_point_id(k, idx);
    p.name = name;
    p.cls = cls;
    p.unit = unit;
    p.ok = ok && !isnan(v);
    p.value = v;
    p.on = k == SP_INPUT && v > 0;
    p.age_s = d.age_s;
    if (!p.ok) p.status = d.status.empty() ? tr("Noch keine Wetterdaten") : d.status;
    r.push_back(p);
  };
  add(SP_TEMP, 1, tr("Temperatur (Wetter)"), SC_TEMP, "\xC2\xB0" "C", d.temp, d.ok);
  if (d.ok) r.back().status = tr(weather_code_text(d.code));
  add(SP_ANALOG, 1, tr("Gefühlt"), SC_TEMP, "\xC2\xB0" "C", d.feel, d.ok);
  add(SP_ANALOG, 2, tr("Wind"), SC_NONE, "km/h", d.wind, d.ok);
  if (d.ok) r.back().status = tr(weather_wind_dir(d.wdir));
  add(SP_ANALOG, 3, tr("Windböen"), SC_NONE, "km/h", d.gust, d.ok);
  add(SP_ANALOG, 4, tr("Luftfeuchte (Wetter)"), SC_HUMIDITY, "%", d.hum, d.ok);
  add(SP_ANALOG, 5, tr("Luftdruck (Wetter)"), SC_PRESSURE, "hPa", d.press, d.ok);
  add(SP_ANALOG, 6, tr("Regen heute"), SC_NONE, "mm", has ? d.days[0].rain : NAN, d.ok && has);
  add(SP_ANALOG, 7, tr("Regenwahrscheinlichkeit heute"), SC_NONE, "%",
      has && d.days[0].prob >= 0 ? (float)d.days[0].prob : NAN, d.ok && has);
  add(SP_ANALOG, 8, tr("Höchstwert heute"), SC_TEMP, "\xC2\xB0" "C", has ? d.days[0].tmax : NAN, d.ok && has);
  add(SP_ANALOG, 9, tr("Tiefstwert heute"), SC_TEMP, "\xC2\xB0" "C", has ? d.days[0].tmin : NAN, d.ok && has);
  add(SP_INPUT, 1, tr("Niederschlag jetzt"), SC_ONOFF, "", isnan(d.rain) ? NAN : (d.rain > 0 ? 1.0f : 0.0f), d.ok);
  if (d.ok) r.back().status = d.rain > 0 ? tr(weather_code_text(d.code)) : tr("trocken");
  return r;
}
uint32_t wx_version() { return weather_version(); }
const PtExt WX_EXT = {WEATHER_SAT_ID, "Wetter (Open-Meteo, Internet)", wx_points, wx_version, nullptr};

// Standort fuer den naechsten Abruf: true + Werte, sonst false (kein Standort)
bool pick(double &lat, double &lon, bool &gps, std::string &place) {
  Cfg c;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    c = s_cfg;
  }
#if WITH_GPS
  if (c.src == 0) {
    GpsInfo g = gps_info();
    if (g.fix && !isnan(g.lat) && !isnan(g.lon)) {
      lat = round2(g.lat);
      lon = round2(g.lon);
      gps = true;
      place = "";
      return true;
    }
  }
#endif
  if (isnan(c.lat) || isnan(c.lon)) return false;
  lat = round2(c.lat);
  lon = round2(c.lon);
  gps = false;
  place = c.place;
  return true;
}

}  // namespace

// ---------------------------------------------------------------- oeffentlich
void weather_begin() {
  {
    std::lock_guard<std::mutex> l(s_mtx);
    load();
  }
  pt_ext_add(&WX_EXT);
}

bool weather_enabled() {
  std::lock_guard<std::mutex> l(s_mtx);
  return s_cfg.on;
}

uint32_t weather_version() {
  std::lock_guard<std::mutex> l(s_mtx);
  return s_ver;
}

WeatherData weather_get() {
  std::lock_guard<std::mutex> l(s_mtx);
  WeatherData d = s_d;
  d.on = s_cfg.on;
  d.age_s = s_ok_ms ? (int32_t)((millis() - s_ok_ms) / 1000) : -1;
  d.ok = d.on && s_ok_ms && d.age_s < STALE_S;
  if (d.on && !s_ok_ms && d.status.empty()) d.status = s_task ? "Wird abgerufen …" : "Noch keine Wetterdaten";
  return d;
}

void weather_loop() {
  uint32_t now = millis();
  if (now - s_check_ms < 5000) return;
  s_check_ms = now;
  bool force;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    if (!s_cfg.on || s_task) return;
    force = s_force;
  }
  double lat, lon;
  bool gps;
  std::string place;
  if (!pick(lat, lon, gps, place)) {
    std::lock_guard<std::mutex> l(s_mtx);
    const char *m = WITH_GPS && s_cfg.src == 0 ? "Kein Standort – GPS ohne Position und keiner von Hand eingetragen"
                                               : "Kein Standort eingetragen";
    if (s_d.status != m) {
      s_d.status = m;
      s_ver++;
    }
    return;
  }
  if (!net_connected() && !modem_online()) return;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    bool due = force || !s_ok_ms || now - s_ok_ms >= EVERY_MS;
    if (!due && !isnan(s_d.lat) && dist_km(lat, lon, s_d.lat, s_d.lon) >= WEATHER_MOVE_KM) due = true;
    if (!due && gps != s_d.gps) due = true;   // GPS kam/ging
    // nach Fehlern nicht im 5-s-Takt
    if (due && s_fails && now - s_try_ms < (s_fails == 1 ? RETRY1_MS : RETRY_MS) && !force) due = false;
    if (!due) return;
    s_force = false;
    s_req_lat = lat;
    s_req_lon = lon;
    s_req_gps = gps;
    s_req_place = place;
    s_try_ms = now;
    if (xTaskCreatePinnedToCore(task, "wetter", 6144, nullptr, 1, &s_task, 1) != pdPASS) {
      s_task = nullptr;
      s_d.status = "Abruf konnte nicht starten (Speicher)";
      if (s_fails < 255) s_fails++;
      s_ver++;
    }
  }
}

void weather_json(JsonObject out) {
  Cfg c;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    c = s_cfg;
  }
  JsonObject j = out["cfg"].to<JsonObject>();
  j["on"] = c.on;
  j["src"] = c.src;
  if (!isnan(c.lat)) j["lat"] = c.lat;
  if (!isnan(c.lon)) j["lon"] = c.lon;
  j["place"] = c.place;
  out["gps"] = (bool)WITH_GPS;
  out["https"] = (bool)APP_MBEDTLS_PSRAM;
  WeatherData d = weather_get();
  JsonObject s = out["st"].to<JsonObject>();
  s["ok"] = d.ok;
  s["status"] = d.status;
  s["age"] = d.age_s;
  if (d.age_s < 0) return;
  s["place"] = d.place;
  s["gps"] = d.gps;
  s["lat"] = d.lat;
  s["lon"] = d.lon;
  s["code"] = d.code;
  s["day"] = d.day;
  s["icon"] = weather_code_icon(d.code, d.day);
  auto put = [](JsonObject o, const char *k, float v) {
    if (!isnan(v)) o[k] = roundf(v * 10) / 10;
  };
  put(s, "temp", d.temp);
  put(s, "feel", d.feel);
  put(s, "hum", d.hum);
  put(s, "wind", d.wind);
  put(s, "gust", d.gust);
  put(s, "wdir", d.wdir);
  put(s, "rain", d.rain);
  put(s, "press", d.press);
  s["utc"] = d.utc_off;
  JsonArray a = s["days"].to<JsonArray>();
  for (int i = 0; i < d.ndays; i++) {
    const WeatherDay &w = d.days[i];
    JsonObject o = a.add<JsonObject>();
    o["t"] = w.t;
    o["code"] = w.code;
    o["icon"] = weather_code_icon(w.code, true);
    put(o, "max", w.tmax);
    put(o, "min", w.tmin);
    put(o, "rain", w.rain);
    put(o, "wind", w.wind);
    if (w.prob >= 0) o["prob"] = w.prob;
    if (w.rise) o["rise"] = w.rise;
    if (w.set) o["set"] = w.set;
  }
}

std::string weather_save(JsonObjectConst in) {
  JsonObjectConst c = in["cfg"];
  if (!c.isNull()) {
    std::lock_guard<std::mutex> l(s_mtx);
    Cfg n = s_cfg;
    if (c["on"].is<bool>()) n.on = c["on"];
    if (c["src"].is<int>()) n.src = c["src"].as<int>() ? 1 : 0;
    if (c["lat"].is<double>() && c["lon"].is<double>()) {
      double la = c["lat"], lo = c["lon"];
      if (isnan(la) || isnan(lo) || la < -90 || la > 90 || lo < -180 || lo > 180) return "Ungültiger Standort";
      n.lat = la;
      n.lon = lo;
    }
    if (c["clear"] | false) n.lat = n.lon = NAN;
    if (c["place"].is<const char *>()) {
      n.place = c["place"].as<const char *>();
      if (n.place.size() > 48) n.place.resize(48);
    }
    bool changed = n.on != s_cfg.on || n.src != s_cfg.src || n.place != s_cfg.place ||
                   !(n.lat == s_cfg.lat || (isnan(n.lat) && isnan(s_cfg.lat))) ||
                   !(n.lon == s_cfg.lon || (isnan(n.lon) && isnan(s_cfg.lon)));
    s_cfg = n;
    save();
    if (changed) {
      s_force = true;
      s_fails = 0;
      s_check_ms = millis() - 5000;
      if (!s_cfg.on) {   // aus: Daten vergessen
        s_d = WeatherData();
        s_ok_ms = 0;
      }
      s_ver++;
    }
  }
  if (in["refresh"] | false) {
    std::lock_guard<std::mutex> l(s_mtx);
    if (!s_cfg.on) return "Wetter ist ausgeschaltet";
    s_force = true;
    s_fails = 0;
    s_check_ms = millis() - 5000;
  }
  return "";
}

std::string weather_debug() {
  Cfg c;
  {
    std::lock_guard<std::mutex> l(s_mtx);
    c = s_cfg;
  }
  WeatherData d = weather_get();
  char b[400];
  std::string s;
  snprintf(b, sizeof(b), "Wetter: %s, Standort %s%s%s, Abruf per %s\n", c.on ? "an" : "aus",
           c.src == 0 ? "vom GPS, sonst von Hand" : "von Hand", c.place.empty() ? "" : " – ", c.place.c_str(),
           APP_MBEDTLS_PSRAM ? "HTTPS" : "HTTP");
  s += b;
  snprintf(b, sizeof(b), "  von Hand: %.4f, %.4f\n  Stand: %s, Alter %ld s, Abrufe ok %lu / Fehler %lu\n", c.lat, c.lon,
           d.status.empty() ? "ok" : d.status.c_str(), (long)d.age_s, (unsigned long)s_lines_ok, (unsigned long)s_lines_err);
  s += b;
  if (d.age_s >= 0) {
    snprintf(b, sizeof(b), "  %.2f, %.2f%s: %.1f C (gefuehlt %.1f), %s, Wind %.0f km/h %s, Boeen %.0f, Feuchte %.0f %%, %d Tage\n",
             d.lat, d.lon, d.gps ? " (GPS)" : "", d.temp, d.feel, weather_code_text(d.code), d.wind,
             weather_wind_dir(d.wdir).c_str(), d.gust, d.hum, d.ndays);
    s += b;
  }
  return s;
}
#endif
