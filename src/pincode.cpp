// Code zum Ausschalten am Panel – siehe pincode.h
#include "app_config.h"
#if !PANEL_SATELLITE
#include "pincode.h"
#include <Arduino.h>
#include <Preferences.h>
#include <esp_random.h>
#include <mbedtls/sha256.h>
#include <string.h>
#include "i18n/i18n.h"

namespace {
void pin_hash(const std::string &pin, const uint8_t *salt, uint8_t *out) {
  uint8_t buf[8 + 8];
  memcpy(buf, salt, 8);
  size_t n = pin.size() > 8 ? 8 : pin.size();
  memcpy(buf + 8, pin.data(), n);
  mbedtls_sha256(buf, 8 + n, out, 0);
}
}  // namespace

bool pincode_valid(const std::string &pin) {
  if (pin.size() < 4 || pin.size() > 8) return false;
  for (char c : pin)
    if (c < '0' || c > '9') return false;
  return true;
}

void PinCode::load(Preferences &p) {
  has = p.getBytes("pinh", hash, sizeof(hash)) == sizeof(hash) && p.getBytes("pins", salt, sizeof(salt)) == sizeof(salt);
}

std::string PinCode::store(const char *ns, const std::string &pin) {
  if (!pin.empty() && !pincode_valid(pin)) return tr("Der Code muss 4 bis 8 Ziffern haben");
  Preferences p;
  if (!p.begin(ns, false)) return tr("Speichern fehlgeschlagen");
  if (pin.empty()) {
    p.remove("pinh");
    p.remove("pins");
    has = false;
  } else {
    esp_fill_random(salt, sizeof(salt));
    pin_hash(pin, salt, hash);
    p.putBytes("pins", salt, sizeof(salt));
    p.putBytes("pinh", hash, sizeof(hash));
    has = true;
  }
  p.end();
  fail = locks = 0;
  lock_ms = lock_for = 0;
  return "";
}

bool PinCode::check(const std::string &pin, std::string *err) {
  if (!has) return true;
  uint32_t now = millis();
  if (lock_for && now - lock_ms < lock_for) {
    if (err) *err = std::string(tr("Zu viele falsche Codes – bitte warten (Sekunden): ")) +
                    std::to_string((lock_for - (now - lock_ms) + 999) / 1000);
    return false;
  }
  uint8_t h[32];
  pin_hash(pin, salt, h);
  uint8_t diff = pin.size() > 8 ? 1 : 0;
  for (int i = 0; i < 32; i++) diff |= h[i] ^ hash[i];
  if (diff) {
    if (++fail >= 5) {   // sperren: 1, 2, 4, 8, 15 min
      fail = 0;
      lock_ms = now;
      lock_for = 60000u << (locks < 4 ? locks : 4);
      if (lock_for > 900000u) lock_for = 900000u;
      if (locks < 10) locks++;
      if (err) *err = std::string(tr("Zu viele falsche Codes – bitte warten (Sekunden): ")) + std::to_string(lock_for / 1000);
    } else if (err) {
      *err = std::string(tr("Falscher Code – verbleibende Versuche: ")) + std::to_string(5 - fail);
    }
    return false;
  }
  fail = locks = 0;
  lock_for = 0;
  return true;
}
#endif
