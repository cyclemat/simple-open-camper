// Serielle Schnittstellen fuer Module – siehe serport.h
#include "serport.h"
#include <HardwareSerial.h>
#include "esp32-hal-log.h"   // log_w: welches Modul ueber welche Schnittstelle laeuft
#include <mutex>
#include "driver/uart.h"
#include "i18n/i18n.h"
#if WITH_SOFTUART
#include "driver/rmt_rx.h"
#include "driver/rmt_tx.h"
#include "driver/gpio.h"
#include "esp_heap_caps.h"
#endif

namespace {
class HwPort : public SerPort {
  HardwareSerial ser_;
  int uart_;

 public:
  HwPort(int uart, int rx, int tx, uint32_t baud, size_t rxbuf) : ser_(uart), uart_(uart) {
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
  bool setParity(char p) override {
    uart_parity_t m = p == 'E' ? UART_PARITY_EVEN : p == 'O' ? UART_PARITY_ODD : UART_PARITY_DISABLE;
    if (uart_set_parity((uart_port_t)uart_, m) != ESP_OK) return false;
    // Paritaetsfehler (z. B. Kennungen in 8O1, waehrend 8E1 eingestellt ist) nicht als Ereignis melden – die Bytes
    // bleiben trotzdem im Puffer, das Protokoll prueft selbst
#ifdef UART_INTR_PARITY_ERR
    if (m != UART_PARITY_DISABLE) uart_disable_intr_mask((uart_port_t)uart_, UART_INTR_PARITY_ERR);
#else
    if (m != UART_PARITY_DISABLE) uart_disable_intr_mask((uart_port_t)uart_, 1u << 2);   // PARITY_ERR_INT (alle ESP32)
#endif
    return true;
  }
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

#if WITH_SOFTUART
// ---------------------------------------------------------------- Software-UART ueber RMT
// Empfang: der RMT-Kanal misst die Dauer jedes Pegels (1 MHz = 1 µs je Takt). Im Ping-Pong-Betrieb (en_partial_rx)
// meldet der Treiber die Messwerte stueckweise; der Rueckruf (Interrupt) zerlegt sie gleich in Bits/Bytes und legt die
// Bytes in den Ringpuffer. Ende eines Empfangs = Leitung laenger als 12 Bit-Zeiten in Ruhe (high) -> sofort neu starten.
// Senden: jedes Byte wird zu 5 RMT-Symbolen (10 Bit: Start, 8 Daten LSB zuerst, Stopp), write() wartet bis gesendet.

const uint32_t SU_RES_HZ = 1000000;   // 1 µs je Takt (laengster Pegel 32767 µs -> reicht bis 1000 Baud)
const size_t SU_RX_SYMS = 48;         // Speicher je Kanal (SOC_RMT_MEM_WORDS_PER_CHANNEL)

struct SoftStat {   // fuer den Befehl "softuart" (bleibt nach dem Schliessen stehen)
  bool open = false;
  int8_t rx = -1, tx = -1;
  uint32_t baud = 0, bytes_in = 0, bytes_out = 0, frame_err = 0, overflow = 0, restarts = 0;
  std::string err;
};
SoftStat s_soft[SOFTUART_MAX];
bool s_soft_busy[SOFTUART_MAX];

class SoftPort : public SerPort {
  int slot_;
  int rx_, tx_;
  uint32_t baud_ = 9600;
  uint32_t bit_x16_ = 0;   // Bit-Dauer in 1/16 µs
  rmt_channel_handle_t rxc_ = nullptr, txc_ = nullptr;
  rmt_encoder_handle_t enc_ = nullptr;
  rmt_symbol_word_t *rxbuf_ = nullptr;
  rmt_receive_config_t rcfg_ = {};
  volatile bool rx_run_ = false;
  // Ringpuffer: der Interrupt schreibt (head), das Modul liest (tail)
  uint8_t *buf_ = nullptr;
  size_t cap_ = 0;
  volatile size_t head_ = 0, tail_ = 0;
  // Zerleger (nur im Interrupt bzw. bei gestopptem Empfang benutzt)
  bool in_frame_ = false;
  uint8_t bitpos_ = 0, byte_ = 0;

  void push(uint8_t c) {
    size_t h = head_, n = (h + 1) % cap_;
    if (n == tail_) {
      s_soft[slot_].overflow++;
      return;
    }
    buf_[h] = c;
    head_ = n;
    s_soft[slot_].bytes_in++;
  }
  // n Bit-Zeiten mit Pegel lv; n < 0 = Leitung bleibt so (Ende des Empfangs)
  void bits(int lv, int n) {
    bool forever = n < 0;
    if (forever) n = 11;
    while (n > 0) {
      if (!in_frame_) {
        if (lv) return;   // Ruhe (high)
        in_frame_ = true;   // Startbit
        bitpos_ = 1;
        byte_ = 0;
        n--;
      } else if (bitpos_ <= 8) {
        int k = 9 - bitpos_;
        if (k > n) k = n;
        if (lv)
          for (int i = 0; i < k; i++) byte_ |= (uint8_t)(1u << (bitpos_ - 1 + i));
        bitpos_ += k;
        n -= k;
      } else {   // Stoppbit
        in_frame_ = false;
        if (lv) {
          push(byte_);
          n--;
        } else {
          s_soft[slot_].frame_err++;   // kein Stoppbit: verwerfen, low gilt als neues Startbit
        }
      }
    }
    if (forever) in_frame_ = false;
  }
  void level(int lv, uint32_t dur) {
    if (!dur) {
      bits(lv, -1);
      return;
    }
    int n = (int)((dur * 32 + bit_x16_) / (2 * bit_x16_));   // auf ganze Bits gerundet
    if (n > 0) bits(lv, n);
  }
  static bool on_rx(rmt_channel_handle_t ch, const rmt_rx_done_event_data_t *e, void *ctx) {
    SoftPort *p = (SoftPort *)ctx;
    for (size_t i = 0; i < e->num_symbols; i++) {
      const rmt_symbol_word_t &s = e->received_symbols[i];
      p->level(s.level0, s.duration0);
      if (!s.duration0) break;
      p->level(s.level1, s.duration1);
      if (!s.duration1) break;
    }
    if (e->flags.is_last) {
      p->in_frame_ = false;
      p->rx_run_ = rmt_receive(ch, p->rxbuf_, SU_RX_SYMS * sizeof(rmt_symbol_word_t), &p->rcfg_) == ESP_OK;
    }
    return false;
  }
  void timing() {
    bit_x16_ = (16u * SU_RES_HZ + baud_ / 2) / baud_;
    rcfg_ = {};
    rcfg_.signal_range_min_ns = 1000;                                       // Stoerspitzen unter 1 µs
    uint64_t idle = 12ull * 1000000000ull / baud_;                          // 12 Bit Ruhe = Ende
    if (idle > 32000000ull) idle = 32000000ull;
    rcfg_.signal_range_max_ns = (uint32_t)idle;
    rcfg_.flags.en_partial_rx = 1;
  }
  void rx_start() {
    if (!rxc_ || rx_run_) return;
    in_frame_ = false;
    rx_run_ = rmt_receive(rxc_, rxbuf_, SU_RX_SYMS * sizeof(rmt_symbol_word_t), &rcfg_) == ESP_OK;
    if (rx_run_) s_soft[slot_].restarts++;
  }

 public:
  bool ok = false;
  std::string err;

  SoftPort(int slot, int rx, int tx, uint32_t baud, size_t rxbuf) : slot_(slot), rx_(rx), tx_(tx), baud_(baud ? baud : 9600) {
    timing();
    SoftStat &st = s_soft[slot_];
    st = SoftStat();
    st.rx = (int8_t)rx;
    st.tx = (int8_t)tx;
    st.baud = baud_;
    if (rx >= 0) {
      cap_ = rxbuf < 64 ? 64 : rxbuf;
      buf_ = (uint8_t *)heap_caps_malloc(cap_, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      if (!buf_) buf_ = (uint8_t *)malloc(cap_);
      rxbuf_ = (rmt_symbol_word_t *)heap_caps_malloc(SU_RX_SYMS * sizeof(rmt_symbol_word_t), MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
      if (!buf_ || !rxbuf_) {
        err = tr("Zu wenig Speicher");
        return;
      }
      rmt_rx_channel_config_t c = {};
      c.gpio_num = (gpio_num_t)rx;
      c.clk_src = RMT_CLK_SRC_DEFAULT;
      c.resolution_hz = SU_RES_HZ;
      c.mem_block_symbols = SU_RX_SYMS;
      if (rmt_new_rx_channel(&c, &rxc_) != ESP_OK) {
        rxc_ = nullptr;
        err = tr("Kein freier RMT-Kanal für den Software-UART");
        return;
      }
      gpio_pullup_en((gpio_num_t)rx);   // offene Leitung = Ruhe statt Rauschen
      rmt_rx_event_callbacks_t cb = {};
      cb.on_recv_done = on_rx;
      rmt_rx_register_event_callbacks(rxc_, &cb, this);
      rmt_enable(rxc_);
      rx_start();
    }
    if (tx >= 0) {
      rmt_tx_channel_config_t c = {};
      c.gpio_num = (gpio_num_t)tx;
      c.clk_src = RMT_CLK_SRC_DEFAULT;
      c.resolution_hz = SU_RES_HZ;
      c.mem_block_symbols = 48;
      c.trans_queue_depth = 2;
      rmt_copy_encoder_config_t ec = {};
      if (rmt_new_tx_channel(&c, &txc_) != ESP_OK) {
        txc_ = nullptr;
        err = tr("Kein freier RMT-Kanal für den Software-UART");
        return;
      }
      if (rmt_new_copy_encoder(&ec, &enc_) != ESP_OK) {
        enc_ = nullptr;
        err = tr("Zu wenig Speicher");
        return;
      }
      rmt_enable(txc_);
      // Leitung auf Ruhe (high) bringen: ein Symbol high, danach bleibt der Pegel high (eot_level)
      rmt_symbol_word_t idle = {};
      idle.level0 = 1;
      idle.duration0 = 100;
      idle.level1 = 1;
      idle.duration1 = 100;
      rmt_transmit_config_t tc = {};
      tc.flags.eot_level = 1;
      rmt_transmit(txc_, enc_, &idle, sizeof(idle), &tc);
      rmt_tx_wait_all_done(txc_, 50);
    }
    ok = true;
    st.open = true;
  }
  ~SoftPort() override {
    if (rxc_) {
      rmt_disable(rxc_);
      rmt_del_channel(rxc_);
    }
    if (txc_) {
      rmt_tx_wait_all_done(txc_, 200);
      rmt_disable(txc_);
      rmt_del_channel(txc_);
    }
    if (enc_) rmt_del_encoder(enc_);
    if (rx_ >= 0) gpio_pullup_dis((gpio_num_t)rx_);
    heap_caps_free(rxbuf_);
    heap_caps_free(buf_);
    s_soft[slot_].open = false;
    s_soft_busy[slot_] = false;
  }
  int available() override {
    if (!rx_run_) rx_start();   // falls der Neustart im Interrupt nicht ging
    if (!cap_) return 0;
    return (int)((head_ + cap_ - tail_) % cap_);
  }
  int read() override {
    if (!cap_ || tail_ == head_) {
      if (!rx_run_) rx_start();
      return -1;
    }
    uint8_t c = buf_[tail_];
    tail_ = (tail_ + 1) % cap_;
    return c;
  }
  int peek() override { return (!cap_ || tail_ == head_) ? -1 : buf_[tail_]; }
  size_t write(const uint8_t *d, size_t n) override {
    if (!txc_ || !enc_ || !n) return 0;
    const size_t CH = 32;   // Bytes je Sendeauftrag
    rmt_symbol_word_t *sym = (rmt_symbol_word_t *)malloc(CH * 5 * sizeof(rmt_symbol_word_t));
    if (!sym) return 0;
    rmt_transmit_config_t tc = {};
    tc.flags.eot_level = 1;
    size_t done = 0;
    while (done < n) {
      size_t k = n - done;
      if (k > CH) k = CH;
      for (size_t j = 0; j < k; j++) {
        uint16_t frame = (uint16_t)(0x200 | ((uint16_t)d[done + j] << 1));   // Start 0, 8 Daten, Stopp 1
        uint32_t t0 = 0;
        for (int b = 0; b < 10; b += 2) {
          // Bitgrenzen auf ganze µs gerundet, Fehler laeuft nicht auf
          uint32_t t1 = ((uint32_t)(b + 1) * bit_x16_ + 8) / 16, t2 = ((uint32_t)(b + 2) * bit_x16_ + 8) / 16;
          rmt_symbol_word_t &s = sym[j * 5 + b / 2];
          s.level0 = (frame >> b) & 1;
          s.duration0 = t1 - t0;
          s.level1 = (frame >> (b + 1)) & 1;
          s.duration1 = t2 - t1;
          t0 = t2;
        }
      }
      if (rmt_transmit(txc_, enc_, sym, k * 5 * sizeof(rmt_symbol_word_t), &tc) != ESP_OK) break;
      int ms = (int)(k * 10 * 1000 / baud_) + 50;
      if (rmt_tx_wait_all_done(txc_, ms) != ESP_OK) break;   // Puffer erst nach dem Senden freigeben
      done += k;
    }
    free(sym);
    s_soft[slot_].bytes_out += done;
    return done;
  }
  void flush() override {
    if (txc_) rmt_tx_wait_all_done(txc_, 300);
  }
  void setBaud(uint32_t baud) override {
    if (!baud || baud == baud_) return;
    baud_ = baud;
    s_soft[slot_].baud = baud;
    if (rxc_) {
      rmt_disable(rxc_);
      rx_run_ = false;
    }
    timing();
    head_ = tail_ = 0;
    if (rxc_) {
      rmt_enable(rxc_);
      rx_start();
    }
  }
  int slot() const { return slot_; }
};
#endif
}  // namespace

static SerPort *open_raw(int uart, int rx, int tx, uint32_t baud, size_t rxbuf, std::string *err);

// Mit Modulname eine Zeile ins Log: welches Modul ueber welche Schnittstelle laeuft (Nutzerwunsch 2026-12-26)
SerPort *serport_open(int uart, int rx, int tx, uint32_t baud, size_t rxbuf, std::string *err, const char *who) {
  std::string e;
  SerPort *p = open_raw(uart, rx, tx, baud, rxbuf, &e);
  if (err) *err = e;
  if (who) {
    std::string txs = tx >= 0 ? "TX " + std::to_string(tx) : std::string("nur lesen");
    if (p) log_w("%s: %s, RX %d, %s, %lu Baud", who, serport_name(uart).c_str(), rx, txs.c_str(), (unsigned long)baud);
    else log_w("%s: %s (RX %d, %s) – %s", who, serport_name(uart).c_str(), rx, txs.c_str(), e.c_str());
  }
  return p;
}

static SerPort *open_raw(int uart, int rx, int tx, uint32_t baud, size_t rxbuf, std::string *err) {
  if (serport_is_soft(uart)) {
#if WITH_SOFTUART
    int slot = uart - SERPORT_SOFT;
    if (baud > SERPORT_SOFT_MAX_BAUD) {
      if (err) *err = serport_baud_err(uart);
      return nullptr;
    }
    if (rx < 0 && tx < 0) {
      if (err) *err = tr("RX-Pin einstellen");
      return nullptr;
    }
    if (s_soft_busy[slot]) {
      if (err) *err = tr("Dieser Software-UART ist schon belegt");
      return nullptr;
    }
    s_soft_busy[slot] = true;
    SoftPort *p = new SoftPort(slot, rx, tx, baud, rxbuf);
    if (!p->ok) {
      std::string e = p->err;
      s_soft[slot].err = e;
      delete p;   // gibt auch den Platz frei
      if (err) *err = e;
      return nullptr;
    }
    return p;
#else
    if (err) *err = tr("Ungültige Schnittstelle");
    return nullptr;
#endif
  }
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
  if (serport_is_soft(uart)) return serport_soft_ok(uart);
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
  if (serport_is_soft(uart)) {
    s += " (" + std::string(tr("Software-UART")) + " " + std::to_string(uart - SERPORT_SOFT + 1) + ")";
  } else if (serport_is_ext(uart)) {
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
#if WITH_SOFTUART
  for (int k = 0; k < SOFTUART_MAX; k++) v.push_back(SERPORT_SOFT + k);
#endif
  return v;
}

std::string serport_baud_err(int uart) {
  if (serport_is_soft(uart)) return tr("Für diese Geschwindigkeit ist der Software-UART zu langsam (bis 19200 Baud)");
  return tr("Für diese Geschwindigkeit ist der SC16IS752 zu langsam (bis 38400 Baud)");
}

void softuart_debug() {
#if WITH_SOFTUART
  log_printf("Software-UARTs (RMT, UART %d..%d, bis %d Baud):\n", SERPORT_SOFT, SERPORT_LAST, SERPORT_SOFT_MAX_BAUD);
  for (int k = 0; k < SOFTUART_MAX; k++) {
    const SoftStat &st = s_soft[k];
    if (!st.open && !st.baud && st.err.empty()) {
      log_printf("  UART%d: nie benutzt\n", SERPORT_SOFT + k);
      continue;
    }
    log_printf("  UART%d: %s, RX %d TX %d, %lu Baud, empfangen %lu, gesendet %lu, Rahmenfehler %lu, Ueberlauf %lu, Neustarts %lu%s%s\n",
               SERPORT_SOFT + k, st.open ? "offen" : "zu", st.rx, st.tx, (unsigned long)st.baud, (unsigned long)st.bytes_in,
               (unsigned long)st.bytes_out, (unsigned long)st.frame_err, (unsigned long)st.overflow, (unsigned long)st.restarts,
               st.err.empty() ? "" : ", Fehler: ", st.err.c_str());
  }
#else
  log_printf("Software-UART gibt es auf diesem Chip nicht\n");
#endif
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
