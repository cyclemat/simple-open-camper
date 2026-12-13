#pragma once
// Ausweich-WLAN: zweites Netz (z. B. mobiler Router), falls das Camp-WLAN nicht erreichbar ist.
// Eigenes Modul, damit es sich mit -DWITH_WIFI2=0 ganz herausnehmen laesst. Ab Werk ist nichts eingetragen = aus.
// Die Umschaltung selbst steht in net.cpp (Abschnitt "Ausweich-WLAN").
#include <Arduino.h>

#ifndef WITH_WIFI2
#define WITH_WIFI2 1
#endif

#if WITH_WIFI2
bool wifi2_get(String &ssid, String &pass);            // false = kein Ausweich-WLAN eingetragen
String wifi2_ssid();                                   // "" = keins
void wifi2_set(const char *ssid, const char *pass);    // ssid "" = entfernen; pass nullptr = Passwort unveraendert
bool wifi2_take_changed();                             // seit dem letzten Aufruf geaendert? (net_loop)
bool net_on_wifi2();                                   // gerade mit dem Ausweich-WLAN verbunden bzw. im Versuch
#endif
