// Lippert (LCI) OneControl ueber das WLAN-Gateway (TCP, Port 6969). BETA, an keinem Gateway getestet.
// Protokollwissen und Ablauf aus manos/HomeAssistant-Lippert-OneControl-Integration (MIT, Copyright 2026 manos),
// eigene Umsetzung in C++ (docs/protokolle/lippert_onecontrol.md).
// Ab Werk aus; laeuft erst, wenn in der Weboberflaeche (Fahrzeug) eingeschaltet. Das Panel muss das Gateway
// erreichen (meist: Panel im WLAN des OneControl-Gateways, Adresse 192.168.1.1).
// Werte wie die Anschluesse eines Satelliten "OneControl" (pt_ext.h): Lichter, Wasserpumpe und Boilerheizung als
// Schalter, Tanks in Prozent. Markise, Stuetzen, Slide-out und Generator werden bewusst NICHT geschaltet.
#pragma once
#include <stdint.h>
#include <string>

#ifndef WITH_LIPPERT
#if PANEL_SATELLITE || SOC_VICTRON_EDITION
#define WITH_LIPPERT 0
#else
#define WITH_LIPPERT 1
#endif
#endif

#define LIPPERT_SAT_ID "OneControl"

#if WITH_LIPPERT
void lippert_begin();   // Einstellungen laden, Wertequelle anmelden, ggf. starten
bool lippert_on();
std::string lippert_host();
uint16_t lippert_port();
std::string lippert_status();
int lippert_count();    // erkannte Geraete
void lippert_set(bool on, const std::string &host, uint16_t port);
#else
static inline void lippert_begin() {}
static inline bool lippert_on() { return false; }
static inline std::string lippert_host() { return ""; }
static inline uint16_t lippert_port() { return 0; }
static inline std::string lippert_status() { return ""; }
static inline int lippert_count() { return 0; }
static inline void lippert_set(bool, const std::string &, uint16_t) {}
#endif
