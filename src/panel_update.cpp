// Online-Update der Panel-Firmware – siehe panel_update.h.
#include "panel_update.h"
#if WITH_PANEL_UPDATE
#include <Arduino.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_ota_ops.h"
#include "esp_system.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "app.h"
#include "modem.h"
#include "net.h"
#include "soc_version.h"
#include "i18n/i18n.h"

// Oeffentliche Flasher-Seite servt release/ (das Haupt-Repo ist privat, die Seite nicht).
#define PU_BASE "https://cyclemat.github.io/simple-open-camper/release/"
static const char *IMG_URL = PU_BASE "ota/" SOC_OTA_NAME ".bin";   // App-Abbild dieses Panels
static const char *VER_URL = PU_BASE "versionen.txt";              // je Datei eine Zeile "<pfad> <version> (<commit>)"
static const char *VER_KEY = "ota/" SOC_OTA_NAME ".bin";           // Zeilenanfang der eigenen Datei

static volatile int s_state = 0;   // 0 Leerlauf, 1 Update laeuft, 2 fertig (Neustart), 3 Fehler
static std::string s_msg;          // Fortschritt/Fehlertext
static std::string s_online;       // zuletzt online gesehene Version (z. B. "0.2.51")
static volatile bool s_avail = false;
static volatile bool s_chk_run = false;
static volatile bool s_upd_run = false;
static uint32_t s_last_chk = 0;    // millis der letzten Pruefung (0 = noch nie)

// idx-te Zahl aus "0.2.51" bzw. "0.2.51.beta" (0 = Hauptzahl); -1 wenn nicht vorhanden.
static int ver_num(const char *s, int idx) {
  const char *p = s;
  for (int i = 0; i < idx; i++) {
    while (*p && *p != '.') p++;
    if (*p == '.') p++;
    else return -1;
  }
  if (*p < '0' || *p > '9') return -1;
  return atoi(p);
}
// Ist online echt neuer als die eigene Version?
static bool ver_newer(const char *online, const char *mine) {
  for (int i = 0; i < 4; i++) {
    int a = ver_num(online, i), b = ver_num(mine, i);
    if (a < 0) a = 0;
    if (b < 0) b = 0;
    if (a != b) return a > b;
  }
  return false;
}

static std::string jstr(const std::string &s) {
  std::string o = "\"";
  for (char c : s) {
    if (c == '"' || c == '\\') o += '\\';
    if (c == '\n') o += "\\n";
    else o += c;
  }
  return o + "\"";
}

void panel_update_info_json(std::string &out) {
  out = "{\"state\":" + std::to_string(s_state) + ",\"avail\":" + (s_avail ? "true" : "false") +
        ",\"online\":" + jstr(s_online) + ",\"msg\":" + jstr(s_msg) + ",\"busy\":" + (s_state == 1 ? "true" : "false") + "}";
}
int panel_update_state() { return s_state; }
PanelUpdInfo panel_update_get() { return {s_state, s_avail, s_online, s_msg}; }

// GET mit Folgen der GitHub-302 von Hand; liefert geoeffneten Client (Status 200) oder nullptr + msg. Danach lesen,
// dann esp_http_client_close/_cleanup durch den Aufrufer.
static esp_http_client_handle_t http_open(const char *url, std::string &msg, int64_t &len) {
  esp_http_client_config_t cfg = {};
  cfg.url = url;
  cfg.method = HTTP_METHOD_GET;
  cfg.timeout_ms = 20000;
  cfg.buffer_size = 2048;
  cfg.buffer_size_tx = 1024;
  cfg.crt_bundle_attach = esp_crt_bundle_attach;
  cfg.max_redirection_count = 5;
  esp_http_client_handle_t c = esp_http_client_init(&cfg);
  if (!c) {
    msg = "kein Speicher";
    return nullptr;
  }
  if (esp_http_client_open(c, 0) != ESP_OK) {
    msg = "keine Verbindung (Internet?)";
    esp_http_client_cleanup(c);
    return nullptr;
  }
  esp_http_client_fetch_headers(c);
  int st = esp_http_client_get_status_code(c);
  for (int hop = 0; (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) && hop < 5; hop++) {
    esp_http_client_set_redirection(c);
    if (esp_http_client_open(c, 0) != ESP_OK) {
      msg = "Weiterleitung fehlgeschlagen";
      esp_http_client_cleanup(c);
      return nullptr;
    }
    esp_http_client_fetch_headers(c);
    st = esp_http_client_get_status_code(c);
  }
  if (st != 200) {
    msg = "Server meldet " + std::to_string(st);
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
    return nullptr;
  }
  len = esp_http_client_get_content_length(c);
  return c;
}

