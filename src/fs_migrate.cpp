// Umstieg auf eine neue Speicheraufteilung ohne Datenverlust – siehe fs_migrate.h. Beta: an keinem Geraet getestet.
#include "fs_migrate.h"
#include <Arduino.h>
#include <dirent.h>
#include <string.h>
#include <sys/stat.h>
#include <string>
#include <vector>
#include "esp_flash.h"
#include "esp_heap_caps.h"
#include "esp_image_format.h"
#include "esp_littlefs.h"
#include "esp_ota_ops.h"
#include "esp_partition.h"

namespace {

// Dateisysteme frueherer Aufteilungen, neueste zuerst:
//   partitions_p4.csv (2 x 6 MB: P4 0.2.7–0.2.64, S3 seit 0.2.27): ab 0xC10000, 3,875 MB
//   partitions.csv    (2 x 4 MB, bis 0.2.26):                       ab 0x810000, 7,875 MB
struct OldFs {
  uint32_t addr, size;
};
const OldFs OLD_FS[] = {{0xC10000, 0x3E0000}, {0x810000, 0x7E0000}};
uint32_t OLD_ADDR = 0, OLD_SIZE = 0;   // die gefundene alte Aufteilung
size_t MAX_TOTAL = 0;                  // hoechstens ~80 % des neuen Dateisystems (Platz fuer LittleFS selbst)
const char *OLD_BASE = "/oldfs";
const char *NEW_BASE = "/littlefs";     // Einhaengepunkt von LittleFS (Arduino)

struct Rec {
  std::string path;   // ab "/" relativ zum Dateisystem
  uint8_t *data = nullptr;
  size_t len = 0;
  bool dir = false;
};
std::vector<Rec> *s_recs = nullptr;
size_t s_total = 0, s_skipped = 0;
esp_partition_t s_old;   // nicht in der Partitionstabelle (ueberlappt die neue): nur lesend fuer esp_littlefs

bool overlaps_old(uint32_t a, uint32_t n) { return a < OLD_ADDR + OLD_SIZE && OLD_ADDR < a + n; }

// steht am Anfang dieses Programmbereichs ein Programm? Dann wurde er beschrieben (altes Dateisystem beschaedigt).
bool has_app(const esp_partition_t *p) {
  esp_image_header_t h;
  if (esp_partition_read(p, 0, &h, sizeof(h)) != ESP_OK) return false;
#ifdef CONFIG_IDF_FIRMWARE_CHIP_ID
  return h.magic == ESP_IMAGE_HEADER_MAGIC && h.chip_id == CONFIG_IDF_FIRMWARE_CHIP_ID;
#else
  return h.magic == ESP_IMAGE_HEADER_MAGIC;
#endif
}

// LittleFS-Kennung "littlefs" im Superblock (Block 0 oder 1)
bool old_superblock() {
  static const char MAGIC[] = "littlefs";
  uint8_t b[64];
  for (uint32_t blk = 0; blk < 2; blk++) {
    if (esp_flash_read(nullptr, b, OLD_ADDR + blk * 4096, sizeof(b)) != ESP_OK) continue;
    for (size_t i = 0; i + 8 <= sizeof(b); i++)
      if (!memcmp(b + i, MAGIC, 8)) return true;
  }
  return false;
}

void walk(const std::string &rel) {
  std::string full = std::string(OLD_BASE) + rel;
  DIR *d = opendir(full.c_str());
  if (!d) return;
  while (dirent *e = readdir(d)) {
    std::string name = e->d_name;
    if (name == "." || name == "..") continue;
    std::string r = rel + "/" + name, f = std::string(OLD_BASE) + r;
    struct stat st;
    if (stat(f.c_str(), &st) != 0) continue;
    if (S_ISDIR(st.st_mode)) {
      Rec x;
      x.path = r;
      x.dir = true;
      s_recs->push_back(x);
      walk(r);
      continue;
    }
    size_t n = st.st_size;
    if (s_total + n > MAX_TOTAL) {
      s_skipped++;
      log_w("Umzug: %s (%u Byte) passt nicht mehr ins neue Dateisystem", r.c_str(), (unsigned)n);
      continue;
    }
    uint8_t *b = nullptr;
    if (n) {
      b = (uint8_t *)heap_caps_malloc(n, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT);
      if (!b && n <= 16384) b = (uint8_t *)malloc(n);
      if (!b) {
        s_skipped++;
        continue;
      }
      FILE *fp = fopen(f.c_str(), "rb");
      size_t got = fp ? fread(b, 1, n, fp) : 0;
      if (fp) fclose(fp);
      if (got != n) {
        heap_caps_free(b);
        s_skipped++;
        continue;
      }
    }
    Rec x;
    x.path = r;
    x.data = b;
    x.len = n;
    s_recs->push_back(x);
    s_total += n;
  }
  closedir(d);
}

void free_all() {
  if (!s_recs) return;
  for (auto &r : *s_recs) heap_caps_free(r.data);
  delete s_recs;
  s_recs = nullptr;
  s_total = 0;
}

}  // namespace

