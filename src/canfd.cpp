// CAN FD ueber MCP2518FD – Beschreibung in canfd.h. Register nach Microchip DS20006027 (MCP2518FD).
#include "canfd.h"
#include <stdio.h>
#include <string.h>

namespace {
const uint8_t DLC_LEN[16] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 12, 16, 20, 24, 32, 48, 64};
}

uint8_t canfd_dlc_len(uint8_t dlc) { return DLC_LEN[dlc & 15]; }

uint8_t canfd_len_dlc(uint8_t len) {
  for (uint8_t d = 0; d < 16; d++)
    if (DLC_LEN[d] >= len) return d;
  return 15;
}

std::string canfd_frame_text(const CanFdFrame &f) {
  char b[24];
  snprintf(b, sizeof b, f.ext ? "%08lX" : "%03lX", (unsigned long)f.id);
  std::string s = b;
  if (f.fd) s += f.brs ? " FD BRS" : " FD";
  snprintf(b, sizeof b, " [%u]", (unsigned)f.len);
  s += b;
  for (int i = 0; i < f.len && i < 64; i++) {
    snprintf(b, sizeof b, " %02X", f.data[i]);
    s += b;
  }
  if (f.rtr) s += " RTR";
  return s;
}

#if WITH_CANFD
#if WITH_CANFD_TX
#warning "WITH_CANFD_TX=1: Senden auf dem CAN-FD-Bus ist mitgebaut - nur zum Selbstbauen, nie in fertige Firmwares"
#endif
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <mutex>
#include "cc1101.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "panel_pins.h"

namespace {

// Register und Bits (DS20006027). Alle SFR sind little-endian: Byte an Adresse a = Bits 0-7.
enum : uint16_t {
  R_CON = 0x000, R_NBTCFG = 0x004, R_DBTCFG = 0x008, R_TDC = 0x00C, R_INT = 0x01C, R_TREC = 0x034, R_BDIAG0 = 0x038,
  R_TXQCON = 0x050, R_TXQSTA = 0x054,
  R_FIFOCON1 = 0x05C, R_FIFOSTA1 = 0x060,
  R_FLTCON0 = 0x1D0, R_FLTOBJ0 = 0x1F0, R_MASK0 = 0x1F4,
  RAM = 0x400,
  R_OSC = 0xE00, R_IOCON = 0xE04,
};
enum : uint8_t { MODE_FD = 0, MODE_LISTEN = 3, MODE_CONFIG = 4 };
// RAM des Bausteins 2 KB: Nachrichten je 8 Byte Kopf + 64 Byte Daten. Mit Sende-Warteschlange (4 Plaetze) 24 Plaetze
// zum Empfangen, ohne 28 (je 2016 Byte).
const int RX_N_TX = 24, RX_N = 28;
const uint16_t OBJ = 72;

std::recursive_mutex s_mtx;   // Einstellung, Zustand, Abos
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
};
std::mutex s_bus;             // SPI-Zugriffe (Task und canfd_send)

struct Sub {
  int handle;
  uint32_t want, mask;
  CanFdHandler h;
};

CanFdCfg s_cfg;
SPIClass *s_spi = nullptr;
uint32_t s_hz = 1000000;
bool s_running = false, s_found = false, s_listen = true, s_force_lo = false;
volatile bool s_stop = false;
TaskHandle_t volatile s_task = nullptr;
int8_t s_irq = -1;            // aktiver INT-Pin (fuer stop_hw)
std::string s_state = "aus";
std::vector<Sub> s_subs;
int s_next = 1;
uint32_t s_rx = 0, s_rx_fd = 0, s_tx = 0, s_lost = 0, s_berr = 0;
uint8_t s_rec = 0, s_tec = 0;

void set_state(const std::string &s) {
  Lock l;
  if (s_state == s) return;
  s_state = s;
  log_w("CAN FD: %s", s.c_str());
}

