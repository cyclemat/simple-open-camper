// Benachrichtigungen aufs Handy (ntfy) – siehe notify.h
#include "notify.h"
#if WITH_NOTIFY
#include <Arduino.h>
#include <Preferences.h>
#include <deque>
#include "psram_alloc.h"
#include <time.h>
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "net.h"
#include "settings.h"

namespace {

struct Msg {
  std::string title, text;
  int prio;
  bool test;
};

SemaphoreHandle_t s_mx = nullptr;   // schuetzt Einstellungen, Warteschlange und Stand
bool s_on = false;
std::string s_server = "https://ntfy.sh", s_topic, s_token;
int s_repeat_min = 30;              // Wiederholsperre in Minuten (0 = aus)
bool s_quiet = false;
int s_q_from = 22 * 60, s_q_to = 7 * 60;   // Nachtruhe in Minuten nach Mitternacht
LazyPsDeque<Msg> s_q;
TaskHandle_t s_task = nullptr;
// Stand fuer die Weboberflaeche
std::string s_last_text, s_last_err;
uint32_t s_last_ms = 0, s_sent = 0, s_failed = 0, s_dropped = 0;
// Wiederholsperre: Pruefsumme der Meldung -> Zeitpunkt; Stundenzaehler
struct Seen {
  uint32_t h, ms;
};
LazyPsDeque<Seen> s_seen;
uint32_t s_hour_ms = 0;
int s_hour_n = 0;

struct Lock {
  Lock() { xSemaphoreTake(s_mx, portMAX_DELAY); }
  ~Lock() { xSemaphoreGive(s_mx); }
};

uint32_t fnv(const std::string &a, const std::string &b) {
  uint32_t h = 2166136261u;
  for (unsigned char c : a) h = (h ^ c) * 16777619u;
  h = (h ^ 0xFF) * 16777619u;
  for (unsigned char c : b) h = (h ^ c) * 16777619u;
  return h;
}

int hm(const char *s, int def) {   // "22:30" -> Minuten
  int h, m;
  if (!s || sscanf(s, "%d:%d", &h, &m) != 2 || h < 0 || h > 23 || m < 0 || m > 59) return def;
  return h * 60 + m;
}

std::string hm_str(int v) {
  char b[8];
  snprintf(b, sizeof(b), "%02d:%02d", v / 60, v % 60);
  return b;
}

bool in_quiet() {
  if (!s_quiet || !net_time_valid()) return false;
  time_t t = time(nullptr);
  struct tm lt;
  localtime_r(&t, &lt);
  int now = lt.tm_hour * 60 + lt.tm_min;
  if (s_q_from == s_q_to) return false;
  return s_q_from < s_q_to ? (now >= s_q_from && now < s_q_to) : (now >= s_q_from || now < s_q_to);
}

void load() {
  Preferences p;
  if (!p.begin("notify", true)) return;
  s_on = p.getBool("on", false);
  s_server = p.getString("srv", "https://ntfy.sh").c_str();
  s_topic = p.getString("topic", "").c_str();
  s_token = p.getString("tok", "").c_str();
  s_repeat_min = p.getUShort("rep", 30);
  s_quiet = p.getBool("q", false);
  s_q_from = p.getUShort("qf", 22 * 60);
  s_q_to = p.getUShort("qt", 7 * 60);
  p.end();
}

void save() {
  Preferences p;
  if (!p.begin("notify", false)) return;
  p.putBool("on", s_on);
  p.putString("srv", s_server.c_str());
  p.putString("topic", s_topic.c_str());
  p.putString("tok", s_token.c_str());
  p.putUShort("rep", s_repeat_min);
  p.putBool("q", s_quiet);
  p.putUShort("qf", s_q_from);
  p.putUShort("qt", s_q_to);
  p.end();
}

// JSON-Veroeffentlichung (POST an die Server-Adresse): Titel und Text in UTF-8 ohne Kopfzeilen-Probleme
bool post_one(const Msg &m, const std::string &server, const std::string &topic, const std::string &token,
              std::string &err) {
  JsonDocument d;
  d["topic"] = topic;
  if (!m.title.empty()) d["title"] = m.title;
  d["message"] = m.text.empty() ? std::string("–") : m.text;
  d["priority"] = m.prio;
  if (m.prio >= 5) d["tags"].add("rotating_light");
  else if (m.test) d["tags"].add("white_check_mark");
  std::string body;
  serializeJson(d, body);

  std::string url = server;
  while (!url.empty() && url.back() == '/') url.pop_back();
  esp_http_client_config_t cfg = {};
  cfg.url = url.c_str();
  cfg.method = HTTP_METHOD_POST;
  cfg.timeout_ms = 15000;
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
  cfg.buffer_size = 1024;
  cfg.buffer_size_tx = 1024;
  esp_http_client_handle_t c = esp_http_client_init(&cfg);
  if (!c) {
    err = "kein Speicher";
    return false;
  }
  esp_http_client_set_header(c, "Content-Type", "application/json");
  if (!token.empty()) esp_http_client_set_header(c, "Authorization", ("Bearer " + token).c_str());
  esp_http_client_set_post_field(c, body.data(), body.size());
  esp_err_t r = esp_http_client_perform(c);
  int st = r == ESP_OK ? esp_http_client_get_status_code(c) : 0;
  esp_http_client_cleanup(c);
  if (r != ESP_OK) {
    err = std::string("keine Verbindung (") + esp_err_to_name(r) + ")";
    return false;
  }
  if (st == 401 || st == 403) err = "Zugang verweigert (Zugangsschlüssel prüfen)";
  else if (st == 429) err = "zu viele Meldungen (Server-Grenze)";
  else if (st < 200 || st >= 300) err = "Server meldet " + std::to_string(st);
  return err.empty();
}

void task(void *) {
  for (;;) {
    Msg m;
    std::string server, topic, token;
    {
      Lock l;
      if (s_q.empty()) {
        s_task = nullptr;
        break;
      }
      m = s_q.front();
      s_q.pop_front();
      server = s_server;
      topic = s_topic;
      token = s_token;
    }
    std::string err;
    bool ok = false;
    for (int i = 0; i < 2 && !ok; i++) {   // ein zweiter Versuch nach kurzer Pause (WLAN gerade weg o. ae.)
      if (i) vTaskDelay(pdMS_TO_TICKS(5000));
      err.clear();
      ok = post_one(m, server, topic, token, err);
    }
    {
      Lock l;
      s_last_ms = millis();
      s_last_text = m.title.empty() ? m.text : m.title + ": " + m.text;
      s_last_err = ok ? "" : err;
      ok ? s_sent++ : s_failed++;
    }
    log_i("ntfy: %s – %s", s_last_text.c_str(), ok ? "gesendet" : err.c_str());
  }
  vTaskDelete(nullptr);
}

}  // namespace

