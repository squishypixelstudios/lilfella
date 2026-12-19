#include "pet.h"
#include <string.h>
#include <math.h>

namespace lf {

// Trust lost per hour of each kind of neglect (they add up). Trust is 0-100, shown as four hearts of 25 (HEART).
static constexpr float HEART = 25.0f;
static constexpr float TRUST_STARVING = 0.13f * HEART;   // hunger at 0
static constexpr float TRUST_HUNGRY = 0.05f * HEART;     // hunger below 20 (but above 0)
static constexpr float TRUST_BORED = 0.13f * HEART;      // fun below 10
static constexpr float TRUST_MESS_1 = 0.05f * HEART;     // a floor mess left more than 20 minutes: 1 pile...
static constexpr float TRUST_MESS_4 = 0.21f * HEART;     // ...up to 4 piles (in even steps between)
static constexpr float TRUST_BOX_3 = 0.05f * HEART;      // the litter box holding 3 (not cleaned since it had 2)
static constexpr float TRUST_BOX_4 = 0.10f * HEART;      // ...4 or more
static constexpr float TRUST_BOX_FULL = 0.26f * HEART;   // ...full (BOX_MAX)
static constexpr float BOX_FULL_SICK = 0.10f;            // the chance of a bug each time they use a full box
static constexpr float TRUST_FRAIL = 0.27f * HEART;      // health below 10
static constexpr float TRUST_GOOD = 0.20f * HEART;       // won back per hour of good care

static inline float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

// piecewise-linear table over age in hours
static float byAge(float age, const float (*pts)[2], int n) {
  const float h = age / HOUR;
  if (h <= pts[0][0]) return pts[0][1];
  for (int i = 1; i < n; i++)
    if (h < pts[i][0]) return pts[i - 1][1] + (pts[i][1] - pts[i - 1][1]) * (h - pts[i - 1][0]) / (pts[i][0] - pts[i - 1][0]);
  return pts[n - 1][1];
}
// How often they go to the box, by stage (awake minutes between trips): Lil Blob 3, Lil Blub 120, Lil Blunkus 180,
// Lil Fella 240, Big Blorbus / last stages 300. A trip leaves 1 poop, sometimes 2, now and then 3 (see poopsPerTrip).
float poopInterval(float age) {
  return 60.0f * (age < AGE_BLUB ? 3.0f : age < AGE_JUNIOR ? 120.0f : age < AGE_ADULT ? 180.0f : age < AGE_BLORBUS ? 240.0f : 300.0f);
}
// Poops in one trip, from a 0-1 roll: 1 (65%), 2 (27%), 3 (8%, rare). A Lil Blob's are always one at a time.
int poopsPerTrip(float age, float roll) {
  if (age < AGE_BLUB) return 1;
  return roll < 0.08f ? 3 : roll < 0.35f ? 2 : 1;
}
// Fullness and Happy: about an hour from full to empty for a Lil Blob, ~2-3 h for a Lil Blub,
// ~5 h for a Lil Blunkus, ~9 h for a grown Lil Fella.
float drainScale(float age, bool fun) {
  static const float h[][2] = {{0, 9.5f}, {1, 9.5f}, {2, 6}, {12, 4}, {24, 3}, {72, 1.5f}, {96, 1}};
  static const float f[][2] = {{0, 13}, {1, 13}, {2, 8}, {12, 5}, {24, 4}, {72, 2}, {96, 1}};
  return fun ? byAge(age, f, 7) : byAge(age, h, 7);
}

const char* endingName(uint8_t e) {
  switch (e) {
    case END_RECYCLED: return "Recycled";
    case END_RAN_AWAY: return "Lost trust";
    case END_DISSOLVED: return "Overfed";   // (weight is hidden from the player: no word for it on screen)
    case END_SICK: return "Too sick";
    case END_SAD: return "Too sad";
    case END_RESET: return "Started over";
    default: return "-";
  }
}

void Pet::newPet(uint32_t seed, const char* name) {
  memset(&d, 0, sizeof(d));
  restAcc = upAcc = 0; wearAcc = 0; petAcc = 0; upLate = false; upT = 0;
  strncpy(d.name, name, sizeof(d.name) - 1);
  d.hunger = 20; d.fun = 20; d.health = 100; d.chonk = 34; d.resent = 50;   // a new Lil Blob arrives hungry, bored and unsure of you (trust at half): lots to do
  rng = seed * 2654435761u + 0x9E3779B9u;
  if (!rng) rng = 1;
  for (int i = 0; i < 5; i++) rnd();
  d.digestTimer = rndRange(90.0f, 180.0f);   // the first one comes within 3 minutes
  d.exploreTimer = rndRange(3 * HOUR, 6 * HOUR);
  sleeping = false; nap = 0; ended = false; sadAcc = 0;
  grump = 0; disturbCd = 0; lastWarn = 0;
  qh_ = qt_ = 0;
}

void Pet::push(EventType t, int a, int b) {
  q_[qt_] = {t, (int16_t)a, (int16_t)b};
  qt_ = (uint8_t)((qt_ + 1) % QN);
  if (qt_ == qh_) qh_ = (uint8_t)((qh_ + 1) % QN);
}
bool Pet::pop(Event& e) {
  if (qh_ == qt_) return false;
  e = q_[qh_];
  qh_ = (uint8_t)((qh_ + 1) % QN);
  return true;
}

Stage Pet::stage() const {
  if (d.age < AGE_JUNIOR) return STAGE_YOUNG;
  if (d.age < AGE_ADULT) return STAGE_JUNIOR;
  if (d.age < AGE_SENIOR) return STAGE_ADULT;
  return STAGE_SENIOR;
}
float Pet::idealWeight() const {
  if (d.age < AGE_JUNIOR) return 35.0f;
  if (d.age >= AGE_ADULT) return 50.0f;
  return 35.0f + 15.0f * (d.age - AGE_JUNIOR) / (AGE_ADULT - AGE_JUNIOR);   // growing up
}

void Pet::clampAll() {
  d.hunger = clampf(d.hunger, 0, 100);
  d.fun = clampf(d.fun, 0, 100);
  d.health = clampf(d.health, 0, 100);
  d.chonk = clampf(d.chonk, 3, 130);
  d.resent = clampf(d.resent, 0, 100);
  if (d.droppings > BOX_MAX) d.droppings = BOX_MAX;
  if (d.floorMess > 4) d.floorMess = 4;
  for (int i = 0; i < 3; i++) if (d.sick[i] > SICK_MAX) d.sick[i] = SICK_MAX;
}

float Pet::feed(Food f, bool& overfed) {
  // Overfeeding is food given while all four hunger hearts are already full (METER_FULL), whatever the food.
  // (No trust back for food: petting, games, the vet and good care win it.)
  overfed = d.hunger >= METER_FULL;
  if (d.hunger < EXTRA_RESET) d.sick[3] &= (uint8_t)~SF_EXTRA;   // hungry again: the extra meals are forgotten (only food fills them, so here is soon enough)
  if (overfed && extraMeals() <= EXTRA_OK) {
    d.sick[3] += SF_EXTRA_1;
    if (extraMeals() > EXTRA_OK) d.sick[3] |= SF_TUMMY;   // one too many: sick, once it's eaten
  }
  float gained = 0;
  switch (f) {
    case FOOD_FISH:
      d.hunger += 30;
      // a proper meal offsets the daily burn and gently pulls toward the ideal weight (so the young grow up)
      gained = 1.0f + clampf((idealWeight() - d.chonk) * 0.1f, -0.9f, 2.0f);
      if (overfed) gained += 4.0f;   // overfeeding: about 5 of these and they're visibly chonky
      d.fun += 1;
      break;
    case FOOD_TREAT:
      d.hunger += 10;
      d.fun += 20;
      gained = 3.5f + (overfed ? 1.5f : 0.0f);
      break;
    case FOOD_DIET:
      d.hunger += 24;
      gained = -0.8f;
      d.fun -= 2;
      d.health += 1;
      break;
  }
  if (overfed) { d.health -= 1.5f; d.fun -= 2; }
  d.chonk += gained;
  clampAll();
  return gained;
}

void Pet::getSick(int kind, bool lesson, float trust) {
  if (kind < 0 || kind >= SICK_KINDS || sickStack() >= SICK_MAX) return;
  lesson = lesson && kind == SICK_BUG && !lessonBugs();
  d.sick[kind]++;
  d.health -= SICK_HIT;
  if (d.health < 1) d.health = 1;   // (the sickness itself never finishes them off on the spot)
  if (lesson) d.sick[3] |= SF_LESSON_BUG;   // the starter bug is a lesson: it costs no trust
  else d.resent += trust;                    // any other: a heart of trust gone with it (SICK_TRUST)
  clampAll();
  push(EV_SICK, kind, lesson ? 1 : 0);
}

bool Pet::vetVisit() {
  int k = d.sick[SICK_BUG] ? SICK_BUG : d.sick[SICK_HUNGER] ? SICK_HUNGER : d.sick[SICK_LIGHT] ? SICK_LIGHT : -1;
  if (k < 0) return false;
  if (k == SICK_BUG) d.sick[3] &= (uint8_t)~SF_LESSON_BUG;   // (the lesson bug is the one cured first)
  d.sick[k]--;
  d.health = d.health + SICK_CURE > 100 ? 100 : d.health + SICK_CURE;
  d.resent = d.resent - 5 < 0 ? 0 : d.resent - 5;
  return true;
}

void Pet::petIt(float amt) {
  d.fun += amt;
  d.resent -= amt * 0.3f;
  clampAll();
}

bool Pet::petOnce() {
  if (upLate) { d.fun += PET_FUN; clampAll(); return true; }   // up in the night: a cuddle, but no trust back for it (nor the hour's petting used)
  if (petHadEnough()) return false;
  if (!d.petLeftS) { d.petLeftS = (uint16_t)PET_WINDOW; d.petsUsed = 0; petAcc = 0; }   // the first pet starts the window (PET_WINDOW)
  d.petsUsed++;
  d.fun += PET_FUN;
  d.resent -= PET_TRUST;
  clampAll();
  return true;
}

void Pet::exercise(float funGain, float chonkLoss, float trust) {
  d.fun += funGain;
  d.chonk -= chonkLoss;
  if (!upLate) d.resent -= trust;   // (woken in the night to play: fun, but it wins no trust back)
  clampAll();
}

void Pet::disturb() {
  if (!sleeping || disturbCd > 0) return;
  sleeping = false;
  disturbCd = 60;
  grump = 20;
  d.fun -= 2;
  push(EV_WOKE_ANGRY, 1);
  clampAll();
}

void Pet::wakeGently() {
  if (!sleeping) return;
  sleeping = false;
  push(EV_WAKE);
}

void Pet::wakeAtNight(float lostSleep) {
  sleeping = false;
  upLate = true;
  upT = WAKE_UP_SECS;
  d.nightLight += lostSleep;         // lying awake after: a bad night (judged in the morning, with the light)
  push(EV_WOKE_ANGRY, 0);            // GRR!
}

float Pet::scoop(int n) {
  int removed = 0;
  while (n-- > 0 && d.droppings > 0) { d.droppings--; removed++; }
  return (float)removed;
}

void Pet::poop() {
  // A content fella always uses the box, even a dirty one. Only a really grumpy fella protests on the floor.
  // A trip leaves 1-3 poops in the box; a protest is one pile on the floor.
  const bool protest = (d.resent > UPSET_RESENT && d.droppings >= 2) || d.resent >= 85.0f;
  const int n = poopsPerTrip(d.age, rndf());
  if (!protest && d.droppings >= BOX_MAX && rndf() < BOX_FULL_SICK) getSick(SICK_BUG);   // a full box: it can make them sick
  if (!protest) { d.droppings += n; if (d.droppings > BOX_MAX) d.droppings = BOX_MAX; push(EV_POOP, 1, n); }
  else { if (d.floorMess < 4) d.floorMess++; push(EV_POOP, 2, 1); }
  d.digestTimer = poopInterval(d.age) * rndRange(0.9f, 1.1f);
}

void Pet::tick(float dt, const SimCtx& cx) {
  const bool away = cx.away;
  const float hr = dt / HOUR;

  // ---- sleeping: at bedtime, and for the Lil Blob's test nap. (There's no energy: nothing wears them out, games
  // are free, and they never nap from tiredness.) ----
  if (nap > 0 && sleeping) nap -= dt * (cx.lightOff ? 1.4f : 1.0f);   // a nap in the dark is over sooner
  if (grump > 0) grump -= dt;
  if (disturbCd > 0) disturbCd -= dt;
  // asleep at bedtime, or for as long as a nap has left to run
  // (a newborn's first 30 minutes: bedtime doesn't count yet, so one made at night stays up to be looked after. Naps
  // still happen: the test nap that teaches the light comes inside those 30 minutes.)
  const bool night = cx.night && !cx.newborn;
  // Bedtime simply follows the clock (there was a body clock here that stopped a changed clock from skipping or
  // forcing sleep; it was taken out: setting the clock does move their sleep). Its two save fields stay, at 0.
  const bool want = !d.exploring && (night || nap > 0);   // (out exploring at bedtime: they are sent home first, below)
  if (upT > 0) upT -= dt;
  if (!night) upLate = false;   // (morning came while they were up)
  if (!sleeping && want && grump <= 0 && upT <= 0) { sleeping = true; upLate = false; push(EV_SLEEP); }
  else if (sleeping && !want) { sleeping = false; push(EV_WAKE); }

  // ---- petting: the window since the first pet runs out, and petting wins trust back again ----
  if (d.petLeftS) {
    petAcc += dt;
    const float whole = floorf(petAcc);
    if (whole >= d.petLeftS) { d.petLeftS = 0; d.petsUsed = 0; petAcc = 0; }
    else { d.petLeftS = (uint16_t)(d.petLeftS - (int)whole); petAcc -= whole; }
  }

  // ---- needs ----
  float hungerRate, funRate;
  if (sleeping) { hungerRate = -2.5f; funRate = -1.5f; }   // a night's sleep costs little
  else { hungerRate = -14; funRate = -10; }
  const float mul = 0.75f;   // the same rate awake or away: time passes for them while the game is closed
  // awake, the young need you often; it eases off as they grow
  const float kH = sleeping ? 1.0f : drainScale(d.age, false), kF = sleeping ? 1.0f : drainScale(d.age, true);
  d.hunger += hungerRate * kH * mul * hr;
  d.fun += funRate * kF * mul * hr;

  // ---- weight ----
  d.chonk -= hr * (sleeping ? 0.06f : 0.15f);
  if (d.hunger <= 0) d.chonk -= hr * 0.8f;

  // ---- litter / mess ----
  // on a timer that eases off with age; at night they hold it until morning, and an empty tummy has nothing to give
  if (!sleeping) d.digestTimer -= night ? dt * 0.05f : dt;   // asleep, they hold it until they wake
  if (d.digestTimer <= 0) {
    if (d.hunger > 5 && (!d.exploring || away)) poop();
    else d.digestTimer = 60;   // try again in a minute
  }
  if (d.floorMess) d.messAge += dt; else d.messAge = 0;

  // ---- sickness ----
  // hungry right down to 0: sick (once, until they've been fed back up)
  if (d.hunger <= 0 && !(d.sick[3] & SF_HUNGER_LATCH)) { d.sick[3] |= SF_HUNGER_LATCH; getSick(SICK_HUNGER); }
  else if (d.hunger >= 25) d.sick[3] &= (uint8_t)~SF_HUNGER_LATCH;
  // a night's sleep with the light left on: count it, and judge it when the night is over
  // (woken up in the night: the time they're up counts as a night with the light on, see wakeAtNight)
  if (night && (sleeping || upLate)) { d.nightSleep += dt; if (!sleeping || !cx.lightOff) d.nightLight += dt; }   // (a newborn's test nap isn't a night's sleep)
  else if (!cx.night && d.nightSleep > 0) {
    if (d.nightSleep >= 600.0f && d.nightLight > SICK_LIGHT_FRAC * d.nightSleep) getSick(SICK_LIGHT);
    d.nightSleep = 0; d.nightLight = 0;
  }

  // ---- exploring: now and then they slip out and bring back a gift ----
  // Never in their sleep hours. No trip starts at bedtime (whatever has them up), or with so little of the day left
  // that it could run into it (EXPLORE_BED_GAP). And one that is still going when bedtime comes anyway (the clock was
  // changed, or the game was closed with them out) ends there and then: they come straight home, with whatever
  // they found, and are asleep a tick later.
  // what is inside a gift: the same odds whether it comes back from a trip or is left while you're away
  auto pickTreasure = [&]() -> uint8_t {
    const float r = rndf();
    return r < 0.45f ? GIFT_FLOWER : r < 0.70f ? GIFT_SHELL : r < 0.85f ? GIFT_PEBBLE : r < 0.95f ? GIFT_BERRY : GIFT_GEM;
  };
  auto comeHome = [&]() {
    d.exploring = 0;
    const float luck = d.health / 100.0f;
    uint8_t type = GIFT_NONE;
    if (rndf() < 0.55f + 0.4f * luck && d.pad0[1] != 1) type = pickTreasure();   // (locked: they still go out, but find nothing)
    if (type) { d.giftOnFloor = type; d.giftAge = 0; }
    push(EV_GIFT_BACK, 0, type);
  };
  if (d.exploring && cx.night) {
    d.exploreLeft = 0;
    comeHome();   // (with the game closed too: left out, they would be up all through the nights away)
  } else if (!away) {
    if (d.exploring) {
      d.exploreLeft -= dt;
      if (d.exploreLeft <= 0) comeHome();
    } else if (!sleeping && !cx.night && cx.untilNight >= EXPLORE_BED_GAP && d.giftOnFloor == GIFT_NONE && stage() != STAGE_YOUNG &&
               d.fun >= 30 && d.hunger >= 25 && d.health >= 30) {
      d.exploreTimer -= dt;
      if (d.exploreTimer <= 0) {
        d.exploreLeft = rndRange(120, 240);
        d.exploreTimer = rndRange(1.5f * HOUR, 4 * HOUR);
        // where to: the neighbourhood, the forest or the city (read off the generator as it stands, without a roll
        // of its own: every other roll comes out as it did before there were places)
        d.exploring = (uint8_t)(PLACE_HOOD + (rng >> 9) % (PLACE_COUNT - PLACE_HOOD));
        push(EV_EXPLORE_GO, d.exploring);
      }
    }
  } else if (d.giftOnFloor == GIFT_NONE && !sleeping && stage() != STAGE_YOUNG) {
    d.exploreTimer -= dt;   // while you are away they may leave a gift (not while locked)
    if (d.exploreTimer <= 0) {
      if (d.pad0[1] != 1) { d.giftOnFloor = pickTreasure(); d.giftAge = 0; }
      d.exploreTimer = rndRange(2 * HOUR, 5 * HOUR);
    }
  }
  // (a gift on the floor waits, wrapped, until it is opened: it used to go after 15 minutes. No new trip starts while one waits)

  // ---- resentment & health ----
  // Neglect costs trust by the hour (TRUST_* above), asleep or awake, and the causes add up: with everything wrong
  // at once (starving, bored, 4 piles on the floor, a full box, frail) a heart of trust is gone in about 60 minutes.
  // Health only suffers while they're awake (a night's sleep is safe); at 0 they dissolve (END_SICK).
  const float hurt = sleeping ? 0.0f : hr;
  float loss = 0;   // health lost this tick
  if (d.hunger <= 0) { if (!d.sick[SICK_HUNGER]) loss += 2 * hurt; d.resent += TRUST_STARVING * hr; }   // (once it's made them sick, the sickness is the damage)
  else if (d.hunger < 20) d.resent += TRUST_HUNGRY * hr;
  if (d.fun < 10) d.resent += TRUST_BORED * hr;
  if (d.floorMess && d.messAge > 1200.0f) {
    loss += 1 * hurt * (d.floorMess > 2 ? 2 : d.floorMess);
    d.resent += (TRUST_MESS_1 + (TRUST_MESS_4 - TRUST_MESS_1) * (d.floorMess - 1) / 3.0f) * hr;
  }
  if (d.droppings >= 4) loss += 1 * hurt;
  if (d.droppings >= BOX_MAX) d.resent += TRUST_BOX_FULL * hr;
  else if (d.droppings >= 4) d.resent += TRUST_BOX_4 * hr;
  else if (d.droppings == 3) d.resent += TRUST_BOX_3 * hr;
  const float ideal = idealWeight();
  if (d.chonk > ideal + 45) loss += 3 * hurt;
  else if (d.chonk > ideal + 30) loss += 1 * hurt;
  if (d.health < 10) d.resent += TRUST_FRAIL * hr;
  const int stack = sickStack();
  const bool sick = stack > 0;
  if (sick) {   // a sickness gets worse until it's treated (one dose each): ~30 awake hours for one alone, faster when they stack
    loss += SICK_DRAIN * stack * hurt;
    if (loss > SICK_MAX_LOSS * stack * hurt) loss = SICK_MAX_LOSS * stack * hurt;
  }
  d.health -= loss;
  const bool good = d.hunger >= 35 && d.fun >= 30 && d.floorMess == 0 && d.droppings < 3;
  if (good) {
    d.resent -= TRUST_GOOD * hr;   // (slow: a few sloppy hours leave a mark that takes a while to fade)
    if (d.chonk < ideal + 30 && !sick) d.health += 5 * hr;   // good care keeps them well, but only medicine cures
  }

  // ---- sadness: each 10 awake minutes in a row at zero happiness; cheering them up (half happy) clears it ----
  if (d.fun >= 50) { d.sadness = 0; sadAcc = 0; }
  else if (!sleeping && d.fun <= 0.5f) {
    sadAcc += dt;
    while (sadAcc >= SAD_UNIT) {
      sadAcc -= SAD_UNIT;
      if (d.sadness < 255 && ++d.sadness == SAD_WARN) push(EV_WARN, 3);   // halfway: a sad sound
    }
  }

  // ---- ageing ----
  // Two clocks. Their AGE is what the stages go by: it runs at the clock's pace with good care and slower (down to
  // GROW_MIN) when they're unwell, overweight, grumpy or neglected, so poor care never brings the next stage sooner.
  // The WEAR is hidden: everything poor care costs goes there, and age + wear is what brings the last goodbye
  // (lifeAge), so only great care reaches 31 days. The two together run exactly as fast as age alone used to
  // (1 + the penalties), so a life is as long as it was.
  // The age also stops at the start of a stage whose look hasn't been picked yet (cx.ageCap): however long the
  // player is away, every stage is lived in full once it's picked, and two pickers never come one after the other.
  // (The time spent waiting there isn't charged to their life; their needs run on as ever.)
  constexpr float GROW_SLOW = 0.25f, GROW_MIN = 0.5f;   // growing slows by a quarter of the penalties, to half speed at the worst
  float pen = 0;
  if (d.health < 70) pen += (70 - d.health) / 70.0f * 0.6f;
  if (d.chonk > ideal + 25) pen += (d.chonk - ideal - 25) / 40.0f * 0.3f;
  pen += clampf(d.resent, 0, 100) / 100.0f * 0.8f;
  if (d.hunger < 20 || d.fun < 20) pen += 0.35f;
  if (!cx.locked) {   // (locked: time stands still for them)
    const float grow = clampf(1.0f - GROW_SLOW * pen, GROW_MIN, 1.0f);
    wearAcc += dt * (1.0f + pen - grow);
    while (wearAcc >= 60.0f && d.wearMin < 65535) { wearAcc -= 60.0f; d.wearMin++; }
    d.age += dt * grow;
    if (d.age > cx.ageCap) d.age = cx.ageCap;
  }

  clampAll();

  // ---- warnings & endings ----
  if (d.resent < 50) lastWarn = 0;
  if (d.resent >= 85 && lastWarn < 2) { lastWarn = 2; push(EV_WARN, 2); }
  else if (d.resent > UPSET_RESENT && lastWarn < 1) { lastWarn = 1; push(EV_WARN, 1); }

  if (cx.locked) {   // LOCK: nothing ends their life (it all still weighs on them, just never to the end)
    if (d.resent > 99) d.resent = 99;
    if (d.chonk > CHONK_LIMIT - 1) d.chonk = CHONK_LIMIT - 1;
    if (d.health < 1) d.health = 1;
    if (d.sadness > SAD_LIMIT - 1) d.sadness = SAD_LIMIT - 1;
  }
  if (!ended && !cx.locked) {   // (away too: the ending is shown when they next open the game)
    if (d.chonk >= CHONK_LIMIT) { ended = true; push(EV_ENDING, END_DISSOLVED); }
    else if (d.health <= 0) { ended = true; push(EV_ENDING, END_SICK); }
    else if (d.sadness >= SAD_LIMIT) { ended = true; push(EV_ENDING, END_SAD); }
    else if (d.resent >= 100) { ended = true; push(EV_ENDING, END_RAN_AWAY); }
    else if (lifeAge() >= AGE_RETIRE) { ended = true; push(EV_ENDING, END_RECYCLED); }
  }
}

}  // namespace lf
