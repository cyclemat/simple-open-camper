// Probe fuer src/gree_proto.h am PC (braucht OpenSSL und ArduinoJson, z. B. aus .pio/libdeps/<env>/):
//   c++ -std=c++17 -Wall -Wextra -I<ArduinoJson>/src $(pkg-config --cflags --libs libcrypto) -o /tmp/test_gree tools/test_gree.cpp
//   /tmp/test_gree              nur rechnen
//   /tmp/test_gree <IP>         zusaetzlich eine echte Klimaanlage abfragen (nur lesen, schaltet nichts)
#include "../src/gree_proto.h"
#include <arpa/inet.h>
#include <math.h>
#include <openssl/evp.h>
#include <stdio.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>

bool gree_aes_ecb(bool enc, const uint8_t key[16], const uint8_t *in, uint8_t *out, size_t n) {
  EVP_CIPHER_CTX *c = EVP_CIPHER_CTX_new();
  int l = 0;
  bool ok = EVP_CipherInit_ex(c, EVP_aes_128_ecb(), nullptr, key, nullptr, enc) && EVP_CIPHER_CTX_set_padding(c, 0) &&
            EVP_CipherUpdate(c, out, &l, in, (int)n) && l == (int)n;
  EVP_CIPHER_CTX_free(c);
  return ok;
}

static int s_bad = 0;
static void expect(const char *what, bool ok) {
  if (!ok) s_bad++;
  printf("  %-52s %s\n", what, ok ? "ok" : "FALSCH");
}

// Gegenprobe: OpenSSL rechnet dasselbe GCM
static bool ref_gcm(const std::string &p, std::string &c, uint8_t tag[16]) {
  EVP_CIPHER_CTX *x = EVP_CIPHER_CTX_new();
  int l = 0;
  c.assign(p.size() + 16, 0);
  bool ok = EVP_EncryptInit_ex(x, EVP_aes_128_gcm(), nullptr, (const uint8_t *)GREE_KEY2, GREE_IV) &&
            EVP_EncryptUpdate(x, nullptr, &l, (const uint8_t *)GREE_AAD, sizeof(GREE_AAD) - 1) &&
            EVP_EncryptUpdate(x, (uint8_t *)&c[0], &l, (const uint8_t *)p.data(), (int)p.size());
  c.resize(p.size());
  int e = 0;
  uint8_t dummy[16];
  ok = ok && EVP_EncryptFinal_ex(x, dummy, &e) && EVP_CIPHER_CTX_ctrl(x, EVP_CTRL_GCM_GET_TAG, 16, tag);
  EVP_CIPHER_CTX_free(x);
  return ok;
}

static bool ask(int s, const sockaddr_in &a, const std::string &m, const std::string &key, const char *want, JsonDocument &in) {
  char b[2048];
  for (int i = 0; i < 3; i++) {
    sendto(s, m.data(), m.size(), 0, (const sockaddr *)&a, sizeof(a));
    ssize_t n = recv(s, b, sizeof(b), 0);
    if (n > 0 && gree_unwrap(b, (size_t)n, key, in) && !strcmp(in["t"] | "", want)) return true;
  }
  return false;
}

static void live(const char *ip) {
  printf("Klimaanlage %s (nur lesen)\n", ip);
  int s = socket(AF_INET, SOCK_DGRAM, 0);
  timeval tv = {1, 500000};
  setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  sockaddr_in a = {};
  a.sin_family = AF_INET;
  a.sin_port = htons(GREE_PORT);
  inet_aton(ip, &a.sin_addr);
  JsonDocument in;
  bool ok = ask(s, a, GREE_SCAN, "", "dev", in);
  expect("antwortet auf die Suche", ok);
  std::string mac = in["mac"] | (in["cid"] | ""), key;
  int ver = 0;
  for (int v = 1; ok && v <= 2 && key.empty(); v++)
    if (ask(s, a, gree_wrap(gree_bind_req(mac), mac, v, ""), "", "bindok", in)) {
      key = in["key"] | "";
      ver = v;
    }
  expect("Schluessel erhalten", key.size() == 16);
  GreeState st;
  ok = key.size() == 16 && ask(s, a, gree_wrap(gree_status_req(mac), mac, ver, key), key, "dat", in) && gree_apply(in, st);
  expect("Zustand gelesen", ok && st.has);
  float t = NAN;
  gree_room(st, t);
  printf("  Verschluesselung %d, an %d, Modus %d, Soll %d, Raum %.0f, Luefter %d, Turbo %d, Schlaf %d, Licht %d, LED %d, Modul-Version %d\n", ver, st.pow, st.mod,
         st.tem, t, st.fan, st.tur, st.slp, st.lig, st.led, st.fw);
  close(s);
}