void notify_begin() {
  if (!s_mx) s_mx = xSemaphoreCreateMutex();
  load();
}

bool notify_enabled() { return s_on && !s_topic.empty(); }

bool notify_send(const std::string &title, const std::string &text, int prio, std::string *err, bool test,
                 const std::string &dedup) {
  if (!s_mx) return false;
  auto fail = [&](const char *e) {
    if (err) *err = e;
    return false;
  };
  prio = constrain(prio, 1, 5);
  Lock l;
  if (s_topic.empty()) return fail("Kein Kanal eingetragen");
  if (!test && !s_on) return fail("Benachrichtigungen sind ausgeschaltet");
  uint32_t now = millis();
  if (!test) {
    if (now - s_hour_ms > 3600000UL) {
      s_hour_ms = now;
      s_hour_n = 0;
    }
    if (s_hour_n >= NOTIFY_PER_HOUR) {
      s_dropped++;
      return fail("Zu viele Meldungen in dieser Stunde");
    }
    uint32_t h = fnv(title, dedup.empty() ? text : dedup);
    while (!s_seen.empty() && now - s_seen.front().ms > (uint32_t)s_repeat_min * 60000UL) s_seen.pop_front();
    if (s_repeat_min > 0)
      for (auto &x : s_seen)
        if (x.h == h) {
          s_dropped++;
          return fail("Gleiche Meldung gerade erst gesendet (Wiederholsperre)");
        }
    if (s_repeat_min > 0) {
      if (s_seen.size() >= 32) s_seen.pop_front();
      s_seen.push_back({h, now});
    }
    s_hour_n++;
    if (prio < 5 && in_quiet()) prio = 2;   // Nachtruhe: still zustellen
  }
  if (s_q.size() >= NOTIFY_QUEUE) {
    s_dropped++;
    return fail("Warteschlange voll");
  }
  s_q.push_back({title.substr(0, 120), text.substr(0, 1000), prio, test});
  if (!s_task && xTaskCreatePinnedToCore(task, "notify", 8192, nullptr, 1, &s_task, 1) != pdPASS) {
    s_task = nullptr;
    s_q.clear();
    return fail("Zu wenig Speicher zum Senden");
  }
  return true;
}