// Taeglicher Pruef-Task: versionen.txt holen, eigene Zeile suchen, Version merken – danach beendet er sich selbst.
// versionen.txt holen und die eigene Zeile auswerten (s_online, s_avail). false = nicht lesbar.
static bool fetch_online() {
  std::string msg;
  int64_t len = 0;
  bool found = false;
  esp_http_client_handle_t c = http_open(VER_URL, msg, len);
  if (c) {
    const int CAP = 16384;
    char *buf = (char *)heap_caps_malloc(CAP, MALLOC_CAP_SPIRAM);
    if (!buf) buf = (char *)malloc(CAP);   // ohne PSRAM (kleine Panels) notfalls intern
    if (buf) {
      int got = 0;
      while (got < CAP - 1) {
        int k = esp_http_client_read(c, buf + got, CAP - 1 - got);
        if (k <= 0) break;
        got += k;
      }
      buf[got] = 0;
      // Zeile finden, die mit VER_KEY + Leerzeichen beginnt
      size_t kl = strlen(VER_KEY);
      for (char *p = buf; p && *p;) {
        char *nl = strchr(p, '\n');
        if (nl) *nl = 0;
        if (!strncmp(p, VER_KEY, kl) && p[kl] == ' ') {
          char ver[40] = {0};
          sscanf(p + kl + 1, "%39s", ver);
          if (ver[0]) {
            s_online = ver;
            s_avail = ver_newer(ver, SOC_VERSION);
            found = true;
          }
          break;
        }
        p = nl ? nl + 1 : nullptr;
      }
      free(buf);
    }
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
  }
  return found;
}

static void chk_task(void *) {
  fetch_online();
  s_chk_run = false;
  vTaskDelete(nullptr);
}