int main(int argc, char **argv) {
  puts("Verschluesselung");
  bool same = true, back = true;
  for (size_t n : {1, 15, 16, 17, 31, 32, 33, 150, 400}) {
    std::string p, c(n, 0), r, d(n, 0);
    for (size_t i = 0; i < n; i++) p += (char)(i * 7 + n);
    uint8_t t1[16], t2[16];
    same &= gree_aes_gcm(true, (const uint8_t *)GREE_KEY2, GREE_IV, (const uint8_t *)GREE_AAD, sizeof(GREE_AAD) - 1,
                         (const uint8_t *)p.data(), (uint8_t *)&c[0], n, t1) &&
            ref_gcm(p, r, t2) && c == r && !memcmp(t1, t2, 16);
    back &= gree_aes_gcm(false, (const uint8_t *)GREE_KEY2, GREE_IV, (const uint8_t *)GREE_AAD, sizeof(GREE_AAD) - 1,
                         (const uint8_t *)c.data(), (uint8_t *)&d[0], n, t1) && d == p;
  }
  expect("GCM wie OpenSSL", same);
  expect("GCM zurueck", back);
  bool b64 = true;
  for (size_t n = 0; n < 40; n++) {
    std::string p, o;
    for (size_t i = 0; i < n; i++) p += (char)(i * 37 + 200);
    b64 &= gree_b64dec(gree_b64enc(p).c_str(), o) && o == p;
  }
  expect("Base64 hin und zurueck", b64 && gree_b64enc("Gree") == "R3JlZQ==");

  puts("Telegramme");
  const std::string mac = "aabbccddeeff", key = "0123456789abcdef";
  for (int v = 1; v <= 2; v++) {
    JsonDocument in;
    int got = 0;
    std::string m = gree_wrap(gree_status_req(mac), mac, v, key);
    expect(v == 1 ? "ECB hin und zurueck" : "GCM hin und zurueck",
           gree_unwrap(m.data(), m.size(), key, in, &got) && got == v && !strcmp(in["t"] | "", "status"));
    expect("falscher Schluessel wird abgelehnt", !gree_unwrap(m.data(), m.size(), "fedcba9876543210", in));
    expect("abgeschnitten wird abgelehnt", !gree_unwrap(m.data(), m.size() / 2, key, in));
  }
  std::string m = gree_wrap(gree_bind_req(mac), mac, 2, key);
  m[m.find("\"tag\"") + 8] ^= 1;
  JsonDocument in;
  expect("veraenderter Tag wird abgelehnt", !gree_unwrap(m.data(), m.size(), key, in));

  puts("Zustand");
  auto apply = [](const char *j, GreeState &s) {
    JsonDocument d;
    return !deserializeJson(d, j) && gree_apply(d, s);
  };
  GreeState s;
  float t = 0;
  // Werte wie von einer Dachklimaanlage (3600 W) gelesen
  expect("dat", apply("{\"t\":\"dat\",\"r\":200,\"cols\":[\"Pow\",\"Mod\",\"SetTem\",\"TemSen\",\"WdSpd\",\"hid\"],"
                      "\"dat\":[0,4,21,63,5,\"360000000000+U-WB00V1.45.bin\"]}", s) && s.has);
  expect("aus, Heizen, 21 Grad, Stufe 5", s.pow == 0 && s.mod == 4 && s.tem == 21 && s.fan == 5 && s.fw == 1);
  expect("Raum 23 Grad", gree_room(s, t) && t == 23);
  expect("res aendert nur seine Felder", apply("{\"t\":\"res\",\"r\":200,\"opt\":[\"Pow\"],\"p\":[1],\"val\":[1]}", s) &&
                                             s.pow == 1 && s.mod == 4 && s.tem == 21);
  expect("Turbo, Licht, LED; Schlafmodus unbekannt",
         apply("{\"t\":\"dat\",\"cols\":[\"Pow\",\"Tur\",\"Lig\",\"LedLig\"],\"dat\":[1,1,0,1]}", s) && s.tur == 1 &&
             s.lig == 0 && s.led == 1 && s.slp == -1);
  expect("res mit Fehler", !apply("{\"t\":\"res\",\"r\":400,\"opt\":[\"Pow\"],\"p\":[0]}", s) && s.pow == 1);
  expect("ungleiche Laengen", !apply("{\"t\":\"dat\",\"cols\":[\"Pow\",\"Mod\"],\"dat\":[0]}", s) && s.pow == 1);
  s.sen = 0;
  expect("ohne Raumfuehler", !gree_room(s, t));
  s.sen = 23;
  s.fw = 4;
  expect("Modul-Version 4 ohne Versatz", gree_room(s, t) && t == 23);

  puts("Befehle");
  GreeCmd c;
  expect("leer", c.empty());
  c.pow = 0;
  expect("nur aus", gree_cmd_req(mac, c) == "{\"opt\":[\"Pow\"],\"p\":[0],\"t\":\"cmd\",\"sub\":\"aabbccddeeff\"}");
  c = GreeCmd();
  c.tem = 45;
  c.fan = 5;
  expect("Grenzen 30 Grad, Stufe 5", gree_cmd_req(mac, c) ==
         "{\"opt\":[\"SetTem\",\"WdSpd\",\"Quiet\",\"Tur\"],\"p\":[30,5,0,0],\"t\":\"cmd\",\"sub\":\"aabbccddeeff\"}");
  c = GreeCmd();
  c.fan = GREE_TURBO;
  expect("Turbo", gree_cmd_req(mac, c) == "{\"opt\":[\"Quiet\",\"Tur\"],\"p\":[0,1],\"t\":\"cmd\",\"sub\":\"aabbccddeeff\"}");
  c = GreeCmd();
  c.slp = 1;
  c.lig = 0;
  c.led = 1;
  expect("Schlafmodus, Licht, LED", gree_cmd_req(mac, c) ==
         "{\"opt\":[\"SwhSlp\",\"SlpMod\",\"Lig\",\"LedLig\"],\"p\":[1,1,0,1],\"t\":\"cmd\",\"sub\":\"aabbccddeeff\"}");
  if (argc > 1) live(argv[1]);
  printf(s_bad ? "%d Fehler\n" : "alles ok\n", s_bad);
  return s_bad ? 1 : 0;
}