// ---------------------------------------------------------------- SPI (Aufrufer haelt s_bus)
void xfer(uint8_t instr, uint16_t a, const uint8_t *out, uint8_t *in, size_t n) {
  uint16_t cmd = ((uint16_t)instr << 12) | (a & 0x0FFF);
  s_spi->beginTransaction(SPISettings(s_hz, MSBFIRST, SPI_MODE0));
  digitalWrite(s_cfg.cs, LOW);
  s_spi->transfer((uint8_t)(cmd >> 8));
  s_spi->transfer((uint8_t)cmd);
  if (n) {
    if (in) {
      memset(in, 0, n);
      s_spi->transferBytes(in, in, n);
    } else {
      s_spi->writeBytes(out, n);
    }
  }
  digitalWrite(s_cfg.cs, HIGH);
  s_spi->endTransaction();
}
void rd(uint16_t a, uint8_t *b, size_t n) { xfer(0x3, a, nullptr, b, n); }
void wr(uint16_t a, const uint8_t *b, size_t n) { xfer(0x2, a, b, nullptr, n); }
uint8_t rd8(uint16_t a) {
  uint8_t v;
  rd(a, &v, 1);
  return v;
}
void wr8(uint16_t a, uint8_t v) { wr(a, &v, 1); }
uint32_t get32(const uint8_t *b) { return b[0] | (b[1] << 8) | (b[2] << 16) | ((uint32_t)b[3] << 24); }
void put32(uint8_t *b, uint32_t v) {
  b[0] = v;
  b[1] = v >> 8;
  b[2] = v >> 16;
  b[3] = v >> 24;
}
uint32_t rd32(uint16_t a) {
  uint8_t b[4];
  rd(a, b, 4);
  return get32(b);
}
void wr32(uint16_t a, uint32_t v) {
  uint8_t b[4];
  put32(b, v);
  wr(a, b, 4);
}

uint8_t want_mode() { return s_listen ? MODE_LISTEN : MODE_FD; }

bool set_mode(uint8_t m) {
  wr8(R_CON + 3, m & 7);   // REQOP (Bits 24-26); ABAT und TXBWS 0
  for (int i = 0; i < 50; i++) {
    if (((rd8(R_CON + 2) >> 5) & 7) == m) return true;   // OPMOD (Bits 21-23)
    delay(1);
  }
  return false;
}

// Bitzeit: Quarztakt / (Vorteiler * Bitrate) = 1 + TSEG1 + TSEG2 Zeitquanten, Abtastpunkt ~80 %.
bool bit_timing(uint32_t sys, uint32_t rate, uint32_t max1, uint32_t max2, uint32_t &brp, uint32_t &t1, uint32_t &t2) {
  if (!rate) return false;
  for (brp = 1; brp <= 256; brp++) {
    if (sys % (brp * rate)) continue;
    uint32_t n = sys / (brp * rate);
    if (n < 4) return false;
    if (n > 1 + max1 + max2) continue;
    t2 = n / 5;
    if (t2 < 1) t2 = 1;
    t1 = n - 1 - t2;
    if (t1 > max1) {
      t1 = max1;
      t2 = n - 1 - t1;
    }
    if (t2 > max2) continue;
    return true;
  }
  return false;
}

