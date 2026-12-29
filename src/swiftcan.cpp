// Swift / Sterling Wohnwagen (Sargent EC6xx + Alde) am CAN-Bus – siehe swiftcan.h und
// docs/protokolle/swift_sargent_can.md. BETA, am Sargent EC480 von einem Nutzer getestet (Grundfunktionen).
//
// 125 kbit/s, 11-Bit-Kennungen, je 8 Byte:
//   032  0 Pumpe, 1 gewaehlte Batterie (0 Aufbau, 1 Fahrzeug), 2 Innenlicht, 3 Vorzeltlicht, 5 Motor laeuft,
//        6 Landstrom, 7 Versorgung an
//   033  0 Dimmer 1 an, 1 Dimmer 2 an, 2 Dimmer 1 %, 3 Dimmer 2 %, 6 Solar laedt Fahrzeug, 7 Solar laedt
//   04E  Byte 0 = 241: 1 Solarmodul-Spannung x0,1 V, 3 Ausgang Solarregler x0,1 V
//   05A  0 Frost, 1 Fahrzeugbatterie, 2 Aufbaubatterie, 6 Landstrom, 7 Ueberstrom 230 V (Warnungen)
//   05B  4 Heizung Soll °C, 5 Warmwasser (0 aus, 1 normal, 2 Boost), 6 Stoerung Heizung, 7 Stoerung Warmwasser
//   083  2–3 Aussentemperatur, 4–5 Innentemperatur (Little Endian, x0,1 K; 0 = kein Fuehler)
//   084  0 Fahrzeugbatterie x0,1 V, 1 Aufbaubatterie x0,1 V, 2 Strom x0,1 A, 3 Richtung (1 laden), 4 Solar x0,1 A,
//        5 Landstrom x0,1 A, 6 Luftfeuchte %, 7 Eingangslicht
//   085  0 Heizung elektrisch (0–3 kW), 1 Heizung Gas
//   00B  Befehl: 0 Befehl, 1 = 150, 2 Dimmer 1 %, 3 Dimmer 2 %, 4 = 4, 5 Heizung Soll, 6 Warmwasser, 7 Dauer (h)
//        Befehl 1 Dimmerwerte setzen, 5 Innenlicht, 6 Vorzeltlicht, 8 Eingangslicht, 9 Dimmer 1, 10 Dimmer 2
//        (5–10 schalten um). Byte 5/6 tragen den zuletzt gemeldeten Heizungszustand – so stellt ein Lichtbefehl
//        die Heizung nicht um. Byte 7 hat keine bekannte Rueckmeldung; das Panel sendet 1.
//   EC480 (aeltere Anlage, Mitschnitt eines Nutzers 2026-12-25): kein 033/05B, dafuer 082/0D2. Das Bedienteil sendet
//        auf 00A: 0 Befehl, 1 = 0xC1, Rest 0. Befehle (2. Mitschnitt 2026-12-26 mit Notizen): 2 Batterie-Wahl
//        (032 Byte 1, springt nach ~48 s von selbst auf Aufbau zurueck), 3 Pumpe (Byte 0), 4 Versorgung ein/aus (Byte 7,
//        schaltet das Innenlicht mit ein), 5 Innenlicht (Byte 2), 6 Vorzeltlicht (Byte 3), 7 Tankheizung (Byte 4),
//        8 ohne sichtbare Wirkung, 0x15/0x16/0x17 Pfeiltasten (Menue). 0AC/0AD: Text (Kennung des Netzteils).
//        082: 5 Batteriestrom x0,1 A (3,2 A am Bedienteil = 0x20), 4 = 2 (Richtung?), 0–1/2–3 Spannungen?
//        (Rohwerte ~973/997, Umrechnung offen). 083: 2–3 Aussentemperatur-Rohwert (552 bei 5,7 °C, Umrechnung offen),
//        4–5 NICHT die Innentemperatur (der Fuehler sitzt im EC480), 6 Version Netzteil (173 = "PSU173"),
//        7 = 1 Aufbaubatterie gewaehlt. Innentemperatur kommt beim EC480 nicht ueber den Bus.
#include "app_config.h"
#include "swiftcan.h"
#if WITH_SWIFTCAN
#include <Arduino.h>
#include <Preferences.h>
#include <math.h>
#include <mutex>
#include <vector>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#if !(defined(PANEL_SATELLITE) && PANEL_SATELLITE)
#include "pt_ext.h"   // nur im Panel: Werte als "Anschluesse" (am Satelliten gibt es pt_ext.cpp nicht)
#endif
#include "sat_proto.h"
#include "i18n/i18n.h"

// Ausgabe der seriellen Diagnose: am Satelliten direkt auf die USB-Konsole, im Panel wie alle Debug-Befehle
#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
#define SW_OUT(...) Serial.printf(__VA_ARGS__)
#else
#define SW_OUT(...) log_printf(__VA_ARGS__)
#endif

