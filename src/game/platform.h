// Everything the portable game core needs from the outside world.
// The ESP32 firmware (src/hal) and the PC simulator (sim/) each implement this.
#pragma once
#include <stdint.h>

namespace lf {

enum Sound : uint16_t {
  SND_TAP, SND_COO_SOFT, SND_COO, SND_COO_LOUD, SND_PET, SND_EAT, SND_COIN,
  SND_SCOOP, SND_BLOW, SND_BOING, SND_WIN, SND_LOSE, SND_SAD, SND_MELT,
  SND_SCRATCH, SND_YAWN, SND_POOF, SND_GRUMBLE,
  SND_KEY, SND_MENU, SND_BACK, SND_PAGE, SND_NOPE, SND_LIGHT_ON, SND_LIGHT_OFF,
  SND_SICK, SND_GULP, SND_MEDS, SND_HEART, SND_PLOP, SND_SCRUB,
  SND_BUBBLE, SND_SPLAT, SND_SPARKLE, SND_BOUNCE, SND_STRETCH,
  SND_WHOOSH, SND_LOCK, SND_UNLOCK, SND_LEVEL, SND_YUM, SND_BEAM,
  // petting: each look's own happy noise (SND_PET above is Lil Blob's; Game::petSound picks)
  SND_PET_BLOBBERT, SND_PET_MOCHI, SND_PET_CHEEKS,
  SND_PET_BEAN, SND_PET_BUN, SND_PET_NETI, SND_PET_SPROUT, SND_PET_SLOSH, SND_PET_WOBBLES, SND_PET_MALLOW, SND_PET_TOASTY,
  SND_PET_DAPPER, SND_PET_LOAF, SND_PET_PUDDLE, SND_PET_JELLY, SND_PET_SPIKY, SND_PET_PUFF,
  SND_PET_MARSHY, SND_PET_BOOP, SND_PET_FUBZ, SND_PET_NIMBUS, SND_PET_BALLBOI,
  SND_PET_BIG_BLOBBERT, SND_PET_BIG_BALLBOI, SND_PET_ALIEN_CAT,
  SND_TITLE1, SND_TITLE2, SND_TITLE3, SND_TITLE4, SND_TITLE5, SND_TITLE6, SND_TITLE7, SND_TITLE8,   // (what each one sounds like: synth.cpp)
  // every look's own meal, trip to the box, YEET set and the secret looks' voices (names and notes: scene_sounds.inc)
#define X1(name, ...) SND_##name,
#define X2(name, ...) SND_##name,
#define XP(name, ...) SND_##name,
#include "scene_sounds.inc"
#undef X1
#undef X2
#undef XP
  SND_COUNT
};

struct DateTime {
  uint16_t year;   // 2000..2099
  uint8_t month;   // 1..12
  uint8_t day;     // 1..31
  uint8_t hour;    // 0..23
  uint8_t minute;
  uint8_t second;
};

class Platform {
 public:
  virtual ~Platform() {}
  virtual uint32_t millis() = 0;
  // True once per press of the device's PWR or BOOT button (screen on/off).
  virtual bool powerButton() { return false; }
  // The device's battery: charge left in percent (0..100), or -1 if it can't be read / there is none.
  // Power check (Settings > Battery): how the device has been looking after its battery since it started.
  struct PowerStats {
    uint32_t upS = 0, asleepS = 0;          // seconds since start; of those, seconds the processor was asleep
    uint32_t naps = 0, napsTouch = 0, napsButton = 0;   // times it slept (screen off); woken early by a touch / BOOT
    uint32_t skipUsb = 0, skipSound = 0, skipButton = 0;   // screen-off moments it stayed awake instead, and why
    bool usb = false;                        // it thinks power is coming in over USB (then it never sleeps)
    uint32_t pmuFail = 0;                    // times the power chip didn't answer when asked about USB
    int pmuStatus = -1;                      // the power chip's status byte, as read (-1: no power chip)
    int dcdcMode = -1;                       // its register 0x81 (the DCDCs' PWM/PFM mode); -1 not read
    int battMv = -1;                         // the battery's voltage, mV
    int touchLp = -1;                        // its doze scan settings as read back: window << 8 | frequency; -1 not read
    int touch = 0;                           // the touch chip with the screen off: 0 not yet, 1 dozing, 2 not confirmed, 3 powered down
    int rails = -1;                          // its output on/off registers: 0x80 (DCDCs) << 8 | 0x90 (LDOs); -1 not read
    int cpuMhz = 0;
    int battStart = -1; uint32_t battStartS = 0;   // the battery when it was first read, and when (seconds since start)
  };
  virtual bool powerStats(PowerStats& s) { (void)s; return false; }   // false: nothing to show (the simulator, the web)
  virtual int batteryPercent() { return -1; }
  virtual bool batteryCharging() { return false; }
  // Battery care (Settings; on unless the player turns it off): the charger stops at about 80-85% so a device left
  // on its charger overnight isn't held at full voltage. While on, batteryPercent() counts that limit as 100%; off,
  // it is the real level again. Called at start and whenever the setting changes. (Devices without a charger: nothing.)
  virtual void setBatteryCare(bool on) { (void)on; }
  // Is power coming in over USB right now (charging or already full)? Read fresh: see the plug-in guard in Game::frame.
  virtual bool usbPower() { return false; }
  // Battery-backed clock. Returns false if the clock lost power / was never set.
  virtual bool rtcGet(DateTime& dt) = 0;
  virtual void rtcSet(const DateTime& dt) = 0;
  // True where the clock is the host's and not the player's to set (the browser page reads the computer's on every
  // load): the game then never shows the clock page. (Set there, the game's clock and the computer's came apart, and
  // time away could be skipped or made up.)
  virtual bool clockFromHost() { return false; }
  virtual bool nightByDefault() { return false; }   // the screen starts on NIGHT (AMOLED: a dark picture costs far less)
  // Whether the Auto off timer (Settings) may turn the screen off after a few untouched seconds. The device says
  // yes. The browser page and the simulator's scripted tests say no: they leave the screen alone for long
  // stretches (the screen still goes off after 3 untouched minutes).
  virtual bool idleAutoOff() { return true; }
  // A fresh save's Auto off starts on Never (the browser page: nothing there runs on a battery, and a screen that
  // dims and goes dark while it is being watched looks broken). The devices say no: theirs starts at 30 Sec.
  virtual bool stayOnByDefault() { return false; }
  // Persistent storage of one blob.
  virtual bool loadSave(void* buf, uint32_t len) = 0;   // true only if exactly len bytes were read
  virtual bool storeSave(const void* buf, uint32_t len) = 0;
  virtual void playSound(Sound s, uint8_t volume) = 0;  // volume 1..5 (0 is never sent)
  virtual uint32_t randomSeed() = 0;
};

// Seconds since 2000-01-01 00:00:00 (local wall-clock time; no time zones needed).
uint32_t toEpoch(const DateTime& dt);
DateTime fromEpoch(uint32_t e);

}  // namespace lf
