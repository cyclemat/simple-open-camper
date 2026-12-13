// Ausweich-WLAN – Zugangsdaten (siehe wifi2.h). Gespeichert im NVS-Namensraum "panel" (w2_ssid, w2_pass), damit die
// SD-Sicherung es mitnimmt; das Passwort wird nie ausgegeben.
#include "wifi2.h"
#if WITH_WIFI2
#include <Preferences.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

namespace {
SemaphoreHandle_t s_mtx = nullptr;
String s_ssid, s_pass;
bool s_loaded = false;
volatile bool s_changed = false;

struct Lock {
  Lock() {
    if (!s_mtx) s_mtx = xSemaphoreCreateMutex();   // erster Aufruf kommt aus net_begin (Haupt-Task, vor dem Webserver)
    xSemaphoreTake(s_mtx, portMAX_DELAY);
  }
  ~Lock() { xSemaphoreGive(s_mtx); }
};

void load() {
  if (s_loaded) return;
  s_loaded = true;
  Preferences p;
  if (!p.begin("panel", true)) return;
  if (p.isKey("w2_ssid")) s_ssid = p.getString("w2_ssid", "");
  if (p.isKey("w2_pass")) s_pass = p.getString("w2_pass", "");
  p.end();
}
}  // namespace

bool wifi2_get(String &ssid, String &pass) {
  Lock l;
  load();
  if (s_ssid.isEmpty()) return false;
  ssid = s_ssid;
  pass = s_pass;
  return true;
}

String wifi2_ssid() {
  Lock l;
  load();
  return s_ssid;
}

void wifi2_set(const char *ssid, const char *pass) {
  Lock l;
  load();
  s_ssid = ssid ? ssid : "";
  if (s_ssid.isEmpty()) s_pass = "";
  else if (pass) s_pass = pass;
  Preferences p;
  if (p.begin("panel", false)) {
    if (s_ssid.isEmpty()) {
      p.remove("w2_ssid");
      p.remove("w2_pass");
    } else {
      p.putString("w2_ssid", s_ssid);
      p.putString("w2_pass", s_pass);
    }
    p.end();
  }
  s_changed = true;
}

bool wifi2_take_changed() {
  if (!s_changed) return false;
  s_changed = false;
  return true;
}
#endif
