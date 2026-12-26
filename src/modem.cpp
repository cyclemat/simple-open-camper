// Mobilfunk-Modem (LTE) als Internetzugang – siehe modem.h und docs/protokolle/modem_ppp.md
#include "modem.h"
#include "panel_pins.h"
#if WITH_MODEM
#include <Arduino.h>
#include <Network.h>
#include <PPP.h>
#include <Preferences.h>
#include <WiFi.h>
#include <mutex>
#include <freertos/FreeRTOS.h>
#include <freertos/idf_additions.h>
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#include "esp_netif.h"
#include "esp_sntp.h"
#include "soc/soc_caps.h"
#include "settings.h"
#include "gps.h"
#include "lin_heat.h"
#include "cibus.h"
#include "meshtastic.h"
#include "nbus.h"
#include "masscombi.h"
#include "btmod.h"
#include "votronic.h"
#include "hobby.h"
#include "zb_direct.h"
#include "i18n/i18n.h"

namespace {

const uint32_t BAUDS[] = {115200, 230400, 460800, 921600, 57600};
const uint32_t ATTACH_MS = 180000;   // so lange auf das Mobilfunknetz warten
const uint32_t LOST_MS = 120000;     // so lange ohne Verbindung, dann neu aufbauen
const uint32_t QUERY_MS = 60000;     // Signalstaerke/Netz abfragen

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
};

ModemCfg s_cfg;
TaskHandle_t s_task = nullptr;   // einmal angelegt (PSRAM-Stapel), wartet, solange das Modem aus ist
volatile bool s_want = false;    // Sitzung gewuenscht
volatile bool s_busy = false;    // Sitzung laeuft
volatile uint32_t s_gen = 0;     // jede neue Einstellung = neue Sitzung (die alte endet von selbst)
uint32_t s_cur_gen = 0;
bool alive() { return s_want && s_cur_gen == s_gen; }
bool s_attached = false, s_cmux = false, s_default = false;
int s_rssi = -999;
std::string s_op, s_name, s_status;
uint32_t s_up_ms = 0;
IPAddress s_ppp_dns, s_sta_dns;
bool s_evt = false;

void set_status(const std::string &t) {
  Lock l;
  s_status = t;
  log_i("Modem: %s", t.c_str());
}
ppp_modem_model_t model_of(uint8_t m) {
  switch (m) {
    case 1:
      return PPP_MODEM_BG96;
    case 2:
      return PPP_MODEM_SIM7070;
    case 3:
      return PPP_MODEM_GENERIC;
    default:
      return PPP_MODEM_SIM7600;   // SIMCom A76xx spricht denselben Befehlssatz
  }
}
// Wartet ms Millisekunden, bricht ab, sobald die Sitzung beendet werden soll. true = weiter
bool wait_ms(uint32_t ms) {
  for (uint32_t t = millis(); millis() - t < ms;) {
    if (!alive()) return false;
    vTaskDelay(pdMS_TO_TICKS(100));
  }
  return alive();
}
int csq_dbm(int csq) { return csq >= 0 && csq <= 31 ? -113 + 2 * csq : -999; }

void query() {   // nur im Befehls- bzw. CMUX-Modus
  int q = PPP.RSSI();
  std::string op = PPP.operatorName().c_str();
  Lock l;
  s_rssi = csq_dbm(q);
  if (!op.empty()) s_op = op;
}

void power_key(const ModemCfg &c) {   // PWRKEY kurz druecken (A7670: 50–500 ms)
  pinMode(c.pwr, OUTPUT);
  digitalWrite(c.pwr, c.pwr_hi ? LOW : HIGH);
  delay(100);
  digitalWrite(c.pwr, c.pwr_hi ? HIGH : LOW);
  delay(300);
  digitalWrite(c.pwr, c.pwr_hi ? LOW : HIGH);
}

