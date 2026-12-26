// Bus-Mitschnitt fuer die Diagnose-Seite (seit 0.2.65, Beta): hoert an CAN (auch NMEA 2000), LIN, RS485 oder
// NMEA 0183 mit und meldet nur Aenderungen – je Kennung der neue Inhalt. Die Seite (diagnose/index.html) fuehrt damit
// den Assistenten "Ruhe, dann Signal 1 … n" und nennt die Bytes/Bits, die sich nur bei einem Signal aendern.
// Nur ueber die serielle Konsole, ab Start aus. Speicher (Tabelle ~21 KB PSRAM, UART-Puffer 2 KB, Task 3 KB) nur
// waehrend des Mitschnitts. Sendet NIE etwas auf den Bus: CAN laeuft waehrenddessen "nur mithoeren", an der seriellen
// Leitung wird nur ein RX-Pin angeschlossen (eine freie UART, darf auch der RX-Pin eines laufenden Moduls sein).
//
//   mitschnitt can [kbit]                  CAN (Pins/Einschalten unter Einstellungen → CAN), z. B. "mitschnitt can 250"
//   mitschnitt canfd                       CAN FD ueber MCP2518FD (nur Firmware mit WITH_CANFD), bis 64 Byte je Rahmen
//   mitschnitt lin <rx> [baud]             LIN (Vorgabe 19200): Rahmen = Break, 0x55, PID, Daten
//   mitschnitt rs485 <rx> [baud] [8e1]     RS485/seriell (Vorgabe 9600 8N1): Rahmen = Schub bis zur Sendepause
//   mitschnitt nmea <rx> [baud]            NMEA 0183 (Vorgabe 4800): ein Satz je Zeile
//   mitschnitt stop                        beenden, Speicher freigeben
//   mitschnitt                             Stand
// Ausgabe (fuer die Seite, je Zeile):  @B S <art> <rate> <schnittstelle>   gestartet, z. B. "@B S lin 19200 UART3 RX 21 8N1"
//                                      @B E <text>         Fehler
//                                      @B F <ms> <kennung> <laenge> <hex>   neuer Inhalt dieser Kennung
//                                      @B D <anzahl>       ausgelassene Aenderungen (Leitung zu voll)
//                                      @B X                beendet
// Kennungen: s123 / x18FF50E5 (CAN 11/29 Bit), l3C (LIN-PID), r0103-8 (RS485: erste zwei Bytes, Laenge),
// nGPRMC (NMEA 0183).
#pragma once

#ifndef WITH_BUS_SNIFF
#if !(defined(PANEL_SATELLITE) && PANEL_SATELLITE)
#define WITH_BUS_SNIFF 1
#else
#define WITH_BUS_SNIFF 0
#endif
#endif

#if WITH_BUS_SNIFF
void bus_sniff_cmd(const char *args);   // serieller Befehl "mitschnitt …" (args = Text danach, kleingeschrieben)
void bus_sniff_poll();                  // aus debug_poll(): Ausgabe
#endif