void notify_json(JsonObject o) {
  if (!s_mx) return;
  Lock l;
  o["on"] = s_on;
  o["server"] = s_server;
  o["topic"] = s_topic;
  o["has_token"] = !s_token.empty();
  o["repeat"] = s_repeat_min;
  o["quiet"] = s_quiet;
  o["q_from"] = hm_str(s_q_from);
  o["q_to"] = hm_str(s_q_to);
  o["sent"] = s_sent;
  o["failed"] = s_failed;
  o["dropped"] = s_dropped;
  o["busy"] = s_task != nullptr;
  if (s_last_ms) {
    o["last_age"] = (millis() - s_last_ms) / 1000;
    o["last"] = s_last_text;
    o["last_err"] = s_last_err;
  }
}

std::string notify_save(JsonObjectConst in) {
  if (!s_mx) return "nicht bereit";
  {
    Lock l;
    if (in["server"].is<const char *>()) {
      std::string v = in["server"] | "";
      while (!v.empty() && (v.back() == '/' || v.back() == ' ')) v.pop_back();
      if (v.empty()) v = "https://ntfy.sh";
      if (v.rfind("https://", 0) != 0 && v.rfind("http://", 0) != 0) return "Server-Adresse muss mit https:// beginnen";
      s_server = v;
    }
    if (in["topic"].is<const char *>()) {
      std::string v = in["topic"] | "";
      for (char ch : v)
        if (!isalnum((unsigned char)ch) && ch != '-' && ch != '_') return "Kanal: nur Buchstaben, Ziffern, - und _";
      if (v.size() > 64) return "Kanal: höchstens 64 Zeichen";
      s_topic = v;
    }
    if (in["token"].is<const char *>()) s_token = (const char *)(in["token"] | "");
    if (in["repeat"].is<int>()) s_repeat_min = constrain((int)(in["repeat"] | 30), 0, 1440);
    if (in["quiet"].is<bool>()) s_quiet = in["quiet"] | false;
    if (in["q_from"].is<const char *>()) s_q_from = hm(in["q_from"], s_q_from);
    if (in["q_to"].is<const char *>()) s_q_to = hm(in["q_to"], s_q_to);
    if (in["on"].is<bool>()) s_on = in["on"] | false;
    if (s_on && s_topic.empty()) s_on = false;
    save();
  }
  if (in["test"] | false) {
    std::string err;
    std::string name = g_settings.hostname.length() ? g_settings.hostname.c_str() : "Simple Open Camper";
    if (!notify_send(name, "Testnachricht vom Panel – Benachrichtigungen kommen an. / Test message – notifications work.",
                     3, &err, true))
      return err;
  }
  return "";
}

void notify_debug() {
  if (!s_mx) return;
  Lock l;
  log_printf("ntfy: %s, Server %s, Kanal %s, Schluessel %s, Sperre %d min, Nachtruhe %s %s-%s\n",
                s_on ? "an" : "aus", s_server.c_str(), s_topic.empty() ? "(keiner)" : s_topic.c_str(),
                s_token.empty() ? "nein" : "ja", s_repeat_min, s_quiet ? "an" : "aus", hm_str(s_q_from).c_str(),
                hm_str(s_q_to).c_str());
  log_printf("  gesendet %u, Fehler %u, verworfen %u, Warteschlange %u, Sender %s\n", (unsigned)s_sent,
                (unsigned)s_failed, (unsigned)s_dropped, (unsigned)s_q.size(), s_task ? "laeuft" : "aus");
  if (s_last_ms)
    log_printf("  zuletzt vor %u s: %s%s%s\n", (unsigned)((millis() - s_last_ms) / 1000), s_last_text.c_str(),
                  s_last_err.empty() ? "" : " – ", s_last_err.c_str());
}
#endif
