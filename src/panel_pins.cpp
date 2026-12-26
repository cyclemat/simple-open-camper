// GPIOs am Panel – siehe panel_pins.h
#include "panel_pins.h"
#if !PANEL_SATELLITE
#include <Arduino.h>
#include <functional>
#include <vector>
#include "board_p4.h"
#include "can.h"
#include "canfd.h"
#include "cc1101.h"
#include "gps.h"
#include "hobby.h"
#include "lin_heat.h"
#include "cibus.h"
#include "meshtastic.h"
#include "modem.h"
#include "pswitch.h"
#include "rs485.h"
#include "votronic.h"
#include "zb_direct.h"
#include "sat/sat_sens.h"

namespace {
// ---------------------------------------------------------------- Waveshare ESP32-P4-WIFI6 (Pico-Format, ohne Display)
// Quelle: Waveshare-Schaltplan ESP32-P4-WIFI6-datasheet.pdf (Stiftleiste U10 "Pico"). I2C 7/8 (Codec, Kamera-/
// Display-Stecker) bleibt der Bus des Boards fuer Sensoren; fest belegt sind 0/1 (32-kHz-Quarz), 6 und 14-19/54 (C6),
// 9-13/53 (Ton), 35 (BOOT), 37/38 (Konsole), 39-45 (SD). Startverhalten: ESP32-P4-Datenblatt (siehe Wiki).
// Startverhalten laut ESP32-P4-Datenblatt (Tabelle 2-1) und TRM (Tabelle 11.14-1, Spalte "Reset"): fast alle Pins
// hochohmig ohne Pull; GPIO 2 schwacher Pull-up (JTAG, eFuse ab Werk), GPIO 25 USB-Pull-up (D+), 34/36 Startpins.
const PanelPin WS_WIFI6[] = {
    {2, true, false, PPB_PULL, "Leiste links – beim Start schwacher Pull-up (High), JTAG MTCK"},
    {3, true, false, PPB_FLOAT, "Leiste links (JTAG MTDI, ab Werk ungenutzt)"},
    {4, true, false, PPB_FLOAT, "Leiste links (JTAG MTMS, ab Werk ungenutzt)"},
    {5, true, false, PPB_FLOAT, "Leiste links (JTAG MTDO, ab Werk ungenutzt)"},
    {20, true, true, PPB_FLOAT, "Leiste rechts"},
    {21, true, true, PPB_FLOAT, "Leiste rechts"},
    {22, true, true, PPB_FLOAT, "Leiste rechts"},
    {23, true, true, PPB_FLOAT, "Leiste rechts"},
    {24, true, false, PPB_FLOAT, "Leiste links (USB D−)"},
    {25, true, false, PPB_PULL, "Leiste links – beim Start USB-Pull-up (High), USB D+"},
    {26, true, false, PPB_FLOAT, "Leiste rechts"},
    {27, true, false, PPB_FLOAT, "Leiste rechts – Vorgabe Zigbee-Modul TX"},
    {28, true, false, PPB_FLOAT, "Leiste links – Vorgabe Zigbee-Modul RX"},
    {29, true, false, PPB_FLOAT, "Leiste links"},
    {30, true, false, PPB_FLOAT, "Leiste links"},
    {31, true, false, PPB_FLOAT, "Leiste links"},
    {32, true, false, PPB_FLOAT, "Leiste rechts"},
    {33, true, false, PPB_FLOAT, "Leiste rechts"},
    {34, true, false, PPB_STRAP, "Lötpunkt unten – Startpin, nicht beim Einschalten ziehen"},
    {36, true, false, PPB_STRAP, "Lötpunkt unten – Startpin, nicht beim Einschalten ziehen"},
    {46, true, false, PPB_FLOAT, "Leiste rechts"},
    {47, true, false, PPB_FLOAT, "Leiste rechts"},
    {48, true, false, PPB_FLOAT, "Leiste rechts"},
    {49, true, true, PPB_FLOAT, "Leiste links"},
    {50, true, true, PPB_FLOAT, "Leiste links"},
    {51, true, true, PPB_FLOAT, "Leiste links"},
    {52, true, true, PPB_FLOAT, "Leiste links"},
};

std::vector<PanelPin> s_pins;   // Liste dieses Boards (einmal aufgebaut)
bool s_built = false;

#if BOARD_P4
bool p4_reserved(const P4BoardDef &b, int pin) {
  const int8_t r[] = {b.lcd_rst, b.bl_pwm, b.bl_power, b.i2c_sda, b.i2c_scl, b.touch_int, b.touch_rst, b.c6_clk, b.c6_cmd,
                      b.c6_d0, b.c6_d1, b.c6_d2, b.c6_d3, b.c6_rst, b.sd_cmd, b.sd_clk, b.sd_d0, 37, 38};
  for (int8_t x : r)
    if (x == pin) return true;
  if (b.rgb) {
    const P4RgbDef &g = *b.rgb;
    if (pin == g.pclk || pin == g.de || pin == g.hsync || pin == g.vsync) return true;
    for (int8_t x : g.data)
      if (x == pin) return true;
  }
  return false;
}
#endif

void build() {
  if (s_built) return;
  s_built = true;
#if BOARD_P4
  const P4BoardDef &b = p4_board();
  if (!strcmp(b.id, "waveshare-p4-wifi6")) {
    s_pins.assign(std::begin(WS_WIFI6), std::end(WS_WIFI6));
    return;
  }
  // andere P4-Boards: alle GPIOs ausser denen des Boards (ADC: 16-23, 49-54; Startpins 34-38)
  for (int p = 0; p <= 54; p++) {
    if (p4_reserved(b, p)) continue;
    bool adc = (p >= 16 && p <= 23) || (p >= 49 && p <= 54);
    uint8_t boot = (p >= 34 && p <= 36) ? PPB_STRAP : p == 2 || p == 25 ? PPB_PULL : PPB_FLOAT;
    const char *note = nullptr;
    if (p >= 34 && p <= 36) note = "Startpin";
    else if (p == 24 || p == 25) note = "USB (Serial/JTAG)";
    else if (p == 0 || p == 1) note = "bei manchen Boards der 32-kHz-Quarz";
    else if (p == 49 && !b.no_vbat) note = "Akkumessung (falls Spannungsteiler eingelötet)";
    s_pins.push_back({(uint8_t)p, true, adc, boot, note});
  }
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  // S3-Panels: Pins des Chips ohne Flash/PSRAM (26-37) und USB (19/20). Das Display belegt die meisten – frei ist je
  // Board nur, was im Wiki unter "Board-Infos" steht (UART-/I2C-Buchsen).
  static const uint8_t S3[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 21, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48};
  for (uint8_t p : S3) {
    bool strap = p == 0 || p == 3 || p == 45 || p == 46;
    s_pins.push_back({p, true, p >= 1 && p <= 10, (uint8_t)(strap ? PPB_STRAP : PPB_FLOAT),
                      strap ? "Startpin – nur wenn laut Board-Infos frei" : "nur wenn laut Board-Infos frei"});
  }
#endif
}

using PinFn = std::function<void(int pin, const char *area, const std::string &what)>;

// Alle belegten Pins aller Module (nur eingeschaltete)
void for_each_user(const PinFn &f) {
  auto add = [&](int pin, const char *area, const std::string &what) {
    if (pin >= 0) f(pin, area, what);
  };
#if BOARD_P4
  {
    const P4BoardDef &b = p4_board();
    for (int p = 0; p <= 54; p++)
      if (p4_reserved(b, p)) {
        const char *w = p == b.i2c_sda || p == b.i2c_scl ? "I²C-Bus des Boards (für Sensoren ohne eigene Pins)"
                        : p == 37 || p == 38                 ? "Konsole (UART0)"
                                                             : "vom Board belegt (Display, Funkchip, SD-Karte)";
        f(p, "Board", w);
      }
  }
#endif
#if WITH_ZB_DIRECT
  if (zbd_enabled()) {
    add(ZBD_TX, "Zigbee", "Zigbee-Modul TX");
    add(ZBD_RX, "Zigbee", "Zigbee-Modul RX");
  }
#endif
#if WITH_RS485
  for (int i = 0; i < RS485_BUSES; i++) {
    Rs485Cfg c = rs485_cfg(i);
    if (!c.on) continue;
    std::string n = "RS485 " + std::to_string(i + 1);
    add(c.rx, "RS485", n + " RX");
    add(c.tx, "RS485", n + " TX");
    add(c.de, "RS485", n + " DE");
  }
#endif
  if (lin_dev() != LIN_OFF) {
    LinCfg c = lin_cfg();
    add(c.rx, "LIN", "Heizung (LIN) RX");
    add(c.tx, "LIN", "Heizung (LIN) TX");
    add(c.en, "LIN", "Heizung (LIN) EN");
    add(c.red_rx, "LIN", "Heizung (LIN) roter Bus");
    add(c.ptx, "LIN", "Heizung (LIN) Bedienteil");
  }
  {
    CiCfg c = cibus_cfg();
    if (c.dev != CI_OFF) {
      add(c.rx, "CI-BUS", "CI-BUS RX");
      add(c.tx, "CI-BUS", "CI-BUS TX");
      add(c.en, "CI-BUS", "CI-BUS EN");
    }
  }
  {
    CanConfig c = can_config();
    if (c.on) {
      add(c.tx, "CAN", "CAN TX");
      add(c.rx, "CAN", "CAN RX");
    }
  }
  {
    GpsCfg c = gps_cfg();
    if (c.on) {
      add(c.rx, "GPS", "GPS RX");
      add(c.tx, "GPS", "GPS TX");
    }
  }
  {
    ModemCfg c = modem_cfg();
    if (c.on) {
      add(c.rx, "Modem", "Modem RX");
      add(c.tx, "Modem", "Modem TX");
      add(c.rts, "Modem", "Modem RTS");
      add(c.cts, "Modem", "Modem CTS");
      add(c.rst, "Modem", "Modem Reset");
    }
  }
  {
    MeshCfg c = mesh_cfg();
    if (c.on && c.via == 0) {
      add(c.rx, "Meshtastic", "Meshtastic RX");
      add(c.tx, "Meshtastic", "Meshtastic TX");
    }
  }
  {
    Cc1101Cfg c = cc1101_cfg();
    if (c.on) {
      add(c.sck, "CC1101", "CC1101 SCK");
      add(c.miso, "CC1101", "CC1101 MISO");
      add(c.mosi, "CC1101", "CC1101 MOSI");
      add(c.cs, "CC1101", "CC1101 CS");
      add(c.gdo0, "CC1101", "CC1101 GDO0");
      add(c.gdo2, "CC1101", "CC1101 GDO2");
    }
  }
#if WITH_CANFD
  {
    CanFdCfg c = canfd_cfg();
    if (c.on) {
      add(c.sck, "CAN FD", "CAN FD SCK");
      add(c.miso, "CAN FD", "CAN FD MISO");
      add(c.mosi, "CAN FD", "CAN FD MOSI");
      add(c.cs, "CAN FD", "CAN FD CS");
      add(c.irq, "CAN FD", "CAN FD INT");
    }
  }
#endif
  {
    HobbyCfg c = hobby_cfg();
    if (c.uart_on) {
      add(c.rx, "Hobby", "Hobby CI-BUS RX");
      add(c.tx, "Hobby", "Hobby CI-BUS TX");
    }
  }
  {
    VotronicCfg c = votronic_cfg();
    if (c.uart_on) add(c.rx, "Votronic", "Votronic RX");
  }
  sat_sens_for_pins([&](int pin, const String &what, bool, bool) { add(pin, "Sensoren", std::string("Sensor ") + what.c_str()); });
  pswitch_for_pins([&](int pin, const std::string &what) { add(pin, "Schalter", what); });
}
}  // namespace