bool init_chip(std::string &err) {
  const bool tx = !s_listen || (WITH_CANFD_TX && s_cfg.tx);   // Sende-Warteschlange nur, wenn Senden moeglich
  s_hz = s_cfg.xtal == 4 ? 1000000 : 4000000;   // vor dem PLL bzw. zum Erkennen langsam
  xfer(0x0, 0, nullptr, nullptr, 0);             // RESET
  delay(3);
  wr8(R_OSC, s_cfg.xtal == 4 ? 0x01 : 0x00);     // PLLEN (4 MHz x 10), SCLKDIV 0
  bool osc = false;
  for (int i = 0; i < 20 && !osc; i++) {
    uint8_t o = rd8(R_OSC + 1);                  // OSCRDY Bit 10, PLLRDY Bit 8
    osc = (o & 0x04) && (s_cfg.xtal != 4 || (o & 0x01));
    if (!osc) delay(1);
  }
  uint32_t con = rd32(R_CON);
  wr32(RAM, 0xA55A1234);
  uint32_t probe = rd32(RAM);
  if (con == 0xFFFFFFFF || con == 0 || probe != 0xA55A1234) {
    err = "Baustein antwortet nicht – Verdrahtung und 3,3 V prüfen";
    return false;
  }
  if (!osc || ((con >> 21) & 7) != MODE_CONFIG) {
    err = "Baustein antwortet, aber der Takt läuft nicht – Quarz-Einstellung prüfen";
    return false;
  }
  const uint32_t sys = s_cfg.xtal == 20 ? 20000000 : 40000000;
  uint32_t b1, t1, t2, db, d1, d2;
  if (!bit_timing(sys, s_cfg.bitrate, 256, 128, b1, t1, t2)) {
    err = "Diese Bitrate geht mit dem Quarz nicht";
    return false;
  }
  if (!bit_timing(sys, s_cfg.dbitrate, 32, 16, db, d1, d2)) {
    err = "Diese Daten-Bitrate geht mit dem Quarz nicht";
    return false;
  }
  s_hz = sys >= 40000000 ? 10000000 : 8000000;   // hoechstens 0,85 * SYSCLK / 2
  // GPIO0/GPIO1 als Ausgang LOW: viele Module legen dort den Standby-Pin des Transceivers an (LOW = aktiv).
  // IOCON byteweise schreiben (Hinweis im Datenblatt).
  wr8(R_IOCON + 0, 0x00);   // TRIS0/1 = Ausgang, XSTBYEN aus
  wr8(R_IOCON + 1, 0x00);   // LAT0/1 = LOW
  wr8(R_IOCON + 3, 0x03);   // PM0/PM1 = GPIO; TXCAN Gegentakt, INT Gegentakt
  // C1CON: Konfiguration, WFT/WAKFIL/PXEDIS/ISOCRCEN wie ab Werk; Sende-Warteschlange und 3 Wiederholungen nur mit TX
  uint32_t c = ((uint32_t)MODE_CONFIG << 24) | 0x600 | 0x100 | 0x40 | 0x20;
  if (tx) c |= (1u << 20) | (1u << 16);
  wr32(R_CON, c);
  wr32(R_NBTCFG, ((b1 - 1) << 24) | ((t1 - 1) << 16) | ((t2 - 1) << 8) | (t2 - 1));
  wr32(R_DBTCFG, ((db - 1) << 24) | ((d1 - 1) << 16) | ((d2 - 1) << 8) | (d2 - 1));
  uint32_t tdco = db * d1;
  if (tdco > 63) tdco = 63;
  wr32(R_TDC, db <= 2 ? (2u << 16) | (tdco << 8) : 0);   // automatische Laufzeitkompensation (Vorteiler 1 oder 2)
  if (tx) wr32(R_TXQCON, (7u << 29) | (3u << 24) | (1u << 21));   // 64 Byte, 4 Plaetze, 3 Wiederholungen
  const int rxn = tx ? RX_N_TX : RX_N;
  wr32(R_FIFOCON1, (7u << 29) | ((uint32_t)(rxn - 1) << 24) | 0x01);   // FIFO 1 Empfang, 64 Byte, Meldung "nicht leer"
  wr8(R_FLTCON0, 0x00);         // Filter 0 aus, dann alles annehmen (Maske 0, 11 und 29 Bit) -> FIFO 1
  wr32(R_FLTOBJ0, 0);
  wr32(R_MASK0, 0);
  wr8(R_FLTCON0, 0x80 | 1);
  wr32(R_INT, 1u << 17);        // Flags loeschen, RXIE: INT-Pin LOW, solange etwas im FIFO liegt
  if (!set_mode(want_mode())) {
    err = "Baustein wechselt nicht in den Betrieb";
    return false;
  }
  return true;
}

