// Lil Fella - firmware entry point (the three Waveshare boards in platformio.ini; hal/board.h says which).
#include <Arduino.h>
#include "hal/hal.h"
#include "game/game.h"

static lf::Frame frame;           // 184x224 shades (one byte each, ~41 KB)
static hal::EspPlatform platform;
static lf::Game game(&platform);

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.printf("\n[boot] Lil Fella v%s\n", lf::LF_VERSION);
  hal::begin();
  game.begin();
  game.frame(frame, false, 0, 0);
  hal::flush(frame.px, game.palette().c);
  hal::setBrightness(game.brightness());
}

// Touch is also polled while the loop waits between frames, so a quick tap that starts and ends between two
// frames still reaches the game (as one frame of "down" at the spot it touched, then "up").
static bool tapLatched = false;
static int latchX = 0, latchY = 0;

// With the screen off a touch only has to wake it, so the controller is asked every 25 ms instead of every 8 ms:
// a third of the I2C traffic while idle, and still far quicker than any tap.
static void waitPollingTouch(uint32_t ms, bool wasDown, uint32_t every) {
  const uint32_t t0 = millis();
  while (millis() - t0 < ms) {
    int x, y;
    if (!wasDown && !tapLatched && game.touchWakes() && hal::readTouch(x, y)) { tapLatched = true; latchX = x; latchY = y; }
    const uint32_t left = ms - (millis() - t0);
    delay(left < every ? (left ? left : 1) : every);
  }
}

void loop() {
  const uint32_t t0 = millis();
  int tx = 0, ty = 0;
  bool down = hal::readTouch(tx, ty);
  if (tapLatched) {
    if (!down) { down = true; tx = latchX; ty = latchY; }   // it was already lifted: show the press for one frame
    tapLatched = false;
  }
  bool refresh = game.frame(frame, down, tx, ty);
  if (game.displayOn() && hal::screenPower(true)) refresh = true;   // waking: panel and CPU back up before the picture goes out
                                                                    // (a panel started from scratch needs the whole picture)
  if (refresh) hal::flush(frame.px, game.palette().c);   // flush first, then brightness: no flash of a stale image on wake
  hal::setBrightness(game.brightness());
  if (!game.displayOn() && game.brightness() == 0) hal::screenPower(false, !game.touchWakes());   // dark: the panel sleeps (and the touch chip, if a button put it out)
  // Screen off: the processor sleeps 3 seconds at a time (hal::lightNap), woken early by a touch or BOOT; the game is
  // run once each time it wakes (it takes the whole 3 seconds in one step). The PWR key is read at each wake-up, so it
  // answers within 3 s. Where that isn't allowed (on USB power, a
  // sound still playing, a board without it) it's the old 10 Hz loop.
  if (!game.displayOn() && game.brightness() == 0) {
    const int nap = hal::lightNap(3000, game.touchWakes());   // (every 3 s: each wake-up costs ~40 ms awake; it was 2 s)   // (put out with the button: a touch doesn't even wake the processor)
    if (nap == 2) {   // the touch chip called: if the finger is already gone, the game still gets one frame of touch (it wakes the screen)
      int x, y;
      if (!hal::readTouch(x, y)) { tapLatched = true; latchX = 184; latchY = 224; }
    }
    if (nap) return;
  }
  const uint32_t target = game.displayOn() ? 33 : 100;   // ~30 fps awake, 10 Hz while the screen is off
  const uint32_t el = millis() - t0;
  if (el < target) waitPollingTouch(target - el, down, game.displayOn() ? 8 : 25);
}
