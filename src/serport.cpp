// Serielle Schnittstellen fuer Module – siehe serport.h
#include "serport.h"
#include <HardwareSerial.h>
#include <mutex>
#include "i18n/i18n.h"

namespace {
class HwPort : public SerPort {
  HardwareSerial ser_;

 public:
  HwPort(int uart, int rx, int tx, uint32_t baud, size_t rxbuf) : ser_(uart) {
    if (rxbuf) ser_.setRxBufferSize(rxbuf);
    ser_.begin(baud, SERIAL_8N1, rx, tx);
  }
  ~HwPort() override { ser_.end(); }
  int available() override { return ser_.available(); }
  int read() override { return ser_.read(); }
  int peek() override { return ser_.peek(); }
  size_t write(const uint8_t *d, size_t n) override { return ser_.write(d, n); }
  void flush() override { ser_.flush(); }
  void setBaud(uint32_t baud) override { ser_.updateBaudRate(baud); }
};

#if WITH_SC16
// ---------------------------------------------------------------- SC16IS752
// I2C-Unteradresse: Register in Bit 6..3, Kanal in Bit 2..1
enum : uint8_t { R_RHR = 0, R_THR = 0, R_DLL = 0, R_DLH = 1, R_IER = 1, R_FCR = 2, R_LCR = 3, R_MCR = 4, R_LSR = 5,
                 R_SPR = 7, R_TXLVL = 8, R_RXLVL = 9, R_IOCTL = 0x0E, R_EFCR = 0x0F };
inline uint8_t sub(uint8_t reg, int ch) { return (uint8_t)((reg << 3) | ((ch & 1) << 1)); }

std::recursive_mutex s_mtx;
uint8_t s_open[SC16_MAX];        // Bitmaske offener Kanaele je Baustein
uint8_t s_reset_addr[SC16_MAX];  // fuer diese Adresse schon zurueckgesetzt

bool wr(uint8_t a, int ch, uint8_t reg, uint8_t v) {
  uint8_t b[2] = {sub(reg, ch), v};
  return sat_sens_i2c_write(a, b, 2);
}
bool rd(uint8_t a, int ch, uint8_t reg, uint8_t &v) { return sat_sens_i2c_read(a, sub(reg, ch), &v, 1); }

// Baustein da? Scratch-Register schreiben und zuruecklesen (unterscheidet ihn von anderen I2C-Geraeten)
bool probe(uint8_t a) {
  uint8_t v = 0;
  return wr(a, 0, R_SPR, 0xA5) && rd(a, 0, R_SPR, v) && v == 0xA5 && wr(a, 0, R_SPR, 0x5A) && rd(a, 0, R_SPR, v) && v == 0x5A;
}

// Kanal einstellen: 8N1, Teiler aus dem Quarz, FIFOs an und geleert, keine Interrupts
bool chan_init(uint8_t a, uint32_t hz, int ch, uint32_t baud) {
  uint32_t div = (hz + 8 * baud) / (16 * baud);
  if (div < 1) div = 1;
  if (div > 0xFFFF) div = 0xFFFF;
  return wr(a, ch, R_LCR, 0x80) && wr(a, ch, R_DLL, div & 0xFF) && wr(a, ch, R_DLH, div >> 8) && wr(a, ch, R_LCR, 0x03) &&
         wr(a, ch, R_MCR, 0x00) && wr(a, ch, R_FCR, 0x07) && wr(a, ch, R_FCR, 0x01) && wr(a, ch, R_IER, 0x00) &&
         wr(a, ch, R_EFCR, 0x00);
}

class ScPort : public SerPort {
  int chip_, ch_;
  uint32_t baud_;
  uint8_t addr_ = 0;
  uint32_t hz_ = 0;
  bool ready_ = false;
  uint8_t *buf_;
  size_t cap_, head_ = 0, tail_ = 0, cnt_ = 0;
  uint32_t poll_ms_ = 0, check_ms_ = 0;

