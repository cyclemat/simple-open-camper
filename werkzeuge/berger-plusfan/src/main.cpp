// Funk-Sniffer fuer den nice!nano (nRF52840). Empfaengt; sendet NUR auf Befehl 'txgo' (Wiederholungstest).
// Ziel: Fernbedienung Berger Plus Fan (FCC 2BNB6-PLUSFAN-RC, GFSK, 16 Kanaele 2402..2480 MHz) verstehen.
//
// Befehle ueber USB-Seriell (115200, Zeilenende \n):
//   help                      diese Hilfe
//   scan [schwelle]           Signalstaerke der 16 FB-Kanaele laufend messen (Standard -75 dBm), Ausgabe nur bei Treffer
//   scanall [schwelle]        alle Kanaele 2400..2483 MHz
//   sniff <MHz> [1|2|250]     Rohpakete auf einer Frequenz (Datenrate 1/2 Mbit, 250 kbit)
//   hop [1|2|250] [ms]        Rohpakete, reihum ueber die 16 FB-Kanaele (Verweildauer ms, Standard 30)
//   preset <0..7>             Adressmuster fuer den Mitschnitt ohne bekannte Adresse (Standard 0)
//   addr <hex> [big|little]   feste Adresse 3..5 Byte (z. B. wenn aus dem Mitschnitt bekannt), Bytes wie auf der Luft
//   rssi <dBm>                Pakete schwaecher als das verwerfen (Standard -80)
//   len <n>                   Bytes je Rohpaket (Standard 32, max 250)
//   txclr / txadd <hex>       Sendeliste leeren / Rohpaket anhaengen (Bytes nach dem Adressmuster, wie empfangen)
//   txgo <sek> [MHz|hop]      Sendeliste reihum senden (max 10 s), hop = 14 FB-Kanaele je 64 ms; 'stop' bricht ab
//   txpow <dBm>               Sendeleistung -20..8 (Standard 0)
//   stop                      anhalten
//
// Panel-Anschluss (UART, 115200 8N1, 3,3 V): TX = P0.06, RX = P0.08, dazu GND.
// Das Panel schickt dieselben Befehle; Antworten auf UART-Befehle kommen zurueck.
//
// Rohpakete: "P <ms> <MHz> <rate> <dBm> <hex>" – die Bytes direkt nach dem Adressmuster, ohne Pruefsumme,
// ohne Entwuerfelung. Auswertung am PC.
#include <Arduino.h>
#include <Adafruit_TinyUSB.h>   // USB-Seriell (PlatformIO bindet die Bibliothek sonst nicht ein)
#include <stdarg.h>

