// Startbild: tools/embed_web.py bettet beim Bauen splash.jpg aus dem Projektordner ein, sonst das Standardbild
// assets/splash.jpg (Banner). Es liegt nur im Flash.
// Beim Start wird sie ins PSRAM entpackt und ueber allem gezeigt, unten mit einem Ladebalken (echter Fortschritt wie
// im HA Display: WLAN, MQTT, Geraete, Oberflaeche – je Schritt mit Zeitgrenze). Danach komplett freigegeben.
// JPEG "baseline" (nicht "progressive"); groessere Bilder werden um 1/2, 1/4 oder 1/8 verkleinert, dann mittig gezeigt.
// Eigenes Startbild (seit 0.2.28, nur Panels): /sd/panel/splash.jpg, ohne SD-Karte /littlefs/splash.jpg – vom Editor
// in Bildschirmgroesse hochgeladen. Fehlt es oder ist es kaputt, kommt das eingebaute Bild.
#pragma once
#include <string>

#define SPLASH_SD_PATH "/sd/panel/splash.jpg"
#define SPLASH_LFS_PATH "/littlefs/splash.jpg"

// Bild anzeigen (vor dem ersten lv_timer_handler). false = kein Startbild eingebaut oder Fehler.
bool splash_show();
// Waehrend setup(): Fortschritt im ersten Abschnitt (0..18 %) setzen und sofort zeichnen
void splash_step(int pct);
// In jeder loop()-Runde: Fortschritt nach echtem Stand; schliesst das Startbild selbst (Antippen ueberspringt)
void splash_tick();
// Startbild noch zu sehen? / sofort schliessen (Drehknopf: Drehen oder Druecken ueberspringt, statt darunter zu schalten)
bool splash_active();
void splash_skip();
bool splash_available();          // Startbild in dieser Firmware eingebaut (sonst gibt es auch kein eigenes)
std::string splash_custom_path(); // Pfad des eigenen Startbilds, "" = keins
