// Ending statistics for five kinds of player, many lives each.
//   players.exe [runs=100] [seed=1]
// A "player" is a set of habits applied through the same Pet calls the touch screen makes (feed, play, scoop,
// medicine, petting, lights), at the moments they'd check in. Like `sim life`, but with five habits, a random
// luck seed per life, and the endings counted.
#include <time.h>
#include "../src/game/game.h"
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
  std::vector<uint8_t> store;
  uint32_t seed = 0xC0FFEE;
  SimPlat() { epochOffset = (int64_t)toEpoch({2026, 11, 2, 18, 9, 0}) - ms / 1000; }
  uint32_t millis() override { return ms; }
  bool rtcGet(DateTime& dt) override { dt = fromEpoch((uint32_t)(epochOffset + ms / 1000)); return true; }
  void rtcSet(const DateTime& dt) override { epochOffset = (int64_t)toEpoch(dt) - ms / 1000; }
  bool powerButton() override { return false; }
  bool loadSave(void* buf, uint32_t len) override { if (store.size() != len) return false; memcpy(buf, store.data(), len); return true; }
  bool storeSave(const void* buf, uint32_t len) override { store.assign((const uint8_t*)buf, (const uint8_t*)buf + len); return true; }
  void playSound(Sound, uint8_t) override {}
  int batteryPercent() override { return -1; }
  bool usbPower() override { return false; }
  bool batteryCharging() override { return false; }
  uint32_t randomSeed() override { return seed; }
};
static Frame fb;
static void step(Game& g, SimPlat& p, bool down = false, int x = 0, int y = 0) { p.ms += 33; g.frame(fb, down, x * 2, y * 2); }
static void run(Game& g, SimPlat& p, float sec) { int n = (int)(sec * 30); for (int i = 0; i < n; i++) step(g, p); }
static void tap(Game& g, SimPlat& p, int x, int y) { step(g, p, true, x, y); step(g, p, true, x, y); step(g, p); step(g, p); }
static void tapDot(Game& g, SimPlat& p, int dx, int dy) { tap(g, p, MX + dx * DOT + 1, MY + dy * DOT + 1); }

// the player's own luck (xorshift, apart from the game's)
struct Rng { uint32_t s; float f() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (s & 0xFFFFFF) / 16777216.0f; } };

struct Style {
  const char* name; const char* about;
  float gapH;          // mean hours between check-ins (awake hours only, 8am-10pm)
  float skipDay;       // chance each morning that they vanish for 1-3 days
  int feedTo;          // feed (fish) until hunger reaches this...
  int feedMax;         // ...but at most this many meals per check
  bool feedAlways;     // overfeeder: feeds feedMax meals every check whatever the meter says
  int playTo;          // play a game (fun +25) until fun reaches this
  float scoop;         // chance they empty the litter box at a check
  float mess;          // chance they clean the floor
  float medicine;      // chance they give medicine for each sickness at a check
  float lights;        // chance they get the light off at night
  int pets;            // pets per check (a pet is 0.5 trust, 25 an hour)
};
static const Style STYLES[5] = {
  {"Devoted",     "checks every ~45 min, everything kept topped up, lots of petting",       0.75f, 0.00f, 90, 3, false, 90, 1.00f, 1.00f, 1.00f, 1.00f, 10},
  {"Casual",      "checks every ~3 h, does the needs it sees, misses a day now and then",   3.0f,  0.05f, 75, 3, false, 70, 1.00f, 1.00f, 1.00f, 0.95f, 3},
  {"Busy parent", "checks ~3 times a day, does the basics, forgets cleaning and lights",    6.0f,  0.10f, 70, 2, false, 55, 0.80f, 0.60f, 0.90f, 0.75f, 0},
  {"Flaky",       "checks every ~4 h but vanishes for 1-3 days a third of the mornings",    4.0f,  0.35f, 70, 3, false, 60, 0.70f, 0.50f, 0.60f, 0.60f, 0},
  {"Overfeeder",  "checks every ~2 h and feeds three meals every time; rarely plays or cleans", 2.0f, 0.05f, 100, 3, true, 30, 0.50f, 0.40f, 0.70f, 0.80f, 0},
};

struct Result { int ending; float days; float lifeDays; };

