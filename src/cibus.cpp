// CI-BUS – Einstellungen, Pruefung auf belegte Schnittstellen und Start (siehe cibus.h)
#include "app_config.h"
#include "cibus.h"

#if WITH_CIBUS
#if !WITH_LIN
#error "WITH_CIBUS braucht die LIN-Heizung (lin_heat.cpp prueft die Schnittstellen)"
#endif
#include <Arduino.h>
#include <Preferences.h>
#include <mutex>
#include "driver/gpio.h"
#include "driver/uart.h"
#include "esp_timer.h"
#include "soc/soc_caps.h"
#include "lin_heat.h"
#include "thetford.h"
#include "dometic_cibus.h"
#include "i18n/i18n.h"

namespace {
std::recursive_mutex s_mtx;
CiCfg s_cfg;
bool s_loaded = false;
std::string s_status;

bool dev_ok(uint8_t d) { return d <= CI_DEV_MAX; }

void save(const CiCfg &c) {
  Preferences p;
  if (!p.begin("cibus", false)) return;
  p.putUChar("dev", c.dev);
  p.putChar("un", c.uart);
  p.putChar("rx", c.rx);
  p.putChar("tx", c.tx);
  p.putChar("en", c.en);
  p.putBool("ctl", c.ctl);
  p.putUChar("ext", c.ext);
  p.end();
}

void load() {
  if (s_loaded) return;
  s_loaded = true;
  CiCfg c;
  bool have = false;
  {
    Preferences p;
    if (p.begin("cibus", true)) {
      have = p.isKey("dev");
      c.dev = p.getUChar("dev", CI_OFF);
      c.uart = p.getChar("un", c.uart);
      c.rx = p.getChar("rx", c.rx);
      c.tx = p.getChar("tx", c.tx);
      c.en = p.getChar("en", c.en);
      c.ctl = p.getBool("ctl", false);
      c.ext = p.getUChar("ext", 0);
      p.end();
    }
  }
  // bis 0.2.65 lief Thetford im Platz der LIN-Heizung: Pins uebernehmen, LIN-Platz wird frei
  if (!have) {
    Preferences p;
    if (p.begin("lin", false)) {
      if (p.getUChar("dev", 0) == LIN_THETFORD) {
        c.dev = CI_THETFORD;
        c.uart = p.getChar("un", c.uart);
        c.rx = p.getChar("rx", -1);
        c.tx = p.getChar("tx", -1);
        c.en = p.getChar("en", -1);
        p.putUChar("dev", LIN_OFF);
        have = true;
        log_i("CI-BUS: Thetford aus der LIN-Einstellung übernommen (UART%d, RX %d, TX %d)", c.uart, c.rx, c.tx);
      }
      p.end();
    }
    if (have) save(c);
  }
  if (!dev_ok(c.dev)) c.dev = CI_OFF;
  if ((c.ext & CI_X_AC_DOM) && (c.ext & CI_X_AC_TRUMA)) c.ext &= ~CI_X_AC_TRUMA;
  if (c.uart < 1 || c.uart >= SOC_UART_HP_NUM) c.uart = 1;
  s_cfg = c;
}

std::string check(const CiCfg &c) {
  const int n = SOC_UART_HP_NUM;
  if (c.dev == CI_THETFORD && c.ext) return tr("Thetford läuft nur allein am CI-BUS – weitere Geräte ausschalten");
  if (c.uart < 1 || c.uart >= n || c.rx < 0 || c.tx < 0) return tr("Schnittstelle, RX- und TX-Pin einstellen");
  if (!GPIO_IS_VALID_GPIO(c.rx) || !GPIO_IS_VALID_OUTPUT_GPIO(c.tx) || c.rx == c.tx ||
      (c.en >= 0 && (!GPIO_IS_VALID_OUTPUT_GPIO(c.en) || c.en == c.rx || c.en == c.tx)))
    return tr("Diese Pins gibt es nicht oder sie sind doppelt");
  // die LIN-Heizung laeuft auf einer eigenen Schnittstelle mit eigenen Pins
  if (lin_uses(c.uart, c.rx, c.tx) || (c.en >= 0 && lin_uses(-1, c.en, c.en)))
    return tr("Diese Schnittstelle oder diese Pins nutzt schon die Heizung am Kabel – der CI-BUS braucht eine eigene");
  std::string e = lin_port_busy(c.uart, c.rx, c.tx);
  if (e.empty() && c.en >= 0) e = lin_port_busy(c.uart, c.en, c.en);
  return e;
}

void set_status(const std::string &s) {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  s_status = s;
}

void apply() {
  thetford_stop();
  dometic_ci_stop();
  CiCfg c = cibus_cfg();
  if (c.dev == CI_OFF) {
    set_status("");
    return;
  }
  std::string e = check(c);
  if (e.empty()) {
    bool ok;
    if (c.dev == CI_THETFORD) {
      LinCfg lc;
      lc.dev = LIN_THETFORD;
      lc.uart = c.uart;
      lc.rx = c.rx;
      lc.tx = c.tx;
      lc.en = c.en;
      ok = thetford_start(lc);
    } else {
      ok = dometic_ci_start(c);
    }
    if (!ok) e = tr("Die Schnittstelle ließ sich nicht einrichten");
  }
  if (!e.empty()) log_w("CI-BUS: %s", e.c_str());
  set_status(e);
}

// ---------------------------------------------------------------- Geraet am Bus erkennen (LIN-Diagnose)
// Master-Anfrage 0x3C an alle (NAD 0x7F): Read By Identifier (SID 0xB2), Kennung 0 = Produktdaten, Hersteller und
// Funktion als Platzhalter (0x7FFF / 0xFFFF). Antwort im Rahmen 0x3D: NAD, PCI, 0xF2, Hersteller-ID (LE),
// Funktions-ID (LE), Variante. Diagnose-Rahmen haben immer die klassische Pruefsumme. Nur lesen; gesendet wird nur,
// wenn 1 s lang kein anderer Master auf dem Bus war.
struct Sup {
  uint16_t id;
  const char *name;
};
// Hersteller-IDs laut einer Liste des Nutzers (2026-12-26), nicht an Geraeten geprueft
const Sup SUPPLIERS[] = {{0x1234, "Dometic"}, {0x1987, "Votronic"}, {0x41DE, "Alde"},
                         {0x4617, "Truma"},   {0x55BE, "Büttner"},  {0x7468, "Thetford"}};
// Geraete nach Hersteller, NAD, Funktions-ID, Variante – ebenfalls laut Liste des Nutzers, ungeprueft (NAD 0xFF = egal)
struct KnownDev {
  uint16_t sup;
  uint8_t nad;
  uint16_t fn;
  uint8_t var_lo, var_hi;
  const char *name;
};
const KnownDev KNOWN_DEVS[] = {{0x1234, 0x0B, 0x0000, 0x00, 0x00, "Absorber-Kühlschrank (RM/RML)"},
                               {0x1234, 0x02, 0x0C01, 0x00, 0x00, "Kompressor-Kühlschrank (RC10/RCL10.4)"},
                               {0x1234, 0x20, 0x0010, 0x00, 0x00, "Dachlüfter"},
                               {0x1234, 0x18, 0x0004, 0x06, 0x06, "FreshJet"},
                               {0x1234, 0x18, 0x0004, 0x07, 0x07, "FreshJet Inverter"},
                               {0x1234, 0x01, 0x0000, 0x01, 0x06, "Solarladeregler"},
                               {0x4617, 0x02, 0x0C00, 0x00, 0x01, "Aventa Comfort"},
                               {0x4617, 0x02, 0x0C04, 0x00, 0x01, "Aventa Eco"},
                               {0x4617, 0x02, 0x0C06, 0x00, 0x01, "Aventa Compact"},
                               {0x4617, 0x02, 0x0C07, 0x00, 0x01, "Aventa Compact Plus"},
                               {0x4617, 0x02, 0x0C01, 0x00, 0x00, "Saphir Compact"},
                               {0x4617, 0x02, 0x0C05, 0x00, 0x00, "Saphir Compact RC"},
                               {0x41DE, 0xFF, 0x0001, 0x00, 0xFF, "Compact 3020"},
                               {0x41DE, 0xFF, 0x0002, 0x00, 0xFF, "3030"},
                               {0x41DE, 0xFF, 0x0003, 0x00, 0xFF, "3030 Plus"}};
std::string s_scan;
volatile bool s_scanning = false;

uint8_t pid_of(uint8_t id) {
  id &= 0x3F;
  uint8_t p0 = ((id >> 0) ^ (id >> 1) ^ (id >> 2) ^ (id >> 4)) & 1;
  uint8_t p1 = ~((id >> 1) ^ (id >> 3) ^ (id >> 4) ^ (id >> 5)) & 1;
  return id | (p0 << 6) | (p1 << 7);
}
uint8_t sum_classic(const uint8_t *d, size_t n) {
  unsigned s = 0;
  for (size_t i = 0; i < n; i++) {
    s += d[i];
    if (s >= 256) s -= 255;
  }
  return (uint8_t)~s;
}
void brk(uart_port_t u) {
  uart_wait_tx_done(u, pdMS_TO_TICKS(20));
  uart_set_baudrate(u, 9600);
  const uint8_t z = 0;
  uart_write_bytes(u, (const char *)&z, 1);
  uart_wait_tx_done(u, pdMS_TO_TICKS(20));
  uart_set_baudrate(u, 19200);
  delayMicroseconds(200);
  uart_flush_input(u);
}

std::string scan_run(const CiCfg &c) {
  const uart_port_t u = (uart_port_t)c.uart;
  if (c.en >= 0) {
    gpio_reset_pin((gpio_num_t)c.en);
    gpio_set_direction((gpio_num_t)c.en, GPIO_MODE_OUTPUT);
    gpio_set_level((gpio_num_t)c.en, 1);
  }
  uart_config_t cfg = {};
  cfg.baud_rate = 19200;
  cfg.data_bits = UART_DATA_8_BITS;
  cfg.parity = UART_PARITY_DISABLE;
  cfg.stop_bits = UART_STOP_BITS_1;
  cfg.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
  cfg.source_clk = UART_SCLK_DEFAULT;
  if (uart_driver_install(u, 256, 0, 0, nullptr, 0) != ESP_OK) return tr("Die Schnittstelle ließ sich nicht einrichten");
  std::string res;
  if (uart_param_config(u, &cfg) != ESP_OK || uart_set_pin(u, c.tx, c.rx, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE) != ESP_OK) {
    res = tr("Die Schnittstelle ließ sich nicht einrichten");
  } else {
    gpio_pullup_en((gpio_num_t)c.rx);
    uart_set_rx_timeout(u, 1);
    uint8_t b[48];
    int n = uart_read_bytes(u, b, sizeof(b), pdMS_TO_TICKS(1000));   // 1 s horchen: fuehrt schon jemand den Bus?
    if (n > 3) {
      res = tr("Am Bus fragt schon ein anderes Bedienteil – erkennen geht nur ohne (abstecken oder Mitschnitt nutzen)");
    } else {
      for (int attempt = 0; attempt < 3 && res.empty(); attempt++) {
        uint8_t f[11] = {0x55, pid_of(0x3C), 0x7F, 0x06, 0xB2, 0x00, 0xFF, 0x7F, 0xFF, 0xFF, 0};
        f[10] = sum_classic(f + 2, 8);
        brk(u);
        uart_write_bytes(u, (const char *)f, sizeof(f));
        uart_wait_tx_done(u, pdMS_TO_TICKS(30));
        vTaskDelay(pdMS_TO_TICKS(30));
        const uint8_t h[2] = {0x55, pid_of(0x3D)};
        brk(u);
        uart_write_bytes(u, (const char *)h, 2);
        uart_wait_tx_done(u, pdMS_TO_TICKS(20));
        n = 0;
        int64_t until = esp_timer_get_time() + 40000;
        bool got = false;
        while (!got && n < (int)sizeof(b) && esp_timer_get_time() < until) {
          int r = uart_read_bytes(u, b + n, sizeof(b) - n, pdMS_TO_TICKS(5));
          if (r > 0) n += r;
          for (int i = 0; !got && i + 11 <= n; i++) {
            if (b[i] != 0x55 || b[i + 1] != h[1] || b[i + 10] != sum_classic(b + i + 2, 8)) continue;
            const uint8_t *d = b + i + 2;
            got = true;
            char t[160];
            if (d[2] == 0xF2) {
              const uint16_t sup = d[3] | (d[4] << 8), fn = d[5] | (d[6] << 8);
              const char *name = nullptr;
              for (const Sup &s : SUPPLIERS)
                if (s.id == sup) name = s.name;
              snprintf(t, sizeof(t), "NAD 0x%02X · %s %s (0x%04X) · %s 0x%04X · %s %u", d[0], tr("Hersteller"),
                       name ? name : tr("unbekannt"), sup, tr("Funktion"), fn, tr("Variante"), d[7]);
              res = t;
              for (const KnownDev &x : KNOWN_DEVS)
                if (x.sup == sup && (x.nad == 0xFF || x.nad == d[0]) && x.fn == fn && d[7] >= x.var_lo && d[7] <= x.var_hi)
                  res += std::string(" → ") + tr(x.name);
              continue;
            } else {
              snprintf(t, sizeof(t), "NAD 0x%02X · %s: %02X %02X %02X %02X %02X %02X %02X %02X", d[0],
                       tr("Antwort ohne Produktdaten"), d[0], d[1], d[2], d[3], d[4], d[5], d[6], d[7]);
            }
            res = t;
          }
        }
        if (!got) vTaskDelay(pdMS_TO_TICKS(100));
      }
      if (res.empty()) res = tr("Keine Antwort auf die LIN-Diagnose (nicht jedes Gerät beantwortet sie)");
    }
  }
  uart_driver_delete(u);
  for (int p : {(int)c.rx, (int)c.tx, (int)c.en})
    if (p >= 0) gpio_reset_pin((gpio_num_t)p);
  return res;
}

void scan_task(void *) {
  CiCfg c = cibus_cfg();
  thetford_stop();
  dometic_ci_stop();
  std::string e = check(c);
  std::string r = e.empty() ? scan_run(c) : e;
  log_i("CI-BUS erkennen: %s", r.c_str());
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    s_scan = r;
  }
  apply();   // eingestelltes Geraet wieder starten
  s_scanning = false;
  vTaskDelete(nullptr);
}
}  // namespace

