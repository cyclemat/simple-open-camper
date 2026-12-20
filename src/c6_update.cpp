// Funkchip-Update (ESP32-C6) – siehe c6_update.h
#include "c6_update.h"
#if WITH_C6_UPDATE
#include <Arduino.h>
#include <stdio.h>
#include "esp32-hal-hosted.h"
#include "ESP_HostedOTA.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "app.h"
#include "net.h"
#include "modem.h"
#include "sdcard.h"
#include "settings.h"     // bt_panel_off
#include "c6_filter.h"    // Bluetooth-Vorfilter (eigene C6-Firmware)

#define C6_FILE "/sd/c6.bin"
// Unsere eigene C6-Firmware (BLE-Vorfilter + abschaltbares BT), feste Adresse des jeweils neuesten Releases.
#define C6_SOC_URL "https://github.com/cyclemat/soc-c6-hosted/releases/latest/download/c6.bin"

static volatile int s_state = 0;
bool c6_update_running() { return s_state == 1; }
static std::string s_msg;
static int s_source = 0;   // 0 = Internet (Espressif-Original), 1 = /sd/c6.bin, 2 = unser Release (c6.bin aus GitHub)

static std::string ver(void (*get)(uint32_t *, uint32_t *, uint32_t *)) {
  uint32_t a = 0, b = 0, c = 0;
  get(&a, &b, &c);
  char t[32];
  snprintf(t, sizeof(t), "%u.%u.%u", (unsigned)a, (unsigned)b, (unsigned)c);
  return t;
}

C6Info c6_info() {
  C6Info i;
  i.ready = hostedIsInitialized();
  i.fw = ver(hostedGetSlaveVersion);
  i.host = ver(hostedGetHostVersion);
  // Nur EINMAL fragen: hostedHasUpdate() geht ueber die Leitung zum Funkchip und schreibt bei abweichender Version
  // jedes Mal eine Warnung ins Log – die Info-Seite ruft c6_info() aber jede Sekunde auf. Die Antwort aendert sich
  // erst nach einem Funkchip-Update, und das endet mit einem Neustart.
  static int8_t has_upd = -1;
  if (i.ready && has_upd < 0) has_upd = hostedHasUpdate() ? 1 : 0;
  i.update = i.ready && has_upd == 1;
  i.file = fs_exists(C6_FILE);
  i.state = s_state;
  i.msg = s_msg;
  return i;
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

void c6_info_json(std::string &out) {
  C6Info i = c6_info();
  out = "{\"fw\":" + jstr(i.fw) + ",\"host\":" + jstr(i.host) + ",\"ready\":" + (i.ready ? "true" : "false") +
        ",\"update\":" + (i.update ? "true" : "false") + ",\"file\":" + (i.file ? "true" : "false") +
        ",\"state\":" + std::to_string(i.state) + ",\"msg\":" + jstr(i.msg);
  // Bluetooth-Vorfilter: fw "soc" = eigene Filter-Firmware erkannt, "orig" = Original, "" = noch nicht geprueft
  // (Bluetooth nicht gestartet); bt_off = Bluetooth am Panel ausgeschaltet (Einstellung, Stand beim Start)
  out += ",\"filt\":";
  c6f_info_json(out);
  out += std::string(",\"bt_off\":") + (bt_panel_off() ? "true" : "false") +
         ",\"bt_off_set\":" + (settings_copy().bt_off ? "true" : "false") + "}";   // gespeichert (wirkt nach Neustart)
}

// Abbild aus einer Datei in den Funkchip schreiben (blockiert den Aufrufer, ~1 min)
bool c6_update_file(const char *path, std::string &msg) {
  FILE *f = fopen(path, "rb");
  if (!f) {
    msg = std::string("Datei ") + path + " nicht gefunden (SD-Karte eingesteckt?)";
    return false;
  }
  uint8_t hdr[16] = {0};
  fread(hdr, 1, sizeof(hdr), f);
  fseek(f, 0, SEEK_END);
  long size = ftell(f);
  fseek(f, 0, SEEK_SET);
  // Abbild-Kopf: 0xE9, Chip-Kennung bei Byte 12 (13 = ESP32-C6)
  if (hdr[0] != 0xE9 || (hdr[12] | hdr[13] << 8) != 13) {
    fclose(f);
    msg = std::string(path) + " ist keine Firmware für den ESP32-C6";
    return false;
  }
  if (!hostedIsInitialized()) {
    fclose(f);
    msg = "Funkchip nicht bereit";
    return false;
  }
  log_i("Funkchip-Update aus %s (%ld Byte)", path, size);
  uint8_t *buf = (uint8_t *)heap_caps_malloc(1500, MALLOC_CAP_SPIRAM);
  bool ok = buf && hostedBeginUpdate();
  long done = 0;
  while (ok) {
    size_t n = fread(buf, 1, 1500, f);
    if (!n) break;
    ok = hostedWriteUpdate(buf, n);
    done += n;
  }
  fclose(f);
  if (buf) heap_caps_free(buf);
  ok = ok && done == size && hostedEndUpdate() && hostedActivateUpdate();
  if (!ok) msg = "Schreiben in den Funkchip fehlgeschlagen";
  return ok;
}

// Abbild per HTTPS laden (unser GitHub-Release) und in den Funkchip schreiben – ohne SD-Karte. WICHTIG: erst die GANZE
// Datei ins PSRAM laden und die Verbindung schliessen, DANN in den C6 schreiben. Download (WLAN) und C6-OTA laufen beide
// ueber dieselbe SDIO-Leitung zum C6; gleichzeitig behindern sie sich und das Schreiben scheitert. Getrennt = robust.
// TLS gegen das CA-Bundle; GitHub leitet auf den Objektspeicher um (302) -> von Hand folgen.
static bool c6_update_url(const char *url, std::string &msg) {
  if (!hostedIsInitialized()) {
    msg = "Funkchip nicht bereit";
    return false;
  }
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
    return false;
  }
  uint8_t *img = nullptr;   // ganzes Abbild im PSRAM
  int64_t len = 0;
  bool ok = false;
  // ---- 1) Ganze Datei ins PSRAM laden (waehrenddessen wird NICHT in den C6 geschrieben) ----
  do {
    if (esp_http_client_open(c, 0) != ESP_OK) {
      msg = "keine Verbindung (Internet?)";
      break;
    }
    esp_http_client_fetch_headers(c);
    int st = esp_http_client_get_status_code(c);
    for (int hop = 0; (st == 301 || st == 302 || st == 303 || st == 307 || st == 308) && hop < 5; hop++) {
      esp_http_client_set_redirection(c);            // Location-Kopf uebernehmen
      if (esp_http_client_open(c, 0) != ESP_OK) {
        msg = "Weiterleitung fehlgeschlagen";
        st = -1;
        break;
      }
      esp_http_client_fetch_headers(c);
      st = esp_http_client_get_status_code(c);
    }
    if (st != 200) {
      if (msg.empty()) msg = "Server meldet " + std::to_string(st) + " (Release vorhanden?)";
      break;
    }
    len = esp_http_client_get_content_length(c);
    if (len < 16 || len > 4 * 1024 * 1024) {
      msg = "unerwartete Dateigroesse";
      break;
    }
    img = (uint8_t *)heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
    if (!img) {
      msg = "zu wenig PSRAM fuer die Firmware";
      break;
    }
    int64_t got = 0;
    while (got < len) {
      int want = (int)((len - got > 4096) ? 4096 : (len - got));
      int k = esp_http_client_read(c, (char *)img + got, want);
      if (k < 0) {
        msg = "Download abgebrochen";
        break;
      }
      if (k == 0) break;   // EOF
      got += k;
    }
    if (got != len) {
      if (msg.empty()) msg = "unvollstaendig geladen";
      break;
    }
    // Abbild-Kopf pruefen (0xE9, Chip-Kennung 13 = ESP32-C6)
    if (img[0] != 0xE9 || (img[12] | img[13] << 8) != 13) {
      msg = "geladene Datei ist keine ESP32-C6-Firmware";
      break;
    }
    ok = true;
  } while (0);
  // Download-Verbindung IMMER schliessen, bevor in den C6 geschrieben wird (keine Funk-Konkurrenz)
  esp_http_client_close(c);
  esp_http_client_cleanup(c);
  if (!ok) {
    if (img) heap_caps_free(img);
    return false;
  }
  // ---- 2) Jetzt aus dem PSRAM in den C6 schreiben (kein Netzwerkverkehr nebenher) ----
  log_i("Funkchip-Update: %lld Byte geladen, schreibe in den C6 ...", (long long)len);
  ok = hostedBeginUpdate();
  int64_t done = 0;
  while (ok && done < len) {
    size_t n = (size_t)((len - done > 2048) ? 2048 : (len - done));
    ok = hostedWriteUpdate(img + done, n);
    done += n;
  }
  heap_caps_free(img);
  ok = ok && done == len && hostedEndUpdate() && hostedActivateUpdate();
  if (!ok && msg.empty()) msg = "Schreiben in den Funkchip fehlgeschlagen";
  return ok;
}

