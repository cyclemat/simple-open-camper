// Online-Update des Zigbee-Funkmoduls (ESP32-H2) – siehe h2_update.h.
#include "h2_update.h"
#if WITH_H2_UPDATE
#include <Arduino.h>
#include <Preferences.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "esp_crt_bundle.h"
#include "esp_heap_caps.h"
#include "esp_http_client.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "app.h"
#include "modem.h"
#include "net.h"
#include "sdcard.h"

// Oeffentliche Flasher-Seite servt release/ (das Haupt-Repo ist privat, die Seite nicht).
#define H2_BASE "https://cyclemat.github.io/simple-open-camper/release/"
#define H2_VER_URL H2_BASE "versionen.txt"
#define H2_ZB_URL H2_BASE "ota/zigbee-modul-h2.bin"   // Zigbee-Programm (ota_0)
#define H2_BT_URL H2_BASE "ota/h2-bt-programm.bin"     // Bluetooth-Programm (ota_1)
#define H2_ZB_KEY "ota/zigbee-modul-h2.bin"
#define H2_BT_KEY "ota/h2-bt-programm.bin"
#define H2_ZB_SD "/sd/zigbee-modul-h2.bin"
#define H2_BT_SD "/sd/h2-bt-programm.bin"

static volatile int s_state = 0;   // 0 Leerlauf, 1 laeuft, 2 fertig, 3 Fehler
static std::string s_msg;
static std::string s_zb_new, s_bt_new;   // zuletzt online gesehene Versionen
static volatile bool s_zb_avail = false, s_bt_avail = false;
static volatile bool s_chk_run = false, s_upd_run = false;
static uint32_t s_last_chk = 0;
static int s_source = 0;
static volatile bool s_force = false;   // TEST: beide SD-Abbilder erzwungen senden (ohne Versionscheck)

// idx-te Zahl aus "1.1.0" bzw. "0.2.51"; -1 wenn nicht vorhanden.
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
static bool ver_newer(const char *online, const char *mine) {
  if (!online || !online[0]) return false;   // keine Online-Version -> kein Update
  if (!mine || !mine[0]) return false;        // laufende Version unbekannt -> nicht blind aktualisieren
  // Laufende Version muss wie x.y.z aussehen (echte Nummer). Vor dem ersten Flash mit Update-Empfaenger
  // meldet das Modul als Version einen Git-Kurz-Hash (z. B. "78a2210", kein Punkt) -> dann NICHT anbieten
  // (das alte Modul koennte ein Update ohnehin nicht annehmen und meldet "zu alt").
  { bool dot = false; for (const char *p = mine; *p; p++) if (*p == '.') { dot = true; break; }
    if (!dot) return false; }
  for (int i = 0; i < 4; i++) {
    int a = ver_num(online, i), b = ver_num(mine, i);
    if (a < 0) a = 0;
    if (b < 0) b = 0;
    if (a != b) return a > b;
  }
  return false;
}

