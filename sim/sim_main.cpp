#include <time.h>
// Host-side simulator: runs the real game core with a fake board.
//   ./sim shots <outdir>    scripted tour of the screens (PPM frames, 368x448, palette applied)
//   ./sim life              raises fellas with simulated players and prints how they turn out (SEED=n for other luck)
//   ./sim flows             taps through settings / menus and checks where it ends up
#include "../src/game/game.h"
#include "../src/game/synth.h"
#include "../src/game/eatfx.h"
#include "../src/game/pottyfx.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include <algorithm>
#include <math.h>

using namespace lf;

struct SimPlat : Platform {
  uint32_t ms = 1000;
  int64_t epochOffset;
  bool autoOff = false;   // the Auto off timer: off for the scripted tests (they leave the screen untouched for long stretches)
  bool idleAutoOff() override { return autoOff; }
  std::vector<uint8_t> store;
  int soundCount[SND_COUNT] = {0};
  SimPlat() { epochOffset = (int64_t)toEpoch({2026, 11, 2, 18, 9, 0}) - ms / 1000; }
  uint32_t millis() override { return ms; }
  bool rtcGet(DateTime& dt) override { dt = fromEpoch((uint32_t)(epochOffset + ms / 1000)); return true; }
  void rtcSet(const DateTime& dt) override { epochOffset = (int64_t)toEpoch(dt) - ms / 1000; }
  bool button = false;   // PWR / BOOT pressed (one event)
  bool powerButton() override { const bool b = button; button = false; return b; }
  bool loadSave(void* buf, uint32_t len) override { if (store.size() != len) return false; memcpy(buf, store.data(), len); return true; }
  bool storeSave(const void* buf, uint32_t len) override { store.assign((const uint8_t*)buf, (const uint8_t*)buf + len); return true; }
  void playSound(Sound s, uint8_t) override { soundCount[s]++; }
  int batt = -1;   // battery percent (-1: none fitted)
  int batteryPercent() override { return batt; }
  bool charging = false;
  bool usbPower() override { return usb; }
  bool usb = false;
  bool batteryCharging() override { return charging; }
  bool care = false; int careCalls = 0;   // Battery care, as last told
  void setBatteryCare(bool on) override { care = on; careCalls++; }
  uint32_t seed = 0xC0FFEE;
  uint32_t randomSeed() override { return seed; }
  void setClock(int h, int m) { DateTime d = fromEpoch((uint32_t)(epochOffset + ms / 1000)); d.hour = h; d.minute = m; d.second = 0; rtcSet(d); }
};

static Frame fb;
static int shotNo = 0;
static const char* outDir = ".";

static void step(Game& g, SimPlat& p, bool down = false, int x = 0, int y = 0) { p.ms += 33; g.frame(fb, down, x * 2, y * 2); }
static void run(Game& g, SimPlat& p, float sec) { int n = (int)(sec * 30); for (int i = 0; i < n; i++) step(g, p); }
static void tap(Game& g, SimPlat& p, int x, int y) { step(g, p, true, x, y); step(g, p, true, x, y); step(g, p); step(g, p); }
static void tapDot(Game& g, SimPlat& p, int dx, int dy) { tap(g, p, MX + dx * DOT + 1, MY + dy * DOT + 1); }
// a game just opened: tap its how-to card away (it stays up until tapped; taps in its first CARD_TAP_SECS don't count)
static void skipCard(Game& g, SimPlat& p) { run(g, p, CARD_TAP_SECS + 0.1f); tap(g, p, 92, 150); }
// Settings: the BACK and MORE buttons under the rows
static void setBack(Game& g, SimPlat& p) { tap(g, p, SETTINGS_BACK_X + 20, SETTINGS_NAV_Y + SETTINGS_ROW_H / 2); }
static void setMore(Game& g, SimPlat& p) { tap(g, p, SETTINGS_MORE_X + 20, SETTINGS_NAV_Y + SETTINGS_ROW_H / 2); }
// a game's BACK button, top right (on a result, REPLAY is its twin top left; a tap anywhere else no longer leaves)
static void gameBack(Game& g, SimPlat& p) { tap(g, p, W - 30, 12); }
// POP (the bubble shooter): a bot. popBotAngle looks along every aim, sees where each shot would land (the game's own
// popTrace) and takes the one that pops the most; failing that, the one that lands beside the most of its own kind,
// as high up as it can. `wobble` (radians) adds a human's unsteady hand; rs is its random state.
static float popBotAngle(const Game& g, float wobble, uint32_t& rs) {
  const Game::Pop& P = g.pop_;
  float bestA = 0; int bestS = -100000;
  for (int i = -50; i <= 50; i++) {
    const float a = i * (POP_MAX_ANG / 50.0f);
    int r, c;
    if (!g.popTrace(a, r, c)) continue;
    bool mark[POP_ROWS][POP_COLS] = {};
    int stR[64], stC[64], sp = 0, n = 0;
    stR[sp] = r; stC[sp++] = c; mark[r][c] = true;
    while (sp) {
      const int rr = stR[--sp], cc = stC[sp]; n++;
      int nr[6], nc[6]; const int k = Game::popNeighbours(rr, cc, nr, nc);
      for (int j = 0; j < k; j++) if (!mark[nr[j]][nc[j]] && P.g[nr[j]][nc[j]] == P.cur) { mark[nr[j]][nc[j]] = true; stR[sp] = nr[j]; stC[sp++] = nc[j]; }
    }
    int score = n >= 3 ? 1000 + n * 50 : n * 40 - (r + P.drops) * 15;
    if (r + P.drops >= POP_SAFE_ROWS) score -= 5000;   // over the line: only if there's nothing else
    score -= abs(i) / 5;                               // (ties: the straighter shot)
    if (score > bestS) { bestS = score; bestA = a; }
  }
  if (wobble > 0) { rs = rs * 1664525u + 1013904223u; const float u = ((rs >> 8) & 0xFFFF) / 65535.0f - 0.5f; bestA += u * 2 * wobble; }
  return bestA < -POP_MAX_ANG ? -POP_MAX_ANG : bestA > POP_MAX_ANG ? POP_MAX_ANG : bestA;
}
static int popAimX(float ang) { return W / 2 + (int)lroundf(ang / POP_MAX_ANG * 74.0f); }   // the finger's x for an aim (the reverse of Game::popAngleAt)
// fire one shot with a finger: down on the LCD at that aim, held a moment, lifted; then wait for it to land
static void popShoot(Game& g, SimPlat& p, float ang) {
  const int x = popAimX(ang);
  step(g, p, true, x, MY + 60); step(g, p, true, x, MY + 60); step(g, p);
  for (int i = 0; i < 30 * 6 && g.scr == S_POP && g.pop_.phase == 2; i++) step(g, p);
}
// play a whole game (from the card to the moment it's over). Returns the shots fired.
static int popPlay(Game& g, SimPlat& p, float wobble = 0, uint32_t seed = 1) {
  uint32_t rs = seed * 2654435761u + 7;
  if (g.scr == S_POP && g.pop_.card > 0) skipCard(g, p);
  int shots = 0;
  for (; g.scr == S_POP && g.pop_.phase == 1 && shots < 400; shots++) popShoot(g, p, popBotAngle(g, wobble, rs));
  return shots;
}
// Clean: rub a finger back and forth over the LCD until it's clean (returns the seconds it took)
static float scrubSolve(Game& g, SimPlat& p) {
  int i = 0;
  for (; i < 30 * 90 && g.scr == S_SCRUB && !g.sc_.done; i++) { const int k = i % 16, x = MX + 20 + (k < 8 ? k : 16 - k) * 16; step(g, p, true, x, MY + 60); }   // a brisk scrub: 4 dots a frame
  step(g, p);
  return i / 30.0f;
}
// the ending: three squeezes, the dropper rises, then the name page opens by itself
static void endingFlow(Game& g, SimPlat& p) {
  run(g, p, ENDING_WAIT_AT);
  for (int i = 0; i < ENDING_PULLS; i++) { for (int k = 0; k < 4; k++) step(g, p, true, MX + 80, MY + 50); step(g, p); run(g, p, 0.8f); }
  run(g, p, 3.2f);
}
static void tapIcon(Game& g, SimPlat& p, int ic) { tap(g, p, iconX(ic) + 8, iconY(ic) + 8); }
static void shot(Game& g, const char* name) {
  char fn[256];
  snprintf(fn, sizeof fn, "%s/%02d_%s.ppm", outDir, ++shotNo, name);
  FILE* f = fopen(fn, "wb");
  fprintf(f, "P6\n%d %d\n255\n", W * 2, H * 2);
  const Palette& pal = g.palette();
  for (int y = 0; y < H * 2; y++)
    for (int x = 0; x < W * 2; x++) {
      uint16_t c = pal.c[fb.px[(y / 2) * W + x / 2] & 3];
      uint8_t rgb[3] = {(uint8_t)(((c >> 11) & 31) * 255 / 31), (uint8_t)(((c >> 5) & 63) * 255 / 63), (uint8_t)((c & 31) * 255 / 31)};
      fwrite(rgb, 1, 3, f);
    }
  fclose(f);
}

static int cmdShots() {
  SimPlat p;
  Game g(&p);
  g.begin();
  if (g.scr != S_SETUP_CLOCK) printf("FAIL first screen is %d, not the clock\n", (int)g.scr);
  run(g, p, 0.3f); shot(g, "clock");
  tap(g, p, 92, 195);                 // OK
  run(g, p, 7.6f); shot(g, "title"); tap(g, p, 92, 100);   // the title screen: tap to start
  run(g, p, 0.3f); shot(g, "name");
  tap(g, p, 92, 182);                 // FILL IT
  run(g, p, 1.0f); shot(g, "dropper");
  tapDot(g, p, 20, 14); run(g, p, 0.3f); shot(g, "squeeze_1"); run(g, p, 0.8f); shot(g, "squeeze_2"); run(g, p, 0.5f); shot(g, "squeeze_3");
  g.pet.d.pad2 = 0xE0FF;   // lessons done (tested in `lessons`), nap had
  run(g, p, SQUEEZE_SECS - 1.6f + 0.1f);   // the rest of the squeeze and the fall
  g.simulate(61, false); run(g, p, 0.2f); run(g, p, 1.0f); shot(g, "squeezed_out");
  run(g, p, 2.0f); shot(g, "baby");
  tapIcon(g, p, IC_FEED); run(g, p, 0.3f); shot(g, "feed_menu");
  tapDot(g, p, 10, 4); run(g, p, 0.3f); shot(g, "baby_eat");
  run(g, p, 7); tapIcon(g, p, IC_METER); run(g, p, 0.2f); shot(g, "meter_0");
  tapDot(g, p, 20, 14); run(g, p, 0.2f); shot(g, "meter_hungry");
  for (int k = 2; k < 8; k++) { tapIcon(g, p, IC_METER); run(g, p, 0.2f); char nm[24]; snprintf(nm, sizeof nm, "meter_%d", k); shot(g, nm); }
  tapIcon(g, p, IC_METER); run(g, p, 0.3f);
  // stage 0 with mess and gifts
  g.pet.d.age = 3 * HOUR; g.pet.d.pad0[0] = 1; g.pet.d.droppings = 2; g.pet.d.hunger = 60; g.pet.d.fun = 60;
  run(g, p, 3); shot(g, "stage0_mess");
  tapIcon(g, p, IC_LITTER); run(g, p, 0.9f); shot(g, "cleaning");
  run(g, p, 1.5f);
  g.pet.d.health = 20; run(g, p, 0.5f); run(g, p, 0.5f); shot(g, "sick");
  tapIcon(g, p, IC_MEDS); run(g, p, 1.0f); shot(g, "medicine");
  run(g, p, 2);
  // play
  tapIcon(g, p, IC_PLAY); run(g, p, 0.2f); shot(g, "play_menu");
  tapDot(g, p, 10, 4); skipCard(g, p); run(g, p, 1.2f); shot(g, "dodge");
  for (int i = 0; i < 300 && g.scr == S_DODGE; i++) step(g, p);
  run(g, p, 0.5f);
  // growing up: the picker opens at each stage; flip through every look, then pick
  g.scr = S_MAIN; g.pet.d.droppings = 0; g.pet.d.health = 90; g.pet.d.pad0[0] = 0;
  const float ages[3] = {BABY_END + 60, CHILD_END + 60, TEEN_END + 60};
  const int counts[3] = {3, 3, 7};
  for (int st = 0; st < 3; st++) {
    g.pet.d.age = ages[st]; g.pet.sleeping = false; run(g, p, 0.3f);
    if (g.anim() == AN_LEVELUP) { char nm[32]; for (int k = 0; k < 6; k++) { snprintf(nm, sizeof nm, "levelup_%d_%d", st + 1, k); shot(g, nm); run(g, p, 0.36f); } }
    for (int i = 0; i < 30 * 12 && g.scr != S_EVOLVE; i++) { g.idleSec = 0; step(g, p); }
    if (g.scr != S_EVOLVE) printf("FAIL no picker at stage %d (screen %d an %d locked %d pend %d)\n", st + 1, (int)g.scr, (int)g.anim(), (int)g.locked(), g.pendingEvolution());
    for (int i = 0; i < counts[st]; i++) {
      char nm[32]; snprintf(nm, sizeof nm, "pick%d_%d", st + 1, i); shot(g, nm);
      if (i + 1 < counts[st]) { tapDot(g, p, MW - 2, 14); run(g, p, 0.1f); }
    }
    tapDot(g, p, MW - 2, 14); run(g, p, 0.1f);   // wrap back to the first option
    tapDot(g, p, MW / 2, 20); run(g, p, 0.4f);
    if (g.scr != S_ANIM) printf("FAIL pick at stage %d\n", st + 1);
    run(g, p, 2.5f);
    char nm[32]; snprintf(nm, sizeof nm, "grown_stage%d", st + 1); shot(g, nm);
  }
  g.pet.d.giftOnFloor = GIFT_FLOWER; g.pet.d.floorMess = 1; g.pet.d.droppings = 2; run(g, p, 1); shot(g, "adult_gift");
  g.pet.d.giftOnFloor = 0; g.pet.d.floorMess = 0; g.pet.d.droppings = 0;
  g.pet.d.pad0[0] = 42; run(g, p, 3); shot(g, "adult_loaf");
  // sleeping, light off
  g.pet.sleeping = true; run(g, p, 1); shot(g, "sleeping");
  tapIcon(g, p, IC_LIGHT); run(g, p, 1.0f); shot(g, "lights_off");
  tapIcon(g, p, IC_LIGHT); g.pet.sleeping = false; run(g, p, 1);
  // lock (with no trip to the box on its way: one used to start straight after the padlock's own animation, the unlock
  // taps landed on the box scene, they stayed locked, and a locked fella never reached the endings below: locked_home
  // and every ending picture after it were of something else)
  g.pet.d.digestTimer = 1e6f; g.pottyPending_ = 0;
  p.setClock(11, 0); run(g, p, 1.5f);   // daytime: they're awake
  tapIcon(g, p, IC_LOCK); run(g, p, 0.3f); shot(g, "lock_ask");
  tapDot(g, p, 10, 22); run(g, p, 0.5f); shot(g, "lock_1"); run(g, p, 0.6f); shot(g, "lock_2"); run(g, p, 2.0f); shot(g, "locked_home");
  tapIcon(g, p, IC_LOCK); run(g, p, 0.3f); shot(g, "unlock_ask");
  tapDot(g, p, 10, 22); run(g, p, 0.5f); shot(g, "unlock_1"); run(g, p, 2.5f);
  if (g.locked() || g.scr != S_MAIN) printf("FAIL still locked after the unlock (screen %d)\n", (int)g.scr);
  run(g, p, 2);
  tapDot(g, p, 2, 2); run(g, p, 0.3f); shot(g, "clock_view");
  // settings (long press)
  for (int i = 0; i < 45; i++) step(g, p, true, 92, 70);
  step(g, p); run(g, p, 0.2f); shot(g, "settings");
  g.sv.eq[0] = 1; run(g, p, 0.2f); shot(g, "settings_night");
  setMore(g, p); run(g, p, 0.2f); shot(g, "settings_page2");
  tap(g, p, 92, SETTINGS_Y0 + 0 * SETTINGS_STEP + 12); run(g, p, 0.2f); shot(g, "friends_empty");
  tap(g, p, 92, 209); run(g, p, 0.2f); tap(g, p, 92, SETTINGS_Y0 + 1 * SETTINGS_STEP + 12); run(g, p, 0.2f); shot(g, "journal"); { const uint32_t j0 = g.sv.journal; g.sv.journal |= (1u << F_S0B) | (1u << F_S0) | (1u << F_TN_TOASTY) | (1u << F_TN_BUN) | (1u << F_AD_LOAF) | (1u << F_AD_PUDDLE) | (1u << F_AD_FUBZ) | (1u << F_BB_ALIEN) | (1u << F_BB_BALLBOI); tap(g, p, 30, 120); run(g, p, 0.2f); shot(g, "journal_some"); g.sv.journal = j0; } tap(g, p, 92, 209); run(g, p, 0.2f);
  tap(g, p, 92, SETTINGS_Y0 + 0 * SETTINGS_STEP + 12); run(g, p, 0.2f);
  tap(g, p, 92, 209); run(g, p, 0.2f);                                       // friends Back -> Settings
  tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12); run(g, p, 0.2f); shot(g, "about");   // About: who made it, and the version
  g.devFrom_ = S_ABOUT; g.setScreen(S_DEV); run(g, p, 0.2f); shot(g, "developer"); g.setScreen(S_ABOUT); run(g, p, 0.2f);   // (the developer page)
  tap(g, p, 92, ABOUT_BACK_Y + 17); run(g, p, 0.2f);
  setMore(g, p); run(g, p, 0.2f); shot(g, "settings_page3"); p.batt = 87; run(g, p, 0.2f); shot(g, "settings_page3_batt"); p.batt = -1; setBack(g, p); run(g, p, 0.2f);
  setBack(g, p); run(g, p, 0.2f);   // page 2 Back -> page 1
  setBack(g, p); run(g, p, 0.3f); shot(g, "main_night");
  g.sv.eq[0] = 0;
  // ending
  if (getenv("DBGE")) printf("pre scr %d an %d locked %d ended %d\n", (int)g.scr, (int)g.anim(), g.locked(), g.pet.ended);
  g.pet.d.resent = 100; g.pet.d.hunger = 0; g.pet.d.fun = 0; g.simulate(5, false); run(g, p, 2); shot(g, "ending_no_trust");
  if (getenv("DBGE")) printf("post scr %d an %d resent %.0f ended %d\n", (int)g.scr, (int)g.anim(), g.pet.d.resent, g.pet.ended);
  endingFlow(g, p);   // squeeze three times: the name page
  if (getenv("DBGE")) printf("after flow scr %d\n", (int)g.scr);
  // a new blob, then the dissolve: too much chonk
  tap(g, p, 92, 120); run(g, p, 0.3f); tap(g, p, 92, 182); run(g, p, 0.5f);
  if (g.scr != S_MAIN) printf("FAIL no new blob after the no-trust ending (screen %d)\n", (int)g.scr);
  tapDot(g, p, 20, 14);
  { const float at[] = {0.6f, 1.8f, 2.6f, 3.6f, 4.6f, 5.3f, 6.2f}; float done = 0; int k = 0;
    for (float a : at) { run(g, p, a - done); done = a; char nm[24]; snprintf(nm, sizeof nm, "fall_%d", k++); shot(g, nm); } }
  run(g, p, 0.5f);
  g.pet.d.pad2 = 0xE0FF; g.pet.d.nextSick = 1e9f; g.pet.d.age = BABY_END - 600; run(g, p, 0.5f);
  g.pet.d.chonk = 101; g.simulate(2, false); run(g, p, 0.2f);
  if (g.scr != S_ENDING) printf("FAIL no dissolve ending (screen %d)\n", (int)g.scr);
  { const float at[] = {0.5f, 1.8f, 2.8f, 4.0f, 5.5f}; float done = 0.2f; int k = 0;
    for (float a : at) { run(g, p, a - done); done = a; char nm[24]; snprintf(nm, sizeof nm, "dissolve_%d", k++); shot(g, nm); } }
  run(g, p, 3.0f); shot(g, "dissolve_5_still_waiting");                       // the dropper waits for you
  for (int i = 0; i < 15; i++) step(g, p, true, MX + 80, MY + 50);         // press and hold: the bulb squeezed
  shot(g, "dissolve_6_squeeze"); step(g, p); run(g, p, 0.7f); shot(g, "dissolve_7_one_third");   // let go: a third sucked up
  if (g.scr != S_ENDING) printf("FAIL one squeeze left the ending\n");
  for (int i = 0; i < 4; i++) step(g, p, true, MX + 80, MY + 50); step(g, p); run(g, p, 0.7f); shot(g, "dissolve_8_two_thirds");
  for (int i = 0; i < 4; i++) step(g, p, true, MX + 80, MY + 50); step(g, p); run(g, p, 1.2f); shot(g, "dissolve_9_last");
  run(g, p, 1.2f); shot(g, "dissolve_10_rising");                            // the dropper lifts away, full of goo
  run(g, p, 1.0f); shot(g, "dissolve_11_name_page");
  if (g.scr != S_SETUP_NAME) printf("FAIL after the dissolve: screen %d\n", (int)g.scr);
  // games, directly
  tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(13 * 3600, false); g.scr = S_MAIN;
  g.pet.d.hunger = 90; g.pet.d.fun = 50; g.pet.sleeping = false;
  g.debugAct(5); skipCard(g, p);
  // a finger sliding back and forth across the LCD
  for (int i = 0; i < 30 * 8 && g.scr == S_DODGE; i++) { int x = MX + 20 + (int)(120 * (0.5f + 0.5f * sinf(i * 0.05f))); step(g, p, true, x, MY + 80); if (i == 150) shot(g, "dodge_run"); }
  step(g, p);
  for (int i = 0; i < 30 * 15 && g.scr == S_DODGE; i++) step(g, p);   // hands off: they get hit
  shot(g, "dodge_result");
  if (g.scr != S_DODGE) printf("FAIL dodge left early\n");
  tapDot(g, p, 20, 10); run(g, p, 0.3f);
  g.pet.d.age = CHILD_END + 60; g.pet.d.pad0[0] = 0x05; run(g, p, 3);
  for (int i = 0; i < 60; i++) { step(g, p); if (i == 30) shot(g, "teen_walkframe"); }
  // litter boxes
  g.scr = S_MAIN; g.pet.sleeping = false; g.pet.d.pad1[1] = 0; run(g, p, 3.5f);
  g.pet.d.droppings = 2; g.pet.d.floorMess = 0; run(g, p, 0.5f); shot(g, "box0_two");
  g.pet.d.droppings = 5; g.pet.d.floorMess = 2; run(g, p, 0.5f); shot(g, "box0_full_floor");
  tapIcon(g, p, IC_LITTER); run(g, p, 1.6f); shot(g, "litter_game_start");
  scrubSolve(g, p);
  run(g, p, 0.3f); shot(g, "litter_done");
  run(g, p, 2.0f);
  tap(g, p, 92, 110); run(g, p, 0.3f);
  g.pet.d.droppings = 0; g.pet.d.digestTimer = 1; g.pet.d.resent = 0;
  g.simulate(2, false); run(g, p, 0.4f); shot(g, "potty_walk"); run(g, p, 1.0f); shot(g, "potty_squat"); run(g, p, 0.8f); shot(g, "potty_done");
  run(g, p, 2);
  g.pet.d.digestTimer = 1; g.pet.d.resent = 90; g.pet.d.droppings = 2;
  g.simulate(2, false); run(g, p, 0.6f); shot(g, "potty_floor");
  // eating, every look: open mouth, then the chomp
  {
    struct L { float age; uint8_t pad; const char* nm; } looks[] = {
      {600, 0, "baby"}, {BABY_END + 60, 1, "round"}, {BABY_END + 60, 2, "mochi"}, {BABY_END + 60, 3, "cheeks"},
      {CHILD_END + 60, 3 | 1 << 2, "bean"}, {CHILD_END + 60, 1 | 2 << 2, "bun"}, {CHILD_END + 60, 1 | 3 << 2, "neti"},
      {TEEN_END + 60, 41, "puddle"}, {TEEN_END + 60, 37, "jelly"}, {TEEN_END + 60, 39, "dapper_adult"},
      {CHILD_END + 60, 5, "sprout"}, {TEEN_END + 60, 69, "dango"}, {TEEN_END + 60, 105, "puff"},
      {TEEN_END + 60, 42, "loaf"}};
    for (auto& l : looks) {
      g.scr = S_MAIN; g.pet.d.age = l.age; g.pet.d.pad0[0] = l.pad; g.pet.sleeping = false; g.pet.d.pad1[1] = 0; run(g, p, 2.5f);
      g.debugAct(0); run(g, p, 0.2f);
      char nm[40]; snprintf(nm, sizeof nm, "eat_%s_open", l.nm); shot(g, nm);
      run(g, p, 0.4f); snprintf(nm, sizeof nm, "eat_%s_chomp", l.nm); shot(g, nm);
      run(g, p, 2.5f);
    }
  }
  // sleeping with the lights off: the Zs over a second or so
  g.scr = S_MAIN; g.pet.d.age = BABY_END - 600; g.pet.d.pad0[0] = 0; g.pet.sleeping = true; g.pet.d.pad1[1] = 1; run(g, p, 3.0f); g.idleSec = 100; g.pet.sleeping = true; g.pet.d.pad1[1] = 1;
  for (int i = 0; i < 4; i++) { run(g, p, 0.6f); g.pet.sleeping = true; char nm[24]; snprintf(nm, sizeof nm, "zzz_dark_%d", i); shot(g, nm); }
  g.pet.d.pad1[1] = 0;
  for (int i = 0; i < 2; i++) { run(g, p, 0.6f); g.pet.sleeping = true; char nm[24]; snprintf(nm, sizeof nm, "zzz_light_%d", i); shot(g, nm); }
  printf("%d shots, screen %d\n", shotNo, (int)g.scr);
  return 0;
}

// Raise fellas with a simple "player" who checks in every few hours and answers the attention icon.
static int cmdLife() {
  // style: how often the player checks in; the last ones only check in the daytime (8am-10pm), like a real person
  const int checks[] = {600, 1800, 3600, 2 * 3600, 4 * 3600, 6 * 3600, 8 * 3600, 12 * 3600, 2 * 3600, 4 * 3600, 7 * 3600, 14 * 3600};
  const int NS = sizeof checks / sizeof checks[0], DAYONLY = 8;
  for (int style = 0; style < NS; style++) {
    SimPlat p;
    if (getenv("SEED")) p.seed = (uint32_t)strtoul(getenv("SEED"), nullptr, 0);   // SEED=n ./sim life: another run of luck
    Game g(&p);
    g.begin();
    tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f);
    const int every = checks[style];
    // the first few minutes: you're there when they hatch (a feed, a game, the starter bug's medicine)
    for (int k = 0; k < 6; k++) { g.simulate(60, false); bool o; if (g.pet.d.hunger < 75 && g.pet.canFeed()) g.pet.feed(FOOD_FISH, o); if (g.pet.d.fun < 70) g.pet.exercise(25, 1, 5); while (g.pet.sick()) g.pet.vetVisit(); }
    int t = 0, m12 = -1, m18 = -1;
    int reasonMin[16] = {0};
    while (g.sv.hasBlob && t < 40 * 86400) {
      if (style >= DAYONLY) {   // a day person: checks at 8am and every few hours after, the last one by 10pm
        g.simulate(3600, false); t += 3600;
        if (getenv("DBGHOUR") && style == atoi(getenv("DBGHOUR")) && t < 2 * 86400) printf("    h %02d health %5.1f hunger %3.0f fun %3.0f energy %3.0f sick %d/%d/%d sleep %d mess %d/%d chonk %.0f\n", g.hour, g.pet.d.health, g.pet.d.hunger, g.pet.d.fun, 0.0f, g.pet.d.sick[0], g.pet.d.sick[1], g.pet.d.sick[2], g.pet.sleeping, g.pet.d.droppings, g.pet.d.floorMess, g.pet.d.chonk);
        if (!g.sv.hasBlob) break;
        if (g.hour < 8 || g.hour > 22 || (g.hour - 8) % (every / 3600)) continue;
      } else {
        if (style == 1 && t < 12 * 3600) { for (int q = 0; q < every; q += 60) { g.simulate(60, false); reasonMin[g.callReason()]++; } } else g.simulate(every, false);
        t += every;
        if (!g.sv.hasBlob) break;
      }
      if (getenv("DBGLIFE") && style == atoi(getenv("DBGLIFE")) && t < 3 * 86400) printf("  t %5.1fh %02d:00 age %5.1fh health %3.0f hunger %3.0f fun %3.0f sick %d/%d/%d sleep %d light %d\n", t / 3600.0f, g.hour, g.pet.d.age / 3600, g.pet.d.health, g.pet.d.hunger, g.pet.d.fun, g.pet.d.sick[0], g.pet.d.sick[1], g.pet.d.sick[2], g.pet.sleeping, g.pet.d.pad1[1] & 1);
      if (m12 < 0 && g.pet.d.age >= 12 * HOUR) m12 = g.pet.d.pad1[0];
      if (m18 < 0 && g.pet.d.age >= 18 * HOUR) m18 = g.pet.d.pad1[0];
      // answer the attention icon (and top their up a little), like a player who hears the beep on their next check
      if (g.pet.sleeping && g.pet.d.hunger < 40) g.pet.wakeGently();
      for (int k = 0; k < 3 && g.pet.d.hunger < 75 && g.pet.canFeed(); k++) { bool o; g.pet.feed(FOOD_FISH, o); }
      for (int k = 0; k < 3 && g.pet.d.fun < 70; k++) g.pet.exercise(25, 1, 5);
      if (g.pet.d.droppings || g.pet.d.floorMess) { g.pet.scoop(6); while (g.pet.d.floorMess) g.pet.cleanFloor(); }
      while (g.pet.sick()) g.pet.vetVisit();   // one dose per sickness
      if (g.pet.sleeping || g.hour >= 21 || g.hour < 8) g.pet.d.pad1[1] |= 1; else g.pet.d.pad1[1] &= ~1;   // lights off while they sleep (and at bedtime)
      if (g.callReason() != CR_NONE && style == 99 && t < 13 * 3600) printf("  t=%5.2fh call %d (hunger %.0f fun %.0f health %.0f mess %d/%d sleep %d)\n", t / 3600.0f, g.callReason(), g.pet.d.hunger, g.pet.d.fun, g.pet.d.health, g.pet.d.droppings, g.pet.d.floorMess, g.pet.sleeping);
      g.pet.d.pad0[0] = 37;   // looks are the player's pick; take the first ones
    }
    printf("checks every %4d min%s: %-12s after %4.1f days | mistakes @12h %3d @18h %3d | chonk %.0f\n",
           every / 60, style >= DAYONLY ? " (8am-10pm)" : "           ", g.sv.hasBlob ? "still alive" : endingName(g.sv.hall[0].ending), t / 86400.0f, m12, m18, g.pet.d.chonk);
    if (style == 1) { printf("  minutes per call reason in the first 12 h:"); for (int i = 1; i < 8; i++) printf(" %d", reasonMin[i]); printf("\n"); }
  }
  return 0;
}

