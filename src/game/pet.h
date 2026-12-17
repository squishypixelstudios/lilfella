// The fella itself: needs, weight ("chonk"), growth, moods and the events that happen to it.
// Pure logic, no drawing, no hardware. Time is advanced in "sim seconds".
#pragma once
#include <stdint.h>

namespace lf {

enum Mode : uint8_t { MODE_EASY = 0, MODE_UNSET = 255 };   // saved; one mode (old saves may hold 1, the retired hard mode)
enum Stage : uint8_t { STAGE_YOUNG, STAGE_JUNIOR, STAGE_ADULT, STAGE_SENIOR };   // drain/weight phases (the looks use their own stages)
// How a fella's life ended (saved in the friends log; values never change). Every ending plays the same way: they
// dissolve into a puddle and you push the dropper to suck it back up, to squeeze out a new blob.
enum Ending : uint8_t {
  END_NONE, END_RECYCLED,   // a long, well-kept life (about a month): recycled into a new blob
  END_RAN_AWAY,             // trust ran out (once they ran away; now they dissolve like the rest)
  END_DISSOLVED,            // died: too chonky
  END_SICK,                 // died: health ran out (untreated sickness, starving, mess)
  END_SAD,                  // died: left at zero happiness too long
  END_RESET                 // Settings → New blob
};
enum Food : uint8_t { FOOD_FISH, FOOD_TREAT, FOOD_DIET };
enum Gift : uint8_t { GIFT_NONE, GIFT_FLOWER, GIFT_SHELL, GIFT_PEBBLE, GIFT_BERRY, GIFT_GEM };
// Where a trip out exploring goes (saved in PetData::exploring; 0 = at home). The LCD shows them walking through it.
enum Place : uint8_t { PLACE_NONE, PLACE_HOOD, PLACE_FOREST, PLACE_CITY, PLACE_COUNT };

enum EventType : uint8_t {
  EV_NONE, EV_POOP, EV_EXPLORE_GO, EV_GIFT_BACK, EV_ENDING, EV_WOKE_ANGRY, EV_SLEEP, EV_WAKE,
  EV_WARN, EV_SICK   // sick: arg = SickKind, arg2 = 1 for the lesson bug (it costs no trust and is not counted)
};
// What made them sick. Sicknesses stack: each one needs its own dose of medicine.
enum SickKind : uint8_t { SICK_BUG, SICK_HUNGER, SICK_LIGHT, SICK_KINDS };
struct Event {
  EventType type;
  int16_t arg;   // poop: 1 box / 2 floor ; ending: Ending ; warn: 1/2 ; explore go: Place
  int16_t arg2;  // gift: type
};

// Tuning (seconds). Kept in one place so balance is easy to change.
constexpr float HOUR = 3600.0f;
constexpr float DAY = 86400.0f;
// Life stages (the looks): Lil Blob, then Lil Blub at 1 hour, Lil Blunkus at 1 day, Lil Fella at 3 days.
constexpr float AGE_BLUB = 60 * 60.0f;   // Lil Blob lasts an hour (and until its 7 lessons are learned)
constexpr float TEST_NAP_SECS = 600.0f;  // the Lil Blob's one kind of daytime nap (the light lesson): 10 minutes, quicker with the light off
constexpr float AGE_JUNIOR = 1 * DAY;    // Lil Blunkus: starts exploring, starts filling out
constexpr float AGE_ADULT = 3 * DAY;     // Lil Fella: full-grown weight
constexpr float AGE_BLORBUS = 8 * DAY;   // Big Blorbus: offered from here on (unless they are locked)
constexpr float AGE_SENIOR = 26 * DAY;
constexpr float AGE_RETIRE = 31 * DAY;   // the best-kept fellas live a full month; poor care ages them faster
constexpr float CHONK_LIMIT = 100.0f;    // this chonky and they can't go on: they dissolve
constexpr float METER_FULL = 96.875f;    // a meter shows four whole hearts from here (to the nearest quarter heart). Food given then is overfeeding
// Overfeeding is counted until they are hungry again (below EXTRA_RESET, three hearts): the first EXTRA_OK extra meals go
// down, the next one makes them sick, and after that they refuse food while they're full. One sickness a fill-up.
constexpr int EXTRA_OK = 2;
constexpr float EXTRA_RESET = 75.0f;
constexpr float SICK_DRAIN = 2.5f;       // health lost per awake hour for each untreated sickness
constexpr float SICK_MAX_LOSS = 3.5f;    // while sick, the most health they lose an hour from everything together (per sickness)
constexpr float SICK_HIT = 25.0f;        // health lost the moment a sickness starts
constexpr float SICK_CURE = 25.0f;       // health back from each dose of medicine
constexpr float SICK_TRUST = 25.0f;      // trust lost the moment a sickness starts (one heart; not for the starter bug)
constexpr float SICK_TRUST_BABY = 12.5f; // ...by a Lil Blob made sick by overfeeding: half a heart (they start with only two)
constexpr int BOX_MAX = 12;             // poops the litter box holds: every one they do is in it until it is cleaned (past this it is as full as it gets)
constexpr float SICK_LIGHT_FRAC = 0.15f; // the light left on for more than this share of a night's sleep: sick on waking
constexpr float SICK_BUG_BY = 270.0f;    // the one starter bug (the medicine lesson): by this age (s), inside the first 5 minutes
constexpr int SICK_MAX = 9;              // most sicknesses at once
constexpr float SAD_UNIT = 600.0f;       // sadness: 10-minute units awake at zero happiness, cleared at half happy
constexpr int SAD_LIMIT = 72;            // 12 awake hours in a row at zero happiness: they dissolve
constexpr int SAD_WARN = 36;             // 6 hours: a warning
// Petting: one pet is one heart floating up, PET_SECS long, and wins back PET_TRUST of trust. Only PET_MAX pets in
// PET_WINDOW count: then they've had enough until the window, counted from the first pet, is up.
constexpr float PET_SECS = 1.3f;
constexpr float PET_TRUST = 0.5f;   // (0.02 of a heart: 25 pets win back half a heart)
constexpr float PET_FUN = 4.0f;
constexpr int PET_MAX = 25;
constexpr float PET_WINDOW = 30 * 60.0f;
// Woken in their sleep hours for food or play when they didn't need it (a hungry one wakes for a meal for free): the
// first costs WAKE_COST_FIRST trust, and each more that night WAKE_COST_STEP more than the one before (6, 14, 22...),
// though wake-ups alone never take trust past WAKE_COST_CAP lost. Each also costs WAKE_LOST_FRAC of their night,
// counted with the time they're up like a night with the light on: 3 in a night and they wake up sick.
constexpr float WAKE_COST_FIRST = 6.0f;
constexpr float WAKE_COST_STEP = 8.0f;
constexpr float WAKE_COST_CAP = 85.0f;
// Upset: trust below 1 heart (more than this much of the 100 lost). It ends once trust is back to 1 heart.
constexpr float UPSET_RESENT = 75.0f;
constexpr float WAKE_LOST_FRAC = 0.05f;   // of their night (half an hour of a Lil Fella's 10 hours): 3 = the light sickness's 15%
constexpr float WAKE_UP_SECS = 30.0f;   // up this long on the home screen after a wake-up (kept up while you feed or play), then back to sleep
constexpr int WAKE_CLOCK_AT = 3;        // this many in a night: the clock blinks 12:00, and the next morning they ask CLOCK?
constexpr float EXPLORE_BED_GAP = 300.0f; // no trip out exploring starts with less than this to go before bedtime (a trip is 2-4 minutes: they're home in time)

// One past fella in the friends log (save layout fixed: 20 bytes).
struct HallEntry {
  char name[12];
  uint8_t ending;             // Ending
  uint8_t pad;                // (spare: keeps the entry at 20 bytes with no hidden padding, which the save's CRC would cover)
  uint16_t age;               // hours (HE_HOURS set) or days (entries from older builds)
  uint16_t gift;
  uint8_t look;               // Form + 1 (0 = not recorded)
  uint8_t flags;              // HE_HOURS
};
constexpr uint8_t HE_HOURS = 1;

// Saved as-is (layout must not change).
struct PetData {
  char name[12];
  uint8_t pad0[2];            // [0] picked looks, [1] LOCK (packing notes at the top of game.cpp)
  uint16_t sleepyMin;         // age in minutes of the one daytime sleepy nap (the light lesson); 0 = not set
  float age;                  // fella-seconds
  float hunger, fun;          // 0..100
  uint16_t wearMin;           // hidden: minutes of life worn away by poor care (see lifeAge). It was half of the body clock (removed in v1.0.9), cleared once by FIX_WEAR
  uint16_t petLeftS;          // petting: seconds left of the hour that began with its first pet (0 = none running). Was upU, the body clock's other half (0 since FIX_BODY)
  float health;               // 0..100
  float chonk;                // 0..100 (35 = ideal); 100 -> they dissolve
  float resent;               // 0..100; 100 -> they dissolve (END_RAN_AWAY, "Lost trust")
  uint8_t sick[4];            // sicknesses now: [0] starter bug, [1] from hunger, [2] from the light; [3] SF_ flags
  uint8_t droppings;          // in the litter box
  uint8_t floorMess;          // on the floor
  uint8_t petsUsed;           // petting: pets this window that won trust back (see PET_MAX). Was bubblesOnFloor (cleared by FIX_SICK)
  uint8_t giftOnFloor;        // Gift enum: what is inside the wrapped gift waiting on the floor (shown when it is opened)
  uint8_t sadness;            // 10-minute units spent awake at zero happiness (SAD_LIMIT -> they dissolve)
  uint8_t exploring;          // out exploring: the Place they're walking through (0 = at home; saves from before the places hold 1)
  uint8_t pad1[2];           // [0] care mistakes, [1] bit 0 light off, bit 1 looks use the tree packing, bits 2-4 Big Blorbus pick, bits 5-6 Slosh's lump (meals since his last trip to the box, 0-3)
  float digestTimer, nightSleep, exploreTimer, exploreLeft;   // nightSleep: seconds asleep this night
  float nextSick, messAge, nightLight, giftAge;    // nextSick: age (s) of the starter bug (0 = not set); nightLight: of nightSleep, seconds with the light on; giftAge: spare (gifts used to age away, now they wait to be opened)
  uint16_t giftCount;         // this fella's trophies
  uint16_t pad2;              // first-hour lessons
};
constexpr uint16_t BODY_FLAG = 0x8000, BODY_UNITS = 0x7FFF;   // restU's flag: slept all they can (up, whatever the clock says); upU's (now petLeftS): up far too long (asleep, whatever it says)
constexpr uint8_t SF_BUG_DONE = 1, SF_HUNGER_LATCH = 2, SF_LESSON_BUG = 4, SF_EXTRA = 8 | 16, SF_EXTRA_1 = 8, SF_TUMMY = 32;   // the starter bug has happened; hunger hit 0 (re-armed once fed); one of the bugs now is the lesson one (cured first); SF_EXTRA: extra meals since they were last hungry (0-3, in SF_EXTRA_1s; see EXTRA_OK); SF_TUMMY: the last one is about to make them sick (Game::tummyTick)

struct SimCtx {
  bool night = false;     // their bedtime (depends on the life stage)
  bool lightOff = false;  // lights off (what a sleeper wants; a nap passes quicker)
  bool away = false;      // offline catch-up: the same rates as awake play, and a life can end (the ending is shown when the game next opens)
  bool newborn = false;   // just out of the dropper: stays awake (even at bedtime) so you can look after them
  bool locked = false;    // LOCK: they don't age (so never grow up) and nothing ends their life; every need carries on
  float nightLen = 10 * 3600.0f;   // how long their night is (seconds; it depends on the life stage): the body clock's measure
  float untilNight = 1e30f;        // seconds until their bedtime starts (to the minute; not known: no limit): no trip out exploring starts too close to it
  float ageCap = 1e30f;   // their age stops here: the start of the first stage whose look hasn't been picked yet (Game::growthCap)
};

// Upkeep that eases off as they grow up (all by age in seconds)
float poopInterval(float age);     // awake seconds between trips to the box
int poopsPerTrip(float age, float roll);   // poops one trip leaves (1-3), from a 0-1 roll
float drainScale(float age, bool fun);   // how fast Fullness / Happy fall while awake (1 = adult)

class Pet {
 public:
  explicit Pet(PetData& data) : d(data) {}
  PetData& d;