void IRAM_ATTR isr() {
  TaskHandle_t t = s_task;
  if (!t) return;
  BaseType_t w = pdFALSE;
  vTaskNotifyGiveFromISR(t, &w);
  if (w) portYIELD_FROM_ISR();
}

void deliver(const CanFdFrame &f) {
  std::vector<Sub> subs;
  {
    Lock l;
    s_rx++;
    if (f.fd) s_rx_fd++;
    subs = s_subs;   // Kopie: Handler laufen ohne Sperre
  }
  for (auto &s : subs)
    if ((f.id & s.mask) == (s.want & s.mask) && s.h) s.h(f);
}

// RX-FIFO leeren; true = es liegt vermutlich noch mehr an
bool drain() {
  for (int k = 0; k < 32; k++) {
    uint8_t st[8], o[OBJ];
    {
      std::lock_guard<std::mutex> g(s_bus);
      rd(R_FIFOSTA1, st, 8);   // C1FIFOSTA1 + C1FIFOUA1
      if (st[0] & 0x08) wr8(R_FIFOSTA1, 0x00);   // RXOVIF: FIFO war voll, Nachrichten verloren
      if (!(st[0] & 0x01)) {
        if (st[0] & 0x08) {
          Lock l;
          s_lost++;
        }
        return false;   // leer
      }
      rd(RAM + (uint16_t)(st[4] | (st[5] << 8)), o, OBJ);
      wr8(R_FIFOCON1 + 1, 0x01);   // UINC: Platz freigeben
    }
    if (st[0] & 0x08) {
      Lock l;
      s_lost++;
    }
    uint32_t w0 = get32(o), w1 = get32(o + 4);
    CanFdFrame f;
    f.ext = w1 & (1u << 4);
    f.rtr = w1 & (1u << 5);
    f.brs = w1 & (1u << 6);
    f.fd = w1 & (1u << 7);
    f.esi = w1 & (1u << 8);
    uint32_t sid = w0 & 0x7FF, eid = (w0 >> 11) & 0x3FFFF;
    f.id = f.ext ? (sid << 18) | eid : sid;
    uint8_t dlc = w1 & 15;
    f.len = f.fd ? canfd_dlc_len(dlc) : (dlc > 8 ? 8 : dlc);
    if (!f.rtr) memcpy(f.data, o + 8, f.len);
    f.ms = millis();
    deliver(f);
  }
  return true;
}

const char *run_text() { return s_listen ? "läuft (nur mithören)" : "läuft (sendet und bestätigt)"; }

void poll_status() {
  uint8_t t[4], c2;
  uint32_t bd0;
  {
    std::lock_guard<std::mutex> g(s_bus);
    rd(R_TREC, t, 4);
    c2 = rd8(R_CON + 2);
    bd0 = rd32(R_BDIAG0);
    if (bd0) wr32(R_BDIAG0, 0);
  }
  uint32_t errs = (bd0 & 0xFF) + ((bd0 >> 8) & 0xFF) + ((bd0 >> 16) & 0xFF) + (bd0 >> 24);
  {
    Lock l;
    s_rec = t[0];
    s_tec = t[1];
    s_berr += errs;
  }
  if (((c2 >> 5) & 7) != want_mode()) {   // Baustein abgezogen, neu gestartet oder in den Fehlermodus gegangen
    set_state("Baustein antwortet nicht bzw. hat den Betrieb verlassen – starte neu");
    std::string e;
    std::lock_guard<std::mutex> g(s_bus);
    init_chip(e);
  } else if (t[2] & 0x20) {
    set_state("Bus aus (zu viele Fehler)");
  } else if (t[2] & 0x08) {
    set_state("Empfang gestört (viele Fehler) – Bitraten und Abschlusswiderstand prüfen");
  } else {
    set_state(run_text());
  }
}

