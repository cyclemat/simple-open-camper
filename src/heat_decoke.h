// Entkoken der Truma Combi D (Diesel): 45 min Diesel, Soll 30 °C, Stufe "Hoch", danach Heizung aus. BETA, ungetestet.
// Truma empfiehlt das bei viel Betrieb mit kleiner Leistung (Ablagerungen im Brenner). Ablauf im UI-Takt
// (ui_heat.cpp); Start/Stopp duerfen auch aus der Weboberflaeche kommen. Laeuft das Entkoken bei einem Neustart des
// Panels, schaltet das Panel die Heizung danach aus, sobald sie wieder erreichbar ist (NVS).
#pragma once
#include <string>

#define HEAT_DECOKE_MIN 45
#define HEAT_DECOKE_TEMP 30.0f

void heat_decoke_start(const std::string &key);   // Anforderung; ausgefuehrt im naechsten UI-Takt
void heat_decoke_stop(const std::string &key);
int heat_decoke_left(const std::string &key);     // Sekunden bis zum Ende, 0 = laeuft nicht
