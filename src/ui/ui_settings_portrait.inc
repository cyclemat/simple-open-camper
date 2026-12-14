// Einstellungen – Rahmen fuer die HOCHKANT-Firmware (600 x 1024). Nur eingebunden, wenn UI_PORTRAIT (ui_settings.cpp);
// die Quer-Firmwares nutzen weiter den Rahmen mit der Leiste links und uebersetzen diese Datei nicht.
// Aufbau: oben eine waagerechte Leiste (Zurueck + alle Bereiche als Pillen, zum Wischen), darunter der Inhalt in
// voller Breite. Die Bereichsseiten (build_wifi …) und show_section() sind dieselben wie quer: show_section() faerbt
// das gewaehlte Element (Kind 0 = Symbol, Kind 1 = Text) und setzt die Randbreite – hier ist der Rand unten statt
// links, und lv_obj_scroll_to_view() schiebt die Pille waagerecht ins Bild.
// Eigene Datei (statt #if mitten im Quer-Code), damit Quer und Hochkant sauber getrennt bleiben.

static const int PT_NAV_H = 68;   // Hoehe der Leiste oben

void ui_settings_open(int section) {
  ui_detail_close();
  if (s_scr) {
    show_section(section);
    return;
  }
  s_scr = lv_obj_create(nullptr);
  ui_plain(s_scr);
  lv_obj_set_style_bg_color(s_scr, C_BG, 0);
  lv_obj_set_style_bg_opa(s_scr, LV_OPA_COVER, 0);

  lv_obj_t *nav = lv_obj_create(s_scr);
  ui_plain(nav);
  lv_obj_set_size(nav, LV_HOR_RES, PT_NAV_H);
  lv_obj_set_style_bg_color(nav, C_BAR, 0);
  lv_obj_set_style_bg_opa(nav, LV_OPA_COVER, 0);
  lv_obj_set_style_border_side(nav, LV_BORDER_SIDE_BOTTOM, 0);
  lv_obj_set_style_border_width(nav, 1, 0);
  lv_obj_set_style_border_color(nav, C_LINE, 0);
  lv_obj_set_style_pad_hor(nav, 8, 0);
  lv_obj_set_style_pad_ver(nav, 8, 0);
  lv_obj_set_style_pad_column(nav, 6, 0);
  lv_obj_set_flex_flow(nav, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(nav, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  // Leiste scrollt waagerecht (mehr Bereiche als Breite)
  lv_obj_add_flag(nav, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(nav, LV_DIR_HOR);
  lv_obj_set_scrollbar_mode(nav, LV_SCROLLBAR_MODE_OFF);

  // Zurueck: nur Symbol, feste Breite
  lv_obj_t *back = lv_obj_create(nav);
  ui_plain(back);
  lv_obj_add_flag(back, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_size(back, 52, 52);
  lv_obj_set_style_radius(back, 26, 0);
  lv_obj_set_style_bg_color(back, C_FIELD, 0);
  lv_obj_set_style_bg_opa(back, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(back, C_LINE, LV_STATE_PRESSED);
  lv_obj_t *bi = ui_icon(back, ICON_LEFT, F_ICON_S, C_TEXT);
  lv_obj_center(bi);
  lv_obj_add_event_cb(back, back_cb, LV_EVENT_CLICKED, nullptr);

  auto nav_visible = [](int i) {
    if (i == SEC_HYMER && !hymer_enabled() && !WITH_HOBBY) return false;
    if ((i == SEC_BMS || i == SEC_PSTATION || i == SEC_SENSOR || i == SEC_FRIDGE) && !WITH_BMS) return false;
    if (i == SEC_SHELLY_BT && !WITH_SHELLY_BLE) return false;
    if (i == SEC_VOTRONIC && !WITH_VOTRONIC) return false;
    if (i == SEC_ZIGBEE && !WITH_ZB_DIRECT) return false;
    if (i == SEC_RULES && !WITH_RULES) return false;
    return true;
  };
  for (int i = 0; i < SEC_COUNT; i++) {
    // Pille: Symbol + Name nebeneinander, Breite nach Inhalt; gewaehlt = Flaeche + Bernstein-Rand unten
    lv_obj_t *it = lv_obj_create(nav);
    ui_plain(it);
    lv_obj_add_flag(it, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(it, LV_SIZE_CONTENT, 52);
    lv_obj_set_style_radius(it, 12, 0);
    lv_obj_set_style_bg_color(it, C_FIELD, 0);
    lv_obj_set_style_border_side(it, LV_BORDER_SIDE_BOTTOM, 0);
    lv_obj_set_style_border_color(it, C_AMBER, 0);
    lv_obj_set_style_pad_hor(it, 14, 0);
    lv_obj_set_style_pad_column(it, 8, 0);
    lv_obj_set_flex_flow(it, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(it, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    ui_icon(it, NAV_ICONS[i], F_ICON_S, C_TEXT2);    // Kind 0 (show_section faerbt es)
    ui_label(it, NAV_TITLES[i], F_BODY, C_TEXT2);     // Kind 1
    lv_obj_add_event_cb(it, nav_cb, LV_EVENT_CLICKED, (void *)(intptr_t)i);
    s_nav_items[i] = it;
    if (!nav_visible(i)) lv_obj_add_flag(it, LV_OBJ_FLAG_HIDDEN);   // nicht eingebaut
  }

  s_content = lv_obj_create(s_scr);
  ui_plain(s_content);
  lv_obj_set_pos(s_content, 0, PT_NAV_H);
  lv_obj_set_size(s_content, LV_HOR_RES, LV_VER_RES - PT_NAV_H);
  lv_obj_set_style_pad_all(s_content, 24, 0);
  lv_obj_set_style_pad_row(s_content, 14, 0);
  lv_obj_set_flex_flow(s_content, LV_FLEX_FLOW_COLUMN);
  lv_obj_add_flag(s_content, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(s_content, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(s_content, LV_SCROLLBAR_MODE_ACTIVE);

  lv_scr_load(s_scr);
  show_section(section);
}