const PanelPin *panel_pin_info(int pin) {
  build();
  for (auto &p : s_pins)
    if (p.pin == pin) return &p;
  return nullptr;
}

std::string panel_pin_owner(int pin, const char *self) {
  std::string r;
  for_each_user([&](int p, const char *area, const std::string &what) {
    if (r.empty() && p == pin && !(self && !strcmp(self, area))) r = what;
  });
  return r;
}

std::string panel_pin_check(int pin, const char *self, const char *what, bool out, bool adc) {
  if (pin < 0) return "";
  std::string o = panel_pin_owner(pin, self);
  if (!o.empty()) return std::string("GPIO ") + std::to_string(pin) + " (" + what + ") ist schon belegt: " + o;
  build();
  if (s_pins.empty()) return "";   // Board ohne Liste: nur die Belegung pruefen
  const PanelPin *pi = panel_pin_info(pin);
  if (!pi) return std::string("GPIO ") + std::to_string(pin) + " (" + what + ") ist an " + panel_pins_board() + " nicht frei";
  if (out && !pi->out) return std::string("GPIO ") + std::to_string(pin) + " kann nur Eingang sein – nicht für " + what;
  if (adc && !pi->adc) return std::string(what) + ": GPIO " + std::to_string(pin) + " hat keinen Analogeingang";
  return "";
}