void task(void *) {
  uint32_t t_stat = 0;
  bool more = false;
  while (!s_stop) {
    if (!more) {
      if (s_irq >= 0) ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20));
      else vTaskDelay(pdMS_TO_TICKS(2));
    }
    if (s_stop) break;
    more = drain();
    if (!more && s_irq >= 0 && digitalRead(s_irq) == LOW) more = true;   // waehrenddessen Neues angekommen
    if (millis() - t_stat > 1000) {
      t_stat = millis();
      poll_status();
    }
  }
  s_task = nullptr;
  vTaskDelete(nullptr);
}

void stop_hw() {
  if (s_task) {
    s_stop = true;
    TaskHandle_t t = s_task;
    if (t && s_irq >= 0) xTaskNotifyGive(t);
    for (int i = 0; i < 50 && s_task; i++) vTaskDelay(pdMS_TO_TICKS(10));
  }
  if (s_irq >= 0) detachInterrupt(s_irq);
  s_irq = -1;
  if (s_spi) {
    if (s_found) {
      std::lock_guard<std::mutex> g(s_bus);
      set_mode(MODE_CONFIG);   // vom Bus gehen: bestaetigt und sendet nichts mehr
    }
    s_spi->end();
    delete s_spi;
    s_spi = nullptr;
  }
  if (s_running || s_found) set_state("aus");
  s_running = s_found = false;
}

void start_hw() {
  if (!s_cfg.on) {
    set_state("aus");
    return;
  }
  if (s_cfg.sck < 0 || s_cfg.miso < 0 || s_cfg.mosi < 0 || s_cfg.cs < 0) {
    set_state("Pins fehlen (SCK, MISO, MOSI, CS eintragen)");
    return;
  }
  s_listen = !(WITH_CANFD_TX && s_cfg.tx) || s_force_lo;
  pinMode(s_cfg.cs, OUTPUT);
  digitalWrite(s_cfg.cs, HIGH);
  s_spi = new SPIClass(HSPI);   // SPI3 – SPI2 gehoert SD-Karte bzw. Display
  s_spi->begin(s_cfg.sck, s_cfg.miso, s_cfg.mosi, -1);
  std::string err;
  bool ok;
  {
    std::lock_guard<std::mutex> g(s_bus);
    ok = init_chip(err);
  }
  if (!ok) {
    s_spi->end();
    delete s_spi;
    s_spi = nullptr;
    set_state(err);
    return;
  }
  s_found = true;
  s_stop = false;
  s_irq = s_cfg.irq;
  TaskHandle_t t = nullptr;
  if (xTaskCreate(task, "canfd", 3584, nullptr, 5, &t) != pdPASS) {
    s_irq = -1;
    stop_hw();
    set_state("kein Speicher für den CAN-FD-Task");
    return;
  }
  s_task = t;
  if (s_irq >= 0) {
    pinMode(s_irq, INPUT_PULLUP);
    attachInterrupt(s_irq, isr, FALLING);
  }
  s_running = true;
  set_state(run_text());
  log_w("CAN FD: %s", canfd_port().c_str());
}

void save() {
  Preferences p;
  if (!p.begin("canfd", false)) return;
  p.putBool("on", s_cfg.on);
  p.putChar("sck", s_cfg.sck);
  p.putChar("miso", s_cfg.miso);
  p.putChar("mosi", s_cfg.mosi);
  p.putChar("cs", s_cfg.cs);
  p.putChar("irq", s_cfg.irq);
  p.putUChar("xt", s_cfg.xtal);
  p.putUInt("br", s_cfg.bitrate);
  p.putUInt("dbr", s_cfg.dbitrate);
  p.putBool("tx", s_cfg.tx);
  p.end();
}

bool rate_ok(uint32_t br) { return br == 125000 || br == 250000 || br == 500000 || br == 1000000; }
bool drate_ok(uint32_t br) { return br == 1000000 || br == 2000000 || br == 4000000 || br == 5000000 || br == 8000000; }

}   // namespace

