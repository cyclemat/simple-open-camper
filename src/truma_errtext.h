// Klartext zu Truma-Fehlernummern von der SD-Karte (Beta, an keinem Panel getestet).
//
// Datei: <SD>/panel/truma-fehler-<sprache>.txt (eingestellte Sprache, sonst en, sonst de). Liegt keine davon auf der
// Karte, legt das Panel eine kleine Beispieldatei mit zwei Fehlernummern ohne Texte an; eine vorhandene Datei wird
// nie ueberschrieben. Die vollstaendige Datei erzeugt tools/truma_fehlertexte.py aus den Daten der Truma Diagnostic
// Suite auf dem eigenen Rechner (Texte (c) Truma, nicht im Projekt).
//
// Zeile: Schluessel|Art|Bedeutung|Was tun|Service|Hinweise fuer den Service ('#' = Kommentar, "\n" = Umbruch).
// Schluessel: Fehlernummer (504) oder Familie + Nummer (D504 = nur Combi D); die Familie geht vor.
//
// Gesucht wird in einer kurzlebigen Aufgabe (blockiert die Oberflaeche nicht), Zeile fuer Zeile mit einem Puffer von
// 4 KB, der danach wieder frei ist. Dauerhaft belegt das Modul keinen Speicher.
#pragma once
#include <stdint.h>
#include <string>

#ifndef TRUMA_ERRTEXT_ON
#define TRUMA_ERRTEXT_ON 1
#endif

enum TrumaErrState : uint8_t {
  TET_BUSY = 0,    // Suche laeuft
  TET_FOUND,       // Eintrag mit Text gefunden
  TET_EMPTY,       // Eintrag da, aber ohne Text (Beispieldatei)
  TET_MISSING,     // Nummer steht nicht in der Datei
  TET_NO_FILE,     // keine Datei auf der Karte
  TET_NO_SD,       // keine SD-Karte
};

struct TrumaErrText {
  TrumaErrState state = TET_BUSY;
  std::string file;      // Dateiname ohne Pfad
  std::string sev;       // "W" Warnung, "E" Stoerung, "" unbekannt
  std::string user;      // Bedeutung
  std::string todo;      // was man selbst tun kann
  std::string service;   // Service-Code (z. B. "Code E504H / Blinkcode …")
  std::string shints;    // Hinweise fuer die Werkstatt
};

#if TRUMA_ERRTEXT_ON
void truma_errtext_example();                             // Beispieldatei anlegen, wenn keine Datei auf der Karte liegt
uint32_t truma_errtext_find(int code, const char *fam);   // Suche starten; liefert die Auftragsnummer (0 = Fehler)
bool truma_errtext_get(uint32_t id, TrumaErrText &out);   // true = Auftrag fertig, Ergebnis in out
#else
inline void truma_errtext_example() {}
inline uint32_t truma_errtext_find(int, const char *) { return 0; }
inline bool truma_errtext_get(uint32_t, TrumaErrText &) { return false; }
#endif