namespace {

const uint32_t LOST_MS = 30000;
// Nachrichtenarten (Index in s_ms)
enum : uint8_t { F032, F033, F04E, F05A, F05B, F083, F084, F085, F082, F0D2, F_N };
const uint16_t F_ID[F_N] = {0x032, 0x033, 0x04E, 0x05A, 0x05B, 0x083, 0x084, 0x085, 0x082, 0x0D2};

std::recursive_mutex s_mtx;
struct Lock {   // sperrt s_mtx fuer die Dauer des Blocks
  Lock() { s_mtx.lock(); }
  ~Lock() { s_mtx.unlock(); }
  Lock(const Lock &) = delete;
  Lock &operator=(const Lock &) = delete;
};
SwiftCfg s_cfg;
uint32_t s_ver = 1;
int s_sub = 0;
uint8_t s_d[F_N][8];      // letzte Nutzdaten je Nachrichtenart
uint32_t s_ms[F_N];       // Empfangszeit, 0 = noch nie
float s_pv_v = NAN;       // Solarmodul-Spannung (04E, Unterart 241)
uint32_t s_t0 = 0;        // Beginn des Mitlesens (Erkennung EC480 erst nach 5 s)

// EC480: nach jedem Befehl (00A) folgen 0AC und 0AD mit festem Text (Kennung). Wer sie sendet, ist offen – fuer den
// Test "swift schalte <n> blind kennung" merken wir die zuletzt gesehenen (nur im RAM, nichts Festes im Code).
uint8_t s_idf[2][8];
volatile bool s_idf_ok[2] = {false, false};

void on_frame(const CanFrame &f) {
  if (f.ext || f.rtr || f.len < 2) return;
  if ((f.id == 0x0AC || f.id == 0x0AD) && f.len == 8) {
    memcpy(s_idf[f.id - 0x0AC], f.data, 8);
    s_idf_ok[f.id - 0x0AC] = true;
  }
  int k = -1;
  for (int i = 0; i < F_N; i++)
    if (F_ID[i] == f.id) k = i;
  if (k < 0) return;
  if (k != F04E && k != F083 && k != F085 && f.len < 8) return;
  if (k == F083 && f.len < 6) return;
  Lock l;
  if (k == F04E) {   // zwei Unterarten im selben Rahmen – nur 241 traegt die Modulspannung
    if (f.data[0] == 241 && f.len >= 4) {
      float v = f.data[1] / 10.0f;
      if (isnan(s_pv_v) || fabsf(s_pv_v - v) > 0.05f) s_ver++;
      s_pv_v = v;
      s_ms[k] = millis();
    }
    return;
  }
  uint8_t d[8] = {};
  memcpy(d, f.data, f.len > 8 ? 8 : f.len);
  if (!s_ms[k] || memcmp(s_d[k], d, 8) != 0) s_ver++;
  memcpy(s_d[k], d, 8);
  s_ms[k] = millis();
  if (!s_ms[k]) s_ms[k] = 1;
}

bool fresh(int k) { return s_ms[k] && millis() - s_ms[k] < LOST_MS; }

// Aeltere Anlage (EC480): sendet nie 033/05B, dafuer 082/0D2. Befehle dann auf 00A statt 00B. Erst nach 5 s Mitlesen
// entscheiden, damit eine EC6xx-Anlage beim Start nicht kurz als EC480 gilt.
// Ohne angestecktes Bedienteil kommt am EC480 nur noch 082 (Mitschnitt 2026-12-29: 032/05A/083/0D2 fehlen dann) –
// 082 allein reicht deshalb zur Erkennung.
bool ec480() {
  return s_t0 && millis() - s_t0 > 5000 && !s_ms[F033] && !s_ms[F05B] && (s_ms[F082] || (s_ms[F032] && s_ms[F0D2]));
}

// ---- Mitschnitt fuer den seriellen Befehl "swift mit" (Diagnose nur auf Anfrage) ----
// Eigenes Abo auf ALLE Kennungen; Warteschlange und Tabelle gibt es nur, solange der Mitschnitt laeuft.
struct SnLast {
  uint32_t id;
  bool ext;
  uint8_t len;
  uint8_t d[8];
  uint16_t n;
};
const uint8_t SN_MAX = 48;   // so viele verschiedene Kennungen merkt sich der Mitschnitt
QueueHandle_t s_snq = nullptr;
int s_sn_sub = 0;
SnLast *s_sn_last = nullptr;
uint8_t s_sn_cnt = 0;
uint32_t s_sn_t0 = 0, s_sn_end = 0, s_sn_out = 0;
volatile uint32_t s_sn_lost = 0;
bool s_sn_all = false;
char s_last_tx[128] = "";   // letzter Schaltversuch (Ergebnis), fuer "swift"
uint32_t s_last_tx_ms = 0;

void sn_frame(const CanFrame &f) {   // CAN-Task: nur in die Warteschlange
  QueueHandle_t q = s_snq;
  if (q && xQueueSend(q, &f, 0) != pdTRUE) s_sn_lost++;
}

// Ergebnis eines Schaltversuchs merken und waehrend des Mitschnitts sofort zeigen
void note_tx(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(s_last_tx, sizeof s_last_tx, fmt, ap);
  va_end(ap);
  s_last_tx_ms = millis() | 1;
  if (s_snq) SW_OUT("  >> Schalten: %s\n", s_last_tx);
}

const char *id_name(uint32_t id) {
  switch (id) {
    case 0x00B: return "Befehl (Bedienteil oder wir)";
    case 0x00A: return "Befehl EC480 (Bedienteil oder wir)";
    case 0x082: return "EC480 Werte (Umrechnung offen)";
    case 0x0D2: return "EC480 (unklar)";
    case 0x0AC:
    case 0x0AD: return "Kennung (Text, nach jedem Befehl; Absender offen)";
    case 0x032: return "Pumpe/Licht/Versorgung";
    case 0x033: return "Dimmer/Solar";
    case 0x04E: return "Solarregler";
    case 0x05A: return "Warnungen";
    case 0x05B: return "Heizung/Software";
    case 0x083: return "Temperaturen";
    case 0x084: return "Batterien/Stroeme";
    case 0x085: return "Heizung Leistung";
    default: return "";
  }
}

float kelvin10(const uint8_t *d) {
  uint16_t r = d[0] | (d[1] << 8);
  if (r == 0 || r == 0xFFFF) return NAN;   // kein Fuehler
  float t = r / 10.0f - 273.15f;
  return (t < -60 || t > 120) ? NAN : t;
}

std::vector<SatPoint> sw_points() {
  std::vector<SatPoint> r;
  Lock l;
  if (!s_cfg.on) return r;
  auto add = [&](int k, SatPointKind kind, uint8_t idx, const char *name, uint8_t cls, const char *unit, float v,
                 bool on) -> SatPoint & {
    SatPoint p;
    p.kind = kind;
    p.idx = idx;
    p.id = sat_point_id(kind, idx);
    p.name = tr(name);
    p.cls = cls;
    p.unit = unit;
    bool ok = fresh(k);
    p.ok = ok && (kind == SP_SWITCH || kind == SP_INPUT || !isnan(v));
    p.value = v;
    p.on = on;
    p.age_s = s_ms[k] ? (int32_t)((millis() - s_ms[k]) / 1000) : -1;
    if (!ok) p.status = tr("Kein Empfang");
    r.push_back(p);
    return r.back();
  };
  auto flag = [&](int k, uint8_t idx, const char *name, bool on) {
    add(k, SP_INPUT, idx, name, SC_ONOFF, "", on ? 1 : 0, on);
  };
  // Punkte erscheinen erst, wenn ihre Nachricht einmal kam (nicht jeder Wohnwagen hat alles)
  if (s_ms[F032]) {
    const uint8_t *d = s_d[F032];
    const bool e480 = ec480();
    if (!e480) flag(F032, 1, "Pumpe", d[0] > 0);   // EC480: Pumpe und Versorgung sind Schalter (unten)
    flag(F032, 2, "Landstrom", d[6] > 0);
    flag(F032, 3, "Motor läuft", d[5] > 0);
    if (!e480) flag(F032, 4, "Versorgung an", d[7] > 0);
    add(F032, SP_SWITCH, 1, "Innenlicht", SC_BINARY, "", d[2] > 0, d[2] > 0);
    add(F032, SP_SWITCH, 2, "Vorzeltlicht", SC_BINARY, "", d[3] > 0, d[3] > 0);
    // Batterie-Wahl wie am Original-Bedienteil (an = Fahrzeugbatterie); schaltbar nur am EC480 (Befehl 2 auf 00A)
    if (e480) {
      add(F032, SP_SWITCH, 6, "Fahrzeugbatterie gewählt", SC_BINARY, "", d[1] > 0, d[1] > 0);
      add(F032, SP_SWITCH, 7, "Tankheizung", SC_BINARY, "", d[4] > 0, d[4] > 0);
      add(F032, SP_SWITCH, 8, "Wasserpumpe", SC_BINARY, "", d[0] > 0, d[0] > 0);
      add(F032, SP_SWITCH, 9, "Versorgung", SC_BINARY, "", d[7] > 0, d[7] > 0).confirm_off = true;
    }
  }
  if (s_ms[F033]) {
    const uint8_t *d = s_d[F033];
    flag(F033, 5, "Solar lädt", d[7] > 0);
    for (int i = 0; i < 2; i++) {
      bool on = d[i] > 0;
      SatPoint &p = add(F033, SP_SWITCH, 4 + i, i ? "Wohnraum Licht" : "Schlafraum Licht", SC_BINARY, "", on, on);
      p.bri = (int8_t)constrain((int)d[2 + i], 1, 100);   // dimmbar
    }
  }
  if (s_ms[F05A]) {
    const uint8_t *d = s_d[F05A];
    flag(F05A, 6, "Frostwarnung", d[0] > 0);
    flag(F05A, 7, "Warnung Fahrzeugbatterie", d[1] > 0);
    flag(F05A, 8, "Warnung Aufbaubatterie", d[2] > 0);
    flag(F05A, 9, "Warnung Landstrom", d[6] > 0);
    flag(F05A, 10, "Überstrom 230 V", d[7] > 0);
  }
  if (s_ms[F05B]) {
    const uint8_t *d = s_d[F05B];
    flag(F05B, 11, "Störung Heizung", d[6] > 0);
    flag(F05B, 12, "Störung Warmwasser", d[7] > 0);
    add(F05B, SP_ANALOG, 7, "Heizung Soll", SC_TEMP, "°C", d[4] > 40 ? NAN : (float)d[4], false);
    flag(F05B, 14, "Warmwasser", d[5] == 1 || d[5] == 2);
    flag(F05B, 15, "Warmwasser Boost", d[5] == 2);
  }
  if (s_ms[F082] && ec480()) {   // EC480: Spannungen und Batteriestrom
    const uint8_t *d = s_d[F082];
    // Spannungen: Byte 0-1 Fahrzeug-, 2-3 Aufbaubatterie (Little-Endian), V = (Rohwert - 780) / 15. An fuenf Messpunkten
    // eines Nutzers gegen die Anzeige des EC480 geprueft (12,3 ... 14,3 V, Abweichung um 0,1 V).
    uint16_t r0 = d[0] | (d[1] << 8), r1 = d[2] | (d[3] << 8);
    add(F082, SP_ANALOG, 1, "Fahrzeugbatterie", SC_VOLTAGE, "V", r0 < 840 || r0 > 1080 ? NAN : (r0 - 780) / 15.0f, false);
    add(F082, SP_ANALOG, 2, "Aufbaubatterie", SC_VOLTAGE, "V", r1 < 840 || r1 > 1080 ? NAN : (r1 - 780) / 15.0f, false);
    // Strom: Byte 4-5 Big-Endian, Nullpunkt 512, 0,1 A je Schritt (503 = -0,9 A bei Ladegeraet aus, 585 = +7,3 A,
    // 544 = 3,2 A wie am Bedienteil). Frueher nur Byte 5 gelesen - das stimmte nur beim Laden unter 25,5 A.
    int cur = ((d[4] << 8) | d[5]) - 512;
    add(F082, SP_ANALOG, 3, "Aufbaubatterie Strom", SC_CURRENT, "A", cur < -500 || cur > 500 ? NAN : cur / 10.0f, false);
  }
  if (s_ms[F083] && !ec480()) {   // EC480: 083 traegt keine Temperaturen in Kelvin (siehe oben)
    const uint8_t *d = s_d[F083];
    add(F083, SP_TEMP, 1, "Innentemperatur", SC_TEMP, "°C", kelvin10(d + 4), false);
    add(F083, SP_TEMP, 2, "Außentemperatur", SC_TEMP, "°C", kelvin10(d + 2), false);
  }
  if (s_ms[F084]) {
    const uint8_t *d = s_d[F084];
    add(F084, SP_ANALOG, 1, "Fahrzeugbatterie", SC_VOLTAGE, "V", d[0] / 10.0f, false);
    add(F084, SP_ANALOG, 2, "Aufbaubatterie", SC_VOLTAGE, "V", d[1] / 10.0f, false);
    add(F084, SP_ANALOG, 3, "Aufbaubatterie Strom", SC_CURRENT, "A", (d[3] ? 1.0f : -1.0f) * d[2] / 10.0f, false);
    add(F084, SP_ANALOG, 4, "Solarstrom", SC_CURRENT, "A", d[4] / 10.0f, false);
    add(F084, SP_ANALOG, 5, "Landstrom Strom", SC_CURRENT, "A", d[5] / 10.0f, false);
    add(F084, SP_ANALOG, 6, "Luftfeuchte innen", SC_HUMIDITY, "%", d[6] > 100 ? NAN : (float)d[6], false);
    add(F084, SP_SWITCH, 3, "Eingangslicht", SC_BINARY, "", d[7] > 0, d[7] > 0);
  }
  if (s_ms[F085]) {
    const uint8_t *d = s_d[F085];
    flag(F085, 13, "Heizung Gas", d[1] > 0);
    add(F085, SP_ANALOG, 8, "Heizung elektrisch", SC_POWER, "kW", d[0] > 3 ? NAN : (float)d[0], d[0] > 0);
  }
  if (s_ms[F04E]) add(F04E, SP_ANALOG, 9, "PV Spannung", SC_VOLTAGE, "V", s_pv_v, false);
  return r;
}
uint32_t sw_version() { return s_ver; }

// Lichtbefehl senden. cmd 1 = Dimmerwerte setzen, sonst umschalten (5, 6, 8, 9, 10; EC480 auch 2).
bool sw_send(uint8_t cmd, int d1, int d2, std::string *err) {
  uint8_t b[8];
  uint16_t id = 0x00B;
  {
    Lock l;
    if (!s_cfg.tx) {
      if (err) *err = tr("Schalten ist nicht erlaubt (Einstellungen > CAN-Bus).");
      note_tx("NICHT gesendet (Befehl %u): Schalten ist nicht erlaubt", cmd);
      return false;
    }
    if (ec480()) {   // EC480: kurzer Befehl auf 00A wie vom Original-Bedienteil, ohne Dimmer-/Heizungswerte
      if (cmd == 1 || cmd == 9 || cmd == 10) {
        if (err) *err = tr("Noch kein Zustand vom Bus – Befehl nicht gesendet.");
        note_tx("NICHT gesendet (Befehl %u): Dimmer am EC480 unbekannt", cmd);
        return false;
      }
      memset(b, 0, sizeof b);
      b[0] = cmd;
      b[1] = 0xC1;
      id = 0x00A;
      goto send;
    }
    // Ohne aktuellen Zustand von Dimmern (033) und Heizung (05B) nicht senden: der Befehl traegt beide mit
    if (!fresh(F033) || !fresh(F05B)) {
      if (err) *err = tr("Noch kein Zustand vom Bus – Befehl nicht gesendet.");
      char a[24], b[24];
      if (s_ms[F033]) snprintf(a, sizeof a, "vor %lu s", (unsigned long)((millis() - s_ms[F033]) / 1000));
      else snprintf(a, sizeof a, "nie");
      if (s_ms[F05B]) snprintf(b, sizeof b, "vor %lu s", (unsigned long)((millis() - s_ms[F05B]) / 1000));
      else snprintf(b, sizeof b, "nie");
      note_tx("NICHT gesendet (Befehl %u): 033 zuletzt %s, 05B zuletzt %s – beide muessen juenger als 30 s sein",
              cmd, a, b);
      return false;
    }
    b[0] = cmd;
    b[1] = 150;
    b[2] = (uint8_t)constrain(d1 < 0 ? (int)s_d[F033][2] : d1, 0, 100);
    b[3] = (uint8_t)constrain(d2 < 0 ? (int)s_d[F033][3] : d2, 0, 100);
    b[4] = 4;
    b[5] = s_d[F05B][4];
    b[6] = s_d[F05B][5] > 2 ? 0 : s_d[F05B][5];
    b[7] = 1;
  }
send:
  CanFrame f;
  f.ext = false;
  f.id = id;
  f.len = 8;
  memcpy(f.data, b, 8);
  if (!can_send(f)) {
    if (err) *err = tr("CAN sendet nicht (aus oder nur mithören).");
    note_tx("NICHT gesendet: CAN sendet nicht (aus, nur mithoeren oder Warteschlange voll)");
    return false;
  }
  note_tx("gesendet %03X: %02X %02X %02X %02X %02X %02X %02X %02X", id, b[0], b[1], b[2], b[3], b[4], b[5], b[6], b[7]);
  return true;
}

// Ist-Zustand des Schalters idx (1 Innen, 2 Vorzelt, 3 Eingang, 4 Dimmer 1, 5 Dimmer 2, 6 Batterie-Wahl EC480,
// 7 Tankheizung EC480, 8 Pumpe EC480, 9 Versorgung EC480);
// false = unbekannt
bool sw_state(uint8_t idx, bool &on) {
  Lock l;
  switch (idx) {
    case 1: if (!fresh(F032)) return false; on = s_d[F032][2] > 0; return true;
    case 2: if (!fresh(F032)) return false; on = s_d[F032][3] > 0; return true;
    case 3: if (!fresh(F084)) return false; on = s_d[F084][7] > 0; return true;
    case 4: if (!fresh(F033)) return false; on = s_d[F033][0] > 0; return true;
    case 5: if (!fresh(F033)) return false; on = s_d[F033][1] > 0; return true;
    case 6: if (!fresh(F032) || !ec480()) return false; on = s_d[F032][1] > 0; return true;
    case 7: if (!fresh(F032) || !ec480()) return false; on = s_d[F032][4] > 0; return true;
    case 8: if (!fresh(F032) || !ec480()) return false; on = s_d[F032][0] > 0; return true;
    case 9: if (!fresh(F032) || !ec480()) return false; on = s_d[F032][7] > 0; return true;
    default: return false;
  }
}

bool sw_switch(uint8_t idx, bool on, std::string *err) {
  static const uint8_t CMD[10] = {0, 5, 6, 8, 9, 10, 2, 7, 3, 4};
  if (idx < 1 || idx > 9) return false;
  bool cur;
  if (!sw_state(idx, cur)) {   // die Befehle schalten nur um – ohne Ist-Zustand waere das Ergebnis Zufall
    if (err) *err = tr("Noch kein Zustand vom Bus – Befehl nicht gesendet.");
    note_tx("NICHT gesendet: Ist-Zustand von Schalter %u unbekannt (%s fehlt oder aelter als 30 s)", idx,
            idx <= 2 || idx >= 6 ? "032" : idx == 3 ? "084" : "033");
    return false;
  }
  if (cur == on) {
    note_tx("nichts gesendet: Schalter %u ist laut Bus schon %s", idx, on ? "an" : "aus");
    return true;
  }
  return sw_send(CMD[idx], -1, -1, err);
}
bool sw_dim(uint8_t idx, int pct, std::string *err) {
  if (idx != 4 && idx != 5) return false;
  if (pct <= 0) return sw_switch(idx, false, err);
  if (pct > 100) pct = 100;
  if (!sw_send(1, idx == 4 ? pct : -1, idx == 5 ? pct : -1, err)) return false;
  bool cur;
  if (sw_state(idx, cur) && !cur) return sw_send(idx == 4 ? 9 : 10, idx == 4 ? pct : -1, idx == 5 ? pct : -1, err);
  return true;
}
#if !(defined(PANEL_SATELLITE) && PANEL_SATELLITE)
const PtExt SW_EXT = {SWIFT_SAT_ID, "Swift/Sterling (CAN)", sw_points, sw_version, sw_switch, sw_dim};
#endif

void apply() {
  if (s_cfg.on && !s_sub) {
    s_sub = can_subscribe(0, 0x700, on_frame, "Swift/Sterling");   // Kennungen 000–0FF, Rest filtert on_frame
    s_t0 = millis() | 1;
  }
  else if (!s_cfg.on && s_sub) {
    can_unsubscribe(s_sub);
    s_sub = 0;
    Lock l;
    memset(s_ms, 0, sizeof(s_ms));
    s_pv_v = NAN;
  }
}

}   // namespace