static Result live(const Style& st, uint32_t seed) {
  SimPlat p; p.seed = seed * 2654435761u + 12345u; p.ms = 1000 + (seed % 97) * 3331;
  Rng r{seed * 747796405u + 2891336453u | 1u};
  Game g(&p); g.begin();
  tap(g, p, 92, 195); tap(g, p, 92, 100); tap(g, p, 92, 182); tapDot(g, p, 20, 14); run(g, p, SQUEEZE_SECS + 0.2f);
  // the first few minutes: you're there when they hatch (a feed, a game, the starter bug's medicine)
  for (int k = 0; k < 6; k++) { g.simulate(60, false); bool o; if (g.pet.d.hunger < 75 && g.pet.canFeed()) g.pet.feed(FOOD_FISH, o); if (g.pet.d.fun < 70) g.pet.exercise(25, 1, 5); while (g.pet.sick()) g.pet.vetVisit(); }
  const int CH = 300;                      // 5-minute slices
  long t = 360;
  long next = t + (long)(1800 * (0.5f + r.f()));
  long away = 0;                           // vanished until
  int lastDay = -1;
  while (g.sv.hasBlob && t < 45L * 86400) {
    g.pet.d.pad0[0] = 37;                  // looks are the player's pick; take the first ones
    g.simulate((float)CH, false); t += CH;
    if (!g.sv.hasBlob) break;
    const int day = (int)(t / 86400);
    if (g.hour >= 8 && g.hour <= 22 && day != lastDay) { lastDay = day; if (t > 86400 && r.f() < st.skipDay) away = t + (long)(86400 * (1 + 2 * r.f())); }
    // lights: a player who's around at bedtime turns them off (and on in the morning)
    const bool around = t >= away && g.hour >= 8 && g.hour <= 22;
    if (g.hour == 21 && around) { if (r.f() < st.lights) g.pet.d.pad1[1] |= 1; else g.pet.d.pad1[1] &= ~1; }
    if (g.hour == 8 && !(g.pet.sleeping) && around) g.pet.d.pad1[1] &= ~1;
    if (!around || t < next) continue;
    next = t + (long)((t < 86400 ? (st.gapH < 1.0f ? st.gapH : 1.0f) : st.gapH) * 3600 * (0.5f + r.f()));   // (a new fella's first day: everyone checks hourly)
    // ---- a check-in ----
    if (g.pet.sleeping && g.pet.d.hunger < 40) g.pet.wakeGently();
    if (st.feedAlways) { for (int k = 0; k < st.feedMax && g.pet.canFeed() && !g.pet.fullUp(); k++) { bool o; g.pet.feed(FOOD_FISH, o); } }
    else for (int k = 0; k < st.feedMax && g.pet.d.hunger < st.feedTo && g.pet.canFeed(); k++) { bool o; g.pet.feed(FOOD_FISH, o); }
    for (int k = 0; k < 4 && g.pet.d.fun < st.playTo && !g.pet.sleeping; k++) g.pet.exercise(25, 1, 5);
    for (int k = 0; k < st.pets && !g.pet.sleeping; k++) g.pet.petOnce();
    if (g.pet.d.droppings && r.f() < st.scoop) g.pet.scoop(12);
    if (g.pet.d.floorMess && r.f() < st.mess) while (g.pet.d.floorMess) g.pet.cleanFloor();
    for (int k = 0; k < 9 && g.pet.sick(); k++) { if (r.f() < st.medicine) g.pet.vetVisit(); else break; }
  }
  Result res;
  res.ending = g.sv.hasBlob ? 0 : g.sv.hall[0].ending;
  res.days = t / 86400.0f; res.lifeDays = g.pet.lifeAge() / 86400.0f;
  return res;
}

int main(int argc, char** argv) {
  const int runs = argc > 1 ? atoi(argv[1]) : 100;
  const uint32_t base = argc > 2 ? (uint32_t)atoi(argv[2]) : 1;
  const int ends[] = {END_RAN_AWAY, END_SICK, END_SAD, END_DISSOLVED, END_RECYCLED, 0};
  const int NE = 6;
  printf("%d lives per player, seed base %u\n\n", runs, base);
  std::vector<int> allCount(NE, 0); int allN = 0;
  for (int s = 0; s < 5; s++) {
    const Style& st = STYLES[s];
    std::vector<Result> rs;
    for (int i = 0; i < runs; i++) rs.push_back(live(st, base * 1000003u + (uint32_t)(s * 100000 + i)));
    printf("== %s: %s\n", st.name, st.about);
    printf("   %-12s %6s %6s %7s %7s %7s %7s\n", "ending", "count", "%", "mean d", "med d", "min d", "max d");
    for (int e = 0; e < NE; e++) {
      std::vector<float> d; for (auto& x : rs) if (x.ending == ends[e]) d.push_back(x.days);
      allCount[e] += (int)d.size();
      if (d.empty()) { printf("   %-12s %6d %5.0f%%\n", ends[e] ? endingName(ends[e]) : "still alive", 0, 0.0f); continue; }
      std::sort(d.begin(), d.end());
      float m = 0; for (float v : d) m += v; m /= d.size();
      printf("   %-12s %6d %5.0f%% %7.1f %7.1f %7.1f %7.1f\n", ends[e] ? endingName(ends[e]) : "still alive", (int)d.size(), 100.0f * d.size() / runs, m, d[d.size() / 2], d.front(), d.back());
    }
    allN += runs;
  }
  printf("\n== All five together (%d lives)\n", allN);
  for (int e = 0; e < NE; e++) printf("   %-12s %6d %5.1f%%\n", ends[e] ? endingName(ends[e]) : "still alive", allCount[e], 100.0f * allCount[e] / allN);
  return 0;
}
