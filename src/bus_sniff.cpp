// Bus-Mitschnitt fuer die Diagnose-Seite – Beschreibung in bus_sniff.h
#include "bus_sniff.h"

#if WITH_BUS_SNIFF
#include <Arduino.h>
#include <driver/gpio.h>
#include <driver/uart.h>
#include <esp_heap_caps.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include <string>
#include "app_config.h"
#include "can.h"
#include "canfd.h"
#if !(defined(PANEL_SATELLITE) && PANEL_SATELLITE)
#include "panel_pins.h"
#endif

namespace {

enum Mode : uint8_t { M_OFF = 0, M_CAN, M_LIN, M_RS485, M_NMEA, M_CANFD };
const char *const MODE_NAME[] = {"aus", "can", "lin", "rs485", "nmea", "canfd"};

const int MAXD = 84;             // Bytes je Eintrag (NMEA-Satz bis 82 Zeichen)
struct Ent {
  char key[12];
  uint8_t len;                   // gespeicherte Laenge (hoechstens MAXD)
  uint16_t full;                 // echte Laenge des Rahmens
  uint8_t d[MAXD];
  uint32_t chg_ms;               // letzte Aenderung
  uint32_t out_ms;               // letzte Ausgabe
  bool dirty;
};

Ent *s_tab = nullptr;
int s_cap = 0, s_n = 0;
portMUX_TYPE s_mux = portMUX_INITIALIZER_UNLOCKED;
volatile Mode s_mode = M_OFF;
volatile uint32_t s_drop = 0, s_frames = 0;
uint32_t s_rate = 0;             // Bitrate bzw. Baud
uint32_t s_t0 = 0;
std::string s_port;              // Schnittstelle fuer Log und Bericht, z. B. "UART3 RX 21" bzw. "CAN TX 20 RX 19"

// UART-Teil (LIN, RS485, NMEA 0183)
int s_uart = -1, s_rx = -1;
QueueHandle_t s_q = nullptr;
TaskHandle_t s_task = nullptr;
volatile bool s_stop = false;

// CAN-Teil
int s_can_sub = 0;
bool s_can_forced = false;
#if WITH_CANFD
int s_canfd_sub = 0;             // CAN FD (MCP2518FD, nur mit WITH_CANFD)
#endif

// Neuer Inhalt fuer eine Kennung (aus CAN- bzw. UART-Task)
void put(const char *key, const uint8_t *d, int len) {
  int n = len < MAXD ? len : MAXD;
  uint32_t now = millis();
  portENTER_CRITICAL(&s_mux);
  if (!s_tab) {   // gerade beendet
    portEXIT_CRITICAL(&s_mux);
    return;
  }
  s_frames = s_frames + 1;
  Ent *e = nullptr;
  for (int i = 0; i < s_n; i++)
    if (!strcmp(s_tab[i].key, key)) {
      e = &s_tab[i];
      break;
    }
  if (!e) {
    if (s_n >= s_cap) {
      portEXIT_CRITICAL(&s_mux);
      s_drop = s_drop + 1;
      return;
    }
    e = &s_tab[s_n++];
    strncpy(e->key, key, sizeof(e->key) - 1);
    e->key[sizeof(e->key) - 1] = 0;
    e->len = 255;   // erzwingt "geaendert"
    e->out_ms = 0;
  }
  if (e->len != n || e->full != len || memcmp(e->d, d, n)) {
    memcpy(e->d, d, n);
    e->len = (uint8_t)n;
    e->full = (uint16_t)len;
    e->chg_ms = now;
    e->dirty = true;
  }
  portEXIT_CRITICAL(&s_mux);
}

// ---------------------------------------------------------------- CAN
#if WITH_CAN
void can_frame(const CanFrame &f) {
  if (s_mode != M_CAN) return;
  char k[12];
  if (f.ext) snprintf(k, sizeof(k), "x%08lX", (unsigned long)(f.id & 0x1FFFFFFF));
  else snprintf(k, sizeof(k), "s%03lX", (unsigned long)(f.id & 0x7FF));
  put(k, f.data, f.rtr ? 0 : (f.len > 8 ? 8 : f.len));
}
#endif

#if WITH_CANFD
void canfd_frame(const CanFdFrame &f) {   // gleiche Kennungen wie CAN, Laenge bis 64
  if (s_mode != M_CANFD) return;
  char k[12];
  if (f.ext) snprintf(k, sizeof(k), "x%08lX", (unsigned long)(f.id & 0x1FFFFFFF));
  else snprintf(k, sizeof(k), "s%03lX", (unsigned long)(f.id & 0x7FF));
  put(k, f.data, f.rtr ? 0 : f.len);
}
#endif

// ---------------------------------------------------------------- UART
uint8_t s_fb[300];
int s_fl = 0;

void lin_flush() {   // Break (0x00) … 0x55 PID Daten
  int i = 0;
  while (i < s_fl && s_fb[i] == 0x00) i++;
  if (i >= s_fl || s_fb[i] != 0x55) {   // ohne Sync-Byte: Bruchstueck, verwerfen
    s_fl = 0;
    return;
  }
  i++;
  if (i < s_fl) {
    char k[12];
    snprintf(k, sizeof(k), "l%02X", s_fb[i]);
    put(k, s_fb + i + 1, s_fl - i - 1);
  }
  s_fl = 0;
}

void rs_flush() {
  if (s_fl <= 0) return;
  char k[12];
  if (s_fl >= 2) snprintf(k, sizeof(k), "r%02X%02X-%d", s_fb[0], s_fb[1], s_fl > 999 ? 999 : s_fl);
  else snprintf(k, sizeof(k), "r%02X-1", s_fb[0]);
  put(k, s_fb, s_fl);
  s_fl = 0;
}

void nmea_flush() {   // "$GPRMC,…*hh" -> Kennung nGPRMC
  int a = 0;
  while (a < s_fl && s_fb[a] != '$' && s_fb[a] != '!') a++;
  int e = s_fl;
  while (e > a && (s_fb[e - 1] == '\r' || s_fb[e - 1] == '\n')) e--;
  if (e - a >= 4) {
    char k[12] = "n";
    int j = 1;
    for (int i = a + 1; i < e && s_fb[i] != ',' && s_fb[i] != '*' && j < 9; i++) k[j++] = (char)s_fb[i];
    k[j] = 0;
    put(k, s_fb + a, e - a);
  }
  s_fl = 0;
}

void add(uint8_t b) {
  if (s_mode == M_NMEA) {
    if (b == '$' || b == '!') {
      if (s_fl) nmea_flush();
    }
    if (s_fl < (int)sizeof(s_fb)) s_fb[s_fl++] = b;
    if (b == '\n') nmea_flush();
    return;
  }
  if (s_mode == M_LIN && b == 0x55 && s_fl >= 3 && s_fb[s_fl - 1] == 0x00) {   // Break + Sync: neuer Rahmen
    s_fl--;
    lin_flush();
    s_fb[0] = 0x00;
    s_fl = 1;
  }
  if (s_fl < (int)sizeof(s_fb)) s_fb[s_fl++] = b;
  else s_mode == M_LIN ? lin_flush() : rs_flush();
}

void uart_task(void *) {
  uint8_t buf[128];
  uart_event_t ev;
  while (!s_stop) {
    if (xQueueReceive(s_q, &ev, pdMS_TO_TICKS(20)) != pdTRUE) {
      if (s_fl) {   // Ruhe auf der Leitung: angefangenen Rahmen abschliessen
        if (s_mode == M_LIN) lin_flush();
        else if (s_mode == M_RS485) rs_flush();
        else nmea_flush();
      }
      continue;
    }
    switch (ev.type) {
      case UART_DATA: {
        size_t left = ev.size;
        while (left) {
          int n = uart_read_bytes((uart_port_t)s_uart, buf, left < sizeof(buf) ? left : sizeof(buf), 0);
          if (n <= 0) break;
          for (int i = 0; i < n; i++) add(buf[i]);
          left -= n;
        }
        if (ev.timeout_flag && s_mode == M_RS485) rs_flush();   // Sendepause: Rahmen zu Ende
        break;
      }
      case UART_BREAK:
        if (s_mode == M_LIN && s_fl > 2) lin_flush();
        break;
      case UART_FIFO_OVF:
      case UART_BUFFER_FULL:
        uart_flush_input((uart_port_t)s_uart);
        xQueueReset(s_q);
        s_fl = 0;
        s_drop = s_drop + 1;
        break;
      default:
        break;
    }
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

// RX-Pin pruefen: am Board nutzbar oder von einem Modul (mithoeren erlaubt); Board-Pins (Konsole, Display …) nie
std::string pin_err(int rx) {
  if (rx < 0 || !GPIO_IS_VALID_GPIO(rx)) return "Ungültiger RX-Pin";
#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
  return "";   // Satellit: Pins frei waehlbar (nur RX, es wird nie gesendet)
#else
  if (panel_pin_info(rx)) return "";
  std::string o = panel_pin_owner(rx);
  if (!o.empty() && o.find("Board") == std::string::npos && o.find("Konsole") == std::string::npos) return "";
  return "GPIO " + std::to_string(rx) + " ist an diesem Board nicht frei" + (o.empty() ? "" : " (" + o + ")");
#endif
}

std::string uart_start(Mode m, int rx, uint32_t baud, bool even) {
  std::string e = pin_err(rx);
  if (!e.empty()) return e;
  int u = -1;
  for (int i = SOC_UART_HP_NUM - 1; i >= 1 && u < 0; i--)
    if (!uart_is_driver_installed((uart_port_t)i)) u = i;
  if (u < 0) return "Keine freie serielle Schnittstelle (alle UARTs belegt) – ein Modul kurz abschalten";
  uart_config_t c = {};
  c.baud_rate = (int)baud;
  c.data_bits = UART_DATA_8_BITS;
  c.parity = even ? UART_PARITY_EVEN : UART_PARITY_DISABLE;
  c.stop_bits = UART_STOP_BITS_1;
  c.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  c.source_clk = UART_SCLK_DEFAULT;
  if (uart_driver_install((uart_port_t)u, 2048, 0, 24, &s_q, 0) != ESP_OK) return "UART startet nicht";
  // nur RX anschliessen – TX bleibt unbelegt, es wird nie gesendet
  if (uart_param_config((uart_port_t)u, &c) != ESP_OK ||
      uart_set_pin((uart_port_t)u, UART_PIN_NO_CHANGE, rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    uart_driver_delete((uart_port_t)u);
    s_q = nullptr;
    return "UART-Einstellung fehlgeschlagen";
  }
  uart_set_rx_timeout((uart_port_t)u, 3);   // Pause von 3 Zeichen = Rahmenende (RS485/Modbus)
  s_uart = u;
  s_rx = rx;
  s_port = "UART" + std::to_string(u) + " RX " + std::to_string(rx) + (even ? " 8E1" : " 8N1");
#if !(defined(PANEL_SATELLITE) && PANEL_SATELLITE)
  {
    std::string o = panel_pin_owner(rx);
    if (!o.empty()) s_port += " (mithören an: " + o + ")";
  }
#endif
  s_stop = false;
  s_fl = 0;
  s_mode = m;
  if (xTaskCreate(uart_task, "bussniff", 3072, nullptr, 3, &s_task) != pdPASS) {
    s_mode = M_OFF;
    uart_driver_delete((uart_port_t)u);
    s_uart = -1;
    s_q = nullptr;
    return "Kein Speicher für den Mitschnitt-Task";
  }
  return "";
}

void free_tab() {   // unter der Sperre abhaengen: ein spaeter CAN-Rahmen findet dann nullptr
  portENTER_CRITICAL(&s_mux);
  Ent *t = s_tab;
  s_tab = nullptr;
  s_cap = s_n = 0;
  portEXIT_CRITICAL(&s_mux);
  if (t) heap_caps_free(t);
}

bool alloc_tab() {
  s_cap = 192;
  Ent *t = (Ent *)heap_caps_calloc(s_cap, sizeof(Ent), MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
  if (!t) {   // ohne PSRAM: kleiner
    s_cap = 48;
    t = (Ent *)heap_caps_calloc(s_cap, sizeof(Ent), MALLOC_CAP_8BIT);
  }
  portENTER_CRITICAL(&s_mux);
  s_tab = t;
  s_n = 0;
  if (!t) s_cap = 0;
  portEXIT_CRITICAL(&s_mux);
  return t != nullptr;
}

void stop_all(bool say) {
  Mode m = s_mode;
  s_mode = M_OFF;
#if WITH_CAN
  if (s_can_sub) can_unsubscribe(s_can_sub);
  s_can_sub = 0;
  if (s_can_forced) can_force_listen(0);
  s_can_forced = false;
#endif
#if WITH_CANFD
  if (s_canfd_sub) {
    canfd_unsubscribe(s_canfd_sub);
    canfd_force_listen(false);
  }
  s_canfd_sub = 0;
#endif
  if (s_task) {
    s_stop = true;
    for (int i = 0; i < 50 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  }
  if (s_uart >= 0) uart_driver_delete((uart_port_t)s_uart);
  s_uart = -1;
  s_q = nullptr;
  s_port.clear();
  free_tab();
  if (say && m != M_OFF) log_printf("@B X\n");
}

std::string start(Mode m, const char *a) {
  if (!alloc_tab()) return "Kein Speicher für den Mitschnitt";
  s_drop = s_frames = 0;
  s_t0 = millis();
  if (m == M_CAN) {
#if WITH_CAN
    if (!can_available()) return "Diese Firmware hat kein CAN";
    CanConfig c = can_config();
    if (!c.on || c.tx < 0 || c.rx < 0) return "CAN ist aus – unter Einstellungen → CAN einschalten und Pins eintragen";
    uint32_t br = (uint32_t)strtoul(a, nullptr, 10) * 1000;
    uint32_t forced = can_forced();
    if (br && !can_bitrate_ok(br)) return "Bitrate nicht unterstützt (50, 100, 125, 250, 500, 1000)";
    if (forced && br && br != forced) return "Fahrzeug-CAN ist an und legt die Bitrate fest – ohne Angabe starten";
    if (!forced) {   // waehrenddessen nur mithoeren (sendet und bestaetigt nichts)
      can_force_listen(br ? br : c.bitrate);
      s_can_forced = true;
    }
    s_rate = br ? br : (forced ? forced : c.bitrate);
    s_port = "CAN TX " + std::to_string(c.tx) + " RX " + std::to_string(c.rx) + (forced ? " (Fahrzeug-CAN)" : "");
    s_mode = M_CAN;
    s_can_sub = can_subscribe(0, 0, can_frame, "Bus-Mitschnitt");
    if (!s_can_sub) return "CAN-Abo fehlgeschlagen";
    return "";
#else
    return "Diese Firmware hat kein CAN";
#endif
  }
  if (m == M_CANFD) {
#if WITH_CANFD
    CanFdCfg c = canfd_cfg();
    CanFdStatus st = canfd_status();
    if (!c.on) return "CAN FD ist aus – in der Weboberfläche unter RS485 / CAN → CAN FD einschalten";
    if (!st.running) return "CAN FD läuft nicht: " + st.state;
    canfd_force_listen(true);   // waehrenddessen nur mithoeren
    s_rate = c.bitrate;
    s_port = "CAN FD " + canfd_port();
    s_mode = M_CANFD;
    s_canfd_sub = canfd_subscribe(0, 0, canfd_frame, "Bus-Mitschnitt");
    if (!s_canfd_sub) return "CAN-FD-Abo fehlgeschlagen";
    return "";
#else
    return "Diese Firmware hat kein CAN FD (nur mit Schalter WITH_CANFD beim Selbstbauen)";
#endif
  }
  char *end = nullptr;
  long rx = strtol(a, &end, 10);
  if (end == a) return "RX-Pin fehlt, z. B. \"mitschnitt lin 21\"";
  while (*end == ' ') end++;
  uint32_t baud = (uint32_t)strtoul(end, nullptr, 10);
  if (!baud) baud = m == M_LIN ? 19200 : m == M_NMEA ? 4800 : 9600;
  if (baud < 300 || baud > 1000000) return "Baudrate ungültig";
  bool even = strstr(end, "8e1") != nullptr;
  s_rate = baud;
  return uart_start(m, (int)rx, baud, even);
}

}   // namespace

void bus_sniff_cmd(const char *args) {
  while (*args == ' ') args++;
  if (!*args) {
    if (s_mode == M_OFF) log_printf("Mitschnitt aus. mitschnitt can [kbit] | canfd | lin <rx> [baud] | rs485 <rx> [baud] [8e1] | nmea <rx> [baud] | stop\n");
    else log_printf("Mitschnitt %s %lu über %s: %d Kennungen, %lu Rahmen, %lu ausgelassen\n", MODE_NAME[s_mode], (unsigned long)s_rate,
                    s_port.c_str(), s_n, (unsigned long)s_frames, (unsigned long)s_drop);
    return;
  }
  if (!strncmp(args, "stop", 4) || !strncmp(args, "aus", 3)) {
    stop_all(true);
    return;
  }
  Mode m = !strncmp(args, "canfd", 5) ? M_CANFD : !strncmp(args, "can", 3) ? M_CAN : !strncmp(args, "lin", 3) ? M_LIN : !strncmp(args, "rs485", 5) ? M_RS485
           : !strncmp(args, "nmea", 4) ? M_NMEA : M_OFF;
  if (m == M_OFF) {
    log_printf("@B E Unbekannte Art – can, canfd, lin, rs485, nmea oder stop\n");
    return;
  }
  stop_all(false);
  const char *a = args + strlen(MODE_NAME[m]);
  while (*a == ' ') a++;
  std::string e = start(m, a);
  if (!e.empty()) {
    stop_all(false);
    log_printf("@B E %s\n", e.c_str());
    return;
  }
  log_printf("@B S %s %lu %s\n", MODE_NAME[m], (unsigned long)s_rate, s_port.c_str());
}

void bus_sniff_poll() {
  if (s_mode == M_OFF || !s_tab) return;   // s_tab wird nur hier im Haupt-Task freigegeben
  static uint32_t s_tok_ms = 0;
  static int32_t s_tok = 0;   // Bytes, die gerade auf die Leitung duerfen (~8 KB/s, unter 115200 Baud)
  uint32_t now = millis();
  s_tok += (int32_t)(now - s_tok_ms) * 8;
  s_tok_ms = now;
  if (s_tok > 4000) s_tok = 4000;
  static uint32_t s_drop_out = 0;
  if (s_drop != s_drop_out && s_tok > 0) {
    s_drop_out = s_drop;
    log_printf("@B D %lu\n", (unsigned long)s_drop_out);
  }
  char line[2 * MAXD + 48];
  for (int i = 0, lines = 0; i < s_n && lines < 24 && s_tok > 0; i++) {
    Ent c;
    bool go = false;
    portENTER_CRITICAL(&s_mux);
    Ent &e = s_tab[i];
    if (e.dirty && now - e.out_ms >= 50) {   // je Kennung hoechstens 20 Zeilen/s – der letzte Stand kommt immer an
      e.dirty = false;
      e.out_ms = now;
      c = e;
      go = true;
    }
    portEXIT_CRITICAL(&s_mux);
    if (!go) continue;
    int p = snprintf(line, sizeof(line), "@B F %lu %s %u ", (unsigned long)(c.chg_ms - s_t0), c.key, (unsigned)c.full);
    for (int k = 0; k < c.len && p < (int)sizeof(line) - 3; k++) p += snprintf(line + p, sizeof(line) - p, "%02X", c.d[k]);
    line[p++] = '\n';
    line[p] = 0;
    log_printf("%s", line);
    s_tok -= p;
    lines++;
  }
}

#endif
