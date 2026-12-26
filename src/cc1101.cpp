// Funkmodul CC1101 – siehe cc1101.h und docs/protokolle/cc1101.md
#include "cc1101.h"
#include "canfd.h"
#include "panel_pins.h"
#if WITH_CC1101
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <mutex>
#include "driver/gpio.h"
#include "gps.h"
#include "meshtastic.h"
#include "modem.h"
#include "lin_heat.h"
#include "cibus.h"
#include "sat/sat_sens.h"
#include "i18n/i18n.h"

namespace {

// Befehle (Strobes) und Register laut Datenblatt
const uint8_t CC_SRES = 0x30, CC_SCAL = 0x33, CC_SRX = 0x34, CC_SIDLE = 0x36, CC_SFRX = 0x3A;
const uint8_t CC_FREQ2 = 0x0D, CC_FREQ1 = 0x0E, CC_FREQ0 = 0x0F;
const uint8_t CC_PARTNUM = 0x30, CC_VERSION = 0x31, CC_RSSI = 0x34, CC_MARCSTATE = 0x35;
const uint8_t CC_READ = 0x80, CC_BURST = 0x40;
const uint32_t XOSC_KHZ = 26000;   // Quarz der ueblichen Module
const int RSSI_OFFSET = 74;        // Datenblatt, Tabelle „RSSI_offset“ (typisch 74 dB)

// Grundeinstellung: Empfang ASK/OOK, asynchron seriell (Daten roh am GDO0) – so arbeiten die meisten 433-MHz-Geraete
// (Funksteckdosen, Fernbedienungen, Wettersensoren). Werte nach TI SmartRF Studio, Kanalfilter ~203 kHz, ~4,8 kBaud.
const uint8_t INIT[][2] = {
  {0x00, 0x2E},   // IOCFG2: hochohmig (frei)
  {0x02, 0x0D},   // IOCFG0: serielle Empfangsdaten (asynchron)
  {0x03, 0x47},   // FIFOTHR
  {0x08, 0x32},   // PKTCTRL0: asynchron seriell, unendliche Laenge, kein CRC
  {0x0B, 0x06},   // FSCTRL1: ZF
  {0x10, 0x87},   // MDMCFG4: Kanalfilter 203 kHz
  {0x11, 0x93},   // MDMCFG3: Datenrate ~4,8 kBaud
  {0x12, 0x30},   // MDMCFG2: ASK/OOK, ohne Sync-Wort
  {0x13, 0x22},   // MDMCFG1
  {0x14, 0xF8},   // MDMCFG0
  {0x18, 0x18},   // MCSM0: Kalibrieren beim Wechsel aus IDLE
  {0x19, 0x16},   // FOCCFG
  {0x1B, 0x03},   // AGCCTRL2 (OOK)
  {0x1C, 0x00},   // AGCCTRL1
  {0x1D, 0x91},   // AGCCTRL0
  {0x21, 0x56},   // FREND1
  {0x22, 0x11},   // FREND0 (OOK)
  {0x23, 0xE9},   // FSCAL3
  {0x24, 0x2A},   // FSCAL2
  {0x25, 0x00},   // FSCAL1
  {0x26, 0x1F},   // FSCAL0
  {0x2C, 0x81},   // TEST2
  {0x2D, 0x35},   // TEST1
  {0x2E, 0x09},   // TEST0
};

std::recursive_mutex s_mtx;
struct Lock {
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
};

Cc1101Cfg s_cfg;
SPIClass *s_spi = nullptr;
bool s_found = false;
uint8_t s_part = 0xFF, s_ver = 0xFF;
std::string s_status;
int8_t s_isr_pin = -1;
volatile uint32_t s_edges = 0;
uint32_t s_last_edges = 0, s_last_ms = 0;

void IRAM_ATTR edge_isr() { s_edges = s_edges + 1; }

const SPISettings SPI_SET(4000000, MSBFIRST, SPI_MODE0);

bool wait_miso() {   // Chip bereit = SO geht nach CS low auf low
  uint32_t t = micros();
  while (gpio_get_level((gpio_num_t)s_cfg.miso)) {
    if (micros() - t > 20000) return false;
  }
  return true;
}
uint8_t xfer_hdr(uint8_t hdr, uint8_t val, bool *ok = nullptr) {
  s_spi->beginTransaction(SPI_SET);
  digitalWrite(s_cfg.cs, LOW);
  bool r = wait_miso();
  s_spi->transfer(hdr);
  uint8_t v = s_spi->transfer(val);
  digitalWrite(s_cfg.cs, HIGH);
  s_spi->endTransaction();
  if (ok) *ok = r;
  return v;
}
void strobe(uint8_t s) {
  s_spi->beginTransaction(SPI_SET);
  digitalWrite(s_cfg.cs, LOW);
  wait_miso();
  s_spi->transfer(s);
  digitalWrite(s_cfg.cs, HIGH);
  s_spi->endTransaction();
}
void wr(uint8_t reg, uint8_t v) { xfer_hdr(reg, v); }
uint8_t rd(uint8_t reg) { return xfer_hdr(reg | CC_READ, 0); }
uint8_t rd_status(uint8_t reg) { return xfer_hdr(reg | CC_READ | CC_BURST, 0); }   // Statusregister nur mit Burst-Bit

bool reset_chip() {   // Einschalt-Reset von Hand (Datenblatt 19.1.2)
  digitalWrite(s_cfg.cs, HIGH);
  delayMicroseconds(30);
  digitalWrite(s_cfg.cs, LOW);
  delayMicroseconds(30);
  digitalWrite(s_cfg.cs, HIGH);
  delayMicroseconds(45);
  s_spi->beginTransaction(SPI_SET);
  digitalWrite(s_cfg.cs, LOW);
  bool ok = wait_miso();
  s_spi->transfer(CC_SRES);
  ok = ok && wait_miso();
  digitalWrite(s_cfg.cs, HIGH);
  s_spi->endTransaction();
  return ok;
}

void stop_hw() {
  if (s_isr_pin >= 0) {
    detachInterrupt(s_isr_pin);
    s_isr_pin = -1;
  }
  if (s_spi) {
    if (s_found) strobe(CC_SIDLE);
    s_spi->end();
    delete s_spi;
    s_spi = nullptr;
  }
  s_found = false;
  s_part = s_ver = 0xFF;
}

void set_freq(uint32_t khz) {
  uint32_t f = (uint32_t)(((uint64_t)khz << 16) / XOSC_KHZ);
  wr(CC_FREQ2, (f >> 16) & 0xFF);
  wr(CC_FREQ1, (f >> 8) & 0xFF);
  wr(CC_FREQ0, f & 0xFF);
}

void start_hw() {
  stop_hw();
  if (!s_cfg.on) {
    s_status = tr("aus");
    return;
  }
  pinMode(s_cfg.cs, OUTPUT);
  digitalWrite(s_cfg.cs, HIGH);
  s_spi = new SPIClass(HSPI);   // SPI3 – SPI2 gehoert SD-Karte bzw. Display
  s_spi->begin(s_cfg.sck, s_cfg.miso, s_cfg.mosi, -1);
  bool rst = reset_chip();
  s_part = rd_status(CC_PARTNUM);
  s_ver = rd_status(CC_VERSION);
  s_found = rst && s_part == 0x00 && (s_ver == 0x14 || s_ver == 0x04 || s_ver == 0x07 || s_ver == 0x17);
  if (!s_found) {
    char b[160];
    snprintf(b, sizeof b, "%s (PARTNUM 0x%02X, VERSION 0x%02X)", rst ? tr("Kein CC1101 erkannt") : tr("Modul antwortet nicht – Verdrahtung prüfen"),
             s_part, s_ver);
    s_status = b;
    s_spi->end();
    delete s_spi;
    s_spi = nullptr;
    log_w("CC1101: %s", b);
    return;
  }
  for (auto &r : INIT) wr(r[0], r[1]);
  set_freq(s_cfg.khz);
  strobe(CC_SIDLE);
  strobe(CC_SCAL);
  delay(2);
  strobe(CC_SFRX);
  strobe(CC_SRX);
  if (s_cfg.gdo0 >= 0) {
    pinMode(s_cfg.gdo0, INPUT);
    attachInterrupt(s_cfg.gdo0, edge_isr, CHANGE);
    s_isr_pin = s_cfg.gdo0;
  }
  s_last_edges = s_edges;
  s_last_ms = millis();
  s_status = tr("Empfang");
  log_i("CC1101 erkannt (VERSION 0x%02X), %lu kHz", s_ver, (unsigned long)s_cfg.khz);
}

void load() {
  Preferences p;
  if (!p.begin("cc1101", true)) return;
  s_cfg.on = p.getBool("on", false);
  s_cfg.sck = p.getChar("sck", -1);
  s_cfg.miso = p.getChar("miso", -1);
  s_cfg.mosi = p.getChar("mosi", -1);
  s_cfg.cs = p.getChar("cs", -1);
  s_cfg.gdo0 = p.getChar("g0", -1);
  s_cfg.gdo2 = p.getChar("g2", -1);
  s_cfg.khz = p.getULong("khz", 433920);
  p.end();
}
void save() {
  Preferences p;
  if (!p.begin("cc1101", false)) return;
  p.putBool("on", s_cfg.on);
  p.putChar("sck", s_cfg.sck);
  p.putChar("miso", s_cfg.miso);
  p.putChar("mosi", s_cfg.mosi);
  p.putChar("cs", s_cfg.cs);
  p.putChar("g0", s_cfg.gdo0);
  p.putChar("g2", s_cfg.gdo2);
  p.putULong("khz", s_cfg.khz);
  p.end();
}

bool band_ok(uint32_t khz) {   // Frequenzbereiche des CC1101
  return (khz >= 300000 && khz <= 348000) || (khz >= 387000 && khz <= 464000) || (khz >= 779000 && khz <= 928000);
}

}   // namespace