// Settings + confirm flows (checks the screen after each tap).
static int cmdFlows() {
  SimPlat p;
  Game g(&p);
  g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182);   // clock OK, fill the dropper
  int bad = 0;
  auto expect = [&](Screen s, const char* what) { if (g.scr != s) { printf("FAIL %s: screen %d\n", what, (int)g.scr); bad++; } };
  expect(S_MAIN, "dropper");
  g.simulate(600, false); run(g, p, 0.5f);
  if (g.form() != F_DROPPER) { printf("FAIL the dropper didn't wait for a push\n"); bad++; }
  for (int i = 0; i < 45; i++) step(g, p, true, 92, 70);
  step(g, p); expect(S_SETTINGS, "long press");
  const int v0 = g.sv.volume; tap(g, p, 92, SETTINGS_Y0 + 12); if (g.sv.volume == v0) { printf("FAIL sound row\n"); bad++; }
  { // auto off: 30 Sec (the default) -> 1 Min -> Never -> 5 Sec -> 15 Sec -> 30 Sec
    const uint8_t a0 = g.sv.eq[2]; uint8_t seen[3];
    for (int i = 0; i < 3; i++) { tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12); seen[i] = g.sv.eq[2]; }
    tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12); tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12);   // ... -> 15 Sec -> back to 30 Sec
    if (a0 != 3 || seen[0] != 4 || seen[1] != 1 || seen[2] != 0 || g.sv.eq[2] != 3) { printf("FAIL auto off cycle %d -> %d %d %d\n", a0, seen[0], seen[1], seen[2]); bad++; }
  }
  setMore(g, p); expect(S_SETTINGS, "more");
  tap(g, p, 92, SETTINGS_Y0 + 0 * SETTINGS_STEP + 12); expect(S_FRIENDS, "old friends row");
  tap(g, p, 92, 209); expect(S_SETTINGS, "old friends back");
  tap(g, p, 92, SETTINGS_Y0 + 1 * SETTINGS_STEP + 12); expect(S_JOURNAL, "journal row");
  tap(g, p, 92, 209); expect(S_SETTINGS, "journal back");
  tap(g, p, 92, SETTINGS_Y0 + 2 * SETTINGS_STEP + 12); expect(S_SETUP_CLOCK, "clock row");
  tap(g, p, 40, 196); expect(S_SETTINGS, "clock cancel");
  tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12); expect(S_ABOUT, "about row (page 2)");
  { // About shows no developer options: where the buttons were, a tap does nothing
    const int bx0 = ABOUT_X0 + 40, bx1 = ABOUT_X1 + 40, by0 = ABOUT_DEV_Y + 17, by1 = ABOUT_DEV_Y + ABOUT_BTN_H + ABOUT_GAP + 17;
    const int ts0 = g.timeScale;
    tap(g, p, bx0, by0); tap(g, p, bx1, by0);
    if (g.timeScale != ts0) { printf("FAIL About: Speed is still there\n"); bad++; }
    expect(S_ABOUT, "About has no developer buttons");
    { // the way in to the developer page: a 3 s hold on the version (Game::devHook)
      auto hold = [&](int x, int y, float sec) { const int n = (int)(sec * 30); for (int i = 0; i < n; i++) step(g, p, true, x, y); };
      // taps on the version do nothing
      for (int i = 0; i < 8; i++) tap(g, p, W / 2, 142);
      expect(S_ABOUT, "dev: taps on the version don't open the developer page");
      // a hold short of 3 s does nothing; let go, and start again
      hold(W / 2, 142, 2.5f); step(g, p); step(g, p);
      expect(S_ABOUT, "dev: a 2.5 s hold on the version doesn't open it");
      // a hold somewhere else does nothing
      hold(W / 2, 60, 6.0f); step(g, p); step(g, p);
      expect(S_ABOUT, "dev: a 6 s hold away from the version doesn't open it");
      // 3 s on the version opens it, with the finger still down
      hold(W / 2, 142, 3.2f);
      expect(S_DEV, "dev: a 3 s hold on the version opens the developer page");
      if (g.devFrom_ != S_ABOUT) { printf("FAIL dev: opened from About, devFrom_ %d\n", (int)g.devFrom_); bad++; }
      // the finger still down slides onto Stage select and lets go: that is not a tap on it
      hold(ABOUT_X1 + 40, ABOUT_DEV_Y + 17, 1.0f); step(g, p); step(g, p);
      expect(S_DEV, "dev: the held finger's release doesn't press Stage select");
      // ... and staying put and letting go presses nothing either (Speed unchanged)
      const int ts1 = g.timeScale;
      g.setScreen(S_ABOUT); run(g, p, 0.1f);
      hold(ABOUT_X0 + 40, 142, 0.1f); hold(W / 2, 142, 3.3f); step(g, p); step(g, p);
      expect(S_DEV, "dev: opened again");
      if (g.timeScale != ts1) { printf("FAIL dev: the held finger changed Speed\n"); bad++; }
      // once it has lifted, a fresh tap works
      tap(g, p, ABOUT_X1 + 40, ABOUT_DEV_Y + 17); expect(S_JOURNAL, "dev: a fresh tap after the release presses Stage select");
      tap(g, p, 92, 209); expect(S_DEV, "dev: Stage select back");
      tap(g, p, 92, ABOUT_BACK_Y + 17); expect(S_ABOUT, "dev: back to About");
      // Settings page 3 shows the version too: a hold there opens it, and BACK goes to Settings
      g.setPage_ = 2; g.setScreen(S_SETTINGS); run(g, p, 0.1f);
      const int vy = (SETTINGS_Y0 + 3 * SETTINGS_STEP + SETTINGS_NAV_Y - 7) / 2 + 3;
      hold(W / 2, vy, 3.2f); expect(S_DEV, "dev: a 3 s hold on Settings' version opens it");
      step(g, p); step(g, p); expect(S_DEV, "dev: (Settings) the release presses nothing");
      if (g.devFrom_ != S_SETTINGS) { printf("FAIL dev: opened from Settings, devFrom_ %d\n", (int)g.devFrom_); bad++; }
      tap(g, p, 92, ABOUT_BACK_Y + 17); expect(S_SETTINGS, "dev: back to Settings");
      g.setPage_ = 1; g.setScreen(S_ABOUT); run(g, p, 0.1f);
    }
    g.devFrom_ = S_ABOUT; g.setScreen(S_DEV); run(g, p, 0.1f);
    // the developer page: Speed goes 1, 5, 100, 1000 and round; Stage select opens its page and comes back
    // here; LEVEL UP is off in the dropper
    int sp[4]; g.timeScale = 1; for (int i = 0; i < 4; i++) { tap(g, p, bx0, by0); sp[i] = g.timeScale; }
    if (sp[0] != 5 || sp[1] != 100 || sp[2] != 1000 || sp[3] != 1) { printf("FAIL Speed steps: %d %d %d %d\n", sp[0], sp[1], sp[2], sp[3]); bad++; }
    g.timeScale = ts0;
    tap(g, p, bx1, by0); expect(S_JOURNAL, "developer page: Stage select");
    tap(g, p, 92, 209); expect(S_DEV, "Stage select back (to the developer page)");
    tap(g, p, bx0, by1); expect(S_DEV, "developer page: no Battery where it was");
    tap(g, p, bx1, by1); expect(S_DEV, "developer page: LEVEL UP does nothing in the dropper");
    tap(g, p, 92, ABOUT_BACK_Y + 17); expect(S_ABOUT, "developer page back (to About, where it was opened)");
    g.setPage_ = 2; g.devFrom_ = S_SETTINGS; g.setScreen(S_DEV); run(g, p, 0.1f);
    tap(g, p, 92, ABOUT_BACK_Y + 17); expect(S_SETTINGS, "developer page back (to Settings, when opened from there)");
    if (g.setPage_ != 2) { printf("FAIL back from the developer page: Settings page %d\n", g.setPage_ + 1); bad++; }
    g.setPage_ = 1; tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12); expect(S_ABOUT, "about row again");
  }
  tap(g, p, 92, ABOUT_BACK_Y + 17); expect(S_SETTINGS, "about back");
  setMore(g, p); expect(S_SETTINGS, "more (page 3)");
  tap(g, p, 92, SETTINGS_Y0 + 0 * SETTINGS_STEP + 12); expect(S_CONFIRM, "new blob row");
  tap(g, p, 50, 124); expect(S_SETTINGS, "new blob no");
  tap(g, p, 92, SETTINGS_Y0 + 1 * SETTINGS_STEP + 12); expect(S_CONFIRM, "erase everything row");
  tap(g, p, 50, 124); expect(S_SETTINGS, "erase everything no");
  if (!g.sv.hasBlob) { printf("FAIL erase NO still erased\n"); bad++; }
  tap(g, p, 92, SETTINGS_Y0 + 2 * SETTINGS_STEP + 12); expect(S_POWER, "battery row");
  tap(g, p, 92, 209); expect(S_SETTINGS, "battery back");
  if (g.settingsPage() != 2) { printf("FAIL battery back: Settings page %d\n", g.settingsPage() + 1); bad++; }
  if (g.sv.eq[3] != 0 || !p.care) { printf("FAIL battery care: not on at the start\n"); bad++; }
  tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12); expect(S_SETTINGS, "battery care row");
  if (g.settingsPage() != 2) { printf("FAIL battery care row changed the page\n"); bad++; }
  if (g.sv.eq[3] != 1 || p.care) { printf("FAIL battery care: a tap didn't turn it off\n"); bad++; }
  tap(g, p, 92, SETTINGS_Y0 + 3 * SETTINGS_STEP + 12);
  if (g.sv.eq[3] != 0 || !p.care) { printf("FAIL battery care: a second tap didn't turn it back on\n"); bad++; }
  setBack(g, p); expect(S_SETTINGS, "page 3 back");
  setBack(g, p); expect(S_SETTINGS, "page 2 back");
  setBack(g, p); expect(S_MAIN, "back");
  // the screen: left untouched it goes off (Auto off); a tap or the button turns it on
  {
    g.sv.eq[2] = 0; run(g, p, 6.5f);                                        // Auto off: 5 Sec
    if (!g.displayOn()) { printf("FAIL the Auto off timer ran with the platform saying no\n"); bad++; }
    p.autoOff = true; run(g, p, 0.2f);
    if (g.displayOn()) { printf("FAIL untouched for 6 s: the screen should be off\n"); bad++; }
    tap(g, p, 92, 120); run(g, p, 0.2f);
    if (!g.displayOn()) { printf("FAIL a tap didn't turn the screen on\n"); bad++; }
    if (g.scr != S_MAIN) { printf("FAIL the waking tap also did something (screen %d)\n", (int)g.scr); bad++; }
    p.button = true; run(g, p, 0.3f);
    if (g.displayOn()) { printf("FAIL the button didn't turn the screen off\n"); bad++; }
    p.button = true; run(g, p, 0.3f);
    if (!g.displayOn()) { printf("FAIL the button didn't turn the screen on\n"); bad++; }
    g.sv.eq[2] = 2; run(g, p, 7.0f);                                        // Auto off: 15 Sec
    if (!g.displayOn()) { printf("FAIL Auto off 15 Sec: off after 7 s\n"); bad++; }
    run(g, p, 9.0f);
    if (g.displayOn()) { printf("FAIL Auto off 15 Sec: still on after 16 s\n"); bad++; }
    tap(g, p, 92, 120); g.sv.eq[2] = 1; run(g, p, 200.0f);                   // Never: stays on (dimmed), even past 3 minutes
    if (!g.displayOn()) { printf("FAIL Auto off Never: the screen went off\n"); bad++; }
    g.sv.eq[2] = 3; p.autoOff = false;
  }
  { // squeezed out at 11pm (their bedtime): awake through the landing and the first 2 minutes, then off to sleep
    SimPlat q; Game h(&q); h.begin();
    tap(h, q, 92, 195); tap(h, q, 92, 100); tap(h, q, 92, 182); q.setClock(23, 0); run(h, q, 1.5f);
    tapDot(h, q, 20, 14);
    bool slept = false;
    for (int i = 0; i < (int)((SQUEEZE_SECS + 0.3f) * 30); i++) { step(h, q); if (h.pet.sleeping) slept = true; }
    if (slept || h.scr != S_MAIN) { printf("FAIL a new blob fell asleep during its landing (screen %d)\n", (int)h.scr); bad++; }
    h.simulate(100, false); run(h, q, 0.3f);
    if (h.pet.sleeping) { printf("FAIL a new blob fell asleep within 2 minutes\n"); bad++; }
    h.simulate(NEWBORN_AWAKE - 100 - 60, false); run(h, q, 0.3f);
    if (h.pet.sleeping && h.pet.nap <= 0) { printf("FAIL a new blob at 11pm went to bed within its first 30 minutes (the test nap aside)\n"); bad++; }
    h.simulate(200, false); run(h, q, 0.3f);
    if (!h.pet.sleeping) { printf("FAIL a new blob at 11pm didn't go to sleep after its first 30 minutes\n"); bad++; }
  }
  { // a napping fella holds it until they wake; after a trip to the box they walk back, they don't stay beside it
    SimPlat q; Game h(&q); h.begin();
    tap(h, q, 92, 195); tap(h, q, 92, 100); tap(h, q, 92, 182); q.setClock(12, 0); run(h, q, 1.5f); tapDot(h, q, 20, 14); run(h, q, SQUEEZE_SECS + 0.5f);
    h.endNewborn(); h.simulate(200, false); run(h, q, 0.5f);   // past the first 30 minutes
    PetData& d = h.pet.d; d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.hunger = 90; d.fun = 90; d.droppings = 0; d.floorMess = 0;
    d.digestTimer = 1e6f; run(h, q, 4.0f); h.pet.nap = 600; tapIcon(h, q, IC_LIGHT); h.simulate(5, false); run(h, q, 0.3f);   // a nap (with the light off)
    if (!h.pet.sleeping) { printf("FAIL no nap with the light off (scr %d light %d energy %.0f exploring %d age %.0f)\n", (int)h.scr, (int)h.pet.d.pad1[1] & 1, 0.0f, (int)d.exploring, d.age); bad++; }
    d.digestTimer = 20; h.simulate(300, false);
    if (d.droppings || d.floorMess) { printf("FAIL pooped while napping\n"); bad++; }
    tapIcon(h, q, IC_LIGHT); h.pet.nap = 0; h.pet.wakeGently(); h.simulate(40, false); run(h, q, 0.5f);
    if (!d.droppings) { printf("FAIL no poop after waking\n"); bad++; }
    if (h.anim() != AN_POTTY) { printf("FAIL no trip to the box after waking (anim %d)\n", h.anim()); bad++; }
    d.giftOnFloor = 0;   // (a crowded floor leaves no room to wander)
    if (!h.displayOn()) { tap(h, q, 92, 120); run(h, q, 0.3f); }   // (the screen may have gone off: they only wander while it is on)
    const float before = h.blobX(); run(h, q, 3.0f); const float out = h.blobX(); float lowest = out, highest = out;
    for (int i = 0; i < 25 * 30; i++) { h.idleSec = 0; step(h, q); if (h.blobX() < lowest) lowest = h.blobX(); if (h.blobX() > highest) highest = h.blobX(); }   // (they wander at random: they just must not stay put)
    if (h.pet.sleeping || (lowest >= out && highest <= out)) { printf("FAIL they stayed by the box (x %.0f -> %.0f -> %.0f scr %d an %d fm %d drop %d disp %d form %d tx %.0f)\n", before, out, h.blobX(), (int)h.scr, h.anim(), d.floorMess, d.droppings, (int)h.displayOn(), (int)h.form(), 0.0f); bad++; }
  }
  tapIcon(g, p, IC_CALL); expect(S_MAIN, "call");
  tapIcon(g, p, IC_METER); expect(S_MAIN, "no meter while the dropper waits (no icons then)");
  tapIcon(g, p, IC_FEED); expect(S_MAIN, "feed with the dropper -> main");
  tapDot(g, p, 20, 14); expect(S_ANIM, "push the dropper");
  run(g, p, SQUEEZE_SECS + 0.2f); expect(S_MAIN, "the blob is out");
  if (g.form() != F_BABY) { printf("FAIL no Lil Blob after the squeeze\n"); bad++; }
  g.pet.d.hunger = 50; tapIcon(g, p, IC_FEED); expect(S_ANIM, "feed: a meal straight away (no menu)");
  if (g.anim() != AN_EAT_MEAL) { printf("FAIL feed isn't a meal\n"); bad++; }
  run(g, p, g.eatSecs() + 0.5f); expect(S_MAIN, "the meal eaten");
  tapIcon(g, p, IC_LIGHT); if (!(g.pet.d.pad1[1] & 1) || g.scr != S_MAIN) { printf("FAIL light off\n"); bad++; }
  tapIcon(g, p, IC_LIGHT); if (g.pet.d.pad1[1] & 1) { printf("FAIL light on\n"); bad++; }
  // litter: menu, scoop, shop
  g.pet.d.droppings = 3; g.pet.d.floorMess = 1; g.pet.sleeping = false;
  tapIcon(g, p, IC_LITTER); expect(S_SCRUB, "clean: the scrub opens");
  { const float need = g.sc_.need, secs = scrubSolve(g, p); if (secs < need / 130.0f || secs > need / 80.0f) { printf("FAIL scrubbing took %.1f s for %.0f dots of rubbing\n", secs, need); bad++; } }
  run(g, p, 2.5f); expect(S_MAIN, "scrubbed clean -> home");
  if (g.pet.d.droppings || g.pet.d.floorMess) { printf("FAIL scrub left mess\n"); bad++; }
  g.pet.d.droppings = 2; tapIcon(g, p, IC_LITTER); expect(S_SCRUB, "scrub again");
  tapIcon(g, p, IC_LITTER); expect(S_MAIN, "the soap icon again leaves");
  if (g.pet.d.droppings != 2) { printf("FAIL leaving the scrub early cleaned\n"); bad++; }
  g.pet.d.droppings = 0;
  // POOP UP is in the Play menu now
  tapIcon(g, p, IC_PLAY); expect(S_MENU, "play menu");
  tapDot(g, p, 30, 20); expect(S_POP, "POP from the Play menu");
  popPlay(g, p);
  run(g, p, 2.6f); expect(S_POP, "POP: the score");
  if (g.pop_.phase != 4) { printf("FAIL POP: no result card (phase %d)\n", g.pop_.phase); bad++; }
  gameBack(g, p); expect(S_MAIN, "POP: BACK leaves the score");
  tapIcon(g, p, IC_LITTER); expect(S_MAIN, "nothing to scoop");
  // a poop while you're in a menu still plays the litter box animation when you come back
  g.pet.d.digestTimer = 2.5f; g.pet.d.resent = 0;
  tapIcon(g, p, IC_METER); g.simulate(3, false); run(g, p, 0.3f); expect(S_METER, "meter");
  tapIcon(g, p, IC_PLAY); run(g, p, 0.3f); expect(S_MENU, "play menu"); tapIcon(g, p, IC_PLAY); run(g, p, 0.2f);
  expect(S_ANIM, "potty shown after menu");
  run(g, p, 3.5f);
  if (!g.nameBuf()[0]) { printf("FAIL no starting name\n"); bad++; }
  { // every start gets a random name: 12 fresh devices shouldn't all agree
    int same = 0;
    for (int i = 0; i < 12; i++) { SimPlat q; q.seed = 1000u + i * 7919u; Game h(&q); h.begin(); if (!strcmp(h.nameBuf(), g.nameBuf())) same++; }
    if (same >= 12) { printf("FAIL the starting name isn't random (%s every time)\n", g.nameBuf()); bad++; }
  }
  // persistence: save, reload into a fresh game
  g.saveNow();
  Game g2(&p); g2.begin();
  if (!g2.sv.hasBlob || strcmp(g2.pet.d.name, g.pet.d.name)){ printf("FAIL reload\n"); bad++; }
  // a save made in the old HARD mode opens in the one remaining mode, straight to the fella
  g.sv.mode = (Mode)1; g.saveNow();   // 1 = the retired hard mode
  Game g3(&p); g3.begin();
  if (g3.sv.mode != MODE_EASY || g3.scr != S_MAIN) { printf("FAIL old hard save: mode %d screen %d\n", g3.sv.mode, (int)g3.scr); bad++; }
  printf("flows: %s\n", bad ? "FAILED" : "all ok");
  return bad ? 1 : 0;
}

// Random taps, holds and drags all over the screen, with random time jumps. Checks invariants every frame.
static int cmdFuzz(int seeds) {
  int bad = 0;
  for (int seed = 1; seed <= seeds; seed++) {
    SimPlat p;
    Game g(&p);
    g.begin();
    uint32_t r = (uint32_t)seed * 2654435761u;
    auto rnd = [&](int n) { r ^= r << 13; r ^= r >> 17; r ^= r << 5; return (int)(r % (uint32_t)n); };
    for (int it = 0; it < 6000; it++) {
      const int k = rnd(100);
      const int x = rnd(W), y = rnd(H);
      if (k < 55) tap(g, p, x, y);
      else if (k < 60) { for (int i = 0; i < 45; i++) step(g, p, true, x, y); step(g, p); }
      else if (k < 65) { int x2 = rnd(W), y2 = rnd(H); for (int i = 0; i <= 10; i++) step(g, p, true, x + (x2 - x) * i / 10, y + (y2 - y) * i / 10); step(g, p); }
      else if (k < 80) run(g, p, 0.5f + rnd(30) / 10.0f);
      else if (k < 88) g.simulate((float)(60 * (1 + rnd(120))), false);
      else if (k < 90) run(g, p, 0.2f);
      else if (k < 92) { p.ms += 1000u * (uint32_t)rnd(400); step(g, p); }   // long pause (screen goes off)
      else run(g, p, 0.1f);
      // invariants
      bool ok = true;
      if (g.scr >= S_COUNT) { printf("seed %d: bad screen %d\n", seed, g.scr); ok = false; }
      for (int i = 0; i < W * H; i++) if (fb.px[i] > 3) { printf("seed %d: bad shade\n", seed); ok = false; break; }
      if (g.pet.sickStack() > SICK_MAX) { printf("seed %d: sick stack %d\n", seed, g.pet.sickStack()); ok = false; }
      if (g.sv.hasBlob && (g.pet.d.hunger < 0 || g.pet.d.hunger > 100 || g.pet.d.chonk > 130)) { printf("seed %d: stats out of range\n", seed); ok = false; }
      if (!ok) { bad++; break; }
    }
    printf("seed %d: screen %d, age %.1f h, hasBlob %d, sick %u, fellas %u\n", seed, g.scr, g.pet.d.age / 3600, g.sv.hasBlob, (unsigned)g.sv.sickCount, g.sv.lifeBlobs);
  }
  printf("fuzz: %s\n", bad ? "FAILED" : "all ok");
  return bad ? 1 : 0;
}

// Random taps, holds and time jumps for a long while (run under ASan/UBSan): looks for crashes and stuck screens.
// A bot that plays Dodge well (it sees every drop) to check that ~27-30 s is the ceiling.
namespace lf {
struct DodgeBot {
  static int run(int seed) {
    SimPlat p; p.ms = 1000 + seed * 7919;
    Game g(&p); g.begin();
    tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run2(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); run2(g, p, 3);
    g.pet.d.hunger = 100; g.pet.rng = 1234567u + seed * 99991u;
    g.debugAct(5); skipCard(g, p);
    const int gs = g.gameSprite();
    const int w = spriteW(gs), cy = GAME_MH - 1 - spriteH(gs);
    for (int f = 0; f < 30 * 60 && g.dg_.phase == 1; f++) {
      float bestScore = -1e9; int bestX = (int)g.dg_.x;
      for (int x = 0; x <= MW - w; x++) {
        // roll the future forward 2 s: they run to x at full speed; first time any drop would hit their
        float safe = 2.0f;
        for (float tt = 0; tt < 2.0f; tt += 1.0f / 30) {
          float cxp = g.dg_.x + (x > g.dg_.x ? 1 : -1) * 34.0f * tt;
          if ((x >= g.dg_.x && cxp > x) || (x <= g.dg_.x && cxp < x)) cxp = (float)x;
          const int cxi = (int)cxp;
          bool hit = false;
          for (auto& it : g.dg_.it) if (it.on) { const float y = it.y + it.v * tt; if (y + it.h - 1 >= cy + 2 && y < GAME_MH - 1 && it.x + it.w > cxi + 1 && it.x < cxi + w - 1) hit = true; }
          if (hit) { safe = tt; break; }
        }
        const float sc = safe - fabsf(x - (MW - w) / 2.0f) * 0.002f;
        if (sc > bestScore) { bestScore = sc; bestX = x; }
      }
      step(g, p, true, MX + (bestX + w / 2) * DOT + 1, MY + 60);
    }
    return (int)(g.dg_.phase == 1 ? 99 : g.dg_.score * 10);
  }
  static void run2(Game& g, SimPlat& p, float s) { int n = (int)(s * 30); for (int i = 0; i < n; i++) step(g, p); }
};
}  // namespace lf

// First-hour lessons: answer each request with its icon; the Lil Blob only grows up after all 8.
static int cmdLessons() {
  SimPlat p; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f);
  int bad = 0, answered = 0;
  for (int min = 0; min < 120 && answered < 8; min++) {
    g.simulate(60, false); g.idleSec = 0; run(g, p, 1.5f);   // the player picks the device up and looks
    if (g.scr == S_ANIM) run(g, p, 3.5f);
    if (min == 95 && g.scr == S_EVOLVE && (g.pet.d.pad2 & 0xBF) != 0xBF) { printf("FAIL picker opened before lessons were done\n"); bad++; }
    if (min == 0) printf("  clock %02d:%02d\n", g.hour, g.minute);
    // medicine and the light are taught by the timed sickness and the sleepy nap
    while (g.pet.sick()) { printf("  min %3d: sick -> medicine\n", min); g.debugAct(-1); tapIcon(g, p, IC_MEDS); run(g, p, 3.0f); }
    if (g.pet.sleeping && !(g.pet.d.pad1[1] & 1)) { printf("  min %3d: sleepy -> light off\n", min); tapIcon(g, p, IC_LIGHT); run(g, p, 0.5f); }
    const int want = g.tutWant();
    if (want < 0) continue;
    if (g.scr != S_MAIN) { g.debugAct(-1); }
    printf("  min %3d: wants icon %d (reason %d)\n", min, want, (int)g.callReason());
    tapIcon(g, p, want); run(g, p, 0.3f);
    if (g.scr == S_MENU) { tapDot(g, p, 10, 4); run(g, p, 0.5f); }
    if (g.scr == S_POP) { popPlay(g, p); run(g, p, 2.6f); }
    if (g.scr == S_SCRUB) { scrubSolve(g, p); run(g, p, 2.5f); }
    if (g.scr == S_DODGE || g.scr == S_METER) { tapIcon(g, p, IC_METER); g.debugAct(-1); }
    run(g, p, 3.5f);
    answered++;
  }
  g.simulate(120, false); run(g, p, 1.0f);
  printf("lessons: answered %d, all used %d, coins %u, screen %d\n", answered, (g.pet.d.pad2 & 0xBF) == 0xBF, (unsigned)g.sv.sickCount, (int)g.scr);
  if ((g.pet.d.pad2 & 0xBF) != 0xBF) { printf("FAIL lessons incomplete\n"); bad++; }
  if (g.pet.d.age > BABY_END && g.scr != S_EVOLVE) { g.simulate(5, false); run(g, p, 0.5f); }
  {   // ignore the lessons: still a Lil Blob at 2 hours, no picker
    SimPlat p2; Game h(&p2); h.begin(); tap(h, p2, 92, 195); tap(h, p2, 92, 100); tap(h, p2, 92, 182); tapDot(h, p2, 20, 14); run(h, p2, SQUEEZE_SECS + 0.2f);
    for (int m = 0; m < 130; m++) { h.simulate(60, false); h.pet.d.hunger = 80; h.pet.d.fun = 80; h.pet.d.health = 90; }
    run(h, p2, 1.0f);
    if (h.scr == S_EVOLVE || h.form() != F_BABY) { printf("FAIL grew up without the lessons (screen %d form %d)\n", (int)h.scr, (int)h.form()); bad++; }
  }
  printf("lessons: %s\n", bad ? "FAILED" : "ok");
  return bad;
}

// Training + sleep visuals, from a clean start.
static int cmdTrain(const char* dir) {
  outDir = dir;
  SimPlat p; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f);
  g.pet.d.pad2 = 0xC0FF; g.simulate(70, false); run(g, p, 4);
  g.pet.d.hunger = g.pet.d.fun = g.pet.d.health = 90; g.pet.d.droppings = 0;
  // asleep, lights off
  g.idleSec = 100; run(g, p, 2.0f);
  printf("sleeping %d\n", (int)g.pet.sleeping);
  tapIcon(g, p, IC_LIGHT); run(g, p, 0.5f);
  printf("sleeping %d light off %d screen %d\n", (int)g.pet.sleeping, g.pet.d.pad1[1] & 1, (int)g.scr);
  for (int i = 0; i < 4; i++) { run(g, p, 0.5f); char nm[24]; snprintf(nm, sizeof nm, "t_dark_%d", i); shot(g, nm); }
  return 0;
}


// touch: taps that land a little off, drift as the finger lifts, or are over between two frames
static int cmdTouch() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("  %-44s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; };
  SimPlat p; p.ms = 5000;
  Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); run(g, p, 3);
  g.pet.d.hunger = 100; g.pet.d.giftOnFloor = GIFT_FLOWER;
  run(g, p, 1);
  // a gift drawn at dots (0..7, 23..27); tap 4 dots above it
  const int g0 = g.pet.d.giftCount;
  tapDot(g, p, 4, MH - 9); run(g, p, 0.3f);
  check(g.pet.d.giftCount == g0 + 1 && g.pet.d.giftOnFloor == 0, "gift tapped 4 dots off");
  run(g, p, GIFT_SECS);   // (the gift's opening plays out first)
  // a quick tap that drifts 30 px while lifting still feeds them
  g.pet.d.hunger = 50;
  step(g, p, true, ICON_X[0] + 8, ICON_TOP_Y + 8); step(g, p, true, ICON_X[0] + 8 + 30, ICON_TOP_Y + 8); step(g, p); step(g, p);
  check(g.scr == S_ANIM && g.anim() == AN_EAT_MEAL, "quick tap with 30 px drift");
  run(g, p, g.eatSecs() + 0.5f);
  g.debugAct(-1); run(g, p, 0.3f);
  run(g, p, 0.5f);
  // POP: a finger down on the LCD takes aim, lifting it fires
  g.debugAct(13); skipCard(g, p);
  check(g.scr == S_POP && g.pop_.phase == 1, "POP open, the card gone");
  step(g, p, true, 40, MY + 60); step(g, p, true, 60, MY + 60);
  check(g.pop_.aiming && g.pop_.phase == 1 && g.pop_.ang < 0, "POP: a finger on the LCD aims (left of the middle: to the left)");
  step(g, p, true, 150, MY + 150);
  check(g.pop_.aiming && g.pop_.ang > 0.5f, "POP: the aim follows the finger, even off the LCD");
  step(g, p);
  check(g.pop_.phase == 2, "POP: lifting the finger fires");
  g.debugAct(-1); run(g, p, 0.5f);

  return fails ? 1 : (printf("touch: all ok\n"), 0);
}

// litter: Bubble Pop Rush
// a new fella doesn't sleep in its first 30 minutes (even at night); after that, normal bedtime
static int cmdNewborn() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("  %-56s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; };
  SimPlat p; p.ms = 4000; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); p.setClock(23, 0); run(g, p, 1.5f);   // bedtime
  tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f);
  bool slept = false;
  for (int m = 0; m < 29; m++) { g.simulate(60, false); run(g, p, 0.1f); if (g.pet.sleeping && g.pet.nap <= 0) slept = true; }
  check(!slept, "no bedtime in the first 29 minutes, at night (naps aside)");
  for (int m = 0; m < 4; m++) { g.simulate(60, false); run(g, p, 0.1f); }
  g.simulate(60, false); run(g, p, 0.5f);
  check(g.pet.sleeping, "asleep once 30 minutes are up (it is still night)");
  return fails ? (printf("newborn: %d FAILED\n", fails), 1) : (printf("newborn: all ok\n"), 0);
}

// the name page: type your own, delete, random, then Let's goo!
static int cmdName() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("  %-56s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; };
  SimPlat p; p.ms = 4000;
  Game g(&p); g.begin();
  tap(g, p, 92, 195); run(g, p, 0.3f); tap(g, p, 92, 100); run(g, p, 0.3f);   // the clock's OK
  check(g.scr == S_SETUP_NAME, "name page after the clock");
  const int kw = 22, kh = 20, x0 = (W - (7 * 22 + 6 * 2)) / 2, y0 = 38;
  auto key = [&](int i) { tap(g, p, x0 + (i % 7) * (kw + 2) + kw / 2, y0 + (i / 7) * (kh + 2) + kh / 2); run(g, p, 0.1f); };
  const char first[12] = {0}; (void)first;
  check(g.nameBuf()[0] != 0, "starts with a random name");
  key('Z' - 'A');
  check(!strcmp(g.nameBuf(), "Z"), "the first key replaces the random name");
  key('E' - 'A'); key('D' - 'A');
  check(!strcmp(g.nameBuf(), "Zed"), "capital first letter, then small letters");
  key(27); key('B' - 'A'); key('O' - 'A'); key('B' - 'A');
  check(!strcmp(g.nameBuf(), "Zed Bob"), "a space starts a new capital");
  key(26); key(26); key(26); key(26);
  check(!strcmp(g.nameBuf(), "Zed"), "DEL removes letters");
  for (int i = 0; i < 14; i++) key('A' - 'A' + i);
  check(strlen(g.nameBuf()) == 10, "names stop at 10 letters");
  for (int i = 0; i < 12; i++) key(26);
  check(g.nameBuf()[0] == 0, "DEL can clear it all");
  tap(g, p, 92, 182); run(g, p, 0.3f);
  check(g.scr == S_SETUP_NAME, "Let's goo! does nothing with no name");
  { char seen[8][12]; int n = 0, diff = 0;
    for (int i = 0; i < 8; i++) { tap(g, p, 92, 144); run(g, p, 0.1f); strcpy(seen[n++], g.nameBuf()); if (i && strcmp(seen[i], seen[i - 1])) diff++; }
    check(diff >= 5 && g.nameBuf()[0], "Random name gives a different name each tap"); }
  key('Q' - 'A');
  check(!strcmp(g.nameBuf(), "Q"), "typing after a random name starts fresh");
  key('U' - 'A'); key(27);
  tap(g, p, 92, 182); run(g, p, 0.5f);
  check(g.scr == S_MAIN && !strcmp(g.pet.d.name, "Qu"), "Let's goo! starts the blob with that name (trailing space dropped)");
  return fails ? (printf("name: %d FAILED\n", fails), 1) : (printf("name: all ok\n"), 0);
}

// growth: a new stage reached while asleep waits for them to wake up
static int cmdGrowth() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("  %-52s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; };
  const float ages[3] = {BABY_END + 30, CHILD_END + 30, TEEN_END + 30};
  for (int st = 0; st < 3; st++) {
    SimPlat p; p.ms = 4000 + st * 31; Game g(&p); g.begin();
    tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); g.endNewborn(); run(g, p, 3);
    g.pet.d.pad2 = 0; g.pet.d.pad0[0] = st == 0 ? 0 : st == 1 ? 1 : 0x05;
    g.pet.d.hunger = g.pet.d.fun = 90;
    // asleep with the light off when the stage arrives
    g.pet.d.pad2 |= 0x2000; g.pet.d.nextSick = 1e9f;
    p.setClock(23, 0); run(g, p, 1.5f);   // night: they are asleep (the clock is read once a second)
    g.pet.sleeping = true; g.pet.d.pad1[1] = 1; g.pet.d.age = ages[st];
    bool opened = false;
    for (int i = 0; i < 90; i++) { g.pet.sleeping = true; step(g, p); if (g.scr == S_EVOLVE || g.anim() == AN_LEVELUP) opened = true; }
    char b[64]; snprintf(b, sizeof b, "stage %d: no picker while asleep, light off", st + 1); check(!opened, b);
    // asleep with the light on (a nap)
    p.setClock(13, 0); g.pet.nap = 600; run(g, p, 1.5f);   // daytime nap: worn out
    g.pet.d.pad1[1] = 0; g.pet.sleeping = true; g.pet.nap = 600;
    int asleepFrames = 0;
    for (int i = 0; i < 90; i++) { g.idleSec = 60; step(g, p); if (g.pet.sleeping) asleepFrames++; if ((g.scr == S_EVOLVE || g.anim() == AN_LEVELUP) && g.pet.sleeping) opened = true; }
    if (asleepFrames < 80) printf("    (nap only lasted %d frames)\n", asleepFrames);
    snprintf(b, sizeof b, "stage %d: no picker during a nap", st + 1); check(!opened, b);
    // wakes up: now it opens
    g.pet.sleeping = false; g.pet.nap = 0; g.idleSec = 0;   // (the nap is over: the picker waits for them to be really awake)
    // first the level-up: they pulse small-big three times with sounds, and only then the picker
    const int boing0 = p.soundCount[SND_BOING], coin0 = p.soundCount[SND_COIN], win0 = p.soundCount[SND_WIN];
    int frames = 0, lvl = 0, minLit = 9999, maxLit = 0; bool pickerEarly = false;
    for (int i = 0; i < 150 && g.scr != S_EVOLVE; i++) {
      g.idleSec = 0; step(g, p); frames++;
      if (g.anim() == AN_LEVELUP) { lvl++; if (lvl < 60) { int n = 0; for (int k = 0; k < MW * MH; k++) if (g.dots()[k]) n++; if (n < minLit) minLit = n; if (n > maxLit) maxLit = n; } }
      if (g.scr == S_EVOLVE && lvl < 60) pickerEarly = true;
    }
    snprintf(b, sizeof b, "stage %d: picker opens once awake", st + 1); check(g.scr == S_EVOLVE, b);
    snprintf(b, sizeof b, "stage %d: the level-up plays first (%.1f s)", st + 1, lvl / 30.0f); check(!pickerEarly && lvl / 30.0f > LEVELUP_SECS - 0.2f && lvl / 30.0f < LEVELUP_SECS + 0.2f, b);
    snprintf(b, sizeof b, "stage %d: they swell and shrink (%d to %d dots lit)", st + 1, minLit, maxLit); check(maxLit > minLit + 8, b);
    snprintf(b, sizeof b, "stage %d: level-up sounds (boings, a sparkle, then the fanfare)", st + 1);
    check(p.soundCount[SND_BOING] - boing0 >= 2 && p.soundCount[SND_COIN] - coin0 >= 1 && p.soundCount[SND_WIN] - win0 >= 1, b);
  }
  { // the developer's LEVEL UP (the developer page): from a new Lil Blob, each press opens the next stage's picker, at night too
    SimPlat p; p.ms = 5150; Game g(&p); g.begin();
    tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f);
    p.setClock(23, 30); run(g, p, 1.5f);
    char b[64];
    for (int st = 1; st <= 3; st++) {
      const int next = g.debugNextLevel();
      g.setScreen(S_DEV); run(g, p, 0.1f); tap(g, p, ABOUT_X1 + 40, ABOUT_DEV_Y + ABOUT_BTN_H + ABOUT_GAP + 17);
      for (int i = 0; i < 200 && g.scr != S_EVOLVE; i++) { g.idleSec = 0; step(g, p); }
      snprintf(b, sizeof b, "LEVEL UP %d: the stage %d picker opens", st, st); check(next == st && g.scr == S_EVOLVE && g.pendingEvolution() == st, b);
      run(g, p, 0.6f);
      for (int i = 0; i < 300 && g.scr != S_MAIN; i++) { g.idleSec = 0; if (g.scr == S_EVOLVE) tapDot(g, p, MW / 2, 20); step(g, p); }
      snprintf(b, sizeof b, "LEVEL UP %d: a look is picked", st); check(g.evoChoice(st) != 0, b);
    }
    g.pet.d.pad0[1] = 1;   // LOCK: no level up
    check(g.debugNextLevel() == 0 && !g.debugLevelUp(), "LEVEL UP: not while locked");
  }
  return fails ? (printf("growth: %d FAILED\n", fails), 1) : (printf("growth: all ok\n"), 0);
}

#include "report.inc"

// The squeeze out of the dropper: when does the first HELLO! ask for attention?   ./sim hello
static int cmdHello() {
  SimPlat p; p.ms = 321; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14);
  float t = 0; bool got = false;
  for (int i = 0; i < 30 * 12 && !got; i++) { step(g, p); t += 1 / 30.0f; if (g.callReason() == CR_HELLO) got = true; }
  printf("  HELLO! %.1f s after the push (the drop lands at 5.0 s)\n", t);
  const bool ok = got && t >= 5.8f && t <= 7.1f;
  printf("hello: %s\n", ok ? "ok" : "FAIL");
  return ok ? 0 : 1;
}

// Frames of the absorbing eat animation: ./sim eatshots <dir> [child pick 1-3]
static int cmdEatShots(const char* dir, int child) {
  outDir = dir;
  SimPlat p; p.ms = 99; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); run(g, p, 3);
  PetData& d = g.pet.d; d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.pad0[0] = (uint8_t)child; d.age = BABY_END + 60; d.hunger = 20; 
  g.scr = S_MAIN; g.pet.sleeping = false; run(g, p, 1);
  g.debugAct(0);
  for (int i = 0; i < 12 * 30; i++) { step(g, p); if (i % 12 == 0) shot(g, "eat"); }
  return 0;
}

// The evolution tree: every path through the picker, tapped for real.   ./sim tree

