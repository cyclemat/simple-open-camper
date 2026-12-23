// Probe fuer src/bms_btbat.h am PC:  c++ -std=c++17 -Wall -Wextra -o /tmp/test_btbat tools/test_btbat.cpp && /tmp/test_btbat
// Rahmen echter Akkus: der erste und der Nova-Rahmen samt Soll-Werten aus den Tests von aiobmsble (Apache-2.0), der
// PowerBoozt mit 200 Ah am Panel mitgeschnitten (nach 90 Byte gekuerzt).
#include "../src/bms_btbat.h"
#include <math.h>
#include <stdio.h>

static int s_bad = 0;
static void check(const char *what, double got, double want, double tol = 0.0011) {
  bool ok = fabs(got - want) <= tol;
  if (!ok) s_bad++;
  printf("  %-12s %10.3f  soll %10.3f  %s\n", what, got, want, ok ? "ok" : "FALSCH");
}
static void expect(const char *what, bool ok) {
  if (!ok) s_bad++;
  printf("  %-45s %s\n", what, ok ? "ok" : "FALSCH");
}

int main() {
  // PowerBoozt PB-Li 12-105: Klartext, mit "AT\r\n" davor und Nullbytes darin
  std::string pb("AT\r\n:01540100EC000102030405060D4E0D4C0D510D4700000000000000000000000000000000000000000000000"
                 "0F00200003636363610D1800003167FFFFFFF3532000A0400036300019A280001A48E00019A28000105F0020"
                 "600010000000000000000000000000000000000000000000000000000F0");
  pb += std::string("\0~\0\0\0", 5);
  std::string d;
  BtBatValues r;
  puts("PowerBoozt");
  expect("Rahmen gefunden", btbat_frame(pb, d));
  expect("plausibel", btbat_parse(d, r));
  check("V", r.volt, 13.618);
  check("A", r.amp, -0.79);
  check("SoC", r.soc, 99);
  check("Zyklen", r.cycles, 3);
  check("Ah", r.cap_ah, 105);
  check("Temp", r.temp, 14);
  check("Zellen", (double)r.cells.size(), 4);
  if (r.cells.size() == 4) {
    check("Zelle 1", r.cells[0], 3406);
    check("Zelle 4", r.cells[3], 3399);
  }
  expect("kein Alarm", r.alarms == 0);

  puts("PowerBoozt 200 Ah (am Panel mitgeschnitten)");
  const std::string p2(
      ":01540100EC000102030405060CBA0CBF0CBE0CB9000000000000000000000000000000000000000000000000F0"
      "0200003636363610D1800025D07FFFFFFF32F000060400153300030D400001A69300030D40000105F002060001~");
  expect("Rahmen gefunden", btbat_frame(p2, d));
  expect("plausibel", btbat_parse(d, r));
  check("V", r.volt, 13.04);
  check("A", r.amp, -9.68);
  check("SoC", r.soc, 51);
  check("Zyklen", r.cycles, 21);
  check("Ah", r.cap_ah, 200);
  check("Temp", r.temp, 14);
  check("Zellen", (double)r.cells.size(), 4);
  if (r.cells.size() == 4) check("Zelle 2", r.cells[1], 3263);
  expect("entladen", r.state == 0xF002);
  expect("kein Alarm", r.alarms == 0);

  puts("Wattstunde Nova (XOR)");
  // gleicher Aufbau, Schluessel 0x20
  const std::string nv(
      ":21742120CC202122493880C12C952C952C992C94202020202020202020202020202020202020202020202020D0222020111"
      "1111130E8A02025D05FDFDFDF12F720252420251420232D602021912120232D60202125D0222677736E15151010171214121"
      "11110191320202020202020202C34232738AA~");
  expect("Rahmen gefunden", btbat_frame(nv, d));
  expect("plausibel", btbat_parse(d, r));
  check("V", r.volt, 13.015);
  check("A", r.amp, -1.52);
  check("SoC", r.soc, 52);
  check("Zyklen", r.cycles, 5);
  check("Ah", r.cap_ah, 200);
  check("Temp", r.temp, 9);
  check("Zellen", (double)r.cells.size(), 4);
  if (r.cells.size() == 4) check("Zelle 3", r.cells[2], 3257);
  expect("kein Alarm", r.alarms == 0);

  puts("Fehlerfaelle");
  expect("leer", !btbat_frame("", d));
  expect("halber Rahmen", !btbat_frame(nv.substr(0, 120), d));
  expect("zu kurz", !btbat_frame(":015401001E000102030405060077~", d));
  std::string bad = nv;
  bad[50] = 'x';
  expect("kein Hex", !btbat_frame(bad, d));
  expect("Muell davor, dann gut", btbat_frame(":01~" + nv, d));
  printf(s_bad ? "%d Fehler\n" : "alles ok\n", s_bad);
  return s_bad ? 1 : 0;
}