void canfd_begin() {
  Preferences p;
  if (p.begin("canfd", true)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.sck = (int8_t)p.getChar("sck", -1);
    s_cfg.miso = (int8_t)p.getChar("miso", -1);
    s_cfg.mosi = (int8_t)p.getChar("mosi", -1);
    s_cfg.cs = (int8_t)p.getChar("cs", -1);
    s_cfg.irq = (int8_t)p.getChar("irq", -1);
    s_cfg.xtal = p.getUChar("xt", 40);
    s_cfg.bitrate = p.getUInt("br", 500000);
    s_cfg.dbitrate = p.getUInt("dbr", 2000000);
    s_cfg.tx = p.getBool("tx", false);
    p.end();
  }
  start_hw();
}

CanFdCfg canfd_cfg() {
  Lock l;
  return s_cfg;
}

std::string canfd_set(const CanFdCfg &in) {
  CanFdCfg c = in;
  if (c.xtal != 40 && c.xtal != 20 && c.xtal != 4) return "Quarz: 40, 20 oder 4 MHz";
  if (!rate_ok(c.bitrate)) return "Bitrate: 125, 250, 500 oder 1000 kbit/s";
  if (!drate_ok(c.dbitrate) || c.dbitrate < c.bitrate) return "Daten-Bitrate: 1, 2, 4, 5 oder 8 Mbit/s (nicht kleiner als die Bitrate)";
#if !WITH_CANFD_TX
  c.tx = false;   // Senden ist nicht mitgebaut
#endif
  if (c.on) {
    const int8_t need[] = {c.sck, c.miso, c.mosi, c.cs};
    for (int8_t p : need)
      if (p < 0) return "SCK, MISO, MOSI und CS einstellen";
    const int8_t all[] = {c.sck, c.miso, c.mosi, c.cs, c.irq};
    for (int i = 0; i < 5; i++)
      for (int j = i + 1; j < 5; j++)
        if (all[i] >= 0 && all[i] == all[j]) return "Diese Pins gibt es nicht oder sie sind doppelt";
    if (!GPIO_IS_VALID_OUTPUT_GPIO(c.sck) || !GPIO_IS_VALID_GPIO(c.miso) || !GPIO_IS_VALID_OUTPUT_GPIO(c.mosi) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(c.cs) || (c.irq >= 0 && !GPIO_IS_VALID_GPIO(c.irq)))
      return "Diese Pins gibt es nicht oder sie sind doppelt";
#if WITH_CC1101
    if (cc1101_cfg().on) return "Der SPI-Bus wird schon vom CC1101 genutzt – beide zusammen gehen nicht";
#endif
#if !PANEL_SATELLITE
    const struct {
      int8_t pin;
      const char *what;
      bool out;
    } pins[] = {{c.sck, "CAN FD SCK", true}, {c.miso, "CAN FD MISO", false}, {c.mosi, "CAN FD MOSI", true},
                {c.cs, "CAN FD CS", true}, {c.irq, "CAN FD INT", false}};
    for (auto &x : pins) {
      std::string e = panel_pin_check(x.pin, "CAN FD", x.what, x.out, false);
      if (!e.empty()) return e;
    }
#endif
  }
  stop_hw();   // ohne Sperre: wartet auf den Task, der sie fuer die Abos kurz nimmt
  {
    Lock l;
    s_cfg = c;
  }
  save();
  start_hw();
  return "";
}

CanFdStatus canfd_status() {
  CanFdStatus st;
  st.available = true;
  st.tx_built = WITH_CANFD_TX;
  Lock l;
  st.running = s_running;
  st.found = s_found;
  st.listen = s_listen;
  st.state = s_state;
  st.rx = s_rx;
  st.rx_fd = s_rx_fd;
  st.tx = s_tx;
  st.lost = s_lost;
  st.bus_errors = s_berr;
  st.rec = s_rec;
  st.tec = s_tec;
  return st;
}

