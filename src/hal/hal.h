#pragma once
#include <stdint.h>
#include "../game/platform.h"

namespace hal {

void begin();                                   // bring up every peripheral
bool readTouch(int& x, int& y);                 // px inside the game's 368x448 picture (0..367 x 0..447); false = finger up
void flush(const uint8_t* frame184x224, const uint16_t* palette4);   // 2-bit shades -> RGB565, scaled and placed per board.h
// Panel sleep (AMOLED-1.8: panel power off) + slower CPU while the screen is off; touchOff: the touch chip powered
// down too (put out by a button: a touch can't wake it). Returns true when the panel was started from scratch on
// waking (its picture is gone: send it all).
bool screenPower(bool on, bool touchOff = false);
void setBrightness(uint8_t level);              // 0..255, only sends on change
// Screen off: sleep the processor for up to `ms`. Returns 0 if it didn't sleep (not allowed on this board, on USB
// power, a sound still playing, a button held): wait the old way. 1 = the time ran out, 2 = the touch chip called,
// 3 = the BOOT button. millis() keeps counting through it.
int lightNap(uint32_t ms, bool touchWakes = true);   // touchWakes false: only the timer and BOOT wake it

// audio (runs on its own task; the codec shares the I2C port). platformio.ini builds with -DLF_AUDIO=1.
// With LF_AUDIO 0 the audio code compiles to nothing (smaller firmware, silent).
#ifndef LF_AUDIO
#define LF_AUDIO 0
#endif
void audioBegin();
void audioPlay(lf::Sound s, uint8_t volume);
bool audioIdle();                               // nothing playing or queued, and the audio task is parked (safe to sleep the processor)

// The lf::Platform implementation used by the firmware.
class EspPlatform : public lf::Platform {
 public:
  uint32_t millis() override;
  bool rtcGet(lf::DateTime& dt) override;
  void rtcSet(const lf::DateTime& dt) override;
  bool loadSave(void* buf, uint32_t len) override;
  bool storeSave(const void* buf, uint32_t len) override;
  void playSound(lf::Sound s, uint8_t volume) override;
  uint32_t randomSeed() override;
  bool powerButton() override;
  int batteryPercent() override;
  bool nightByDefault() override;
  bool powerStats(lf::Platform::PowerStats& s) override;
  bool batteryCharging() override;
  bool usbPower() override;
  void setBatteryCare(bool on) override;
};

}  // namespace hal
