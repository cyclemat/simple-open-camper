// Startbild: tools/embed_web.py bettet beim Bauen splash.jpg aus dem Projektordner ein, sonst das Standardbild
// assets/splash.jpg (Banner). Es liegt nur im Flash.
// Beim Start wird sie ins PSRAM entpackt und ueber allem gezeigt, unten mit einem Ladebalken (echter Fortschritt wie
// im HA Display: WLAN, MQTT, Geraete, Oberflaeche – je Schritt mit Zeitgrenze). Danach komplett freigegeben.
// JPEG "baseline" (nicht "progressive"); groessere Bilder werden um 1/2, 1/4 oder 1/8 verkleinert, dann mittig gezeigt.
#pragma once

// Bild anzeigen (vor dem ersten lv_timer_handler). false = kein Startbild eingebaut oder Fehler.
bool splash_show();
// Waehrend setup(): Fortschritt im ersten Abschnitt (0..18 %) setzen und sofort zeichnen
void splash_step(int pct);
// In jeder loop()-Runde: Fortschritt nach echtem Stand; schliesst das Startbild selbst (Antippen ueberspringt)
void splash_tick();
// Startbild noch zu sehen? / sofort schliessen (Drehknopf: Drehen oder Druecken ueberspringt, statt darunter zu schalten)
bool splash_active();
void splash_skip();