void swiftcan_begin() {
  Preferences p;
  if (p.begin("swiftcan", true)) {
    s_cfg.on = p.getBool("on", false);
    s_cfg.tx = p.getBool("tx", false);
    p.end();
  }
#if !(defined(PANEL_SATELLITE) && PANEL_SATELLITE)
  pt_ext_add(&SW_EXT);   // Panel: als "Anschluesse Swift/Sterling" fuer Kacheln und die E-Block-Seite
#endif
  apply();
}
SwiftCfg swiftcan_cfg() { Lock l; return s_cfg; }
void swiftcan_set_cfg(const SwiftCfg &c) {
  {
    Lock l;
    s_cfg = c;
    s_ver++;
  }
  Preferences p;
  if (p.begin("swiftcan", false)) {
    p.putBool("on", c.on);
    p.putBool("tx", c.tx);
    p.end();
  }
  apply();
}
std::vector<SatPoint> swiftcan_page_points() {
  std::vector<SatPoint> all = sw_points(), r;
  for (auto &p : all) {
    if (swiftcan_page_keep(p, p.idx)) r.push_back(p);   // siehe swiftcan.h
  }
  return r;
}
int swiftcan_count() {
  Lock l;
  int n = 0;
  for (int i = 0; i < F_N; i++)
    if (fresh(i)) n++;
  return n;
}
#if defined(PANEL_SATELLITE) && PANEL_SATELLITE
// ---------------------------------------------------------------- Satellit: Punkte ans Panel, Schalten zurueck auf CAN
void swiftcan_sat_points(std::vector<SatPoint> &out, uint32_t nonce) {
  for (auto &p : sw_points()) {
    p.idx = (uint8_t)(p.idx + SWIFT_SAT_IDX_BASE);
    p.id = sat_point_id(p.kind, p.idx);
    if (p.kind == SP_SWITCH) p.nonce = nonce;   // Lichter schaltbar wie ein Satelliten-Schalter
    out.push_back(p);
  }
}
uint32_t swiftcan_sat_version() { return sw_version(); }
bool swiftcan_sat_switch(uint8_t idx, uint8_t val) {
  if (idx < 1 || idx > 9) return false;
  bool dimm = idx == 4 || idx == 5;
  bool ok;
  if (val >= SAT_VAL_BRI0) {   // Helligkeit 0..100 %
    int b = (int)val - SAT_VAL_BRI0;
    if (b > 100) b = 100;
    ok = dimm ? sw_dim(idx, b, nullptr) : sw_switch(idx, b > 0, nullptr);   // nicht dimmbar: 0 = aus, sonst an
  } else if (val == 2) {   // umschalten
    bool cur;
    if (!sw_state(idx, cur)) {
      note_tx("NICHT gesendet: Ist-Zustand von Schalter %u unbekannt", idx);
      ok = false;
    } else {
      ok = sw_switch(idx, !cur, nullptr);
    }
  } else {
    ok = sw_switch(idx, val == 1, nullptr);
  }
  if (!ok) log_w("Swift/Sterling: Schalter %u nicht geschaltet – %s", idx, s_last_tx);   // Grund ins Debug-Log
  return ok;
}
#endif

