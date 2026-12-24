// ArSilicii-Mitschnitt (seit 0.2.61, Beta): schreibt am TTK-Bus alles mit, was Bedienteil und Elektroblock sprechen –
// fuer Bloecke, die anders reden als der bekannte CP5L24 (z. B. "S-TTK"). Nur ueber die serielle Konsole (Befehl
// "ars", Ausgabe auch im Debug-Log), ab Start aus. Speicher (~17 KB, PSRAM wenn da) nur waehrend des Mitschnitts. Laeuft nur,
// wenn ein RS485-Anschluss im Modus "ArSilicii" eingeschaltet ist (rs485.cpp reicht jedes empfangene Byte weiter).
//   ars                     Stand: welche Rahmen auf dem Bus sind (nach erstem Byte), mit letztem Inhalt
//   ars assistent           gefuehrter Mitschnitt: Schritt fuer Schritt am Bedienteil schalten, je Schritt "1 + Enter"
//   ars mitschnitt [roh]    freier Mitschnitt: jede Aenderung sofort ausgeben (roh = jeden Rahmen), bis "ars stop"
//   ars stop                beenden, Speicher freigeben
// Ein Rahmen = Schub, der mit einer gueltigen LIN-Kennung beginnt, samt folgender Schuebe (Antwort); bekannte
// CP5L24-Laengen trennen zusammengerutschte Rahmen; hoechstens 16 Byte (siehe ars_sniff.cpp).
#pragma once
#include <stdint.h>
#include "rs485.h"

#ifndef WITH_ARS_SNIFF
#if WITH_RS485
#define WITH_ARS_SNIFF 1
#else
#define WITH_ARS_SNIFF 0
#endif
#endif

#if WITH_ARS_SNIFF
extern volatile bool g_ars_sniff;            // Mitschnitt laeuft (schnelle Abfrage im Bus-Task)
void ars_sniff_byte(uint8_t b, int64_t us);  // aus dem Bus-Task: jedes empfangene Byte mit Zeit (esp_timer, µs)
void ars_sniff_cmd(const char *args);        // serieller Befehl "ars …" (args = Text nach "ars", kleingeschrieben)
bool ars_sniff_line(const char *line);       // Eingabe waehrend des Assistenten (0..3); true = verbraucht
void ars_sniff_poll();                       // aus debug_poll(): Ausgabe und Ablauf
#endif