int canfd_subscribe(uint32_t want, uint32_t mask, CanFdHandler h, const char *who) {
  Lock l;
  int hd = s_next++;
  s_subs.push_back({hd, want, mask, h});
  if (who) log_w("CAN FD: %s hört mit – %s, %s", who, canfd_port().c_str(), s_state.c_str());
  return hd;
}

void canfd_unsubscribe(int handle) {
  Lock l;
  for (auto it = s_subs.begin(); it != s_subs.end(); ++it)
    if (it->handle == handle) {
      s_subs.erase(it);
      return;
    }
}

bool canfd_send(const CanFdFrame &f) {
#if WITH_CANFD_TX
  if (!s_running || s_listen || !s_cfg.tx || f.len > 64 || (!f.fd && f.len > 8)) return false;
  uint8_t dlc = f.fd ? canfd_len_dlc(f.len) : f.len;
  uint8_t n = f.fd ? canfd_dlc_len(dlc) : f.len;   // FD: auf die naechste gueltige Laenge auffuellen (mit 0)
  uint8_t o[OBJ] = {};
  uint32_t w0 = f.ext ? (((f.id >> 18) & 0x7FF) | ((f.id & 0x3FFFF) << 11)) : (f.id & 0x7FF);
  uint32_t w1 = dlc | (f.ext ? 1u << 4 : 0) | (f.rtr && !f.fd ? 1u << 5 : 0) | (f.fd && f.brs ? 1u << 6 : 0) | (f.fd ? 1u << 7 : 0);
  put32(o, w0);
  put32(o + 4, w1);
  memcpy(o + 8, f.data, f.len);
  {
    std::lock_guard<std::mutex> g(s_bus);
    uint8_t st[8];
    rd(R_TXQSTA, st, 8);   // C1TXQSTA + C1TXQUA
    if (!(st[0] & 0x01)) return false;   // TXQNIF: Warteschlange voll
    wr(RAM + (uint16_t)(st[4] | (st[5] << 8)), o, 8 + ((n + 3) & ~3));
    wr8(R_TXQCON + 1, 0x03);   // UINC + TXREQ
  }
  Lock l;
  s_tx++;
  return true;
#else
  (void)f;
  return false;
#endif
}

void canfd_force_listen(bool on) {
  if (on == s_force_lo) return;
  s_force_lo = on;
  if (!(WITH_CANFD_TX && s_cfg.tx) || !s_cfg.on) return;   // laeuft ohnehin nur mithoerend
  stop_hw();
  start_hw();
}

std::string canfd_port() {
  CanFdCfg c = canfd_cfg();
  char b[120];
  snprintf(b, sizeof b, "SPI3 SCK %d MOSI %d MISO %d CS %d INT %d, %lu kbit/s / %lu kbit/s, Quarz %u MHz", c.sck, c.mosi,
           c.miso, c.cs, c.irq, (unsigned long)(c.bitrate / 1000), (unsigned long)(c.dbitrate / 1000), (unsigned)c.xtal);
  return b;
}

void canfd_debug(const char *) {
  CanFdStatus s = canfd_status();
  log_printf("CAN FD (MCP2518FD, Beta): %s%s\n", s.state.c_str(), s.tx_built ? "" : " – Senden nicht mitgebaut");
  log_printf("  %s\n", canfd_port().c_str());
  log_printf("  empfangen %lu (davon FD %lu), gesendet %lu, verloren %lu, Busfehler %lu, Fehlerzähler RX %u TX %u\n",
             (unsigned long)s.rx, (unsigned long)s.rx_fd, (unsigned long)s.tx, (unsigned long)s.lost,
             (unsigned long)s.bus_errors, (unsigned)s.rec, (unsigned)s.tec);
  log_printf("  Nachrichten ansehen: \"mitschnitt canfd\" (Diagnose-Seite → Bus-Mitschnitt → CAN FD)\n");
}

#endif