void cc1101_begin() {
  Lock l;
  load();
  if (s_cfg.on) start_hw();
}

Cc1101Cfg cc1101_cfg() {
  Lock l;
  return s_cfg;
}

std::string cc1101_set(const Cc1101Cfg &in) {
  Cc1101Cfg c = in;
  if (!band_ok(c.khz)) return tr("Diese Frequenz kann der CC1101 nicht (300–348, 387–464, 779–928 MHz)");
  if (c.on) {
    const int8_t need[] = {c.sck, c.miso, c.mosi, c.cs};
    for (int8_t p : need)
      if (p < 0) return tr("SCK, MISO, MOSI und CS einstellen");
    if (!GPIO_IS_VALID_OUTPUT_GPIO(c.sck) || !GPIO_IS_VALID_GPIO(c.miso) || !GPIO_IS_VALID_OUTPUT_GPIO(c.mosi) ||
        !GPIO_IS_VALID_OUTPUT_GPIO(c.cs) || (c.gdo0 >= 0 && !GPIO_IS_VALID_GPIO(c.gdo0)) ||
        (c.gdo2 >= 0 && !GPIO_IS_VALID_GPIO(c.gdo2)))
      return tr("Diese Pins gibt es nicht oder sie sind doppelt");
    const int8_t all[] = {c.sck, c.miso, c.mosi, c.cs, c.gdo0, c.gdo2};
    for (int i = 0; i < 6; i++)
      for (int j = i + 1; j < 6; j++)
        if (all[i] >= 0 && all[i] == all[j]) return tr("Diese Pins gibt es nicht oder sie sind doppelt");
    auto mine = [&](int p) {
      if (p < 0) return false;
      for (int8_t x : all)
        if (x == p) return true;
      return false;
    };
    {
      std::string e = panel_pins_io_conflict({c.sck, c.miso, c.mosi, c.cs, c.gdo0, c.gdo2});   // Schalter/Sensoren, Board
      if (!e.empty()) return e;
    }
#if WITH_CANFD
    if (canfd_cfg().on) return "Der SPI-Bus wird schon von CAN FD (MCP2518FD) genutzt – beide zusammen gehen nicht";
#endif
    GpsCfg g = gps_cfg();
    if (g.on && (mine(g.rx) || mine(g.tx))) return tr("Diese Pins nutzt schon der GPS-Empfänger");
    for (int8_t p : all)
      if (p >= 0 && (mesh_uses(-99, p, p) || modem_uses(-99, p, p))) return tr("Diese Pins nutzt schon Meshtastic bzw. das Mobilfunk-Modem");
    LinCfg lc = lin_cfg();
    if (lin_dev() != LIN_OFF && (mine(lc.rx) || mine(lc.tx) || mine(lc.en)))
      return tr("Diese Pins nutzt schon die Heizung am Kabel");
    for (int8_t p : all)
      if (p >= 0 && cibus_uses(-1, p, p)) return tr("Diese Schnittstelle oder diese Pins nutzt schon der CI-BUS (Kühlschrank)");
    std::string hit;
    sat_sens_for_pins([&](int p, const String &what, bool, bool) {
      if (hit.empty() && mine(p)) hit = what.c_str();
    });
    if (!hit.empty()) return tr("Dieser Pin ist schon belegt:") + std::string(" ") + hit;
  }
  Lock l;
  s_cfg = c;
  save();
  start_hw();
  return "";
}

