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
  if (c.uart < 1 || c.uart >= SOC_UART_HP_NUM) c.uart = 1;
  s_cfg = c;
}

std::string check(const CiCfg &c) {
  const int n = SOC_UART_HP_NUM;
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
  if (c.dev != CI_DOMETIC_RC) c.ctl = false;
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    load();
    const CiCfg &o = s_cfg;
    if (o.dev == c.dev && o.uart == c.uart && o.rx == c.rx && o.tx == c.tx && o.en == c.en && o.ctl == c.ctl) return;
    s_cfg = c;
  }
  save(c);
  apply();
}

std::string cibus_status() {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  return s_status;
}

bool cibus_uses(int uart, int rx, int tx) {
  CiCfg c = cibus_cfg();
  if (c.dev == CI_OFF) return false;
  auto hit = [&](int p) { return p >= 0 && (p == rx || p == tx); };
  if (uart >= 0 && uart == c.uart) return true;
  return hit(c.rx) || hit(c.tx) || hit(c.en);
}
#endif