// Update-Task (Knopf): Abbild laden und streamend in den freien Programmbereich schreiben, dann Neustart.
static void upd_task(void *) {
  std::string msg;
  int64_t len = 0;
  // Erst frisch nachsehen: installiert wird NUR eine echt neuere Version. Sonst holte der Knopf bei gleichem Stand
  // dieselbe (oder bei einem Testbau eine aeltere) Firmware noch einmal (0.2.52).
  bool known = fetch_online();
  if (!known || !s_avail) {
    if (known) {
      s_msg.clear();
      s_state = 0;
      app_toast(tr("Die Panel-Firmware ist aktuell (%s)."), SOC_VERSION);
    } else {
      s_msg = tr("Online-Version nicht lesbar");
      s_state = 3;
      app_toast(tr("Panel-Update nicht möglich: Online-Version nicht lesbar."));
    }
    s_upd_run = false;
    vTaskDelete(nullptr);
    return;
  }
  esp_http_client_handle_t c = http_open(IMG_URL, msg, len);
  if (!c) {
    s_msg = msg;
    s_state = 3;
    s_upd_run = false;
    app_toast("Panel-Update fehlgeschlagen: %s", msg.c_str());
    vTaskDelete(nullptr);
    return;
  }
  bool ok = false;
  std::string err;
  const esp_partition_t *part = esp_ota_get_next_update_partition(nullptr);
  esp_ota_handle_t h = 0;
  if (!part) {
    err = "kein Programmbereich frei";
#if CONFIG_IDF_TARGET_ESP32P4
  } else if (len > (int64_t)part->size && part->size <= 0x600000) {   // alte P4-Aufteilung 2 x 6 MB (bis 0.2.64)
#else
  } else if (len > (int64_t)part->size && part->size <= 0x400000) {   // alte Aufteilung 2 x 4 MB (bis 0.2.26)
#endif
    err = tr("Firmware zu groß für die alte Speicheraufteilung – einmal im Online-Flasher „Nur Firmware“ aufspielen "
             "(Einstellungen bleiben)");
  } else if (len > 0 && (len < 200 * 1024 || len > (int64_t)part->size)) {
    err = "unerwartete Dateigröße";
  } else if (esp_ota_begin(part, len > 0 ? (size_t)len : OTA_SIZE_UNKNOWN, &h) != ESP_OK) {
    err = "OTA-Start fehlgeschlagen";
  } else {
    char *buf = (char *)malloc(4096);
    if (!buf) {
      err = "kein Speicher";
      esp_ota_abort(h);
    } else {
      int64_t done = 0;
      size_t shown = 0;
      bool bad = false;
      while (true) {
        int k = esp_http_client_read(c, buf, 4096);
        if (k < 0) {
          err = "Download abgebrochen";
          bad = true;
          break;
        }
        if (k == 0) break;   // fertig
        if (esp_ota_write(h, buf, k) != ESP_OK) {
          err = "Schreiben fehlgeschlagen";
          bad = true;
          break;
        }
        done += k;
        if (len > 0 && (done - (int64_t)shown >= len / 50 || done == len)) {
          shown = done;
          s_msg = std::to_string((int)(done * 100 / len)) + " %";
        }
      }
      free(buf);
      if (bad) {
        esp_ota_abort(h);
      } else if (len > 0 && done != len) {
        esp_ota_abort(h);
        err = "unvollständig geladen";
      } else if (esp_ota_end(h) != ESP_OK) {
        err = "Firmware ungültig (Prüfung fehlgeschlagen)";
      } else if (esp_ota_set_boot_partition(part) != ESP_OK) {
        err = "Boot-Bereich nicht gesetzt";
      } else {
        ok = true;
      }
    }
  }
  esp_http_client_close(c);
  esp_http_client_cleanup(c);
  if (ok) {
    s_msg.clear();
    s_state = 2;
    s_upd_run = false;
    app_toast("Panel-Firmware geladen – Panel startet neu.");
    vTaskDelay(pdMS_TO_TICKS(1200));
    esp_restart();
  } else {
    s_msg = err;
    s_state = 3;
    s_upd_run = false;
    app_toast("Panel-Update fehlgeschlagen: %s", err.c_str());
  }
  vTaskDelete(nullptr);
}

void panel_update_tick() {
  if (s_chk_run || s_upd_run) return;
  if (!(net_connected() || modem_online())) return;
  uint32_t now = millis();
  if (now < 40000) return;   // WLAN/Zeit erst setzen lassen
  if (s_last_chk && (uint32_t)(now - s_last_chk) < 24UL * 3600 * 1000) return;   // einmal am Tag
  s_last_chk = now;
  s_chk_run = true;
  // TLS braucht Stack; Task wird nur fuer die Pruefung angelegt und beendet sich danach -> kein Dauer-RAM
  if (xTaskCreatePinnedToCore(chk_task, "pupdchk", 8192, nullptr, 1, nullptr, 0) != pdPASS) s_chk_run = false;
}

void panel_update_check_now() {
  if (s_chk_run || s_upd_run) return;
  s_last_chk = 0;
  panel_update_tick();
}

bool panel_update_start(std::string &err) {
  if (s_state == 1 || s_upd_run) {
    err = "Das Update läuft schon";
    return false;
  }
  if (!(net_connected() || modem_online())) {
    err = "Kein Internet – das Update kommt aus dem Netz";
    return false;
  }
  s_msg.clear();
  s_state = 1;
  s_upd_run = true;
  if (xTaskCreatePinnedToCore(upd_task, "pupd", 16384, nullptr, 3, nullptr, 0) != pdPASS) {
    s_state = 3;
    s_upd_run = false;
    err = "Kein Speicher für den Update-Task";
    return false;
  }
  return true;
}
#endif