// JUMP oracle: can any plan (a jump at frame t1, maybe a double jump at t2) survive the next 1.4 s with the things already on screen?
static bool runSurvives(Game& g, int t1, int t2, int frames) {
  Game::Jump saved = g.jp_;
  bool ok = true;
  for (int f = 0; f < frames && ok; f++) { g.jumpStep(1.0f / 30, f == t1 || f == t2, true); if (g.jp_.phase != 1) ok = false; }
  g.jp_ = saved;
  return ok;
}
static bool runThreat(Game& g) {   // anything closer than ~75 dots that matters?
  for (int k = 0; k < 6; k++) if (g.jp_.ob[k].on && g.jp_.ob[k].kind != 6 && g.jp_.ob[k].x < 75) return true;
  return false;
}
// policy 0 = jump only when forced (latest), 1 = jump as soon as a plan allows, 2 = random among the allowed. Returns frames survived; viableFails counts frames with NO surviving plan.
static int runKinds[8];
static int runProof(Game& g, int policy, bool boostAlways, int maxFrames, int& viableFails, int& presses, uint32_t seed) {
  const int H = 42;
  viableFails = 0; presses = 0;
  uint32_t rs = seed * 2654435761u + 1;
  Game::Jump& r = g.jp_;
  memset(&r, 0, sizeof r); r.next = 40; r.phase = 1;
  int f = 0;
  for (; f < maxFrames && r.phase == 1; f++) {
    if (boostAlways) r.boost = 5;
    bool press = false;
    if (runThreat(g)) {
      bool any = runSurvives(g, -1, -1, H);
      if (!any) for (int a = 0; a < H && !any; a++) { if (runSurvives(g, a, -1, H)) any = true; else for (int b = a + 1; b < H && !any; b++) any = runSurvives(g, a, b, H); }
      if (!any) viableFails++;
      if (!runSurvives(g, -1, -1, H)) {                       // standing still dies: something has to be done
        bool jumpNow = false, dblNow = false;
        if (r.y <= 0.01f) {
          // a jump now works if some follow-up (none or a double) survives
          jumpNow = runSurvives(g, 0, -1, H); for (int b = 1; b < H && !jumpNow; b++) jumpNow = runSurvives(g, 0, b, H);
          bool later = false;                                  // does waiting a frame still leave a plan?
          for (int a = 1; a < 3 && !later; a++) { later = runSurvives(g, a, -1, H); for (int b = a + 1; b < H && !later; b++) later = runSurvives(g, a, b, H); }
          if (jumpNow && (policy == 1 || !later || (policy == 2 && (rs = rs * 1664525u + 1013904223u, (rs >> 16) % 5 == 0)))) press = true;
        } else if (!r.air2) {
          dblNow = runSurvives(g, 0, -1, H);
          bool later = runSurvives(g, 1, -1, H) || runSurvives(g, 2, -1, H);
          if (dblNow && (policy == 1 || !later || (policy == 2 && (rs = rs * 1664525u + 1013904223u, (rs >> 16) % 5 == 0)))) press = true;
        }
      }
    }
    if (press) presses++;
    bool was[6]; for (int k = 0; k < 6; k++) was[k] = r.ob[k].on;
    g.jumpStep(1.0f / 30, press, false);
    for (int k = 0; k < 6; k++) if (r.ob[k].on && !was[k]) runKinds[r.ob[k].kind]++;
    if (getenv("GAMES_SHOTS") && seed == 107) { static int shots[8]; for (int k = 0; k < 6; k++) if (r.ob[k].on && r.ob[k].kind >= 3 && r.ob[k].x < 22 && r.ob[k].x > 14 && shots[r.ob[k].kind] < 1) { shots[r.ob[k].kind]++; outDir = getenv("GAMES_SHOTS"); char nm[16]; snprintf(nm, sizeof nm, "runk%d", r.ob[k].kind); g.frame(fb, false, 0, 0); shot(g, nm); } }
  }
  return f;
}

// ORBIT CATCH bot: hop to where the next star is, away from the next rock
static void orbitBot(Game& g, SimPlat& p) {
  auto& o = g.orb_;
  int want = o.lane; float best = 9;
  for (int k = 0; k < 14; k++) if (o.it[k].on) { const float d = o.it[k].a - o.th; if (d > 0.12f && d < best && d < 1.1f) { best = d; want = o.it[k].kind == 0 ? o.it[k].lane : 1 - o.it[k].lane; } }
  for (int k = 0; k < 14; k++) if (o.it[k].on && o.it[k].kind == 1) { const float d = o.it[k].a - o.th; if (d > -0.3f && d < 0.3f) want = 1 - o.it[k].lane; }
  static int lastHits = 0; static char snap[1024]; static int pre = 0;
  if (o.hits != lastHits) { if (o.hits > lastHits) printf("   HIT t=%.2f lane %d want %d prev: %s\n", o.t, o.lane, want, snap); lastHits = o.hits; }
  { char* q = snap; q += sprintf(q, "[lane %d th %.2f]", o.lane, o.th); for (int k = 0; k < 14; k++) if (o.it[k].on && o.it[k].a - o.th < 1.3f) q += sprintf(q, " (k%d l%d d%.2f)", o.it[k].kind, o.it[k].lane, o.it[k].a - o.th); (void)pre; }
  if (want != o.lane) { step(g, p, true, 46, 100); step(g, p); } else step(g, p);
}
// JUMP and ORBIT CATCH: the new games work for every look
static int cmdNewGames() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("  %-60s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; };
  SimPlat p; p.ms = 999; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); run(g, p, 3);
  PetData& d = g.pet.d;
  const float ages[4] = {BABY_END - 100, CHILD_END - 100, TEEN_END - 100, TEEN_END + 100};
  int bestAll = 0;
  for (int st = 0; st < 4; st++) {
    d.pad0[0] = st == 0 ? 0 : st == 1 ? Game::packLooks(1, 0, 0) : st == 2 ? Game::packLooks(1, 1, 0) : Game::packLooks(1, 1, 1);
    d.age = ages[st]; d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.hunger = d.fun = 90; d.health = 100;
    g.scr = S_MAIN; g.pet.sleeping = false; run(g, p, 0.5f);
    // JUMP: hands off, they run into the first thing
    g.debugAct(11); skipCard(g, p);
    check(g.scr == S_JUMP, "JUMP opens");
    for (int i = 0; i < 30 * 10 && g.jp_.phase < 3; i++) step(g, p);
    check(g.jp_.phase == 3 && g.jp_.score < 40, "JUMP: not jumping ends the run");
    // JUMP: a bot that jumps just before things reach it
    g.debugAct(-1); run(g, p, 0.3f); g.debugAct(11); skipCard(g, p);
    int jumps = 0, vf = 0;
    for (int pol = 0; pol < 3; pol++) {
      const int fr = runProof(g, pol, false, 30 * 90, vf, jumps, 100 + st * 7 + pol);
      printf("  look %d (stage %d) policy %d: ran %d frames, %d presses, %d impossible frames, %.0f m\n", (int)g.form(), st, pol, fr, jumps, vf, g.jp_.dist / 4);
      check(vf == 0, "JUMP: no impossible situations (some plan always survives)");
      check(g.jp_.phase == 1, "JUMP: the oracle survives 90 s");
      check(g.jp_.dist / 4 >= 300 && g.jp_.wallDone, "JUMP: 300 m reached, and a double jump over a tall wall was made (4 hearts possible)");
      bestAll = bestAll > (int)g.jp_.dist ? bestAll : (int)g.jp_.dist;
    }
    printf("  spawned so far: block %d crate %d mat %d hole %d bird %d pillar %d bolt %d\n", runKinds[0], runKinds[1], runKinds[2], runKinds[3], runKinds[4], runKinds[5], runKinds[6]);
    { const int fr = runProof(g, 2, true, 30 * 60, vf, jumps, 555 + st); (void)fr;
      check(vf == 0 && g.jp_.phase == 1, "JUMP: boosted the whole time, still always a way through"); }
    g.debugAct(-1); run(g, p, 0.3f);
    // ORBIT CATCH
    g.debugAct(12); skipCard(g, p);
    check(g.scr == S_ORBIT, "ORBIT opens");
    for (int i = 0; i < 30 * 40 && g.orb_.phase < 3; i++) {
      if (getenv("GAMES_SHOTS") && st == 3 && (i == 200 || i == 260 || i % 9 == 0)) { outDir = getenv("GAMES_SHOTS"); char nm[24]; snprintf(nm, sizeof nm, "orbit_%04d", i); shot(g, nm); }
      orbitBot(g, p);
    }
    printf("  look %d: orbit bot caught %d stars, %d hits\n", (int)g.form(), g.orb_.stars, g.orb_.hits);
    check(g.orb_.phase == 3 && g.orb_.hits == 0 && g.orb_.stars >= 20, "ORBIT: hopping to the stars and away from rocks works");
    if (getenv("GAMES_SHOTS") && st == 3) { outDir = getenv("GAMES_SHOTS"); shot(g, "orbit_result"); }
    g.debugAct(-1); run(g, p, 0.3f); g.debugAct(12); skipCard(g, p);
    run(g, p, 40);   // hands off: it ends by itself
    check(g.orb_.phase == 3, "ORBIT: it ends by itself");
    if (st == 3) {   // twenty different skies: a bot that hops in time never gets hit
      int bad = 0;
      for (int sd = 0; sd < 20; sd++) {
        g.debugAct(-1); run(g, p, 0.2f); g.pet.rng = 7919u * (sd + 3); g.debugAct(12); skipCard(g, p);
        for (int i = 0; i < 30 * 40 && g.orb_.phase < 3; i++) orbitBot(g, p);
        if (g.orb_.hits) bad++;
      }
      check(bad == 0, "ORBIT: 20 skies, no unavoidable rock");
    }
    g.debugAct(-1); run(g, p, 0.3f);
  }
  (void)bestAll;
  return fails ? (printf("games: %d FAILED\n", fails), 1) : (printf("games: all ok\n"), 0);
}

// Big Blorbus: needs an old fella and a Lil Fella that has a Big form; never eats
static int cmdBlorbus() {
  int fails = 0, eligible = 0, others = 0;
  auto check = [&](bool ok, const char* what) { if (!ok) { printf("  FAIL %s\n", what); fails++; } };
  SimPlat p; p.ms = 4242; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); run(g, p, 3);
  PetData& d = g.pet.d;
  bool seenBig[F_COUNT] = {};
  auto ready = [&](int c, int t, int a) {
    d.pad0[0] = Game::packLooks(c + 1, t + 1, a + 1); d.pad1[1] &= ~(7 << 2); d.pad0[1] = 0;
    d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.age = AGE_BLORBUS + 100; d.hunger = d.fun = 90; d.health = 100;
    g.scr = S_MAIN; g.pet.sleeping = false; d.pad1[1] &= ~1;
  };
  for (int c = 0; c < 3; c++) {
    d.pad0[0] = Game::packLooks(c + 1, 0, 0);
    for (int t = 0; t < g.evoCount(2); t++) {
      d.pad0[0] = Game::packLooks(c + 1, t + 1, 0);
      for (int a = 0; a < g.evoCount(3); a++) {
        ready(c, t, a);
        const Form fin = g.evoOption(3, a).form;
        const Form big = Game::bigOf(fin, c + 1);
        check(g.form() == fin, "before the pick they are still their Lil Fella");
        if (big == F_COUNT) { others++; check(g.pendingEvolution() == 0, "a Lil Fella without a Big form is never offered one"); continue; }
        eligible++;
        check(g.pendingEvolution() == 4, "old enough: Big Blorbus is offered");
        d.pad0[1] = 1; check(g.pendingEvolution() == 0, "not offered while locked"); d.pad0[1] = 0;
        d.age = AGE_BLORBUS - 100; check(g.pendingEvolution() == 0, "not offered before the age");
        d.age = AGE_BLORBUS + 100;
        for (int i = 0; i < 200 && g.scr != S_EVOLVE; i++) { g.idleSec = 0; g.pet.sleeping = false; step(g, p); }
        check(g.scr == S_EVOLVE, "the picker opens");
        run(g, p, 0.6f);
        check(g.evoCount(4) == 2 && g.evoOption(4, 0).form == big && g.evoOption(4, 1).form == F_COUNT, "two choices: the Big form or stay");
        tapDot(g, p, MW / 2, 20); run(g, p, 0.4f); run(g, p, 2.6f); g.scr = S_MAIN;
        check(g.form() == big, "picking it makes them Big");
        check(stageOfForm(g.form()) == 4 && !strcmp(g.lifeStageName(), "BIG BLORBUS"), "stage name");
        check(Game::lookName(big)[0] != 0, "has a name");
        check(g.pendingEvolution() == 0, "no second offer");
        seenBig[big] = true;
        // living as a Big Blorbus: wanders without trouble
        int idle, alt, sl; g.blobSprite(big, idle, alt, sl);
        const int w = spriteW(idle);
        float lo = 999, hi = -999, hxMax = 0; bool shotA = false;
        d.hunger = 5;
        for (int i = 0; i < 90 * 30; i++) { g.idleSec = 0; g.pet.sleeping = false; step(g, p); lo = lo < g.blobX() ? lo : g.blobX(); hi = hi > g.blobX() ? hi : g.blobX(); hxMax = hxMax > fabsf(g.ballHx_) ? hxMax : fabsf(g.ballHx_); if (g.scr != S_MAIN) { g.scr = S_MAIN; } d.droppings = 0; d.floorMess = 0;
          if (getenv("BLORBUS_SHOTS")) { outDir = getenv("BLORBUS_SHOTS"); if (big == F_BB_BLOBBERT && (g.blobX() < -1 || g.blobX() > MW - w + 1) && !shotA) { shotA = true; shot(g, "blobbert_squish"); } if (big == F_BB_BALLBOI && fabsf(g.ballHx_) > 3.2f && !shotA) { shotA = true; shot(g, "ballboi_slam"); } if (big == F_BB_ALIEN && i == 900 && !shotA) { shotA = true; shot(g, "alien"); } } }
        if (getenv("BLORBUS_SHOTS")) { outDir = getenv("BLORBUS_SHOTS"); g.debugAct(6); for (int pg = 0; pg < 4; pg++) { run(g, p, 0.3f); shot(g, "meter"); tapDot(g, p, 20, 14); } g.debugAct(-1); run(g, p, 0.3f); }
        check(lo >= -3 && hi <= MW - w + 3, "stays near the screen");
        if (big == F_BB_BLOBBERT) check(lo < 0 || hi > MW - w, "the too-big blob reaches the sides (and squishes)");
        if (big == F_BB_BALLBOI) check(hxMax > 2.5f, "the hamster slides around inside the ball");
        g.scr = S_MAIN; run(g, p, 0.3f);
        d.hunger = 50; tapIcon(g, p, IC_FEED); run(g, p, 0.3f); check(g.scr == S_ANIM, "a Big Blorbus eats a meal from the Feed icon");
        g.scr = S_MAIN; run(g, p, 0.3f); tapIcon(g, p, IC_PLAY); run(g, p, 0.3f); tapDot(g, p, 10, 6); skipCard(g, p);
        check(g.scr == S_ORBIT, "ORBIT CATCH is in the Play menu, in place of MOVE");
        for (int i = 0; i < 30 * 40 && g.orb_.phase < 3; i++) orbitBot(g, p);
        check(g.orb_.phase == 3 && g.orb_.stars >= 20, "Orbit Catch can be played well");
        g.scr = S_MAIN; run(g, p, 0.3f);
      }
    }
  }
  // turning it down
  { ready(0, 0, 0); for (int i = 0; i < 200 && g.scr != S_EVOLVE; i++) { g.idleSec = 0; step(g, p); }
    run(g, p, 0.6f); tapDot(g, p, MW - 2, 14); run(g, p, 0.1f); tapDot(g, p, MW / 2, 20); run(g, p, 3.0f); g.scr = S_MAIN;
    check(g.evoChoice(4) == 7 && g.form() == g.evoOption(3, 0).form && g.pendingEvolution() == 0, "STAY keeps the Lil Fella and is not offered again"); }
  int distinct = 0; for (int i = 0; i < F_COUNT; i++) distinct += seenBig[i];
  printf("  %d paths can become Big Blorbus, %d cannot, %d Big forms reached\n", eligible, others, distinct);
  check(distinct == 3, "all three Big Blorbus are reachable");
  d.pad0[0] = Game::packLooks(1, 4, 3);   // Blobbert > Slosh > Ballboi: no Big Ballboi on that line
  check(Game::bigOf(F_AD_JELLY, 2) == F_COUNT && Game::bigOf(F_AD_PUFF, 3) == F_COUNT && Game::bigOf(F_AD_PUFF, 1) == F_BB_BLOBBERT, "Big Blobbert is for the Blobbert line only");
  check(Game::bigOf(F_AD_NIMBUS, 1) == F_BB_ALIEN && Game::bigOf(F_S1C, 1) == F_BB_ALIEN && Game::bigOf(F_S1C, 3) == F_BB_ALIEN && Game::bigOf(F_AD_LOAF, 1) == F_COUNT, "the Alien Cat is for Nimbus and Dapper, no longer Loaf");
  check(g.evoOption(3, 2).form == F_AD_BALLBOI && Game::bigOf(F_AD_BALLBOI, 1) == F_COUNT && Game::bigOf(F_AD_BALLBOI, 3) == F_BB_BALLBOI, "Big Ballboi is for the Cheeks line only");
  { // a Loaf: no Big Blorbus offered any more; one that already took the Alien Cat keeps it
    d.pad0[0] = Game::packLooks(2, 2, 1); d.age = AGE_BLORBUS + 100; d.pad1[1] &= ~(7 << 2);
    check(g.lilFellaForm() == F_AD_LOAF && g.pendingEvolution() == 0, "Loaf is not offered the Alien Cat now");
    d.pad1[1] |= (1 << 2);
    check(g.form() == F_BB_ALIEN, "a Loaf that already took the Alien Cat stays one");
    d.pad1[1] &= ~(7 << 2);
    d.pad0[0] = Game::packLooks(3, 1, 1); d.age = AGE_BLORBUS + 100;   // Cheeks > Bean > Dapper
    check(g.lilFellaForm() == F_S1C && g.pendingEvolution() == 4 && g.evoOption(4, 0).form == F_BB_ALIEN, "Dapper is offered the Alien Cat");
  }
  return fails ? (printf("blorbus: %d FAILED\n", fails), 1) : (printf("blorbus: all ok\n"), 0);
}

static int cmdTree() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { if (!ok) { printf("  FAIL %s\n", what); fails++; } };
  SimPlat p; p.ms = 777; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); run(g, p, 3);
  PetData& d = g.pet.d;
  int paths = 0, shots = 0;
  bool seen[F_COUNT] = {}, shotSeen[F_COUNT] = {};
  for (int c = 0; c < 3; c++) {
    d.pad0[0] = Game::packLooks(c + 1, 0, 0);
    const int nt = g.evoCount(2);
    for (int t = 0; t < nt; t++) {
      d.pad0[0] = Game::packLooks(c + 1, t + 1, 0);
      const int na = g.evoCount(3);
      check(na >= 1 && na <= 5, "a final list holds 1-5 looks");
      for (int a = 0; a < na; a++) {
        d.pad0[0] = 0; d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.age = BABY_END + 30; d.hunger = d.fun = 90; d.health = 100;
        g.scr = S_MAIN; g.pet.sleeping = false; d.pad1[1] &= ~1;
        const float ages[3] = {BABY_END + 30, CHILD_END + 30, TEEN_END + 30};
        const int sel[3] = {c, t, a};
        char nm[96];
        for (int st = 1; st <= 3; st++) {
          d.age = ages[st - 1];
          for (int i = 0; i < 200 && g.scr != S_EVOLVE; i++) { g.idleSec = 0; g.pet.sleeping = false; step(g, p); }
          snprintf(nm, sizeof nm, "path %d/%d/%d: picker opens at stage %d", c, t, a, st); check(g.scr == S_EVOLVE, nm);
          if (g.scr != S_EVOLVE) break;
          run(g, p, 0.6f);
          if (st == 1 && c == 0 && t == 0 && a == 0) { run(g, p, 0.1f); }
          for (int k = 0; k < sel[st - 1]; k++) { tapDot(g, p, MW - 2, 14); run(g, p, 0.1f); }
          tapDot(g, p, MW / 2, 20); run(g, p, 0.4f);
          snprintf(nm, sizeof nm, "path %d/%d/%d: pick at stage %d goes to the grow animation", c, t, a, st); check(g.scr == S_ANIM, nm);
          run(g, p, 2.6f); g.scr = S_MAIN;
        }
        snprintf(nm, sizeof nm, "path %d/%d/%d: picks stored", c, t, a);
        check(d.pad0[0] == Game::packLooks(c + 1, t + 1, a + 1), nm);
        const Form fin = g.form();
        check(fin == g.evoOption(3, a).form, "final form is the one picked");
        check(!strcmp(g.lifeStageName(), "LIL FELLA"), "final form is a Lil Fella");
        check(Game::lookName(fin)[0] != 0, "final form has a name");
        seen[fin] = true;
        if (getenv("TREE_SHOTS") && shots < 40 && !shotSeen[fin]) { shotSeen[fin] = true; outDir = getenv("TREE_SHOTS"); g.scr = S_MAIN; run(g, p, 1.0f); g.debugAct(0); run(g, p, 0.25f); shot(g, "final"); shots++; }
        paths++;
      }
    }
  }
  int distinct = 0; for (int i = 0; i < F_COUNT; i++) distinct += seen[i];
  printf("  %d paths, %d distinct final forms reached\n", paths, distinct);
  check(distinct >= 11, "every final form is reachable");
  // the Blunkus forms: every Blunkus is reachable and a Lil Blunkus
  for (int c = 1; c <= 3; c++) {
    d.pad0[0] = Game::packLooks(c, 0, 0);
    for (int t = 0; t < g.evoCount(2); t++) {
      d.pad0[0] = Game::packLooks(c, t + 1, 0); d.age = CHILD_END + 30;
      check(stageOfForm(g.evoOption(2, t).form) == 2, "a Lil Blunkus option is a Lil Blunkus");
    }
  }
  // saves from before the tree are re-packed, and only once
  d.pad1[1] = 0; d.pad0[0] = 1 | 1 << 2 | 4 << 4;   // old layout: Blobbert, Bean, Sprout (adult)
  g.migrateLooks();
  check((d.pad1[1] & 2) != 0, "migration marks the save");
  check((d.pad0[0] & 3) == 1 && ((d.pad0[0] >> 2) & 7) >= 1 && ((d.pad0[0] >> 2) & 7) <= 4, "migrated Lil Blunkus pick is valid");
  const uint8_t once = d.pad0[0]; g.migrateLooks(); check(d.pad0[0] == once, "migration runs once");
  d.pad1[1] = 0; d.pad0[0] = 3 | 2 << 2 | 7 << 4;   // old: Cheeks, Bun, Loaf
  g.migrateLooks();
  check(g.form() >= F_BABY, "migrated fella has a look");
  return fails ? (printf("tree: %d FAILED\n", fails), 1) : (printf("tree: all ok\n"), 0);
}


// Every way a life can end, how long neglect takes, and the friends log.   ./sim endings
static int cmdEndings() {
  int bad = 0;
  auto fail = [&](const char* what) { printf("FAIL %s\n", what); bad++; };
  struct Case { const char* nm; int want; };
  const Case cases[] = {{"too chonky", END_DISSOLVED}, {"untreated sickness", END_SICK}, {"zero happiness", END_SAD},
                        {"recycled", END_RECYCLED}, {"ran away", END_RAN_AWAY}};
  for (const Case& c : cases) {
    SimPlat p; Game g(&p); g.begin();
    tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f);
    PetData& d = g.pet.d;
    // a Lil Blunkus, lessons done, no scheduled sickness, and its Lil Fella look picked already (their age waits at a
    // stage whose look isn't picked: the recycled one would never reach the end of its month)
    d.pad2 = 0xE0FF; d.age = 2 * DAY; d.nextSick = 1e9f; d.pad0[0] = Game::packLooks(1, 1, 1);
    float awakeH = 0, totalH = 0;
    for (int m = 0; m < 30 * 24 * 6 && g.sv.hasBlob; m++) {   // 10-minute steps, a caring player except for one thing
      if (c.want != END_SAD) d.fun = 80;
      if (c.want == END_SAD) { d.fun = 0; d.resent = 0; }
      d.hunger = 80; d.floorMess = 0; d.droppings = 0;
      if (c.want == END_SICK) { if (m == 0) g.pet.getSick(SICK_LIGHT); }
      else while (g.pet.sick()) g.pet.vetVisit();
      if (c.want == END_DISSOLVED) d.chonk += 1;
      if (c.want == END_RECYCLED) { d.resent = 0; d.chonk = 50; }
      if (c.want == END_RAN_AWAY) { d.resent += 2; d.health = 100; }
      if (c.want != END_RAN_AWAY && c.want != END_SAD) d.resent = 0;
      if (g.pet.sleeping) d.pad1[1] |= 1; else d.pad1[1] &= (uint8_t)~1u;   // lights out while they sleep
      if (!g.pet.sleeping) awakeH += 1 / 6.0f;
      totalH += 1 / 6.0f;
      g.simulate(600, false);
    }
    run(g, p, 0.3f);
    const int got = g.sv.hall[0].ending;
    printf("  %-20s -> %-12s after %5.1f h (%5.1f h awake)\n", c.nm, g.sv.hasBlob ? "still alive" : endingName(got), totalH, awakeH);
    if (g.sv.hasBlob || got != c.want) fail(c.nm);
    if (g.scr != S_ENDING) fail("ending screen");
    if (c.want == END_SAD && (awakeH < 11.5f || awakeH > 13.5f)) fail("sadness should take ~12 awake hours");
    if (c.want == END_SICK && (awakeH < 28 || awakeH > 32)) fail("an untreated sickness should take ~30 awake hours");
    if (!(g.sv.hall[0].flags & HE_HOURS) || g.sv.hall[0].look == 0) fail("log entry");
    tapDot(g, p, 20, 14); run(g, p, 0.2f);                                   // a tap while they're still melting does nothing
    for (int k = 0; k < 45; k++) step(g, p, true, MX + 80, MY + 50);         // a long press during an ending: Settings
    step(g, p);
    if (g.scr != S_SETTINGS) fail("Settings during an ending");
    setBack(g, p); run(g, p, 0.2f);    // Back: the ending carries on where it was
    if (g.scr != S_ENDING) fail("Back from Settings returns to the ending");
    run(g, p, ENDING_WAIT_AT + 30); tapDot(g, p, 20, 14); run(g, p, 0.2f);   // the dropper waits as long as it takes (that tap was the first squeeze)
    if (g.scr != S_ENDING) fail("one squeeze left the ending");
    for (int i = 0; i < ENDING_PULLS - 2; i++) { for (int k = 0; k < 4; k++) step(g, p, true, MX + 80, MY + 50); step(g, p); run(g, p, 0.8f); }
    run(g, p, 10);
    if (g.scr != S_ENDING) fail("two squeezes aren't enough");
    for (int k = 0; k < 4; k++) step(g, p, true, MX + 80, MY + 50); step(g, p); run(g, p, 1.0f);   // the third
    // a finger back on the glass while the dropper rises: the name page waits for it to lift, and that press types nothing
    // (put down just before it is due and held for 1 s: any longer is a long press, which opens Settings instead)
    run(g, p, ENDING_UP_AT - 1.0f - 0.4f);
    for (int k = 0; k < 30; k++) step(g, p, true, MX + 80, MY + 50);
    if (g.scr != S_ENDING) fail("the name page opened under a held finger");
    step(g, p);
    if (g.scr != S_SETUP_NAME) fail("name page after the third squeeze");
    char nm[12]; strcpy(nm, g.nameBuf()); run(g, p, 0.3f);
    if (!nm[0] || strcmp(nm, g.nameBuf())) fail("a press from the ending carried over to the name page");
    // every kind of press on the name page works after an ending: Random name, a key, Let's goo!
    tap(g, p, 92, 144); run(g, p, 0.1f);
    if (!strcmp(nm, g.nameBuf())) fail("Random name after an ending");
    { const int kx0 = (W - (7 * 22 + 6 * 2)) / 2, i = 'Z' - 'A'; tap(g, p, kx0 + (i % 7) * 24 + 11, 38 + (i / 7) * 22 + 10); run(g, p, 0.1f); }
    if (strcmp(g.nameBuf(), "Z")) fail("a key after an ending");
    tap(g, p, 92, 182); run(g, p, 0.5f);
    if (g.scr != S_MAIN || g.form() != F_DROPPER || strcmp(g.pet.d.name, "Z")) fail("Let's goo! after an ending: the opening scene");
    tapDot(g, p, 20, 14); run(g, p, 0.3f);                                    // one tap squeezes the dropper
    if (g.form() != F_BABY || g.anim() != AN_SQUEEZE) fail("one tap starts the new blob");
    for (int k = 0; k < 45; k++) step(g, p, true, MX + 80, MY + 50);          // a long press while the drop falls: Settings
    step(g, p);
    if (g.scr != S_SETTINGS) fail("Settings during the fall");
    setBack(g, p); run(g, p, 0.2f);     // Back: the fall carries on
    if (g.scr != S_ANIM || g.anim() != AN_SQUEEZE) fail("Back from Settings returns to the fall");
  }
  { // medicine stops a sickness; away can end a life
    SimPlat p; Game g(&p); g.begin();
    tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f);
    PetData& d = g.pet.d; d.pad2 = 0xE0FF; d.age = 2 * DAY; d.nextSick = 1e9f; d.sick[3] |= SF_BUG_DONE; d.pad0[0] = 1 | 1 << 2;
    d.resent = 0;   // (full trust: two sicknesses cost two hearts of it)
    g.pet.getSick(SICK_LIGHT); g.pet.getSick(SICK_HUNGER);
    for (int h = 0; h < 30 && g.sv.hasBlob; h++) { d.hunger = d.fun = 80; d.droppings = d.floorMess = 0; if (h == 3 || h == 4) g.pet.vetVisit(); g.pet.d.pad1[1] |= g.pet.sleeping ? 1 : 0; g.simulate(3600, false); }
    // away (the game closed) is no gentler now: total neglect ends a life there too, and the ending plays
    { SimPlat p2; Game h(&p2); h.begin();
      tap(h, p2, 92, 195); tap(h, p2, 92, 100); tap(h, p2, 92, 182); tapDot(h, p2, 20, 14); run(h, p2, SQUEEZE_SECS + 0.5f);
      PetData& e = h.pet.d; e.pad2 = 0xE0FF; e.age = 2 * DAY; e.nextSick = 1e9f; e.sick[3] |= SF_BUG_DONE; e.pad0[0] = 1 | 1 << 2;
      for (int k = 0; k < 20 && h.sv.hasBlob; k++) { e.fun = 0; e.hunger = 0; h.simulate(DAY, true); }
      if (h.sv.hasBlob || h.scr != S_ENDING) fail("total neglect while away should end a life (and show the ending)"); }
    if (!g.sv.hasBlob || g.pet.sick() || d.health < 60) fail("medicine should cure (one dose each)");
    g.scr = S_MAIN; d.hunger = d.fun = 80; d.health = 100; d.resent = 0; d.sadness = 0;
    // the log: Settings -> New blob is remembered too, newest first, at most HALL_MAX
    for (int i = 0; i < 10; i++) {
      g.debugAct(7); run(g, p, 0.2f);   // Settings page 1
      setMore(g, p); setMore(g, p);   // More, More
      tap(g, p, 92, SETTINGS_Y0 + 0 * SETTINGS_STEP + 12);   // page 3: New blob
      tap(g, p, 130, 124);   // YES
      if (g.scr != S_SETUP_NAME) { fail("new blob from settings"); break; }
      tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f);
      // i + 1 hours of life, every need met: looks picked (their age would stop at 1 hour for the first picker), no starter
      // bug, and fed and played with every 10 minutes (a young blob awake is bored within the hour, and bored they grow
      // slower: 8.95 hours is logged as 8)
      d.pad0[0] = Game::packLooks(1, 1, 1); d.nextSick = 1e9f;
      // (and full trust: a new blob starts at half, and low trust slows growing too)
      for (int m = 0; m < (i + 1) * 6; m++) { d.hunger = d.fun = 80; d.health = 100; d.resent = 0; d.droppings = d.floorMess = 0; g.simulate(600, false); }
    }
    if (g.sv.hallCount != HALL_MAX || g.sv.hall[0].ending != END_RESET || g.sv.hall[0].age != 9 || g.sv.hall[7].age != 2 || g.sv.hall9.age != 1 || !g.sv.hall10.name[0] || g.sv.hall10.ending != END_RESET) fail("friends log after 10 new blobs");
    { Game& o = g; o.saveNow(); SimPlat q = p; Game h(&q); h.begin(); bool same = h.sv.hallCount == HALL_MAX; for (int i = 0; i < HALL_MAX; i++) same = same && !memcmp(&h.sv.friendAt(i), &o.sv.friendAt(i), sizeof(HallEntry)); if (!same) fail("all ten old friends are in the save"); }
    { // the save of an earlier build: 8 friends, and anything at all in what was reserved. It loads as it is, and the next ones to go make 9, then 10
      SaveData o = g.sv; o.hallCount = 8; memset(&o.hall9, 0, sizeof o.hall9); memset(&o.hall10, 0xFF, sizeof o.hall10); saveSeal(o);
      SimPlat q = p; q.store.assign((uint8_t*)&o, (uint8_t*)&o + sizeof o); Game h(&q); h.begin();
      if (h.sv.hallCount != 8 || memcmp(h.sv.hall, o.hall, sizeof o.hall) || strcmp(h.pet.d.name, o.pet.name)) fail("an earlier build's save: its friends and fella are all there");
      for (int k = 1; k <= 4; k++) {
        h.logFriend(END_RESET);
        bool ok = h.sv.hallCount == (k < 2 ? 9 : 10);
        for (int i = k; i < h.sv.hallCount; i++) ok = ok && !memcmp(&h.sv.friendAt(i), &o.hall[i - k], sizeof(HallEntry));
        if (!ok) fail("an earlier build's save: more friends go in front, the older ones keep their order");
      }
    }
    printf("  log: %d entries, newest %s (%s, %d h)\n", g.sv.hallCount, g.sv.hall[0].name, endingName(g.sv.hall[0].ending), g.sv.hall[0].age);
    // Settings → Erase everything: like a brand new device
    g.sv.yeetBest = 42; g.timeScale = 60;
    g.debugAct(7); run(g, p, 0.2f);
    setMore(g, p); setMore(g, p);
    tap(g, p, 92, SETTINGS_Y0 + 1 * SETTINGS_STEP + 12);
    if (g.scr != S_CONFIRM) fail("erase row");
    tap(g, p, 130, 124);   // YES
    if (g.scr != S_SETUP_CLOCK || g.sv.hasBlob || g.sv.hallCount || g.sv.yeetBest || g.sv.lifeBlobs || g.timeScale != 1) fail("erase everything");
    SimPlat p2; p2.store = p.store; Game g2(&p2); g2.begin();   // what a restart finds
    if (g2.scr != S_SETUP_CLOCK || g2.sv.hasBlob || g2.sv.hallCount) fail("erase survives a restart");
    tap(g, p, 92, 195); run(g, p, 0.2f); tap(g, p, 92, 100); run(g, p, 0.2f);   // clock OK, then the title
    if (g.scr != S_SETUP_NAME) fail("after erase: clock OK -> name page");
    tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f);
    if (!g.sv.hasBlob || g.form() != F_BABY) fail("a new blob after erasing");
    g.saveNow(); { SimPlat p3; p3.store = p.store; Game g3(&p3); g3.begin();   // a restart keeps that new blob
      if (!g3.sv.hasBlob || g3.scr != S_MAIN || strcmp(g3.pet.d.name, g.pet.d.name)) fail("restart after erase + new blob"); }
  }
  { // a life that ends while the screen is off: the ending waits, and plays from its start when the screen is back on
    SimPlat p; Game g(&p); g.begin();
    tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f);
    PetData& d = g.pet.d; d.pad2 = 0xE0FF; d.age = 2 * DAY; d.nextSick = 1e9f; d.sick[3] |= SF_BUG_DONE; d.pad0[0] = Game::packLooks(1, 1, 1);
    g.setScreen(S_MAIN); run(g, p, 0.2f);
    p.button = true; step(g, p);
    if (g.displayOn()) fail("the button puts the screen out");
    d.resent = 100; run(g, p, 60);                                           // trust runs out in the dark, and a minute goes by
    if (!g.pet.ended || !g.sv.hasBlob || g.scr == S_ENDING || g.sv.hallCount) fail("screen off: the ending waits (not started, not logged)");
    { SimPlat p2; p2.store = p.store; Game h(&p2); h.begin(); run(h, p2, 1.5f);   // switched off and on again meanwhile: still shown
      if (h.scr != S_ENDING) fail("restarted before the ending was seen: it still plays"); }
    p.button = true; step(g, p);
    if (!g.displayOn() || g.scr != S_ENDING || g.sv.hasBlob || g.scrT_ > 0.1f) fail("screen back on: the ending starts from its beginning");
    if (g.sv.hall[0].ending != END_RAN_AWAY) fail("screen back on: the right ending, logged once seen");
    run(g, p, 2.0f); p.button = true; step(g, p); const float at = g.scrT_; run(g, p, 30);   // put out part-way: it stands still
    p.button = true; step(g, p);
    if (g.scr != S_ENDING || g.scrT_ > at + 0.2f) fail("an ending stands still while the screen is off");
    run(g, p, ENDING_WAIT_AT);
    // one long press with a touch that drops out now and then is one squeeze at most, never three
    for (int k = 0; k < 20; k++) step(g, p, k % 5 != 4, MX + 80, MY + 50);
    run(g, p, 0.3f);
    if (g.endPulls_ != 1 || g.scr != S_ENDING) fail("a flickering touch counted as more than one squeeze");
    // the third squeeze goes up like the first two: a third of the puddle in the same half second, then the dropper rises
    while (g.endPulls_ < ENDING_PULLS - 1) { for (int k = 0; k < 4; k++) step(g, p, true, MX + 80, MY + 50); step(g, p); run(g, p, 0.8f); }
    auto puddle = [&]() { int n = 0; for (int x = 0; x < MW; x++) if (g.m_.get(x, MH - 1)) n++; return n; };
    const int before = puddle();
    for (int k = 0; k < 4; k++) step(g, p, true, MX + 80, MY + 50); step(g, p); run(g, p, 0.7f);
    if (before < 4 || puddle() != 0) { printf("    puddle %d -> %d\n", before, puddle()); fail("the third squeeze takes the last third in half a second"); }
    run(g, p, ENDING_UP_AT);
    if (g.scr != S_SETUP_NAME) fail("name page after the third squeeze (screen-off ending)");
  }
  printf("endings: %s\n", bad ? "FAILED" : "all ok");
  return bad ? 1 : 0;
}


