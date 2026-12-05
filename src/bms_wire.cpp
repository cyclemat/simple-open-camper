// Akkus am RS485-Kabel – Rahmen bauen und auswerten, siehe bms_wire.h. Beta: an keinem Akku getestet.
#include "app_config.h"
#include "bms_wire.h"
#include <string.h>

const char *bms_wire_name(uint8_t proto) {
  switch (proto) {
    case BW_JBD: return "JBD";
    case BW_DALY: return "Daly";
    case BW_JK: return "JK-BMS";
    default: return "";
  }
}

uint32_t bms_wire_baud(uint8_t proto) { return proto == BW_JK ? 115200 : 9600; }

static uint16_t be16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t be32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

// ================================================================ JBD
size_t bw_jbd_req(uint8_t reg, uint8_t *out) {
  // DD A5 <reg> 00 <pruefsumme> 77; Pruefsumme = 0x10000 - (reg + laenge)
  uint16_t c = (uint16_t)(0x10000 - reg);
  const uint8_t r[7] = {0xDD, 0xA5, reg, 0x00, (uint8_t)(c >> 8), (uint8_t)c, 0x77};
  memcpy(out, r, 7);
  return 7;
}

// Gueltigen Antwortrahmen auf reg suchen (DD reg 00 len … sum 77). Liefert Daten und Laenge.
static const uint8_t *jbd_find(const uint8_t *b, size_t n, uint8_t reg, size_t &len) {
  for (size_t i = 0; i + 7 <= n; i++) {
    if (b[i] != 0xDD || b[i + 1] != reg || b[i + 2] != 0) continue;
    size_t l = b[i + 3];
    if (i + l + 7 > n || b[i + l + 6] != 0x77) continue;
    unsigned sum = 0;
    for (size_t k = 2; k < 4 + l; k++) sum += b[i + k];
    if (((0x10000 - sum) & 0xFFFF) != be16(b + i + 4 + l)) continue;
    len = l;
    return b + i + 4;
  }
  return nullptr;
}

bool bw_jbd_basic(const uint8_t *buf, size_t n, BmsWireVals &v) {
  size_t len = 0;
  const uint8_t *q = jbd_find(buf, n, 0x03, len);
  if (!q || len < 23) return false;
  // V u16/100, I s16/100 (+ laden), Rest u16/100 Ah, Nenn u16/100 Ah, Zyklen, Datum, Balance (2x2), Schutz u16,
  // Version, SoC, FET (Bit 0 Laden, Bit 1 Entladen), Zellen, Anzahl NTC, je NTC u16 in 0,1 K
  v.volt = be16(q) / 100.0f;
  v.amp = (int16_t)be16(q + 2) / 100.0f;
  v.rem_ah = be16(q + 4) / 100.0f;
  v.cap_ah = (int)lroundf(be16(q + 6) / 100.0f);
  v.cycles = be16(q + 8);
  v.alarms = be16(q + 16);
  v.soc = q[19] <= 100 ? q[19] : -1;
  v.chg_on = q[20] & 0x01;
  v.dis_on = q[20] & 0x02;
  int nt = q[22];
  float sum = 0;
  int cnt = 0;
  for (int t = 0; t < nt && 23 + 2 * t + 1 < (int)len; t++) {
    float c = be16(q + 23 + 2 * t) / 10.0f - 273.15f;
    if (c > -50 && c < 120) {
      sum += c;
      cnt++;
    }
  }
  if (cnt) v.temp = sum / cnt;
  return v.volt > 1 && v.volt < 100;
}

bool bw_jbd_cells(const uint8_t *buf, size_t n, BmsWireVals &v) {
  size_t len = 0;
  const uint8_t *q = jbd_find(buf, n, 0x04, len);
  if (!q || len < 2) return false;
  v.cells_mv.clear();
  for (size_t k = 0; k + 1 < len && v.cells_mv.size() < 32; k += 2) v.cells_mv.push_back(be16(q + k));
  return true;
}

// ================================================================ Daly
size_t bw_daly_req(uint8_t cmd, uint8_t *out) {
  // A5 40 <cmd> 08, 8 Fuellbytes 0xAA (helfen dem UART des Daly beim Einrasten), Summe der Bytes 0..11
  out[0] = 0xA5;
  out[1] = 0x40;   // Adresse 1 (0x3F + Nummer)
  out[2] = cmd;
  out[3] = 0x08;
  memset(out + 4, 0xAA, 8);
  uint8_t s = 0;
  for (int i = 0; i < 12; i++) s += out[i];
  out[12] = s;
  return 13;
}

