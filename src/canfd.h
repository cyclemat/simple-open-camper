// CAN FD ueber einen Zusatzbaustein Microchip MCP2518FD (bzw. MCP2517FD) am SPI-Bus. BETA, an keinem Modul getestet.
// Der CAN-Baustein im ESP32 (TWAI) kann nur klassisches CAN 2.0 (bis 8 Byte, bis 1 Mbit/s); CAN FD (bis 64 Byte,
// schnellerer Datenteil) braucht diesen eigenen Controller. Eigene Umsetzung nach dem Microchip-Datenblatt
// (DS20006027), keine Bibliothek.
//
// NUR MIT SCHALTER (Nutzer 2026-12-26: "alles nur mit Schalter mitbauen"):
//   WITH_CANFD=1     Modul mitbauen. Ab Werk aus; laeuft erst, wenn eingeschaltet und die Pins eingetragen sind.
//                    Dann NUR MITHOEREN: der Baustein sendet nichts, bestaetigt nichts, schickt keine Fehlerrahmen.
//   WITH_CANFD_TX=1  zusaetzlich Senden mitbauen (braucht WITH_CANFD=1). Auch dann ab Werk aus: Senden muss in der
//                    Weboberflaeche einzeln erlaubt werden (mit Rueckfrage). Ein Teilnehmer mit falscher Bitrate stoert
//                    den ganzen Bus – am Fahrzeug nur mit Wissen, was am Bus haengt.
// In keiner fertigen Firmware (Release, Online-Flasher) eingeschaltet; zum Selbstbauen z. B. env:crowpanel-p4-canfd.
//
// Hardware: MCP2518FD-Modul mit CAN-FD-tauglichem Transceiver (z. B. MCP2562FD, ATA6563, TJA1462) und Quarz 40 MHz
// (20 MHz bzw. 4 MHz mit PLL gehen auch). Anschluss SCK, MOSI, MISO, CS, INT (INT kann fehlen, dann wird abgefragt),
// 3,3 V und GND. Eigener SPI-Bus SPI3 (HSPI) – derselbe wie der CC1101, beide zusammen gehen nicht.
// Speicher: Task "canfd" (3 KB Stack) nur, solange der Bus laeuft; Puffer liegen im RAM des MCP2518FD.
#pragma once
#include <stdint.h>
#include <functional>
#include <string>
#include <vector>

#ifndef WITH_CANFD
#define WITH_CANFD 0
#endif
#ifndef WITH_CANFD_TX
#define WITH_CANFD_TX 0
#endif
#if WITH_CANFD_TX && !WITH_CANFD
#error "WITH_CANFD_TX braucht WITH_CANFD=1"
#endif

struct CanFdFrame {
  uint32_t id = 0;          // 11 bzw. 29 Bit
  bool ext = false;         // 29-Bit-Kennung
  bool fd = false;          // CAN-FD-Rahmen (sonst klassisch)
  bool brs = false;         // Datenteil mit hoher Bitrate
  bool esi = false;         // Sender im Fehlerzustand "passiv"
  bool rtr = false;         // Anforderungsrahmen (nur klassisch)
  uint8_t len = 0;          // 0..64
  uint8_t data[64] = {};
  uint32_t ms = 0;          // Empfangszeit (millis)
};

struct CanFdCfg {
  bool on = false;                // ab Werk aus
  int8_t sck = -1, miso = -1, mosi = -1, cs = -1;
  int8_t irq = -1;                // INT des MCP2518FD (-1 = keiner, dann alle 2 ms abfragen)
  uint8_t xtal = 40;              // Quarz in MHz: 40, 20 oder 4 (4 MHz mit PLL auf 40 MHz)
  uint32_t bitrate = 500000;      // Kopf (Arbitrierung): 125000, 250000, 500000, 1000000
  uint32_t dbitrate = 2000000;    // Datenteil: 1, 2, 4, 5 oder 8 Mbit/s (nicht kleiner als bitrate)
  bool tx = false;                // Senden erlaubt (nur mit WITH_CANFD_TX wirksam), ab Werk aus
};

struct CanFdStatus {
  bool available = false;         // Firmware mit WITH_CANFD
  bool tx_built = false;          // Firmware mit WITH_CANFD_TX
  bool running = false;
  bool found = false;             // Baustein antwortet
  bool listen = true;             // laeuft nur mithoerend
  std::string state;              // "aus", "läuft (nur mithören)", "Baustein antwortet nicht", ...
  uint32_t rx = 0, rx_fd = 0, tx = 0, lost = 0, bus_errors = 0;
  uint8_t rec = 0, tec = 0;       // Fehlerzaehler Empfang/Senden
};

using CanFdHandler = std::function<void(const CanFdFrame &)>;

#if WITH_CANFD
void canfd_begin();                              // liest die Einstellung, startet nur wenn eingeschaltet
CanFdCfg canfd_cfg();
std::string canfd_set(const CanFdCfg &c);        // pruefen, speichern (NVS "canfd"), anwenden; "" oder Fehlertext
CanFdStatus canfd_status();
// Nachrichten abonnieren: (id & mask) == (want & mask). Aufruf im CAN-FD-Task – kurz halten, nichts an LVGL.
int canfd_subscribe(uint32_t want, uint32_t mask, CanFdHandler h, const char *who = nullptr);
void canfd_unsubscribe(int handle);
bool canfd_send(const CanFdFrame &f);            // false: nicht mitgebaut, nicht erlaubt, aus oder Puffer voll
void canfd_force_listen(bool on);                // Bus-Mitschnitt: waehrenddessen nur mithoeren
std::string canfd_port();                        // "SPI SCK 1 MOSI 2 MISO 3 CS 4 INT 5, 500k/2M" fuer Log und Bericht
void canfd_debug(const char *args);              // serieller Befehl "canfd"
#else
inline void canfd_begin() {}
inline CanFdCfg canfd_cfg() { return CanFdCfg(); }
inline std::string canfd_set(const CanFdCfg &) { return "CAN FD ist in dieser Firmware nicht enthalten"; }
inline CanFdStatus canfd_status() {
  CanFdStatus s;
  s.state = "nicht enthalten";
  return s;
}
inline int canfd_subscribe(uint32_t, uint32_t, CanFdHandler, const char * = nullptr) { return 0; }
inline void canfd_unsubscribe(int) {}
inline bool canfd_send(const CanFdFrame &) { return false; }
inline void canfd_force_listen(bool) {}
inline std::string canfd_port() { return ""; }
inline void canfd_debug(const char *) {}
#endif
std::string canfd_frame_text(const CanFdFrame &f);   // "18FF50E5 FD BRS [12] 01 02 …" fuer Diagnose
uint8_t canfd_dlc_len(uint8_t dlc);                  // DLC 0..15 -> 0..64 Byte
uint8_t canfd_len_dlc(uint8_t len);                  // Laenge -> kleinster passender DLC