// Every look eats with its own routine (eatfx), meal and snack, start to finish; Big Blorbus earns a snack
// from a good Orbit Catch round.   ./sim eat
static int cmdEat() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { if (!ok) { printf("  FAIL %s\n", what); fails++; } };
  SimPlat p; p.ms = 777; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); g.endNewborn(); run(g, p, 3);
  PetData& d = g.pet.d;
  bool seen[F_COUNT] = {};
  int marshyWalls[2] = {0, 0};
  auto calm = [&]() { d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.hunger = 30; d.fun = 90; d.health = 100; d.droppings = 0; d.floorMess = 0; d.chonk = 30; d.sadness = 0; d.resent = 0;   // 100+ meals in a row: keep them from bursting
                      g.scr = S_MAIN; g.pet.sleeping = false; d.pad1[1] &= ~1; d.digestTimer = 1e6f; };
  auto eat = [&](int which) {
    const Form f = g.form();
    char b[96];
    calm(); step(g, p); if (g.scr != S_MAIN) { run(g, p, 2.4f); calm(); step(g, p); }   // a new look first plays its grow-up flash
    calm(); g.debugAct(which);
    const float len = g.eatSecs();
    const int r = g.eatRoutine();
    snprintf(b, sizeof b, "%s: has its own routine", Game::lookName(f)); check(f == F_BABY ? r == 0 : r != 0, b);
    if (f == F_AD_MARSHY) marshyWalls[g.eatVar_ & 1]++;
    int frames = 0, lit = 0, empty = 0;
    while (g.scr == S_ANIM && frames < 30 * 20) {
      step(g, p); frames++;
      int n = 0; for (int i = 0; i < MW * MH; i++) if (g.dots()[i]) n++;
      if (n) lit++; else empty++;
    }
    snprintf(b, sizeof b, "%s %s: ends back on the main screen", Game::lookName(f), which ? "snack" : "meal"); check(g.scr == S_MAIN, b);
    snprintf(b, sizeof b, "%s %s: runs its full length (%.1f s, took %.1f s)", Game::lookName(f), which ? "snack" : "meal", len, frames / 30.0f);
    check(frames / 30.0f > len - 0.2f && frames / 30.0f < len + 0.4f, b);
    snprintf(b, sizeof b, "%s %s: something on screen every frame (%d blank)", Game::lookName(f), which ? "snack" : "meal", empty); check(empty == 0, b);
    seen[f] = true;
  };
  for (int c = 0; c < 3; c++) {
    d.pad0[0] = Game::packLooks(c + 1, 0, 0); d.age = BABY_END + 60; eat(0); eat(1);
    for (int t = 0; t < g.evoCount(2); t++) {
      d.pad0[0] = Game::packLooks(c + 1, t + 1, 0); d.age = CHILD_END + 60; eat(0); eat(1);
      for (int a = 0; a < g.evoCount(3); a++) {
        d.pad0[0] = Game::packLooks(c + 1, t + 1, a + 1); d.pad1[1] &= ~(7 << 2); d.age = TEEN_END + 60; eat(0); eat(1);
        const Form big = Game::bigOf(g.form(), c + 1);
        if (big != F_COUNT) { d.age = AGE_BLORBUS + 100; g.evoSetChoice(4, 1); if (g.form() == big) { eat(0); eat(1); } d.pad1[1] &= ~(7 << 2); }
      }
    }
  }
  d.pad0[0] = 0; d.age = DROP_AGE + 10; eat(0);   // Lil Blob: still the absorb
  for (int f = F_BABY; f < F_COUNT; f++) { char b[64]; snprintf(b, sizeof b, "%s was fed", Game::lookName(f)); check(seen[f], b); }
  check(marshyWalls[0] > 0 && marshyWalls[1] > 0, "Marshy: both walls get picked");
  // Big Blorbus: Orbit Catch ends on its score, good round or poor: no snack afterwards
  for (int good = 0; good < 2; good++) {
    d.pad0[0] = Game::packLooks(1, 1, 1); d.age = AGE_BLORBUS + 100; d.pad1[1] &= ~(7 << 2);
    for (int c = 0; c < 3; c++) for (int t = 0; t < 4; t++) for (int a = 0; a < 4; a++) {
      d.pad0[0] = Game::packLooks(c + 1, t + 1, a + 1);
      if (t < g.evoCount(2) && a < g.evoCount(3) && Game::bigOf(g.lilFellaForm(), c + 1) != F_COUNT) goto found;
    }
    found:
    d.age = AGE_BLORBUS + 100; g.evoSetChoice(4, 1); calm(); step(g, p); if (g.scr != S_MAIN) run(g, p, 2.4f); calm();
    check(stageOfForm(g.form()) == 4, "orbit test: a Big Blorbus");
    memset(&g.orb_, 0, sizeof g.orb_); g.scr = S_ORBIT; run(g, p, 0.2f);
    if (good) { const Game::Orbit o0 = g.orb_; int hs[3];
      for (int k = 0; k < 3; k++) { g.orb_.stars = 30; g.orb_.hits = k; hs[k] = g.orbitResultHearts(); }
      g.orb_ = o0;
      check(hs[0] == 4 && hs[1] == 3 && hs[2] == 3, "Orbit Catch: PERFECT is 26+ planets with no spiky one (one hit: GREAT at most)"); }
    g.orb_.phase = 3; g.orb_.t = 0; g.orb_.stars = good ? 20 : 6; run(g, p, 1.0f);
    check(g.orb_.t > 0.6f, "the Orbit Catch result screen's clock runs (so BACK can leave it)");
    gameBack(g, p); run(g, p, 0.1f);
    check(g.scr == S_MAIN, good ? "a good Orbit Catch round: straight back home (no snack: the game is for fun, not food)" : "a poor round: straight back home");
  }
  return fails ? (printf("eat: %d FAILED\n", fails), 1) : (printf("eat: all ok (every look, meal and snack)\n"), 0);
}

// Slosh: ./sim slosh. At home he doesn't step or hop: he rolls to one side and back to the other, his face turning
// with it and the liquid in him sloshing about. No wave marks on the liquid, anywhere. What he eats is a lump floating
// in it, which turns into the poop at the box. His scenes begin as home left him and end as home goes on with him.
// (SLOSH_DUMP=n prints every nth frame of half a minute of home.)
static int cmdSlosh() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("  %-86s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; };
  SimPlat p; p.ms = 4242; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); g.endNewborn(); run(g, p, 3);
  PetData& d = g.pet.d;
  auto calm = [&]() { d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.hunger = 60; d.fun = 90; d.health = 100; d.floorMess = 0; d.droppings = 0; d.giftOnFloor = GIFT_NONE; d.chonk = 30; d.sadness = 0; d.resent = 0;
                      g.scr = S_MAIN; g.pet.sleeping = false; g.pet.grump = 0; d.pad1[1] &= ~1; d.digestTimer = 1e6f; g.idleSec = 0; g.msgT_ = 0; g.clockShowT_ = 0; };
  d.pad0[0] = Game::packLooks(1, 4, 0); d.age = CHILD_END + 60;   // Blobbert > Slosh
  calm(); step(g, p); if (g.scr != S_MAIN) { run(g, p, 2.4f); calm(); step(g, p); }
  check(g.form() == F_TN_SLOSH, "a Slosh");
  const int w = spriteW(SPR_TN_SLOSH), h = spriteH(SPR_TN_SLOSH), top = MH - 1 - h;
  const Sprite& sp = SPRITES[SPR_TN_SLOSH];
  // his outline: the first and last rows, and each other row's run of dots at its left and at its right
  bool ring[12][16]; memset(ring, 0, sizeof ring);
  int ringDots = 0;
  for (int r = 0; r < h; r++) {
    int l = 0, rr = w - 1;
    while (l < w && sp.px[r * w + l] != 1) l++;
    while (rr >= 0 && sp.px[r * w + rr] != 1) rr--;
    if (r == 0 || r == h - 1) { for (int c = l; c <= rr; c++) ring[r][c] = sp.px[r * w + c] == 1; continue; }
    for (int c = l; c < w && sp.px[r * w + c] == 1; c++) ring[r][c] = true;
    for (int c = rr; c >= 0 && sp.px[r * w + c] == 1; c--) ring[r][c] = true;
  }
  for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) ringDots += ring[r][c];
  bool body[12][16]; memset(body, 0, sizeof body);   // his outline and what's inside it (the corners of his box aren't him)
  for (int r = 0; r < h; r++) { int l = 0, rr = w - 1; while (l < w && !ring[r][l]) l++; while (rr >= 0 && !ring[r][rr]) rr--; for (int c = l; c <= rr; c++) body[r][c] = true; }
  // him alone, as home draws him now (no blink)
  uint8_t pic[MW * MH];
  auto draw = [&]() { g.blinkT_ = 1; g.m_.clear(); g.drawScene(true); memcpy(pic, g.dots(), sizeof pic); };
  // where his face is: the middle column of his eyes and mouth (7 in his picture), drawn with the liquid level so
  // there are no waves among them
  auto face = [&]() {
    const float q = g.sloshQ_; g.sloshQ_ = 0;
    g.m_.clear(); g.drawSlosh(12, top, 0); g.sloshQ_ = q;
    int sum = 0, n = 0;
    for (int r = 2; r < 6; r++) for (int c = 2; c < w - 2; c++) if (g.dots()[(top + r) * MW + 12 + c] == SH_INK) { sum += c; n++; }
    return n ? (float)sum / n : -1.0f;
  };
  {   // sitting still he is his picture, dot for dot
    for (int flip = 0; flip < 2; flip++) {
      g.blobX_ = g.blobTx_ = 12; g.faceLeft_ = flip; g.stillSlosh(); g.setFill(0); g.stepT_ = 99; step(g, p); draw();
      uint8_t want[MW * MH]; g.m_.clear(); g.m_.sprite(12, top, SPR_TN_SLOSH); memcpy(want, g.dots(), sizeof want);
      check(!memcmp(pic, want, sizeof pic), flip ? "sitting still, told to face left: the same picture (he has no sides, he's never mirrored)" : "sitting still, nothing eaten: his sprite, dot for dot");
    }
    g.faceLeft_ = false;
  }
  {   // no wave marks: the three dashes that used to be drawn on his liquid are gone, from his sprites and from every picture of him
    bool clean = true;
    for (const int id : {SPR_TN_SLOSH, SPR_TN_SLOSH_EAT}) {
      const Sprite& q = SPRITES[id];
      for (int r = 1; r < q.h - 1; r++) for (int c = 0; c < q.w; c++) if (q.px[r * q.w + c] == 1 && !ring[r][c]) clean = false;   // (a black dot inside him that isn't his face)
    }
    check(clean && w == 15 && h == 12, "no wave marks: nothing black inside his sprites but his eyes and mouth");
    uint8_t px[slosh::PX];
    int bad = 0, n = 0;
    for (int a = 0; a < 48; a++) for (int k = -7; k <= 7; k++) for (int lump = 0; lump <= slosh::LUMP_MAX; lump++) for (int open = 0; open < 2; open++) {
      slosh::Look L; L.turn = a * 6.2831853f / 48.0f; L.q = k * 0.2f; L.lump = lump; L.open = open;
      const bool ok = slosh::picture(px, L);
      int black = 0, eyes = 0, mouth = 0, gone = 0;
      for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) { const uint8_t v = px[r * w + c]; black += v == 1; eyes += v == 2; mouth += v == 3; if (ring[r][c] && v != 1) gone++; }
      n++;
      // (rolled far over, the lower dot of his open mouth can land on the same dot as the upper: one or two)
      if (!ok || black != ringDots || eyes != 2 || mouth < 1 || mouth > 1 + open || gone) { bad++; if (bad < 4) printf("    turn %d/48 liquid %.1f lump %d: %d black dots (his outline is %d), %d eyes, %d mouth, %d of his outline gone\n", a, k * 0.2f, lump, black, ringDots, eyes, mouth, gone); }
    }
    char b[128]; snprintf(b, sizeof b, "any roll, any slosh, any lump, mouth shut or open (%d pictures): no wave marks, his outline and face whole", n); check(!bad, b);
  }
  {   // the lump: a dome floating half out of his liquid, a dot of blank round the part that's in it; a size for each meal
    uint8_t px[slosh::PX];
    auto pic1 = [&](int lump) { slosh::Look L; L.lump = lump; slosh::picture(px, L); };
    auto at = [&](int r, int c) { return px[r * w + c]; };
    pic1(slosh::lumpOf(1));
    check(at(6, 7) == 4 && at(6, 6) == 0 && at(6, 8) == 0 && at(7, 6) == 4 && at(7, 7) == 4 && at(7, 8) == 4 && at(7, 5) == 0 && at(7, 9) == 0 && at(8, 6) == 0 && at(8, 7) == 0 && at(8, 8) == 0 && at(8, 5) == 4 && at(8, 9) == 4,
          "one meal: a lump the shape of a poop (a dot over three), blank at its sides and under it");
    int size[4];
    for (int f = 0; f <= 3; f++) {   // how much of him is the lump: the grey over his liquid's top row, and blank cut out of the liquid round it
      pic1(slosh::lumpOf(f));
      size[f] = 0;
      for (int c = 1; c < w - 1; c++) size[f] += at(6, c) == 4;
    }
    check(size[0] == 0 && size[1] == 1 && size[2] == 3 && size[3] == 5 && slosh::lumpOf(9) == slosh::LUMP_MAX && slosh::lumpOf(1) == slosh::LUMP_POO, "each meal makes it a size bigger (1, 3, then 5 dots showing over the liquid); three is as much as he holds");
    {   // home shows what he has eaten; the save keeps it
      calm(); g.blobX_ = g.blobTx_ = 12; g.stillSlosh(); g.setFill(2); g.stepT_ = 99; step(g, p); draw();
      pic1(slosh::lumpOf(2));
      bool same = true;
      for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) { const uint8_t v = px[r * w + c], dot = pic[(top + r) * MW + 12 + c]; if ((v == 0 ? 0 : v == 4 ? SH_MID : SH_INK) != dot) same = false; }
      g.saveNow();
      SimPlat p2; p2.store = p.store; p2.ms = p.ms; Game g2(&p2); g2.begin();
      check(same && g2.sv.hasBlob && g2.fill() == 2, "at home he is drawn with what he has eaten in him, and a restart keeps it");
      g.setFill(0);
    }
  }
  {   // half a minute at home
    calm(); g.blobX_ = g.blobTx_ = 12; g.stillSlosh(); g.stepT_ = 0.5f;
    const int dump = getenv("SLOSH_DUMP") ? atoi(getenv("SLOSH_DUMP")) : 0;
    float minX = 99, maxX = -99, prevX = g.blobX(), maxStep = 0, maxTiltL = 0, maxTiltR = 0;
    bool hop = false, offFloor = false, still = false, sloshedAtRest = false;
    int eyeL = 0, eyeR = 0, goes = 0; bool wasRolling = false, noFace = false, faceOff = false;
    for (int f = 0; f < 30 * 30; f++) {
      calm(); step(g, p); draw();
      const float x = g.blobX();
      if (x < minX) minX = x;
      if (x > maxX) maxX = x;
      if (fabsf(x - prevX) > maxStep) maxStep = fabsf(x - prevX);
      prevX = x;
      if (x < 0 || x > MW - w) offFloor = true;
      // no hop: his top row and his bottom row are always on the same two rows, and nothing of him is above
      int topRow = -1, botRow = -1;
      for (int y = 0; y < MH; y++) for (int c = 0; c < MW; c++) if (pic[y * MW + c]) { if (topRow < 0) topRow = y; botRow = y; }
      if (topRow != top || botRow != top + h - 1) hop = true;
      const float fc = face();
      if (fc < 0) noFace = true;
      if (g.roll_ < -4 && fc < 6.3f) eyeL++;      // (rolled right over: his face is a dot or more that way)
      if (g.roll_ > 4 && fc > 7.7f) eyeR++;
      if ((g.roll_ < -4 && fc >= 6.3f) || (g.roll_ > 4 && fc <= 7.7f) || (g.roll_ == 0 && fc != 7.0f)) faceOff = true;
      const bool rolling = g.rollT_ >= 0;
      if (rolling && !wasRolling) goes++;
      wasRolling = rolling;
      if (!rolling && g.roll_ == 0) { still = true; if (fabsf(g.sloshQ_) > 0.15f) sloshedAtRest = true; }
      if (g.sloshQ_ > maxTiltR) maxTiltR = g.sloshQ_;
      if (-g.sloshQ_ > maxTiltL) maxTiltL = -g.sloshQ_;
      if (dump && f % dump == 0) {
        printf("  t %.2f  x %.2f  rolled %+.2f  liquid %+.2f\n", f / 30.0f, x, g.roll_, g.sloshQ_);
        const int x0 = (int)x;
        for (int r = 0; r < h; r++) { printf("    "); for (int c = -6; c < w + 6; c++) { const int xx = x0 + c; putchar(xx < 0 || xx >= MW ? '|' : " .o#"[pic[(top + r) * MW + xx] & 3]); } printf("\n"); }
      }
    }
    char b[160];
    check(!hop, "he never hops: his top and bottom rows stay where they are");
    snprintf(b, sizeof b, "he rolls to both sides (x from %.1f to %.1f, started at 12)", minX, maxX); check(minX <= 9 && maxX >= 15, b);
    snprintf(b, sizeof b, "smoothly: never more than a dot in a frame (most: %.2f)", maxStep); check(maxStep <= 1.0f, b);
    check(!offFloor, "and stays on the floor");
    snprintf(b, sizeof b, "his face turns with the roll: to his left for %d frames, to his right for %d, upright when he is", eyeL, eyeR); check(eyeL > 10 && eyeR > 10 && !faceOff && !noFace, b);
    snprintf(b, sizeof b, "the liquid sloshes to both sides (%.2f left, %.2f right)", maxTiltL, maxTiltR); check(maxTiltL > 0.5f && maxTiltR > 0.5f, b);
    snprintf(b, sizeof b, "he sits still between goes (%d goes in half a minute), the liquid still sloshing after he's stopped", goes); check(still && sloshedAtRest && goes >= 2 && goes <= 6, b);
  }
  {   // given a few minutes he gets about the floor (a go now and then ends somewhere else)
    calm(); g.blobX_ = g.blobTx_ = 12; g.stillSlosh(); g.stepT_ = 0.5f;
    float minX = 99, maxX = -99, minRest = 99, maxRest = -99; bool off = false;
    for (int f = 0; f < 30 * 240; f++) {
      calm(); step(g, p);
      const float x = g.blobX();
      if (x < minX) minX = x;
      if (x > maxX) maxX = x;
      if (x < 0 || x > MW - w) off = true;
      if (g.rollT_ < 0) { if (x < minRest) minRest = x; if (x > maxRest) maxRest = x; }
    }
    char b[160]; snprintf(b, sizeof b, "in four minutes he gets about the floor (x from %.1f to %.1f; sat still from %.0f to %.0f)", minX, maxX, minRest, maxRest);
    check(!off && maxRest - minRest >= 6 && minX >= 0 && maxX <= MW - w, b);
  }
  {   // the box out and a gift on the floor: he keeps to what's left of it
    calm(); d.droppings = 2; g.blobX_ = g.blobTx_ = 6; g.stillSlosh(); g.stepT_ = 0.2f;
    float minX = 99, maxX = -99;
    for (int f = 0; f < 30 * 30; f++) { calm(); d.droppings = 2; step(g, p); const float x = g.blobX(); if (x < minX) minX = x; if (x > maxX) maxX = x; }
    char b[160]; snprintf(b, sizeof b, "the box out: he rolls on his side of it (x from %.1f to %.1f, the box at %d)", minX, maxX, BOX_X);
    check(minX >= 0 && maxX + w <= BOX_X - 1 && maxX - minX >= 6, b);
    minX = 99; maxX = -99;
    for (int f = 0; f < 30 * 30; f++) { calm(); d.droppings = 2; d.giftOnFloor = GIFT_GEM; step(g, p); const float x = g.blobX(); if (f > 60) { if (x < minX) minX = x; if (x > maxX) maxX = x; } }
    snprintf(b, sizeof b, "the box and a gift: between the two (x from %.1f to %.1f)", minX, maxX);
    check(minX >= 10 && maxX + w <= BOX_X - 1, b);
    d.droppings = 0; d.giftOnFloor = GIFT_NONE;
  }
  {   // asleep mid-roll: he doesn't move, rights himself, and is his sleeping picture
    calm(); g.blobX_ = g.blobTx_ = 12; g.stillSlosh(); g.stepT_ = 0;
    int f = 0; while (f++ < 30 * 6 && fabsf(g.roll_) < 3) { calm(); step(g, p); }
    const bool rolled = fabsf(g.roll_) >= 3;
    g.pet.sleeping = true; step(g, p);
    const float x = g.blobX();
    for (int i = 0; i < 30 * 6; i++) { g.idleSec = 0; g.pet.sleeping = true; step(g, p); }
    g.m_.clear(); g.drawSlosh((int)x, top, 3); memcpy(pic, g.dots(), sizeof pic);
    uint8_t want[MW * MH]; g.m_.clear(); g.m_.sprite((int)x, top, SPR_TN_SLOSH, false, 1); memcpy(want, g.dots(), sizeof want);
    check(rolled && g.blobX() == x && g.roll_ == 0 && g.sloshQ_ == 0 && !memcmp(pic, want, sizeof pic), "falling asleep mid-roll: he stays put, upright, the liquid level (his sleeping picture)");
    g.pet.sleeping = false;
  }
  {   // sick: he doesn't roll
    calm(); g.blobX_ = g.blobTx_ = 12; g.stillSlosh(); g.stepT_ = 0; g.pet.getSick(SICK_BUG);
    float minX = 99, maxX = -99;
    for (int f = 0; f < 30 * 10; f++) { g.idleSec = 0; g.scr = S_MAIN; step(g, p); const float x = g.blobX(); if (x < minX) minX = x; if (x > maxX) maxX = x; }
    check(minX == 12 && maxX == 12 && g.rollT_ < 0, "sick: too poorly to roll");
    memset(d.sick, 0, 3);
  }
  {   // YEET: he rolls and is never scaled; a bounce squashes him by one row; the liquid sloshes on after he has stopped
    calm(); g.an_ = AN_NONE; g.stillSlosh(); g.setFill(0);
    {   // his picture however far he has rolled, wherever the liquid is: nothing of him is ever lost
      int bad = 0, n = 0;
      uint8_t px[slosh::PX];
      auto picture = [&](float turn, float q, int lump) { slosh::Look L; L.turn = turn; L.q = q; L.lump = lump; return slosh::picture(px, L); };
      for (int a = 0; a < 96; a++) for (int k = -7; k <= 7; k++) {
        const bool ok = picture(a * 6.2831853f / 96.0f, k * 0.2f, 0);
        int eyes = 0, mouth = 0, gone = 0;
        for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) { const uint8_t v = px[r * w + c]; eyes += v == 2; mouth += v == 3; if (ring[r][c] && v != 1) gone++; }
        n++;
        if (!ok || eyes != 2 || mouth != 1 || gone) { bad++; if (bad < 4) printf("    turn %d/96 liquid %.1f: %d eyes, %d mouth, %d of his outline gone\n", a, k * 0.2f, eyes, mouth, gone); }
      }
      char b[96]; snprintf(b, sizeof b, "YEET: any roll, any slosh (%d pictures): his outline whole, two eyes and a mouth", n); check(!bad, b);
      picture(3.14159265f, 0, 0);   // upside down: his eyes below his mouth, the other way round
      check(px[8 * w + 4] == 2 && px[8 * w + 10] == 2 && px[7 * w + 7] == 3 && px[3 * w + 4] != 2 && px[3 * w + 10] != 2, "YEET: rolled half over, his face is upside down (and nowhere else)");
      picture(0, 0, 0);
      check(!memcmp(px, sp.px, (size_t)w * h), "YEET: upright with the liquid level, his picture dot for dot");
    }
    {   // solid: a sky all cloud doesn't show through him
      g.m_.h = GAME_MH; g.yt_.spin = 0; g.sloshQ_ = g.sloshV_ = 0;
      uint8_t clear[MW * GAME_MH];
      g.m_.clear(); g.drawYeetSlosh(20, 14, false); memcpy(clear, g.dots(), sizeof clear);
      g.m_.rect(0, 0, MW, GAME_MH, SH_MID); g.drawYeetSlosh(20, 14, false);
      const int x0 = (int)lroundf(20 - w / 2.0f), y0 = (int)lroundf(14 - h / 2.0f);
      int through = 0, inside = 0;
      for (int r = 1; r < h - 1; r++) {
        int l = 0, rr = w - 1;
        while (!ring[r][l]) l++;
        while (!ring[r][rr]) rr--;
        for (int c = l; c <= rr; c++) { inside++; if (g.dots()[(y0 + r) * MW + x0 + c] != clear[(y0 + r) * MW + x0 + c]) through++; }
      }
      check(inside > 60 && !through, "YEET: solid (a sky all cloud doesn't show through him)");
      g.m_.h = MH;
    }
    // flights over empty ground
    int frames = 0, broken = 0, squashed = 0, tall = 0, pinned = 0, fast = 0, upright = 0, landed = 0, sloshed = 0, level = 0, wobbled = 0;
    float turned = 0;
    for (int i = 0; i < 6; i++) {
      g.pet.rng = 4242u + i * 97u;
      g.scr = S_MAIN; g.startYeet(); g.yt_.phase = 1; run(g, p, 0.1f);
      for (int k = 0; k < Game::YEET_OBS; k++) g.yt_.ob[k].on = false;
      g.yt_.nextOb = 1e9f;
      const float a = (15 + i * 11) * 3.14159f / 180.0f;
      g.yeetLaunch(-cosf(a) * Game::YEET_PULL, sinf(a) * Game::YEET_PULL); g.yt_.gyScr = -1;
      float spin0 = g.yt_.spin, qPeak = 0, qLast = 0; int flips = 0; bool stopped = false, sawLand = false;
      for (int t = 0; t < 30 * 40 && g.yt_.phase < 4; t++) {
        const float sq0 = g.yt_.squash;
        g.idleSec = 0; g.gameIdle_ = 0; step(g, p);   // (six flights untouched: a game left that long alone goes back home)
        const auto& Y = g.yt_;
        if (Y.phase >= 4) break;
        frames++;
        // where he is on the screen: as screenYeet works it out (he is never scaled, so this is all there is to it)
        const bool sq = Y.phase == 2 && Y.squash > 0;
        const int rows = sq ? h - 1 : h, x0 = (int)lroundf(Y.x - Y.camX - w / 2.0f), y0 = Y.drawBot - rows + 1;
        if (sq) squashed++;
        if (sq && sq0 <= 0) tall += rows == h - 1;
        int gone = 0;
        for (int r = 0; r < rows; r++) {
          const int pr = sq && r > h / 2 + 1 ? r + 1 : r;   // (squashed: the row under the two drawn as one is the next of his picture)
          for (int c = 0; c < w; c++) {
            if (!ring[pr][c]) continue;
            const int x = x0 + c, y = y0 + r;
            if (x < 0 || x >= MW || y < 8 || y >= GAME_MH) continue;   // (off the screen, or up under the words)
            if (g.dots()[y * MW + x] != SH_INK) gone++;
          }
        }
        if (gone) { broken++; if (broken < 4) printf("    flight %d frame %d (phase %d, squash %.2f): %d of his outline's dots missing\n", i, t, Y.phase, Y.squash, gone); }
        if (Y.phase == 2 && !Y.onGround && Y.vx > 25) { fast++; if (g.sloshQ_ < -1.0f) pinned++; }
        if (Y.phase == 2 && !Y.onGround) turned = fmaxf(turned, Y.spin - spin0);
        if (Y.phase == 2 && Y.onGround && Y.vx == 0) stopped = true;
        if (stopped) {
          if (fabsf(g.sloshQ_) > qPeak) qPeak = fabsf(g.sloshQ_);
          if (g.sloshQ_ * qLast < 0) flips++;
          if (g.sloshQ_ != 0) qLast = g.sloshQ_;
        }
        if (Y.phase == 3 && !sawLand) { sawLand = true; landed++; if (Y.spin == roundf(Y.spin / 4.0f) * 4.0f) upright++; }
      }
      if (qPeak >= 0.5f && flips >= 2) sloshed++;
      if (flips >= 1) wobbled++;
      if (g.yt_.phase == 4 && g.sloshQ_ == 0 && g.sloshV_ == 0) level++;
    }
    char b[112];
    snprintf(b, sizeof b, "YEET: 6 flights (%d frames): every dot of his outline is there in every frame", frames); check(frames > 600 && !broken, b);
    snprintf(b, sizeof b, "YEET: a bounce squashes him by one row, his outline still whole (%d frames squashed)", squashed); check(squashed >= 6 && tall >= 2, b);
    snprintf(b, sizeof b, "YEET: he rolls through the air (%.1f turns in one flight)", turned / 4.0f); check(turned >= 8, b);
    snprintf(b, sizeof b, "YEET: flying fast, the liquid is pressed to his back (%d of %d frames)", pinned, fast); check(fast > 60 && pinned * 10 >= fast * 9, b);
    check(landed == 6 && upright == 6, "YEET: stopped, he has rolled round till his face is upright");
    snprintf(b, sizeof b, "YEET: after he stops the liquid sloshes back and forth (%d of 6 flights)", sloshed); check(sloshed == 6 && wobbled == 6, b);
    check(level == 6, "YEET: the liquid is level again for home");
    g.scr = S_MAIN; g.an_ = AN_NONE; g.stillSlosh();
  }
  // ---- his scenes: each starts as the picture home was showing and ends as the one home goes on with; he rolls, and
  // is never put somewhere or lifted off the floor (but for the hop up onto the box and down)
  auto keep = [&]() { d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.hunger = 40; d.fun = 90; d.health = 100; d.chonk = 30; d.sadness = 0; d.resent = 0; d.exploreTimer = 1e9f;
                      g.pet.sleeping = false; g.pet.grump = 0; d.pad1[1] &= ~1; d.digestTimer = 1e6f; g.idleSec = 0; g.blinkT_ = 99; };
  // where he is in a frame: his top row is seven black dots with nothing black at either end, and the row under it
  // has a dot at each end, one further out. x: his left column, y: his top row
  auto find = [&](const uint8_t* dots, int& x, int& y) {
    for (int r = 0; r + 1 < MH; r++) for (int c = 1; c + 8 <= MW; c++) {
      bool run = dots[r * MW + c - 1] != SH_INK && (c + 7 >= MW || dots[r * MW + c + 7] != SH_INK);
      for (int i = 0; i < 7 && run; i++) run = dots[r * MW + c + i] == SH_INK;
      if (run && dots[(r + 1) * MW + c - 1] == SH_INK && dots[(r + 1) * MW + c + 7] == SH_INK) { x = c - 4; y = r; return true; }
    }
    return false;
  };
  // the dots of him that differ between two frames (him at (xa, ya) in one, (xb, yb) in the other). face: his eyes and
  // mouth too (else only his outline, his liquid and his lump: a scene may shut his eyes at once, which is no jump)
  auto differ = [&](const uint8_t* a, int xa, int ya, const uint8_t* b, int xb, int yb, bool face) {
    int n = 0;
    for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) {
      const int ia = (ya + r) * MW + xa + c, ib = (yb + r) * MW + xb + c;
      const uint8_t va = xa + c >= 0 && xa + c < MW && ya + r >= 0 && ya + r < MH ? a[ia] : 0, vb = xb + c >= 0 && xb + c < MW && yb + r >= 0 && yb + r < MH ? b[ib] : 0;
      if (va == vb || !body[r][c]) continue;   // (the corners of his box aren't him: the box's wall can be there)
      if (!face && !ring[r][c] && (va == SH_INK || vb == SH_INK)) continue;
      n++;
    }
    return n;
  };
  struct Seen { int frames, lost, maxDx, maxDy, minY, maxY, in, out, endX; bool home; };
  // start a scene (start()) and play it, watching him all the way through
  auto watch = [&](bool face, auto&& start) {
    Seen S = {0, 0, 0, 0, 99, -99, -1, -1, -1, false};
    uint8_t before[MW * MH], last[MW * MH];
    g.blinkT_ = 99; g.m_.clear(); g.drawScene(true); memcpy(before, g.dots(), sizeof before);   // home, as it is this moment
    int hx = 0, hy = 0, px = 0, py = 0;
    if (!find(before, hx, hy)) S.lost++;
    px = hx; py = hy;
    start();
    keep(); step(g, p);
    while (S.frames < 30 * 30) {
      const bool playing = g.scr == S_ANIM;
      int x = 0, y = 0;
      if (!find(g.dots(), x, y)) { S.lost++; x = px; y = py; }
      if (S.frames == 0) S.in = differ(before, hx, hy, g.dots(), x, y, face);
      if (abs(x - px) > S.maxDx) S.maxDx = abs(x - px);
      if (abs(y - py) > S.maxDy) S.maxDy = abs(y - py);
      if (y < S.minY) S.minY = y;
      if (y > S.maxY) S.maxY = y;
      px = x; py = y; S.frames++;
      memcpy(last, g.dots(), sizeof last);
      if (!playing) break;   // (that was the scene's last frame: it is drawn as the scene ends)
      keep(); step(g, p);
    }
    S.home = g.scr == S_MAIN;
    keep(); g.stepT_ = 99; step(g, p);   // home's first frame after it
    int x = 0, y = 0;
    if (!find(g.dots(), x, y)) S.lost++;
    S.out = differ(last, px, py, g.dots(), x, y, face);
    if (abs(x - px) > S.maxDx) S.maxDx = abs(x - px);
    if (abs(y - py) > S.maxDy) S.maxDy = abs(y - py);
    S.endX = x;
    return S;
  };
  auto sit = [&](int x, int meals) { calm(); d.droppings = 0; d.floorMess = 0; d.giftOnFloor = GIFT_NONE; g.blobX_ = g.blobTx_ = (float)x; g.stillSlosh(); g.setFill(meals); g.stepT_ = 99; keep(); step(g, p); };
  // part-way through a roll at home: rolled well over, his liquid well off to one side. homeStep: the most of his dots
  // that changed from one frame of it to the next (his liquid moving a column takes its bubbles and his lump with it:
  // that is how much he changes in a frame at home, and a scene that starts mid-roll may change him no more)
  int homeStep = 0;
  auto rolling = [&](int meals) {
    calm(); d.droppings = 0; d.floorMess = 0; g.blobX_ = g.blobTx_ = 12; g.stillSlosh(); g.setFill(meals); g.stepT_ = 0;
    uint8_t was[MW * MH]; int wx = 0, wy = 0; bool have = false;
    for (int i = 0; i < 30 * 10 && !(fabsf(g.roll_) > 3.0f && fabsf(g.sloshQ_) > 0.4f); i++) {
      calm(); keep(); step(g, p);
      int x = 0, y = 0;
      if (!find(g.dots(), x, y)) continue;
      if (have) { const int n = differ(was, wx, wy, g.dots(), x, y, true); if (n > homeStep) homeStep = n; }
      memcpy(was, g.dots(), sizeof was); wx = x; wy = y; have = true;
    }
    return fabsf(g.roll_) > 3.0f && fabsf(g.sloshQ_) > 0.4f;
  };
  {   // his meal and his snack
    int runs = 0, badIn = 0, badOut = 0, jumps = 0, offFloor = 0, lost = 0, badFill = 0, notHome = 0, far = 0;
    static const int XS[] = {0, 6, 13, 14, 19, 25};
    for (int which = 0; which < 2; which++) for (const int x0 : XS) for (int meals = 0; meals <= 3; meals++) {
      if (which && (x0 == 6 || x0 == 19)) continue;
      sit(x0, meals);
      const Seen S = watch(true, [&]() { g.debugAct(which); });
      runs++;
      if (S.in) { badIn++; if (badIn < 4) printf("    %s from x %d, %d in him: %d of his dots changed as it began\n", which ? "snack" : "meal", x0, meals, S.in); }
      if (S.out) { badOut++; if (badOut < 4) printf("    %s from x %d, %d in him: %d of his dots changed as it ended\n", which ? "snack" : "meal", x0, meals, S.out); }
      if (S.maxDx > 1) { jumps++; if (jumps < 4) printf("    %s from x %d: he moved %d dots in one frame\n", which ? "snack" : "meal", x0, S.maxDx); }
      if (S.minY != top || S.maxY != top) offFloor++;
      if (S.lost) lost++;
      if (!S.home) notHome++;
      if (g.fill() != (meals < 3 ? meals + 1 : 3)) badFill++;
      if (abs(S.endX - x0) > 14) far++;
    }
    char b[160];
    snprintf(b, sizeof b, "his meal (%d of them, from every part of the floor, with 0 to 3 meals in him): it begins as home left him", runs); check(runs == 40 && !badIn && !lost && !notHome, b);
    check(!badOut, "...and ends as home goes on with him: not a dot of him changes");
    check(!jumps && !far, "...he rolls to the food and back: never more than a dot in a frame, never put somewhere");
    check(!offFloor, "...and never leaves the floor (no hop): his top row is home's the whole way through");
    check(!badFill, "...each meal goes into his lump: a size bigger, up to three");
    // (started while he's rolling, his face turned and his liquid off to one side: it carries on from that)
    int ok = 0;
    for (int i = 0; i < 4; i++) { if (!rolling(i % 3)) continue; const Seen S = watch(true, [&]() { g.debugAct(0); }); if (S.in <= homeStep && !S.out && S.maxDx <= 1 && S.minY == top && S.maxY == top && !S.lost) ok++; else printf("    mid-roll meal %d: %d of his dots changed as it began (at home: up to %d in a frame), %d as it ended, moved %d in a frame, rows %d-%d, lost %d\n", i, S.in, homeStep, S.out, S.maxDx, S.minY, S.maxY, S.lost); }
    check(ok == 4, "a meal that comes while he's mid-roll: the same (it carries on from how far over he was and where his liquid was)");
  }
  {   // his liquid doesn't rise as he eats: its top is where it was, on the same row, at the end of a meal
    sit(11, 0);
    int rowsBefore = 0, rowsAfter = 0;
    g.m_.clear(); g.drawScene(true);
    for (int r = 0; r < h; r++) { int n = 0; for (int c = 0; c < w; c++) n += g.dots()[(top + r) * MW + 11 + c] == SH_MID; if (n >= 6) rowsBefore++; }
    const Seen S = watch(true, [&]() { g.debugAct(0); });
    g.m_.clear(); g.drawScene(true);
    for (int r = 0; r < h; r++) { int n = 0; for (int c = 0; c < w; c++) n += g.dots()[(top + r) * MW + S.endX + c] == SH_MID; if (n >= 6) rowsAfter++; }
    char b[120]; snprintf(b, sizeof b, "his liquid doesn't rise with a meal: %d rows of it before, %d after (the food is the lump, not more liquid)", rowsBefore, rowsAfter); check(rowsBefore == 4 && rowsAfter == 4, b);
  }
  {   // his trip to the box
    int runs = 0, badIn = 0, badOut = 0, jumps = 0, lost = 0, notHome = 0, kept = 0, wrongEnd = 0, hops = 0, wrongBox = 0;
    static const int XS[] = {0, 6, 13, 20, 25};
    for (const int x0 : XS) for (int meals = 0; meals <= 3; meals++) for (int n = 1; n <= 3; n++) {
      sit(x0, meals);
      const Seen S = watch(true, [&]() { d.droppings = (uint8_t)n; g.pottyPending_ = 1; g.pottyN_ = n; g.pottyAge_ = 0; });
      runs++;
      if (S.in) { badIn++; if (badIn < 4) printf("    the box from x %d, %d in him, %d poops: %d of his dots changed as it began\n", x0, meals, n, S.in); }
      if (S.out) { badOut++; if (badOut < 4) printf("    the box from x %d, %d in him, %d poops: %d of his dots changed as it ended\n", x0, meals, n, S.out); }
      if (S.maxDx > 1 || S.maxDy > 2) { jumps++; if (jumps < 4) printf("    the box from x %d: he moved %d across, %d up or down in one frame\n", x0, S.maxDx, S.maxDy); }
      if (S.maxY != top || S.minY < top - 8) hops++;   // (the floor is as low as he goes; up on the rim, and the arc onto it, is the highest)
      if (S.lost) lost++;
      if (!S.home) notHome++;
      if (g.fill() != 0) kept++;
      if (S.endX != (x0 < 13 ? x0 : 13)) wrongEnd++;
      if (d.droppings != n) wrongBox++;
    }
    char b[160];
    snprintf(b, sizeof b, "his trip to the box (%d of them: from every part of the floor, 0 to 3 meals in him, 1 to 3 poops): it begins as home left him", runs); check(runs == 60 && !badIn && !lost && !notHome, b);
    check(!badOut && !wrongEnd, "...and ends as home goes on with him, where he was (or beside the box, if that's where the box now is)");
    check(!jumps && !hops, "...he rolls over and back, and goes up onto the rim and down in an arc: never put somewhere");
    check(!kept && !wrongBox, "...and his lump has gone into the box");
    int ok = 0;
    for (int i = 0; i < 4; i++) { if (!rolling(i % 4)) continue; const Seen S = watch(true, [&]() { d.droppings = 1; g.pottyPending_ = 1; g.pottyN_ = 1; g.pottyAge_ = 0; }); if (S.in <= homeStep && !S.out && S.maxDx <= 1 && S.maxDy <= 2 && !S.lost) ok++; else printf("    mid-roll trip %d: %d of his dots changed as it began (at home: up to %d in a frame), %d as it ended, moved %d across and %d up or down in a frame, lost %d\n", i, S.in, homeStep, S.out, S.maxDx, S.maxDy, S.lost); }
    check(ok == 4, "a trip that starts while he's mid-roll: the same");
  }
  {   // the lump is what turns into the poop: it draws in, darkens where it floats, and that sinks down through him and out
    bool ok = true;
    for (int meals = 0; meals <= 3 && ok; meals++) {
      sit(6, meals);
      d.droppings = 1; g.pottyPending_ = 1; g.pottyN_ = 1; g.pottyAge_ = 0;
      keep(); step(g, p);
      int sizeAtStart = -1, darkAt = -1, lowest = -1; bool greyBeforeDark = false, out = false;
      for (int f = 0; f < 30 * 20 && g.scr == S_ANIM; f++) {
        int x = 0, y = 0;
        if (find(g.dots(), x, y)) {
          auto dot = [&](int r, int c) { return g.dots()[(y + r) * MW + x + c]; };
          if (sizeAtStart < 0) { sizeAtStart = 0; for (int c = 1; c < w - 1; c++) sizeAtStart += dot(6, c) == SH_MID; }
          // black in him under his face: the poop (rows 6 to 10; his face is rows 2 to 5 at most while he sits upright on the rim)
          int lowRow = -1, black = 0;
          for (int r = 6; r < h - 1; r++) for (int c = 1; c < w - 1; c++) if (body[r][c] && !ring[r][c] && dot(r, c) == SH_INK) { black++; lowRow = r; }
          if (black && darkAt < 0) { darkAt = f; greyBeforeDark = lowRow == 7; }   // (it darkens where the lump floats: its lower half is row 7)
          if (lowRow > lowest) lowest = lowRow;
          if (darkAt >= 0 && !black && lowest >= 10) out = true;
        }
        keep(); step(g, p);
      }
      const int want = meals == 0 ? 0 : meals == 1 ? 1 : meals == 2 ? 3 : 5;
      if (sizeAtStart != want || darkAt < 20 || !greyBeforeDark || lowest < 10 || !out || g.fill() != 0) { ok = false; printf("    %d meals: lump %d dots at the start (want %d), dark from frame %d (row 7: %d), sank to row %d, out %d, %d meals left in him\n", meals, sizeAtStart, want, darkAt, (int)greyBeforeDark, lowest, (int)out, g.fill()); }
    }
    check(ok, "at the box the lump turns into the poop: it darkens where it floats, sinks through him and out, and none is left (nothing eaten: one gathers first)");
  }
  {   // the scenes that draw him where he sits (a pet, a no, a gift, the lock, a protest on the floor): started mid-roll, they carry on from it
    struct Sc { const char* nm; int kind; };
    static const Sc SC[] = {{"a pet", 0}, {"a no", 1}, {"a gift", 2}, {"the lock", 3}, {"the floor", 4}};
    int ok = 0;
    for (const Sc& sc : SC) {
      const bool r = rolling(2);
      const float xWas = g.blobX();
      const Seen S = watch(false, [&]() {
        switch (sc.kind) {
          case 0: g.startAnim(AN_PET, PET_SECS); break;
          case 1: g.startAnim(AN_REFUSE, 1.6f); break;
          case 2: g.startAnim(AN_GIFT, GIFT_SECS, GIFT_GEM); break;
          case 3: g.startAnim(AN_LOCK, 1.6f, 1); break;
          default: d.floorMess = 1; g.pottyPending_ = 2; g.pottyAge_ = 0; break;
        }
      });
      // (his liquid is still settling as the scene begins and ends: a few of its dots may move in a frame, as they do at home)
      const bool good = r && S.in <= homeStep && S.out <= homeStep && S.maxDx <= 1 && S.minY == top && S.maxY == top && !S.lost && S.home && fabsf(g.blobX() - xWas) <= 1.0f;
      if (good) ok++; else printf("    %s: rolling %d, %d dots changed going in, %d coming out, moved %d in a frame, rows %d to %d, lost %d, from x %.1f to %.1f\n", sc.nm, (int)r, S.in, S.out, S.maxDx, S.minY, S.maxY, S.lost, xWas, g.blobX());
      d.floorMess = 0; d.pad0[1] = 0;   // (unlocked again)
    }
    check(ok == 5, "a pet, a no, a gift, the lock, a protest on the floor: he stays where he sits, on the floor, and settles as he does at home");
    // his medicine: where he sits if the needle has room to be seen coming, else he slides over as it comes
    int okM = 0;
    for (const int x0 : {3, 12, 22}) {
      sit(x0, 1); g.pet.getSick(SICK_BUG); keep(); d.health = 60; g.stepT_ = 99; step(g, p);
      const Seen S = watch(false, [&]() { g.debugAct(3); });
      const int want = x0 <= MW - w - spriteW(SPR_SYRINGE) ? x0 : MW - w - spriteW(SPR_SYRINGE);
      if (S.maxDx <= 2 && S.minY == top && S.maxY == top && !S.lost && S.home && S.endX == want) okM++; else printf("    medicine from x %d: moved %d in a frame, rows %d to %d, lost %d, ended at %d (want %d)\n", x0, S.maxDx, S.minY, S.maxY, S.lost, S.endX, want);
      memset(d.sick, 0, 3);
    }
    check(okM == 3, "his medicine: taken where he sits (too far right for the needle to be seen coming, he slides over as it comes: no jump)");
  }
  {   // a protest on the floor leaves his lump there too; a trip that is never shown takes it without his being seen
    sit(8, 3);
    const Seen S = watch(false, [&]() { d.floorMess = 1; g.pottyPending_ = 2; g.pottyAge_ = 0; });
    const bool gone = g.fill() == 0 && S.home;
    sit(8, 2); g.scr = S_METER; g.pottyPending_ = 1; g.pottyN_ = 1; g.pottyAge_ = 600.5f; step(g, p);
    const bool unseen = g.pottyPending_ == 0 && g.fill() == 0;
    if (!gone || !unseen) printf("    after the protest %d meals in him (home %d); after the unseen trip %d (still waiting %d)\n", g.fill(), (int)S.home, g.fill(), g.pottyPending_);
    g.scr = S_MAIN;
    check(gone && unseen, "his lump goes with a protest on the floor, and with a trip nobody saw");
    g.setFill(0);
  }
  {   // YEET and the games draw him with his lump in him too
    sit(12, 2);
    g.m_.h = GAME_MH; g.yt_.spin = 0; g.sloshQ_ = g.sloshV_ = 0;
    uint8_t with[MW * GAME_MH];
    g.m_.clear(); g.drawYeetSlosh(20, 14, false); memcpy(with, g.dots(), sizeof with);
    g.setFill(0); g.m_.clear(); g.drawYeetSlosh(20, 14, false);
    const bool yeet = memcmp(with, g.dots(), sizeof with) != 0;
    g.setFill(2); g.m_.clear(); g.drawGameBlob(10, 10, false, 0, false); memcpy(with, g.dots(), sizeof with);
    g.setFill(0); g.m_.clear(); g.drawGameBlob(10, 10, false, 0, false);
    const bool games = memcmp(with, g.dots(), sizeof with) != 0;
    g.roll_ = 4; g.sloshQ_ = 1; g.m_.clear(); g.drawGameBlob(10, 10, false, 0, false);
    uint8_t want[MW * GAME_MH]; memcpy(with, g.dots(), sizeof with); g.m_.clear(); g.m_.sprite(10, 10, SPR_TN_SLOSH); memcpy(want, g.dots(), sizeof want);
    check(yeet && games && !memcmp(with, want, sizeof want), "YEET and the games: his lump is in him there too, and in a game he's upright whatever he was doing at home");
    g.m_.h = MH; g.stillSlosh();
  }
  {   // any other look: no rolling state left over
    d.pad0[0] = Game::packLooks(1, 2, 0); calm(); step(g, p); if (g.scr != S_MAIN) { run(g, p, 2.4f); calm(); step(g, p); }
    g.roll_ = 2; g.sloshQ_ = 1; g.setFill(2); step(g, p);
    check(g.form() != F_TN_SLOSH && g.roll_ == 0 && g.sloshQ_ == 0 && g.fill() == 0, "another look: nothing of the roll, or of the lump, is kept");
  }
  return fails ? (printf("slosh: %d FAILED\n", fails), 1) : (printf("slosh: all ok\n"), 0);
}