int bw_daly_frames(const uint8_t *buf, size_t n, uint8_t cmd, uint8_t (*data)[8], int max) {
  int got = 0;
  for (size_t i = 0; i + 13 <= n && got < max;) {
    // Antwort: A5 01 <cmd> 08 – das Echo der eigenen Anfrage (A5 40 …) faellt hier heraus
    if (buf[i] != 0xA5 || buf[i + 1] != 0x01 || buf[i + 2] != cmd || buf[i + 3] != 0x08) {
      i++;
      continue;
    }
    uint8_t s = 0;
    for (int k = 0; k < 12; k++) s += buf[i + k];
    if (s != buf[i + 12]) {
      i++;
      continue;
    }
    memcpy(data[got++], buf + i + 4, 8);
    i += 13;
  }
  return got;
}

bool bw_daly_soc(const uint8_t *d, BmsWireVals &v) {
  // V u16/10, (Sammelspannung), Strom u16 mit Nullpunkt 30000 in 0,1 A, SoC u16/10
  // Vorzeichen wie serialbattery: Rohwert unter 30000 = Laden
  float volt = be16(d) / 10.0f, amp = ((int)be16(d + 4) - 30000) / -10.0f, soc = be16(d + 6) / 10.0f;
  if (volt < 8 || volt > 70 || fabsf(amp) >= 1000 || soc < 0 || soc > 100) return false;
  v.volt = volt;
  v.amp = amp;
  v.soc = (int)lroundf(soc);
  return true;
}

void bw_daly_temp(const uint8_t *d, BmsWireVals &v) {
  // hoechste Temperatur, Sensor, niedrigste, Sensor – je mit 40 °C Versatz
  int t = (int)d[0] - 40;
  if (t > -40 && t < 120) v.temp = t;
}

void bw_daly_fet(const uint8_t *d, BmsWireVals &v) {
  // Zustand (0 Ruhe, 1 Laden, 2 Entladen), Lade-FET, Entlade-FET, Zyklen (u8), Restkapazitaet mAh (u32)
  v.chg_on = d[1];
  v.dis_on = d[2];
  v.rem_ah = be32(d + 4) / 1000.0f;
  if (d[0] == 1 && isfinite(v.amp)) v.amp = fabsf(v.amp);
  if (d[0] == 2 && isfinite(v.amp)) v.amp = -fabsf(v.amp);
}

int bw_daly_status(const uint8_t *d, BmsWireVals &v) {
  // Zellenzahl, Temperaturfuehler, Lader, Last, Zustand, Zyklen u16
  v.cycles = be16(d + 5);
  return d[0] > 0 && d[0] <= 32 ? d[0] : 0;
}

void bw_daly_rated(const uint8_t *d, BmsWireVals &v) {
  // Nennkapazitaet mAh u32, Nenn-Zellspannung mV u32
  uint32_t c = be32(d) / 1000;
  if (c > 0 && c < 10000) v.cap_ah = (int)c;
}

void bw_daly_cells(const uint8_t (*data)[8], int frames, int count, BmsWireVals &v) {
  // je Satz: Satznummer (ab 1), drei Zellen u16 mV
  v.cells_mv.assign(count, 0);
  for (int f = 0; f < frames; f++) {
    int nr = data[f][0];
    if (nr < 1) continue;
    for (int k = 0; k < 3; k++) {
      int c = (nr - 1) * 3 + k;
      if (c < count) v.cells_mv[c] = be16(data[f] + 1 + 2 * k);
    }
  }
  for (uint16_t mv : v.cells_mv)
    if (!mv) {   // nicht alle Saetze angekommen: lieber keine Zellwerte als falsche
      v.cells_mv.clear();
      break;
    }
}

void bw_daly_alarms(const uint8_t *d, BmsWireVals &v) {
  // 7 Byte Fehlerbits (Zellspannung, Gesamtspannung, Temperatur, SoC/Strom, MOSFET, Fuehler/AFE, Sonstiges)
  v.alarms = (uint32_t)d[0] | (uint32_t)d[1] << 8 | (uint32_t)d[2] << 16 | (uint32_t)(d[3] | d[4] | d[5] | d[6]) << 24;
}