size_t fs_migrate_collect() {
  const esp_partition_t *cur = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, nullptr);
  if (!cur) return 0;
  uint32_t flash = 0;
  if (esp_flash_get_size(nullptr, &flash) != ESP_OK) return 0;
  const esp_partition_t *run = esp_ota_get_running_partition();
  MAX_TOTAL = cur->size / 10 * 8;
  bool found = false;
  for (const OldFs &o : OLD_FS) {
    // das laufende Dateisystem liegt dort (= diese Aufteilung ist die aktuelle) oder der Flash ist zu klein
    if (cur->address == o.addr || flash < o.addr + o.size) continue;
    OLD_ADDR = o.addr;
    OLD_SIZE = o.size;
    if (run && overlaps_old(run->address, run->size)) continue;
    bool written = false;
    esp_partition_iterator_t it = esp_partition_find(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_ANY, nullptr);
    while (it) {
      const esp_partition_t *p = esp_partition_get(it);
      if (p != run && overlaps_old(p->address, p->size) && has_app(p)) written = true;
      it = esp_partition_next(it);
    }
    esp_partition_iterator_release(it);
    if (written) {
      log_w("Umzug: zweiter Programmbereich schon beschrieben – altes Dateisystem an 0x%06lx nicht mehr vollstaendig",
            (unsigned long)o.addr);
      continue;
    }
    if (!old_superblock()) continue;   // nach "Komplett" geloescht oder nie benutzt
    found = true;
    break;
  }
  if (!found) return 0;
  log_w("Umzug: altes Dateisystem an 0x%06lx gefunden", (unsigned long)OLD_ADDR);
  memset(&s_old, 0, sizeof(s_old));
  s_old.flash_chip = esp_flash_default_chip;
  s_old.type = ESP_PARTITION_TYPE_DATA;
  s_old.subtype = ESP_PARTITION_SUBTYPE_DATA_SPIFFS;
  s_old.address = OLD_ADDR;
  s_old.size = OLD_SIZE;
  s_old.erase_size = 4096;
  strcpy(s_old.label, "oldfs");
  s_old.readonly = true;   // esp_partition_write/erase lehnen ab
  esp_vfs_littlefs_conf_t c = {};
  c.base_path = OLD_BASE;
  c.partition = &s_old;
  c.read_only = 1;
  c.format_if_mount_failed = 0;
  if (esp_vfs_littlefs_register(&c) != ESP_OK) {
    log_w("Umzug: altes Dateisystem liess sich nicht einbinden");
    return 0;
  }
  s_recs = new std::vector<Rec>();
  s_skipped = 0;
  walk("");
  esp_vfs_littlefs_unregister_partition(&s_old);
  size_t files = 0;
  for (auto &r : *s_recs) files += !r.dir;
  log_w("Umzug: altes Dateisystem gelesen – %u Dateien, %u KB, %u uebersprungen", (unsigned)files,
        (unsigned)(s_total / 1024), (unsigned)s_skipped);
  if (s_recs->empty()) free_all();
  return files;
}

void fs_migrate_restore() {
  if (!s_recs) return;
  size_t ok = 0, bad = 0;
  for (auto &r : *s_recs) {
    std::string f = std::string(NEW_BASE) + r.path;
    if (r.dir) {
      mkdir(f.c_str(), 0775);
      continue;
    }
    FILE *fp = fopen(f.c_str(), "wb");
    bool good = fp && (!r.len || fwrite(r.data, 1, r.len, fp) == r.len);
    if (fp) fclose(fp);
    good ? ok++ : bad++;
  }
  log_w("Umzug: %u Dateien ins neue Dateisystem geschrieben, %u Fehler", (unsigned)ok, (unsigned)bad);
  free_all();
}
