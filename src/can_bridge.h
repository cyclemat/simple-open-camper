// CAN-Bruecke (Diagnose, BETA – an keiner Hardware getestet): das Panel sitzt mit ZWEI CAN-Anschluessen zwischen zwei
// Teilnehmern (z. B. Bedienpult <-> Netzteil/E-Block), reicht jede Nachricht zur anderen Seite durch und merkt sich,
// von welcher Seite sie kam. CAN-Nachrichten haben keinen Absender – beim einfachen Mithoeren sieht man nie, wer was
// sendet; die Bruecke zeigt es.
//
// Nur ESP32-P4 (drei CAN-Bausteine im Chip: die Bruecke nimmt Nr. 1 und 2, der normale CAN-Anschluss ist Nr. 0).
// Je Seite ein Transceiver (z. B. SN65HVD230) und zwei freie Pins. Jede Seite ist ein eigener kurzer Bus und braucht
// ihren eigenen Abschluss (120 Ohm am Transceiver-Modul).
//
// Schalter: WITH_CAN_BRIDGE (Vorgabe: 1 am P4-Panel mit WITH_CAN, sonst 0; -DWITH_CAN_BRIDGE=0 baut es aus).
// Laeuft NIE von selbst: Start nur mit dem seriellen Befehl "canbruecke start …", wird nicht gespeichert – nach
// einem Neustart ist die Bruecke aus. ACHTUNG: solange sie nicht laeuft, sind die beiden Seiten getrennt.
//
// Virtueller Bus: solange die Bruecke laeuft, haengen die Module am CAN-Bus (Swift/Sterling, RV-C, Akkus …) an der
// Bruecke statt am normalen Anschluss – sie sehen die Nachrichten beider Seiten, und was sie senden, geht an beide
// Seiten (nur wenn Senden in der CAN-Einstellung erlaubt ist). Der normale CAN-Anschluss ruht solange.
//
// Speicher: nichts, solange sie aus ist. Laufend: ein Task (4 KB Stack), zwei Treiber, Liste der Kennungen im PSRAM.
#pragma once
#include <sdkconfig.h>
#include "can.h"

#ifndef WITH_CAN_BRIDGE
#if defined(CONFIG_IDF_TARGET_ESP32P4) && WITH_CAN && !(defined(PANEL_SATELLITE) && PANEL_SATELLITE)
#define WITH_CAN_BRIDGE 1
#else
#define WITH_CAN_BRIDGE 0
#endif
#endif

#if WITH_CAN_BRIDGE
void can_bridge_cmd(const char *args);   // serieller Befehl "canbruecke …" (args = Text danach, kleingeschrieben)
#else
inline void can_bridge_cmd(const char *) {}
#endif
