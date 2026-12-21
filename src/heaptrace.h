// RAM-Spur (Diagnose, nur ESP32-S3, nur im Selbstbau): schreibt mit, wer beim Start internen RAM anfordert.
// Ab Werk NICHT aktiv: Der Code wird nur wirksam, wenn die Firmware mit gesetzter Umgebungsvariable SOC_RAMSPUR=1
// gebaut wird (tools/pio_ota_name.py haengt dann die Linker-Umleitungen an). Ohne sie entfernt der Linker alles.
// Serieller Befehl "ramspur" (noch belegte Anforderungen, groesste zuerst) bzw. "ramspur alle".
#pragma once

void heaptrace_step(const char *name);   // aktueller Startschritt (aus debug_mark)
bool heaptrace_active();
void heaptrace_print(bool all, void (*out)(const char *fmt, ...));