namespace {

const uint8_t FB_CH[16] = {2, 9, 13, 17, 22, 26, 30, 35, 40, 45, 50, 55, 60, 65, 70, 80};   // MHz ueber 2400

enum Mode { M_IDLE, M_SCAN, M_SCANALL, M_SNIFF, M_HOP, M_TX };
Mode s_mode = M_IDLE;
int s_thresh = -75;
int s_min_rssi = -80;
int s_len = 32;
int s_rate = 2;        // 1, 2, 250
int s_freq = 2;        // MHz ueber 2400 (sniff)
int s_dwell = 30;
int s_hop_i = 0;
uint32_t s_hop_t = 0;
uint8_t s_buf[256];
// Sendeliste (nur fuer den Wiederholungstest)
const int TX_MAX = 12;
uint8_t s_tx[TX_MAX][252];
uint8_t s_tx_len[TX_MAX];
int s_tx_n = 0;
int s_tx_pow = 0;
int s_tx_i = 0, s_tx_ch = 0, s_tx_freq = 40;
bool s_tx_hop = true;
uint32_t s_tx_end = 0, s_tx_hopt = 0, s_tx_sent = 0;
// Kanaele, auf denen die FB sendet (2409..2470 MHz)
const uint8_t TX_CH[14] = {9, 13, 17, 22, 26, 30, 35, 40, 45, 50, 55, 60, 65, 70};
uint32_t s_pkts = 0;

// Adressmuster: base (oberste Bytes gelten), prefix, BALEN, Endian
struct Preset {
  const char *name;
  uint32_t base;
  uint8_t prefix;
  uint8_t balen;
  bool big;
};
// Mitschnitt ohne bekannte Adresse (Goodspeed-Trick): kurze Adresse aus Praeambel-/Rauschmustern, danach folgen
// Adresse + Nutzdaten des Senders als Rohbytes. Mehrere Varianten, weil Bit-/Bytereihenfolge der FB unbekannt ist.
const Preset PRESETS[] = {
    {"00 AA big", 0xAA000000, 0x00, 1, true},  {"00 55 big", 0x55000000, 0x00, 1, true},
    {"AA 00 big", 0x00000000, 0xAA, 1, true},  {"55 00 big", 0x00000000, 0x55, 1, true},
    {"00 AA little", 0xAA000000, 0x00, 1, false}, {"00 55 little", 0x55000000, 0x00, 1, false},
    {"AA AA AA big", 0xAAAA0000, 0xAA, 2, true}, {"55 55 55 big", 0x55550000, 0x55, 2, true},
};
const int N_PRESETS = sizeof(PRESETS) / sizeof(PRESETS[0]);
Preset s_addr = PRESETS[0];
char s_addr_name[40] = "00 AA big";

String s_line;

// ----------------------------------------------------------------------------
// Zweite serielle Schnittstelle (UART) fuer das Panel. Dieselben Befehle wie
// ueber USB; Antworten auf UART-Befehle gehen auch ueber die UART zurueck.
// Second UART for the panel: same commands as over USB.
//   Pin TX = P0.06  -> an RX des Panels / to panel RX
//   Pin RX = P0.08  <- an TX des Panels / from panel TX
//   dazu GND verbinden. 115200 8N1, 3,3 V.
#ifndef PANEL_UART_TX
#define PANEL_UART_TX 6   // P0.06
#endif
#ifndef PANEL_UART_RX
#define PANEL_UART_RX 8   // P0.08
#endif
volatile uint8_t s_urx = 0;
volatile uint8_t s_utx = 0;
String s_uline;
bool s_from_uart = false;   // kam der letzte Befehl ueber die UART? steuert, wohin Antworten gehen

void panel_uart_begin() {
  NRF_P0->DIRSET = 1u << PANEL_UART_TX;
  NRF_P0->OUTSET = 1u << PANEL_UART_TX;   // Ruhepegel high
  NRF_UARTE1->CONFIG = 0;                 // 8N1, keine Flusskontrolle
  NRF_UARTE1->BAUDRATE = UARTE_BAUDRATE_BAUDRATE_Baud115200;
  NRF_UARTE1->PSEL.TXD = PANEL_UART_TX;   // Port 0
  NRF_UARTE1->PSEL.RXD = PANEL_UART_RX;
  NRF_UARTE1->ENABLE = (UARTE_ENABLE_ENABLE_Enabled << UARTE_ENABLE_ENABLE_Pos);
  NRF_UARTE1->RXD.PTR = (uint32_t)&s_urx;
  NRF_UARTE1->RXD.MAXCNT = 1;
  NRF_UARTE1->SHORTS = UARTE_SHORTS_ENDRX_STARTRX_Msk;   // nach jedem Byte wieder empfangen
  NRF_UARTE1->EVENTS_ENDRX = 0;
  NRF_UARTE1->TASKS_STARTRX = 1;
}

void panel_tx(uint8_t c) {
  s_utx = c;
  NRF_UARTE1->TXD.PTR = (uint32_t)&s_utx;
  NRF_UARTE1->TXD.MAXCNT = 1;
  NRF_UARTE1->EVENTS_ENDTX = 0;
  NRF_UARTE1->TASKS_STARTTX = 1;
  uint32_t t = micros();
  while (!NRF_UARTE1->EVENTS_ENDTX && micros() - t < 2000) {
  }
  NRF_UARTE1->EVENTS_ENDTX = 0;
  NRF_UARTE1->TASKS_STOPTX = 1;
}

int panel_rx() {   // -1 wenn kein Byte da
  if (!NRF_UARTE1->EVENTS_ENDRX) return -1;
  NRF_UARTE1->EVENTS_ENDRX = 0;
  return s_urx;
}

// Ausgabe-Verteiler: immer USB, zusaetzlich UART, wenn der Befehl von dort kam.
class Tee : public Print {
 public:
  size_t write(uint8_t c) override {
    Serial.write(c);
    if (s_from_uart) panel_tx(c);
    return 1;
  }
  size_t write(const uint8_t *b, size_t n) override {
    for (size_t i = 0; i < n; i++) write(b[i]);
    return n;
  }
  int printf(const char *fmt, ...) {
    char buf[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);
    write((const uint8_t *)buf, n < (int)sizeof(buf) ? n : (int)sizeof(buf) - 1);
    return n;
  }
} OUT;

void led(bool on) {
  // nice!nano: blaue LED an P0.15
  if (on) NRF_P0->OUTSET = 1u << 15;
  else NRF_P0->OUTCLR = 1u << 15;
}

void hfclk() {
  if (NRF_CLOCK->HFCLKSTAT & CLOCK_HFCLKSTAT_STATE_Msk) return;
  NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
  NRF_CLOCK->TASKS_HFCLKSTART = 1;
  while (!NRF_CLOCK->EVENTS_HFCLKSTARTED) {
  }
}

void radio_off() {
  NRF_RADIO->SHORTS = 0;
  NRF_RADIO->EVENTS_DISABLED = 0;
  NRF_RADIO->TASKS_DISABLE = 1;
  uint32_t t = micros();
  while (!NRF_RADIO->EVENTS_DISABLED && micros() - t < 2000) {
  }
  NRF_RADIO->EVENTS_DISABLED = 0;
}

uint32_t rate_mode(int r) {
  if (r == 1) return RADIO_MODE_MODE_Nrf_1Mbit;
  if (r == 250) return 2;   // Nrf_250Kbit (beim nRF52840 nicht mehr dokumentiert, geht meist noch)
  return RADIO_MODE_MODE_Nrf_2Mbit;
}

void radio_common(int rate) {
  radio_off();
  NRF_RADIO->POWER = 1;
  NRF_RADIO->MODE = rate_mode(rate);
  NRF_RADIO->MODECNF0 = RADIO_MODECNF0_RU_Fast << RADIO_MODECNF0_RU_Pos;
  NRF_RADIO->TXPOWER = 0;
}

// Empfang mit Adressmuster, ohne Laengenfeld, ohne CRC, ohne Whitening -> feste Anzahl Rohbytes
void radio_rx_setup(int rate, int freq) {
  radio_common(rate);
  NRF_RADIO->FREQUENCY = freq;
  NRF_RADIO->PCNF0 = (0 << RADIO_PCNF0_LFLEN_Pos) | (0 << RADIO_PCNF0_S0LEN_Pos) | (0 << RADIO_PCNF0_S1LEN_Pos) |
                     (RADIO_PCNF0_PLEN_8bit << RADIO_PCNF0_PLEN_Pos);
  NRF_RADIO->PCNF1 = ((uint32_t)s_len << RADIO_PCNF1_MAXLEN_Pos) | ((uint32_t)s_len << RADIO_PCNF1_STATLEN_Pos) |
                     ((uint32_t)s_addr.balen << RADIO_PCNF1_BALEN_Pos) |
                     ((s_addr.big ? RADIO_PCNF1_ENDIAN_Big : RADIO_PCNF1_ENDIAN_Little) << RADIO_PCNF1_ENDIAN_Pos) |
                     (RADIO_PCNF1_WHITEEN_Disabled << RADIO_PCNF1_WHITEEN_Pos);
  NRF_RADIO->BASE0 = s_addr.base;
  NRF_RADIO->PREFIX0 = s_addr.prefix;
  NRF_RADIO->RXADDRESSES = 1;
  NRF_RADIO->CRCCNF = 0;
  NRF_RADIO->PACKETPTR = (uint32_t)s_buf;
  NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk | RADIO_SHORTS_ADDRESS_RSSISTART_Msk;
  NRF_RADIO->EVENTS_READY = 0;
  NRF_RADIO->EVENTS_END = 0;
  NRF_RADIO->EVENTS_RSSIEND = 0;
  NRF_RADIO->TASKS_RXEN = 1;
}

int rssi_at(int freq) {
  NRF_RADIO->FREQUENCY = freq;
  NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk;
  NRF_RADIO->EVENTS_READY = 0;
  NRF_RADIO->TASKS_RXEN = 1;
  uint32_t t = micros();
  while (!NRF_RADIO->EVENTS_READY && micros() - t < 500) {
  }
  delayMicroseconds(20);
  int best = -127;
  for (int k = 0; k < 4; k++) {
    NRF_RADIO->EVENTS_RSSIEND = 0;
    NRF_RADIO->TASKS_RSSISTART = 1;
    t = micros();
    while (!NRF_RADIO->EVENTS_RSSIEND && micros() - t < 100) {
    }
    int v = -(int)NRF_RADIO->RSSISAMPLE;
    if (v > best) best = v;
  }
  radio_off();
  return best;
}

void do_scan(bool all) {
  // ein Durchlauf; Ausgabe nur, wenn ein Kanal ueber der Schwelle liegt
  static int peak[84];
  int n = all ? 84 : 16;
  bool hit = false;
  for (int i = 0; i < n; i++) {
    int f = all ? i : FB_CH[i];
    peak[i] = rssi_at(f);
    if (peak[i] >= s_thresh) hit = true;
  }
  if (!hit) return;
  led(true);
  OUT.printf("S %lu", (unsigned long)millis());
  for (int i = 0; i < n; i++) {
    int f = all ? i : FB_CH[i];
    if (peak[i] >= s_thresh) OUT.printf(" %d:%d", 2400 + f, peak[i]);
  }
  OUT.println();
  led(false);
}

void poll_rx(int freq) {
  if (!NRF_RADIO->EVENTS_END) return;
  NRF_RADIO->EVENTS_END = 0;
  int rssi = NRF_RADIO->EVENTS_RSSIEND ? -(int)NRF_RADIO->RSSISAMPLE : -127;
  NRF_RADIO->EVENTS_RSSIEND = 0;
  static uint8_t copy[256];
  memcpy(copy, s_buf, s_len);
  NRF_RADIO->TASKS_START = 1;   // weiter hoeren
  if (rssi < s_min_rssi) return;
  s_pkts++;
  led(true);
  OUT.printf("P %lu %d %s %d ", (unsigned long)millis(), 2400 + freq, s_rate == 250 ? "250k" : s_rate == 1 ? "1M" : "2M",
                rssi);
  static char hx[2 * 256 + 1];
  static const char *H = "0123456789ABCDEF";
  for (int i = 0; i < s_len; i++) {
    hx[2 * i] = H[copy[i] >> 4];
    hx[2 * i + 1] = H[copy[i] & 15];
  }
  hx[2 * s_len] = 0;
  OUT.println(hx);
  led(false);
}

// Ein Rohpaket senden: Praeambel + Adressmuster (wie beim Empfang) + Bytes aus der Sendeliste, ohne CRC/Whitening
void tx_one(const uint8_t *d, int n, int freq) {
  radio_common(2);
  NRF_RADIO->TXPOWER = (uint32_t)s_tx_pow & 0xFF;
  NRF_RADIO->FREQUENCY = freq;
  NRF_RADIO->PCNF0 = (RADIO_PCNF0_PLEN_8bit << RADIO_PCNF0_PLEN_Pos);
  NRF_RADIO->PCNF1 = ((uint32_t)n << RADIO_PCNF1_MAXLEN_Pos) | ((uint32_t)n << RADIO_PCNF1_STATLEN_Pos) |
                     ((uint32_t)s_addr.balen << RADIO_PCNF1_BALEN_Pos) |
                     ((s_addr.big ? RADIO_PCNF1_ENDIAN_Big : RADIO_PCNF1_ENDIAN_Little) << RADIO_PCNF1_ENDIAN_Pos) |
                     (RADIO_PCNF1_WHITEEN_Disabled << RADIO_PCNF1_WHITEEN_Pos);
  NRF_RADIO->BASE0 = s_addr.base;
  NRF_RADIO->PREFIX0 = s_addr.prefix;
  NRF_RADIO->TXADDRESS = 0;
  NRF_RADIO->CRCCNF = 0;
  memcpy(s_buf, d, n);
  NRF_RADIO->PACKETPTR = (uint32_t)s_buf;
  NRF_RADIO->EVENTS_END = 0;
  NRF_RADIO->SHORTS = RADIO_SHORTS_READY_START_Msk;
  NRF_RADIO->TASKS_TXEN = 1;
  uint32_t t = micros();
  while (!NRF_RADIO->EVENTS_END && micros() - t < 3000) {
  }
  radio_off();
}

void tx_step() {
  if ((int32_t)(millis() - s_tx_end) >= 0) {
    s_mode = M_IDLE;
    led(false);
    OUT.printf("Senden beendet, %lu Pakete\n", (unsigned long)s_tx_sent);
    return;
  }
  if (s_tx_hop && millis() - s_tx_hopt >= 64) {
    s_tx_hopt = millis();
    s_tx_ch = (s_tx_ch + 1) % 14;
  }
  int f = s_tx_hop ? TX_CH[s_tx_ch] : s_tx_freq;
  tx_one(s_tx[s_tx_i], s_tx_len[s_tx_i], f);
  s_tx_i = (s_tx_i + 1) % s_tx_n;
  s_tx_sent++;
  delayMicroseconds(1500);   // FB: ein Paket alle ~2,5 ms
}

void help() {
  OUT.println(F("nRF52840-Sniffer. Befehle:"));
  OUT.println(F("  scan [schwelle]          16 FB-Kanaele, Signalstaerke (Standard -75 dBm)"));
  OUT.println(F("  scanall [schwelle]       alle Kanaele 2400..2483 MHz"));
  OUT.println(F("  sniff <MHz> [1|2|250]    Rohpakete auf einer Frequenz"));
  OUT.println(F("  hop [1|2|250] [ms]       Rohpakete reihum auf den 16 FB-Kanaelen"));
  OUT.println(F("  preset <0..7>            Adressmuster ohne bekannte Adresse"));
  OUT.println(F("  addr <hex> [big|little]  feste Adresse 3..5 Byte"));
  OUT.println(F("  rssi <dBm> | len <n> | stop | status"));
  OUT.println(F("  txclr | txadd <hex> | txgo <sek> [MHz|hop] | txpow <dBm>   (Senden nur auf Befehl)"));
  for (int i = 0; i < N_PRESETS; i++) OUT.printf("  preset %d = %s\n", i, PRESETS[i].name);
  OUT.println(F("  Panel-UART: TX=P0.06 RX=P0.08 GND, 115200 8N1"));
}

void status() {
  OUT.printf("Modus %d, Rate %d, Frequenz %d MHz, Adresse \"%s\" (BALEN %u), min. %d dBm, %d Byte, Pakete %lu\n",
                (int)s_mode, s_rate, 2400 + s_freq, s_addr_name, s_addr.balen, s_min_rssi, s_len,
                (unsigned long)s_pkts);
}

int parse_rate(const String &s, int def) {
  if (s == "1") return 1;
  if (s == "2") return 2;
  if (s == "250") return 250;
  return def;
}

void command(String l) {
  l.trim();
  if (!l.length()) return;
  String a[4];
  int n = 0, p = 0;
  while (n < 4 && p < (int)l.length()) {
    int q = l.indexOf(' ', p);
    if (q < 0) q = l.length();
    if (q > p) a[n++] = l.substring(p, q);
    p = q + 1;
  }
  String c = a[0];
  c.toLowerCase();
  if (c == "help" || c == "?") {
    help();
  } else if (c == "stop") {
    radio_off();
    s_mode = M_IDLE;
    OUT.println(F("angehalten"));
  } else if (c == "status") {
    status();
  } else if (c == "scan" || c == "scanall") {
    if (n > 1) s_thresh = a[1].toInt();
    radio_common(2);
    s_mode = c == "scan" ? M_SCAN : M_SCANALL;
    OUT.printf("Scan %s, Schwelle %d dBm – jetzt Tasten an der FB druecken\n", c == "scan" ? "16 FB-Kanaele" : "2400..2483 MHz",
                  s_thresh);
  } else if (c == "sniff") {
    int mhz = n > 1 ? a[1].toInt() : 2402;
    if (mhz >= 2400) mhz -= 2400;
    if (mhz < 0 || mhz > 100) {
      OUT.println(F("Frequenz 2400..2500"));
      return;
    }
    s_freq = mhz;
    s_rate = parse_rate(n > 2 ? a[2] : "", s_rate);
    radio_rx_setup(s_rate, s_freq);
    s_mode = M_SNIFF;
    status();
  } else if (c == "hop") {
    s_rate = parse_rate(n > 1 ? a[1] : "", s_rate);
    if (n > 2) s_dwell = constrain(a[2].toInt(), 2, 2000);
    s_hop_i = 0;
    s_freq = FB_CH[0];
    s_hop_t = millis();
    radio_rx_setup(s_rate, s_freq);
    s_mode = M_HOP;
    status();
  } else if (c == "preset") {
    int i = a[1].toInt();
    if (i < 0 || i >= N_PRESETS) {
      help();
      return;
    }
    s_addr = PRESETS[i];
    strncpy(s_addr_name, PRESETS[i].name, sizeof(s_addr_name) - 1);
    if (s_mode == M_SNIFF || s_mode == M_HOP) radio_rx_setup(s_rate, s_freq);
    status();
  } else if (c == "addr") {
    // Bytes wie auf der Luft (erstes Byte zuerst): erstes = Prefix, Rest = Base (oberste Bytes)
    String h = a[1];
    int nb = h.length() / 2;
    if (nb < 3 || nb > 5) {
      OUT.println(F("addr: 3..5 Byte hex, z. B. addr E7E7E7E7E7"));
      return;
    }
    uint8_t b[5];
    for (int i = 0; i < nb; i++) b[i] = strtoul(h.substring(i * 2, i * 2 + 2).c_str(), nullptr, 16);
    uint32_t base = 0;
    for (int i = 1; i < nb; i++) base |= (uint32_t)b[i] << (24 - 8 * (i - 1));
    s_addr.base = base;
    s_addr.prefix = b[0];
    s_addr.balen = nb - 1;
    String e = a[2];
    e.toLowerCase();
    s_addr.big = e != "little";
    snprintf(s_addr_name, sizeof(s_addr_name), "%s %s", h.c_str(), s_addr.big ? "big" : "little");
    if (s_mode == M_SNIFF || s_mode == M_HOP) radio_rx_setup(s_rate, s_freq);
    status();
  } else if (c == "rssi") {
    s_min_rssi = a[1].toInt();
    status();
  } else if (c == "len") {
    s_len = constrain(a[1].toInt(), 4, 250);
    if (s_mode == M_SNIFF || s_mode == M_HOP) radio_rx_setup(s_rate, s_freq);
    status();
  } else if (c == "txclr") {
    s_tx_n = 0;
    OUT.println(F("Sendeliste leer"));
  } else if (c == "txadd") {
    int nb = a[1].length() / 2;
    if (s_tx_n >= TX_MAX || nb < 1 || nb > 250) {
      OUT.println(F("txadd: Liste voll oder 1..250 Byte hex"));
      return;
    }
    for (int i = 0; i < nb; i++) s_tx[s_tx_n][i] = strtoul(a[1].substring(i * 2, i * 2 + 2).c_str(), nullptr, 16);
    s_tx_len[s_tx_n++] = nb;
    OUT.printf("Sendeliste: %d Paket(e), letztes %d Byte\n", s_tx_n, nb);
  } else if (c == "txpow") {
    int v = a[1].toInt();
    const int ok[] = {-20, -16, -12, -8, -4, 0, 2, 3, 4, 5, 6, 7, 8};
    bool good = false;
    for (int x : ok) good |= x == v;
    if (!good) {
      OUT.println(F("txpow: -20 -16 -12 -8 -4 0 2..8"));
      return;
    }
    s_tx_pow = v;
    OUT.printf("Sendeleistung %d dBm\n", s_tx_pow);
  } else if (c == "txgo") {
    if (!s_tx_n) {
      OUT.println(F("Sendeliste leer (txadd)"));
      return;
    }
    int sek = constrain(n > 1 ? a[1].toInt() : 2, 1, 10);
    String w = n > 2 ? a[2] : "hop";
    s_tx_hop = w == "hop";
    if (!s_tx_hop) {
      int mhz = w.toInt();
      if (mhz >= 2400) mhz -= 2400;
      s_tx_freq = constrain(mhz, 0, 83);
    }
    s_tx_i = 0;
    s_tx_ch = 0;
    s_tx_sent = 0;
    s_tx_hopt = millis();
    s_tx_end = millis() + sek * 1000u;
    s_mode = M_TX;
    led(true);
    OUT.printf("Sende %d Paket(e) %d s %s, %d dBm, Adresse \"%s\"\n", s_tx_n, sek, s_tx_hop ? "hop" : "fest", s_tx_pow,
                  s_addr_name);
  } else {
    OUT.println(F("unbekannt – help"));
  }
}

}  // namespace

