// Umstieg auf die Speicheraufteilung 2 x 6 MB (partitions_p4.csv) ohne Datenverlust (Beta, nicht am Geraet getestet).
//
// Alte Aufteilung (partitions.csv): Programm 2 x 4 MB, Dateisystem ab 0x810000, 7,875 MB.
// Neue Aufteilung (partitions_p4.csv): Programm 2 x 6 MB, Dateisystem ab 0xC10000, 3,875 MB. Die Einstellungen (NVS)
// liegen in beiden an derselben Stelle.
//
// "Nur Firmware" im Online-Flasher schreibt nur die Partitionstabelle, otadata und das Programm ab 0x10000 – das alte
// Dateisystem bleibt im Flash liegen, bis das erste Update ueber die Weboberflaeche den zweiten Programmbereich
// (0x610000…0xC10000) beschreibt. Beim ersten Start mit der neuen Aufteilung (neues Dateisystem laesst sich nicht
// einbinden) liest fs_migrate_collect das alte Dateisystem NUR LESEND an seiner alten Adresse ein (alle Dateien in den
// PSRAM), danach richtet main.cpp das neue Dateisystem ein und fs_migrate_restore schreibt die Dateien zurueck.
// Kachel-Anordnung, Regeln, Bilder und Symbole bleiben so erhalten.
//
// Sicherungen: nur wenn das laufende Dateisystem NICHT an der alten Adresse liegt, das laufende Programm nicht im
// alten Bereich steht und im zweiten Programmbereich noch kein Programm liegt (sonst ist das alte Dateisystem
// teilweise ueberschrieben). Laesst sich das alte Dateisystem nicht einbinden, passiert nichts (wie bisher: leer).
#pragma once
#include <stddef.h>

size_t fs_migrate_collect();   // altes Dateisystem einlesen; liefert die Zahl der Dateien (0 = nichts zu tun)
void fs_migrate_restore();     // nach dem Einbinden des neuen Dateisystems: Dateien zurueckschreiben, Speicher frei
