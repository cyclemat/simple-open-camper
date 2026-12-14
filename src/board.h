// Hardware-Schicht: RGB-Panel, Touch (GT911), IO-Erweiterung (CH32V003), LVGL-Anbindung
#pragma once
#include <stdint.h>
#include <time.h>
#include <lvgl.h>

bool board_init();                         // komplette Initialisierung inkl. lv_init()
void board_set_backlight(uint8_t pct);     // 0 = aus, 1..100 %
uint8_t board_backlight();                 // zuletzt gesetzte Nutzerhelligkeit
void board_dim(uint8_t pct);               // Ruhezustand (0 = Display aus)
void board_wake();                         // Ruhezustand beenden
bool board_is_dimmed();
float board_battery_voltage();             // Volt, < 0 wenn nicht lesbar
void board_exio_debug(const char *arg);    // Waveshare 7B (CH32V003): serieller Befehl "exio"
// Uhrenchip (PCF85063 an I2C 0x51), falls bestueckt. Zeit in UTC.
bool board_rtc_present();
bool board_rtc_read(time_t &utc);          // false = kein Chip oder Zeit ungueltig (Oszillator war aus)
void board_rtc_write(time_t utc);
bool board_touch_ok();
void board_sd_select(bool on);             // CS der SD-Karte (am IO-Expander)
const char *board_touch_info();
// Drehknopf mit Taster (nur Boards mit UI_KNOB, z. B. CrowPanel 1.46")
int board_knob_take();                     // Rasten seit dem letzten Aufruf (+ im Uhrzeigersinn, - dagegen)
int board_knob_button();                   // 0 nichts, 1 kurz, 2 lang gedrueckt (>= 0,8 s) – je Druck einmal
// LED-Ring (nur Boards mit UI_LEDRING): n Farben 0xRRGGBB, schon mit Helligkeit verrechnet; alle 0 = Ring stromlos
void board_ring_show(const uint32_t *rgb, int n);
void *board_framebuffer();
// Hochkant-Firmware (P4, UI_PORTRAIT): Bildspeicher in Panel-Lage, dazu Panelbreite/-hoehe und Drehung (90/270)
void *board_framebuffer_rot(int *pw, int *ph, int *rot);
// Serieller Befehl "lcd" (nur ESP32-S3-Panels mit RGB-Display, board.cpp): Pixeltakt live, Puffer/Flanken gespeichert
void board_lcd_cmd(const char *args);
// Eigene Auswertung der Beruehrungen (bis zu zwei Finger, n = 0 losgelassen).
// Rueckgabe true = verbraucht: weder aufwecken noch an LVGL weitergeben. nullptr = aus.
typedef bool (*BoardTouchHook)(uint8_t n, const int16_t *x, const int16_t *y);
void board_set_touch_hook(BoardTouchHook h);                 // Bildspeicher (RGB565, im PSRAM) – nur fuer Diagnose
// Freier I2C-Bus fuer Zusatzbausteine (nur P4: Stecker CN4 bzw. J13 HY2.0, derselbe Bus wie Touch/Uhr), gesperrt
// gegen gleichzeitige Zugriffe. reg < 0 = ohne Registerzeiger lesen. Andere Boards: nicht vorhanden.
bool board_i2c_probe(uint8_t addr);
bool board_i2c_write(uint8_t addr, const uint8_t *d, size_t n);
bool board_i2c_read(uint8_t addr, int reg, uint8_t *buf, size_t n);
// Waveshare 7"/7B: eingebauter CAN teilt sich GPIO 19/20 mit USB – true = CAN, false = USB (Vorgabe). Nur Boards mit
// CAN_USB_SHARED (app_config.h, board.cpp); aufgerufen von can.cpp.
void board_can_select(bool can);
// Galvanisch getrennte Ein-/Ausgaenge an der Schraubklemme (Waveshare 4.3B: je 2, Beta). Andere Boards: keine.
#if defined(BOARD_WS43B) && BOARD_WS43B
int board_dio_count();
int board_di_read(int i);                  // 1 = angesteuert, 0 = nicht, -1 = nicht lesbar
void board_do_set(int i, bool on);         // Ausgang (Optokoppler, schaltet nach Masse, bis 450 mA)
bool board_do_get(int i);
#else
inline int board_dio_count() { return 0; }
inline int board_di_read(int) { return -1; }
inline void board_do_set(int, bool) {}
inline bool board_do_get(int) { return false; }
#endif
