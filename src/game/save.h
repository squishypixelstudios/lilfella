// Persistent game data. One flat POD blob with magic/version/CRC.
#pragma once
#include "pet.h"
#include <stddef.h>

namespace lf {

constexpr uint32_t SAVE_MAGIC = 0xC47F00D5u;
constexpr uint16_t SAVE_VERSION = 8;   // 8: unused care counters taken out of PetData (older saves start fresh)
constexpr int HALL_MAX = 10;   // fellas the Old friends log remembers: HALL_MAIN in hall[], then hall9 and hall10 (read them with friendAt)
constexpr int HALL_MAIN = 8;

// The layout is fixed so saves from every earlier build keep loading. Bytes no longer used (left over from an
// earlier game) are kept as reserved space; static_asserts below pin every field to its place.
struct SaveData {
  uint32_t magic;
  uint16_t version;
  uint16_t size;
  uint32_t crc;            // CRC32 of everything after this field

  uint8_t mode;            // Mode (MODE_UNSET = a brand new device: the clock page comes first)
  uint8_t volume;          // 0..5 (0 = off)
  uint8_t brightness;      // 1..5
  uint8_t reserved0[3];
  uint8_t clockSet;        // user confirmed the clock
  uint8_t hallCount;       // entries in the Old friends log (0..HALL_MAX)
  uint8_t reserved1[4];
  uint32_t unused0;        // reserved (was the bubbles currency)
  uint8_t reserved2[5];
  uint8_t hasBlob;         // 0 until the dropper is filled (a name picked)
  uint8_t reserved3[2];
  HallEntry hall10;        // the 10th old friend (reserved before v1.1.9: whatever is in here means nothing until hallCount says 10)
  uint8_t eq[4];           // [0] palette (1 = night), [1] touch debug, [2] auto off (see AUTO_OFF_MS), [3] battery care (0 on, 1 off)
  uint8_t reserved4[8];

  uint32_t lastSeen;       // epoch seconds (local) at last save
  uint32_t fallbackClock;  // used if the RTC is unavailable

  uint32_t lifeFed, lifeGames, lifeUnused, lifeGifts, lifeBlobs;   // lifetime counts (lifeUnused: reserved, was a bubbles count)

  HallEntry hall[HALL_MAIN];  // the Old friends log, newest first (the 9th and 10th are hall9 and hall10, where there was room)
  PetData pet;
  uint32_t journal;        // the Journal: bit f set = that look (Form f) has been raised (Lil Blob always counts)
  uint16_t yeetBest;       // YEET: the farthest launch ever (metres)
  uint8_t sickCount;       // this fella's sicknesses so far (the starter bug doesn't count)
  uint8_t fixes;           // one-time save upgrades done (FIX_ bits)
  // Woken up in their sleep hours (Game::nightWake). This fella's, cleared for a new one.
  uint8_t nightWakes;      // unneeded wake-ups this night (cleared in the morning)
  uint8_t wakeLoss;        // trust they cost this night; kept through the next day while CLOCK? asks (a clock set then gives it back)
  uint8_t nightFlags;      // NF_ bits
  uint8_t reserved5;
  HallEntry hall9;         // the 9th old friend (these bytes were reserved, and 0, in every save before v1.1.9)

  HallEntry& friendAt(int i) { return i < HALL_MAIN ? hall[i] : i == HALL_MAIN ? hall9 : hall10; }   // 0 = the newest .. HALL_MAX - 1
};
constexpr uint8_t NF_CLOCK_ASK = 1;   // the morning after 3+ wake-ups: the call icon asks CLOCK? (until the next night)
constexpr uint8_t NF_FORGIVEN = 2;    // the clock was set for a CLOCK? and the night's trust given back: only once a fella
constexpr uint8_t FIX_SICK = 1;   // v0.07: sickness reworked, bubbles gone
constexpr uint8_t FIX_LOCK = 2;   // v0.08: training gone; its save byte (PetData::pad0[1]) is the LOCK now
constexpr uint8_t FIX_BODY = 8;      // the body clock uses bytes that held energy before v0.10: cleared once
constexpr uint8_t FIX_NIGHT = 16;    // the screen's default (NIGHT on an AMOLED) has been applied to this save once
constexpr uint8_t FIX_WEAR = 32;     // the hidden wear uses bytes that were the body clock's (v1.0.7-v1.0.8 left numbers there): cleared once
constexpr uint8_t FIX_NIGHTWAKE = 64;   // the night wake-up bytes (were reserved5): cleared once
constexpr uint8_t FIX_AUTOOFF = 4;   // v1.0.1: Auto off no longer waits for the device to lie flat; the old default (5 Sec) becomes 30 Sec
static_assert(offsetof(SaveData, mode) == 12 && offsetof(SaveData, clockSet) == 18 && offsetof(SaveData, unused0) == 24 &&
              offsetof(SaveData, hasBlob) == 33 && offsetof(SaveData, eq) == 56 && offsetof(SaveData, lastSeen) == 68 &&
              offsetof(SaveData, lifeFed) == 76 && offsetof(SaveData, hall) == 96 && offsetof(SaveData, pet) == 256 &&
              offsetof(SaveData, journal) == 348 && offsetof(SaveData, yeetBest) == 352 &&
              offsetof(SaveData, nightFlags) == 358 && offsetof(SaveData, hall9) == 360 && offsetof(SaveData, hall10) == 36 && sizeof(HallEntry) == 20 && sizeof(SaveData) == 380, "the save layout must not change (old saves would be lost)");

void saveDefaults(SaveData& s);
void saveSeal(SaveData& s);
bool saveValid(const SaveData& s);
uint32_t crc32(const uint8_t* p, uint32_t n);

}  // namespace lf
