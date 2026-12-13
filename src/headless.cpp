// Geraet ohne Display – siehe headless.h
#include "headless.h"
#if UI_HEADLESS
#include <Arduino.h>
#include <Preferences.h>
#include "net.h"
#include "settings.h"
#include "web_server.h"
#include "wifi2.h"

#ifndef HEADLESS_BOOT_PIN
#define HEADLESS_BOOT_PIN 35   // Taste BOOT (Waveshare ESP32-P4-WIFI6, mit Pull-up)
#endif

namespace {
uint8_t s_count = 0;          // Einschaltzaehler beim Start
bool s_cleared = false;       // Zaehler nach 10 s geloescht
bool s_ap_pending = false;    // 3x: Panel-WLAN zuschalten, sobald das WLAN laeuft
uint32_t s_btn_since = 0;     // BOOT gedrueckt seit (0 = nicht gedrueckt)
bool s_btn_ap = false;        // nach 3 s schon zugeschaltet

void forget_wifi_and_password() {
  Settings st = settings_copy();
  st.wifi_ssid = "";
  st.wifi_pass = "";
  st.ap_pass = "panelsat";   // Panel-WLAN wieder mit dem Passwort ab Werk
  settings_apply(st);
#if WITH_WIFI2
  wifi2_set("", nullptr);
#endif
  web_password_reset();
}
}  // namespace

void headless_boot_check() {
  Preferences p;
  if (!p.begin("devsetup", false)) return;
  s_count = p.getUChar("bootc", 0) + 1;
  p.putUChar("bootc", s_count);
  p.end();
  if (s_count >= 5) {
    log_w("%ux schnell neu gestartet: Zugangspasswort und Panel-WLAN-Passwort zurückgesetzt, Camp-WLAN vergessen", (unsigned)s_count);
    forget_wifi_and_password();
  } else if (s_count >= 3) {
    log_w("%ux schnell neu gestartet: Panel-WLAN zum Einrichten an", (unsigned)s_count);
    s_ap_pending = true;
  }
  pinMode(HEADLESS_BOOT_PIN, INPUT_PULLUP);
}

void headless_loop() {
  uint32_t now = millis();
  if (s_ap_pending && now > 3000) {   // nach net_begin()
    s_ap_pending = false;
    net_open_setup_ap();
  }
  if (!s_cleared && now > 10000) {
    s_cleared = true;
    Preferences p;
    if (p.begin("devsetup", false)) {
      p.putUChar("bootc", 0);
      p.end();
    }
  }
  if (digitalRead(HEADLESS_BOOT_PIN) == LOW) {
    if (!s_btn_since) s_btn_since = now ? now : 1;
    uint32_t held = now - s_btn_since;
    if (held >= 3000 && !s_btn_ap) {
      s_btn_ap = true;
      log_w("Taste BOOT: Panel-WLAN zum Einrichten an");
      net_open_setup_ap();
    }
    if (held >= 10000) {
      log_w("Taste BOOT 10 s: Zugangspasswort zurückgesetzt, Camp-WLAN vergessen – Neustart");
      forget_wifi_and_password();
      delay(500);
      ESP.restart();
    }
  } else {
    s_btn_since = 0;
    s_btn_ap = false;
  }
}
#endif
