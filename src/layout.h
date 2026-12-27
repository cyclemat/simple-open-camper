// Seiten-Layout (Kachelpositionen, Namen, Hintergruende) – gespeichert in LittleFS /layout.json
#pragma once
#include <stdint.h>
#include <map>
#include <string>
#include <vector>
#include <lvgl.h>
#include "z2m.h"

struct Tile {
  std::string key;     // ControlView::key
  int16_t x = 0, y = 0, w = 184, h = 116;
  std::string icon;    // Icon-ID, leer = automatisch
  std::string style;   // "" = normale Kachel, "icon" = nur das Symbol, "value" = nur der Wert (ohne Rahmen, waechst mit der Kachel)
};
// Grundriss (Seiten-Art "plan", ui/ui_planpage.cpp): Bereiche in Fahrzeug-Koordinaten 0..1000 – x laengs (0 = vorn),
// y quer (0 = links in Fahrtrichtung). Damit passt derselbe Grundriss auf jede Bildschirmgroesse und auch hochkant.
struct PlanZone {
  std::string n;                  // Name ("Küche", "Bett" …)
  int16_t x = 0, y = 0, w = 0, h = 0;
};
struct PagePlan {
  std::string v;                  // Fahrzeugart: "van" Kastenwagen, "mh" Wohnmobil, "cv" Wohnwagen
  uint16_t l = 600, b = 205;      // Laenge/Breite des Aufbaus in cm (Seitenverhaeltnis der Zeichnung)
  std::vector<PlanZone> z;        // max. 16 Bereiche
};
struct Page {
  std::string id, name;
  bool bg = false;
  std::string kind;   // "" = Kacheln, "gx" = ganze Seite Victron-Uebersicht (ui_gxov.cpp), "heat" = Heizung (ui_heatpage.cpp), "level" = Wasserwaage (ui_levelpage.cpp), "eblock" = E-Block (ui_ebpage.cpp), "boat" = Bootsinstrumente (ui_boatpage.cpp), "weather" = Wetter (ui_weatherpage.cpp), "plan" = Grundriss mit den Kacheln darauf (ui_planpage.cpp), "alarm" = Alarmanlage (ui_alarmpage.cpp); Kacheln bleiben gespeichert
  std::vector<std::string> hide;   // nur "gx": im Webeditor abgewaehlte Tanks/Sensoren (Seite Fuellstaende)
  std::string eisex;   // nur "heat": Schalter/Relais der EisEx-Reglerheizung (Truma DuoControl/MonoControl), leer = kein Knopf
  uint8_t lrot = 0;   // nur "level": Libelle und Fahrzeug gedreht, 0/1/2/3 = 0/90/180/270 Grad im Uhrzeigersinn (Panel quer eingebaut)
  PagePlan plan;     // nur "plan": Grundriss (Fahrzeug + Bereiche), die Kacheln der Seite liegen darauf
  std::vector<Tile> tiles;
};
struct Layout {
  uint32_t rev = 0;
  uint8_t grid = 8;
  std::vector<Page> pages;
  std::map<std::string, std::string> names;   // eigene Anzeigenamen je key
};

void layout_init();                       // LittleFS muss gemountet sein
Layout layout_get();                      // Kopie
Layout layout_names_for(const std::string &key);   // leeres Layout mit nur dem eigenen Namen dieses Schluessels (fuer ui_*_label)
uint32_t layout_version();
std::string layout_json();                // aktueller Stand als JSON
// Speichert Layout aus dem Web-Editor. Rueckgabe: HTTP-Status (200, 400, 409)
int layout_store_json(const char *json, size_t len, bool force, std::string &msg);
void layout_refresh_bg();                 // Hintergrund-Flags neu pruefen (nach Upload)
void layout_set_name(const std::string &key, const std::string &label);
void layout_auto_arrange(const std::vector<ControlView> &all, bool only_missing);
std::string layout_label(const Layout &l, const ControlView &v);   // Anzeigename

// Hintergrundbilder: JPEG 1024x600 je Seite, auf der SD-Karte oder im Flash
std::string bg_store_path(const std::string &page);   // Ziel fuer ein neues Bild
std::string bg_jpg_path(const std::string &page);     // vorhandenes JPEG, leer = keins
bool bg_exists(const std::string &page);
void bg_remove(const std::string &page);
void bg_migrate();                                     // nach sd_begin(): alte Dateien aufraeumen/verschieben
bool bg_jpeg_size(const uint8_t *data, size_t len, int &w, int &h);
// Dekodiertes Bild fuer LVGL (Zwischenspeicher fuer zwei Seiten) – nur aus dem UI-Task benutzen
const lv_img_dsc_t *bg_get(const std::string &page);
void bg_forget(const std::string &page);