// Rohdaten je Nachrichtenart als Textzeilen (Weboberflaeche, Fehlersuche: welche Bytes sendet der Wohnwagen?)
std::vector<std::string> swiftcan_raw() {
  std::vector<std::string> r;
  Lock l;
  char b[96];
  for (int i = 0; i < F_N; i++) {
    if (!s_ms[i]) {
      snprintf(b, sizeof b, "%03X: noch nicht empfangen", F_ID[i]);
    } else {
      unsigned long age = (unsigned long)((millis() - s_ms[i]) / 1000);
      const uint8_t *d = s_d[i];
      if (i == F04E) snprintf(b, sizeof b, "04E: Modulspannung %.1f V, vor %lu s", s_pv_v, age);
      else
        snprintf(b, sizeof b, "%03X: %02X %02X %02X %02X %02X %02X %02X %02X, vor %lu s", F_ID[i], d[0], d[1], d[2], d[3],
                 d[4], d[5], d[6], d[7], age);
    }
    r.push_back(b);
  }
  return r;
}

void swiftcan_debug() {
  CanStatus cs = can_status();   // vor der eigenen Sperre (der CAN-Task ruft on_frame mit seiner Sperre auf)
  Lock l;
  SW_OUT("Swift/Sterling-CAN: %s, Lichter schalten %s, Anlage %s\n", s_cfg.on ? "an" : "aus",
         s_cfg.tx ? "erlaubt" : "nein", ec480() ? "EC480 (Befehle auf 00A)" : "EC6xx (Befehle auf 00B)");
  SW_OUT("  CAN: %s, empfangen %lu, gesendet %lu, Sendefehler %lu, Busfehler %lu\n", cs.state.c_str(),
         (unsigned long)cs.rx, (unsigned long)cs.tx, (unsigned long)cs.tx_failed, (unsigned long)cs.bus_errors);
  for (int i = 0; i < F_N; i++) {
    if (!s_ms[i]) {
      SW_OUT("  %03X: noch nicht empfangen\n", F_ID[i]);
      continue;
    }
    const uint8_t *d = s_d[i];
    if (i == F04E) SW_OUT("  04E: Modulspannung %.1f V, vor %lu s\n", s_pv_v, (unsigned long)((millis() - s_ms[i]) / 1000));
    else
      SW_OUT("  %03X: %02X %02X %02X %02X %02X %02X %02X %02X, vor %lu s\n", F_ID[i], d[0], d[1], d[2], d[3], d[4],
             d[5], d[6], d[7], (unsigned long)((millis() - s_ms[i]) / 1000));
  }
  if (s_last_tx_ms) SW_OUT("  Letzter Schaltversuch vor %lu s: %s\n", (unsigned long)((millis() - s_last_tx_ms) / 1000), s_last_tx);
  else SW_OUT("  Noch kein Schaltversuch seit dem Start\n");
}