void on_net_event(arduino_event_id_t ev, arduino_event_info_t) {
  if (ev == ARDUINO_EVENT_PPP_GOT_IP) {
    s_ppp_dns = PPP.dnsIP(0);
    if (!esp_sntp_enabled()) configTzTime(g_settings.tz.c_str(), "pool.ntp.org", "time.google.com");   // ohne WLAN
  } else if (ev == ARDUINO_EVENT_WIFI_STA_GOT_IP) {
    s_sta_dns = WiFi.STA.dnsIP(0);
  }
}

void session(const ModemCfg &c) {
  uint32_t backoff = 30000;
  while (alive()) {
    {
      Lock l;
      s_attached = false;
      s_rssi = -999;
      s_up_ms = 0;
    }
    set_status(tr("Verbinde mit dem Modem …"));
    auto start = [&]() {   // PPP.end() vergisst die Pins – vor jedem begin() neu setzen
      PPP.setApn(c.apn.c_str());
      PPP.setPin(c.pin.empty() ? nullptr : c.pin.c_str());
      bool fc = c.rts >= 0 && c.cts >= 0;
      PPP.setPins(c.tx, c.rx, fc ? c.rts : -1, fc ? c.cts : -1, fc ? ESP_MODEM_FLOW_CONTROL_HW : ESP_MODEM_FLOW_CONTROL_NONE);
      if (c.rst >= 0) PPP.setResetPin(c.rst, true, 200, 100);
      return PPP.begin(model_of(c.model), c.uart, c.baud);
    };
    bool ok = start();
    // Antwortet es nicht, ist es vermutlich aus: Einschalt-Pin druecken (nicht vorher – bei laufendem Modem schaltet
    // derselbe Druck es AUS)
    if (!ok && c.pwr >= 0 && alive()) {
      PPP.end();
      set_status(tr("Schalte das Modem ein …"));
      power_key(c);
      if (!wait_ms(12000)) break;
      ok = start();
    }
    if (!ok) {
      PPP.end();
      set_status(tr("Modem antwortet nicht – Verdrahtung, Baudrate, Stromversorgung und SIM-PIN prüfen"));
      if (!wait_ms(backoff)) break;
      backoff = backoff < 300000 ? backoff * 2 : 300000;
      continue;
    }
    {
      std::string nm = PPP.moduleName().c_str();
      Lock l;
      s_name = nm;
    }
    set_status(tr("Suche Mobilfunknetz …"));
    bool att = false;
    for (uint32_t t = millis(); alive() && millis() - t < ATTACH_MS;) {
      att = PPP.attached();
      {
        Lock l;
        s_attached = att;
      }
      if (att) break;
      query();
      if (!wait_ms(3000)) break;
    }
    if (!alive()) break;
    if (!att) {
      PPP.end();
      set_status(tr("Kein Mobilfunknetz – SIM-Karte, Antenne und Empfang prüfen"));
      if (!wait_ms(backoff)) break;
      backoff = backoff < 300000 ? backoff * 2 : 300000;
      continue;
    }
    query();
    set_status(tr("Baue Datenverbindung auf …"));
    s_cmux = PPP.mode(ESP_MODEM_MODE_CMUX);   // Daten + Befehle gleichzeitig
    if (!s_cmux && !PPP.mode(ESP_MODEM_MODE_DATA)) {
      PPP.end();
      set_status(tr("Datenverbindung abgelehnt – APN prüfen"));
      if (!wait_ms(backoff)) break;
      continue;
    }
    bool up = false;
    for (uint32_t t = millis(); alive() && millis() - t < 60000 && !(up = PPP.connected());) vTaskDelay(pdMS_TO_TICKS(250));
    if (!alive()) break;
    if (!up) {
      PPP.end();
      set_status(tr("Keine Datenverbindung – APN prüfen"));
      if (!wait_ms(backoff)) break;
      continue;
    }
    backoff = 30000;
    {
      Lock l;
      s_up_ms = millis();
    }
    set_status(tr("Online"));
    uint32_t lost = 0, t_q = millis();
    while (alive()) {
      vTaskDelay(pdMS_TO_TICKS(500));
      if (PPP.connected()) lost = 0;
      else if (!lost) lost = millis();
      else if (millis() - lost > LOST_MS) break;
      if (s_cmux && millis() - t_q > QUERY_MS) {
        query();
        t_q = millis();
      }
    }
    PPP.end();
    {
      Lock l;
      s_up_ms = 0;
      s_default = false;
    }
    if (alive()) set_status(tr("Verbindung verloren – baue neu auf …"));
  }
  PPP.end();
  Lock l;
  s_attached = false;
  s_up_ms = 0;
  s_default = false;
  s_rssi = -999;
}

