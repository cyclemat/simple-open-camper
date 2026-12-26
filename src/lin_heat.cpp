// Heizung am LIN-Bus – Einstellungen, Pruefung auf belegte Schnittstellen und Start (siehe lin_heat.h)
#include "app_config.h"
#include "panel_pins.h"
#include "lin_heat.h"

#if WITH_LIN
#include <Arduino.h>
#include <Preferences.h>
#include <mutex>
#include "driver/gpio.h"
#include "soc/soc_caps.h"
#include "alde.h"
#include "truma_cpplus.h"
#include "truma_combi.h"
#include "autoterm.h"
#include "wbus.h"
#include "cibus.h"
#include "i18n/i18n.h"
#include "btmod.h"
#if PANEL_SATELLITE
// Satellit: eigene Pruefung (RS485 zum Panel, GPIO-Karte) – src/sat/sat_heat.cpp
std::string sat_lin_busy(int uart, int rx, int tx);
#else
#include "hobby.h"
#include "rs485.h"
#include "votronic.h"
#include "zb_direct.h"
#include "gps.h"
#include "meshtastic.h"
#include "modem.h"
#endif

// Vorbelegung je Board (app_config.h); sonst die Werte aus [truma] in platformio.ini
#ifndef LIN_DEF_UART
#define LIN_DEF_UART TRUMA_LIN_UART
#endif
#ifndef LIN_DEF_RX
#define LIN_DEF_RX TRUMA_LIN_RX
#endif
#ifndef LIN_DEF_TX
#define LIN_DEF_TX TRUMA_LIN_TX
#endif
#ifndef LIN_DEF_EN
#define LIN_DEF_EN TRUMA_LIN_EN
#endif