static void c6_task(void *) {
  std::string msg;
  bool ok;
  if (s_source == 1) ok = c6_update_file(C6_FILE, msg);
  else if (s_source == 2) ok = c6_update_url(C6_SOC_URL, msg);   // unsere Firmware aus dem GitHub-Release
  else {
    ok = updateEspHostedSlave();   // Download von espressif.github.io und Schreiben per SDIO (Arduino-Bibliothek)
    if (!ok) msg = "Download oder Schreiben fehlgeschlagen – WLAN mit Internet? Einzelheiten im seriellen Log";
  }
  s_msg = msg;
  s_state = ok ? 2 : 3;
  if (ok) {
    app_toast("Funkmodul aktualisiert – Panel startet neu.");
    vTaskDelay(pdMS_TO_TICKS(2500));
    ESP.restart();
  } else {
    app_toast("Funkmodul-Update fehlgeschlagen: %s", msg.c_str());
  }
  vTaskDelete(nullptr);
}

static bool c6_start_src(int source, std::string &err) {
  if (s_state == 1) {
    err = "Das Update läuft schon";
    return false;
  }
  if (!hostedIsInitialized()) {
    err = "Funkchip nicht bereit";
    return false;
  }
  if (source == 1 && !fs_exists(C6_FILE)) {
    err = "Keine Datei c6.bin auf der SD-Karte";
    return false;
  }
  if (source != 1 && !net_connected() && !modem_online()) {
    err = "Kein WLAN – das Update kommt aus dem Internet";
    return false;
  }
  s_source = source;
  s_msg.clear();
  s_state = 1;
  // eigener Task: HTTPS-Download + SDIO-Schreiben (~1 min) blockieren weder Oberflaeche noch Webserver
  if (xTaskCreatePinnedToCore(c6_task, "c6upd", 16384, nullptr, 3, nullptr, 0) != pdPASS) {
    s_state = 3;
    err = "Kein Speicher für den Update-Task";
    return false;
  }
  return true;
}

bool c6_update_start(bool from_file, std::string &err) { return c6_start_src(from_file ? 1 : 0, err); }
bool c6_update_soc(std::string &err) { return c6_start_src(2, err); }   // unsere Firmware aus dem GitHub-Release
#endif