void setup() {
  NRF_P0->DIRSET = 1u << 15;
  led(true);
  Serial.begin(115200);
  hfclk();
  panel_uart_begin();
  uint32_t t = millis();
  while (!Serial && millis() - t < 3000) delay(10);
  led(false);
  OUT.println(F("\nnRF52840-Sniffer bereit (USB + Panel-UART P0.06/P0.08) – 'help'"));
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\r') continue;
    if (ch == '\n') {
      s_from_uart = false;
      command(s_line);
      s_line = "";
    } else if (s_line.length() < 620) {
      s_line += ch;
    }
  }
  int uc;
  while ((uc = panel_rx()) >= 0) {
    char ch = (char)uc;
    if (ch == '\r') continue;
    if (ch == '\n') {
      s_from_uart = true;
      command(s_uline);
      s_from_uart = false;
      s_uline = "";
    } else if (s_uline.length() < 620) {
      s_uline += ch;
    }
  }
  switch (s_mode) {
    case M_SCAN:
      do_scan(false);
      break;
    case M_SCANALL:
      do_scan(true);
      break;
    case M_SNIFF:
      poll_rx(s_freq);
      break;
    case M_TX:
      tx_step();
      break;
    case M_HOP:
      poll_rx(s_freq);
      if (millis() - s_hop_t >= (uint32_t)s_dwell) {
        s_hop_t = millis();
        s_hop_i = (s_hop_i + 1) % 16;
        s_freq = FB_CH[s_hop_i];
        radio_rx_setup(s_rate, s_freq);
      }
      break;
    default:
      break;
  }
}