// Slosh's scenes, frame by frame, as text: ./sim sloshframes <scene> [x] [meals in his lump] [n] [every]
//   scene: home | meal | snack | box (n poops) | floor | pet | no | gift | meds | lock | levelup | yeet
//   x: where he sits when it starts (his left column; "roll": wherever he is, part-way through a roll)
//   every: print every nth frame (default 1). Each frame is a line "@ <scene> <frame> t=<s> x=<x> screen=<n>" and the rows of the
//   LCD (' ' unlit, 'o' grey, '#' black; 28 rows, 43 in a game). art/slosh-preview.js turns these into art/slosh-preview.html.
static int cmdSloshFrames(int argc, char** argv) {
  const char* scene = argc >= 3 ? argv[2] : "home";
  const bool midRoll = argc >= 4 && !strcmp(argv[3], "roll");
  const int x0 = argc >= 4 && !midRoll ? atoi(argv[3]) : 12, meals = argc >= 5 ? atoi(argv[4]) : 0, n = argc >= 6 ? atoi(argv[5]) : 1, every = argc >= 7 && atoi(argv[6]) > 0 ? atoi(argv[6]) : 1;
  SimPlat p; p.ms = 4242; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); g.endNewborn(); run(g, p, 3);
  PetData& d = g.pet.d;
  auto calm = [&]() { d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.hunger = 40; d.fun = 90; d.health = 100; d.chonk = 30; d.sadness = 0; d.resent = 0; d.exploreTimer = 1e9f;
                      g.pet.sleeping = false; g.pet.grump = 0; d.pad1[1] &= ~1; d.digestTimer = 1e6f; g.idleSec = 0; g.msgT_ = 0; g.clockShowT_ = 0; g.gameIdle_ = 0; };
  d.pad0[0] = Game::packLooks(1, 4, 0); d.age = CHILD_END + 60;   // Blobbert > Slosh
  calm(); g.scr = S_MAIN; step(g, p); if (g.scr != S_MAIN) { run(g, p, 2.4f); calm(); g.scr = S_MAIN; step(g, p); }
  if (g.form() != F_TN_SLOSH) { printf("not a Slosh\n"); return 1; }
  d.droppings = 0; d.floorMess = 0; d.giftOnFloor = GIFT_NONE;
  g.longMsg_ = nullptr; g.msgT_ = 0;   // (nothing scrolling across the top: the stage's name, from his growing up just now)
  g.blobX_ = g.blobTx_ = (float)x0; g.stillSlosh(); g.setFill(meals); g.stepT_ = 99; g.blinkT_ = 99;
  if (midRoll) { g.blobX_ = g.blobTx_ = 12; g.stepT_ = 0; for (int i = 0; i < 30 * 8 && fabsf(g.roll_) < 3.5f; i++) { calm(); step(g, p); } }
  int frame = 0;
  auto print = [&]() {
    if (frame++ % every) return;
    printf("@ %s %d t=%.3f x=%.2f screen=%d\n", scene, frame - 1, g.anT_, g.blobX(), (int)g.scr);
    const int rows = g.m_.h;
    for (int y = 0; y < rows; y++) { char b[MW + 1]; for (int x = 0; x < MW; x++) b[x] = " .o#"[g.dots()[y * MW + x] & 3]; b[MW] = 0; printf("%s\n", b); }
  };
  auto lead = [&](int frames) { for (int i = 0; i < frames; i++) { calm(); g.blinkT_ = 99; step(g, p); print(); } };   // home, before and after
  const bool still = !midRoll;
  auto hold = [&]() { if (still) g.stepT_ = 99; };
  auto play = [&]() { calm(); step(g, p); print(); while (g.scr == S_ANIM && frame < 30 * 40) { calm(); g.blinkT_ = 99; step(g, p); print(); } hold(); lead(20); };
  hold(); lead(midRoll ? 1 : 10);
  if (!strcmp(scene, "home")) { g.stepT_ = 0.3f; lead(30 * (n > 1 ? n : 12)); }
  else if (!strcmp(scene, "meal") || !strcmp(scene, "snack")) { g.debugAct(scene[0] == 's' ? 1 : 0); play(); }
  else if (!strcmp(scene, "box")) { d.droppings = (uint8_t)n; g.pottyPending_ = 1; g.pottyN_ = n; g.pottyAge_ = 0; play(); }
  else if (!strcmp(scene, "floor")) { d.floorMess = 1; g.pottyPending_ = 2; g.pottyAge_ = 0; play(); }
  else if (!strcmp(scene, "pet")) { g.startAnim(AN_PET, PET_SECS); play(); }
  else if (!strcmp(scene, "no")) { g.startAnim(AN_REFUSE, 1.6f); play(); }
  else if (!strcmp(scene, "gift")) { d.giftOnFloor = GIFT_NONE; g.startAnim(AN_GIFT, GIFT_SECS, GIFT_GEM); play(); }
  else if (!strcmp(scene, "meds")) { g.pet.getSick(SICK_BUG); step(g, p); print(); g.debugAct(3); while (g.scr == S_ANIM && frame < 30 * 40) { g.idleSec = 0; g.blinkT_ = 99; step(g, p); print(); } lead(20); }
  else if (!strcmp(scene, "lock")) { g.startAnim(AN_LOCK, 1.6f, 1); play(); }
  else if (!strcmp(scene, "levelup")) { g.startAnim(AN_LEVELUP, LEVELUP_SECS); while (g.scr == S_ANIM && g.anim() == AN_LEVELUP && frame < 30 * 40) { calm(); step(g, p); print(); } }
  else if (!strcmp(scene, "yeet")) {
    g.startYeet(); g.yt_.phase = 1; run(g, p, 0.1f);
    for (int k = 0; k < Game::YEET_OBS; k++) g.yt_.ob[k].on = false;
    g.yt_.nextOb = 1e9f;
    g.yeetLaunch(-0.8f * Game::YEET_PULL, 0.6f * Game::YEET_PULL);
    for (int i = 0; i < 30 * 40 && g.yt_.phase < 4; i++) { calm(); step(g, p); print(); }
  }
  else { printf("unknown scene %s\n", scene); return 1; }
  return 0;
}

// No hard cut back home: ./sim seams. Every look eats (meal and snack), goes to the box (1-3 droppings), protests on
// the floor and takes its medicine (a cure, and a dose with more to go); the scene's last frame and the home screen's
// first must show the fella in the same place, facing the same way. (Only the fella is compared: the scene's props go.
// A dot's step or hop is allowed: the scenes stand them a row lower than home does.)
static int cmdSeams() {
  int fails = 0, runs = 0;
  SimPlat p; p.ms = 777; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); g.endNewborn(); run(g, p, 3);
  PetData& d = g.pet.d;
  auto calm = [&]() { d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.hunger = 30; d.fun = 90; d.health = 100; d.floorMess = 0; d.chonk = 30; d.sadness = 0; d.resent = 0;
                      g.scr = S_MAIN; g.pet.sleeping = false; g.pet.grump = 0; d.pad1[1] &= ~1; d.digestTimer = 1e6f; g.idleSec = 0; };
  // the dots of the fella alone: home drawn with and without them (drawScene), and the scene's last frame less what
  // home draws besides them (the box and its droppings, the floor mess) where those are the same
  auto check = [&](const char* what) {
    int frames = 0;
    while (g.scr == S_ANIM && frames < 30 * 30) { g.idleSec = 0; step(g, p); frames++; }
    uint8_t last[MW * MH]; memcpy(last, g.dots(), sizeof last);
    runs++;
    if (g.scr != S_MAIN) { printf("  FAIL %s %s: not back home (scr %d)\n", Game::lookName(g.form()), what, (int)g.scr); fails++; return; }
    // home's first frame (it may take a step, and keeps them off the box: a clamp there would be a jump), redrawn
    // without the blink; and the room without the fella: what's left is the box, the droppings, the mess
    g.pet.grump = 0; g.idleSec = 0; step(g, p);
    g.blinkT_ = 1;
    g.m_.clear(); g.drawScene(true);
    uint8_t home[MW * MH]; memcpy(home, g.dots(), sizeof home);
    g.m_.clear(); g.drawScene(false);
    { const int idle = g.lookSprite(g.form()); g.drawSickIcon((int)g.blobX(), MH - 1 - spriteH(idle), spriteW(idle)); }   // (the sick sign over them isn't them)
    uint8_t room[MW * MH]; memcpy(room, g.dots(), sizeof room);
    // (the outline only: the sick speckle is laid on a checkerboard of where they stand, so a shiver flips all of it)
    int lit = 0; for (int i = 0; i < MW * MH; i++) if (home[i] == SH_INK && !room[i]) lit++;
    // the fella's dots at home that the last frame doesn't have (the scene's leftovers don't count against it): the
    // best of a dot's nudge either way (a step, a hop)
    int missing = MW * MH;
    const int jig = g.sickShade() ? 2 : 1;   // (still sick: they shiver a dot either way now and then, in the scene and at home)
    for (int sy = -1; sy <= 1; sy++) for (int sx = -jig; sx <= jig; sx++) {
      int m = 0;
      for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        const int i = y * MW + x, lx = x + sx, ly = y + sy;
        if (home[i] == SH_INK && !room[i] && !(lx >= 0 && lx < MW && ly >= 0 && ly < MH && last[ly * MW + lx])) m++;
      }
      if (m < missing) missing = m;
    }
    const bool bad = missing > lit / 6 + 3;
    if (bad || getenv("SEAMS_ALL")) printf("  %s %s %s: %d of the fella's %d dots not where the scene left them\n", bad ? "FAIL" : "ok  ", Game::lookName(g.form()), what, missing, lit);
    if (bad) fails++;
    if (getenv("SEAMS_DUMP") && strstr(Game::lookName(g.form()), getenv("SEAMS_DUMP"))) {
      printf("  last | home | room   (x %.1f left %d)\n", g.blobX(), (int)g.faceLeft_);
      for (int y = 0; y < MH; y++) { for (int x = 0; x < MW; x++) putchar(" .o#"[last[y * MW + x] & 3]); printf(" | "); for (int x = 0; x < MW; x++) putchar(" .o#"[home[y * MW + x] & 3]); printf(" | "); for (int x = 0; x < MW; x++) putchar(" .o#"[room[y * MW + x] & 3]); printf("\n"); }
    }
  };
  auto all = [&]() {
    const Form f = g.form();
    calm(); step(g, p); if (g.scr != S_MAIN) { run(g, p, 2.4f); calm(); step(g, p); }   // a new look first plays its grow-up flash
    if (f == F_BABY || f == F_DROPPER) return;
    for (int which = 0; which < 2; which++) {
      for (int k = 0; k < 2; k++) {   // from the left and from the right of the room
        calm(); d.droppings = 0; g.blobX_ = g.blobTx_ = k ? 22.0f : 2.0f; step(g, p);
        g.debugAct(which); check(which ? (k ? "snack (from the right)" : "snack (from the left)") : (k ? "meal (from the right)" : "meal (from the left)"));
      }
    }
    for (int n = 1; n <= 3; n++) for (int k = 0; k < 2; k++) {
      calm(); d.droppings = n; g.blobX_ = g.blobTx_ = k ? 14.0f : 2.0f; step(g, p);
      g.pottyPending_ = 1; g.pottyN_ = n; g.pottyAge_ = 0; step(g, p);
      char b[40]; snprintf(b, sizeof b, "the box (%d, from x %d)", n, k ? 14 : 2); check(b);
      d.droppings = 0;
    }
    calm(); d.droppings = 0; d.floorMess = 1; g.blobX_ = g.blobTx_ = 10; step(g, p); g.pottyPending_ = 2; g.pottyAge_ = 0; step(g, p); check("the floor"); d.floorMess = 0;
    calm(); g.pet.getSick(SICK_BUG); g.pet.getSick(SICK_LIGHT); step(g, p); g.debugAct(3); check("medicine (one more to go)");
    calm(); g.debugAct(3); check("medicine (cured)");
    calm(); g.pet.d.sick[0] = g.pet.d.sick[1] = g.pet.d.sick[2] = 0;
  };
  for (int c = 0; c < 3; c++) {
    d.pad0[0] = Game::packLooks(c + 1, 0, 0); d.age = BABY_END + 60; all();
    for (int t = 0; t < g.evoCount(2); t++) {
      d.pad0[0] = Game::packLooks(c + 1, t + 1, 0); d.age = CHILD_END + 60; all();
      for (int a = 0; a < g.evoCount(3); a++) {
        d.pad0[0] = Game::packLooks(c + 1, t + 1, a + 1); d.pad1[1] &= ~(7 << 2); d.age = TEEN_END + 60; all();
        const Form big = Game::bigOf(g.form(), c + 1);
        if (big != F_COUNT) { d.age = AGE_BLORBUS + 100; g.evoSetChoice(4, 1); if (g.form() == big) all(); d.pad1[1] &= ~(7 << 2); }
      }
    }
  }
  return fails ? (printf("seams: %d of %d FAILED\n", fails, runs), 1) : (printf("seams: all ok (%d scenes end where home picks up)\n", runs), 0);
}

// How much work a frame is: ./sim bench  (frames per second of pure game + drawing, per screen)
static int cmdBench() {
  SimPlat p; p.ms = 777; Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); g.endNewborn(); run(g, p, 3);
  PetData& d = g.pet.d;
  d.pad2 = 0xE0FF; d.nextSick = 1e9f; d.pad0[0] = Game::packLooks(1, 1, 1); d.age = TEEN_END + 60; run(g, p, 3);
  auto timeIt = [&](const char* name, int frames, bool keep(Game&)) {
    const clock_t c0 = clock(); int n = 0;
    for (int i = 0; i < frames; i++) { d.hunger = d.fun = 90; d.health = 100; d.chonk = 30; if (!keep(g)) break; step(g, p); n++; }
    const double us = (double)(clock() - c0) / CLOCKS_PER_SEC * 1e6 / (n ? n : 1);
    printf("  %-22s %7.1f us per frame (%d frames)\n", name, us, n);
  };
  g.scr = S_MAIN; timeIt("home screen", 60000, [](Game& gg) { gg.scr = S_MAIN; gg.idleSec = 0; return true; });
  g.debugAct(0); timeIt("eating routine", 200, [](Game& gg) { return gg.scr == S_ANIM; });
  g.scr = S_MAIN; g.debugAct(2); timeIt("clean game", 600, [](Game& gg) { return gg.scr == S_SCRUB; });
  g.scr = S_MAIN; g.debugAct(5); skipCard(g, p); timeIt("dodge", 300, [](Game& gg) { return gg.scr == S_DODGE; });
  return 0;
}