// ================================================================ JK (RS485 / GPS-Anschluss)
size_t bw_jk_req(uint8_t *out) {
  // Kopf 4E 57, Laenge 0x0013, Terminal 00000000, Befehl 06 (alles lesen), Quelle 03, Art 00, Kennung 00,
  // Satznummer 00000000, Ende 68, Pruefsumme u32 (Summe aller Bytes davor)
  static const uint8_t r[17] = {0x4E, 0x57, 0x00, 0x13, 0x00, 0x00, 0x00, 0x00, 0x06, 0x03,
                                0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x68};
  memcpy(out, r, 17);
  uint32_t s = 0;
  for (int i = 0; i < 17; i++) s += r[i];
  out[17] = (uint8_t)(s >> 24);
  out[18] = (uint8_t)(s >> 16);
  out[19] = (uint8_t)(s >> 8);
  out[20] = (uint8_t)s;
  return 21;
}

// Wert zur Kennung id suchen: steht im Fenster [off, off + len] (wie serialbattery – die Abstaende sind fest,
// die Kennung schuetzt vor Verrutschen). Liefert den Zeiger hinter die Kennung.
static const uint8_t *jk_get(const uint8_t *p, size_t n, uint8_t id, size_t off, size_t len) {
  for (size_t i = off; i <= off + len && i + 1 + len <= n; i++)
    if (p[i] == id) return p + i + 1;
  return nullptr;
}

static float jk_temp(uint16_t raw) { return raw <= 100 ? (float)raw : 100.0f - raw; }

bool bw_jk_parse(const uint8_t *buf, size_t n, BmsWireVals &v) {
  for (size_t i = 0; i + 4 <= n; i++) {
    if (buf[i] != 0x4E || buf[i + 1] != 0x57) continue;
    size_t len = be16(buf + i + 2), total = len + 2;
    if (total < 60 || i + total > n) continue;   // auch das Echo der eigenen Anfrage (21 Byte) faellt hier heraus
    const uint8_t *f = buf + i;
    if (f[total - 5] != 0x68) continue;
    uint32_t s = 0;
    for (size_t k = 0; k < total - 4; k++) s += f[k];
    if ((s & 0xFFFF) != be16(f + total - 2)) continue;
    // Nutzdaten ab Byte 10 (Art), bis vor Satznummer/Ende/Pruefsumme
    const uint8_t *p = f + 10;
    size_t pn = len - 7 > 10 ? len - 7 - 10 : 0;
    const uint8_t *x = jk_get(p, pn, 0x79, 1, 1);
    if (!x) continue;
    size_t cbc = x[0];
    if (cbc > 96 || cbc % 3) continue;
    v.cells_mv.clear();
    for (size_t c = 0; c < cbc / 3; c++) v.cells_mv.push_back(be16(x + 1 + 3 * c + 1));
    float tmax = NAN;
    if ((x = jk_get(p, pn, 0x81, cbc + 6, 2))) tmax = jk_temp(be16(x));
    if ((x = jk_get(p, pn, 0x82, cbc + 9, 2))) {
      float t = jk_temp(be16(x));
      if (!isfinite(tmax) || t > tmax) tmax = t;
    }
    if (!isfinite(tmax) && (x = jk_get(p, pn, 0x80, cbc + 3, 2))) tmax = jk_temp(be16(x));   // nur MOS-Fuehler
    if (isfinite(tmax) && tmax > -40 && tmax < 120) v.temp = tmax;
    if (!(x = jk_get(p, pn, 0x83, cbc + 12, 2))) continue;
    v.volt = be16(x) / 100.0f;
    if ((x = jk_get(p, pn, 0x84, cbc + 15, 2))) {
      uint16_t a = be16(x);   // Bit 15 = Laden, sonst Entladen (Betrag in 0,01 A)
      v.amp = a & 0x8000 ? (a & 0x7FFF) / 100.0f : -(a / 100.0f);
    }
    if ((x = jk_get(p, pn, 0x85, cbc + 18, 1)) && x[0] <= 100) v.soc = x[0];
    if ((x = jk_get(p, pn, 0x87, cbc + 22, 2))) v.cycles = be16(x);
    if ((x = jk_get(p, pn, 0x8B, cbc + 33, 2))) v.alarms = be16(x) & ~1u;   // Bit 0 = nur Hinweis "Restkapazitaet niedrig"
    if ((x = jk_get(p, pn, 0x8C, cbc + 36, 2))) {
      uint16_t st = be16(x);
      v.chg_on = st & 0x01;
      v.dis_on = st & 0x02;
    }
    if ((x = jk_get(p, pn, 0xAA, cbc + 121, 4))) {
      uint32_t c = be32(x);
      if (c > 0 && c < 10000) v.cap_ah = (int)c;
    }
    return v.volt > 1 && v.volt < 100;
  }
  return false;
}
