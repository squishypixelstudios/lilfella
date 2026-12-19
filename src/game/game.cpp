#include "game.h"
#include "pottyfx.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>

namespace lf {

// Packed save fields (the SaveData layout never changes, so an existing fella carries over):
//   sv.eq[0]          screen palette: 0 classic LCD, 1 night (inverted)
//   sv.eq[1]          touch debug overlay on/off
//   sv.eq[2]          auto off when untouched: 0 after 5 s, 2 after 15 s, 3 after 30 s (default), 4 after 1 min, 1 never
//   sv.eq[3]          battery care: 0 on (default; the charger stops at about 80-85%), 1 off
//   pet.d.pad0[0]     the looks the player picked: bits0-1 Lil Blub, bits2-4 Lil Blunkus, bits5-7 Lil Fella (0 = not picked, else
//                     index+1 in the list the path so far allows, see the evolution tree below)
//   pet.d.pad0[1]     LOCK (1 = locked)
//   pet.d.pad1[0]     care mistakes
//   pet.d.pad1[1]     bit0 light off, bit1 looks packed in the evolution-tree layout, bits2-4 the Big Blorbus pick,
//                     bits5-6 Slosh's lump: meals eaten since his last trip to the box (Game::fill)
//   pet.d.pad2        first-hour lessons (see game.h)

static const char* const kNames[] = {   // a new blob's random name (11 characters at most)
  "Pickles", "Pumpkin", "Muffin", "Tofu", "Ziggy", "Olive", "Bean", "Mochi",
  "Nugget", "Sprout", "Clover", "Peanut", "Misty", "Gizmo", "Luna", "Squeegee",
  "Wunkus", "Fluffy", "Pip", "Bleeb", "Blorp", "Blippy", "Squishface", "Mushy",
  "Goober", "Blotto", "Yurp", "Manny", "Plinky", "Blinky", "Spraynard"};
constexpr int kNameCount = sizeof(kNames) / sizeof(kNames[0]);

// ---------------------------------------------------------------------------------------------
// The evolution tree. Each stage's list depends on what was picked before.
//   Lil Blub (3)  ->  Lil Blunkus  ->  Lil Fella
// ---------------------------------------------------------------------------------------------
#define EC(f, n) {f, n}
static const EvoChoice EVO_CHILD[3] = {EC(F_S0, "BLOBBERT"), EC(F_S0B, "MOCHI"), EC(F_S0C, "CHEEKS")};
static const EvoChoice TEEN_BLOBBERT[4] = {EC(F_TN_SPROUT, "SPROUT"), EC(F_TN_BUN, "BUN"), EC(F_TN_CURL, "NETI"), EC(F_TN_SLOSH, "SLOSH")};
static const EvoChoice TEEN_MOCHI[3] = {EC(F_TN_WOBBLES, "WOBBLES"), EC(F_TN_MALLOW, "MALLOW"), EC(F_TN_TOASTY, "TOASTY")};
static const EvoChoice TEEN_CHEEKS[3] = {EC(F_TN_BEAN, "BEAN"), EC(F_TN_BUN, "BUN"), EC(F_TN_SLOSH, "SLOSH")};
// final forms, by the Lil Blunkus (and for Bun and Slosh, which Lil Blub it came from)
static const EvoChoice FIN_SPROUT[3] = {EC(F_AD_JELLY, "JELLY"), EC(F_AD_DANGO, "SPIKYBOI"), EC(F_AD_MARSHY, "MARSHY")};
static const EvoChoice FIN_BUN_B[3] = {EC(F_AD_PUDDLE, "PUDDLES"), EC(F_AD_JELLY, "JELLY"), EC(F_AD_PUFF, "PUFF")};
static const EvoChoice FIN_NETI[3] = {EC(F_AD_FUBZ, "FUBZ"), EC(F_AD_BOOP, "BOOP"), EC(F_AD_DANGO, "SPIKYBOI")};
static const EvoChoice FIN_SLOSH_B[3] = {EC(F_AD_NIMBUS, "NIMBUS"), EC(F_AD_BOOP, "BOOP"), EC(F_AD_BALLBOI, "BALLBOI")};
static const EvoChoice FIN_WOBBLES[3] = {EC(F_AD_JELLY, "JELLY"), EC(F_AD_PUDDLE, "PUDDLES"), EC(F_AD_NIMBUS, "NIMBUS")};
static const EvoChoice FIN_MALLOW[3] = {EC(F_AD_LOAF, "LOAF"), EC(F_AD_PUFF, "PUFF"), EC(F_AD_BOOP, "BOOP")};
static const EvoChoice FIN_TOASTY[2] = {EC(F_AD_LOAF, "LOAF"), EC(F_AD_MARSHY, "MARSHY")};
static const EvoChoice FIN_BEAN[4] = {EC(F_S1C, "DAPPER"), EC(F_AD_DANGO, "SPIKYBOI"), EC(F_AD_MARSHY, "MARSHY"), EC(F_AD_FUBZ, "FUBZ")};
static const EvoChoice FIN_BUN_C[3] = {EC(F_S1C, "DAPPER"), EC(F_AD_PUFF, "PUFF"), EC(F_AD_FUBZ, "FUBZ")};
static const EvoChoice FIN_SLOSH_C[5] = {EC(F_AD_NIMBUS, "NIMBUS"), EC(F_AD_BOOP, "BOOP"), EC(F_AD_BALLBOI, "BALLBOI"), EC(F_S1C, "DAPPER"), EC(F_AD_FUBZ, "FUBZ")};
#undef EC

struct EvoList { const EvoChoice* o; int n; };
#define LIST(a) EvoList{a, (int)(sizeof(a) / sizeof(a[0]))}
static EvoList teenList(int childPick) {   // childPick = Lil Blub index + 1 (0 = unknown: treated as the first)
  return childPick == 2 ? LIST(TEEN_MOCHI) : childPick == 3 ? LIST(TEEN_CHEEKS) : LIST(TEEN_BLOBBERT);
}
static EvoList finalList(int childPick, Form teen) {
  const bool cheeks = childPick == 3;
  switch (teen) {
    case F_TN_SPROUT: return LIST(FIN_SPROUT);
    case F_TN_BUN: return cheeks ? LIST(FIN_BUN_C) : LIST(FIN_BUN_B);
    case F_TN_CURL: return LIST(FIN_NETI);
    case F_TN_SLOSH: return cheeks ? LIST(FIN_SLOSH_C) : LIST(FIN_SLOSH_B);
    case F_TN_WOBBLES: return LIST(FIN_WOBBLES);
    case F_TN_MALLOW: return LIST(FIN_MALLOW);
    case F_TN_TOASTY: return LIST(FIN_TOASTY);
    case F_TN_BEAN: return LIST(FIN_BEAN);
    default: return LIST(FIN_SPROUT);
  }
}
static EvoList evoListFor(int stage, int c, int tp) {   // c, tp: the Lil Blub / Lil Blunkus picks so far (index + 1)
  if (stage == 1) return LIST(EVO_CHILD);
  const EvoList t = teenList(c);
  if (stage == 2) return t;
  return finalList(c, t.o[(tp >= 1 && tp <= t.n) ? tp - 1 : 0].form);
}
static const EvoChoice BIG_PICK[3] = {{F_BB_BLOBBERT, "BIG BLOB"}, {F_BB_BALLBOI, "BIG BALL"}, {F_BB_ALIEN, "ALIEN CAT"}};
static const EvoChoice BIG_STAY = {F_COUNT, "STAY"};   // (turn Big Blorbus down: the form stays what it is)
Form Game::bigOf(Form f, int child) {   // child: the Lil Blub pick (index + 1); Big Blobbert is for the Blobbert line, Big Ballboi for the Cheeks line
  switch (f) {
    case F_AD_JELLY: case F_AD_PUFF: return child == 1 ? F_BB_BLOBBERT : F_COUNT;   // Big Blobbert: the Blobbert line only
    case F_AD_BALLBOI: return child == 3 ? F_BB_BALLBOI : F_COUNT;
    case F_AD_NIMBUS: case F_S1C: return F_BB_ALIEN;   // Nimbus or Dapper (Loaf could until v1.0.2)
    default: return F_COUNT;
  }
}
int Game::evoCount(int stage) const { if (stage == 4) return 2; return evoListFor(stage, evoChoice(1), evoChoice(2)).n; }
const EvoChoice& Game::evoOption(int stage, int i) const {
  if (stage == 4) { if (i == 1) return BIG_STAY; const Form b = bigOf(lilFellaForm(), evoChoice(1)); return BIG_PICK[b == F_BB_BALLBOI ? 1 : b == F_BB_ALIEN ? 2 : 0]; }
  const EvoList l = evoListFor(stage, evoChoice(1), evoChoice(2)); return l.o[i < 0 || i >= l.n ? 0 : i]; }

int stageOfForm(Form f) {
  switch (f) {
    case F_DROPPER: case F_BABY: return 0;
    case F_S0: case F_S0B: case F_S0C: return 1;
    case F_TN_BEAN: case F_TN_BUN: case F_TN_CURL: case F_TN_SPROUT: case F_TN_SLOSH: case F_TN_WOBBLES:
    case F_TN_MALLOW: case F_TN_TOASTY: return 2;
    case F_BB_BLOBBERT: case F_BB_BALLBOI: case F_BB_ALIEN: return 4;
    default: return 3;
  }
}

// Saves from before the tree packed the picks as bits0-1 child, bits2-3 teen, bits4-6 adult, indexes into the old lists.
// Re-pack them, keeping each look where the new tree still has it (otherwise the first option).
void Game::migrateLooks() {
  if (pet.d.pad1[1] & 2) return;
  pet.d.pad1[1] |= 2;
  const uint8_t old = pet.d.pad0[0];
  static const Form OT[3] = {F_TN_BEAN, F_TN_BUN, F_TN_CURL};
  static const Form OA[7] = {F_AD_PUDDLE, F_AD_JELLY, F_S1C, F_TN_SPROUT, F_AD_DANGO, F_AD_PUFF, F_AD_LOAF};
  const int oc = old & 3, ot = (old >> 2) & 3, oa = (old >> 4) & 7;
  int nt = 0, na = 0;
  if (ot >= 1 && ot <= 3) {
    const EvoList t = teenList(oc);
    nt = 1;
    for (int i = 0; i < t.n; i++) if (t.o[i].form == OT[ot - 1]) nt = i + 1;
    if (oa >= 1 && oa <= 7) {
      const EvoList f = finalList(oc, t.o[nt - 1].form);
      na = 1;
      for (int i = 0; i < f.n; i++) if (f.o[i].form == OA[oa - 1]) na = i + 1;
    }
  }
  pet.d.pad0[0] = packLooks(oc, nt, na);
}

constexpr float NEGLECT_LIMIT = 15 * 60.0f;   // a call left unanswered this long is a care mistake

Game::Game(Platform* p) : plat(p), pet(sv.pet) { saveDefaults(sv); m_.clear(); }

const char* Game::randomName() {
  nameSeed_ = (nameSeed_ + 1 + (int)(pet.rnd() % 7)) % kNameCount;
  return kNames[nameSeed_];
}
void Game::pickName() { memset(nameBuf_, 0, sizeof nameBuf_); strncpy(nameBuf_, randomName(), sizeof(nameBuf_) - 1); nameFresh_ = true; }

// ---------------------------------------------------------------------------------------------
// lifecycle
// ---------------------------------------------------------------------------------------------
void Game::begin() {
  static SaveData tmp;
  memset(&tmp, 0, sizeof(tmp));
  if (plat->loadSave(&tmp, sizeof(tmp)) && saveValid(tmp)) sv = tmp;
  else { saveDefaults(sv); platformDefaults(); holdSave_ = true; }   // (nothing usable stored: see autosave)
  pet.rng = (plat->randomSeed() ^ 0xA5A5A5A5u) | 1u;
  nowMs = plat->millis();
  if (sv.hasBlob) migrateLooks();
  if (sv.volume > 5) sv.volume = 4;   // (a value that can't be: the new save's)
  if (sv.brightness < 1 || sv.brightness > 5) sv.brightness = 4;
  if (!sv.fallbackClock) sv.fallbackClock = toEpoch({2026, 1, 1, 12, 0, 0});
  showTouch = false; sv.eq[1] = 0;   // (the touch overlay's Settings row is gone: off, also in a save that had it on)
  if (sv.eq[3] > 1) sv.eq[3] = 0;
  plat->setBatteryCare(sv.eq[3] == 0);
  updateClock();
  nameSeed_ = (int)(pet.rnd() % kNameCount);
  pickName();   // every new blob starts with a random name (NEW NAME for another)
  {
    DateTime d = fromEpoch(epoch);
    clockSel_[0] = d.year; clockSel_[1] = d.month; clockSel_[2] = d.day; clockSel_[3] = d.hour; clockSel_[4] = d.minute;
  }
  // one mode only (old saves made in the retired hard mode are switched over)
  const bool firstStart = sv.mode == MODE_UNSET;
  sv.mode = MODE_EASY;
  if (firstStart && plat->clockFromHost()) { sv.clockSet = 1; titleBar_ = -1; scr = S_TITLE; }   // (no clock to set: straight to the title)
  else if (firstStart) { clockNext_ = S_SETUP_NAME; scr = S_SETUP_CLOCK; }
  else if (!sv.hasBlob) scr = S_SETUP_NAME;
  else {
    applyOfflineCatchUp();
    scr = S_MAIN;
    if (!clockOk) { clockNext_ = S_MAIN; scr = S_SETUP_CLOCK; catchUpOwed_ = true; }   // (the time away is worked out once the clock is set: pageClock)
  }
  if (offlineEnding_) endLife(offlineEnding_);   // they died while the game was closed: the ending plays now
  // the Journal: a save from before it had one starts with the looks this fella has had, and the old friends' looks
  if (!sv.journal) {
    for (int i = 0; i < HALL_MAX && i < sv.hallCount; i++) if (sv.friendAt(i).look) markSeen((Form)(sv.friendAt(i).look - 1));
    if (sv.hasBlob) for (int s = 1; s <= 3; s++) { const int c = evoChoice(s); if (c && c <= evoCount(s)) markSeen(evoOption(s, c - 1).form); }
    if (sv.hasBlob) markSeen(form());
    sv.journal |= 1u << F_BABY;
  }
  // (a save with the newest upgrade done and older ones not can only be one made after Erase everything, before that
  // was fixed: it is not an old save, so the old upgrades must not run on it)
  if (sv.fixes & FIX_AUTOOFF) sv.fixes |= FIX_SICK | FIX_LOCK;
  // v0.07 upgrade: sickness is a thing they catch now (bytes once used by the bubbles currency are cleared)
  if (!(sv.fixes & FIX_SICK)) {
    sv.unused0 = 0;
    PetData& d = pet.d;
    memset(d.sick, 0, sizeof d.sick); d.nightSleep = 0; d.nightLight = 0; d.petsUsed = 0;
    if (d.age >= SICK_BUG_BY) d.sick[3] |= SF_BUG_DONE;
    if (sv.hasBlob && d.health < 35) { d.sick[SICK_BUG] = 1; d.sick[3] |= SF_LESSON_BUG; }   // sick under the old rules: one dose sorts it (and it isn't counted)
    sv.fixes |= FIX_SICK;
  }
  if (!(sv.fixes & FIX_LOCK)) { pet.d.pad0[1] = 0; sv.fixes |= FIX_LOCK; }
  if (!(sv.fixes & FIX_BODY)) { pet.d.petLeftS = 0; sv.fixes |= FIX_BODY; }   // (the body clock's bytes held energy before v0.10)
  // The hidden wear (pet.h, lifeAge) lives where half of the body clock was: a save from v1.0.7 or v1.0.8 can have
  // numbers left there. Cleared once, so every fella starts with no wear.
  if (!(sv.fixes & FIX_WEAR)) { pet.d.wearMin = 0; sv.fixes |= FIX_WEAR; }
  // The night wake-up bytes were reserved (never written) before: cleared once, to be sure.
  if (!(sv.fixes & FIX_NIGHTWAKE)) { sv.nightWakes = 0; sv.wakeLoss = 0; sv.nightFlags = 0; sv.fixes |= FIX_NIGHTWAKE; }
  // v1.0.1 upgrade: Auto off is a plain timer now, and its default is 30 Sec. A save still on the old default
  // (5 Sec, which only applied laid flat) moves to 30 Sec once; after that whatever the player picks is kept.
  if (!(sv.fixes & FIX_AUTOOFF)) { if (sv.eq[2] == 0) sv.eq[2] = 3; sv.fixes |= FIX_AUTOOFF; }
  // The screen's default look: NIGHT on an AMOLED (black costs it nothing). Applied once to every save, new or old,
  // so an AMOLED switches to NIGHT the first time this version runs; after that the player's choice is kept.
  if (!(sv.fixes & FIX_NIGHT)) { if (plat->nightByDefault()) sv.eq[0] = 1; sv.fixes |= FIX_NIGHT; }
  lastForm_ = form();
  if (sv.hasBlob && form() == F_BABY && pet.d.age < DROP_AGE + SQUEEZE_SECS + NEWBORN_AWAKE)   // restarted in the first minutes
    newbornT_ = DROP_AGE + SQUEEZE_SECS + NEWBORN_AWAKE - pet.d.age;
  wake();
  updatePower();
}

void Game::applyOfflineCatchUp() {
  if (!sv.hasBlob || !sv.lastSeen || !clockOk || epoch <= sv.lastSeen) return;
  if (form() == F_DROPPER) return;   // not squeezed out yet: the dropper waits, off as well as on (stepSim)
  uint32_t el = epoch - sv.lastSeen;
  if (el < 120) return;
  if (el > 400u * 86400u) el = 400u * 86400u;
  // Simulated minute by minute up to 32 days (every unlocked life has ended by 31, AGE_RETIRE), so a fella can die while the
  // game is closed. The ending itself is shown when the game next opens (see begin).
  const uint32_t cap = (locked() ? 2u : 32u) * 86400u;   // (locked: nothing ends and their needs bottom out within a day or two)
  uint32_t simSecs = el < cap ? el : cap;
  bool woke = false;
  for (uint32_t t = 0; t < simSecs && !pet.ended; t += 60) {
    SimCtx c;
    const DateTime when = fromEpoch(sv.lastSeen + t);
    c.night = isNight(when.hour, when.minute);
    c.lightOff = lightOff();
    c.away = true;
    c.locked = locked();   // LOCK holds while the game is closed too: no ageing, no ending
    c.ageCap = growthCap();   // (and they wait at the start of a stage whose look isn't picked yet)
    c.nightLen = nightSecs();
    pet.tick(60.0f, c);
    Event e;
    while (pet.pop(e)) {
      if (e.type == EV_SICK && !e.arg2 && sv.sickCount < 255) sv.sickCount++;   // (the lesson bug isn't counted)
      if (e.type == EV_ENDING) offlineEnding_ = e.arg;
      if (e.type == EV_WAKE) woke = true;
    }
  }
  // They got up while the game was closed: the light comes on, as it does in the morning when the game is open. (Only
  // now, not at each wake-up on the way: a light on through the nights away would make them sick. Back at night, it
  // stays off: they're in bed.)
  if (woke && !pet.ended && !isNight(hour, minute)) setLight(false);
  if (!pet.ended && !locked() && el > simSecs) pet.d.age += (float)(el - simSecs);
  if (pet.d.age > growthCap()) pet.d.age = growthCap();
  pet.d.exploring = 0;
  pet.sleeping = false;
}

void Game::autosave(bool force, bool passive) {
  // Started from defaults (nothing stored, or a save that failed its check): what is stored is left alone until the
  // player does something that has to be kept (OK on the clock page is the first). The timer, a settings change and
  // the screen going off don't count: a damaged save used to be replaced by a blank one after 3 untouched minutes.
  if (holdSave_ && (!force || passive)) return;
  holdSave_ = false;
  if (!force && saveCool_ > 0) return;
  sv.lastSeen = epoch;
  saveSeal(sv);
  plat->storeSave(&sv, sizeof(sv));
  saveCool_ = 15;
  saveT_ = 0;
}

void Game::newPet() {
  pet.newPet(plat->randomSeed() ^ nowMs ^ epoch, nameBuf_);
  pet.d.pad2 = 0x8000;  // first-hour lessons on
  sv.mode = MODE_EASY;  // set up (after Erase everything the save is MODE_UNSET until the next blob)
  tutWant_ = -1; tutNext_ = DROP_AGE;   // (the first "HELLO!" waits for the drop to land, see lessonTick)
  pet.d.nextSick = 0; pet.d.sleepyMin = 0;   // scheduled on the first tick
  sv.sickCount = 0;
  sv.nightWakes = 0; sv.wakeLoss = 0; sv.nightFlags = 0; morningJoke_ = false; wakeFor_ = -1;   // (a new fella's nights start afresh)
  sv.hasBlob = 1;
  pet.d.pad1[1] |= 2;   // looks use the evolution-tree packing
  sv.lifeBlobs++;
  blobX_ = blobTx_ = 14;
  neglectT_ = 0;
  memset(&sc_, 0, sizeof sc_);   // (no half-done scrub carried over from the last fella)
  lastForm_ = F_DROPPER;
  sv.lastSeen = epoch;
  autosave(true);
}

// The friends log: the last HALL_MAX fellas, newest first (only ones that made it out of the dropper).
void Game::logFriend(int ending) {
  if (!sv.hasBlob || pet.d.age < DROP_AGE) return;
  for (int i = HALL_MAX - 1; i > 0; i--) sv.friendAt(i) = sv.friendAt(i - 1);
  HallEntry& h = sv.hall[0];
  memset(&h, 0, sizeof(h));
  memcpy(h.name, pet.d.name, sizeof(h.name) - 1);   // the last byte stays 0 (memset)
  h.ending = (uint8_t)ending;
  const float hours = pet.d.age / HOUR;
  h.age = (uint16_t)(hours > 65535 ? 65535 : hours);
  h.gift = pet.d.giftCount;
  h.look = (uint8_t)(form() + 1);
  h.flags = HE_HOURS;
  if (sv.hallCount < HALL_MAX) sv.hallCount++;
  sv.lifeGifts += pet.d.giftCount;
}

void Game::endLife(int ending) {
  logFriend(ending);
  sv.hasBlob = 0;
  pet.d.exploring = 0;
  offlineEnding_ = 0;
  anArg_ = ending; suckAt_ = -1; squeezing_ = false; endPulls_ = 0; pullAt_ = -1; liftT_ = 0;
  sound(ending == END_RECYCLED ? SND_WIN : SND_SAD);   // the caption; the melt has its own sound (screenEnding)
  stayAwake();
  setScreen(S_ENDING);
  autosave(true);
}

// A fresh save on an AMOLED: the NIGHT screen (black costs it nothing). (Sound and Brightness are 4 on every board,
// saveDefaults: an AMOLED used to start at 3 and 3, the LCD at 3 and 2.)
void Game::platformDefaults() {
  if (plat->nightByDefault()) sv.eq[0] = 1;
  if (plat->stayOnByDefault()) sv.eq[2] = 1;   // Auto off: Never (the browser page)
  sv.fixes |= FIX_NIGHT;
}

// Low battery: a line scrolls across the home screen at 9%, again at 4% and again at 1%. One that was never seen
// whole (something else was said over it, or the screen was left) is scrolled again. Charging starts them afresh.
const char kLowBatt[] = "LOW BATTERY";
constexpr float PLUG_GUARD = 4.0f, PLUG_LATE = 1.5f;
void Game::battTick() {
  const int pct = plat->batteryPercent();
  const bool low = pct >= 0 && pct <= 9 && !plat->batteryCharging();
  const bool visible = screenOn_ && scr == S_MAIN && !lightOff();
  if (longMsg_ == kLowBatt && (!low || !visible)) longMsg_ = nullptr;
  if (!low) { if (pct > 9 || plat->batteryCharging()) battSaid_ = 0; return; }
  const int due = pct <= 1 ? 3 : pct <= 4 ? 2 : 1;
  if (due <= battSaid_ || !visible || longMsg_ || msgT_ > 0 || clockShowT_ > 0) return;
  battDue_ = due;
  sayLong(kLowBatt);
}

void Game::sayLong(const char* s) { longMsg_ = s; longT_ = 0; msgT_ = 0; }

void Game::say(const char* s, float secs) {
  longMsg_ = nullptr;
  strncpy(msg_, s, sizeof(msg_) - 1);
  msg_[sizeof(msg_) - 1] = 0;
  msgT_ = secs;
}

// ---------------------------------------------------------------------------------------------
// what they look like
// ---------------------------------------------------------------------------------------------
Form Game::form() const {
  const Form f = lilFellaForm();
  if (pet.d.age >= AGE_BLORBUS && evoChoice(4) == 1) {
    const Form b = bigOf(f, evoChoice(1));
    if (b != F_COUNT) return b;
    if (f == F_AD_LOAF) return F_BB_ALIEN;   // a Loaf that already took the Alien Cat (before Dapper replaced Loaf) stays one
  }
  return f;
}

Form Game::lilFellaForm() const {
  const float a = pet.d.age;
  if (a < DROP_AGE) return F_DROPPER;
  const int stage = a < BABY_END ? 0 : a < CHILD_END ? 1 : a < TEEN_END ? 2 : 3;
  // they keep their current look until the player picks the next one
  for (int s = stage; s >= 1; s--) {
    const int c = evoChoice(s);
    if (c && c <= evoCount(s)) return evoOption(s, c - 1).form;
  }
  return F_BABY;
}

// Developer option (Settings > About, Stage select): become any look at once, wherever the fella is in life. It searches
// the ages and picks that lead to that look, replaces the ones made so far, and finishes the first-hour lessons.
bool Game::debugSetLook(Form f) {
  if (!sv.hasBlob || f < F_BABY || f >= F_COUNT) return false;
  PetData& d = pet.d;
  const float ages[5] = {600.0f, BABY_END + 60, CHILD_END + 60, TEEN_END + 60, AGE_BLORBUS + 60};
  const float age0 = d.age; const uint8_t looks0 = d.pad0[0]; const int big0 = evoChoice(4);
  for (int st = 0; st < 5; st++) for (int c = 0; c < 4; c++) for (int t = 0; t < 8; t++) for (int a = 0; a < 8; a++) {
    if ((st < 3) != (a == 0) || (st < 2) != (t == 0) || (st < 1) != (c == 0)) continue;   // (every stage up to this one picked, none after)
    d.age = ages[st]; d.pad0[0] = packLooks(c, t, a); evoSetChoice(4, st == 4 ? 1 : 0);
    if (form() != f) continue;
    d.pad2 |= 0x40FF | 0x2000;   // lessons finished, and the test nap already had (or it fires at once: a nap out of hours)
    d.sick[3] |= SF_BUG_DONE;    // (so is the starter bug)
    tutWant_ = -1; newbornT_ = 0; lastForm_ = f;   // (no grow-up animation: they just are that look now)
    pet.sleeping = false; pet.nap = 0; d.exploring = 0;
    markSeen(f);
    autosave(true);
    return true;
  }
  d.age = age0; d.pad0[0] = looks0; evoSetChoice(4, big0);   // (no path to it: nothing changes)
  return false;
}

// Developer option (Settings > About, LEVEL UP): grow up now, from whatever they are. Their age jumps to the start of
// the next stage whose look hasn't been picked (or to Big Blorbus's, for a Lil Fella that has one to grow into), so the
// look picker opens with what comes next. Not while they're locked, still in the dropper, or fully grown.
int Game::debugNextLevel() const {
  if (!sv.hasBlob || locked() || pet.d.age < DROP_AGE) return 0;
  for (int s = 1; s <= 3; s++) if (!evoChoice(s)) return s;
  if (!evoChoice(4) && bigOf(lilFellaForm(), evoChoice(1)) != F_COUNT) return 4;
  return 0;
}
bool Game::debugLevelUp() {
  const int s = debugNextLevel();
  if (!s) return false;
  static const float starts[5] = {0, BABY_END, CHILD_END, TEEN_END, AGE_BLORBUS};
  PetData& d = pet.d;
  if (d.age < starts[s]) d.age = starts[s];
  d.pad2 |= 0x40FF | 0x2000;   // lessons finished, the test nap already had, and the starter bug (as in debugSetLook)
  d.sick[3] |= SF_BUG_DONE;
  tutWant_ = -1; newbornT_ = 0;
  pet.sleeping = false; pet.nap = 0; d.exploring = 0;
  devLevelUp_ = true;          // (checkGrowth: don't wait for morning or the light)
  autosave(true);
  return true;
}

// Where their age stops for now: the start of the first stage whose look hasn't been picked (pet.cpp, ageing). They
// wait there until the player picks, so the stage after it is never reached early: no two pickers in a row after a
// long time away. (Big Blorbus has no cap: it is optional, and nothing comes after it.)
float Game::growthCap() const {
  static const float starts[3] = {BABY_END, CHILD_END, TEEN_END};
  for (int s = 1; s <= 3; s++) if (!evoChoice(s)) return starts[s - 1];
  return 1e30f;
}

// The first stage they've reached without the player having picked its look (0 = none).
int Game::pendingEvolution() const {
  const float a = pet.d.age;
  const float starts[4] = {0, BABY_END, CHILD_END, TEEN_END};
  for (int s = 1; s <= 3; s++) {
    if (locked()) return 0;                                    // LOCK: they stay as they are
    if (s == 1 && lessonsOn() && !lessonsDone()) return 0;   // a Lil Blob grows up only after trying every icon
    if (a >= starts[s] && !evoChoice(s)) return s;
  }
  // Big Blorbus: old enough, and a Lil Fella that has one to grow into
  if (!locked() && a >= AGE_BLORBUS && !evoChoice(4) && bigOf(lilFellaForm(), evoChoice(1)) != F_COUNT) return 4;
  return 0;
}

// Called every frame: the squeeze out of the dropper, the "grow" flash, and the level-up that opens the evolution picker.
void Game::checkGrowth() {
  if (!sv.hasBlob) return;
  const Form now = form();
  markSeen(now);   // the Journal
  if (lastForm_ != F_COUNT && now != lastForm_) {
    if (lastForm_ == F_DROPPER && now == F_BABY) { if (scr == S_MAIN) startAnim(AN_SQUEEZE, SQUEEZE_SECS); }
    else if (scr == S_MAIN || scr == S_ANIM) startAnim(AN_GROW, 2.0f);
    else sound(SND_LEVEL);   // (with an animation, the fanfare plays when its title appears)
    stayAwake();
  }
  lastForm_ = now;
  // A new stage waits until they're awake (and the light is on): growing up never happens in their sleep.
  if (!pendingEvolution()) devLevelUp_ = false;
  if (pendingEvolution() && scr == S_MAIN && screenOn_ && !pet.d.exploring && (devLevelUp_ || (!pet.sleeping && !lightOff()))) {
    startAnim(AN_LEVELUP, LEVELUP_SECS);   // something's happening... (the picker opens when it ends, see screenAnim)
  }
}

// ---------------------------------------------------------------------------------------------
// attention + care rules
// ---------------------------------------------------------------------------------------------
CallReason Game::callReason() const {
  if (!sv.hasBlob || form() == F_DROPPER || pet.d.exploring) return CR_NONE;
  const PetData& d = pet.d;
  if (d.hunger < 15) return CR_HUNGRY;
  if (d.fun < 15 && !pet.sleeping) return CR_BORED;
  if (pet.sick()) return CR_SICK;
  if (d.floorMess || d.droppings >= 3) return CR_MESS;
  if (pet.sleeping && !lightOff()) return CR_LIGHT;   // asleep with the light on: they want it off
  if ((sv.nightFlags & NF_CLOCK_ASK) && !pet.sleeping) return CR_CLOCK;   // the morning after 3+ wake-ups: was the clock wrong? (before UPSET: the wake-ups are likely why, and this mends it)
  if (d.resent > UPSET_RESENT) return CR_UPSET;
  // a first-hour lesson (real needs above come first, so a lesson never hides one)
  if (tutWant_ >= 0 && lessonsOn() && !(d.pad2 & (1u << tutWant_))) {
    static const CallReason lesson[IC_COUNT] = {CR_HUNGRY, CR_LIGHT, CR_BORED, CR_SICK, CR_MESS, CR_CHECK, CR_NONE, CR_HELLO};
    return lesson[tutWant_];
  }
  return CR_NONE;
}

// The icons that would fix what's wrong right now, a bit per IconId: every need at once (callReason gives only the
// most pressing), so the more that's wrong the more icons light. The lesson being asked for lights its icon too.
uint16_t Game::needIcons() const {
  if (!sv.hasBlob || form() == F_DROPPER || pet.d.exploring) return 0;
  const PetData& d = pet.d;
  uint16_t m = 0;
  if (d.hunger < 15) m |= 1u << IC_FEED;
  if (d.fun < 15 && !pet.sleeping) m |= 1u << IC_PLAY;
  if (pet.sick()) m |= 1u << IC_MEDS;
  if (d.floorMess || d.droppings >= 3) m |= 1u << IC_LITTER;
  if (pet.sleeping && !lightOff()) m |= 1u << IC_LIGHT;
  if (d.resent > UPSET_RESENT && !pet.sleeping) m |= 1u << IC_PLAY;   // upset: time together wins them back
  if (tutWant_ >= 0 && tutWant_ != IC_CALL && lessonsOn() && !(d.pad2 & (1u << tutWant_))) m |= 1u << tutWant_;
  return m;
}

// All is well (fed, happy, healthy, clean, awake, lessons over): every 20-45 minutes they have something to say.
// The call icon lights (silently; it goes out again if it isn't read within 15 minutes); a tap on it and the line
// scrolls across the top of the LCD. A real need takes the icon
// over, and the line waits. Nothing is saved: after a restart the first comes in 10 minutes.
static const char* const kChat[] = {
  "I KNOW YOU CAN SEE MY PIXELS. RUDE.",
  "DO YOU LIVE IN A RECTANGLE TOO?",
  "I DREAMT I WAS 3D. TERRIFYING.",
  "THE POOP WAS ALREADY THERE. PROBABLY.",
  "YOU'RE DOING GREAT. I READ THE CODE.",
  "WHAT IS A BATTERY AND WHY DO I FEAR IT?",
  "TELL NO ONE - YOU'RE MY FAVORITE GIANT.",
  "SOMETIMES I HEAR THE SPEAKER BREATHING.",
  "WHERE DO YOU GO WHEN THE SCREEN IS OFF?",
  "I'M NOT SMALL. YOU'RE JUST FAR AWAY.",
  "THE CLOCK AND I ARE NOT SPEAKING.",
  "I LOVE YOU MORE THAN A FULL HUNGER BAR.",
  "DON'T LOOK BEHIND THE LITTER BOX.",
  "I PRACTICED BLINKING. DID YOU NOTICE?",
  "IS IT TUESDAY? IT FEELS LIKE A TUESDAY.",
  "I NAMED MY FAVORITE DOT. IT'S GARY.",
  "YOU HAVE A NICE FACE. BIG BUT NICE.",
  "I THINK THE BACK BUTTON IS WATCHING ME.",
  "GOO GOO GOO, I GOT SOME APPLES, GOO GOO GOO, YOU GOT SOME TOO",
};
// The morning after a night of 2 or more wake-ups, one of these waits on the call icon.
static const char* const kMorning[] = {
  "WHO SET YOUR CLOCK? A RACCOON?",
  "MY CLOCK SAYS NIGHT. WHAT DOES YOURS SAY?",
  "SLEPT 2 HOURS. THANKS A LOT.",
};
// The three Big Blorbus looks have three lines of their own each (half of what they say).
static const char* const kChatBig[3][3] = {
  {"I'M NOT TOO BIG. THE SCREEN IS TOO SMALL.", "I ATE THE OTHER ONE. JUST KIDDING. MAYBE.", "EVERY DOT ON THIS SCREEN IS ME NOW."},            // Big Blobbert
  {"THE BALL IS NOT A CAGE. IT'S A LIFESTYLE.", "I'VE BEEN ROLLING SINCE BEFORE YOU WOKE UP.", "WHEEL? NO. I AM THE WHEEL."},                 // Big Ballboi
  {"MY PLANET HAS BETTER SNACKS. NO OFFENSE.", "I CAME TO STUDY YOU. YOU ARE VERY ODD.", "MEOW IS A WAR CRY WHERE I'M FROM."},              // Alien Cat
};
constexpr int kChatCount = (int)(sizeof kChat / sizeof kChat[0]);
// The tip: once the blob is 15 minutes old and the player has seen its HELLO! (the call-icon lesson), the icon
// lights with how to see the time and how to open Settings. Like every saying it makes no sound and goes out if left
// for 15 minutes; but this one comes back an hour later, until it has been read (then never again for this fella:
// pad2 bit 0x1000).
static const char kTip[] = "TAP FOR TIME. HOLD FOR SETTINGS.";
constexpr float SAYING_SECS = 900;   // a saying (and the first HELLO!) waits this long to be read, then the icon goes out
void Game::chatTick() {
  const PetData& d = pet.d;
  if (!sv.hasBlob || form() == F_DROPPER || pet.ended) {   // no fella: nothing waiting, and a new one starts afresh
    chatReady_ = chatTip_ = false; tipWait_ = 0;
    return;
  }
  if (chatReady_) {   // waiting to be read: for 15 minutes
    if ((chatAge_ += dt) >= SAYING_SECS) { if (chatTip_) tipWait_ = 3600; chatReady_ = chatTip_ = false; }
    return;
  }
  if (morningJoke_ && !pet.sleeping && !d.exploring) { chatReady_ = true; chatAge_ = 0; return; }   // about last night (chatLine)
  if (tipWait_ > 0) tipWait_ -= dt;
  if (!(d.pad2 & 0x1000) && d.age >= 900 && (d.pad2 & (1u << IC_CALL)) && tipWait_ <= 0) {
    chatTip_ = true; chatReady_ = true; chatAge_ = 0;
    return;
  }
  // (no jokes from a Lil Blob: its first hour is for the lessons and the tip)
  const bool well = form() != F_BABY && !d.exploring && !pet.sleeping && !lessonsOn() && callReason() == CR_NONE && d.hunger >= 50 && d.fun >= 50;
  if (!well) return;
  if (chatWait_ <= 0) chatWait_ = 600;
  if ((chatWait_ -= dt) > 0) return;
  chatWait_ = pet.rndRange(1200, 2700);
  chatReady_ = true; chatAge_ = 0;
}
const char* Game::chatLine() {
  if (chatTip_) { chatTip_ = false; pet.d.pad2 |= 0x1000; return kTip; }   // (read: not offered to this fella again)
  if (morningJoke_) { morningJoke_ = false; return kMorning[pet.rnd() % (sizeof kMorning / sizeof kMorning[0])]; }
  // The pool: the general lines; the tip again, once its first showing has been read; and for a Big Blorbus its own
  // three, which make up half of what it says. Numbered 0.. general, kChatCount the tip, then the Big lines.
  const Form f = form();
  const int big = f == F_BB_BLOBBERT ? 0 : f == F_BB_BALLBOI ? 1 : f == F_BB_ALIEN ? 2 : -1;
  const int general = kChatCount + ((pet.d.pad2 & 0x1000) ? 1 : 0);
  int i;
  if (big >= 0 && (pet.rnd() & 1)) i = kChatCount + 1 + (int)(pet.rnd() % 3);
  else i = (int)(pet.rnd() % general);
  if (i == chatLast_) i = i > kChatCount ? kChatCount + 1 + (i - kChatCount) % 3 : (i + 1) % kChatCount;   // never the same one twice running
  chatLast_ = i;
  return i < kChatCount ? kChat[i] : i == kChatCount ? kTip : kChatBig[big][i - kChatCount - 1];
}

// First-hour lessons: every few minutes the Lil Blob asks for the next kind of care it hasn't had yet.
// Medicine and the light are taught by the timed sickness and the sleepy nap (scheduledTick), not asked for here.
void Game::lessonTick() {
  if (!lessonsOn()) return;
  if (lessonsDone()) {   // all 7 icons with a lesson used: lessons are over
    pet.d.pad2 |= 0x4000; tutWant_ = -1;
    sound(SND_WIN); say("ALL LEARNED", 3.0f);
    return;
  }
  const float a = pet.d.age;
  if (tutWant_ >= 0) {
    if (!(pet.d.pad2 & (1u << tutWant_))) return;          // still waiting for that icon (HELLO! too: it waits as long as it takes)
    tutWant_ = -1; tutNext_ = a + pet.rndRange(150, 270);   // answered: the next one in a few minutes
    return;
  }
  if (newbornT_ > 0 && SQUEEZE_SECS + NEWBORN_AWAKE - newbornT_ < 6.1f) return;   // the first HELLO! comes 1-2 s after the drop splats (5.0 s into the squeeze)
  if (tutNext_ <= 0) tutNext_ = a + 60;
  if (a < tutNext_ || pet.d.exploring || pet.sleeping) return;   // asked only while they're awake
  static const uint8_t order[5] = {IC_CALL, IC_FEED, IC_LITTER, IC_PLAY, IC_METER};
  int want = -1;
  for (int i = 0; i < 5; i++) if (!(pet.d.pad2 & (1u << order[i]))) { want = order[i]; break; }
  if (want < 0) return;
  // set the scene so the icon really does something
  switch (want) {
    case IC_FEED: if (pet.d.hunger > 10) pet.d.hunger = 10; break;
    case IC_PLAY: if (pet.d.fun > 10) pet.d.fun = 10; break;
    case IC_LITTER: if (!pet.d.droppings && !pet.d.floorMess) return; break;   // waits for a real poop
    default: break;
  }
  tutWant_ = want;
  sound(SND_COO);   // (HELLO! too: the jokes and the tip are silent, but the lessons wait on this one)
}

// Their sleep hours: the young sleep longest. Lil Blob 8pm-10am, Lil Blub 9pm-9am, Lil Blunkus 9:30pm-8:30am,
// Lil Fella 10pm-8am.
void Game::bedtime(int& startMin, int& endMin) const {
  const int st = stageOfForm(form());
  if (st == 0) { startMin = 20 * 60; endMin = 10 * 60; }
  else if (st == 1) { startMin = 21 * 60; endMin = 9 * 60; }
  else if (st == 2) { startMin = 21 * 60 + 30; endMin = 8 * 60 + 30; }
  else { startMin = 22 * 60; endMin = 8 * 60; }
}
float Game::nightSecs() const { int st, en; bedtime(st, en); return (float)((en - st + 24 * 60) % (24 * 60)) * 60.0f; }
bool Game::isNight(int h, int m) const {
  int st, en; bedtime(st, en);
  const int t = h * 60 + m;
  return t >= st || t < en;
}

// Timed events of growing up (game seconds, so debug speed works). They only start while they're awake.
void Game::scheduledTick() {
  PetData& d = pet.d;
  const float a = d.age;
  const bool awake = !pet.sleeping && !d.exploring && form() != F_DROPPER;
  // the starter bug: once, inside the first 5 minutes (the medicine lesson; it doesn't count as one of their sicknesses).
  // After that they only get sick from going hungry, a night with the light on, a full litter box or overfeeding (pet.cpp).
  // While the lessons are on, both tests have to be passed for real before "ALL LEARNED": the bug cured with
  // medicine, the light turned off while they nap (doIcon marks them). So neither is skipped: each waits until
  // they're awake, and comes round again if it was missed.
  const bool learning = lessonsOn();
  const bool needMeds = learning && !(d.pad2 & (1u << IC_MEDS)), needLight = learning && !(d.pad2 & (1u << IC_LIGHT));
  if (!(d.sick[3] & SF_BUG_DONE)) {
    if (d.nextSick <= 0) d.nextSick = pet.rndRange(150, SICK_BUG_BY);
    if ((a >= d.nextSick && awake) || (!needMeds && a >= SICK_BUG_BY + 60)) {   // (not learning, and asleep or out at the time: it's skipped)
      d.sick[3] |= SF_BUG_DONE;
      if (awake && (needMeds || a < SICK_BUG_BY + 60)) pet.getSick(SICK_BUG, true);
    }
  } else if (needMeds && awake && !pet.sick()) {
    pet.getSick(SICK_BUG, true);   // the bug went by without a dose of medicine (an older save, or it was skipped): here's another
  }
  // the sleepy nap, a few minutes after the bug (6-9 minutes old): they want the light off (the light lesson).
  // A nap slept through with the light left on doesn't teach it: another comes 3 minutes after they wake.
  if (!d.sleepyMin) d.sleepyMin = (uint16_t)pet.rndRange(6, 9.99f);
  if (learning && !needLight) d.pad2 |= 0x2000;   // already learned (the light turned off on a real night's sleep): no test nap needed
  if (needLight && !(d.pad2 & 0x2000) && d.sleepyMin > 10 && a < d.sleepyMin * 60.0f)   // (a save from when the nap came at 45-58 minutes)
    d.sleepyMin = (uint16_t)(a / 60.0f + 2);
  if (!(d.pad2 & 0x2000) && a >= d.sleepyMin * 60.0f && awake) {
    d.pad2 |= 0x2000;
    pet.nap = TEST_NAP_SECS;
    sound(SND_YAWN);
  } else if (needLight && (d.pad2 & 0x2000) && awake && pet.nap <= 0 && a >= d.sleepyMin * 60.0f + 60.0f) {
    d.pad2 &= (uint16_t)~0x2000u;
    d.sleepyMin = (uint16_t)(a / 60.0f + 3);
  }
}

// Runs once per game second (so debug fast-forward works).
void Game::careTick(float s) {
  if (!sv.hasBlob || form() == F_DROPPER) return;
  lessonTick();
  scheduledTick();
  // a call left alone for 15 minutes counts as a care mistake (once per call)
  const CallReason r = callReason();
  const bool bugOnly = r == CR_SICK && pet.sickStack() <= pet.lessonBugs();   // the starter bug is a lesson, never a mistake (a bug from a full box is)
  const bool neglect = (r == CR_HUNGRY || r == CR_BORED || r == CR_MESS || r == CR_LIGHT || r == CR_SICK) && !bugOnly;
  if (neglect && r != lastCall_) neglectT_ = 0;   // a new kind of call starts its own clock
  if (neglect) {
    neglectT_ += s;
    // the first mistake after 15 minutes, then one more for every further hour they're left like this
    if (neglectT_ >= NEGLECT_LIMIT) { neglectT_ -= HOUR; if (pet.d.pad1[0] < 250) pet.d.pad1[0]++; }
  } else neglectT_ = 0;
  if (r != lastCall_) {
    if (r != CR_NONE) sound(SND_COO_SOFT);
    lastCall_ = r;
  }
}

// ---------------------------------------------------------------------------------------------
// input / clock / power
// ---------------------------------------------------------------------------------------------
// A tap is a press + release that stays within TOUCH_TAP_SLOP (or TOUCH_QUICK_SLOP for a quick tap). Hit tests use
// where the finger went down. Holding still for TOUCH_LONG_MS is a long press (fires once).
void Game::updateInput(bool down, int x, int y) {
  in.pressed = in.released = in.tap = in.longPress = false;
  if (down && !in.down) { in.pressed = true; in.px = x; in.py = y; in.downMs = nowMs; in.longDone = false; in.maxMove = 0; in.sumX = in.sumY = 0; in.nSamp = 0; }
  if (down) {
    in.x = x; in.y = y; in.heldMs = (int)(nowMs - in.downMs);
    in.sumX += x; in.sumY += y; in.nSamp++;
    in.ax = (int)(in.sumX / in.nSamp); in.ay = (int)(in.sumY / in.nSamp);
    const int mv = abs(x - in.px) > abs(y - in.py) ? abs(x - in.px) : abs(y - in.py);
    if (mv > in.maxMove) in.maxMove = mv;   // the whole path counts: a scrub that comes back to the start is not a tap
  }
  const bool still = in.maxMove <= TOUCH_TAP_SLOP;
  if (down && still && !in.longDone && in.heldMs >= TOUCH_LONG_MS) { in.longPress = true; in.longDone = true; }
  if (!down && in.down) {
    in.released = true;
    in.tap = !in.longDone && (still || (in.heldMs < TOUCH_QUICK_MS && in.maxMove <= TOUCH_QUICK_SLOP));
  }
  in.down = down;
}

void Game::updateClock() {
  DateTime d;
  if (plat->rtcGet(d)) { clockOk = true; epoch = toEpoch(d) + turboOffset_; }
  else { clockOk = false; epoch = sv.fallbackClock + (nowMs / 1000) + turboOffset_; }
  DateTime n = fromEpoch(epoch);
  hour = n.hour;
  minute = n.minute;
}

void Game::backHomeForSleep() {
  if (!sv.hasBlob) return;
  if (scr == S_MENU || scr == S_METER || scr == S_DODGE || scr == S_JUMP || scr == S_ORBIT || scr == S_POP || scr == S_YEET || scr == S_SCRUB || scr == S_LOCK || scr == S_WAKE || scr == S_SETTINGS || scr == S_CONFIRM) setScreen(S_MAIN);
}

bool Game::onGameCard() const {
  switch (scr) {
    case S_DODGE: return dg_.phase == 1 && dg_.card > 0;
    case S_JUMP: return jp_.phase == 1 && jp_.card > 0;
    case S_ORBIT: return orb_.phase == 1 && orb_.card > 0;
    case S_POP: return pop_.card > 0;
    case S_YEET: return yt_.phase == 0;
    default: return false;
  }
}
bool Game::cardDimmed() const {
  const uint32_t offMs = autoOffMs();
  return offMs && onGameCard() && gameIdle_ * 1000 >= offMs;
}

void Game::updatePower() {
  // left untouched for a few seconds: the screen goes off (unless Settings says never). The motion sensor is not
  // used any more (it is switched off, see hal), so this no longer waits for the device to be laid flat.
  // Not during setup, a game or the look picker; a tap or the button turns it on again.
  const uint32_t offMs = autoOffMs();
  if (screenOn_ && scr == S_ANIM) idleSec = 0;   // an animation counts as something happening: it is never cut off part-way
  if (screenOn_ && offMs && plat->idleAutoOff() && !in.down && idleSec * 1000 >= offMs &&
      (scr == S_MAIN || scr == S_MENU || scr == S_METER || (scr == S_ANIM && an_ != AN_MEDS))) {
    backHomeForSleep();
    screenOn_ = false;
  }
  static const uint8_t kLevels[5] = {20, 50, 100, 150, 220};
  uint8_t base = kLevels[(sv.brightness < 1 ? 1 : (sv.brightness > 5 ? 5 : sv.brightness)) - 1];
  const bool setup = scr == S_SETUP_CLOCK || scr == S_SETUP_NAME || scr == S_TITLE || scr == S_ENDING;
  // games keep the screen bright while they're played (an untouched game goes home after GAME_IDLE_SECS)
  bool keepOn = setup || scr == S_DODGE || scr == S_JUMP || scr == S_ORBIT || scr == S_EVOLVE || scr == S_YEET || scr == S_POP || scr == S_SCRUB;
  if (keepOn && !setup && idleSec > 120.0f) keepOn = false;   // (the picker: games go home after GAME_IDLE_SECS anyway)
  if (!keepOn && idleSec > 90.0f && offMs) {   // untouched for 1.5 minutes: off (unless Auto off is Never: on, at full brightness)
    if (screenOn_) backHomeForSleep();
    screenOn_ = false;
  } else if ((!keepOn && idleSec > 20.0f && offMs) || cardDimmed()) {   // untouched for 20 s (a game's how-to card: Auto off's time): dimmed (not with Auto off on Never: that keeps the set brightness)
    bright_ = (uint8_t)(base * 15 / 100 < 8 ? 8 : base * 15 / 100);
  } else {
    bright_ = base;
  }
  if (!screenOn_) bright_ = 0;
}

// ---------------------------------------------------------------------------------------------
// simulation
// ---------------------------------------------------------------------------------------------
SimCtx Game::ctx(bool away) const {
  SimCtx c;
  c.night = isNight(hour, minute);
  c.lightOff = lightOff();
  c.away = away;
  c.locked = locked();
  c.newborn = newbornT_ > 0;   // the first 30 minutes after the drop: bedtime doesn't count yet (naps do)
  c.ageCap = growthCap();
  c.nightLen = nightSecs();
  { int st, en; bedtime(st, en); c.untilNight = (float)((st - (hour * 60 + minute) + 24 * 60) % (24 * 60)) * 60.0f; }   // (the clock's minute: up to a minute more than is really left)
  return c;
}

void Game::stepSim(float seconds, bool away) {
  if (form() == F_DROPPER) return;   // the dropper waits for you to push it
  if (pet.ended) return;             // their life is over and the ending is waiting for you to look (handleEvents)
  if (pet.upLate && scr != S_MAIN && pet.upT < 10) pet.upT = 10;   // woken in the night: they stay up while you feed them or play
  pet.tick(seconds, ctx(away));
  if (newbornT_ > 0) newbornT_ -= seconds;
  careTick(seconds);
  nightTick();
}

// After a night of wake-ups (nightWake), in the morning: 3 or more and the call icon asks CLOCK? for the day (setting
// the clock then gives the night's trust back, once a fella: pageClock); 2 or more and they have a joke about it.
// When the next night comes the question goes.
void Game::nightTick() {
  if (!sv.hasBlob) return;
  if (isNight(hour, minute)) {
    if (sv.nightFlags & NF_CLOCK_ASK) { sv.nightFlags = (uint8_t)(sv.nightFlags & ~NF_CLOCK_ASK); sv.wakeLoss = 0; }
    return;
  }
  if (!sv.nightWakes) return;
  if (sv.nightWakes >= WAKE_CLOCK_AT && !(sv.nightFlags & NF_FORGIVEN)) sv.nightFlags |= NF_CLOCK_ASK;
  else sv.wakeLoss = 0;
  if (sv.nightWakes >= 2) morningJoke_ = true;
  sv.nightWakes = 0;
}

void Game::simulate(float seconds, bool away) {
  int n = (int)seconds;
  for (int i = 0; i < n; i++) {
    turboOffset_++;
    epoch++;
    DateTime d = fromEpoch(epoch);
    hour = d.hour; minute = d.minute;
    stepSim(1.0f, away);
    handleEvents();
    if (!sv.hasBlob) break;
    checkGrowth();
  }
}

void Game::updateSim() {
  tummyTick();
  simAccum_ += dt;
  clockT_ += dt;
  if (clockT_ >= 1.0f) { clockT_ = 0; updateClock(); }
  int guard = 0;
  while (simAccum_ >= 1.0f && guard++ < 8) {
    simAccum_ -= 1.0f;
    if (!sv.hasBlob) continue;
    for (int k = 0; k < timeScale; k++) {
      if (k > 0) {
        turboOffset_++;
        epoch++;
        DateTime d = fromEpoch(epoch);
        hour = d.hour; minute = d.minute;
      }
      stepSim(1.0f, false);
      if (timeScale > 1) handleEvents();
      if (pet.ended || !sv.hasBlob) break;
    }
  }
  saveT_ += dt;
  if (saveCool_ > 0) saveCool_ -= dt;
  if (saveT_ > 180.0f) autosave(false);
}

// The secret looks have voices of their own: the two big ones the small ones' voice pitched down, the Alien Cat a
// meow (scene_sounds.inc). Everything that isn't their voice stays as it is.
static Sound voiceOf(Sound s, Form f) {
  if (f != F_BB_BLOBBERT && f != F_BB_BALLBOI && f != F_BB_ALIEN) return s;
  const int who = f == F_BB_BLOBBERT ? 0 : f == F_BB_BALLBOI ? 1 : 2;
  static const Sound VOICE[][4] = {   // the shared one, then Big Blobbert's, Big Ballboi's, the Alien Cat's
    {SND_COO_SOFT, SND_V_BIGBBT_COO_SOFT, SND_V_BIGBALL_COO_SOFT, SND_V_ALIEN_COO_SOFT},
    {SND_COO, SND_V_BIGBBT_COO, SND_V_BIGBALL_COO, SND_V_ALIEN_COO},
    {SND_YAWN, SND_V_BIGBBT_YAWN, SND_V_BIGBALL_YAWN, SND_V_ALIEN_YAWN},
    {SND_SAD, SND_V_BIGBBT_SAD, SND_V_BIGBALL_SAD, SND_V_ALIEN_SAD},
    {SND_GRUMBLE, SND_V_BIGBBT_GRUMBLE, SND_V_BIGBALL_GRUMBLE, SND_V_ALIEN_GRUMBLE},
    {SND_SICK, SND_V_BIGBBT_SICK, SND_V_BIGBALL_SICK, SND_V_ALIEN_SICK},
  };
  for (const auto& v : VOICE) if (v[0] == s) return v[1 + who];
  return s;
}

// A plain tap's bloop waits a frame: if the tap did something with a sound of its own (a menu opening, a
// refusal, a pop), that sound plays instead of both on top of each other.
void Game::sound(Sound s) {
  if (s == SND_TAP) { tapPending_ = true; return; }
  tapPending_ = false;
  if (sv.volume > 0 && timeScale == 1) plat->playSound(sv.hasBlob ? voiceOf(s, form()) : s, sv.volume);
}

// A trip to the box that happened but won't be shown. Slosh's lump went with it: taken out of him now, unless he is
// on show this very moment (asleep with the light on, say), where a lump vanishing would be a jump: then he keeps it
// for his next trip.
void Game::dropPotty() {
  pottyPending_ = 0;
  if (!(screenOn_ && (scr == S_MAIN || scr == S_ANIM) && !lightOff())) setFill(0);
}

void Game::setScreen(Screen s) {
  prev_ = scr;
  scr = s;
  scrT_ = 0;
  in.tap = false;
  in.pressed = false;
  in.longPress = false;
  menuPress_ = -1;
  devTaps_ = 0;
  if (s == S_MAIN) selIcon_ = -1;
}

void Game::handleEvents() {
  Event e;
  while (pet.pop(e)) {
    switch (e.type) {
      // Nobody is looking (the screen is off): the ending waits, and plays from its start when the screen next comes
      // on (frame). It used to play to a dark screen, and you came back to the dropper already waiting.
      // (Saved as they are at that moment, so a restart before you look ends the same way.)
      case EV_ENDING: if (screenOn_) endLife(e.arg); else { offlineEnding_ = e.arg; autosave(true, true); } return;
      case EV_POOP:
        if (scr != S_MAIN) sound(SND_PLOP);   // (on the home screen you see them go: the sounds are in the animation)
        // they trot over to the box (or protests on the floor) if you're watching
        pottyPending_ = e.arg; pottyN_ = e.arg2 < 1 ? 1 : e.arg2; pottyAge_ = 0;   // shown as soon as you're on the home screen
        break;
      case EV_SICK:
        if (!e.arg2 && sv.sickCount < 255) sv.sickCount++;   // (the lesson bug isn't counted)
        sound(SND_SICK); stayAwake();   // the sick icon shows: they need medicine
        break;
      case EV_GIFT_BACK: if (e.arg2) { sound(SND_BOING); say("GIFT!"); } break;
      case EV_EXPLORE_GO: sound(SND_COO_SOFT); say("EXPLORING", 3); break;
      case EV_WARN: sound(SND_SAD); break;
      case EV_WOKE_ANGRY: sound(SND_GRUMBLE); say(e.arg ? "YAWN" : "GRR!"); break;
      // morning: the light comes on (woken in the night - fed, say - it stays off); a newborn up from its test nap at night
      // gets the light too, they're not in bed yet
      case EV_WAKE: if (!isNight(hour, minute) || newbornT_ > 0) { setLight(false); sound(SND_COO_SOFT); } break;
      case EV_SLEEP: if (isNight(hour, minute)) sound(SND_YAWN); break;   // bedtime
      default: break;
    }
  }
}

// ---------------------------------------------------------------------------------------------
// main frame
// ---------------------------------------------------------------------------------------------
bool Game::frame(Frame& f, bool touchDown, int physX, int physY) {
  uint32_t now = plat->millis();
  float d = nowMs ? (now - nowMs) / 1000.0f : 0.033f;
  if (d < 0.001f) d = 0.001f;
  // No frames for two minutes or more (a browser tab left in the background: the page stops drawing): that was time
  // away, and it is charged like time switched off. (It used to pass as one frame: a free pause.)
  const uint32_t gapMs = nowMs ? now - nowMs : 0;
  // (Screen off, the device wakes about once a second, so a frame can be a second long there: all of it counts, up
  // to 5 s. Screen on, a long frame is a hiccup and is cut to 0.1 s so nothing jumps.)
  const float dMax = screenOn_ ? 0.1f : 5.0f;
  if (d > dMax) d = dMax;
  dt = d;
  nowMs = now;
  if (gapMs >= 120000u && sv.hasBlob && scr != S_ENDING) {
    const uint32_t before = epoch;
    updateClock();
    if (clockOk && epoch > before && epoch - before >= 120) {
      backHomeForSleep();
      sv.lastSeen = before;
      applyOfflineCatchUp();   // (an ending in that time plays once the screen is on: below)
    }
  }
  if (tapPending_) { tapPending_ = false; if (sv.volume > 0 && timeScale == 1) plat->playSound(SND_TAP, sv.volume); }
  anim_ += dt;
  if (screenOn_ || scr != S_ENDING) scrT_ += dt;   // (an ending stands still while the screen is off: none of it is missed)
  if (pet.d.exploring) walkT_ += dt; else walkT_ = 0;   // out exploring: how far along the walk they are
  idleSec += dt;
  // The time covers the words at the top (drawMain): they wait while it shows, and carry on from where they were
  // when it goes, so a look at the clock doesn't cost you a HUNGRY or half of a scrolling line.
  if (clockShowT_ > 0) clockShowT_ -= dt;
  else {
    if (msgT_ > 0) msgT_ -= dt;
    if (longMsg_) longT_ += dt;
  }
  chatTick();
  battTick();
  if (petCd_ > 0) petCd_ -= dt;

  // PWR / BOOT button: screen off / on
  bool justOff = false;
  if (plat->powerButton()) {
    if (screenOn_) {
      backHomeForSleep();
      screenOn_ = false; idleSec = 200.0f; offByButton_ = true;
      in.down = false; swallow_ = touchDown;
      justOff = true;
      autosave(true, true);
    } else { wake(); swallow_ = true; }
  }
  // Plugging in the charger can make the touch chip report a finger that isn't there. So with the screen off, a touch
  // as USB power arrives (and for PLUG_GUARD seconds after) doesn't wake it: the screen stays as it was. The touch can
  // get in first, before the power chip has noticed: so for PLUG_LATE seconds after a touch lights the screen, power
  // arriving (with no press since) puts it out again.
  if (plugT_ > 0) plugT_ -= dt;
  usbLookT_ -= dt;
  if (!screenOn_ || darkWakeT_ > 0 || usbLookT_ <= 0) {   // screen off or just lit: every frame, so it's a fresh look
    usbLookT_ = 1.0f;
    const bool usb = plat->usbPower();
    if (usb && usbWas_ == 0) {
      plugT_ = PLUG_GUARD;
      if (darkWakeT_ > 0 && screenOn_) { screenOn_ = false; idleSec = 200.0f; swallow_ = touchDown; darkWakeT_ = 0; }
    }
    usbWas_ = usb;
  }
  if (darkWakeT_ > 0) darkWakeT_ = touchDown && !swallow_ ? 0 : darkWakeT_ - dt;   // (a new press: someone is there)
  if (!screenOn_ && plugT_ > 0 && touchDown) swallow_ = true;   // (ignored until it lets go)
  // the touch that wakes the screen only wakes it (it doesn't also press whatever is under the finger)
  // (Put out with the button, the screen stays out whatever touches it, in a pocket say: only a button brings it back.
  // Gone out by itself, a touch does.)
  if (!justOff && !screenOn_ && touchDown && !in.down && !offByButton_ && !swallow_) { wake(); swallow_ = true; darkWakeT_ = PLUG_LATE; }
  if (!screenOn_ && offByButton_) touchDown = false;   // (and a touch then does nothing at all)
  if (swallow_) { if (!touchDown) swallow_ = false; touchDown = false; }
  updateInput(touchDown, physX / 2, physY / 2);
  if (in.down || in.released) wake();
  // a game left untouched: after GAME_IDLE_SECS it's put away (and the screen can rest). On its how-to card it dims
  // after Auto off's time and goes home CARD_HOME_SECS after that; with Auto off on Never the card stays up.
  {
    const bool game = scr == S_DODGE || scr == S_JUMP || scr == S_ORBIT || scr == S_POP || scr == S_YEET || scr == S_SCRUB;
    const uint32_t offMs = autoOffMs();
    const float limit = !onGameCard() ? GAME_IDLE_SECS : offMs ? offMs / 1000.0f + CARD_HOME_SECS : -1.0f;
    if (!game || in.down || scr != gameScr_) gameIdle_ = 0;
    else if ((gameIdle_ += dt) >= limit && limit > 0) { gameIdle_ = 0; setScreen(S_MAIN); }
    gameScr_ = scr;
  }

  updateSim();
  handleEvents();
  if (offlineEnding_ && screenOn_) endLife(offlineEnding_);   // an ending that was waiting for the screen: it plays now
  checkGrowth();
  if (pottyPending_) {
    pottyAge_ += dt;
    if (pottyAge_ > 600 || !sv.hasBlob) dropPotty();   // too long ago to show
    else if (pet.sleeping) dropPotty();   // never show an awake trip to the box while they sleep
    else if (screenOn_ && scr == S_MAIN && !lightOff() && !pet.d.exploring && form() != F_DROPPER) {
      // a trip to the box: the look's own routine (pottyfx); a protest on the floor: the grumpy squat (view.cpp)
      anPottyN_ = pottyPending_ == 1 ? pottyN_ : 1;
      anPottyX0_ = (int)blobX_;
      // Slosh: the trip carries on from the picture home is showing, and the lump in him is what he leaves there
      anPottyFrom_ = pottyfx::From();
      if (form() == F_TN_SLOSH) { const slosh::Look L = sloshLook(); anPottyFrom_.fill = fill(); anPottyFrom_.turn = L.turn; anPottyFrom_.q = L.q; anPottyFrom_.v = sloshV_; }
      if (form() == F_AD_BOOP) anPottyFrom_.seed = pet.rnd();
      setFill(0);
      const float len = pottyPending_ == 1 ? pottyfx::duration((int)form(), anPottyN_, anPottyX0_) : 2.8f;
      startAnim(AN_POTTY, len, pottyPending_); pottyPending_ = 0; pottyN_ = 1;
    }
  }
  updatePower();

  if (!screenOn_) {
    if (dirty_) { autosave(true, true); dirty_ = false; }
    return false;
  }
  dirty_ = true;

  // a long press on the LCD opens Settings in the middle of an animation or an ending too (the home screen's own
  // long press is in mainInput); see openSettings
  if ((scr == S_ANIM || scr == S_ENDING) && in.longPress) { int dx, dy; if (inMatrix(in.px, in.py, dx, dy)) openSettings(); }

  // BACK, top right, leaves any game (the game itself ignores a touch that began there: see onBack)
  if (isGameScreen(scr) && in.tap && backAt(in.px, in.py)) { sound(SND_BACK); setScreen(S_MAIN); }

  const bool lcdScreen = scr >= S_MAIN && scr <= S_ENDING;
  if (lcdScreen) {
    const bool gameView = isGameScreen(scr);   // the games have the whole screen: a taller LCD, no icons, a BACK button
    m_.h = gameView ? GAME_MH : MH; m_.y0 = gameView ? GAME_MY : MY;
    m_.clear();
    switch (scr) {
      case S_MAIN: drawMain(true); break;
      case S_MENU: screenMenu(); break;
      case S_ANIM: screenAnim(); break;
      case S_METER: screenMeter(); break;
      case S_DODGE: screenDodge(); break;
      case S_JUMP: screenJump(); break;
      case S_ORBIT: screenOrbit(); break;
      case S_EVOLVE: screenEvolve(); break;
      case S_POP: screenPop(); break;
      case S_YEET: screenYeet(); break;
      case S_SCRUB: screenScrub(); break;
      case S_LOCK: screenLock(); break;
      case S_WAKE: screenWake(); break;
      case S_ENDING: screenEnding(); break;
      default: break;
    }
    f.clear(SH_BG);
    const bool tall = gameView && isGameScreen(scr);   // (not on the frame it is left on: that one is the ordinary screen again)
    if (!tall) { m_.h = MH; m_.y0 = MY; }
    if (tall) drawGameBack(f); else drawIcons(f);
    const bool choice = tall && endChoice_; endChoice_ = false;
    const bool dark = lightOff() && sv.hasBlob && (scr == S_MAIN || scr == S_ANIM);
    m_.render(f, dark ? SH_MID : SH_FAINT, dark ? SH_MID : SH_BG);
    f.roundFrame(MX - 4, m_.y0 - 4, MW * DOT + 7, m_.h * DOT + 7, SH_FAINT);
    if (choice) endButtons(f);
  } else {
    f.clear(SH_BG);
    devHook();
    switch (scr) {
      case S_SETUP_CLOCK: pageClock(f); break;
      case S_SETUP_NAME: pageName(f); break;
      case S_TITLE: pageTitle(f); break;
      case S_SETTINGS: pageSettings(f); break;
      case S_CONFIRM: pageConfirm(f); break;
      case S_FRIENDS: pageFriends(f); break;
      case S_JOURNAL: pageJournal(f); break;
      case S_ABOUT: pageAbout(f); break;
      case S_POWER: pagePower(f); break;
      case S_DEV: pageDev(f); break;
      default: scr = S_MAIN; break;
    }
  }
  if (showTouch && in.down) {   // touch check: a ring where the controller says the finger is, plus its coordinates
    f.ring(in.x, in.y, 5, SH_INK);
    f.ring(in.x, in.y, 7, SH_BG);
    f.set(in.x, in.y, SH_INK);
    char b[24];
    snprintf(b, sizeof b, "%d,%d", in.x * 2, in.y * 2);
    f.rect(W / 2 - 30, 2, 60, 10, SH_BG);
    f.textCenter(W / 2, 3, b, SH_INK);
  }
  return true;
}

// The games' BACK button: the whole top right corner above the LCD (generous, for a fingertip).
constexpr int BACK_X = 126, BACK_Y = 8, BACK_W = 38, BACK_H = 15;   // where it is drawn (logical px), clear of the screen's rounded corner
// A game is over and its result is up: REPLAY (the same game again, from its start), top left, the twin of BACK.
// Its touch area is the whole top left corner above the LCD, as BACK's is the top right. (There was a QUIT button
// too, under the LCD beside REPLAY: BACK does that.)
constexpr int REPLAY_X = W - BACK_X - BACK_W, REPLAY_W = 50;   // as far from the left edge as BACK is from the right
static bool replayAt(int px, int py) { return px < W / 2 - 12 && py < GAME_MY - 4; }
void Game::endButtons(Frame& f) {
  const bool on = replayAt(in.px, in.py);
  const uint8_t sh = in.down && on ? SH_INK : SH_MID;
  f.roundFrame(REPLAY_X, BACK_Y, REPLAY_W, BACK_H, sh);
  f.text(REPLAY_X + 8, BACK_Y + 4, "REPLAY", sh);
  if (!in.tap || !on) return;
  sound(SND_TAP);
  switch (scr) {
    case S_DODGE: memset(&dg_, 0, sizeof dg_); setScreen(S_DODGE); break;
    case S_JUMP: memset(&jp_, 0, sizeof jp_); setScreen(S_JUMP); break;
    case S_ORBIT: memset(&orb_, 0, sizeof orb_); setScreen(S_ORBIT); break;
    case S_POP: startPop(); break;
    case S_YEET: startYeet(); break;
    default: setScreen(S_MAIN); break;
  }
}

bool Game::backAt(int px, int py) { return px >= W / 2 + 12 && py < GAME_MY - 4; }
bool Game::onBack() const { return isGameScreen(scr) && backAt(in.px, in.py); }

// The games' screen furniture, in place of the icons: BACK, top right (it goes dark while a finger is on it).
void Game::drawGameBack(Frame& f) {
  const uint8_t sh = in.down && backAt(in.px, in.py) ? SH_INK : SH_MID;
  f.roundFrame(BACK_X, BACK_Y, BACK_W, BACK_H, sh);
  f.text(BACK_X + 8, BACK_Y + 4, "BACK", sh);
}

// LOCK: on or off. Unlocking just lets time run on again from where it stopped: health, trust, weight and sadness
// are left exactly as they were. (It used to top a neglected fella up, which made lock-then-unlock a free rescue.)
void Game::setLocked(bool on) {
  pet.d.pad0[1] = on ? 1 : 0;
  autosave(true);
}

}  // namespace lf
