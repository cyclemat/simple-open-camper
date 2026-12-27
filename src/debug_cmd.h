// Befehle ueber die serielle Schnittstelle (USB des Panels bzw. UART0) – nur auf Anfrage, kein Dauer-Log.
// Ein Befehl pro Zeile (Enter), Gross/Klein egal:
//   debug | info | ram   Speicher, Laufzeit, Netz, MQTT, Bluetooth-Protokolle auf einmal ausgeben
//   tasks                alle Tasks mit Stack-Reserve (nie benutzter Stack) – zeigt zu grosse Stacks
//   boot                 freier interner RAM nach jedem Startschritt (siehe debug_mark)
//   perf [Sekunden]      Tempo der Hauptschleife messen (ab Werk 10 s): Zeit fuer LVGL, Oberflaeche, Rest,
//                        neu gezeichnete Bildpunkte – zum Vergleichen zweier Firmwares
//   ble                  20 s lang alle Bluetooth-Geraete in Reichweite zaehlen (Pakete/s, Hersteller)
//   hymer                Hymer-Verbindung: Kopplung, Status, gesehene SCU-Kandidaten
//   screenshot           Bildspeicher senden (Lauflaengen, tools/screenshot.py); auch im Browser: /api/screenshot
//   sockets              belegte Netzwerk-Sockets mit Port und Gegenstelle (Vorrat am P4: 16 fuer alles)
//   log on|off           Debug-Log (SD-Karte) ein-/ausschalten, "log" = Stand und Dateien, "log zeigen" = letzte 8 KB
//   reboot               Panel neu starten
//   help | ?             Befehle auflisten
// Kostet nichts: kein Task, kein Puffer auf dem Heap – nur 32 Byte Zeilenpuffer, abgefragt in loop().
#pragma once

#include <stdint.h>
#include <string>

void debug_poll();
// Sockets zaehlen (TCP/UDP); list = zusaetzlich eine Zeile je Socket (Diagnose, Debug-Log)
std::string debug_sockets(int *used, int *tcp, int *udp, bool list);
// Startschritt merken (nur Zahlen in einer festen Tabelle, Ausgabe erst mit "boot"). name muss konstant sein.
void debug_mark(const char *name);
// Befehl "perf": Marken in loop() (0 = Beginn, 1 = nach LVGL, 2 = vor ui_loop, 3 = nach ui_loop, 4 = Ende).
// Ohne laufende Messung kostet eine Marke nur die Abfrage von g_perf_on.
extern bool g_perf_on;
void debug_perf(uint8_t stage);
#define DEBUG_PERF(n) do { if (g_perf_on) debug_perf(n); } while (0)