void task(void *) {
  for (;;) {
    if (!s_want) {
      ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(1000));
      continue;
    }
    ModemCfg c;
    {
      Lock l;
      c = s_cfg;
      s_cur_gen = s_gen;
    }
    s_busy = true;
    session(c);
    s_busy = false;
    if (!s_want) set_status(tr("aus"));
  }
}

void stop_session() {
  s_want = false;
  for (int i = 0; i < 300 && s_busy; i++) vTaskDelay(pdMS_TO_TICKS(50));   // PPP.begin kann einige Sekunden brauchen
}
void start_session() {
  {
    Lock l;
    if (!s_cfg.on || s_cfg.rx < 0 || s_cfg.tx < 0) return;
  }
  if (!s_evt) {
    Network.onEvent(on_net_event);
    s_evt = true;
  }
  if (!s_task) {   // Stapel im PSRAM: der Task schreibt nie ins Flash
    if (xTaskCreatePinnedToCoreWithCaps(task, "modem", 6144, nullptr, 3, &s_task, 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT) != pdPASS &&
        xTaskCreatePinnedToCore(task, "modem", 6144, nullptr, 3, &s_task, 1) != pdPASS)
      s_task = nullptr;
  }
  s_gen = s_gen + 1;
  s_want = true;
  if (s_task) xTaskNotifyGive(s_task);
}

