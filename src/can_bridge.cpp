// CAN-Bruecke mit zwei Anschluessen (Diagnose) – Beschreibung in can_bridge.h
#include "can_bridge.h"

#if WITH_CAN_BRIDGE
#include <Arduino.h>
#include <driver/twai.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <soc/soc_caps.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include "panel_pins.h"

#if SOC_TWAI_CONTROLLER_NUM < 3
#error "CAN-Bruecke braucht drei CAN-Bausteine im Chip (ESP32-P4) – mit -DWITH_CAN_BRIDGE=0 ausbauen"
#endif

namespace {

const int CAP = 160;            // verschiedene Kennungen (je Seite gezaehlt)
const char SIDE[3] = {'A', 'B', 'P'};   // P = vom Panel selbst gesendet (virtueller Bus)

struct Ent {
  uint32_t id;
  uint8_t side, ext, len, chg;  // chg: Inhalt hat sich seit der ersten Nachricht geaendert
  uint8_t d[8];
  uint32_t n, first, last;
};

twai_handle_t s_h[2] = {nullptr, nullptr};
TaskHandle_t s_task = nullptr;
volatile bool s_run = false, s_stop = false;
volatile uint8_t s_log = 0;     // 0 aus, 1 nur neue/geaenderte Inhalte, 2 alle
Ent *s_tab = nullptr;
volatile int s_n = 0;
portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t s_rx[2] = {0, 0}, s_fwd[2] = {0, 0}, s_fail[2] = {0, 0}, s_own = 0, s_full = 0, s_skip = 0;
uint32_t s_err[2] = {0, 0}, s_off[2] = {0, 0};
int s_pin[4] = {-1, -1, -1, -1};   // TX A, RX A, TX B, RX B
uint32_t s_br = 0, s_t0 = 0;
uint32_t s_line_ms = 0;
int s_lines = 0;
bool s_warned[2] = {false, false};   // Hinweis "sendet nicht" je Seite nur einmal ausgeben

bool timing_for(uint32_t br, twai_timing_config_t &t) {
  switch (br) {
    case 50000: t = TWAI_TIMING_CONFIG_50KBITS(); return true;
    case 100000: t = TWAI_TIMING_CONFIG_100KBITS(); return true;
    case 125000: t = TWAI_TIMING_CONFIG_125KBITS(); return true;
    case 250000: t = TWAI_TIMING_CONFIG_250KBITS(); return true;
    case 500000: t = TWAI_TIMING_CONFIG_500KBITS(); return true;
    case 1000000: t = TWAI_TIMING_CONFIG_1MBITS(); return true;
  }
  return false;
}

void hex(char *o, const uint8_t *d, int len) {
  for (int i = 0; i < len; i++) o += sprintf(o, "%s%02X", i ? " " : "", d[i]);
  *o = 0;
}

// merkt die Nachricht; true = Kennung neu oder Inhalt geaendert
bool note(int side, uint32_t id, bool ext, const uint8_t *d, int len, uint32_t now) {
  bool news = false;
  portENTER_CRITICAL(&s_mux);
  Ent *e = nullptr;
  int n = s_n;
  for (int i = 0; i < n; i++)
    if (s_tab[i].id == id && s_tab[i].side == side && s_tab[i].ext == (ext ? 1 : 0)) {
      e = &s_tab[i];
      break;
    }
  if (!e && n < CAP) {
    e = &s_tab[n];
    memset(e, 0, sizeof(*e));
    e->id = id;
    e->side = side;
    e->ext = ext;
    e->first = now;
    e->len = 0xFF;
    s_n = n + 1;
  }
  if (e) {
    if (e->len != len || memcmp(e->d, d, len)) {
      news = true;
      if (e->n) e->chg = 1;
      e->len = len;
      memcpy(e->d, d, len);
    }
    e->n++;
    e->last = now;
  } else {
    s_full++;
  }
  portEXIT_CRITICAL(&s_mux);
  return news;
}

// Zeile ins Log, hoechstens 40 je Sekunde (die Ausgabe darf das Durchreichen nicht aufhalten)
void line(int side, uint32_t id, bool ext, const uint8_t *d, int len, bool news) {
  uint8_t lg = s_log;
  if (!lg || (lg == 1 && !news)) return;
  uint32_t now = millis();
  if (now - s_line_ms >= 1000) {
    s_line_ms = now;
    s_lines = 0;
  }
  if (++s_lines > 40) {
    s_skip++;
    return;
  }
  char h[28];
  hex(h, d, len);
  const char *way = side == 0 ? "A>B" : side == 1 ? "B>A" : "P>AB";
  log_printf(ext ? "CANB %lu.%03lu %s %08lX [%d] %s\n" : "CANB %lu.%03lu %s %03lX [%d] %s\n", (unsigned long)((now - s_t0) / 1000),
             (unsigned long)((now - s_t0) % 1000), way, (unsigned long)id, len, h);
}

// Erkennt eine Seite, auf die kaum gesendet werden kann (Transceiver treibt den Bus nicht):
// es sollte viel zu ihr weitergereicht werden (Gegenseite empfaengt), aber die Sendeversuche scheitern
// und die Seite meldet Dauer-Busfehler bzw. geht wiederholt in Bus-aus.
bool tx_broken(int s) {
  return s_rx[1 - s] > 20 && s_fail[s] > s_fwd[1 - s] && (s_off[s] > 0 || s_err[s] > 1000);
}

void warn_side(int s) {
  int txpin = s_pin[s * 2];
  if (s_rx[s] > 0)
    log_printf("  ACHTUNG: Seite %c empfängt, kann aber kaum SENDEN (%lu Fehlversuche, Busfehler %lu, Bus aus %lu×). "
               "Der Transceiver treibt den Bus nicht – meist CTX/CRX vertauscht oder die TX-Leitung lose: "
               "CTX muss an den TX-Pin (GPIO %d), CRX an den RX-Pin; dazu gemeinsame GND und 3V3 prüfen.\n",
               SIDE[s], (unsigned long)s_fail[s], (unsigned long)s_err[s], (unsigned long)s_off[s], txpin);
  else
    log_printf("  ACHTUNG: Seite %c empfängt nichts und sendet nicht (%lu Fehlversuche). "
               "Dort kommt nichts an – CANH/CANL, GND, 3V3 und den TX-Pin (GPIO %d) prüfen.\n",
               SIDE[s], (unsigned long)s_fail[s], txpin);
}

// vom Panel selbst (Module am virtuellen Bus): an beide Seiten
bool own_send(const CanFrame &f) {
  if (!s_run || f.len > 8) return false;
  twai_message_t m = {};
  m.identifier = f.id;
  m.extd = f.ext;
  m.rtr = f.rtr;
  m.data_length_code = f.len;
  memcpy(m.data, f.data, f.len);
  bool ok = false;
  for (int i = 0; i < 2; i++) {
    if (twai_transmit_v2(s_h[i], &m, pdMS_TO_TICKS(10)) == ESP_OK) ok = true;
    else s_fail[i]++;
  }
  s_own++;
  bool news = note(2, f.id, f.ext, f.data, f.len, millis());
  line(2, f.id, f.ext, f.data, f.len, news);
  return ok;
}

void task(void *) {
  uint32_t t_stat = 0;
  while (!s_stop) {
    bool any = false;
    for (int s = 0; s < 2; s++) {
      twai_message_t m;
      int burst = 0;
      while (burst++ < 16 && twai_receive_v2(s_h[s], &m, 0) == ESP_OK) {
        any = true;
        s_rx[s]++;
        twai_message_t o = {};
        o.identifier = m.identifier;
        o.extd = m.extd;
        o.rtr = m.rtr;
        o.data_length_code = m.data_length_code;
        int len = m.data_length_code > 8 ? 8 : m.data_length_code;
        memcpy(o.data, m.data, len);
        if (twai_transmit_v2(s_h[1 - s], &o, 0) == ESP_OK) s_fwd[s]++;   // sofort weiter zur anderen Seite
        else s_fail[1 - s]++;
        uint32_t now = millis();
        bool news = note(s, m.identifier, m.extd, m.data, m.rtr ? 0 : len, now);
        line(s, m.identifier, m.extd, m.data, m.rtr ? 0 : len, news);
        CanFrame f;   // virtueller Bus: Module am CAN sehen beide Seiten
        f.id = m.identifier;
        f.ext = m.extd;
        f.rtr = m.rtr;
        f.len = len;
        memcpy(f.data, m.data, len);
        f.ms = now;
        can_virtual_rx(f);
      }
    }
    if (millis() - t_stat > 500) {
      t_stat = millis();
      for (int s = 0; s < 2; s++) {
        twai_status_info_t st;
        if (twai_get_status_info_v2(s_h[s], &st) != ESP_OK) continue;
        s_err[s] = st.bus_error_count;
        if (st.state == TWAI_STATE_BUS_OFF) {   // zu viele Fehler: wieder anlaufen lassen
          s_off[s]++;
          twai_initiate_recovery_v2(s_h[s]);
        } else if (st.state == TWAI_STATE_STOPPED) {
          twai_start_v2(s_h[s]);
        }
      }
      for (int s = 0; s < 2; s++)
        if (!s_warned[s] && tx_broken(s)) {
          s_warned[s] = true;
          warn_side(s);
        }
    }
    if (!any) vTaskDelay(1);
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

void drivers_off() {
  for (int s = 0; s < 2; s++)
    if (s_h[s]) {
      twai_stop_v2(s_h[s]);
      twai_driver_uninstall_v2(s_h[s]);
      s_h[s] = nullptr;
    }
}

void stop() {
  if (!s_run) {
    log_printf("CAN-Brücke: läuft nicht\n");
    return;
  }
  can_virtual_end();   // Module wieder an den normalen CAN-Anschluss
  s_run = false;
  s_stop = true;
  for (int i = 0; i < 50 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(20));
  drivers_off();
  log_printf("CAN-Brücke: aus – ACHTUNG: Seite A und B sind jetzt getrennt. Liste bleibt bis zum nächsten Start (\"canbruecke\").\n");
}

void start(int ta, int ra, int tb, int rb, uint32_t br) {
  if (s_run) {
    log_printf("CAN-Brücke läuft schon – erst \"canbruecke stop\"\n");
    return;
  }
  twai_timing_config_t t;
  if (!timing_for(br, t)) {
    log_printf("CAN-Brücke: Bitrate %lu nicht unterstützt (50, 100, 125, 250, 500, 1000 kbit/s)\n", (unsigned long)(br / 1000));
    return;
  }
  int pins[4] = {ta, ra, tb, rb};
  const char *what[4] = {"CAN-Brücke TX A", "CAN-Brücke RX A", "CAN-Brücke TX B", "CAN-Brücke RX B"};
  for (int i = 0; i < 4; i++) {
    for (int j = 0; j < i; j++)
      if (pins[i] == pins[j]) {
        log_printf("CAN-Brücke: Pin %d doppelt angegeben\n", pins[i]);
        return;
      }
    std::string e = panel_pin_check(pins[i], "CAN-Brücke", what[i], (i & 1) == 0, false);
    if (!e.empty()) {
      log_printf("CAN-Brücke: %s\n", e.c_str());
      return;
    }
  }
  if (!s_tab) {
    s_tab = (Ent *)heap_caps_malloc(sizeof(Ent) * CAP, MALLOC_CAP_SPIRAM);
    if (!s_tab) s_tab = (Ent *)malloc(sizeof(Ent) * CAP);
    if (!s_tab) {
      log_printf("CAN-Brücke: kein Speicher\n");
      return;
    }
  }
  s_n = 0;
  for (int s = 0; s < 2; s++) {
    s_rx[s] = s_fwd[s] = s_fail[s] = s_err[s] = s_off[s] = 0;
    s_warned[s] = false;
  }
  s_own = s_full = s_skip = 0;
  // normalen CAN-Anschluss anhalten, Module an die Bruecke haengen (vor dem Start, damit nichts doppelt ankommt)
  can_virtual_begin(own_send, "läuft über die CAN-Brücke");
  twai_filter_config_t flt = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  for (int s = 0; s < 2; s++) {
    // Bausteine 1 und 2 (0 gehoert dem normalen CAN-Anschluss). Normalbetrieb: jede Seite muss die Nachrichten ihres
    // einzigen Gegenuebers bestaetigen, sonst wiederholt der sie endlos.
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT_V2(s + 1, (gpio_num_t)pins[s * 2], (gpio_num_t)pins[s * 2 + 1], TWAI_MODE_NORMAL);
    g.rx_queue_len = 48;
    g.tx_queue_len = 24;
    bool ok = twai_driver_install_v2(&g, &t, &flt, &s_h[s]) == ESP_OK;
    if (!ok) s_h[s] = nullptr;
    if (ok && twai_start_v2(s_h[s]) != ESP_OK) {
      twai_driver_uninstall_v2(s_h[s]);   // gestartet war er nicht
      s_h[s] = nullptr;
      ok = false;
    }
    if (!ok) {
      log_printf("CAN-Brücke: Treiber Seite %c startet nicht (Pins prüfen)\n", SIDE[s]);
      drivers_off();
      can_virtual_end();
      return;
    }
  }
  memcpy(s_pin, pins, sizeof(s_pin));
  s_br = br;
  s_t0 = millis();
  s_stop = false;
  s_run = true;
  if (xTaskCreate(task, "canbr", 4096, nullptr, 6, &s_task) != pdPASS) {
    s_run = false;
    drivers_off();
    can_virtual_end();
    log_printf("CAN-Brücke: kein Speicher für den Task\n");
    return;
  }
  log_printf("CAN-Brücke (Beta): läuft – Seite A TX %d RX %d, Seite B TX %d RX %d, %lu kbit/s\n", ta, ra, tb, rb, (unsigned long)(br / 1000));
  log_printf("  Reicht alles in beide Richtungen durch. Liste: \"canbruecke\", laufend: \"canbruecke log neu|alle|aus\", Ende: \"canbruecke stop\"\n");
  log_printf("  Module am CAN-Bus (z. B. Swift/Sterling) hängen jetzt an der Brücke; der normale CAN-Anschluss ruht.\n");
}

void status() {
  if (!s_tab) {
    log_printf("CAN-Brücke (Beta): aus. Start: canbruecke start <TX A> <RX A> <TX B> <RX B> [kbit, sonst 125]\n");
    log_printf("  Zwei Transceiver nötig (je Seite einer, je Seite 120 Ohm Abschluss). Seite A z. B. Bedienpult, Seite B Netzteil.\n");
    return;
  }
  if (s_run)
    log_printf("CAN-Brücke (Beta): läuft seit %lu s – A TX %d RX %d, B TX %d RX %d, %lu kbit/s\n", (unsigned long)((millis() - s_t0) / 1000),
               s_pin[0], s_pin[1], s_pin[2], s_pin[3], (unsigned long)(s_br / 1000));
  else
    log_printf("CAN-Brücke (Beta): aus – Liste vom letzten Lauf\n");
  for (int s = 0; s < 2; s++)
    log_printf("  Seite %c: empfangen %lu, weitergereicht %lu, zu dieser Seite nicht sendbar %lu, Busfehler %lu, Bus aus %lu×\n", SIDE[s],
               (unsigned long)s_rx[s], (unsigned long)s_fwd[s], (unsigned long)s_fail[s], (unsigned long)s_err[s], (unsigned long)s_off[s]);
  for (int s = 0; s < 2; s++)
    if (tx_broken(s)) warn_side(s);
  if (s_own) log_printf("  vom Panel selbst gesendet (an beide Seiten): %lu\n", (unsigned long)s_own);
  if (s_full) log_printf("  Liste voll: %lu Nachrichten mit weiteren Kennungen nicht gemerkt\n", (unsigned long)s_full);
  if (s_skip) log_printf("  laufende Ausgabe: %lu Zeilen ausgelassen (mehr als 40 je Sekunde)\n", (unsigned long)s_skip);
  int n = s_n;
  Ent *c = (Ent *)malloc(sizeof(Ent) * (n ? n : 1));
  if (!c) return;
  portENTER_CRITICAL(&s_mux);
  memcpy(c, s_tab, sizeof(Ent) * n);
  portEXIT_CRITICAL(&s_mux);
  qsort(c, n, sizeof(Ent), [](const void *a, const void *b) {
    const Ent *x = (const Ent *)a, *y = (const Ent *)b;
    if (x->id != y->id) return x->id < y->id ? -1 : 1;
    return (int)x->side - (int)y->side;
  });
  log_printf("  Kennung  von  Anzahl  Abstand  Inhalt zuletzt (* = hat sich geändert)\n");
  for (int i = 0; i < n; i++) {
    const Ent &e = c[i];
    char h[28];
    hex(h, e.d, e.len > 8 ? 0 : e.len);
    char per[16] = "-";
    if (e.n > 1) snprintf(per, sizeof(per), "%lu ms", (unsigned long)((e.last - e.first) / (e.n - 1)));
    char id[12];
    snprintf(id, sizeof(id), e.ext ? "%08lX" : "%03lX", (unsigned long)e.id);
    log_printf("  %-8s %c  %7lu  %-8s %s%s\n", id, SIDE[e.side], (unsigned long)e.n, per, h, e.chg ? " *" : "");
  }
  if (!n) log_printf("  (noch keine Nachricht)\n");
  free(c);
}

}   // namespace

void can_bridge_cmd(const char *a) {
  while (*a == ' ') a++;
  if (!strncmp(a, "start", 5)) {
    int p[4] = {-1, -1, -1, -1};
    unsigned kbit = 125;
    int got = sscanf(a + 5, "%d %d %d %d %u", &p[0], &p[1], &p[2], &p[3], &kbit);
    if (got < 4) {
      log_printf("Aufruf: canbruecke start <TX A> <RX A> <TX B> <RX B> [kbit, sonst 125]\n");
      return;
    }
    start(p[0], p[1], p[2], p[3], (uint32_t)kbit * 1000);
  } else if (!strcmp(a, "stop")) {
    stop();
  } else if (!strncmp(a, "log", 3)) {
    const char *m = a + 3;
    while (*m == ' ') m++;
    s_log = !strcmp(m, "alle") ? 2 : !strcmp(m, "aus") ? 0 : 1;
    log_printf("CAN-Brücke: laufende Ausgabe %s (Zeilen \"CANB Zeit Richtung Kennung [Länge] Inhalt\")\n",
               s_log == 2 ? "alle Nachrichten" : s_log ? "nur neue/geänderte Inhalte" : "aus");
  } else {
    status();
  }
}
#endif