static bool hdr_ok(const uint8_t *h) {   // Abbild-Kopf: 0xE9, Chip-Kennung bei Byte 12 (16 = ESP32-H2)
  return h[0] == 0xE9 && (h[12] | h[13] << 8) == 16;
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

H2UpdInfo h2_update_get() {
  H2UpdInfo i;
  i.state = s_state;
  i.zb_new = s_zb_new;
  i.bt_new = s_bt_new;
  i.zb_avail = s_zb_avail;
  i.bt_avail = s_bt_avail;
  i.avail = s_zb_avail || s_bt_avail;
  i.checked = !s_zb_new.empty() || !s_bt_new.empty();
  i.msg = s_msg;
  ZbdInfo z = zbd_info();
  i.zb_run = z.fw;
  i.bt_run = z.btver;
  return i;
}
int h2_update_state() { return s_state; }

void h2_update_info_json(std::string &out) {
  H2UpdInfo i = h2_update_get();
  out = "{\"state\":" + std::to_string(i.state) + ",\"avail\":" + (i.avail ? "true" : "false") +
        ",\"zb_avail\":" + (i.zb_avail ? "true" : "false") + ",\"bt_avail\":" + (i.bt_avail ? "true" : "false") +
        ",\"zb_run\":" + jstr(i.zb_run) + ",\"zb_new\":" + jstr(i.zb_new) + ",\"bt_run\":" + jstr(i.bt_run) +
        ",\"bt_new\":" + jstr(i.bt_new) + ",\"msg\":" + jstr(i.msg) + ",\"busy\":" + (i.state == 1 ? "true" : "false") +
        ",\"checked\":" + (i.checked ? "true" : "false") + "}";
}

// GET mit Folgen der GitHub-302 von Hand; liefert geoeffneten Client (Status 200) oder nullptr + msg.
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

// Eine Version aus versionen.txt lesen: Zeile "<key> <version> (<commit>)".
static void parse_ver(const char *buf, const char *key, std::string &out) {
  size_t kl = strlen(key);
  for (const char *p = buf; p && *p;) {
    const char *nl = strchr(p, '\n');
    if (!strncmp(p, key, kl) && p[kl] == ' ') {
      char ver[40] = {0};
      sscanf(p + kl + 1, "%39s", ver);
      if (ver[0]) out = ver;
      return;
    }
    p = nl ? nl + 1 : nullptr;
  }
}

// Taeglicher Pruef-Task: versionen.txt holen, beide H2-Zeilen lesen, mit den laufenden Versionen vergleichen.
static void chk_task(void *) {
  std::string msg;
  int64_t len = 0;
  esp_http_client_handle_t c = http_open(H2_VER_URL, msg, len);
  if (c) {
    const int CAP = 16384;
    char *buf = (char *)heap_caps_malloc(CAP, MALLOC_CAP_SPIRAM);
    if (!buf) buf = (char *)malloc(CAP);
    if (buf) {
      int got = 0;
      while (got < CAP - 1) {
        int k = esp_http_client_read(c, buf + got, CAP - 1 - got);
        if (k <= 0) break;
        got += k;
      }
      buf[got] = 0;
      std::string zb, bt;
      parse_ver(buf, H2_ZB_KEY, zb);
      parse_ver(buf, H2_BT_KEY, bt);
      ZbdInfo z = zbd_info();
      if (!zb.empty()) {
        s_zb_new = zb;
        s_zb_avail = ver_newer(zb.c_str(), z.fw.c_str());
      }
      if (!bt.empty()) {
        s_bt_new = bt;
        s_bt_avail = ver_newer(bt.c_str(), z.btver.c_str());
      }
      free(buf);
    }
    esp_http_client_close(c);
    esp_http_client_cleanup(c);
  }
  s_chk_run = false;
  vTaskDelete(nullptr);
}

// Ein Abbild (SD oder Internet) ins PSRAM laden, Kopf pruefen. Rueckgabe = Puffer (Aufrufer gibt frei) oder nullptr.
static uint8_t *load_img(const char *sd_path, const char *url, int source, size_t &size, std::string &msg) {
  if (source == 1) {
    FILE *f = fopen(sd_path, "rb");
    if (!f) {
      msg = "Datei fehlt auf der SD-Karte";
      return nullptr;
    }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 100 * 1024 || n > 1300 * 1024) {
      fclose(f);
      msg = "unerwartete Dateigröße";
      return nullptr;
    }
    uint8_t *img = (uint8_t *)heap_caps_malloc(n, MALLOC_CAP_SPIRAM);
    if (!img) {
      fclose(f);
      msg = "zu wenig Speicher";
      return nullptr;
    }
    size_t rd = fread(img, 1, n, f);
    fclose(f);
    if ((long)rd != n || !hdr_ok(img)) {
      heap_caps_free(img);
      msg = (long)rd != n ? "ließ sich nicht lesen" : "keine Firmware für den ESP32-H2";
      return nullptr;
    }
    size = n;
    return img;
  }
  // Internet
  int64_t len = 0;
  esp_http_client_handle_t c = http_open(url, msg, len);
  if (!c) return nullptr;
  uint8_t *img = nullptr;
  bool ok = false;
  do {
    if (len < 100 * 1024 || len > 1300 * 1024) {
      msg = "unerwartete Dateigröße";
      break;
    }
    img = (uint8_t *)heap_caps_malloc(len, MALLOC_CAP_SPIRAM);
    if (!img) {
      msg = "zu wenig Speicher";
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
      msg = "keine Firmware für den ESP32-H2";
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
  size = (size_t)len;
  return img;
}

static void progress(int pct, const char *stage) {
  s_msg = std::string(stage) + " " + std::to_string(pct) + " %";
  // Fortschritt auch seriell (Abschnittswechsel und alle 10 %), damit man beim Mitlesen sieht, dass es laeuft
  static std::string last_stage;
  static int last_step = -1;
  if (last_stage != stage || pct / 10 != last_step) {
    last_stage = stage;
    last_step = pct / 10;
    log_printf("H2-Update: %s\n", s_msg.c_str());
  }
}

// Update-Task (Knopf): nur die wirklich veralteten Programme laden und ueber Kreuz schreiben.
static void upd_task(void *) {
  uint8_t *bt = nullptr, *zb = nullptr;
  size_t bt_size = 0, zb_size = 0;
  std::string msg;
  bool force = s_force;   // beim Test-Weg beide erzwingen (ohne Versionscheck); sofort zuruecksetzen
  s_force = false;
  bool want_bt = force || s_bt_avail, want_zb = force || s_zb_avail;
  // Erst BT, dann Zigbee (Reihenfolge wie beim Schreiben)
  if (want_bt) {
    s_msg = "BT-Programm wird geladen …";
    log_printf("H2-Update: BT-Programm wird geladen\n");
    bt = load_img(H2_BT_SD, H2_BT_URL, s_source, bt_size, msg);
    if (!bt) {
      s_msg = "BT-Programm: " + msg;
      s_state = 3;
      s_upd_run = false;
      app_toast("H2-Update fehlgeschlagen: %s", s_msg.c_str());
      vTaskDelete(nullptr);
      return;
    }
  }
  if (want_zb) {
    s_msg = "Zigbee-Programm wird geladen …";
    log_printf("H2-Update: Zigbee-Programm wird geladen\n");
    zb = load_img(H2_ZB_SD, H2_ZB_URL, s_source, zb_size, msg);
    if (!zb) {
      if (bt) heap_caps_free(bt);
      s_msg = "Zigbee-Programm: " + msg;
      s_state = 3;
      s_upd_run = false;
      app_toast("H2-Update fehlgeschlagen: %s", s_msg.c_str());
      vTaskDelete(nullptr);
      return;
    }
  }
  s_msg = "0 %";
  std::string err = zbd_fw_update(bt, bt_size, zb, zb_size, progress);
  if (bt) heap_caps_free(bt);
  if (zb) heap_caps_free(zb);
  if (err.empty()) {
    s_msg.clear();
    s_state = 2;
    s_zb_avail = s_zb_avail && !want_zb;   // erledigte Bereiche nicht mehr als "verfuegbar" melden
    s_bt_avail = s_bt_avail && !want_bt;
    app_toast("Funkmodul aktualisiert.");
    log_printf("H2-Update: fertig\n");
  } else {
    s_msg = err;
    s_state = 3;
    log_printf("H2-Update: FEHLER – %s\n", err.c_str());
    app_toast("H2-Update fehlgeschlagen: %s", err.c_str());
  }
  s_upd_run = false;
  vTaskDelete(nullptr);
}

// ---------------------------------------------------------------- Einmal-Start (H2 lief als BT-Modul)
static int8_t s_once = -1;   // -1 ungelesen, 0 normal, 1 Internet, 2 SD

int h2_update_once() {
  if (s_once < 0) {
    s_once = 0;
    Preferences p;
    if (p.begin("h2once", false)) {
      s_once = (int8_t)p.getUChar("m", 0);
      if (s_once) p.remove("m");   // sofort loeschen: stuerzt dieser Start ab, kommt der naechste normal hoch
      p.end();
    }
    if (s_once < 0 || s_once > 2) s_once = 0;
    if (s_once) log_printf("H2-Update: Einmal-Start – BT-Modul bleibt aus, das Funkmodul wird aktualisiert\n");
  }
  return s_once;
}

static void restart_task(void *) {
  vTaskDelay(pdMS_TO_TICKS(2500));   // Toast/Web-Antwort noch rausgehen lassen
  esp_restart();
}

bool h2_update_request_once(int source, std::string &err) {
  if (s_state == 1 || s_upd_run) {
    err = "Das Update läuft schon";
    return false;
  }
  if (source == 1) {
    if (!fs_exists(H2_ZB_SD) || !fs_exists(H2_BT_SD)) {
      err = "Beide Dateien müssen auf der SD liegen: zigbee-modul-h2.bin + h2-bt-programm.bin";
      return false;
    }
  } else if (!(net_connected() || modem_online())) {
    err = "Kein Internet – das Update kommt aus dem Netz";
    return false;
  }
  Preferences p;
  if (!p.begin("h2once", false) || !p.putUChar("m", source == 1 ? 2 : 1)) {
    p.end();
    err = "Merker ließ sich nicht speichern";
    return false;
  }
  p.end();
  log_printf("H2-Update: Panel startet neu, um das Funkmodul (laeuft als BT-Modul) zu aktualisieren\n");
  if (xTaskCreate(restart_task, "h2rst", 2048, nullptr, 1, nullptr) != pdPASS) esp_restart();
  return true;
}

// Ablauf im Einmal-Start: Modul abwarten (Zigbee direkt schickt "SOCZ" -> H2 startet als Zigbee), pruefen, nur
// veraltete Programme schreiben, dann Neustart in den Normalbetrieb. Nach 15 min gibt es auf und startet trotzdem neu.
static void once_tick() {
  static uint8_t phase = 0;   // 0 warten, 1 Pruefung laeuft, 2 Update laeuft, 3 Neustart steht an
  static uint8_t tries = 0;
  static uint32_t t_next = 0, t_end = 0;
  uint32_t now = millis();
  auto finish = [&](const char *why) {
    if (phase == 3) return;
    phase = 3;
    t_end = now;
    log_printf("H2-Update: %s – Panel startet in 10 s neu\n", why);
    app_toast("%s – das Panel startet gleich neu.", why);
  };
  if (phase < 3 && now > 15UL * 60 * 1000) finish("Funkmodul-Update: Zeit abgelaufen");
  if (phase == 0) {
    if (now < 15000 || (t_next && (int32_t)(now - t_next) < 0)) return;
    if (!zbd_present() || zbd_info().fw.empty()) return;   // H2 meldet sich als Zigbee-Modul (nach SOCZ ~1 min)
    std::string err;
    if (s_once == 2) {   // SD: beide Dateien ohne Versionsvergleich
      if (h2_update_force_sd(err)) phase = 2;
      else finish(err.c_str());
      return;
    }
    if (!(net_connected() || modem_online())) return;
    s_chk_run = true;
    s_last_chk = now;
    if (xTaskCreatePinnedToCore(chk_task, "h2chk", 8192, nullptr, 1, nullptr, 0) != pdPASS) {
      s_chk_run = false;
      return;
    }
    phase = 1;
    app_toast("Funkmodul-Update: Suche nach neuer Firmware …");
  } else if (phase == 1) {
    if (s_chk_run) return;
    if (s_zb_avail || s_bt_avail) {
      std::string err;
      if (h2_update_start(0, err)) phase = 2;
      else finish(err.c_str());
    } else if (!s_zb_new.empty() || !s_bt_new.empty()) {
      finish("Das Funkmodul ist aktuell");
    } else if (++tries >= 3) {
      finish("Funkmodul-Update: Versionsliste nicht erreichbar");
    } else {
      phase = 0;   // Pruefung gescheitert (Netz?) -> in 20 s nochmal
      t_next = now + 20000;
    }
  } else if (phase == 2) {
    if (s_upd_run) return;
    finish(s_state == 2 ? "Funkmodul aktualisiert" : "Funkmodul-Update fehlgeschlagen");
  } else if (now - t_end > 10000) {
    esp_restart();   // Normalbetrieb: BT-Modul startet, kick_h2 schaltet das H2 zurueck auf Bluetooth
  }
}

void h2_update_tick() {
  if (s_once > 0) {
    once_tick();
    return;
  }
  if (s_chk_run || s_upd_run) return;
  if (!(net_connected() || modem_online())) return;
  uint32_t now = millis();
  if (now < 100000) return;   // 60 s nach der Panel-Pruefung (40 s): nicht zwei HTTPS-Abrufe gleichzeitig
  if (!zbd_present()) return;   // ohne erreichbares Modul nichts zu vergleichen
  if (s_last_chk && (uint32_t)(now - s_last_chk) < 24UL * 3600 * 1000) return;   // einmal am Tag
  s_last_chk = now;
  s_chk_run = true;
  if (xTaskCreatePinnedToCore(chk_task, "h2chk", 8192, nullptr, 1, nullptr, 0) != pdPASS) s_chk_run = false;
}

void h2_update_check_now() {
  if (s_chk_run || s_upd_run) return;
  s_last_chk = 0;
  h2_update_tick();
}

bool h2_update_start(int source, std::string &err) {
  if (s_state == 1 || s_upd_run) {
    err = "Das Update läuft schon";
    return false;
  }
  if (!zbd_present()) {
    err = "Kein Zigbee-Funkmodul erreichbar";
    return false;
  }
  if (!s_zb_avail && !s_bt_avail) {
    err = "Kein Update verfügbar (zuerst prüfen)";
    return false;
  }
  if (source == 1) {
    if (s_bt_avail && !fs_exists(H2_BT_SD)) {
      err = "h2-bt-programm.bin fehlt auf der SD-Karte";
      return false;
    }
    if (s_zb_avail && !fs_exists(H2_ZB_SD)) {
      err = "zigbee-modul-h2.bin fehlt auf der SD-Karte";
      return false;
    }
  } else if (!(net_connected() || modem_online())) {
    err = "Kein Internet – das Update kommt aus dem Netz";
    return false;
  }
  s_source = source;
  s_msg.clear();
  s_state = 1;
  s_upd_run = true;
  // eigener Task: Download (~1 MB ins PSRAM) + Kabel-Update (~2 min) blockieren weder Oberflaeche noch Webserver
  if (xTaskCreatePinnedToCore(upd_task, "h2upd", 16384, nullptr, 3, nullptr, 0) != pdPASS) {
    s_state = 3;
    s_upd_run = false;
    err = "Kein Speicher für den Update-Task";
    return false;
  }
  return true;
}

// TEST: beide Abbilder von der SD-Karte ERZWUNGEN ueber die Leitung senden – unabhaengig von der Online-Erkennung
// (fuer den Entwicklungstest des Ueber-Kreuz-Flashs, solange online noch keine neuere Version steht). Nur seriell.
bool h2_update_force_sd(std::string &err) {
  if (s_state == 1 || s_upd_run) {
    err = "Das Update läuft schon";
    return false;
  }
  if (!zbd_present()) {
    err = "Kein Zigbee-Funkmodul erreichbar";
    return false;
  }
  if (!fs_exists(H2_ZB_SD) || !fs_exists(H2_BT_SD)) {
    err = "Beide Dateien müssen auf der SD liegen: zigbee-modul-h2.bin + h2-bt-programm.bin";
    return false;
  }
  s_source = 1;
  s_force = true;
  s_msg.clear();
  s_state = 1;
  s_upd_run = true;
  if (xTaskCreatePinnedToCore(upd_task, "h2upd", 16384, nullptr, 3, nullptr, 0) != pdPASS) {
    s_state = 3;
    s_upd_run = false;
    s_force = false;
    err = "Kein Speicher für den Update-Task";
    return false;
  }
  return true;
}
#endif
