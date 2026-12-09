#include "save.h"
#include <string.h>

namespace lf {

uint32_t crc32(const uint8_t* p, uint32_t n) {
  uint32_t c = 0xFFFFFFFFu;
  for (uint32_t i = 0; i < n; i++) {
    c ^= p[i];
    for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
  }
  return ~c;
}

void saveDefaults(SaveData& s) {
  memset(&s, 0, sizeof(s));
  s.magic = SAVE_MAGIC;
  s.version = SAVE_VERSION;
  s.size = sizeof(SaveData);
  s.mode = MODE_UNSET;
  s.volume = 4;   // (0..5; the steps are in hal/audio.cpp)
  s.brightness = 4;   // (1..5. It was 2: the backlight is the biggest draw with the screen on, so a new save uses more now)
  s.eq[2] = 3;              // Auto off: 30 Sec until the player changes it (see AUTO_OFF_MS)
  // A fresh save needs none of the one-time upgrades for old saves. (Erase everything used to leave FIX_SICK and
  // FIX_LOCK unset, so the next restart ran those upgrades on the new fella: its sicknesses wiped, its LOCK opened.)
  s.fixes = FIX_SICK | FIX_LOCK | FIX_AUTOOFF | FIX_BODY | FIX_WEAR;
}

void saveSeal(SaveData& s) {
  s.magic = SAVE_MAGIC;
  s.version = SAVE_VERSION;
  s.size = sizeof(SaveData);
  s.crc = crc32(reinterpret_cast<const uint8_t*>(&s) + 12, sizeof(SaveData) - 12);
}

bool saveValid(const SaveData& s) {
  if (s.magic != SAVE_MAGIC || s.version != SAVE_VERSION || s.size != sizeof(SaveData)) return false;
  return s.crc == crc32(reinterpret_cast<const uint8_t*>(&s) + 12, sizeof(SaveData) - 12);
}

}  // namespace lf