// The Journal: every look raised is marked, by stage; Lil Blob from the start; old saves are filled in.   ./sim journal
namespace lf { struct JournalTest { static int all(); }; }
int lf::JournalTest::all() {
  int fails = 0;
  auto check = [&](bool ok, const char* what) { printf("  %-62s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; };
  SimPlat p; p.ms = 4242; Game g(&p); g.begin();
  int tot = 0;
  check(g.journalCount(-1, &tot) == 1 && tot == 26 && g.seenLook(F_BABY), "a brand new device: Lil Blob only, 26 looks in all");
  check(g.journalCount(0, &tot) == 1 && tot == 1 && g.journalCount(1, &tot) == 0 && tot == 3, "by stage: Lil Blob 1/1, Lil Blub 0/3");
  { int all = 0, sum = 0; g.journalCount(-1, &all); for (int s = 0; s < 5; s++) { int t = 0; g.journalCount(s, &t); sum += t; } check(sum == all, "the stages add up to the whole"); }
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); g.simulate(70, false); g.endNewborn(); run(g, p, 3);
  PetData& d = g.pet.d;
  d.pad2 = 0xE0FF; d.nextSick = 1e9f;
  // grow up one path: each look is marked when they become it
  d.pad0[0] = Game::packLooks(2, 0, 0); d.age = BABY_END + 60; run(g, p, 2.6f); g.scr = S_MAIN;
  check(g.seenLook(F_S0B) && !g.seenLook(F_S0) && !g.seenLook(F_S0C), "becoming Mochi marks Mochi (and only Mochi)");
  d.pad0[0] = Game::packLooks(2, 3, 0); d.age = CHILD_END + 60; run(g, p, 2.6f); g.scr = S_MAIN;
  check(g.seenLook(F_TN_TOASTY), "then Toasty");
  d.pad0[0] = Game::packLooks(2, 3, 1); d.age = TEEN_END + 60; run(g, p, 2.6f); g.scr = S_MAIN;
  check(g.seenLook(F_AD_LOAF) && g.journalCount(-1, nullptr) == 4, "then Loaf: 4 of 26");
  d.age = AGE_BLORBUS + 100; g.evoSetChoice(4, 1); run(g, p, 2.6f); g.scr = S_MAIN;
  check(g.seenLook(F_BB_ALIEN) && g.journalCount(4, nullptr) == 1, "and Big Blorbus: the Alien Cat");
  // it outlives the fella: a new blob keeps it
  const uint32_t j = g.sv.journal;
  g.logFriend(END_RESET); g.sv.hasBlob = 0; g.newPet(); run(g, p, 0.5f);
  check(g.sv.journal == j, "a new blob keeps the Journal");
  // the page: opens, a tap names a look, Back
  g.scr = S_SETTINGS; g.setPage_ = 1; run(g, p, 0.2f);
  tap(g, p, 92, SETTINGS_Y0 + 1 * SETTINGS_STEP + 12); run(g, p, 0.1f);
  check(g.scr == S_JOURNAL, "Settings page 2: Journal opens it");
  tap(g, p, 92, 18 + 10 + 9); run(g, p, 0.1f);   // the Lil Blob cell
  check(g.journalSel_ == F_BABY, "tapping a look picks it (its name shows)");
  tap(g, p, 92, 209); run(g, p, 0.1f);
  check(g.scr == S_SETTINGS, "Back");
  // saved and loaded
  g.autosave(true);
  { SimPlat p2 = p; Game h(&p2); h.begin(); check(h.sv.journal == j, "it's in the save"); }
  // an old save without a Journal: filled in from the fella's path and the old friends
  g.sv.journal = 0; d.pad0[0] = Game::packLooks(1, 2, 1); d.age = TEEN_END + 60; d.pad1[1] &= ~(7 << 2);
  g.sv.hall[0].look = F_AD_NIMBUS + 1; if (g.sv.hallCount < 1) g.sv.hallCount = 1;
  g.autosave(true);
  { SimPlat p2 = p; Game h(&p2); h.begin();
    check(h.seenLook(F_S0) && h.seenLook(F_TN_BUN) && h.seenLook(F_AD_PUDDLE) && h.seenLook(F_AD_NIMBUS) && h.seenLook(F_BABY), "an old save: the current path and the old friends are filled in");
    check(!h.seenLook(F_S0C) && !h.seenLook(F_BB_BLOBBERT), "an old save: nothing else"); }
  // Erase everything wipes it (back to Lil Blob only)
  g.eraseAll();
  check(g.journalCount(-1, nullptr) == 1, "Erase everything: back to Lil Blob only");
  return fails ? (printf("journal: %d FAILED\n", fails), 1) : (printf("journal: all ok\n"), 0);
}


// ---------------------------------------------------------------------------------------------
// sickness, the 30 s game timeout, the scrub, YEET
// ---------------------------------------------------------------------------------------------
namespace lf {
static constexpr int FLOOR_ROW = MH - 1;
struct NewTests {
  int fails = 0;
  void check(bool ok, const char* what) { printf("  %-62s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) fails++; }
  void upsetAndBattery() {
    SimPlat p; Game g(&p); g.begin(); grown(g, p, TEEN_END + 60, 37);
    PetData& d = g.pet.d; g.scr = S_MAIN;
    d.resent = 75; check(g.callReason() != CR_UPSET, "1 heart of trust: not upset");
    d.resent = 75.5f; check(g.callReason() == CR_UPSET, "under 1 heart: upset");
    d.resent = 0;
    auto scrolling = [&]() { return g.longMsg_ == kLowBatt; };
    auto quiet = [&]() { g.longMsg_ = nullptr; g.msgT_ = 0; g.clockShowT_ = 0; };
    quiet(); p.batt = 14; run(g, p, 1); check(!scrolling(), "14%: nothing (the first warning is at 9%)");
    p.batt = 10; run(g, p, 1); check(!scrolling(), "10%: nothing yet");
    for (int pct : {9, 4, 1}) {
      p.batt = pct; run(g, p, 0.5f); check(scrolling(), "a step down: LOW BATTERY scrolls");
      run(g, p, 8); check(!scrolling(), "...once across");
      run(g, p, 8); check(!scrolling(), "...and not again");
    }
    p.charging = true; run(g, p, 0.5f); p.charging = false; run(g, p, 0.5f); check(scrolling(), "after charging it warns afresh");
    g.say("HI", 1.0f); run(g, p, 2); check(scrolling(), "talked over: it scrolls again");
  }
  void plugIn() {
    SimPlat p; Game g(&p); g.begin(); grown(g, p, TEEN_END + 60, 37);
    g.scr = S_MAIN;
    auto timedOut = [&]() { g.screenOn_ = false; g.idleSec = 100; g.offByButton_ = false; run(g, p, 1); };
    timedOut(); p.usb = true; step(g, p, true, 92, 100); check(!g.screenOn_, "a touch as the charger goes in: stays dark");
    run(g, p, 1); step(g, p, true, 92, 100); step(g, p); check(!g.screenOn_, "...and for a few seconds after");
    run(g, p, 5); step(g, p, true, 92, 100); step(g, p); check(g.screenOn_, "a tap later wakes it, still plugged in");
    timedOut(); step(g, p, true, 92, 100); step(g, p); check(g.screenOn_, "...and again, with no new plugging");
    p.usb = false; timedOut(); step(g, p, true, 92, 100); p.usb = true; step(g, p); check(!g.screenOn_, "touch seen before the power: goes dark again");
    run(g, p, 6); p.usb = false; timedOut(); step(g, p, true, 92, 100); run(g, p, 0.3f); step(g, p, true, 92, 100); p.usb = true; run(g, p, 0.3f); check(g.screenOn_, "tapped again first: stays lit");
  }
  static void hatch(Game& g, SimPlat& p) { tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f); }
  static void grown(Game& g, SimPlat& p, float age, uint8_t looks) {
    hatch(g, p); g.simulate(70, false); run(g, p, 3);
    PetData& d = g.pet.d; d.pad2 = 0xE0FF; d.sick[3] |= SF_BUG_DONE; d.age = age; d.pad0[0] = looks;
    d.hunger = d.fun = 80; d.health = 100; g.pet.sleeping = false; p.setClock(12, 0);
    for (int i = 0; i < 300 && (g.scr == S_ANIM || g.scr == S_EVOLVE); i++) { if (g.scr == S_EVOLVE) { tapDot(g, p, MW / 2, 20); } step(g, p); }
    g.scr = S_MAIN; g.lastForm_ = g.form(); g.endNewborn();   // (grown: past the first 30 awake minutes, as v010.inc's grown)
  }
  // make them a given look (searching the ages and picks that lead to it)
  static bool setLook(Game& g, Form f) {
    PetData& d = g.pet.d;
    const float ages[5] = {600, BABY_END + 60, CHILD_END + 60, TEEN_END + 60, AGE_BLORBUS + 60};
    for (int st = 0; st < 5; st++) for (int c = 0; c < 4; c++) for (int t = 0; t < 8; t++) for (int a = 0; a < 8; a++) {
      if ((st < 3) != (a == 0) || (st < 2) != (t == 0) || (st < 1) != (c == 0)) continue;   // (every stage so far picked)
      d.age = ages[st]; d.pad0[0] = Game::packLooks(c, t, a); g.evoSetChoice(4, st == 4 ? 1 : 0); d.pad0[1] = 0;
      if (g.form() == f) { g.lastForm_ = f; return true; }
    }
    return false;
  }
  // Frames of every look's death, for previews: each look with its own melt (END_RAN_AWAY keeps the look's style), plus
  // one look through every cause.   ./sim deathshots <dir>   (10 frames a second, named NN_<look>_<cause>.ppm)
  static int deathShots(const char* dir) {
    outDir = dir;
    struct Cause { int end; const char* nm; };
    const Cause causes[] = {{END_RAN_AWAY, "lost-trust"}, {END_DISSOLVED, "overfed"}, {END_SICK, "too-sick"}, {END_SAD, "too-sad"}, {END_RECYCLED, "recycled"}};
    int made = 0;
    for (int f = F_BABY; f < F_COUNT; f++) for (const Cause& c : causes) {
      if (c.end != END_RAN_AWAY && f != F_AD_JELLY) continue;
      SimPlat p; Game g(&p); g.begin();
      tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f);
      g.pet.d.pad2 = 0xE0FF; g.pet.d.nextSick = 1e9f;
      // (through the Stage select developer option, which is checked here too: every look can be picked)
      if (!g.debugSetLook((Form)f) || g.form() != (Form)f || g.pendingEvolution()) { printf("FAIL stage select: look %d\n", f); continue; }
      g.scr = S_MAIN; run(g, p, 0.2f); g.scr = S_MAIN;
      g.endLife(c.end);
      char nm[64]; snprintf(nm, sizeof nm, "%02d-%s_%s", f, Game::lookName(f), c.nm);
      for (char* q = nm; *q; q++) if (*q == ' ') *q = '-';
      shotNo = 0;
      for (int i = 0; i < 75; i++) { run(g, p, 0.1f); shot(g, nm); }   // 7.5 s: the melt, the puddle, the dropper down
      made++;
    }
    printf("deathshots: %d animations\n", made);
    return 0;
  }
  // one YEET from start to stop, pulled back (px, py); returns metres (-1: never stopped)
  static int yeetOnce(Game& g, SimPlat& p, float px, float py, float* secs = nullptr, bool* sane = nullptr) {
    g.startYeet(); g.yt_.phase = 1; g.yeetLaunch(px, py);
    int f = 0;
    for (; f < 30 * 40 && g.yt_.phase == 2; f++) {
      g.yeetStep(1 / 30.0f);
      if (sane && (g.yt_.y > GAME_MH - 0.5f || std::isnan(g.yt_.x) || std::isnan(g.yt_.y) || g.yt_.x < 0)) *sane = false;
    }
    if (secs) *secs = f / 30.0f;
    return g.yt_.phase == 3 ? g.yt_.meters : -1;
  }
  void sickness() {
    printf("sickness\n");
    { // the starter bug: once, inside the first 5 minutes; it doesn't count, and leaving it isn't a care mistake
      int early = 0, counted = 0, mistakes = 0, never = 0, twice = 0;
      for (int seed = 0; seed < 20; seed++) {
        SimPlat p; p.ms = 3000 + seed * 7919; Game g(&p); g.begin(); hatch(g, p);
        int firstAt = -1, n = 0, prev = 0;
        for (int s = 0; s < 40 * 60; s++) {
          g.pet.d.hunger = g.pet.d.fun = 80; g.pet.d.droppings = g.pet.d.floorMess = 0;
          g.simulate(1, false);
          const int now = g.pet.d.sick[SICK_BUG];
          if (now > prev) { n++; if (firstAt < 0) firstAt = (int)g.pet.d.age; }
          prev = now;
        }
        if (firstAt < 0) never++; else if (firstAt <= 300) early++;
        if (n > 1) twice++;
        if (g.sv.sickCount) counted++;
        mistakes += g.pet.d.pad1[0];
      }
      char b[120]; snprintf(b, sizeof b, "starter bug inside 5 min in %d/20 lives (never %d, twice %d)", early, never, twice); check(early == 20 && !twice, b);
      check(!counted, "the starter bug isn't counted as a sickness");
      check(!mistakes, "leaving the starter bug for 40 min isn't a care mistake");
      { SimPlat p; Game g(&p); g.begin(); hatch(g, p); const float r = g.pet.d.resent; g.pet.getSick(SICK_BUG, true);
        check(fabsf(g.pet.d.resent - r) < 0.01f, "the starter bug costs no trust"); }
    }
    { // a full litter box: each use has a 10% chance of a bug, and that bug is a real sickness (a heart, and counted)
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      PetData& d = g.pet.d; int bugs = 0;
      for (int i = 0; i < 1000; i++) { d.resent = 0; d.droppings = BOX_MAX; memset(d.sick, 0, 3); d.sick[3] &= (uint8_t)~SF_LESSON_BUG; g.pet.poop(); if (d.sick[SICK_BUG]) bugs++; }
      char b[80]; snprintf(b, sizeof b, "a full box: a bug in %d of 1000 uses (about 100)", bugs); check(bugs >= 70 && bugs <= 130, b);
      memset(d.sick, 0, 3);
      for (int i = 0; i < 200; i++) { d.resent = 0; d.droppings = 2; g.pet.poop(); }
      check(!d.sick[SICK_BUG], "a box that isn't full never makes them sick");
      d.resent = 0; memset(d.sick, 0, 3); const int c0 = g.sv.sickCount;
      g.pet.getSick(SICK_BUG); g.simulate(1, false);
      check(d.resent >= SICK_TRUST - 0.1f && g.sv.sickCount == c0 + 1 && g.pet.lessonBugs() == 0, "a bug from the box costs a heart and counts");
    }
    { // well looked after: never sick again (10 days, fed, light off at night)
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      int sick = 0;
      for (int h = 0; h < 240; h++) {
        for (int m = 0; m < 6; m++) { PetData& d = g.pet.d; d.hunger = 80; d.fun = 80; d.droppings = d.floorMess = 0; if (g.pet.sleeping) d.pad1[1] |= 1; else d.pad1[1] &= (uint8_t)~1u; g.simulate(600, false); }
        if (g.pet.sick()) { sick++; while (g.pet.sick()) g.pet.vetVisit(); }
      }
      char b[80]; snprintf(b, sizeof b, "10 days of good care: sick %d times (no random sickness)", sick); check(sick == 0, b);
    }
    for (int baby = 0; baby < 2; baby++) { // overfeeding: two extra meals go down (FULL after the second), the third makes them sick, then they refuse
      SimPlat p; Game g(&p); g.begin();
      if (baby) { hatch(g, p); g.simulate(70, false); run(g, p, 3); g.pet.d.pad2 = 0xE0FF; g.pet.d.sick[3] |= SF_BUG_DONE; g.pet.sleeping = false; g.pet.nap = 0; g.endNewborn(); p.setClock(12, 0); }
      else grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      PetData& d = g.pet.d; memset(d.sick, 0, 3); d.resent = 20; d.health = 100; d.fun = 80; d.droppings = d.floorMess = 0; d.digestTimer = 1e6f; d.exploreTimer = 1e6f; d.hunger = 100;
      g.sv.volume = 2; g.setScreen(S_MAIN); run(g, p, 0.3f);
      const int c0 = g.sv.sickCount; const char* who = baby ? "Lil Blob" : "grown"; char b[120];
      auto is = [&](bool ok, const char* what) { snprintf(b, sizeof b, "overfeeding (%s): %s", who, what); check(ok, b); };
      auto meal = [&]() { g.msg_[0] = 0; g.setScreen(S_MAIN); tapIcon(g, p, IC_FEED); run(g, p, 0.1f); const int a = g.anim(); for (int i = 0; i < 30 * 30 && g.scr == S_ANIM; i++) step(g, p); run(g, p, 0.2f); return a; };
      is((g.form() == F_BABY) == (baby == 1), "the right stage");
      is(meal() == AN_EAT_MEAL && strcmp(g.msg_, "FULL") && !g.pet.sick(), "extra meal 1: eaten, nothing said");
      d.hunger = 100;
      is(meal() == AN_EAT_MEAL && !strcmp(g.msg_, "FULL") && !g.pet.sick(), "extra meal 2: eaten, FULL, not sick");
      d.hunger = 100; const float r = d.resent;
      tapIcon(g, p, IC_FEED); run(g, p, 0.3f);
      is(g.anim() == AN_EAT_MEAL && !g.pet.sick(), "extra meal 3: eaten, not sick until it's down");
      g.msg_[0] = 0; for (int i = 0; i < 30 * 30 && g.scr == S_ANIM; i++) step(g, p); run(g, p, 0.2f);
      is(!strcmp(g.msg_, "FULL") && g.pet.sickStack() == 1 && g.sv.sickCount == c0 + 1, "...then FULL, and sick (it counts)");
      is(fabsf(d.resent - r - (baby ? SICK_TRUST_BABY : SICK_TRUST)) < 0.2f, baby ? "half a heart of trust lost" : "a heart of trust lost");
      d.hunger = 100; const float ch = d.chonk; const uint32_t fed = g.sv.lifeFed;
      is(meal() == AN_REFUSE && !strcmp(g.msg_, "FULL") && g.pet.sickStack() == 1 && d.chonk <= ch && g.sv.lifeFed == fed, "a fourth: refused, FULL, nothing more");
      g.pet.sleeping = true; p.setClock(baby ? 22 : 23, 30); run(g, p, 1.5f); g.setScreen(S_MAIN); d.hunger = 100; tapIcon(g, p, IC_FEED); run(g, p, 0.2f);
      is(g.scr == S_MAIN && g.pet.sleeping, "asleep and full: left to sleep");
      p.setClock(12, 0); run(g, p, 1.5f); g.pet.sleeping = false;
      d.hunger = 80; is(meal() == AN_EAT_MEAL && g.pet.sickStack() == 1, "not quite full: a normal meal");
      d.hunger = 100; is(meal() == AN_REFUSE, "full again without getting hungry: still refused");
      d.hunger = 70; meal(); d.hunger = 100;
      is(meal() == AN_EAT_MEAL && g.pet.extraMeals() == 1 && g.pet.sickStack() == 1, "hungry in between: the count starts again");
    }
    { // a restart between the meal and the sickness doesn't get out of it
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      bool o; for (int i = 0; i < 3; i++) { g.pet.d.hunger = 100; g.pet.feed(FOOD_FISH, o); }
      g.saveNow(); Game h(&p); h.begin(); run(h, p, 0.5f);
      check(h.pet.sickStack() == 1 && h.pet.extraMeals() == 3, "overfed, then restarted: sick all the same, and still counted");
    }
    { // hunger: hitting 0 makes them sick, once until they're fed again
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      PetData& d = g.pet.d; const int c0 = g.sv.sickCount;
      d.resent = 0;   // (full trust: each sickness costs a heart of it, and two come here)
      d.hunger = 2; g.simulate(600, false);
      check(d.sick[SICK_HUNGER] == 1 && g.sv.sickCount == c0 + 1, "hunger hits 0: sick (and it counts)");
      check(d.resent >= SICK_TRUST - 0.01f && d.resent < SICK_TRUST + 1, "a sickness costs a heart of trust");
      check(d.health <= 100 - SICK_HIT + 1, "a sickness knocks health down");
      d.hunger = 0; g.simulate(3600, false);
      check(d.sick[SICK_HUNGER] == 1, "still at 0: no second sickness");
      d.hunger = 40; g.simulate(5, false); d.hunger = 1; g.simulate(600, false);
      check(d.sick[SICK_HUNGER] == 2, "fed, then hungry to 0 again: it stacks");
      check(g.callReason() == CR_SICK || g.callReason() == CR_HUNGRY, "they call for help");
      // medicine: one dose each
      d.hunger = 80; d.digestTimer = 1e6f; g.scr = S_MAIN; g.pet.sleeping = false; run(g, p, 0.3f);   // (no potty trip between the doses)
      tapIcon(g, p, IC_CALL); run(g, p, 0.2f);
      check(!strcmp(g.msg_, "SICK X2"), "the call says SICK X2");
      tapIcon(g, p, IC_MEDS); run(g, p, MEDS_MORE_SECS + 0.3f);   // (a dose that leaves one to cure: the short one)
      check(g.pet.sickStack() == 1 && !strcmp(g.msg_, "1 MORE"), "one dose: one sickness left (1 MORE)");
      tapIcon(g, p, IC_MEDS); run(g, p, MEDS_SECS + 0.3f);        // (the cure: the needle, getting better, then BETTER)
      check(!g.pet.sick() && !strcmp(g.msg_, "BETTER"), "second dose: better");
      tapIcon(g, p, IC_MEDS); run(g, p, 0.2f);
      check(g.anim() == AN_REFUSE, "not sick: medicine refused");
      run(g, p, 2);
    }
    // the light: on for more than 15% of the night's sleep -> sick on waking
    const float fracs[4] = {0.0f, 0.10f, 0.20f, 1.0f};
    for (float fr : fracs) {
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      p.setClock(21, 0); g.updateClock(); run(g, p, 0.2f);
      PetData& d = g.pet.d;
      int asleepMin = 0, lightMin = 0; bool wokeSick = false;
      for (int m = 0; m < 16 * 60; m++) {
        d.hunger = d.fun = 80; d.droppings = d.floorMess = 0;
        const bool on = (asleepMin < fr * 600.0f);   // the light left on for the first part of the night
        if (g.pet.sleeping) { asleepMin++; if (on) { d.pad1[1] &= (uint8_t)~1u; lightMin++; } else d.pad1[1] |= 1; }
        g.simulate(60, false);
        if (d.sick[SICK_LIGHT]) { wokeSick = !g.pet.sleeping; break; }
      }
      char b[100]; snprintf(b, sizeof b, "light on %3.0f%% of the night (%d of %d min): %s", 100.0f * lightMin / (asleepMin ? asleepMin : 1), lightMin, asleepMin, d.sick[SICK_LIGHT] ? "sick on waking" : "fine");
      check((fr > 0.15f) == (d.sick[SICK_LIGHT] > 0) && (!d.sick[SICK_LIGHT] || wokeSick), b);
    }
    { // every look shows it: a speckled body and the icon
      int bad = 0;
      for (int f = F_BABY; f < F_COUNT; f++) {
        SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
        if (!setLook(g, (Form)f)) { printf("    look %d: can't be set\n", f); bad++; continue; }
        g.scr = S_MAIN; g.pet.sleeping = false; g.pet.d.exploring = 0; run(g, p, 2.5f); g.scr = S_MAIN;
        auto mids = [&]() { int n = 0; for (int i = 0; i < MW * MH; i++) n += g.dots()[i] == SH_MID; return n; };
        uint8_t before[MW * MH];
        g.m_.clear(); g.drawBlob(4, 2, false, 0, false); memcpy(before, g.dots(), sizeof before);
        g.pet.getSick(SICK_LIGHT);
        g.anim_ = 0.5f;   // (not mid-shiver)
        g.m_.clear(); g.drawBlob(4, 2, false, 0, false);
        int diff = 0; for (int i = 0; i < MW * MH; i++) diff += before[i] != g.dots()[i];
        (void)mids;
        if (diff < 10) { bad++; printf("    look %d: sick look barely differs (%d dots)\n", f, diff); }
        { // and on the real home screen (frames, as played)
          g.pet.d.pad2 = 0xE0FF; g.evoSetChoice(4, stageOfForm((Form)f) == 4 ? 1 : 7);
          memset(g.pet.d.sick, 0, 3); g.scr = S_MAIN; g.an_ = AN_NONE; run(g, p, 3.0f);
          int scrOk = g.scr == S_MAIN && g.an_ == AN_NONE && g.form() == f;
          uint8_t a0[MW * MH]; g.anim_ = 0.6f; step(g, p); memcpy(a0, g.dots(), sizeof a0); const float bx = g.blobX();
          g.pet.getSick(SICK_LIGHT); g.anim_ = 0.6f - 0.033f; g.blobX_ = g.blobTx_ = bx; g.stepT_ = 99; step(g, p);
          int d2 = 0; for (int i = 0; i < MW * MH; i++) d2 += a0[i] != g.dots()[i];
          if (!scrOk || d2 < 10) { bad++; printf("    look %d on the home screen: scr %d anim %d form %d, %d dots differ\n", f, (int)g.scr, (int)g.an_, (int)g.form(), d2); }
        }
      }
      check(!bad, "every look gets the sick speckle");
    }
  }
  void meds() {
    printf("medicine\n");
    SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
    g.pet.getSick(SICK_LIGHT); g.pet.getSick(SICK_HUNGER); g.pet.d.hunger = 80;
    const float h0 = g.pet.d.health;
    tapIcon(g, p, IC_MEDS); step(g, p);
    check(g.anim() == AN_MEDS && g.pet.sickStack() == 1 && g.pet.d.health > h0, "the dose works the moment it's given");
    // try everything to cut it short: every icon, the LCD, a long press, the web page's Home button, a new look
    bool held = true; int k = 0;
    // (up to a moment before it's due to end: a tap takes 4 frames, and one that lands after the medicine is over
    // rightly does what it does, like Feed starting a meal)
    while (g.scr == S_ANIM && g.anim() == AN_MEDS && g.anT_ < g.anLen_ - 0.2f && k < 200) {
      const int what = k % 12;
      if (what < 8) tapIcon(g, p, what);
      else if (what == 8) tapDot(g, p, 20, 14);
      else if (what == 9) {   // a long press opens Settings (whatever is playing is frozen), and Back carries it on
        for (int i = 0; i < 40; i++) step(g, p, true, MX + 80, MY + 50);
        step(g, p);
        if (g.scr == S_SETTINGS) { setBack(g, p); if (g.scr != S_ANIM || g.anim() != AN_MEDS) held = false; }
      }
      else if (what == 10) g.debugAct(-1);
      else { g.lastForm_ = F_BABY; step(g, p); }
      if (g.scr == S_ANIM && g.anT_ < g.anLen_ && g.anim() != AN_MEDS) held = false;
      if (g.scr != S_ANIM && g.anT_ < g.anLen_ - 0.05f) held = false;
      k++;
    }
    check(held, "nothing cuts the medicine short (icons, taps, Home, growing; a hold's Settings carries it on after Back)");
    run(g, p, 0.3f);
    check(!strcmp(g.msg_, "1 MORE"), "then it says 1 MORE");
  }
  void yeetClip() {
    printf("yeet: never drawn into the ground\n");
    int bad = 0, frames = 0;
    for (int f = F_BABY; f < F_COUNT; f++) {
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      if (!setLook(g, (Form)f)) continue;
      g.scr = S_MAIN; g.an_ = AN_NONE;
      int worst = -99;
      for (int i = 0; i < 12; i++) {
        g.pet.rng = 777u + i * 31u + f;
        g.startYeet(); g.yt_.phase = 1; run(g, p, 0.1f);
        const float a = (5 + i * 7) * 3.14159f / 180.0f;
        g.yeetLaunch(-cosf(a) * Game::YEET_PULL, sinf(a) * Game::YEET_PULL); g.yt_.gyScr = -1;
        for (int t = 0; t < 30 * 30 && g.yt_.phase < 4; t++) {
          step(g, p); frames++;
          if (g.yt_.gyScr >= 0 && g.yt_.gyScr < GAME_MH && g.yt_.drawBot - (g.yt_.gyScr - 1) > worst) { worst = g.yt_.drawBot - (g.yt_.gyScr - 1); if (worst > 0 && getenv("DBGC")) printf("      phase %d rot %d y %.2f camY %.2f ground %d landT %.2f t %.2f\n", g.yt_.phase, g.yt_.rot, g.yt_.y, g.yt_.camY, g.yt_.onGround, g.yt_.landT, g.yt_.t); }
        }
      }
      if (worst > 0) { bad++; printf("    look %2d: drawn %d row(s) into the ground\n", f, worst); }
    }
    char b[80]; snprintf(b, sizeof b, "every look, 12 flights each (%d frames): never below the ground line", frames); check(!bad, b);
  }
  void yeetSolid() {   // the clouds and the trail don't show through the fella (Dapper, open between his legs, let them all in)
    printf("yeet: the fella is solid\n");
    int bad = 0, n = 0;
    for (int f = F_BABY; f < F_COUNT; f++) {
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      if (!setLook(g, (Form)f)) continue;
      if (f == F_AD_DANGO || f == F_BB_BALLBOI || f == F_BB_ALIEN) continue;   // (drawn their own way in screenYeet)
      for (int rot = 0; rot < 4; rot++) {
        // the picture's middle, and a dot either side of it: the body, so never the cloud behind (but their own grey)
        uint8_t own[3];
        g.m_.clear(); g.drawYeetFella(20, 14, rot, 1, 1, false, 0);
        for (int d = -1; d <= 1; d++) own[d + 1] = g.m_.get(20 + d, 14);
        g.m_.rect(0, 0, MW, GAME_MH, SH_MID);   // a sky all cloud
        g.drawYeetFella(20, 14, rot, 1, 1, false, 0);
        if (getenv("DBGS") && atoi(getenv("DBGS")) == f) {   // DBGS=<look>: see it (# ink, + grey, ' ' blank, . cloud)
          for (int y = 2; y < 27; y++) { for (int x = 6; x < 35; x++) { const uint8_t s = g.m_.get(x, y); putchar(s == SH_MID ? '.' : s ? (s == SH_INK ? '#' : '+') : ' '); } putchar('\n'); }
        }
        int through = 0;
        for (int d = -1; d <= 1; d++) if (g.m_.get(20 + d, 14) != own[d + 1]) through++;
        n++;
        if (through) { bad++; printf("    look %2d turned %d: %d of the 3 middle dots show the cloud\n", f, rot, through); }
      }
    }
    char b[80]; snprintf(b, sizeof b, "every look, every way up (%d): nothing behind shows through", n); check(!bad, b);
  }
  void yeetShapes() {   // squashed by a bounce or a landing, nobody's outline comes apart; and how some of them come to rest
    printf("yeet: squashed, and come to rest\n");
    SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
    auto inside = [&]() {   // dots the outline shuts in, itself included: what's outside can't get at them (one gap and it all gets out)
      static uint8_t out[MW * MH]; memset(out, 0, sizeof out);
      std::vector<int> st; st.push_back(0); out[0] = 1; int n = 0;
      while (!st.empty()) {
        const int q = st.back(); st.pop_back(); n++;
        const int x = q % MW, y = q / MW, nx[4] = {x - 1, x + 1, x, x}, ny[4] = {y, y, y - 1, y + 1};
        for (int k = 0; k < 4; k++) { const int j = ny[k] * MW + nx[k];
          if (nx[k] >= 0 && ny[k] >= 0 && nx[k] < MW && ny[k] < MH && !out[j] && g.m_.get(nx[k], ny[k]) == 0) { out[j] = 1; st.push_back(j); } }
      }
      return MW * MH - n;
    };
    int bad = 0, n = 0;
    for (int f = F_BABY; f < F_COUNT; f++) {
      if (f == F_AD_DANGO || f == F_TN_SLOSH || f == F_BB_BALLBOI || f == F_BB_ALIEN || !setLook(g, (Form)f)) continue;   // (drawn their own way, never squashed like this)
      g.m_.clear(); g.drawYeetFella(20, 14, 0, 1, 1, false, 0); const int whole = inside();
      for (int rot = 0; rot < 4; rot++) for (int k = 2; k <= 10; k++) {
        const float q = k * 0.05f;
        g.m_.clear(); g.drawYeetFella(20, 14, rot, rot & 1 ? 1 - q : 1 + q, rot & 1 ? 1 + q : 1 - q, false, 0); n++;
        if (inside() < whole * (1 - q * q) * 0.7f) { bad++; printf("    look %2d turned %d squashed %.2f: %d dots shut in, of %d\n", f, rot, q, inside(), whole); }
      }
    }
    char b[110]; snprintf(b, sizeof b, "squashed any amount, any way up (%d pictures): every outline whole", n); check(!bad, b);
    auto rest = [](Form f, int* up) {   // which way up they stop
      for (int k = 0; k < 4; k++) up[k] = 0;
      int crumbs = 0;
      for (int i = 0; i < 200; i++) {
        SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0)); setLook(g, f);   // (a new one each time: 200 flights is an hour with nobody looking after them)
        g.scr = S_MAIN; g.an_ = AN_NONE; g.pet.rng = 1234567u + i * 2654435761u; g.startYeet(); g.yt_.phase = 1; run(g, p, 0.1f);
        const float a = (10 + (i * 37) % 60) * 3.14159f / 180.0f;
        g.yeetLaunch(-cosf(a) * Game::YEET_PULL, sinf(a) * Game::YEET_PULL);
        for (int t = 0; t < 30 * 32 && g.yt_.phase < 3; t++) step(g, p);
        if (g.yt_.phase < 3) continue;   // (never came down: the counts below come up short)
        step(g, p); up[g.yt_.rot & 3]++;
        int c = 0; for (auto& q : g.yt_.pt) if (q.life > 0) c++; if (c >= 10) crumbs++;
      }
      printf("    look %2d stops: upright %d, right side %d, on its head %d, left side %d\n", (int)f, up[0], up[1], up[2], up[3]);
      return crumbs;
    };
    int up[4];
    rest(F_TN_CURL, up); check(!up[1] && up[0] + up[2] + up[3] == 200, "Neti never stops on his right side");
    rest(F_TN_MALLOW, up); check(up[0] > 10 && up[1] > 10 && up[2] > 10 && up[3] > 10, "Mallow stops any side up");
    rest(F_TN_BEAN, up); check(up[0] > 40 && up[2] > 40, "Bean stops on his head sometimes, not always");
    rest(F_TN_BUN, up); check(up[0] == 200, "Bun stops upright");
    const int c = rest(F_TN_TOASTY, up); check(c == 200 && up[0] == 200, "Toasty lands upright, crumbs flying");
  }
  // What the chaos testing found (wild taps, clock cheats, damaged saves): each fix, held in place.
  void chaos() {
    printf("chaos fixes\n");
    {   // the button puts the screen out: a touch doesn't bring it back, a button does; gone out by itself, a touch does
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      g.pet.d.digestTimer = 1e6f;
      p.button = true; run(g, p, 0.3f);
      check(!g.displayOn(), "(the button puts the screen out)");
      tap(g, p, 92, 120); run(g, p, 0.5f); tapIcon(g, p, IC_FEED); run(g, p, 0.5f);
      check(!g.displayOn() && g.scr == S_MAIN && g.anim() == AN_NONE, "put out with the button: taps leave it out, and do nothing");
      p.button = true; run(g, p, 0.3f);
      check(g.displayOn(), "a button turns it back on");
      p.autoOff = true; run(g, p, 40.0f); p.autoOff = false;
      check(!g.displayOn(), "(left alone, the screen goes out by itself)");
      tap(g, p, 92, 120); run(g, p, 0.3f);
      check(g.displayOn(), "gone out by itself: a touch turns it back on");
    }
    auto setup = [](Game& g, SimPlat& p, bool squeeze) {   // clock OK, title, Let's goo!, (push the dropper)
      tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182);
      if (squeeze) { tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f); }
    };
    {   // Erase everything, a new fella, a restart: its LOCK and its sicknesses are still there
      SimPlat p; Game g(&p); g.begin(); setup(g, p, true);
      g.eraseAll(); run(g, p, 0.3f); setup(g, p, true);
      g.pet.d.age = 2 * DAY; g.pet.getSick(SICK_LIGHT); g.pet.getSick(SICK_HUNGER); g.setLocked(true);
      const int st = g.pet.sickStack();
      Game h(&p); h.begin();
      check(h.locked() && h.pet.sickStack() == st && st == 2, "after Erase everything, a restart keeps the new fella's LOCK and sicknesses");
      // and a save already made that way (the newest upgrade marked done, the old ones not) is left alone too
      h.sv.fixes = FIX_AUTOOFF; h.autosave(true);
      Game k(&p); k.begin();
      check(k.locked() && k.pet.sickStack() == 2, "a save from before that fix loads with them too");
    }
    {   // named but not squeezed out: the dropper waits while the game is closed
      SimPlat p; Game g(&p); g.begin(); setup(g, p, false);
      check(g.form() == F_DROPPER, "(named, still in the dropper)");
      const float hu = g.pet.d.hunger;
      p.button = true; run(g, p, 0.3f);
      p.epochOffset += 3 * 86400;
      Game h(&p); h.begin(); run(h, p, 1.0f);
      check(h.sv.hasBlob && h.form() == F_DROPPER && h.pet.d.age == 0 && h.pet.d.hunger == hu && h.scr == S_MAIN && !h.sv.hallCount, "3 days off with a blob still in the dropper: it has waited, untouched");
    }
    {   // YEET: nothing but BACK outside the play
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      PetData& d = g.pet.d; d.hunger = 50; d.digestTimer = 1e6f; g.pet.getSick(SICK_HUNGER);
      bool stayed = true; const int meals = d.pad2;
      static const int at[6][2] = {{30, 12}, {75, 12}, {150, 40}, {30, 185}, {75, 185}, {110, 185}};
      for (int ph = 0; ph < 2; ph++) for (auto& q : at) {
        g.startYeet(); run(g, p, 0.4f);
        if (ph) { tapDot(g, p, 20, 14); run(g, p, 0.3f); }   // (past the how-to card)
        tap(g, p, q[0], q[1]); run(g, p, 0.3f);
        if (g.scr != S_YEET) { stayed = false; printf("    tap (%d,%d) left YEET for screen %d\n", q[0], q[1], (int)g.scr); }
        g.setScreen(S_MAIN); g.an_ = AN_NONE;
      }
      check(stayed && d.hunger <= 50 && !g.lightOff() && g.pet.sickStack() == 1 && d.pad2 == meals, "YEET: taps where the icons would be do nothing (no feeding, light, medicine or quitting)");
      g.startYeet(); run(g, p, 0.4f); tap(g, p, 145, 15); run(g, p, 0.2f);
      check(g.scr == S_MAIN, "YEET: BACK still leaves");
    }
    {   // a save that fails its check is not written over by leaving the device alone
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0)); g.autosave(true);
      p.store[300] ^= 0x10;
      const std::vector<uint8_t> bad = p.store;
      Game h(&p); h.begin();
      check(!h.sv.hasBlob && h.scr == S_SETUP_CLOCK, "(a damaged save: the game starts as new)");
      p.autoOff = true; run(h, p, 400.0f); p.button = true; run(h, p, 0.5f); p.button = true; run(h, p, 0.5f); p.autoOff = false;
      check(p.store == bad, "left alone for minutes, screen off and on: the damaged save is still what's stored");
      Game k(&p); k.begin(); run(k, p, 0.3f);
      tap(k, p, 92, 195); run(k, p, 0.3f);   // OK on the clock page: the player has started over
      check(p.store != bad && p.store.size() == sizeof(SaveData), "OK on the clock page: now the new game is saved");
      SimPlat q; Game n(&q); n.begin(); run(n, q, 200.0f);
      check(q.store.empty(), "a new device left on the clock page stores nothing");
    }
    {   // a gift left on the floor waits while the game is closed
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      PetData& d = g.pet.d; d.hunger = d.fun = 100; d.health = 100; d.digestTimer = 1e6f; d.exploreTimer = 1e9f; d.nextSick = 1e9f;
      p.setClock(9, 0); run(g, p, 1.5f);
      d.giftOnFloor = GIFT_SHELL; d.giftAge = 60; p.button = true; run(g, p, 0.3f);
      p.epochOffset += 5 * 3600;
      Game h(&p); h.begin(); run(h, p, 5.0f);
      check(h.sv.hasBlob && h.pet.d.giftOnFloor == GIFT_SHELL && h.pet.d.giftAge < 120, "5 hours off: the gift on the floor is still there when they're back");
      h.pet.sleeping = false; h.simulate(3 * 3600, false);
      check(h.pet.d.giftOnFloor == GIFT_SHELL, "(and hours with the game open don't take it either: it waits to be opened)");
      const int g0 = h.pet.d.giftCount;
      h.scr = S_MAIN; tapDot(h, p, 3, MH - 3); run(h, p, 0.1f);
      check(h.scr == S_ANIM && h.an_ == AN_GIFT && h.anArg_ == GIFT_SHELL && h.pet.d.giftOnFloor == GIFT_NONE && h.pet.d.giftCount == g0 + 1, "tapped: it opens (a shell inside), and it's counted");
      run(h, p, GIFT_SECS + 0.2f);
      check(h.scr == S_MAIN && !strcmp(h.msg_, "A SHELL"), "then what it was (A SHELL), and home");
    }
    {   // Old friends: a Big Blorbus fits its row
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      int ink[2] = {0, 0}; std::vector<uint8_t> name[2];
      for (int k = 0; k < 2; k++) {
        g.sv.hallCount = 2;
        for (int i = 0; i < 2; i++) { HallEntry& e = g.sv.hall[i]; memset(&e, 0, sizeof e); strcpy(e.name, "Wwwwwwwwww"); e.age = 30; e.flags = HE_HOURS; e.look = (uint8_t)((k && i ? F_BB_BLOBBERT : F_S0) + 1); }   // (the second row: a Lil Blub, then Big Blobbert)
        g.friendsPage_ = 0; g.setScreen(S_FRIENDS); step(g, p);
        for (int y = 26 + 40; y < 26 + 80; y++) for (int x = 0; x < 14; x++) if (fb.px[y * W + x] == SH_INK) ink[k]++;        // left of the picture column
        for (int y = 26 + 40 + 2; y < 26 + 40 + 12; y++) for (int x = 56; x < W; x++) name[k].push_back(fb.px[y * W + x]);      // the second row's name
        for (int y = 26; y < 26 + 40; y++) for (int x = 0; x < W; x++) name[k].push_back(fb.px[y * W + x]);                    // and all of the row above it
      }
      check(!ink[1] && name[0] == name[1], "Old friends: a Big Blorbus's picture stays in its own space (the names and the row above are untouched)");
    }
    {   // a night switched off: the light is on in the morning, as when the game is left open
      for (int k = 0; k < 2; k++) {
        SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
        PetData& d = g.pet.d; d.hunger = d.fun = 100; d.health = 100; d.digestTimer = 1e6f; d.exploreTimer = 1e9f; d.nextSick = 1e9f;
        p.setClock(22, 30); run(g, p, 2.5f);
        g.setLight(true); run(g, p, 1.0f);
        p.button = true; run(g, p, 0.3f);
        p.epochOffset += (k ? 4 : 14) * 3600 + 1800;   // back at 13:00 the next day, or at 03:00 that night
        Game h(&p); h.begin(); run(h, p, 1.5f);
        if (!k) check(h.sv.hasBlob && !h.lightOff(), "off for the night, on at 13:00: they're up and the light is on");
        else check(h.lightOff(), "off at bedtime, on again at 03:00: the light is still off");
      }
    }
  }
  // The clock cheats the chaos testing found: a lost clock, the browser page's clock, a hidden tab.
  void clockCheats() {
    printf("clock cheats\n");
    auto cared = [](PetData& d) { d.hunger = d.fun = 90; d.health = 100; d.resent = 0; d.chonk = 35; d.droppings = d.floorMess = 0; memset(d.sick, 0, 3); d.exploreTimer = 1e9f; d.exploring = 0; };
    auto setGameClock = [](Game& g, SimPlat& p, int h, int m) { g.turboOffset_ = 0; p.setClock(h, m); g.updateClock(); };
    static const float AGES[3] = {BABY_END + 600, CHILD_END + 600, TEEN_END + 600};
    static const char* const WHO[3] = {"Lil Blub", "Lil Blunkus", "Lil Fella"};
    {   // the clock lost while off (battery out): the time away is charged when the clock is set again
      struct LostPlat : SimPlat { bool lost = false; bool rtcGet(DateTime& dt) override { return lost ? false : SimPlat::rtcGet(dt); } void rtcSet(const DateTime& dt) override { lost = false; SimPlat::rtcSet(dt); } };
      LostPlat p; Game g(&p); g.begin(); grown(g, p, TEEN_END + 600, Game::packLooks(1, 1, 1));
      PetData& d = g.pet.d; d.hunger = d.fun = 100; d.health = 100; d.resent = 0; setGameClock(g, p, 9, 0);
      g.autosave(true);
      const float age0 = d.age, life0 = g.pet.lifeAge(); const uint32_t seen = g.sv.lastSeen;
      p.lost = true;
      Game h(&p); h.begin(); run(h, p, 0.5f);
      check(h.scr == S_SETUP_CLOCK && h.pet.d.age == age0, "(no clock at the start: the clock page, nothing charged yet)");
      const DateTime t = fromEpoch(seen + 10 * 3600);
      h.clockSel_[0] = t.year; h.clockSel_[1] = t.month; h.clockSel_[2] = t.day; h.clockSel_[3] = t.hour; h.clockSel_[4] = t.minute;
      tap(h, p, 92, 195); run(h, p, 0.5f);
      // (charged to their life: age + wear, since a hungry fella's age runs slower and the rest goes to wear)
      check(h.scr == S_MAIN && h.pet.lifeAge() > life0 + 9 * 3600 && h.pet.d.hunger < 60, "the clock set 10 hours on: those 10 hours are charged (they used to cost nothing)");
      h.clockSel_[0] = 2099; h.setScreen(S_SETUP_CLOCK); step(h, p);
      check(h.clockSel_[0] <= 2096, "the clock page stops at 2096 (2099 rolled the clock chip over to a date it rejects)");
    }
    {   // the browser page: the computer's clock, not the player's
      struct HostPlat : SimPlat { bool clockFromHost() override { return true; } };
      HostPlat p; Game g(&p); g.begin(); run(g, p, 0.3f);
      check(g.scr == S_TITLE, "the computer's clock: a new game starts at the title, no clock page");
      tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.5f);
      check(g.sv.hasBlob && g.scr == S_MAIN, "(and plays on from there)");
      g.setPage_ = 1; g.setScreen(S_SETTINGS); run(g, p, 0.3f);
      tap(g, p, 92, SETTINGS_Y0 + 2 * SETTINGS_STEP + 12); run(g, p, 0.3f);
      check(g.scr == S_SETTINGS, "the computer's clock: Settings' Clock row opens nothing");
    }
    {   // frames that stop (a tab in the background): the gap is time away
      SimPlat p; Game g(&p); g.begin(); grown(g, p, TEEN_END + 600, Game::packLooks(1, 1, 1));
      PetData& d = g.pet.d; d.hunger = d.fun = 100; d.health = 100; setGameClock(g, p, 9, 0); run(g, p, 2.0f);
      const float a0 = d.age, life0 = g.pet.lifeAge();
      p.ms += 60 * 1000; step(g, p);
      check(d.age < a0 + 5, "a one-minute stall is just a stall");
      d.hunger = d.fun = 100;
      p.ms += 6 * 3600 * 1000; step(g, p); run(g, p, 0.5f);
      check(g.pet.lifeAge() > life0 + 5.5f * 3600 && d.hunger < 70 && g.sv.hasBlob, "no frames for 6 hours: 6 hours have passed for them (it used to be a free pause)");
    }
  }
  void lock() {
    printf("LOCK\n");
    SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
    PetData& d = g.pet.d; d.digestTimer = 1e6f;
    check(!g.locked(), "a new fella starts unlocked");
    tapIcon(g, p, IC_LOCK); run(g, p, 0.3f);
    check(g.scr == S_LOCK, "the LOCK icon asks first");
    tapDot(g, p, 30, 23); run(g, p, 0.2f);
    check(g.scr == S_MAIN && !g.locked(), "NO: nothing changes");
    tapIcon(g, p, IC_LOCK); run(g, p, 0.3f); tapIcon(g, p, IC_LOCK); run(g, p, 0.2f);
    check(g.scr == S_MAIN && !g.locked(), "the LOCK icon again: backs out");
    tapIcon(g, p, IC_LOCK); run(g, p, 16.0f);
    check(g.scr == S_MAIN && !g.locked(), "left alone 15 s: the question goes away");
    tapIcon(g, p, IC_LOCK); run(g, p, 0.3f); tapDot(g, p, 10, 23); step(g, p);
    check(g.locked() && g.anim() == AN_LOCK, "YES: locked, the padlock snaps shut");
    run(g, p, 4.5f);
    check(g.scr == S_MAIN, "back home after the padlock");
    { SimPlat q; q.store = p.store; Game h(&q); h.begin(); check(h.locked(), "the lock is saved"); }
    // exploring carries on, but a locked fella brings back no gifts
    { d.giftOnFloor = GIFT_NONE; d.health = 100; int gifts = 0;
      for (int i = 0; i < 30; i++) { d.exploring = PLACE_HOOD; d.exploreLeft = 0.1f; g.simulate(1.0f, false); if (d.giftOnFloor) { gifts++; d.giftOnFloor = GIFT_NONE; } }
      check(!d.exploring && gifts == 0, "locked: trips end and bring back nothing"); }
    // time stands still: no ageing, no growing
    const Form f0 = g.form(); const float age0 = d.age;
    for (int i = 0; i < 40; i++) { d.hunger = d.fun = 90; d.health = 100; g.simulate(3600, false); }
    check(d.age == age0 && g.form() == f0 && g.pendingEvolution() == 0, "40 hours on: not a minute older, same look, no picker");
    g.simulate(40 * 3600.0f, true);
    check(d.age == age0, "away for 40 hours: still no older");
    d.age = AGE_BLORBUS + 100; d.pad0[0] = Game::packLooks(1, 1, 1);
    check(g.pendingEvolution() == 0, "old enough for Big Blorbus but locked: not offered");
    d.age = age0; d.pad0[0] = Game::packLooks(1, 1, 0); g.lastForm_ = g.form();
    // needs carry on
    d.hunger = 60; d.fun = 60; const int sick0 = g.pet.sickStack(); d.digestTimer = 60; d.droppings = 0; d.floorMess = 0;
    for (int i = 0; i < 30; i++) g.simulate(3600, false);
    check(d.hunger < 5 && d.fun < 30, "they still get hungry and bored");
    check(g.pet.sickStack() > sick0, "an empty tummy still makes them sick");
    check(d.droppings + d.floorMess > 0, "they still poop");
    g.pet.sleeping = false; p.setClock(12, 0); run(g, p, 1.0f);
    check(g.callReason() != CR_NONE, "they still call for help");
    // nothing ends them
    bool ended = false;
    for (int i = 0; i < 24 * 20 && !ended; i++) { g.simulate(3600, false); for (int k = 0; k < 5; k++) step(g, p); if (g.scr == S_ENDING || g.pet.ended) ended = true; }
    check(!ended && g.sv.hasBlob, "20 days of total neglect: still here");
    check(d.health >= 1, "health never runs out");
    d.health = 0; d.resent = 100; d.sadness = SAD_LIMIT + 5; d.chonk = CHONK_LIMIT + 5; d.age = AGE_RETIRE + 100;
    g.simulate(60, false); run(g, p, 1.0f);
    check(!g.pet.ended && g.scr != S_ENDING, "every ending at once (and past the last day): none happens");
    // medicine and food still work
    d.age = age0; d.chonk = 40; g.setScreen(S_MAIN); g.pet.sleeping = false; run(g, p, 0.5f);
    { const int st = g.pet.sickStack(); if (st) { tapIcon(g, p, IC_MEDS); step(g, p); check(g.pet.sickStack() == st - 1, "medicine still cures"); run(g, p, 4.0f); } }
    // unlock: life goes on
    g.setScreen(S_MAIN); tapIcon(g, p, IC_LOCK); run(g, p, 0.3f);
    check(g.scr == S_LOCK, "locked: the icon asks about unlocking");
    d.health = 2; d.resent = 97; d.sadness = 70; d.chonk = CHONK_LIMIT - 2;
    g.setLocked(false);   // (the unlocking itself, with no frames of play around it)
    check(d.health == 2 && d.resent == 97 && d.sadness == 70 && d.chonk == CHONK_LIMIT - 2, "unlocking changes nothing: health, trust, sadness and weight are as they were (no free rescue)");
    g.setLocked(true); d.health = 60; d.resent = 20; d.sadness = 0; d.chonk = 40;
    tapDot(g, p, 10, 23); step(g, p);
    check(!g.locked() && g.anim() == AN_LOCK, "YES: unlocked");
    run(g, p, 4.5f);
    check(!g.pet.ended && g.scr == S_MAIN, "and they are still here after the padlock opens");
    d.hunger = d.fun = 90; d.health = 100; d.resent = 0; d.sadness = 0;
    const float a1 = d.age; g.simulate(3600, false);
    check(d.age > a1 + 3000, "unlocked: they age again");
    d.age = AGE_BLORBUS + 100; d.pad0[0] = Game::packLooks(1, 1, 1);
    check(g.pendingEvolution() == (Game::bigOf(g.lilFellaForm(), 1) != F_COUNT ? 4 : 0), "unlocked and old enough: Big Blorbus is offered with no training");
    d.health = 0; g.pet.sleeping = false; g.simulate(60, false); run(g, p, 0.5f);
    check(g.pet.ended || g.scr == S_ENDING, "unlocked: endings are back");
    // an old save's training bar is not a lock
    { SimPlat q; Game h(&q); h.begin(); grown(h, q, CHILD_END + 60, Game::packLooks(1, 1, 0));
      h.pet.d.pad0[1] = 1; h.sv.fixes = FIX_SICK; h.autosave(true);   // (all a v0.07 save had done)
      SimPlat r; r.store = q.store; Game k(&r); k.begin();
      check(!k.locked(), "a v0.07 save with 1 training point: loads unlocked"); }
    // lessons: 7 icons, LOCK is not one of them
    { SimPlat q; Game h(&q); h.begin(); hatch(h, q); h.pet.d.pad2 = (h.pet.d.pad2 & ~0xFF) | 0xBF;
      check(h.lessonsDone(), "all 7 lessons done without ever touching LOCK"); }
  }
  // Petting: a pet a heart (PET_SECS), PET_TRUST each, 25 in half an hour, then a shake of the head until
  // the half hour from the first pet is up. The meter: four hearts of 25, each filled by quarters.
  void petting() {
    printf("petting\n");
    SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
    PetData& d = g.pet.d; d.digestTimer = 1e6f; d.droppings = 0; d.floorMess = 0; d.giftOnFloor = 0; d.hunger = 80; d.fun = 60;
    g.setScreen(S_MAIN); run(g, p, 0.5f);
    auto petTap = [&]() { g.blobX_ = g.blobTx_ = 10; tapDot(g, p, 13, FLOOR_ROW - 2); run(g, p, 0.1f); };
    d.resent = 50; petTap();
    check(g.an_ == AN_PET && fabsf(d.resent - (50 - PET_TRUST)) < 0.01f && d.petsUsed == 1 && d.petLeftS > PET_WINDOW - 100, "a pet: the heart, and exactly PET_TRUST back");
    { const float r = d.resent; petTap(); check(fabsf(d.resent - r) < 0.01f && d.petsUsed == 1, "a tap while the heart floats up: nothing more"); }
    int pets = 1, refused = 0;
    for (int i = 0; i < 40; i++) {
      run(g, p, PET_SECS + 0.3f); g.setScreen(S_MAIN);
      const float r = d.resent; petTap();
      if (g.an_ == AN_PET && d.resent < r - PET_TRUST / 2) pets++; else if (g.an_ == AN_REFUSE && fabsf(d.resent - r) < 0.01f) refused++;
    }
    { char b[100]; snprintf(b, sizeof b, "half an hour's petting: %d pets count (of %d), %d shakes of the head", pets, PET_MAX, refused);
      check(pets == PET_MAX && refused == 41 - PET_MAX && fabsf(d.resent - (50 - PET_MAX * PET_TRUST)) < 0.1f, b); }
    run(g, p, 3.0f); g.setScreen(S_MAIN);
    // the hour, counted from the first pet (on the fella alone: no bedtime or trip out to get in the way)
    { SimCtx c; c.night = false; c.lightOff = false; c.away = false; d.exploreTimer = 1e9f;
      const int left = d.petLeftS;
      g.pet.tick((float)(left - 5), c);
      check(g.pet.petHadEnough() && d.petLeftS > 0, "a few seconds short of the hour: still had enough");
      g.pet.tick(10, c);
      check(!g.pet.petHadEnough() && d.petLeftS == 0 && d.petsUsed == 0, "the hour is up: the petting starts afresh"); }
    run(g, p, 0.5f); g.setScreen(S_MAIN);
    { const float r = d.resent; petTap(); check(g.an_ == AN_PET && d.resent < r - PET_TRUST / 2 && d.petsUsed == 1, "after the hour: petting counts again"); }
    // the TRUST page: every quarter (6.25) lights more dots than the one before, and 100 is four full hearts
    { int prev = -1; bool up = true;
      for (int q = 0; q <= 16; q++) {
        d.resent = 100 - q * 6.25f; g.setScreen(S_METER); g.meterPage_ = 3; run(g, p, 0.1f);
        int n = 0; for (int y = 15; y < 21; y++) for (int x = 3; x < 3 + 4 * 9; x++) if (g.dots()[y * MW + x] == SH_INK) n++;
        if (n <= prev) { up = false; printf("    %d quarters: %d dots (%d before)\n", q, n, prev); }
        prev = n;
      }
      check(up && prev == 4 * 27, "TRUST hearts fill by quarters, up to four full hearts"); }
    g.setScreen(S_MAIN);
  }
  // Woken in the night: WAKE UP? first; 6, then 8 more each time (6, 14, 22...), never past 85 lost from wake-ups;
  // no trust back from play or petting while they're up; after 3 the clock blinks 12:00; the broken night makes them
  // sick; the next morning CLOCK? asks, and setting the clock gives the night's trust back (once a fella); a joke.
  void nightWake() {
    printf("night wake-ups\n");
    SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
    PetData& d = g.pet.d; d.digestTimer = 1e6f; d.exploreTimer = 1e9f; d.droppings = 0; d.floorMess = 0; d.giftOnFloor = 0;
    d.hunger = 80; d.fun = 80; d.health = 100; d.resent = 10; g.sv.eq[2] = 1;   // (auto off: never)
    d.pad2 |= 0x1000; g.chatTip_ = false; g.chatReady_ = false;   // (the Settings tip already read: the call icon is free for the joke)
    p.setClock(23, 0); g.setLight(true); run(g, p, 3.0f);
    check(g.pet.sleeping && g.bedtimeAsleep(), "23:00: asleep for the night");
    auto ico = [&](int ic) { tapIcon(g, p, ic); run(g, p, 0.3f); };
    auto yes = [&]() { tapDot(g, p, 10, 23); step(g, p); };
    // hungry: they wake for a meal, free
    d.hunger = 30; ico(IC_FEED);
    check(g.scr == S_ANIM && g.anim() == AN_EAT_MEAL && g.sv.nightWakes == 0 && fabsf(d.resent - 10) < 0.1f, "hungry in the night: a meal, no question, no cost");
    run(g, p, g.eatSecs() + 2.0f); g.setScreen(S_MAIN); run(g, p, 1.0f); d.hunger = 80;
    check(g.pet.sleeping, "...and straight back to sleep");
    // not hungry: asks first
    ico(IC_FEED);
    check(g.scr == S_WAKE, "Feed, not hungry: WAKE UP? asks first");
    tapDot(g, p, 30, 23); run(g, p, 0.2f);
    check(g.scr == S_MAIN && g.pet.sleeping && fabsf(d.resent - 10) < 0.1f && g.sv.nightWakes == 0, "NO: they sleep on, nothing lost");
    ico(IC_FEED); yes();
    check(g.anim() == AN_WOKEN && !g.pet.sleeping && fabsf(d.resent - 16) < 0.1f && g.sv.nightWakes == 1, "YES: up, a broken heart, 6 trust lost");
    run(g, p, WOKEN_SECS + 0.2f);
    check(g.anim() == AN_EAT_MEAL, "...then the meal they were woken for");
    run(g, p, g.eatSecs() + 1.0f); run(g, p, WAKE_UP_SECS + 2.0f);
    check(g.pet.sleeping && !g.pet.upLate, "fed and left alone: back to sleep");
    // 2nd: Play, 14 more; kept up in the menu; no trust back from play or petting
    ico(IC_PLAY); yes();
    check(fabsf(d.resent - 30) < 0.1f && g.sv.nightWakes == 2, "the 2nd wake-up of the night: 14 more");
    run(g, p, WOKEN_SECS + 0.2f);
    check(g.scr == S_MENU, "...then the Play menu");
    run(g, p, 12.0f);
    check(!g.pet.sleeping, "they stay up while you're in the menu");
    { const float r = d.resent; g.pet.exercise(30, 0, 6); const bool cuddle = g.pet.petOnce();
      check(cuddle && d.resent >= r - 0.01f && d.petsUsed == 0, "up in the night: a game and a cuddle win no trust back"); }
    g.setScreen(S_MAIN); run(g, p, WAKE_UP_SECS + 2.0f);
    check(g.pet.sleeping && !g.vcrClock(), "back to sleep; two wake-ups: the clock still tells the time");
    // 3rd: 22 more, and the clock blinks 12:00
    ico(IC_PLAY); yes();
    check(fabsf(d.resent - 52) < 0.2f && g.sv.nightWakes == 3 && g.sv.wakeLoss == 42 && g.vcrClock(), "the 3rd: 22 more (42 in all), and the clock blinks 12:00");
    run(g, p, WOKEN_SECS + 0.2f); g.setScreen(S_MAIN);
    // 4th and 5th: 30, then stopped at 85
    g.nightWake(); run(g, p, WOKEN_SECS + 0.2f); g.nightWake(); run(g, p, WOKEN_SECS + 0.2f); g.setScreen(S_MAIN);
    check(fabsf(d.resent - 85) < 0.2f && g.sv.nightWakes == 5 && g.sv.wakeLoss == 75, "wake-ups alone stop at 85 lost (30, then 3 of 38)");
    // on to the morning
    g.simulate(10 * 3600, false); run(g, p, 1.0f);
    check(!isNightNow(g) && g.sv.nightWakes == 0 && (g.sv.nightFlags & NF_CLOCK_ASK) && !g.vcrClock(), "morning: CLOCK? is asked, the clock is back");
    check(d.sick[SICK_LIGHT] > 0, "a broken night (5 wake-ups): they wake up sick");
    check(g.morningJoke_, "...and have a joke about it waiting");
    while (g.pet.sick()) g.pet.vetVisit();
    g.setScreen(S_MAIN); run(g, p, 0.3f);
    check(g.callReason() == CR_CLOCK, "well again: the call icon asks CLOCK? (before UPSET)");
    ico(IC_CALL);
    check(g.scr == S_SETUP_CLOCK && g.clockFromCall_, "CLOCK?: the clock page, with CANCEL");
    tap(g, p, 55, 195); run(g, p, 0.3f);
    check(g.scr == S_MAIN && (g.sv.nightFlags & NF_CLOCK_ASK), "CANCEL: home, still asking");
    { const float r0 = d.resent, want = r0 - 75 < 0 ? 0 : r0 - 75;
      ico(IC_CALL); tap(g, p, 129, 195); run(g, p, 0.3f);
      check(g.scr == S_MAIN && fabsf(d.resent - want) < 0.2f && (g.sv.nightFlags & NF_FORGIVEN) && !(g.sv.nightFlags & NF_CLOCK_ASK) && g.sv.wakeLoss == 0,
            "the clock set: the night's 75 trust given back"); }
    run(g, p, 1.0f);
    check(g.callReason() == CR_NONE && g.chatReady_, "then the joke lights the call icon");
    ico(IC_CALL);
    check(!g.morningJoke_ && g.longMsg_ && (strstr(g.longMsg_, "CLOCK") || strstr(g.longMsg_, "SLEPT")), "...about the night");
    // forgiven once a fella: the next night of 3 doesn't ask
    g.sv.nightWakes = 3; run(g, p, 1.1f);   // (the sim steps once a game second: 0.3 s could pass without one)
    check(g.sv.nightWakes == 0 && !(g.sv.nightFlags & NF_CLOCK_ASK) && g.sv.wakeLoss == 0, "forgiven once: the next bad night doesn't ask again");
    // a nap in the day: Play still says ZZZ
    g.pet.nap = TEST_NAP_SECS; run(g, p, 1.0f); ico(IC_PLAY);
    check(g.pet.sleeping && g.scr == S_MAIN && !strcmp(g.msg_, "ZZZ"), "a nap in the day: ZZZ (no question)");
    g.pet.nap = 0;
  }
  static bool isNightNow(const Game& g) { return g.isNight(g.hour, g.minute); }
  void sounds() {
    printf("sounds\n");
    // every sound renders: finite, audible, not clipping hard, the length the table says, at both rates
    { int bad = 0;
      for (int sr : {16000, 32000}) for (int s = 0; s < SND_COUNT; s++) {
        SynthVoice v; v.start((Sound)s, sr, 99u + s);
        int n = 0; double pk = 0, e = 0; bool nan = false;
        while (!v.done() && n < sr * 4) { const float x = v.next(); if (!(x == x)) nan = true; if (fabsf(x) > pk) pk = fabsf(x); e += x * x; n++; }
        const double ms = n * 1000.0 / sr, rms = sqrt(e / (n ? n : 1));
        if (nan || pk < 0.15 || pk > 1.6 || rms < 0.03 || fabs(ms - synthMillis((Sound)s)) > 3 || ms > (s >= SND_TITLE1 && s <= SND_TITLE8 ? 2600 : 1700)) { bad++; printf("    sound %d at %d Hz: %.0f ms, peak %.2f, rms %.3f%s\n", s, sr, ms, pk, rms, nan ? " NaN" : ""); }
      }
      check(!bad, "every sound renders cleanly at 16 kHz (device) and 32 kHz (web)"); }
    // petting: every look has a noise of its own (a pet sound, none shared)
    { bool own = true;
      for (int a = F_BABY; a < F_COUNT; a++) { const Sound sa = Game::petSound(a);
        if (sa != SND_PET && (sa < SND_PET_BLOBBERT || sa > SND_PET_ALIEN_CAT)) own = false;
        for (int b = a + 1; b < F_COUNT; b++) if (Game::petSound(b) == sa) { own = false; printf("    %s and %s share a pet sound\n", Game::lookName(a), Game::lookName(b)); } }
      check(own, "every look has its own pet sound"); }
    // meals and trips to the box: every look's sounds are its own (no other look plays them, and none are the game's)
    { std::vector<int> owner(SND_COUNT, 0); bool own = true;
      auto claim = [&](int f, Sound s) { if (s == SND_BEAM) return; if (s <= SND_TITLE8 || (owner[s] && owner[s] != f)) { own = false; printf("    %s: sound %d is not its own\n", Game::lookName(f), (int)s); } owner[s] = f; };
      SimPlat q; Game h(&q); h.begin(); grown(h, q, CHILD_END + 60, Game::packLooks(1, 1, 0));
      for (int f = F_BABY; f < F_COUNT; f++) {
        pottyfx::Cue pc[64]; const int np = pottyfx::cues(f, 3, 0, pc, 64);
        if (!np || np >= 64) { own = false; printf("    %s: %d potty cues\n", Game::lookName(f), np); }
        for (int i = 0; i < np; i++) claim(f, pc[i].s);
        if (f == F_BABY) { claim(f, SND_E_BLOB_GULP); claim(f, SND_E_BLOB_DIGEST); claim(f, SND_E_BLOB_YUM); continue; }
        if (!setLook(h, (Form)f)) continue;
        const int r = h.eatRoutine(); int ne = 0; const eatfx::Cue* ec = eatfx::cues(r, ne);
        if (!r || !ne) { own = false; printf("    %s: no meal sounds\n", Game::lookName(f)); continue; }
        for (int i = 0; i < ne; i++) { claim(f, ec[i].s); if (ec[i].t >= eatfx::duration(r)) { own = false; printf("    %s: a meal sound after the meal\n", Game::lookName(f)); } }
        claim(f, eatfx::yum(r));
      }
      check(own, "every look's meal and trip to the box have sounds of their own"); }
    // YEET: a set per stage, the secret looks one each
    { bool ok = true; const int looks[] = {F_BABY, F_S0, F_TN_BEAN, F_S1C, F_BB_BLOBBERT, F_BB_BALLBOI, F_BB_ALIEN};
      for (int a = 0; a < 7; a++) for (int b = a + 1; b < 7; b++) for (int k = 0; k < Game::YS_PUFF; k++) if (Game::yeetSound(looks[a], k) == Game::yeetSound(looks[b], k)) ok = false;
      check(ok && Game::yeetSound(F_S0C, Game::YS_LAUNCH) == Game::yeetSound(F_S0, Game::YS_LAUNCH), "YEET: a set of sounds per stage, and one for each secret look"); }
    // the secret looks' voices
    { SimPlat q; Game h(&q); h.begin(); grown(h, q, CHILD_END + 60, Game::packLooks(1, 1, 0)); h.sv.volume = 2;
      bool ok = true; int tried = 0;
      for (int f = F_BB_BLOBBERT; f < F_COUNT; f++) { if (!setLook(h, (Form)f)) continue; tried++;
        for (Sound s : {SND_COO_SOFT, SND_COO, SND_YAWN, SND_SAD, SND_GRUMBLE, SND_SICK}) { const int n = q.soundCount[s]; h.sound(s); if (q.soundCount[s] != n) ok = false; }
        const int n = q.soundCount[SND_MENU]; h.sound(SND_MENU); if (q.soundCount[SND_MENU] != n + 1) ok = false; }
      check(ok && tried == 3, "the secret looks have voices of their own (menus sound as ever)"); }
    SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
    PetData& d = g.pet.d; d.digestTimer = 1e6f; d.droppings = 0; d.floorMess = 0; d.giftOnFloor = 0; g.sv.volume = 2;
    auto snap = [&](int* c) { memcpy(c, p.soundCount, sizeof p.soundCount); };
    auto total = [&](const int* c) { int n = 0; for (int i = 0; i < SND_COUNT; i++) n += p.soundCount[i] - c[i]; return n; };
    auto got = [&](const int* c, Sound s) { return p.soundCount[s] - c[s]; };
    int c[SND_COUNT];
    g.blobX_ = g.blobTx_ = 0; run(g, p, 0.3f);
    snap(c); tapDot(g, p, 34, 3); run(g, p, 0.2f);
    check(got(c, SND_TAP) == 1 && total(c) == 1, "a tap on an empty spot: one tap bloop");
    snap(c); tapIcon(g, p, IC_PLAY); run(g, p, 0.2f);
    check(got(c, SND_MENU) == 1 && total(c) == 1, "opening the Play menu: the menu sound alone (no tap under it)");
    snap(c); tapIcon(g, p, IC_PLAY); run(g, p, 0.2f);
    check(got(c, SND_BACK) == 1 && total(c) == 1, "backing out: the back sound");
    snap(c); tapIcon(g, p, IC_METER); run(g, p, 0.2f); tapDot(g, p, 20, 14); run(g, p, 0.2f);
    check(got(c, SND_MENU) == 1 && got(c, SND_PAGE) == 1 && total(c) == 2, "the Meter: opens, then a page flip");
    g.setScreen(S_MAIN); run(g, p, 0.2f);
    snap(c); tapIcon(g, p, IC_LIGHT); run(g, p, 0.2f); tapIcon(g, p, IC_LIGHT); run(g, p, 0.2f);
    check(got(c, SND_LIGHT_OFF) == 1 && got(c, SND_LIGHT_ON) == 1, "the light: one sound off, another on");
    g.pet.sleeping = false; run(g, p, 0.5f); g.setScreen(S_MAIN);
    { snap(c); d.hunger = 100; const float ch = d.chonk; tapIcon(g, p, IC_FEED); run(g, p, 12.0f);
      check(got(c, SND_SCOOP) == 1 && got(c, SND_NOPE) == 0 && d.chonk > ch + 4, "full up: they eat it anyway, and it's overfeeding"); }
    { bool o; d.hunger = METER_FULL - 0.01f; g.pet.feed(FOOD_FISH, o); const bool under = !o;
      d.hunger = METER_FULL; g.pet.feed(FOOD_FISH, o);
      check(under && o, "overfeeding starts exactly at four full hunger hearts"); }
    g.setScreen(S_MAIN); d.hunger = 30; snap(c); tapIcon(g, p, IC_FEED); run(g, p, 12.0f);
    { int ate = 0; if (const int r = g.eatRoutine()) { int n = 0; const eatfx::Cue* cs = eatfx::cues(r, n); for (int i = 0; i < n; i++) ate += got(c, cs[i].s); } else ate = got(c, SND_E_BLOB_GULP);
      check(got(c, SND_SCOOP) == 1 && ate >= 1, "a meal: served, then eating sounds"); }
    g.setScreen(S_MAIN); snap(c); tapIcon(g, p, IC_MEDS); run(g, p, 2.0f);
    check(got(c, SND_NOPE) == 1, "medicine when well: the refusal sound");
    g.setScreen(S_MAIN); g.pet.getSick(SICK_HUNGER); d.hunger = 80; snap(c); tapIcon(g, p, IC_MEDS); run(g, p, MEDS_SECS + 0.5f);
    check(got(c, SND_MEDS) == 1 && got(c, SND_SPARKLE) == 1 && got(c, SND_WIN) == 1, "medicine when sick: the dose, the sparkle, better");
    g.setScreen(S_MAIN); run(g, p, 3.0f); g.petCd_ = 0; g.blobX_ = g.blobTx_ = 10; run(g, p, 0.1f);
    snap(c); tapDot(g, p, (int)g.blobX_ + 3, FLOOR_ROW - 2); run(g, p, 0.3f);
    check(got(c, Game::petSound(g.form())) == 1 && total(c) == 1, "petting them: their own happy noise");
    run(g, p, 3.0f); g.setScreen(S_MAIN);
    snap(c); tapIcon(g, p, IC_LOCK); run(g, p, 0.3f); tapDot(g, p, 10, 23); run(g, p, 3.0f);
    check(got(c, SND_MENU) == 1 && got(c, SND_LOCK) == 1, "locking: the question, then the padlock clunk");
    run(g, p, 2.0f); snap(c); tapIcon(g, p, IC_LOCK); run(g, p, 0.3f); tapDot(g, p, 10, 23); run(g, p, 3.0f);
    check(got(c, SND_UNLOCK) == 1, "unlocking: the padlock springs open");
    run(g, p, 2.0f); g.setScreen(S_MAIN);
    snap(c); tapIcon(g, p, IC_LITTER); run(g, p, 0.3f);
    check(got(c, SND_PAGE) == 1, "nothing to clean: a little all-clean sound");
    run(g, p, 2.0f); d.droppings = 2; run(g, p, 0.3f); snap(c); tapIcon(g, p, IC_LITTER); run(g, p, 0.2f); scrubSolve(g, p); run(g, p, 2.6f);
    check(got(c, SND_SCRUB) >= 3 && got(c, SND_BUBBLE) == 2 && got(c, SND_SPARKLE) == 1, "scrubbing: wet rubs, a pop per poop, the sparkle at the end");
    g.setScreen(S_MAIN); g.pottyPending_ = 1; g.pottyN_ = 1; d.droppings = 1; snap(c); run(g, p, 10.0f);
    check(g.scr == S_MAIN && got(c, pottyfx::plop((int)g.form())) >= 1, "going potty: the look's own trip to the box, with a plop");
    d.droppings = 0; g.setScreen(S_MAIN); run(g, p, 0.3f);
    snap(c); g.startYeet(); g.yt_.phase = 1; run(g, p, 0.1f);
    g.yeetLaunch(-0.8f * Game::YEET_PULL, 0.5f * Game::YEET_PULL);
    for (int t = 0; t < 30 * 30 && g.yt_.phase < 4; t++) step(g, p);
    const Sound yl = Game::yeetSound(g.form(), Game::YS_LAUNCH), ys = Game::yeetSound(g.form(), Game::YS_SPLAT);
    if (getenv("DBGS")) printf("   whoosh %d splat %d phase %d\n", got(c, yl), got(c, ys), g.yt_.phase);
    check(got(c, yl) == 1 && got(c, ys) == 1, "YEET: a whoosh off the sling, one splat where they land");
    // volume off: silence
    g.setScreen(S_MAIN); g.sv.volume = 0; snap(c); tapIcon(g, p, IC_PLAY); run(g, p, 0.3f); tapDot(g, p, 10, 4); run(g, p, 1.0f);
    check(total(c) == 0, "sound off: nothing plays");
  }
  void box() {
    printf("litter box on the home screen\n");
    SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
    PetData& d = g.pet.d; d.digestTimer = 1e6f; d.droppings = 0; d.floorMess = 0;
    auto wall = [&]() { return g.dots()[(FLOOR_ROW - 2) * MW + BOX_X + BOX_W - 1] == SH_INK && g.dots()[FLOOR_ROW * MW + BOX_X + 5] == SH_INK; };
    g.blobX_ = g.blobTx_ = 0; run(g, p, 0.3f);
    check(!wall(), "no poop waiting: no box on screen");
    d.droppings = 2; run(g, p, 0.3f);
    check(wall(), "poop waiting: the box is out (bottom right)");
    tapDot(g, p, BOX_X + 5, FLOOR_ROW - 2); run(g, p, 0.2f);
    check(g.scr == S_SCRUB, "tapping the box opens the scrub");
    scrubSolve(g, p); run(g, p, 2.6f);
    if (!(g.scr == S_MAIN && !d.droppings && !wall())) printf("   (scr %d drop %d wall %d an %d)\n", (int)g.scr, (int)d.droppings, (int)wall(), (int)g.an_);
    check(g.scr == S_MAIN && !d.droppings && !wall(), "scrubbed clean: the box is put away");
    // using it: the box comes out, they walk over, and step back off it
    g.pottyPending_ = 1; d.droppings = 1; step(g, p);
    bool sawBoxEarly = false, overBox = false;
    for (int i = 0; i < 30 * 12 && g.scr == S_ANIM; i++) { step(g, p); if (g.anT_ < 0.4f && wall()) sawBoxEarly = true; if (g.anT_ > 1.0f && g.anT_ < 2.0f) overBox = true; }
    check(g.scr == S_MAIN && sawBoxEarly && overBox, "going potty: the box is out while they use it");
    {   // every look's own trip (pottyfx): 1-3 poops, from near and far: it ends, the poops land, a plop for each
      int badTrip = 0, ran = 0;
      for (int f = F_BABY; f < F_COUNT; f++) {
        if (!setLook(g, (Form)f)) continue;
        for (int n = 1; n <= 3; n++) for (int x0 : {0, 14}) {
          g.scr = S_MAIN; g.an_ = AN_NONE; g.pet.sleeping = false; d.exploring = 0; d.floorMess = 0; d.hunger = d.fun = 80; d.digestTimer = 1e6f;
          d.droppings = (uint8_t)n; g.blobX_ = g.blobTx_ = (float)x0; g.pottyPending_ = 1; g.pottyN_ = n;
          const Sound plop = pottyfx::plop(f); const int plops0 = p.soundCount[plop];
          int frames = 0; step(g, p);
          const bool started = g.an_ == AN_POTTY;
          while (g.an_ == AN_POTTY && frames < 30 * 15) { step(g, p); frames++; }
          const int plops = p.soundCount[plop] - plops0;
          ran++;
          if (!started || g.an_ == AN_POTTY || plops < n || d.droppings != (f == F_S1C ? 0 : n)) {   /* (Dapper flushes: his box is left empty) */ badTrip++; printf("    look %d, %d poops, from x %d: started %d frames %d plops %d droppings %d\n", f, n, x0, (int)started, frames, plops, (int)d.droppings); }
        }
      }
      check(!badTrip && ran > 100, "every look's trip to the box runs to the end, with a plop for every poop (and Dapper flushes them away)");
    }
    int bad = 0;
    for (int f = F_BABY; f < F_COUNT; f++) {
      if (f == F_BB_BLOBBERT || f == F_BB_BALLBOI) continue;   // (the two giants nearly fill the screen: they lean on the box)
      if (!setLook(g, (Form)f)) continue;
      g.scr = S_MAIN; g.an_ = AN_NONE; g.pet.sleeping = false; d.exploring = 0; d.droppings = 3; d.floorMess = 0; d.hunger = d.fun = 80;
      g.idleSec = 0; run(g, p, 3.0f); g.scr = S_MAIN; g.an_ = AN_NONE;
      int idle, alt, sl; g.blobSprite((Form)f, idle, alt, sl);
      for (int i = 0; i < 30 * 25; i++) { g.idleSec = 0; step(g, p); d.droppings = 3; if (g.scr == S_MAIN && (int)g.blobX() + spriteW(idle) > BOX_X) { bad++; printf("    look %d stands on the box (x %d w %d)\n", f, (int)g.blobX(), spriteW(idle)); break; } }
    }
    check(!bad, "no look ever stands on the box");
  }
  void timeout() {
    printf("games left alone\n");
    const int acts[] = {5, 11, 12, 13, 14, 2};
    const char* nm[] = {"dodge", "run", "orbit", "poop up", "yeet", "scrub"};
    for (int k = 0; k < 6; k++) {
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      g.pet.d.droppings = 3;
      g.pet.d.digestTimer = 1e6f;   /* (no potty trip in the middle of the wait) */ g.debugAct(acts[k]); run(g, p, 0.3f);
      if (k < 5) skipCard(g, p);   // (playing: past the how-to card)
      const Screen s0 = g.scr;
      run(g, p, 20); for (int i = 0; i < 45; i++) step(g, p, true, 92, 4); step(g, p);   // a touch (held: not a tap) at 20 s keeps it
      run(g, p, 25);
      const bool kept = g.scr == s0;
      run(g, p, 6);
      if (getenv("DBG")) printf("    s0 %d kept %d now %d\n", (int)s0, kept, (int)g.scr);
      char b[80]; snprintf(b, sizeof b, "%-8s: home after 30 s untouched (kept while touched)", nm[k]);
      check(s0 != S_MAIN && kept && g.scr == S_MAIN, b);
    }
    // the how-to card: dimmed once Auto off's time has gone by untouched, home CARD_HOME_SECS later; Auto off Never: it stays
    for (int k = 0; k < 5; k++) {
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      g.pet.d.digestTimer = 1e6f; g.sv.eq[2] = 3;   // Auto off 30 s
      g.debugAct(acts[k]); run(g, p, 0.3f);
      const Screen s0 = g.scr; const bool card0 = g.onGameCard();
      run(g, p, 29.0f); const bool up = g.scr == s0 && g.onGameCard(); const uint8_t lit = g.bright_;
      run(g, p, 1.5f); const bool dim = g.scr == s0 && g.bright_ < lit;
      run(g, p, CARD_HOME_SECS);
      char b[90]; snprintf(b, sizeof b, "%-8s: card bright 30 s, dims, home 5 s later (Auto off 30 s)", nm[k]);
      check(card0 && up && dim && g.scr == S_MAIN, b);
      g.sv.eq[2] = 1; g.debugAct(acts[k]); run(g, p, 0.3f);   // Auto off Never
      const uint8_t lit2 = g.bright_; run(g, p, 300.0f);
      snprintf(b, sizeof b, "%-8s: card stays up and bright for good (Auto off Never)", nm[k]);
      check(g.scr == s0 && g.onGameCard() && g.bright_ == lit2, b);
      if (getenv("DBG")) printf("    card0 %d up %d lit %d dim %d scr %d\n", card0, up, lit, dim, (int)g.scr);
    }
  }
  void scrub() {
    printf("scrub\n");
    float minMul = 99, maxMul = 0, tFew = 0, tMid = 0, tMany = 0; int shapesSeen = 0, bad = 0, nFew = 0, nMid = 0, nMany = 0;
    for (int seed = 0; seed < 40; seed++) {
      const int mess = 1 + seed % (BOX_MAX + 4);
      SimPlat p; p.ms = 1000 + seed * 7717; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      g.pet.rng = 4243u * (seed + 1);
      g.pet.d.droppings = (uint8_t)(mess > BOX_MAX ? BOX_MAX : mess); g.pet.d.floorMess = (uint8_t)(mess > BOX_MAX ? mess - BOX_MAX : 0); g.pet.d.digestTimer = 1e6f;
      tapIcon(g, p, IC_LITTER); run(g, p, 0.1f);
      const float need = g.sc_.need, base = g.sc_.base, mul = need / base;
      for (int i = 0; i < g.sc_.np; i++) { shapesSeen |= 1 << g.sc_.poo[i].shape; const auto& q = g.sc_.poo[i]; if (q.x < 0 || q.y < 0 || q.x >= MW || q.y >= MH) bad++; }
      if (mul < minMul) minMul = mul;
      if (mul > maxMul) maxMul = mul;
      const float easy = base / 108.0f;   // all easy, scrubbing briskly
      const float t = scrubSolve(g, p);
      run(g, p, 2.5f);
      if (g.sc_.np != mess) bad++;   // every poop they've done is there to scrub
      (mess <= 2 ? tFew : mess >= 10 ? tMany : tMid) += t; (mess <= 2 ? nFew : mess >= 10 ? nMany : nMid)++;
      if (seed < BOX_MAX + 4) printf("    %2d mess: %.1fx the rubbing (all easy: %.1f s) -> clean in %.1f s\n", mess, mul, easy, t);
      if (easy < 1.7f || easy > 17.5f || mul < 1.0f || mul > 2.0f || t > easy * mul * 1.35f + 0.5f || g.scr != S_MAIN || g.pet.d.droppings || g.pet.d.floorMess) bad++;
    }
    check(!bad, "40 boards (1 to 16 poops): all there, cleaned, all easy takes 2 s for one and 17 s for 16, never more than 2x that");
    { char c[110]; snprintf(c, sizeof c, "more poop is more scrubbing: %.1f s for 1-2, %.1f s for 3-9, %.1f s for 10 and up", tFew / nFew, tMid / nMid, tMany / nMany);
      check(tMany / nMany > 3 * tFew / nFew && tMid / nMid > tFew / nFew && tMany / nMany < 35, c); }
    char b[90]; snprintf(b, sizeof b, "it varies: %.1fx to %.1fx the rubbing, %d poop shapes seen", minMul, maxMul, __builtin_popcount(shapesSeen));
    check(maxMul - minMul > 0.3f && __builtin_popcount(shapesSeen) == 4, b);
  }
  void yeetThings() {   // one thing out there at a time: the clouds float them, the rock is solid where it's drawn, a bird's back bounces them
    printf("yeet: clouds, the rock and birds\n");
    enum { ROCK = 1, BIRD = 2, CLOUD = 3 };   // (ObKind, yeet.cpp)
    const struct { float age; uint8_t looks; } st[5] = {{600, 0}, {BABY_END + 60, 1}, {CHILD_END + 60, Game::packLooks(1, 1, 0)}, {TEEN_END + 60, 37}, {AGE_BLORBUS + 60, 37}};
    bool slowed = false, hung = false, dropped = false, rose = false, low = false, floats = false, inside = false, never = false, cost = false;
    bool birdTop = true, birdBurst = true, birdUnder = true, birdSide = true, birdCloud = true, birdEdge = true;
    for (int s = 0; s < 5; s++) {
      SimPlat p; Game g(&p); g.begin(); grown(g, p, st[s].age, st[s].looks);
      if (s == 4) g.evoSetChoice(4, 1);
      const float hh = spriteH(g.gameSprite()) * 0.5f, hw = spriteW(g.gameSprite()) * 0.5f, GYs = GAME_MH - 1;
      auto put = [&](int kind, float ox, float oy, float x, float y, float vx, float vy) {
        g.startYeet(); g.yt_.phase = 1; g.yeetLaunch(-5, 0);
        for (auto& o : g.yt_.ob) o.on = false;
        g.yt_.nextOb = 1e9f; g.yt_.camX = ox - 20;
        g.yt_.ob[0] = {ox, oy, (uint8_t)kind, true, 0};
        g.yt_.x = x; g.yt_.y = y; g.yt_.vx = vx; g.yt_.vy = vy;
      };
      for (int k = 0; k < 4; k++) {   // falling into a cloud, fast or slow or going backwards
        const float vx0[4] = {60, 25, 0, -12}, cy = GYs - 40;
        put(CLOUD, 200, cy, 200 - (k < 2 ? hw : 0), cy - hh + 1, vx0[k], 40);
        float out = -1, vxOut = 0, vyOut = 0;
        for (int i = 0; i < 150 && out < 0; i++) {
          g.yeetStep(1 / 30.0f);
          if (g.yt_.x - hw > 208 || g.yt_.x + hw < 200 || g.yt_.y - hh > cy + 4) { out = i / 30.0f; vxOut = g.yt_.vx; vyOut = g.yt_.vy; }
        }
        if (getenv("DBGC")) printf("    stage %d from vx %.0f: out after %.2f s, vx %.1f vy %.1f y %+.1f\n", s, vx0[k], out, vxOut, vyOut, g.yt_.y - (cy - hh + 1));
        if (vxOut < vx0[k] * 0.97f) slowed = true;
        if (out < 0 || out > 3) hung = true;
        if (vyOut > 12) dropped = true;
      }
      put(CLOUD, 200, GYs - 40, 202, GYs - 38, 30, -50); g.yeetStep(1 / 30.0f); const float up = g.yt_.vy;
      g.yt_.ob[0].on = false; g.yt_.x = 202; g.yt_.y = GYs - 38; g.yt_.vy = -50; g.yeetStep(1 / 30.0f);
      if (fabsf(up - g.yt_.vy) > 0.01f) rose = true;
      put(CLOUD, 200, GYs - hh * 2 - 2, 190, GYs - hh, 8, 0);   // rolling along under a low one: they still stop
      for (int i = 0; i < 300 && g.yt_.phase == 2; i++) g.yeetStep(1 / 30.0f);
      if (g.yt_.phase != 3 || g.yt_.t > 5) low = true;
      // the same fall to the end, with the cloud and without: it never costs them distance (bounces included)
      for (int up = 6; up <= 34; up += 7) for (int vx = 10; vx <= 70; vx += 20) for (int vy = 10; vy <= 70; vy += 20) for (int side = 0; side < 2; side++) {
        const float cy = GYs - 4 - up, y = side ? cy + 2 : cy - hh;
        if (y + hh > GYs - 1) continue;
        float end[2];
        for (int c = 0; c < 2; c++) {
          put(CLOUD, 200, cy, side ? 200 - hw : 204, y, vx, vy); g.yt_.ob[0].on = c == 1;
          for (int i = 0; i < 900 && g.yt_.phase == 2; i++) g.yeetStep(1 / 30.0f);
          end[c] = g.yt_.x;
        }
        if (end[1] < end[0] - 2) { cost = true; printf("    stage %d, cloud %d up, vx %d vy %d: %.1f m lost\n", s, up, vx, vy, (end[0] - end[1]) / 2); }
      }
      // the rock: let down onto every part of it, they stand on what's drawn under them
      const Sprite& rk = SPRITES[SPR_Y_ROCK];
      for (int off = 1 - (int)(2 * hw); off < rk.w; off++) {
        const float left = 200 + off;
        put(ROCK, 200, GYs - rk.h, left + hw, GYs - rk.h - hh - 2, 0, 0);
        for (int i = 0; i < 40; i++) g.yeetStep(1 / 30.0f);
        int top = rk.h;
        for (int c = 0; c < rk.w; c++) if (c >= off && c < off + (int)(2 * hw)) for (int r = 0; r < rk.h; r++) if (rk.px[r * rk.w + c]) { if (r < top) top = r; break; }
        const float gap = (GYs - rk.h + top) - (g.yt_.y + hh);
        if (gap > 0.7f) floats = true;
        if (gap < -0.7f) inside = true;
      }
      put(ROCK, 200, GYs - rk.h, 190 - hw, GYs - hh, 20, 0);   // rolling into it: stopped by its side
      float far = 0; for (int i = 0; i < 60; i++) { g.yeetStep(1 / 30.0f); if (g.yt_.x + hw > far) far = g.yt_.x + hw; }
      if (far > 200.9f) never = true;
      // a bird: come down on its back from 20 dots up, going along at 30, and they bounce off it losing nothing: just as
      // fast along as without it, back up to about where they fell from, the flier's bounce sound, and the bird is gone in
      // feathers (as it is however it's hit)
      {
        auto feathers = [&] { int k = 0; for (const auto& q : g.yt_.pt) if (q.life > 0 && q.k == 10) k++; return k; };   // (TR_FEATHER)
        const float by = GYs - 30, drop = 20;
        const bool heavy = s == 4;
        put(BIRD, 200, by, 200, by - hh - drop, 30, 0); g.yt_.ob[0].on = false;   // first without it: where they pass its height
        float vxCtl[90] = {0}, xAt = 0; int n = -1;
        for (int i = 0; i < 90; i++) { g.yeetStep(1 / 30.0f); vxCtl[i] = g.yt_.vx; if (n < 0 && g.yt_.y + hh >= by + 1) { n = i; xAt = g.yt_.x; } }
        const float bx = xAt - 2.5f + 5.0f * (n + 1) / 30.0f;   // (it flies left at 5 dots/s: there by then)
        put(BIRD, bx, by, 200, by - hh - drop, 30, 0);
        const Sound bs = Game::yeetSound(g.form(), Game::YS_BOUNCE);
        const int was = p.soundCount[bs], tw = p.soundCount[SND_Y_BIRD];
        int at = -1, fe = 0; float vxOut = 0, apex = 1e9f;
        for (int i = 0; i < 90; i++) {
          const float vy0 = g.yt_.vy;
          g.yeetStep(1 / 30.0f);
          if (at < 0 && vy0 > 0 && g.yt_.vy < 0) { at = i; vxOut = g.yt_.vx; fe = feathers(); }
          if (at >= 0) { if (g.yt_.y < apex) apex = g.yt_.y; if (g.yt_.vy > 0) break; }
        }
        const float back = by - (apex + hh);   // how high they went back up off its back
        if (getenv("DBGB")) printf("    stage %d: bounced at step %d (passed it at %d), vx %.2f (%.2f without it), back up %.1f of %.0f, bird %s, %d sounds\n",
                                   s, at, n, vxOut, at >= 0 ? vxCtl[at] : 0, back, drop, g.yt_.ob[0].on ? "on" : "gone", p.soundCount[bs] - was);
        if (n < 0 || at < 0 || fabsf(vxOut - vxCtl[at]) > 0.05f || back < drop * 0.85f) birdTop = false;
        if (g.yt_.ob[0].on || fe < 3 || p.soundCount[bs] - was < 1 || p.soundCount[SND_Y_BIRD] - tw != 1) birdBurst = false;
        // flown into from under it: slowed and knocked down (a Big Blorbus ploughs through, a little slowed)
        put(BIRD, 200, by, 202.5f, by + 3 + hh + 0.6f, 30, -30); int t0 = p.soundCount[SND_Y_BIRD];
        for (int i = 0; i < 3 && g.yt_.ob[0].on; i++) g.yeetStep(1 / 30.0f);
        if (g.yt_.ob[0].on || feathers() < 3 || p.soundCount[SND_Y_BIRD] - t0 != 1 || g.yt_.vx > 30 * (heavy ? 0.95f : 0.6f) || (!heavy && g.yt_.vy <= 0)) birdUnder = false;
        // flown into from the side: the same
        put(BIRD, 200, by, 200 - hw - 0.4f, by + 1.5f, 40, 0); t0 = p.soundCount[SND_Y_BIRD];
        for (int i = 0; i < 3 && g.yt_.ob[0].on; i++) g.yeetStep(1 / 30.0f);
        if (g.yt_.ob[0].on || feathers() < 3 || p.soundCount[SND_Y_BIRD] - t0 != 1 || g.yt_.vx > 40 * (heavy ? 0.95f : 0.6f) || (!heavy && g.yt_.vy <= 0)) birdSide = false;
        // come down on its back after a cloud: the fall the cloud took up comes back in the bounce, as off anything else
        put(BIRD, 200, by, 202.5f, by - hh + 0.45f, 0, 10); g.yt_.cloudE = 30 * 30;   // (just touching its back)
        g.yeetStep(1 / 30.0f);
        if (g.yt_.vy > -28) birdCloud = false;
        // its back is a little forgiving: feet 2 dots into it (of its 3) still bounce them; 2.8 is under it, a knock
        for (int k = 0; k < 2; k++) {
          put(BIRD, 200, by, 202.5f, by + (k ? 2.8f : 2.0f) - hh, 0, 5);
          g.yeetStep(1 / 30.0f);
          if (g.yt_.ob[0].on || (k == 0) != (g.yt_.vy < 0)) birdEdge = false;
        }
      }
    }
    check(!slowed, "a cloud never slows them along");
    check(!cost, "a cloud never costs them distance, whatever its height and however they come into it");
    check(!hung && !dropped, "they float out of it, sinking slowly, and never hang in it");
    check(!rose && !low, "it leaves them be on their way up, and on the ground under it");
    check(!floats && !inside, "the rock: they stand on what's drawn, shoulders too");
    check(!never, "the rock: rolling into it, its side stops them");
    check(birdTop, "a bird's back: they bounce off it, just as fast along and back up to where they fell from");
    check(birdBurst, "a bird's back: the bounce sound, and the bird bursts into feathers (pop! tweet-tweet)");
    check(birdEdge, "a bird's back: feet 2 dots into it still bounce, 2.8 is a knock");
    check(birdUnder && birdSide, "a bird flown into from under it or the side: they're slowed and knocked down, and it bursts into feathers (pop! tweet-tweet)");
    check(birdCloud, "a bird's back after a cloud: the fall the cloud took up comes back in the bounce");
  }
  void yeet() {
    printf("yeet\n");
    { // the whole flow, by touch
      SimPlat p; Game g(&p); g.begin(); grown(g, p, TEEN_END + 60, 37);
      g.sv.yeetBest = 0; g.pet.d.fun = 30; 
      tapIcon(g, p, IC_PLAY); run(g, p, 0.2f); tapDot(g, p, 10, 20); run(g, p, 0.2f);
      check(g.scr == S_YEET && g.yt_.phase == 0, "YEET from the Play menu: the card first");
      bool clear = true; for (int i = 0; i < 10; i++) if (g.yt_.ob[i].on && g.yt_.ob[i].x < MW) clear = false;
      run(g, p, 0.5f); tapDot(g, p, 20, 14); run(g, p, 0.2f);
      check(g.yt_.phase == 1, "a tap: the sling");
      // press, drag back and down-left ~20 mm, let go
      step(g, p, true, MX + 100, MY + 50);
      for (int i = 1; i <= 15; i++) step(g, p, true, MX + 100 - i * 8, MY + 50 + i * 5);
      check(g.yt_.pullX < -6.0f, "dragging back pulls the band");
      step(g, p); run(g, p, 0.1f);
      check(g.yt_.phase == 2, "let go: they fly");
      for (int i = 0; i < 10; i++) if (g.yt_.ob[i].on && g.yt_.ob[i].x < MW) clear = false;
      check(clear, "nothing out there is on screen before the launch");
      for (int i = 0; i < 30 * 40 && g.yt_.phase < 4; i++) step(g, p);
      check(g.yt_.phase == 4, "they land, then the score");
      check(g.sv.yeetBest == g.yt_.meters && g.yt_.meters > 0, "the best is saved");
      check(g.pet.d.fun > 30 || g.yt_.hearts == 0, "fun goes up");
      run(g, p, 0.7f); gameBack(g, p); run(g, p, 0.2f);
      check(g.scr == S_MAIN || (g.scr == S_ANIM && g.anim() == AN_POTTY), "BACK leaves the score");   // (home, or off to the box from there if a trip was waiting)
      // a tiny pull just snaps back
      g.startYeet(); run(g, p, 0.4f); tapDot(g, p, 20, 14); run(g, p, 0.3f);
      step(g, p, true, MX + 100, MY + 50); step(g, p, true, MX + 96, MY + 50); step(g, p); run(g, p, 0.2f);
      check(g.yt_.phase == 1, "a tiny pull doesn't launch");
    }
    // the physics by stage: plenty of shots each, at random angles
    const struct { const char* nm; float age; uint8_t looks; } st[5] = {{"Lil Blob", 600, 0}, {"Lil Blub", BABY_END + 60, 1}, {"Lil Blunkus", CHILD_END + 60, Game::packLooks(1, 1, 0)}, {"Lil Fella", TEEN_END + 60, 37}, {"Big Blorbus", AGE_BLORBUS + 60, 37}};
    for (int s = 0; s < 5; s++) {
      SimPlat p; Game g(&p); g.begin(); grown(g, p, st[s].age, st[s].looks);
      if (s == 4) { g.evoSetChoice(4, 1); }
      if (stageOfForm(g.form()) != s) { printf("    (stage %d: got look %d, stage %d)\n", s, (int)g.form(), stageOfForm(g.form())); }
      std::vector<int> ms; float worstT = 0; bool sane = true; int stuck = 0;
      for (int i = 0; i < 300; i++) {
        g.pet.rng = 1234567u + i * 2654435761u;
        const float a = (10 + (i * 37) % 60) * 3.14159f / 180.0f;   // 10..70 degrees up
        float secs = 0;
        const int m = yeetOnce(g, p, -cosf(a) * Game::YEET_PULL, sinf(a) * Game::YEET_PULL, &secs, &sane);
        if (m < 0) stuck++; else ms.push_back(m);
        if (secs > 15.0f && getenv("DBGY")) { printf("      long: %.1f s, x %.0f y %.0f vx %.1f vy %.1f ground %d mud %d | near:", secs, g.yt_.x, g.yt_.y, g.yt_.vx, g.yt_.vy, g.yt_.onGround, g.yt_.inMud);
          for (int o = 0; o < 10; o++) if (g.yt_.ob[o].on && fabsf(g.yt_.ob[o].x - g.yt_.x) < 20) printf(" k%d@%.0f,%.0f", g.yt_.ob[o].kind, g.yt_.ob[o].x - g.yt_.x, g.yt_.ob[o].y); printf("\n"); }
        if (secs > worstT) worstT = secs;
      }
      std::sort(ms.begin(), ms.end());
      const int n = (int)ms.size();
      int h[5] = {0}; for (int m : ms) h[m >= 150 ? 4 : m >= 100 ? 3 : m >= 60 ? 2 : m >= 30 ? 1 : 0]++;
      printf("    %-11s (look %2d): min %3d  25%% %3d  median %3d  75%% %3d  max %3d m | hearts 0-4: %d %d %d %d %d | longest %.1f s\n", st[s].nm, (int)g.form(),
             n ? ms[0] : 0, n ? ms[n / 4] : 0, n ? ms[n / 2] : 0, n ? ms[3 * n / 4] : 0, n ? ms[n - 1] : 0, h[0], h[1], h[2], h[3], h[4], worstT);
      char b[90]; snprintf(b, sizeof b, "%s: every shot lands (in 30 s), never through the floor", st[s].nm);
      check(!stuck && sane && worstT <= 31.0f, b);
    }
    { // Bun rolls over to sit the right way up (as at home) before stopping, never on a side or upside down
      SimPlat p; Game g(&p); g.begin(); grown(g, p, CHILD_END + 60, Game::packLooks(1, 1, 0));
      if (!setLook(g, F_TN_BUN)) check(false, "Bun: the look can be set");
      else {
        int off = 0, stuck = 0;
        for (int i = 0; i < 120; i++) {
          g.pet.rng = 7654321u + i * 2654435761u;
          const float a = (10 + (i * 37) % 60) * 3.14159f / 180.0f;
          if (yeetOnce(g, p, -cosf(a) * Game::YEET_PULL, sinf(a) * Game::YEET_PULL) < 0) stuck++;
          else if (((-(int)floorf(g.yt_.spin)) & 3) != 0 && g.yt_.t <= 30.0f) off++;
        }
        if (off || stuck) printf("    Bun: %d of 120 stopped turned, %d never stopped\n", off, stuck);
        check(!off && !stuck, "Bun: every shot ends upright");
      }
    }
  }
};
}  // namespace lf
static int cmdNew() {
  lf::NewTests t;
  t.sickness(); t.box(); t.meds(); t.timeout(); t.scrub(); t.yeet(); t.yeetThings(); t.yeetClip(); t.yeetSolid(); t.yeetShapes(); t.lock(); t.chaos(); t.clockCheats(); t.sounds(); t.petting(); t.nightWake(); t.upsetAndBattery(); t.plugIn();
  return t.fails ? (printf("new: %d FAILED\n", t.fails), 1) : (printf("new: all ok\n"), 0);
}