static void sn_stop(const char *why) {
  QueueHandle_t q = s_snq;
  if (!q) return;
  s_snq = nullptr;   // zuerst: der CAN-Task schreibt dann nichts mehr hinein
  can_unsubscribe(s_sn_sub);
  s_sn_sub = 0;
  vTaskDelay(pdMS_TO_TICKS(20));
  vQueueDelete(q);
  SW_OUT("Swift-Mitschnitt %s: %lu Zeilen, %lu verloren. Kennungen auf dem Bus (Anzahl):\n", why,
         (unsigned long)s_sn_out, (unsigned long)s_sn_lost);
  for (uint8_t i = 0; i < s_sn_cnt; i++)
    SW_OUT("  %s%0*lX: %u  %s\n", s_sn_last[i].ext ? "x" : "", s_sn_last[i].ext ? 8 : 3, (unsigned long)s_sn_last[i].id,
           s_sn_last[i].n, s_sn_last[i].ext ? "" : id_name(s_sn_last[i].id));
  if (s_sn_cnt >= SN_MAX) SW_OUT("  (Liste voll – es gibt noch mehr Kennungen)\n");
  free(s_sn_last);
  s_sn_last = nullptr;
  s_sn_cnt = 0;
}

static void sn_start(int sec, bool all) {
  sn_stop("abgebrochen");
  if (!s_cfg.on) {
    SW_OUT("Swift/Sterling-CAN ist aus – erst in der Weboberflaeche einschalten (setzt den Bus auf 125 kbit/s).\n");
    return;
  }
  s_sn_last = (SnLast *)calloc(SN_MAX, sizeof(SnLast));
  QueueHandle_t q = s_sn_last ? xQueueCreate(64, sizeof(CanFrame)) : nullptr;
  if (!q) {
    free(s_sn_last);
    s_sn_last = nullptr;
    SW_OUT("Swift-Mitschnitt: zu wenig Speicher\n");
    return;
  }
  s_sn_cnt = 0;
  s_sn_out = 0;
  s_sn_lost = 0;
  s_sn_all = all;
  s_sn_t0 = millis();
  s_sn_end = s_sn_t0 + (uint32_t)sec * 1000;
  s_snq = q;
  s_sn_sub = can_subscribe(0, 0, sn_frame, "Swift-Mitschnitt");   // alle Kennungen (auch 29 Bit)
  SW_OUT("Swift-Mitschnitt %d s: %s. Jetzt am Bedienteil schalten bzw. am Panel/Satelliten. Ende: swift stop\n", sec,
         all ? "jede Nachricht" : "00A/00B (Befehle) jedes Mal, alles andere nur bei Aenderung");
  SW_OUT("  Zeit s   Kennung  Laenge  Daten (hex)               Bedeutung\n");
}

