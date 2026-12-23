// Firmware-Update des externen BT-Moduls – siehe btmod_update.h. Holt das App-Abbild (SD oder Internet) ins PSRAM,
// prueft den Kopf (0xE9, Chip 5 = ESP32-C3) und uebergibt es an btmod_hci_fw_update (Leitung + "fw"-Protokoll).
#include "btmod_update.h"
#if WITH_BTMOD_UPDATE
#include <Arduino.h>
#include <stdio.h>
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "app.h"
#include "h2_update.h"   // H2-Funkmodul als BT-Modul: Update ueber den Einmal-Start des H2-Updaters
#include "modem.h"
#include "net.h"
#include "sdcard.h"

#define BTMOD_FILE "/sd/btmod.bin"
// Oeffentliches App-Abbild des Moduls (die Flasher-Seite servt release/ota/): das Haupt-Repo ist privat, die Seite nicht.
#define BTMOD_URL "https://cyclemat.github.io/simple-open-camper/release/ota/bt-modul-c3.bin"

static volatile int s_state = 0;   // 0 Leerlauf, 1 laeuft, 2 fertig, 3 Fehler
static std::string s_msg;
static int s_source = 0;

static bool hdr_ok(const uint8_t *h) {   // Abbild-Kopf: 0xE9, Chip-Kennung bei Byte 12 (5 = ESP32-C3)
  return h[0] == 0xE9 && (h[12] | h[13] << 8) == 5;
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

void btmod_update_info_json(std::string &out) {
  out = "{\"state\":" + std::to_string(s_state) + ",\"msg\":" + jstr(s_msg) +
        ",\"sd\":" + (fs_exists(BTMOD_FILE) ? "true" : "false") + ",\"busy\":" + (s_state == 1 ? "true" : "false") + "}";
}
int btmod_update_state() { return s_state; }

static void progress(size_t done, size_t total) {
  if (total) s_msg = std::to_string(done * 100 / total) + " %";
}

// App-Abbild von der SD-Karte ins PSRAM laden. Rueckgabe = Puffer (PSRAM, Aufrufer gibt frei) oder nullptr + msg.
static uint8_t *load_sd(size_t &size, std::string &msg) {
  FILE *f = fopen(BTMOD_FILE, "rb");
  if (!f) {
    msg = "Keine Datei btmod.bin auf der SD-Karte";
    return nullptr;
  }
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (n < 1024 || n > 4 * 1024 * 1024) {
    fclose(f);
    msg = "btmod.bin hat eine unerwartete Größe";
    return nullptr;
  }
  uint8_t *img = (uint8_t *)heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
  if (!img) {
    fclose(f);
    msg = "zu wenig Speicher für das Abbild";
    return nullptr;
  }
  size_t got = fread(img, 1, n, f);
  fclose(f);
  if ((long)got != n || !hdr_ok(img)) {
    heap_caps_free(img);
    msg = (long)got != n ? "btmod.bin ließ sich nicht lesen" : "btmod.bin ist keine Firmware für den ESP32-C3";
    return nullptr;
  }
  size = n;
  return img;
}

// App-Abbild per HTTPS ins PSRAM laden (GitHub leitet per 302 um -> von Hand folgen). TLS gegen das CA-Bundle.
static uint8_t *load_url(const char *url, size_t &size, std::string &msg) {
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
  uint8_t *img = nullptr;
  int64_t len = 0;
  bool ok = false;
  do {
    if (esp_http_client_open(c, 0) != ESP_OK) {
      msg = "keine Verbindung (Internet?)";
      break;
    }
    esp_http_client_fetch_headers(c);
    int st = esp_http_client_get_status_code(c);
    for (int hop = 0; (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) && hop < 5; hop++) {
      esp_http_client_set_redirection(c);
      if (esp_http_client_open(c, 0) != ESP_OK) {
        msg = "Weiterleitung fehlgeschlagen";
        st = -1;
        break;
      }
      esp_http_client_fetch_headers(c);
      st = esp_http_client_get_status_code(c);
    }
    if (st != 200) {
      if (msg.empty()) msg = "Server meldet " + std::to_string(st);
      break;
    }
    len = esp_http_client_get_content_length(c);
    if (len < 1024 || len > 4 * 1024 * 1024) {
      msg = "unerwartete Dateigröße";
      break;
    }
    img = (uint8_t *)heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
    if (!img) {
      msg = "zu wenig Speicher für das Abbild";
      break;
    }
    int64_t got = 0;
    while (got < len) {
      int want = (int)(len - got > 4096 ? 4096 : len - got);
      int k = esp_http_client_read(c, (char *)img + got, want);
      if (k < 0) {
        msg = "Download abgebrochen";
        break;
      }
      if (k == 0) break;
      got += k;
    }
    if (got != len) {
      if (msg.empty()) msg = "unvollständig geladen";
      break;
    }
    if (!hdr_ok(img)) {
      msg = "geladene Datei ist keine Firmware für den ESP32-C3";
      break;
    }
    ok = true;
  } while (0);
  esp_http_client_close(c);
  esp_http_client_cleanup(c);
  if (!ok) {
    if (img) heap_caps_free(img);
    return nullptr;
  }
  size = len;
  return img;
}

static void btmod_task(void *) {
  std::string msg;
  size_t size = 0;
  uint8_t *img = s_source == 1 ? load_sd(size, msg) : load_url(BTMOD_URL, size, msg);
  if (!img) {
    s_msg = msg;
    s_state = 3;
    app_toast("BT-Modul-Update fehlgeschlagen: %s", msg.c_str());
    vTaskDelete(nullptr);
    return;
  }
  s_msg = "0 %";
  std::string err = btmod_hci_fw_update(img, size, progress);
  heap_caps_free(img);
  if (err.empty()) {
    s_msg.clear();
    s_state = 2;
    app_toast("BT-Modul aktualisiert – läuft wieder als Funkteil.");
  } else {
    s_msg = err;
    s_state = 3;
    app_toast("BT-Modul-Update fehlgeschlagen: %s", err.c_str());
  }
  vTaskDelete(nullptr);
}

bool btmod_update_start(int source, std::string &err) {
  if (s_state == 1) {
    err = "Das Update läuft schon";
    return false;
  }
  if (!btmod_hci_on()) {
    err = "Das BT-Modul ist nicht als Funkteil aktiv";
    return false;
  }
#if WITH_H2_UPDATE
  // Funkteil ist das H2-Funkmodul: nicht der C3-Weg (0xFFE1 kennt es nicht), sondern Neustart in den H2-Updater
  if (btmod_hci_is_h2()) return h2_update_request_once(source, err);
#endif
  if (source == 1 && !fs_exists(BTMOD_FILE)) {
    err = "Keine Datei btmod.bin auf der SD-Karte";
    return false;
  }
  if (source != 1 && !net_connected() && !modem_online()) {
    err = "Kein WLAN – das Update kommt aus dem Internet";
    return false;
  }
  s_source = source;
  s_msg.clear();
  s_state = 1;
  // eigener Task: Download/SD-Lesen + Kabel-Update (~1 min) blockieren weder Oberflaeche noch Webserver
  if (xTaskCreatePinnedToCore(btmod_task, "btmodupd", 16384, nullptr, 3, nullptr, 0) != pdPASS) {
    s_state = 3;
    err = "Kein Speicher für den Update-Task";
    return false;
  }
  return true;
}
#endif