namespace lf { struct NewShots { static int run_(const char* dir);
  static void run(Game& g, SimPlat& p, float sec) { ::run(g, p, sec); } }; }
static int cmdNewShots(const char* dir) { return lf::NewShots::run_(dir); }
#include "v010.inc"
int lf::NewShots::run_(const char* dir) {
  outDir = dir;
  { // play menu, sick looks
    SimPlat p; Game g(&p); g.begin(); NewTests::grown(g, p, TEEN_END + 60, 37);
    tapIcon(g, p, IC_PLAY); run(g, p, 0.3f); shot(g, "play_menu");
    step(g, p, true, MX + 10 * DOT, MY + 20 * DOT); shot(g, "play_menu_press_yeet"); step(g, p); g.debugAct(-1); run(g, p, 0.3f);
    for (int f = F_BABY; f < F_COUNT; f++) {
      if (!NewTests::setLook(g, (Form)f)) continue;
      memset(g.pet.d.sick, 0, 3); g.pet.d.sick[SICK_HUNGER] = f % 3 == 0 ? 1 : 0; g.pet.d.sick[SICK_LIGHT] = 1; if (f % 4 == 0) g.pet.d.sick[SICK_BUG] = 1;
      g.scr = S_MAIN; g.an_ = AN_NONE; g.pet.sleeping = false; g.pet.d.exploring = 0; g.pet.d.giftOnFloor = 0; run(g, p, 2.6f); g.scr = S_MAIN; g.an_ = AN_NONE; g.blobX_ = g.blobTx_ = 6;
      g.anim_ = 0.6f; g.m_.clear(); g.drawScene(true); char nm[32]; snprintf(nm, sizeof nm, "sick_%02d", f);
      // render via a frame so the icons show
      g.anim_ = 0.6f; step(g, p); shot(g, nm);
    }
    memset(g.pet.d.sick, 0, 3);
    g.debugAct(6); for (int k = 0; k < 5; k++) tapDot(g, p, 20, 14); run(g, p, 0.3f); shot(g, "meter_last");
  }
  for (int v = 0; v < 6; v++) { // scrub boards: they differ
    SimPlat p; p.ms = 300 + v * 977; Game g(&p); g.begin(); NewTests::grown(g, p, TEEN_END + 60, 37);
    g.pet.rng = 99u + v * 7919u;
    g.pet.d.droppings = (uint8_t)(2 + v % 5); g.pet.d.floorMess = (uint8_t)(v % 4); g.pet.d.digestTimer = 1e6f; run(g, p, 0.5f);
    tapIcon(g, p, IC_LITTER); run(g, p, 0.6f); char nm[24]; snprintf(nm, sizeof nm, "scrub_board%d", v); shot(g, nm);
  }
  for (int n = 0; n < 4; n++) { // the litter box on the home screen
    SimPlat p; Game g(&p); g.begin(); NewTests::grown(g, p, n == 3 ? TEEN_END + 60 : CHILD_END + 60, n == 3 ? 37 : Game::packLooks(1, 1, 0));
    static const int cnt[4] = {0, 1, 4, 6};
    g.pet.d.droppings = (uint8_t)cnt[n]; g.pet.d.floorMess = n == 2 ? 2 : 0; g.pet.d.digestTimer = 1e6f; run(g, p, 3.0f); g.scr = S_MAIN;
    run(g, p, 0.5f); char nm[24]; snprintf(nm, sizeof nm, "homebox_%d", cnt[n]); shot(g, nm);
    if (n == 1) { g.pottyPending_ = 1; step(g, p); for (int i = 0; i < 80; i++) { step(g, p); if (i == 8 || i == 35 || i == 72) { snprintf(nm, sizeof nm, "homebox_potty%02d", i); shot(g, nm); } } }
  }
  { // scrub
    SimPlat p; Game g(&p); g.begin(); NewTests::grown(g, p, TEEN_END + 60, 37);
    g.pet.d.droppings = 4; g.pet.d.floorMess = 2; g.pet.d.digestTimer = 1e6f; run(g, p, 0.5f);
    tapIcon(g, p, IC_LITTER); run(g, p, 0.6f); shot(g, "scrub_0");
    for (int i = 0; i < 40; i++) { const int k = i % 16, x = MX + 20 + (k < 8 ? k : 16 - k) * 16; step(g, p, true, x, MY + 70 + (i % 5) * 4); }
    shot(g, "scrub_1");
    for (int i = 0; i < 60; i++) { const int k = i % 16, x = MX + 20 + (k < 8 ? k : 16 - k) * 16; step(g, p, true, x, MY + 50 + (i % 7) * 6); }
    shot(g, "scrub_2");
    scrubSolve(g, p); shot(g, "scrub_done"); run(g, p, 0.3f); shot(g, "scrub_done2"); run(g, p, 0.6f); shot(g, "scrub_clean");
  }
  { // poop up
    SimPlat p; Game g(&p); g.begin(); NewTests::grown(g, p, TEEN_END + 60, 37);
    g.debugAct(13); run(g, p, 0.5f); shot(g, "pop_card"); skipCard(g, p); run(g, p, 0.5f); shot(g, "pop_play");
    popPlay(g, p); run(g, p, 0.4f); shot(g, "pop_done"); run(g, p, 2.0f); shot(g, "pop_score");
  }
  { // yeet: a Lil Fella and a Lil Blob
    for (int who = 0; who < 3; who++) {
      SimPlat p; Game g(&p); g.begin();
      if (who == 0) NewTests::grown(g, p, TEEN_END + 60, 37); else if (who == 1) NewTests::grown(g, p, 600, 0); else NewTests::grown(g, p, CHILD_END + 60, Game::packLooks(1, 3, 0));
      g.sv.yeetBest = 57; g.pet.rng = 4242 + who;
      g.debugAct(14); run(g, p, 0.4f); char nm[40];
      snprintf(nm, sizeof nm, "yeet%d_card", who); shot(g, nm);
      tapDot(g, p, 20, 14); run(g, p, 0.5f); snprintf(nm, sizeof nm, "yeet%d_sling", who); shot(g, nm);
      step(g, p, true, MX + 100, MY + 50);
      for (int i = 1; i <= 15; i++) step(g, p, true, MX + 100 - i * 9, MY + 50 + i * 7);
      snprintf(nm, sizeof nm, "yeet%d_aim", who); shot(g, nm);
      step(g, p);
      for (int i = 0; i < 30 * 30 && g.yt_.phase < 4; i++) { step(g, p); if (i % 12 == 6 && i < 30 * 8) { snprintf(nm, sizeof nm, "yeet%d_fly%03d", who, i); shot(g, nm); } if (g.yt_.phase == 3 && g.yt_.landT < 0.04f) { snprintf(nm, sizeof nm, "yeet%d_land", who); shot(g, nm); } }
      run(g, p, 0.4f); snprintf(nm, sizeof nm, "yeet%d_score", who); shot(g, nm);
    }
  }
  return 0;
}

