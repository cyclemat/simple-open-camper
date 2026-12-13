// LIN-Mitschnitt (seit 0.2.41, Beta): schreibt am LIN-Bus des CP Plus alles mit, was dort gesprochen wird – auch das
// Gespraech zwischen CP Plus und anderen Truma-Geraeten (z. B. Aventa), das wir noch nicht kennen.
// Nur ueber die serielle Konsole (Befehl "lin"), ab Start aus. Speicher (~9 KB, PSRAM wenn da) nur waehrend des
// Mitschnitts. Laeuft nur, wenn in der Weboberflaeche "Truma CP Plus" am LIN-Bus eingestellt ist (truma_cpplus.cpp
// reicht jedes empfangene Byte weiter).
//   lin                        Stand: welche Rahmen-IDs auf dem Bus sind, mit letztem Inhalt
//   lin assistent [still] [alles]   gefuehrter Mitschnitt: Schritt fuer Schritt am CP Plus einstellen, je Schritt
//                               "1 + Enter" – so entstehen kurze, beschriftete Mitschnitte (Wiki: Truma-LIN-Mitschnitt)
//   lin mitschnitt [still] [alles]  freier Mitschnitt: jede Aenderung sofort ausgeben, bis "lin stop"
//   lin stop                   beenden, Speicher freigeben
// still = das Panel antwortet waehrenddessen nicht als iNet Box (nur noetig, wenn eine echte iNet Box am Bus haengt).
// alles = auch das bekannte Gespraech CP Plus <-> iNet Box (NAD 3, ID 0x18) zeigen.
#pragma once
#include <stdint.h>
#include "truma_heat.h"

#ifndef WITH_LIN_SNIFF
#if WITH_TRUMA_CPPLUS && !PANEL_SATELLITE
#define WITH_LIN_SNIFF 1
#else
#define WITH_LIN_SNIFF 0
#endif
#endif

#if WITH_LIN_SNIFF
extern volatile bool g_lin_sniff;              // Mitschnitt laeuft (schnelle Abfrage im LIN-Task)
extern volatile bool g_lin_quiet;              // Panel antwortet nicht (nur mithoeren)
void lin_sniff_byte(uint8_t b, int64_t us);    // aus dem LIN-Task: jedes empfangene Byte mit Zeit (esp_timer, µs)
void lin_sniff_cmd(const char *args);          // serieller Befehl "lin …" (args = Text nach "lin", kleingeschrieben)
bool lin_sniff_line(const char *line);         // Eingabe waehrend des Assistenten (0..3); true = verbraucht
void lin_sniff_poll();                         // aus debug_poll(): Ausgabe und Ablauf
#endif