void cibus_begin() {
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    load();
  }
  thetford_register();   // Kachel-Quellen anmelden (liefern nur Daten, wenn das Geraet gewaehlt ist)
  dometic_ci_register();
  apply();
}

CiCfg cibus_cfg() {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  load();
  return s_cfg;
}

void cibus_set_cfg(const CiCfg &in) {
  CiCfg c = in;
  if (!dev_ok(c.dev)) c.dev = CI_OFF;
  c.ext &= 0x1F;
  if ((c.ext & CI_X_AC_DOM) && (c.ext & CI_X_AC_TRUMA)) c.ext &= ~CI_X_AC_TRUMA;
  // Schalten gibt es fuer die Dometic-Kuehlschraenke und die Truma-Klimaanlage (eine Freigabe fuer beide)
  const bool fridge = c.dev == CI_DOMETIC_RC || c.dev == CI_DOMETIC_RM;
  const bool ac = (fridge || c.dev == CI_NO_FRIDGE) && (c.ext & CI_X_AC_TRUMA);
  if (!fridge && !ac) c.ctl = false;
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    load();
    const CiCfg &o = s_cfg;
    if (o.dev == c.dev && o.uart == c.uart && o.rx == c.rx && o.tx == c.tx && o.en == c.en && o.ctl == c.ctl && o.ext == c.ext) return;
    s_cfg = c;
  }
  save(c);
  apply();
}

std::string cibus_status() {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  return s_status;
}

std::string cibus_scan_start() {
  if (s_scanning) return "";
  CiCfg c = cibus_cfg();
  if (c.rx < 0 || c.tx < 0) return tr("Schnittstelle, RX- und TX-Pin einstellen");
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    s_scan = tr("Suche läuft …");
  }
  s_scanning = true;
  if (xTaskCreate(scan_task, "ci_scan", 3584, nullptr, 5, nullptr) != pdPASS) {
    s_scanning = false;
    return tr("Zu wenig Speicher");
  }
  return "";
}

bool cibus_scanning() { return s_scanning; }

std::string cibus_scan_result() {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  return s_scan;
}

bool cibus_uses(int uart, int rx, int tx) {
  CiCfg c = cibus_cfg();
  if (c.dev == CI_OFF) return false;
  auto hit = [&](int p) { return p >= 0 && (p == rx || p == tx); };
  if (uart >= 0 && uart == c.uart) return true;
  return hit(c.rx) || hit(c.tx) || hit(c.en);
}
#endif