// the title page's parade, a frame every 2 s over one 20 s loop (a look at who faces which way)
static int cmdTitleShots(const char* dir) {
  outDir = dir;
  SimPlat p; Game g(&p); g.begin();
  run(g, p, 0.3f); tap(g, p, 92, 195);   // the clock's OK
  run(g, p, 0.05f);
  for (int i = 0; i < 10; i++) { char nm[24]; snprintf(nm, sizeof nm, "title_t%02d", i * 2); shot(g, nm); run(g, p, 2.0f); }
  return 0;
}

int main(int argc, char** argv) {
  if (argc >= 3 && !strcmp(argv[1], "newshots")) return cmdNewShots(argv[2]);
  if (argc >= 3 && !strcmp(argv[1], "deathshots")) return NewTests::deathShots(argv[2]);
  if (argc >= 3 && !strcmp(argv[1], "titleshots")) return cmdTitleShots(argv[2]);
  if (argc >= 3 && !strcmp(argv[1], "babyeat")) return lf::V010::babyEat(argv[2]);
  if (argc >= 3 && !strcmp(argv[1], "popshots")) return lf::V010::popShots(argv[2]);
  if (argc >= 2 && !strcmp(argv[1], "v010")) return lf::V010::checks();
  if (argc >= 2 && !strcmp(argv[1], "blub")) return lf::V010::blub();
  if (argc >= 3 && !strcmp(argv[1], "wikishots")) return lf::V010::wikiShots(argv[2]);
  if (argc >= 3 && !strcmp(argv[1], "walkshots")) return lf::V010::walkShots(argv[2], argc >= 4 ? atoi(argv[3]) : -1);
  if (argc >= 2 && !strcmp(argv[1], "new")) return cmdNew();
  if (argc >= 3 && !strcmp(argv[1], "train")) return cmdTrain(argv[2]);
  if (argc >= 2 && !strcmp(argv[1], "lessons")) return cmdLessons();
  if (argc >= 2 && !strcmp(argv[1], "dodgebot")) { for (int s = 0; s < 12; s++) printf("%.1f ", DodgeBot::run(s) / 10.0f); printf("\n"); return 0; }
  if (argc >= 2 && !strcmp(argv[1], "fuzz")) return cmdFuzz(argc >= 3 ? atoi(argv[2]) : 8);
  if (argc >= 2 && !strcmp(argv[1], "flows")) return cmdFlows();
  if (argc >= 2 && !strcmp(argv[1], "endings")) return cmdEndings();
  if (argc >= 2 && !strcmp(argv[1], "touch")) return cmdTouch();
  if (argc >= 2 && !strcmp(argv[1], "pop")) return lf::V010::pop();
  if (argc >= 2 && !strcmp(argv[1], "growth")) return cmdGrowth();
  if (argc >= 2 && !strcmp(argv[1], "eat")) return cmdEat();
  if (argc >= 2 && !strcmp(argv[1], "seams")) return cmdSeams();
  if (argc >= 2 && !strcmp(argv[1], "slosh")) return cmdSlosh();
  if (argc >= 2 && !strcmp(argv[1], "sloshframes")) return cmdSloshFrames(argc, argv);
  if (argc >= 2 && !strcmp(argv[1], "journal")) return JournalTest::all();
  if (argc >= 2 && !strcmp(argv[1], "bench")) return cmdBench();
  if (argc >= 2 && !strcmp(argv[1], "tree")) return cmdTree();
  if (argc >= 2 && !strcmp(argv[1], "blorbus")) return cmdBlorbus();
  if (argc >= 2 && !strcmp(argv[1], "newgames")) return cmdNewGames();
  if (argc >= 2 && !strcmp(argv[1], "name")) return cmdName();
  if (argc >= 2 && !strcmp(argv[1], "newborn")) return cmdNewborn();
  if (argc >= 2 && !strcmp(argv[1], "hello")) return cmdHello();
  if (argc >= 3 && !strcmp(argv[1], "eatshots")) return cmdEatShots(argv[2], argc >= 4 ? atoi(argv[3]) : 1);
  if (argc >= 2 && !strcmp(argv[1], "touchmap")) return cmdTouchMap();
  if (argc >= 3 && !strcmp(argv[1], "sessions")) return cmdSessions(argv[2], argc >= 4 ? atoi(argv[3]) : 60);
  if (argc >= 4 && !strcmp(argv[1], "trace")) return cmdTrace(atoi(argv[2]), atoi(argv[3]));
  if (argc >= 3 && !strcmp(argv[1], "games")) return cmdGames(argv[2], argc >= 4 ? atoi(argv[3]) : 80);
  if (argc >= 2 && !strcmp(argv[1], "shots")) { if (argc >= 3) outDir = argv[2]; return cmdShots(); }
  if (argc >= 2 && !strcmp(argv[1], "life")) return cmdLife();
  printf("usage: sim shots <dir> | life | flows | touch | litter | growth\n");
  return 1;
}