  // Einrichten bzw. nach Stromausfall/geaenderter Einstellung neu einrichten
  void ensure() {
    uint32_t now = millis();
    if (ready_ && now - check_ms_ < 2000) return;
    if (!ready_ && check_ms_ && now - check_ms_ < 2000) return;
    check_ms_ = now ? now : 1;
    uint8_t a = 0;
    uint32_t hz = 0;
    if (!sat_sens_sc16(chip_, &a, &hz)) {
      ready_ = false;
      return;
    }
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    if (ready_ && a == addr_ && hz == hz_) {
      uint8_t lcr = 0;
      if (rd(a, ch_, R_LCR, lcr) && lcr == 0x03) return;   // laeuft noch wie eingestellt
    }
    ready_ = false;
    addr_ = a;
    hz_ = hz;
    if (!probe(a)) return;
    // Software-Reset nur, solange kein anderer Kanal des Bausteins offen ist
    if (s_reset_addr[chip_] != a && !(s_open[chip_] & ~(1 << ch_))) {
      wr(a, 0, R_IOCTL, 0x08);   // Antwort kann ausbleiben (Baustein setzt sich zurueck)
      delay(2);
      s_reset_addr[chip_] = a;
    }
    ready_ = chan_init(a, hz, ch_, baud_);
  }

  void poll() {
    uint32_t now = millis();
    if (now == poll_ms_ && cnt_) return;   // hoechstens einmal je Millisekunde den Baustein fragen
    poll_ms_ = now;
    ensure();
    if (!ready_ || cnt_ >= cap_) return;
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    uint8_t lvl = 0;
    if (!rd(addr_, ch_, R_RXLVL, lvl) || !lvl) return;
    uint8_t tmp[32];
    while (lvl && cnt_ < cap_) {
      size_t n = lvl;
      if (n > sizeof(tmp)) n = sizeof(tmp);
      if (n > cap_ - cnt_) n = cap_ - cnt_;
      if (!sat_sens_i2c_read(addr_, sub(R_RHR, ch_), tmp, n)) return;   // RHR ohne Adress-Weiterzaehlen: FIFO
      for (size_t i = 0; i < n; i++) {
        buf_[head_] = tmp[i];
        head_ = (head_ + 1) % cap_;
      }
      cnt_ += n;
      lvl -= n;
    }
  }

 public:
  ScPort(int chip, int ch, uint32_t baud, size_t rxbuf) : chip_(chip), ch_(ch), baud_(baud) {
    cap_ = rxbuf < 64 ? 64 : rxbuf;
    buf_ = (uint8_t *)malloc(cap_);
    if (!buf_) cap_ = 0;
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    s_open[chip_] |= 1 << ch_;
  }
  ~ScPort() override {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    s_open[chip_] &= ~(1 << ch_);
    free(buf_);
  }
  int available() override {
    poll();
    return (int)cnt_;
  }
  int read() override {
    if (!cnt_) poll();
    if (!cnt_) return -1;
    uint8_t c = buf_[tail_];
    tail_ = (tail_ + 1) % cap_;
    cnt_--;
    return c;
  }
  int peek() override {
    if (!cnt_) poll();
    return cnt_ ? buf_[tail_] : -1;
  }
  size_t write(const uint8_t *d, size_t n) override {
    ensure();
    if (!ready_) return 0;
    size_t done = 0;
    uint32_t t0 = millis();
    while (done < n && millis() - t0 < 500) {
      std::lock_guard<std::recursive_mutex> l(s_mtx);
      uint8_t space = 0;
      if (!rd(addr_, ch_, R_TXLVL, space)) break;
      if (!space) {
        delay(1);
        continue;
      }
      uint8_t b[33];
      size_t k = n - done;
      if (k > space) k = space;
      if (k > sizeof(b) - 1) k = sizeof(b) - 1;
      b[0] = sub(R_THR, ch_);
      memcpy(b + 1, d + done, k);
      if (!sat_sens_i2c_write(addr_, b, k + 1)) break;
      done += k;
    }
    return done;
  }
  // wartet, bis Sende-FIFO und Schieberegister leer sind (wichtig fuer RS485: erst dann DE abschalten)
  void flush() override {
    if (!ready_) return;
    uint32_t t0 = millis();
    while (millis() - t0 < 300) {
      uint8_t lsr = 0;
      {
        std::lock_guard<std::recursive_mutex> l(s_mtx);
        if (!rd(addr_, ch_, R_LSR, lsr)) return;
      }
      if (lsr & 0x40) return;
      delay(1);
    }
  }
  void setBaud(uint32_t baud) override {
    baud_ = baud;
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    if (ready_) ready_ = chan_init(addr_, hz_, ch_, baud_);
    head_ = tail_ = cnt_ = 0;
  }
};
#endif
}  // namespace