std::string panel_pins_io_conflict(std::initializer_list<int> pins) {
  std::string r;
  for (int pin : pins) {
    if (pin < 0) continue;
    for_each_user([&](int p, const char *area, const std::string &what) {
      if (r.empty() && p == pin && (!strcmp(area, "Schalter") || !strcmp(area, "Sensoren") || !strcmp(area, "Board")))
        r = "GPIO " + std::to_string(pin) + " ist schon belegt: " + what;
    });
    if (!r.empty()) break;
  }
  return r;
}

void panel_pins_json(JsonArray a) {
  build();
  std::vector<std::string> owner(64);
  for_each_user([&](int p, const char *, const std::string &what) {
    if (p >= 0 && p < 64 && owner[p].empty()) owner[p] = what;
  });
  for (auto &p : s_pins) {
    JsonObject o = a.add<JsonObject>();
    o["pin"] = p.pin;
    o["out"] = p.out;
    o["adc"] = p.adc;
    o["boot"] = p.boot;
    if (p.note) o["note"] = p.note;
    if (p.pin < 64 && !owner[p.pin].empty()) o["used"] = owner[p.pin];
  }
}

const char *panel_pins_board() {
#if BOARD_P4
  return p4_board().name;
#else
  return "diesem Panel";
#endif
}
#endif