void swiftcan_loop() {
  if (!s_snq) return;
  CanFrame f;
  for (int k = 0; k < 32 && s_snq && xQueueReceive(s_snq, &f, 0) == pdTRUE; k++) {
    SnLast *e = nullptr;
    for (uint8_t i = 0; i < s_sn_cnt; i++)
      if (s_sn_last[i].id == f.id && s_sn_last[i].ext == f.ext) e = &s_sn_last[i];
    bool first = !e, changed = true;
    if (!e && s_sn_cnt < SN_MAX) {
      e = &s_sn_last[s_sn_cnt++];
      e->id = f.id;
      e->ext = f.ext;
    }
    if (e) {
      if (!first) changed = e->len != f.len || memcmp(e->d, f.data, f.len > 8 ? 8 : f.len) != 0;
      e->len = f.len;
      memcpy(e->d, f.data, 8);
      if (e->n < 65535) e->n++;
    }
    if (!s_sn_all && !changed && !((f.id == 0x00B || f.id == 0x00A) && !f.ext)) continue;
    char hex[3 * 8 + 1] = "";
    for (int i = 0; i < f.len && i < 8; i++) snprintf(hex + i * 3, 4, "%02X ", f.data[i]);
    SW_OUT("  %7.2f  %s%0*lX  [%u]  %-24s %s%s\n", (f.ms - s_sn_t0) / 1000.0f, f.ext ? "x" : "", f.ext ? 8 : 3,
           (unsigned long)f.id, f.len, hex, f.ext ? "" : id_name(f.id), first ? " (neu)" : "");
    s_sn_out++;
  }
  if (s_snq && (int32_t)(millis() - s_sn_end) >= 0) sn_stop("fertig");
}