SerPort *serport_open(int uart, int rx, int tx, uint32_t baud, size_t rxbuf, std::string *err) {
  if (!serport_is_ext(uart)) {
    if (uart < 0 || uart >= SOC_UART_HP_NUM) {
      if (err) *err = tr("Ungültige Schnittstelle");
      return nullptr;
    }
    return new HwPort(uart, rx, tx, baud, rxbuf);
  }
#if WITH_SC16
  if (!serport_ext_ok(uart)) {
    if (err) *err = tr("Diesen SC16IS752 unter „Sensoren am Kabel“ einrichten");
    return nullptr;
  }
  if (baud > SERPORT_EXT_MAX_BAUD) {
    if (err) *err = tr("Für diese Geschwindigkeit ist der SC16IS752 zu langsam (bis 38400 Baud)");
    return nullptr;
  }
  int n = uart - SERPORT_EXT;
  return new ScPort(n / 2, n % 2, baud, rxbuf);
#else
  if (err) *err = tr("Ungültige Schnittstelle");
  return nullptr;
#endif
}

bool serport_ext_ok(int uart) {
#if WITH_SC16
  if (uart < SERPORT_EXT || uart >= SERPORT_EXT + 2 * SC16_MAX) return false;
  uint8_t a = 0;
  uint32_t hz = 0;
  return sat_sens_sc16((uart - SERPORT_EXT) / 2, &a, &hz);
#else
  (void)uart;
  return false;
#endif
}

std::string serport_name(int uart) {
  std::string s = "UART" + std::to_string(uart);
  if (serport_is_ext(uart)) {
    int n = uart - SERPORT_EXT;
    s += " (SC16IS752 " + std::to_string(n / 2 + 1) + ", " + tr("Kanal") + " " + (n % 2 ? "B" : "A") + ")";
  }
  return s;
}

std::vector<int> serport_ext_list() {
  std::vector<int> v;
#if WITH_SC16
  for (int c = 0; c < SC16_MAX; c++) {
    uint8_t a = 0;
    uint32_t hz = 0;
    if (!sat_sens_sc16(c, &a, &hz)) continue;
    v.push_back(SERPORT_EXT + 2 * c);
    v.push_back(SERPORT_EXT + 2 * c + 1);
  }
#endif
  return v;
}

std::string sc16_status(int chip) {
#if WITH_SC16
  uint8_t a = 0;
  uint32_t hz = 0;
  if (!sat_sens_sc16(chip, &a, &hz)) return "";
  char hex[8];
  snprintf(hex, sizeof(hex), "0x%02x", a);
  bool ok;
  {
    std::lock_guard<std::recursive_mutex> l(s_mtx);
    ok = probe(a);
  }
  std::string u = "UART " + std::to_string(SERPORT_EXT + 2 * chip) + "/" + std::to_string(SERPORT_EXT + 2 * chip + 1);
  if (!ok) return std::string(tr("antwortet nicht")) + " (" + tr("Adresse") + " " + hex + ")";
  return std::string(tr("gefunden")) + " – " + u;
#else
  (void)chip;
  return "";
#endif
}
