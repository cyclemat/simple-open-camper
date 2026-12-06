// Starlink-Schuessel lokal (gRPC ueber HTTP/2 ohne TLS, 192.168.100.1:9200). BETA, an keiner Schuessel getestet.
// Feldnummern aus den nachgebauten .proto-Dateien von ewilken/starlink-rs (MIT/Apache-2.0); eigene, schlanke
// Umsetzung (kein gRPC-Paket): docs/protokolle/starlink_grpc.md.
// Ab Werk aus. Werte wie die Anschluesse eines Satelliten "Starlink" (pt_ext.h): Download/Upload, Latenz, Paketverlust,
// Hindernisse, Ausrichtung, Laufzeit, GPS, Warnungen; Verstauen/Ausfahren nur, wenn erlaubt.
#pragma once
#include <stdint.h>
#include <string>

#ifndef WITH_STARLINK
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_STARLINK 0
#else
#define WITH_STARLINK 1
#endif
#endif

#define STARLINK_SAT_ID "Starlink"

#if WITH_STARLINK
void starlink_begin();
bool starlink_on();
bool starlink_ctl();             // Verstauen erlaubt
std::string starlink_host();
std::string starlink_status();
void starlink_set(bool on, bool ctl, const std::string &host);
#else
static inline void starlink_begin() {}
static inline bool starlink_on() { return false; }
static inline bool starlink_ctl() { return false; }
static inline std::string starlink_host() { return ""; }
static inline std::string starlink_status() { return ""; }
static inline void starlink_set(bool, bool, const std::string &) {}
#endif