Cc1101Info cc1101_info() {
  Cc1101Info i;
  Lock l;
  i.found = s_found;
  i.partnum = s_part;
  i.version = s_ver;
  i.edges = s_edges;
  i.status = s_status;
  if (s_found && s_spi) {
    i.marcstate = rd_status(CC_MARCSTATE) & 0x1F;
    if (i.marcstate != 0x0D) {   // nicht im Empfang (z. B. Ueberlauf) – wieder hinein
      strobe(CC_SIDLE);
      strobe(CC_SFRX);
      strobe(CC_SRX);
    }
    uint8_t r = rd_status(CC_RSSI);
    i.rssi = (r >= 128 ? (int)r - 256 : (int)r) / 2 - RSSI_OFFSET;
    uint32_t f = ((uint32_t)rd(CC_FREQ2) << 16) | ((uint32_t)rd(CC_FREQ1) << 8) | rd(CC_FREQ0);
    i.khz = (uint32_t)(((uint64_t)f * XOSC_KHZ) >> 16);
    uint32_t now = millis();
    if (s_cfg.gdo0 >= 0 && now - s_last_ms >= 200) {
      i.edges_s = (float)(i.edges - s_last_edges) * 1000.0f / (float)(now - s_last_ms);
      s_last_edges = i.edges;
      s_last_ms = now;
    }
  }
  return i;
}

void cc1101_debug() {
  Cc1101Cfg c = cc1101_cfg();
  Cc1101Info i = cc1101_info();
  log_printf("CC1101: %s, SCK %d MISO %d MOSI %d CS %d GDO0 %d GDO2 %d, %lu kHz\n", c.on ? "an" : "aus", c.sck, c.miso, c.mosi,
             c.cs, c.gdo0, c.gdo2, (unsigned long)c.khz);
  log_printf("  %s – PARTNUM 0x%02X VERSION 0x%02X, MARCSTATE 0x%02X, RSSI %d dBm, eingestellt %lu kHz, Flanken %lu (%.0f/s)\n",
             i.status.c_str(), i.partnum, i.version, i.marcstate, i.rssi, (unsigned long)i.khz, (unsigned long)i.edges,
             (double)i.edges_s);
  if (i.found) {
    Lock l;
    log_printf("  Register:");
    for (uint8_t r = 0; r <= 0x2E; r++) log_printf("%s%02X", r % 16 ? " " : "\n   ", rd(r));
    log_printf("\n");
  }
}

#endif   // WITH_CC1101