void load() {
  Preferences p;
  if (!p.begin("modem", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.model = p.getUChar("md", 0);
  s_cfg.uart = p.getChar("un", 2);
  s_cfg.rx = p.getChar("rx", -1);
  s_cfg.tx = p.getChar("tx", -1);
  s_cfg.rts = p.getChar("rts", -1);
  s_cfg.cts = p.getChar("cts", -1);
  s_cfg.rst = p.getChar("rst", -1);
  s_cfg.pwr = p.getChar("pwr", -1);
  s_cfg.pwr_hi = p.getBool("pwrhi", true);
  s_cfg.baud = p.getULong("bd", 115200);
  s_cfg.apn = p.getString("apn", "internet").c_str();
  s_cfg.pin = p.getString("pin", "").c_str();
  s_cfg.prio = p.getUChar("prio", 0);
  p.end();
}
void save() {
  Preferences p;
  if (!p.begin("modem", false)) return;
  p.putBool("on", s_cfg.on);
  p.putUChar("md", s_cfg.model);
  p.putChar("un", s_cfg.uart);
  p.putChar("rx", s_cfg.rx);
  p.putChar("tx", s_cfg.tx);
  p.putChar("rts", s_cfg.rts);
  p.putChar("cts", s_cfg.cts);
  p.putChar("rst", s_cfg.rst);
  p.putChar("pwr", s_cfg.pwr);
  p.putBool("pwrhi", s_cfg.pwr_hi);
  p.putULong("bd", s_cfg.baud);
  p.putString("apn", s_cfg.apn.c_str());
  p.putString("pin", s_cfg.pin.c_str());
  p.putUChar("prio", s_cfg.prio);
  p.end();
}

bool pin_hit(int a, int b) { return a >= 0 && a == b; }

void set_dns(esp_netif_t *nif, const IPAddress &a) {
  if (!nif || !(uint32_t)a) return;
  esp_netif_dns_info_t d = {};
  d.ip.type = ESP_IPADDR_TYPE_V4;
  d.ip.u_addr.ip4.addr = (uint32_t)a;
  esp_netif_set_dns_info(nif, ESP_NETIF_DNS_MAIN, &d);
}

}   // namespace

void modem_begin() {
  {
    Lock l;
    load();
  }
  start_session();
}

// Weg ins Internet waehlen: Ersatz = Modem nur, wenn das Camp-WLAN keine Adresse hat; sonst immer Modem.
// Ohne Eingriff waehlt ESP-IDF nach Vorrang (WLAN vor PPP) – hier nur nachsteuern und den DNS-Server mitnehmen.
void modem_loop() {
  static uint32_t t = 0;
  if (millis() - t < 5000) return;
  t = millis();
  if (!s_busy) return;
  bool ppp = PPP.connected();
  bool sta = WiFi.STA.hasIP();
  uint8_t prio;
  {
    Lock l;
    prio = s_cfg.prio;
  }
  bool want = ppp && (prio == 1 || !sta);
  if (want == s_default) return;
  if (want) {
    PPP.setDefault();
    set_dns(PPP.netif(), s_ppp_dns ? s_ppp_dns : IPAddress(1, 1, 1, 1));
  } else if (sta) {
    WiFi.STA.setDefault();
    set_dns(WiFi.STA.netif(), s_sta_dns ? s_sta_dns : WiFi.STA.gatewayIP());
  }
  Lock l;
  s_default = want;
  log_i("Internet jetzt ueber %s", want ? "Mobilfunk" : "WLAN");
}

ModemCfg modem_cfg() {
  Lock l;
  return s_cfg;
}

bool modem_uses(int uart, int rx, int tx) {
  Lock l;
  if (!s_cfg.on) return false;
  const int8_t mine[] = {s_cfg.rx, s_cfg.tx, s_cfg.rts, s_cfg.cts, s_cfg.rst, s_cfg.pwr};
  for (int8_t p : mine)
    if (pin_hit(p, rx) || pin_hit(p, tx)) return true;
  return uart == s_cfg.uart;
}

std::string modem_set(const ModemCfg &in) {
  ModemCfg c = in;
  if (c.model > 3) c.model = 0;
  if (c.prio > 1) c.prio = 0;
  if (c.apn.empty()) c.apn = "internet";
  if (c.on) {
    bool ok_baud = false;
    for (uint32_t b : BAUDS) ok_baud |= c.baud == b;
    if (!ok_baud) return tr("Diese Baudrate gibt es hier nicht");
    if (c.uart < 1 || c.uart >= SOC_UART_HP_NUM) return tr("Das Modem braucht eine eingebaute UART (nicht UART 10–19)");
    if (c.rx < 0 || c.tx < 0) return tr("Schnittstelle, RX- und TX-Pin einstellen");
    const int8_t all[] = {c.rx, c.tx, c.rts, c.cts, c.rst, c.pwr};
    for (int i = 0; i < 6; i++) {
      if (all[i] >= 0 && !GPIO_IS_VALID_GPIO(all[i])) return tr("Diese Pins gibt es nicht oder sie sind doppelt");
      for (int j = i + 1; j < 6; j++)
        if (all[i] >= 0 && all[i] == all[j]) return tr("Diese Pins gibt es nicht oder sie sind doppelt");
    }
    if ((c.rts >= 0) != (c.cts >= 0)) return tr("Flusssteuerung: RTS und CTS beide eintragen oder beide leer (-1)");
    {
      std::string e = panel_pins_io_conflict({c.rx, c.tx, c.rts, c.cts, c.rst});   // Schalter/Sensoren am Kabel, Board
      if (!e.empty()) return e;
    }
    if (btmod_hci_uart() >= 0 && btmod_hci_uart() == c.uart) return tr("Diese Schnittstelle nutzt schon das BT-Modul");
    for (int8_t p : all)
      if (p >= 0 && (gps_uses(c.uart, p, p) || mesh_uses(c.uart, p, p) || nbus_uses(c.uart, p, p) || masscombi_uses(c.uart, p, p)))
        return tr("Diese Schnittstelle oder diese Pins nutzt schon GPS, Meshtastic oder der N-BUS");
    if (gps_uses(c.uart, -1, -1) || mesh_uses(c.uart, -1, -1) || nbus_uses(c.uart, -1, -1) || masscombi_uses(c.uart, -1, -1))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon GPS, Meshtastic oder der N-BUS");
    LinCfg lc = lin_cfg();
    if (lin_dev() != LIN_OFF && (lc.uart == c.uart || pin_hit(lc.rx, c.rx) || pin_hit(lc.tx, c.rx) || pin_hit(lc.rx, c.tx) ||
                                 pin_hit(lc.tx, c.tx)))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon die Heizung am Kabel");
    if (cibus_uses(c.uart, c.rx, c.tx)) return tr("Diese Schnittstelle oder diese Pins nutzt schon der CI-BUS (Kühlschrank)");
    if ((hobby_cfg().uart_on && hobby_cfg().uart == c.uart) || (votronic_cfg().uart_on && votronic_cfg().uart == c.uart))
      return tr("Diese Schnittstelle ist schon belegt (Hobby oder Votronic)");
#if WITH_ZB_DIRECT
    if (zbd_enabled() && (c.uart == (int)ZBD_UART || c.rx == ZBD_RX || c.rx == ZBD_TX || c.tx == ZBD_RX || c.tx == ZBD_TX))
      return tr("Diese Schnittstelle oder diese Pins nutzt schon das Zigbee-Modul");
#endif
  }
  bool restart;
  {
    Lock l;
    restart = c.on != s_cfg.on || c.model != s_cfg.model || c.uart != s_cfg.uart || c.rx != s_cfg.rx || c.tx != s_cfg.tx ||
              c.rts != s_cfg.rts || c.cts != s_cfg.cts || c.rst != s_cfg.rst || c.pwr != s_cfg.pwr || c.pwr_hi != s_cfg.pwr_hi ||
              c.baud != s_cfg.baud || c.apn != s_cfg.apn || c.pin != s_cfg.pin;
  }
  if (restart) stop_session();
  {
    Lock l;
    s_cfg = c;
    save();
  }
  if (restart && c.on) start_session();
  if (!c.on) set_status(tr("aus"));
  return "";
}

ModemInfo modem_info() {
  ModemInfo i;
  i.running = s_busy;
  i.online = s_busy && PPP.connected();
  if (i.online) i.ip = PPP.localIP().toString().c_str();
  Lock l;
  i.attached = s_attached;
  i.is_default = s_default;
  i.rssi = s_rssi;
  i.op = s_op;
  i.name = s_name;
  i.status = s_status.empty() ? tr("aus") : s_status;
  i.up_s = s_up_ms ? (millis() - s_up_ms) / 1000 : 0;
  return i;
}

bool modem_online() { return s_busy && PPP.connected(); }

void modem_debug() {
  ModemCfg c = modem_cfg();
  ModemInfo i = modem_info();
  log_printf("Modem: %s, Typ %u, UART%d RX %d TX %d RTS %d CTS %d RST %d PWR %d (%s), %lu Baud, APN \"%s\", PIN %s, %s\n",
             c.on ? "an" : "aus", c.model, c.uart, c.rx, c.tx, c.rts, c.cts, c.rst, c.pwr, c.pwr_hi ? "high" : "low",
             (unsigned long)c.baud, c.apn.c_str(), c.pin.empty() ? "keine" : "gesetzt", c.prio ? "immer Modem" : "Ersatz");
  log_printf("  %s – Modul %s, Netz %s, %d dBm, angemeldet %d, online %d (%s), Internet ueber Modem %d, seit %lu s, CMUX %d\n",
             i.status.c_str(), i.name.c_str(), i.op.c_str(), i.rssi, i.attached, i.online, i.ip.c_str(), i.is_default,
             (unsigned long)i.up_s, s_cmux);
}

#endif   // WITH_MODEM
