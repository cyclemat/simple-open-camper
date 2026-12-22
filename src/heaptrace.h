// RAM-Spur (Diagnose, nur ESP32-S3-Panels): schreibt mit, wer beim Start internen RAM anfordert.
// Seit 0.2.57 in den S3-Release-Firmwares eingebaut, aber AB WERK AUS: tools/pio_ota_name.py haengt die
// Linker-Umleitungen (--wrap der heap_caps-Funktionen) an. Solange die Spur aus ist, rufen die Umleitungen nur das
// Original auf: keine Tabelle, wenige Byte DRAM, rund 1 KB Code im IRAM. Einschalten nur auf Anfrage, EIN Start:
//   "ramspur an"   -> beim naechsten Start aufzeichnen (ab setup(), Tabelle im PSRAM, neue Eintraege nur 60 s)
//   "ramspur"      -> noch belegte Anforderungen, groesste zuerst; "ramspur alle" mit den freigegebenen
//   "ramspur aus"  -> Vormerkung zuruecknehmen
// Abschalten beim Bau: Umgebungsvariable SOC_RAMSPUR=0.
#pragma once

void heaptrace_begin();                  // ganz am Anfang von setup(): vorgemerkt? -> diesen Start aufzeichnen
void heaptrace_step(const char *name);   // aktueller Startschritt (aus debug_mark)
int heaptrace_arm(bool on);              // vormerken/zuruecknehmen: 1 ok, 0 nicht eingebaut, -1 Speicherfehler (NVS)
void heaptrace_print(bool all, void (*out)(const char *fmt, ...));