namespace {
std::recursive_mutex s_mtx;
LinCfg s_cfg;
bool s_loaded = false;
std::string s_status;

bool dev_built(uint8_t d) {
  return (d == LIN_CPPLUS && WITH_TRUMA_CPPLUS) || (d == LIN_ALDE && WITH_ALDE) || (d == LIN_COMBI && WITH_TRUMA_COMBI) ||
         (d == LIN_AUTOTERM && WITH_AUTOTERM) || (d == LIN_WBUS && WITH_WBUS);
  // LIN_THETFORD (bis 0.2.65) laeuft seit 0.2.66 am eigenen CI-BUS-Anschluss (cibus.cpp uebernimmt die Pins)
}

void load() {
  if (s_loaded) return;
  s_loaded = true;
  LinCfg c;
  c.uart = LIN_DEF_UART < SOC_UART_HP_NUM ? LIN_DEF_UART : SOC_UART_HP_NUM - 1;   // C3/C6: nur UART 0 und 1
  c.rx = LIN_DEF_RX;
  c.tx = LIN_DEF_TX;
  c.en = LIN_DEF_EN;
  c.model = ALDE_MODEL;
  c.baud = ALDE_BAUD;
  c.cks = ALDE_CHECKSUM;
  c.red_uart = ALDE_RED_UART;
  c.red_rx = ALDE_RED_RX;
  Preferences p;
  if (p.begin("lin", true)) {
    c.dev = p.getUChar("dev", LIN_OFF);
    c.uart = p.getChar("un", c.uart);
    c.rx = p.getChar("rx", c.rx);
    c.tx = p.getChar("tx", c.tx);
    c.en = p.getChar("en", c.en);
    c.model = p.getUShort("am", c.model);
    c.baud = p.getULong("ab", c.baud);
    c.cks = p.getUChar("ak", c.cks);
    c.red_uart = p.getChar("ru", c.red_uart);
    c.red_rx = p.getChar("rr", c.red_rx);
    c.combi = p.getUChar("cv", c.combi);
    c.ptx = p.getChar("pt", c.ptx);
    c.wmin = p.getUChar("wm", c.wmin);
    c.cpv = p.getUChar("cp", c.cpv);
    p.end();
  }
  if (!dev_built(c.dev)) c.dev = LIN_OFF;
  s_cfg = c;
}

void save(const LinCfg &c) {
  Preferences p;
  if (!p.begin("lin", false)) return;
  p.putUChar("dev", c.dev);
  p.putChar("un", c.uart);
  p.putChar("rx", c.rx);
  p.putChar("tx", c.tx);
  p.putChar("en", c.en);
  p.putUShort("am", c.model);
  p.putULong("ab", c.baud);
  p.putUChar("ak", c.cks);
  p.putChar("ru", c.red_uart);
  p.putChar("rr", c.red_rx);
  p.putUChar("cv", c.combi);
  p.putChar("pt", c.ptx);
  p.putUChar("wm", c.wmin);
  p.putUChar("cp", c.cpv);
  p.end();
}

bool pin_hit(int a, int b) { return a >= 0 && a == b; }

// belegt diese Schnittstelle bzw. diese Pins schon ein anderes Modul? Leer = frei
std::string busy(int uart, int rx, int tx) {
#if PANEL_SATELLITE
  return sat_lin_busy(uart, rx, tx);
#else
  {
    std::string e = panel_pins_io_conflict({rx, tx});   // Schalter/Sensoren am Kabel, Pins des Boards
    if (!e.empty()) return e;
  }
  if ((hobby_cfg().uart_on && hobby_cfg().uart == uart) || (votronic_cfg().uart_on && votronic_cfg().uart == uart))
    return tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)");
  if (btmod_hci_uart() >= 0 && btmod_hci_uart() == uart) return tr("Diese Schnittstelle nutzt schon das BT-Modul");
  if (gps_uses(uart, rx, tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon der GPS-Empfänger");
  if (mesh_uses(uart, rx, tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon Meshtastic");
  if (modem_uses(uart, rx, tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon das Mobilfunk-Modem");
#if WITH_RS485
  for (int b = 0; b < RS485_BUSES; b++) {
    if (!rs485_bus_running(b)) continue;
    Rs485Cfg r = rs485_cfg(b);
    if (r.uart == uart || pin_hit(r.rx, rx) || pin_hit(r.rx, tx) || pin_hit(r.tx, rx) || pin_hit(r.tx, tx) ||
        pin_hit(r.de, rx) || pin_hit(r.de, tx))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon RS485");
  }
#endif
#if WITH_ZB_DIRECT
  if (zbd_enabled() && (uart == (int)ZBD_UART || rx == ZBD_RX || rx == ZBD_TX || tx == ZBD_RX || tx == ZBD_TX))
    return tr("Diese Schnittstelle oder diese Pins nutzt schon das Zigbee-Modul");
#endif
  return "";
#endif   // PANEL_SATELLITE
}

std::string check(const LinCfg &in) {
  const int n = SOC_UART_HP_NUM;
  LinCfg c = in;
  if (c.dev == LIN_AUTOTERM) c.en = -1;   // Autoterm: kein Transceiver, keine Freigabe
  if (c.uart < 1 || c.uart >= n || c.rx < 0 || c.tx < 0) return tr("Schnittstelle, RX- und TX-Pin einstellen");
  if (!GPIO_IS_VALID_GPIO(c.rx) || !GPIO_IS_VALID_OUTPUT_GPIO(c.tx) || c.rx == c.tx ||
      (c.en >= 0 && (!GPIO_IS_VALID_OUTPUT_GPIO(c.en) || c.en == c.rx || c.en == c.tx)))
    return tr("Diese Pins gibt es nicht oder sie sind doppelt");
  std::string e = busy(c.uart, c.rx, c.tx);
  if (e.empty() && c.en >= 0) e = busy(c.uart, c.en, c.en);
  if (!e.empty()) return e;
  if (cibus_uses(c.uart, c.rx, c.tx) || (c.en >= 0 && cibus_uses(-1, c.en, c.en)) ||
      (((c.dev == LIN_ALDE && c.model != 3020) || (c.dev == LIN_AUTOTERM && c.ptx >= 0)) && c.red_rx >= 0 &&
       cibus_uses(c.red_uart, c.red_rx, c.ptx)))
    return tr("Diese Schnittstelle oder diese Pins nutzt schon der CI-BUS (Kühlschrank)");
  if (c.dev == LIN_ALDE && c.model != 3020 && c.red_rx >= 0) {
    if (c.red_uart < 1 || c.red_uart >= n || c.red_uart == c.uart || !GPIO_IS_VALID_GPIO(c.red_rx) ||
        c.red_rx == c.rx || c.red_rx == c.tx || c.red_rx == c.en)
      return tr("Roter Bus: eigene Schnittstelle und einen freien RX-Pin wählen");
    e = busy(c.red_uart, c.red_rx, -1);
    if (!e.empty()) return e;
  }
  // Autoterm mit durchgeschleiftem Bedienteil: zweite Schnittstelle, eigene Pins
  if (c.dev == LIN_AUTOTERM && c.red_rx >= 0 && c.ptx >= 0) {
    if (c.red_uart < 1 || c.red_uart >= n || c.red_uart == c.uart || !GPIO_IS_VALID_GPIO(c.red_rx) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(c.ptx) || c.red_rx == c.ptx || c.red_rx == c.rx || c.red_rx == c.tx ||
        c.ptx == c.rx || c.ptx == c.tx)
      return tr("Bedienteil: eigene Schnittstelle und zwei freie Pins wählen");
    e = busy(c.red_uart, c.red_rx, c.ptx);
    if (!e.empty()) return e;
  }
  return "";
}

void set_status(const std::string &s) {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  s_status = s;
}

void apply() {
  cpplus_stop();
  alde_stop();
  combi_stop();
  autoterm_stop();
  wbus_stop();
  LinCfg c = lin_cfg();
  if (c.dev == LIN_OFF) {
    set_status("");
    return;
  }
  std::string e = check(c);
  if (e.empty()) {
    bool ok = c.dev == LIN_CPPLUS     ? cpplus_start(c.uart, c.rx, c.tx, c.en)
              : c.dev == LIN_COMBI    ? combi_start(c.uart, c.rx, c.tx, c.en, c.combi)
              : c.dev == LIN_AUTOTERM ? autoterm_start(c)
              : c.dev == LIN_WBUS     ? wbus_start(c)
                                      : alde_start(c);
    if (!ok) e = tr("Die Schnittstelle ließ sich nicht einrichten");
  }
  if (!e.empty()) log_w("LIN-Heizung: %s", e.c_str());
  set_status(e);
}
}  // namespace

void lin_begin() {
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    load();
  }
  autoterm_register();   // Kachel-Quellen anmelden (liefern nur Daten, wenn das Geraet gewaehlt ist)
  wbus_register();
  apply();
}

LinCfg lin_cfg() {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  load();
  return s_cfg;
}

void lin_set_cfg(const LinCfg &in) {
  LinCfg c = in;
  if (!dev_built(c.dev)) c.dev = LIN_OFF;
  if (c.model != 3020 && c.model != 3030 && c.model != 3031) c.model = 3030;
  if (c.baud != 9600 && c.baud != 19200) c.baud = 19200;
  if (c.cks > 2) c.cks = 0;
  if (c.combi > 3) c.combi = 0;   // Bit 0 Diesel, Bit 1 Elektro (E)
  if (c.wmin < 10) c.wmin = 10;
  if (c.cpv > 4) c.cpv = 0;
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    load();
    const LinCfg &o = s_cfg;
    if (o.dev == c.dev && o.uart == c.uart && o.rx == c.rx && o.tx == c.tx && o.en == c.en && o.model == c.model &&
        o.baud == c.baud && o.cks == c.cks && o.red_uart == c.red_uart && o.red_rx == c.red_rx && o.combi == c.combi && o.ptx == c.ptx &&
        o.wmin == c.wmin && o.cpv == c.cpv)
      return;
    s_cfg = c;
  }
  save(c);
  apply();
}

uint8_t lin_dev() {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  load();
  return s_cfg.dev;
}

std::string lin_status() {
  std::lock_guard<std::recursive_mutex> l(s_mtx);
  return s_status;
}

bool lin_uses(int uart, int rx, int tx) {
  LinCfg c = lin_cfg();
  if (c.dev == LIN_OFF) return false;
  auto hit = [&](int p) { return p >= 0 && (p == rx || p == tx); };
  if (uart >= 0 && uart == c.uart) return true;
  if (hit(c.rx) || hit(c.tx) || (c.dev != LIN_AUTOTERM && hit(c.en))) return true;
  if (c.dev == LIN_ALDE && c.model != 3020 && c.red_rx >= 0 && ((uart >= 0 && uart == c.red_uart) || hit(c.red_rx)))
    return true;
  if (c.dev == LIN_AUTOTERM && c.red_rx >= 0 && c.ptx >= 0 &&
      ((uart >= 0 && uart == c.red_uart) || hit(c.red_rx) || hit(c.ptx)))
    return true;
  return false;
}

std::string lin_port_busy(int uart, int rx, int tx) { return busy(uart, rx, tx); }

void lin_default_pins(int &rx, int &tx) {
  rx = LIN_DEF_RX;
  tx = LIN_DEF_TX;
}
#endif