// Serieller Befehl: "swift" | "swift mit [alle] [Sekunden]" | "swift stop" | "swift schalte <1-9>" | "swift sendetest"
void swiftcan_cmd(const char *a) {
  while (*a == ' ') a++;
  if (!*a) {
    swiftcan_debug();
    return;
  }
  if (!strncmp(a, "stop", 4)) {
    if (s_snq) sn_stop("beendet");
    else SW_OUT("Kein Mitschnitt aktiv\n");
    return;
  }
  if (!strncmp(a, "mit", 3)) {
    a += 3;
    while (*a == ' ') a++;
    bool all = !strncmp(a, "alle", 4);
    if (all) a += 4;
    int sec = atoi(a);
    if (sec <= 0) sec = 60;
    if (sec > 600) sec = 600;
    sn_start(sec, all);
    return;
  }
  if (!strncmp(a, "schalte", 7)) {   // umschalten wie ein Tipp auf die Kachel (nur wenn Schalten erlaubt)
    int i = atoi(a + 7);
    if (i < 1 || i > 9) {
      SW_OUT("swift schalte <1-9>: 1 Innenlicht, 2 Vorzeltlicht, 3 Eingangslicht, 4 Dimmer 1, 5 Dimmer 2, "
             "6 Batterie-Wahl, 7 Tankheizung, 8 Pumpe, 9 Versorgung (6–9 nur EC480)\n"
             "swift schalte <1-9> blind: ohne bekannten Ist-Zustand umschalten (nur EC480, Test ohne Bedienteil)\n"
             "swift schalte <1-9> blind kennung: danach 0AC/0AD hinterhersenden wie nach einem Tastendruck am Bedienteil\n"
             "  (die Kennung lernt der Satellit vom Bus: vorher einmal mit Bedienteil eine Taste druecken, kein Neustart)\n");
      return;
    }
    bool cur;
    std::string err;
    if (strstr(a, "blind")) {
      // Test "Bedienteil abgezogen": am EC480 verschwinden dann die Schalterzustaende (032) vom Bus. Der Befehl schaltet
      // nur um wie ein Tastendruck am Bedienteil, deshalb hier ohne Ist-Zustand senden. Nur am EC480 (kurzer Befehl auf
      // 00A); an der EC6xx lehnt sw_send ohne 033/05B weiter ab.
      static const uint8_t CMD[10] = {0, 5, 6, 8, 9, 10, 2, 7, 3, 4};
      if (!ec480()) snprintf(s_last_tx, sizeof s_last_tx, "NICHT gesendet: \"blind\" geht nur am EC480 (082 fehlt)");
      else if (sw_send(CMD[i], -1, -1, &err) && strstr(a, "kennung")) {
        // Am Bedienteil folgen jedem Befehl 73 ms spaeter 0AC und weitere 82 ms spaeter 0AD (Mitschnitt 2026-12-26).
        // Test, ob das Netzteil den Befehl nur zusammen mit dieser Kennung annimmt.
        size_t n = strlen(s_last_tx);
        if (!s_idf_ok[0] || !s_idf_ok[1]) {
          snprintf(s_last_tx + n, sizeof s_last_tx - n, " – Kennung 0AC/0AD noch nicht gesehen, NICHT mitgesendet");
        } else {
          bool ok = true;
          for (int k = 0; k < 2; k++) {
            vTaskDelay(pdMS_TO_TICKS(k ? 82 : 73));
            CanFrame f;
            f.id = 0x0AC + k;
            f.len = 8;
            memcpy(f.data, s_idf[k], 8);
            if (!can_send(f)) ok = false;
          }
          snprintf(s_last_tx + n, sizeof s_last_tx - n, ok ? " + Kennung 0AC/0AD" : " – Kennung 0AC/0AD: Senden fehlgeschlagen");
        }
      }
    } else if (!sw_state((uint8_t)i, cur)) {
      sw_switch((uint8_t)i, true, &err);   // merkt den Grund (Ist-Zustand unbekannt)
    } else if (!sw_switch((uint8_t)i, !cur, &err)) {
      // Grund steht schon in s_last_tx
    }
    SW_OUT("Schalter %d: %s\n", i, s_last_tx);
    return;
  }
  if (!strncmp(a, "sendetest", 9)) {
    // Sendeweg am Tisch pruefen (Satellit vom Fahrzeug abgezogen, 120 Ohm zwischen CANH und CANL): eine Testnachricht
    // ohne Zustandspruefung. Laeuft Verkehr am Bus, wird abgelehnt - am Fahrzeug-Bus sendet der Test nie.
    // Ohne zweiten Teilnehmer fehlt nur die Bestaetigung (kein Bus-aus); geht der Bus aus, kommt das Sendesignal nicht
    // am Baustein an (Bitfehler). Danach den Bus neu starten, damit die wartende Testnachricht verworfen wird.
    CanStatus s0 = can_status();
    if (!s0.running) {
      SW_OUT("Sendetest: CAN laeuft nicht (%s)\n", s0.state.c_str());
      return;
    }
    delay(1000);
    CanStatus s1 = can_status();
    if (s1.rx != s0.rx) {
      SW_OUT("Sendetest abgelehnt: am Bus ist Verkehr (%lu Nachrichten in 1 s). Der Test ist nur fuer den Tisch - "
             "Satellit vom Fahrzeug-Bus abziehen und 120 Ohm zwischen CANH und CANL klemmen.\n",
             (unsigned long)(s1.rx - s0.rx));
      return;
    }
    CanFrame f;
    f.id = 0x7FF;
    f.len = 8;
    memcpy(f.data, "SOCTEST", 8);
    if (!can_send(f)) {
      SW_OUT("Sendetest: Nachricht nicht angenommen (CAN steht auf \"nur mithoeren\" oder die Warteschlange ist voll)\n");
      return;
    }
    bool off = false;
    for (int i = 0; i < 40; i++) {
      delay(50);
      if (can_status().state.find("Bus aus") != std::string::npos) off = true;
    }
    CanStatus s2 = can_status();
    SW_OUT("Sendetest: Zustand \"%s\", Sendefehler +%lu, Busfehler +%lu\n", s2.state.c_str(),
           (unsigned long)(s2.tx_failed - s1.tx_failed), (unsigned long)(s2.bus_errors - s1.bus_errors));
    if (off)
      SW_OUT("Ergebnis: Bus aus -> der Sendeweg ist gestoert (TX-Pin bzw. Leitung zum Baustein, Loetstelle, Versorgung "
             "des Bausteins, RX/TX vertauscht).\n");
    else
      SW_OUT("Ergebnis: Bus bleibt an -> der Sendeweg funktioniert. Am Tisch fehlt nur die Bestaetigung eines zweiten "
             "Teilnehmers, das ist kein Fehler.\n");
    can_set_config(can_config());   // Bus neu starten: wartende Testnachricht verwerfen, bevor er wieder ans Fahrzeug kommt
    return;
  }
  SW_OUT("swift | swift mit [alle] [Sekunden] | swift stop | swift schalte <1-9> | swift sendetest (nur am Tisch)\n");
}

#endif