  // runtime-only state
  bool sleeping = false;
  float grump = 0;            // seconds of post-disturbance grumpiness
  float disturbCd = 0;
  uint8_t lastWarn = 0;
  float nap = 0;              // seconds left of a daytime nap (only the Lil Blob's test nap starts one)
  bool ended = false;         // an ending event has been emitted
  float sadAcc = 0;           // seconds toward the next sadness unit (or back off one)
  float restAcc = 0, upAcc = 0;   // the body clock's odd seconds (under one saved unit)
  float wearAcc = 0;          // the wear's odd seconds (under one saved minute)
  float petAcc = 0;           // the petting hour's odd seconds (under one saved second)
  bool upLate = false;        // woken in their sleep hours and not back asleep yet: no trust is won back, and it's a bad night
  float upT = 0;              // seconds more they stay up after being woken
  uint32_t rng = 12345;

  void newPet(uint32_t seed, const char* name);
  void tick(float dt, const SimCtx& cx);
  bool pop(Event& e);

  // player actions
  bool canFeed() const { return !sleeping && !d.exploring; }   // (a full fella still eats, up to a point: see fullUp)
  int extraMeals() const { return (d.sick[3] & SF_EXTRA) / SF_EXTRA_1; }   // extra meals since they were last hungry
  bool fullUp() const { return d.hunger >= METER_FULL && extraMeals() > EXTRA_OK; }   // not one more: overfeeding has already made them sick
  float feed(Food f, bool& overfed);       // returns chonk gained
  void petIt(float amt);                  // affection (a gift taken)
  bool petHadEnough() const { return d.petLeftS && d.petsUsed >= PET_MAX; }
  bool petOnce();                         // a pet: trust and happiness back; false once they've had enough this window (PET_MAX in PET_WINDOW)
  void exercise(float funGain, float chonkLoss, float trust);   // a game played (games cost them nothing: play as much as you like); trust: what it wins back
  void disturb();                         // shaken while napping
  void wakeGently();
  void wakeAtNight(float lostSleep);      // woken in their sleep hours when they didn't need it (the trust is Game::nightWake's)
  void cleanFloor() { if (d.floorMess) d.floorMess--; if (!d.floorMess) d.messAge = 0; }
  void takeGift() { d.giftOnFloor = GIFT_NONE; d.giftAge = 0; d.giftCount++; }
  int sickStack() const { return d.sick[0] + d.sick[1] + d.sick[2]; }   // how many sicknesses right now
  bool sick() const { return sickStack() > 0; }
  void getSick(int kind, bool lesson = false, float trust = SICK_TRUST);   // a new sickness (stacks). lesson: the starter bug (free, never counted); trust: what it costs
  int lessonBugs() const { return d.sick[SICK_BUG] && (d.sick[3] & SF_LESSON_BUG) ? 1 : 0; }
  bool vetVisit();                        // one dose of medicine: cures one sickness (false = nothing to cure)
  float scoop(int n);                     // remove n droppings from the box, returns how many removed

  // derived values
  Stage stage() const;
  // How much of their life is used up (seconds): their age plus the hidden wear of poor care. The stages go by age
  // alone; only the last goodbye (AGE_RETIRE) goes by this, so poor care shortens a life without hurrying them up.
  float lifeAge() const { return d.age + d.wearMin * 60.0f + wearAcc; }
  float idealWeight() const;              // 35 for the young, grows to 50 by 1 day old
  uint32_t rnd() { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
  float rndf() { return (rnd() & 0xFFFFFF) / 16777216.0f; }
  float rndRange(float a, float b) { return a + (b - a) * rndf(); }
  void clampAll();

 private:
  static constexpr int QN = 12;   // event queue length
  Event q_[QN];
  uint8_t qh_ = 0, qt_ = 0;
  void push(EventType t, int a = 0, int b = 0);
  void poop();
};

const char* endingName(uint8_t e);

}  // namespace lf
