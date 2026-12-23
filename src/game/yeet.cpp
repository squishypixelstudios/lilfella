// The Clean scrub (soap icon) and YEET (Play menu).
#include "game.h"
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

namespace lf {

static constexpr int FLOOR = MH - 1;

// ---------------------------------------------------------------------------------------------
// CLEAN: scrub it. A long litter box fills the screen, with any mess on the floor at its left. Rub a finger back and
// forth: suds build up where you rub and the poop nearest your finger wears away. Every poop is different - its
// shape, where it lies, and how stuck-on it is: tough ones (crusty, then with flies of their own) take up to twice the
// rubbing of an easy one. It all smells (stink lines) and draws flies, as on the home screen. There's no way to fail. Every poop they've done since the last clean is there (up to BOX_MAX in the
// box, piled three deep, and 4 on the floor), and each one is more to scrub: about 2 s of brisk scrubbing for one easy
// poop and a second more for every other, so a box left to fill up is a 15 to 30 s job.
// ---------------------------------------------------------------------------------------------
namespace {
constexpr int BOX_X0 = 11;   // the box: from here to the right edge (the floor in front of it, at the left)
struct PooShape { uint8_t w, h; const char* rows[5]; };
const PooShape POO_SHAPES[4] = {
  {4, 3, {".XX.", "XXXX", "XXXX"}},                                // a nugget
  {5, 4, {"..X..", ".XXX.", "XX.XX", "XXXXX"}},                    // a swirl
  {7, 3, {".XXXXX.", "XX.X.XX", ".XXXXX."}},                       // a log
  {7, 5, {"...X...", "..XXX..", ".XX.XX.", "XXXXXXX", "XXXXXXX"}}, // a pile
};
uint32_t dotHash(int i, int x, int y) { uint32_t h = (uint32_t)(i * 73856093) ^ (uint32_t)(x * 19349663) ^ (uint32_t)(y * 83492791); h ^= h >> 13; h *= 0x5bd1e995u; h ^= h >> 15; return h; }
}  // namespace

void Game::startScrub() {
  Scrub& S = sc_;
  // A scrub that was left half done is picked up where it stopped: the poops that were still there, as worn away as
  // they were. (The ones scrubbed away are gone for good: each left the box, or the floor, the moment it went, so the
  // home screen shows what is left.) Kept until it's finished, a new blob arrives or the device restarts. Poops done
  // since then join them, fresh.
  Scrub old = S;
  {   // what was left of it: the box's first, then the floor's, each in the order they were in
    int nb = 0, nf = 0;
    for (int i = 0; i < old.np; i++) {
      if (old.poo[i].hp <= 0) continue;
      const bool onFloor = i >= old.box;
      old.poo[nb + nf] = old.poo[i];
      if (onFloor) nf++; else nb++;
    }
    old.box = nb; old.floor = nf; old.np = nb + nf;
  }
  const bool resume = old.np > 0 && !old.done;
  memset(&S, 0, sizeof S);
  S.box = pet.d.droppings > BOX_MAX ? BOX_MAX : pet.d.droppings;
  S.floor = pet.d.floorMess > 4 ? 4 : pet.d.floorMess;
  if (!S.box && !S.floor) { sound(SND_PAGE); say("ALL CLEAN"); setScreen(S_MAIN); return; }
  const int n = S.box + S.floor;
  S.base = 200.0f + 110.0f * (n - 1);   // the rubbing it takes when every poop is an easy one (counted in dots of finger travel, at most 4 a frame): more poops, more rubbing
  // the poop that was the k-th in the box (or on the floor) last time, if there was one
  auto before = [&](int k, bool onFloor) -> decltype(&old.poo[0]) {
    if (!resume || k >= (onFloor ? old.floor : old.box)) return nullptr;
    const int oi = onFloor ? old.box + k : k;
    return oi < old.np ? &old.poo[oi] : nullptr;
  };
  const bool same = resume && old.box == S.box && old.floor == S.floor;   // nothing new since: everything exactly where it was
  // in the box: spread along it, then a second layer and a third on top (each a little narrower: a heap)
  const int perRow = S.box <= 3 ? S.box : S.box <= 8 ? (S.box + 1) / 2 : 4;
  for (int i = 0; i < S.box; i++) {
    auto& p = S.poo[S.np++];
    const auto* o = before(i, false);
    p.shape = o ? o->shape : (uint8_t)(pet.rnd() % 4);
    const PooShape& sh = POO_SHAPES[p.shape];
    const int row = i / perRow, col = i % perRow, left = S.box - row * perRow, cols = left < perRow ? left : perRow, inset = row * 3;
    const int span = MW - 2 - (BOX_X0 + 2) - 2 * inset, slot = span / (cols ? cols : 1);
    const int cx = BOX_X0 + 2 + inset + slot * col + slot / 2 + (int)(pet.rnd() % 3) - 1;
    p.x = (int8_t)clampInt(cx - sh.w / 2, BOX_X0 + 1, MW - 1 - sh.w);
    p.y = (int8_t)(FLOOR - sh.h - row * 4 - (int)(pet.rnd() % 2));
    if (o && same) { p.x = o->x; p.y = o->y; }
  }
  // on the floor, in front of the box: the smaller shapes
  static const int8_t FL[4][2] = {{0, 23}, {5, 23}, {2, 18}, {6, 14}};
  for (int i = 0; i < S.floor; i++) {
    auto& p = S.poo[S.np++];
    const auto* o = before(i, true);
    p.shape = o ? o->shape : (uint8_t)(pet.rnd() % 2);
    p.x = FL[i][0]; p.y = (int8_t)(FL[i][1] + 3 - POO_SHAPES[p.shape].h);
    if (o && same) { p.x = o->x; p.y = o->y; }
  }
  // how stuck-on each one is: mostly easy, now and then a tough one
  static const uint8_t TOUGH[10] = {1, 1, 1, 1, 1, 2, 2, 3, 4, 5};   // (each step is a quarter more rubbing: 5 is twice an easy one)
  S.need = 0;
  for (int i = 0; i < S.np; i++) {
    auto& p = S.poo[i];
    const auto* o = before(i < S.box ? i : i - S.box, i >= S.box);
    p.tough = o ? o->tough : TOUGH[pet.rnd() % 10];
    p.hp0 = p.hp = S.base / n * (1.0f + 0.25f * (p.tough - 1));
    if (o) p.hp = o->hp0 > 0 ? p.hp0 * o->hp / o->hp0 : p.hp0;   // as worn down as it was
    if (o && same) { p.hp0 = o->hp0; p.hp = o->hp; }             // (nothing new since: exactly the rubbing that was left)
    S.need += p.hp0;
  }
  if (resume) S.prog = old.prog;   // (so "SCRUB!" isn't flashed again)
  selIcon_ = IC_LITTER;
  setScreen(S_SCRUB);
}

void Game::screenScrub() {
  Scrub& S = sc_;
  S.t += dt;
  int ic;
  if (iconTapped(ic)) {   // leaving before it's clean: the poops scrubbed away are gone, and the wear on the rest is kept (startScrub)
    if (ic == IC_LITTER) { sound(SND_BACK); setScreen(S_MAIN); }
    else doIcon(ic);
    return;
  }
  if (!S.done) {
    // the box: a long tray with a lip, litter in the bottom
    for (int x = BOX_X0; x < MW; x++) m_.set(x, FLOOR, SH_INK);
    for (int y = 19; y < FLOOR; y++) { m_.set(BOX_X0, y, SH_INK); m_.set(MW - 1, y, SH_INK); }
    m_.set(BOX_X0 - 1, 19, SH_INK); m_.set(BOX_X0 + 1, 19, SH_INK); m_.set(MW - 2, 19, SH_INK);
    for (int x = BOX_X0 + 2; x < MW - 2; x += 3) m_.set(x, FLOOR - 1, SH_MID);
    // the poops: each wears away dot by dot as it's scrubbed (tough ones are crusty; the toughest have flies of their own)
    const bool st = (int)(anim_ * 2.5f) & 1;   // the stink lines wiggle, in step with the home screen's
    int live = 0, lx0 = MW, lx1 = 0, ly0 = MH;   // the poops still there: how many, and how far they reach
    for (int i = 0; i < S.np; i++) {
      const auto& p = S.poo[i];
      if (p.hp <= 0) continue;
      const float frac = p.hp / p.hp0;
      const PooShape& sh = POO_SHAPES[p.shape];
      for (int r = 0; r < sh.h; r++) for (int c = 0; c < sh.w; c++) {
        if (sh.rows[r][c] != 'X') continue;
        if ((dotHash(i, c, r) & 1023) / 1024.0f > frac + 0.1f) continue;   // worn away
        uint8_t shade = frac < 0.4f ? SH_MID : SH_INK;
        if (p.tough >= 3 && ((c + r) & 1) && r > 0 && c > 0 && c < sh.w - 1) shade = SH_MID;   // crusty
        m_.set(p.x + c, p.y + r, shade);
      }
      live++;
      if (p.x < lx0) lx0 = p.x;
      if (p.x + sh.w - 1 > lx1) lx1 = p.x + sh.w - 1;
      if (p.y < ly0) ly0 = p.y;
      // The smell: wavy lines off every poop with nothing lying on it, all the time (as on the home screen), until
      // it's scrubbed most of the way down.
      if (frac > 0.4f) {
        const int sx = p.x + sh.w / 2 - 1, sy = p.y - 4;
        bool covered = false;
        for (int j = 0; j < S.np && !covered; j++) {
          const auto& q = S.poo[j];
          if (j == i || q.hp <= 0) continue;
          const PooShape& qs = POO_SHAPES[q.shape];
          covered = q.x < sx + 3 && q.x + qs.w > sx && q.y < sy + 3 && q.y + qs.h > sy;
        }
        if (!covered) m_.sprite(sx, sy, (st ^ (i & 1)) ? SPR_STINK1 : SPR_STINK2);
      }
      if (p.tough >= 4) {   // a fly or two of its own, buzzing close round it
        for (int k = 0; k < p.tough - 3; k++) {
          const float a = anim_ * (7.0f + k * 2) + i + k * 3.0f;
          m_.set(p.x + sh.w / 2 + (int)lroundf(cosf(a) * (sh.w * 0.5f + 1)), p.y - 2 + (int)lroundf(sinf(a * 1.3f) * 2.0f), SH_INK);
        }
      }
    }
    // Flies over the whole mess, as many as the home screen has for that much poop (1 for 1-2, 2 for 3-5, 3 for 6-8,
    // 4 for 9-10, 5 from 11): they go as it's scrubbed away. Each has its own loop above what's left (slower round a
    // wide one, so a fly never jumps dots).
    const int flies = live >= 11 ? 5 : live >= 9 ? 4 : live >= 6 ? 3 : live >= 3 ? 2 : live >= 1 ? 1 : 0;
    for (int k = 0; k < flies; k++) {
      const float half = (lx1 - lx0) * 0.5f, rx0 = (half + 2.0f) * (1.0f - 0.2f * (k % 3)), rx = rx0 < 4.0f ? 4.0f : rx0;
      const float a = anim_ * (6.0f + k * 1.7f) * (rx > 5.0f ? 5.0f / rx : 1.0f) + k * 2.3f;
      m_.set((int)lroundf(lx0 + half + cosf(a) * rx), ly0 - 5 - (k % 3) + (int)lroundf(sinf(a * 1.3f) * (2.0f + (k & 1))), SH_INK);
    }
    // rubbing: every dot the finger travels counts against the poop nearest it; suds pile up where it goes
    int dx, dy;
    if (in.down && inMatrix(in.x, in.y, dx, dy)) {
      if (S.had) {
        const int d0 = abs(dx - S.lx) + abs(dy - S.ly);
        const int d = d0 > 4 ? 4 : d0;   // (a jump, like a second finger, doesn't count for more)
        S.prog += d;
        int best = -1; float bd = 1e9f;
        for (int i = 0; i < S.np; i++) {
          const auto& p = S.poo[i];
          if (p.hp <= 0) continue;
          const PooShape& sh = POO_SHAPES[p.shape];
          const float ex = p.x + sh.w * 0.5f - dx, ey = p.y + sh.h * 0.5f - dy, dd = ex * ex + ey * ey;
          if (dd < bd) { bd = dd; best = i; }
        }
        if (best >= 0) {
          S.poo[best].hp -= d;
          if (S.poo[best].hp <= 0) {
            // That one's gone, and out of the box (or off the floor) there and then: leave part-way and the home
            // screen's box holds what is still here to scrub, not what it held before.
            sound(SND_BUBBLE);
            if (best < S.box) pet.scoop(1); else pet.cleanFloor();
          }
        }
        for (int j = 0; j < d && j < 3; j++) {
          auto& u = S.suds[S.ns++ % 48];
          u.x = (int8_t)clampInt(dx + (int)(pet.rnd() % 7) - 3, 0, MW - 3);
          u.y = (int8_t)clampInt(dy + (int)(pet.rnd() % 7) - 3, 0, MH - 3);
          u.k = (uint8_t)(pet.rnd() % 3);
          u.born = S.t;
        }
        if (d && ((int)(S.t * 6) != (int)((S.t - dt) * 6))) sound(SND_SCRUB);
      }
      S.had = true; S.lx = dx; S.ly = dy;
    } else S.had = false;
    if (S.prog <= 0 && ((int)(anim_ * 2) & 1)) m_.smallCenter(1, "SCRUB!");
    bool left = false;
    for (int i = 0; i < S.np; i++) if (S.poo[i].hp > 0) left = true;
    if (!left) {   // clean!
      // (each poop left the box as it was scrubbed away. Ones done while this scrub was on screen aren't in it: they
      // stay for the next one.)
      S.done = true; S.doneT = 0;
      sound(SND_SPARKLE);
    }
  } else {
    S.doneT += dt;
    if (S.doneT > 0.4f) {
      m_.textCenter(9, "CLEAN!");
      if ((int)(anim_ * 6) & 1) { m_.sprite(3, 4, SPR_SPARK); m_.sprite(34, 18, SPR_SPARK); m_.sprite(30, 2, SPR_SPARK); m_.sprite(6, 20, SPR_SPARK); }
    }
    if (S.doneT > 1.5f || (S.doneT > 0.6f && in.tap)) { setScreen(S_MAIN); return; }
  }
  // the suds: each lasts under half a second, thinning out at the end (so they trail the finger instead of piling
  // up); any still there when it's clean pop away
  constexpr float SUDS_SECS = 0.3f, SUDS_FADE = 0.15f;   // full for this long, then faded for this long
  const int ns = S.ns < 48 ? S.ns : 48;
  for (int i = 0; i < ns; i++) {
    const auto& u = S.suds[i];
    const float age = S.t - u.born;
    if (age > SUDS_SECS + SUDS_FADE) continue;
    if (age > SUDS_SECS) { m_.set(u.x, u.y, SH_MID); m_.set(u.x + 2, u.y + 2, SH_MID); continue; }
    if (S.done) {   // each one pops in turn
      const float pt = S.doneT * 3.0f - (i % 8) * 0.12f;
      if (pt > 1.0f) continue;
      if (pt > 0.5f) { m_.set(u.x, u.y, SH_MID); m_.set(u.x + 2, u.y + 2, SH_MID); continue; }
    }
    if (u.k == 0) { m_.set(u.x + 1, u.y, SH_INK); m_.set(u.x, u.y + 1, SH_INK); m_.set(u.x + 2, u.y + 1, SH_INK); m_.set(u.x + 1, u.y + 2, SH_INK); m_.set(u.x + 1, u.y + 1, 0); }
    else if (u.k == 1) { m_.rect(u.x, u.y, 2, 2, SH_MID); }
    else m_.set(u.x + 1, u.y + 1, SH_INK);
  }
}

// ---------------------------------------------------------------------------------------------
// YEET: the fella sits in a slingshot at the left. Press anywhere on the screen and drag back to stretch the band
// (the dotted line shows the way they'll go), let go and they fly. Out past the edge of the screen there's stuff
// you can't see coming: trampolines, springs, bumpers, gusts and clouds help, and so does a bird's back (come down on
// one and they bounce off, losing nothing; hit any way, a bird bursts into feathers); rocks, mud and flying into a
// bird don't. The score is how far they end up
// (metres: 2 dots = 1 m). Physics is the same for every look in a life stage (the Big Blorbus are heavy: they plough
// through birds they fly into, and smash rocks); each look has its own way of flying.
// ---------------------------------------------------------------------------------------------
namespace {
// YEET has the whole (taller) screen: GAME_MH rows, the ground the bottom one, lots of sky for high lobs.
constexpr float GY = (float)(GAME_MH - 1);  // the ground's surface (the bottom dot row is the ground)
constexpr int YOY = (GAME_MH - MH) / 2;      // the how-to card and the result (laid out for 28 rows) sit in the middle
inline float seatX(int w) { return w * 0.5f + 9.5f; }   // where the fella sits in the sling (its middle): room behind to pull all the way back...
// ...and how high: room below to pull all the way down, whatever their size
inline float seatY(int h) { const float a = GY - 10.0f, b = GY - h * 0.5f - 9.5f; return a < b ? a : b; }
// SpikyBoi is his own launcher: his bottom half stands at the sling's spot and fires his head off on its spring (the
// spring from his eating). Only the head flies, so only the head can be hit: smaller than anyone else's at his stage.
// Touch him and the spring lifts the cactus well up over the pot, so there's room to aim high. The spring never lets
// go, but the pot stays where it was (it scrolls off the screen, the spring trailing off the edge) until the cactus
// is down and slowing; then the pot slides in after it, and the cactus twangs back on when it stops.
constexpr int SPIKY_HEAD = 6;              // the cactus: the top 6 rows of his sprite (as in his eating, eatfx.cpp)
constexpr float SPIKY_RAISE = 9.0f;        // how high the spring holds it while aiming
constexpr float SPIKY_CATCHUP = 14.0f;     // the pot comes in once the cactus is on the ground and slower than this (dots/s)
inline bool spikyYeet(Form f) { return f == F_AD_DANGO; }
// Does the body the physics knows turn with the picture? Not for the ones drawn upright whichever way they've turned
// (Ballboi at his upright size; Big Ballboi's ball, the saucer) or never turned (SpikyBoi's head): their box turning
// under them lifted them off the ground, or sank them into it, a quarter turn at a time.
inline bool boxTurns(Form f) { return f != F_AD_BALLBOI && f != F_BB_BALLBOI && f != F_BB_ALIEN && !spikyYeet(f); }
// where the flier rests before the launch: SpikyBoi's head sits on his body, everyone else in the sling
inline float restY(bool spiky, int h) { return spiky ? GY - (h - SPIKY_HEAD) - SPIKY_HEAD * 0.5f : seatY(h); }
constexpr float DOTS_PER_M = 2.0f;
// A cloud holds up whoever falls into it: the fall eases off to a slow sink and they float across it, then drop from
// there afresh. It never slows them along, or on their way up. The fall it took up isn't lost (Yeet::cloudE): the next
// thing they land on bounces them as high as if they had come straight down. (Lost, it cost them more in bounces than
// the float won them.)
constexpr float CLOUD_SINK = 3.0f;         // how fast they sink while it holds them (dots/s)
constexpr float CLOUD_CATCH = 14.0f;       // how quickly it takes up their fall (a share of it per second)
constexpr float CLOUD_DRIFT = 16.0f;       // it carries them on at least this fast (dots/s), so nobody hangs in one
// A bird (3 rows tall) is bounced off when they come down on its back: their feet no further into it than this, the
// step before. (1.5, half of it, as for a trampoline, was a little strict: a dot more of it counts now.)
constexpr float BIRD_BACK = 2.5f;
constexpr float YEET_DRAG = 0.4f;          // dots the band stretches per dot the finger moves
struct YeetPhys { float k, g, drag, rest, fric; bool heavy; };
// k: launch speed per dot of pull; g: gravity; drag: air drag; rest: bounce off the ground; fric: rolling
// friction. Light ones fly fast and bounce a lot; heavy ones go less far in the air and roll on further.
const YeetPhys PHYS[5] = {
  {7.3f, 36.0f, 0.12f, 0.62f, 22.0f, false},   // Lil Blob: light and bouncy
  {7.3f, 38.0f, 0.10f, 0.56f, 22.0f, false},   // Lil Blub
  {7.5f, 40.0f, 0.08f, 0.50f, 24.0f, false},   // Lil Blunkus
  {7.7f, 42.0f, 0.06f, 0.44f, 24.0f, false},   // Lil Fella
  {7.3f, 48.0f, 0.03f, 0.28f, 9.0f, true},     // Big Blorbus: heavy, barely bounces, rolls a long way
};
enum ObKind : uint8_t { OB_TRAMP, OB_ROCK, OB_BIRD, OB_CLOUD, OB_GUST, OB_MUD, OB_SPRING, OB_BUMPER, OB_WALL, OB_KINDS };
const uint8_t OB_WEIGHT[OB_KINDS] = {3, 4, 4, 3, 2, 3, 2, 3, 2};   // (OB_WALL: a tall post, a rock to clear)
// how each look flies, lands, and what it shouts when it goes
enum Fly : uint8_t { FL_SPIN, FL_SPINB, FL_STRETCH, FL_FLAT, FL_FLIP, FL_WOBBLE, FL_STIFF, FL_ROLL, FL_FLAIL, FL_PUFF, FL_TOAST, FL_BALLOON, FL_SLOSH, FL_TUMBLE };   // (FL_TUMBLE: puffed up like FL_PUFF, turning over lazily)
// (TR_FEATHER is not a look's trail: it's the burst when a bird is hit. TR_POWDER: the grey flecks in TR_TOAST's)
enum Trail : uint8_t { TR_NONE, TR_GOO, TR_STAR, TR_CRUMB, TR_LEAF, TR_BUBBLE, TR_LINES, TR_HEART, TR_SPARK, TR_PUFF, TR_FEATHER, TR_TOAST, TR_POWDER };
// (LD_STILL: no landing of their own, they just stop. A landing never turns them: they've stopped, and stay the way
// up they stopped. LD_FACE used to stand them on their head and LD_SPINOUT spun them round, both after they'd stopped.)
enum Land : uint8_t { LD_SPLAT, LD_DIZZY, LD_FACE, LD_POSE, LD_PUDDLE, LD_HOP, LD_SLOSH, LD_STILL, LD_HERO, LD_PFFT };
// Toasty (FL_TOAST): off the sling upright like anyone, then a quick flip round in the air and rear-first till he
// first hits the ground, lying flat out with his crust trailing, glancing back over it; from there on he's upright
// like anyone. A contrail of crumbs and powder falls behind him (TR_TOAST), and he lands like a hero: a big squash,
// then he stands and holds it (LD_HERO).
// Cheeks (FL_BALLOON) is drawn in pictures of his own (cheeksPic): in the sling he crams his cheeks, fuller the harder
// it's pulled; off it, a moment later, they blow up into two balloons (MMPH!, mouth full). Each bounce lets a puff of
// air out of them (Yeet::air), till they're down to crammed, then to nothing. Down for good, he lets the rest out
// (LD_PFFT): a jet of air out of his mouth that scoots him back a dot or two, then a happy hop. Drawing only: his
// body, for the physics, is his game size like any Lil Blub's.
constexpr float CHEEKS_STUFF_AT = 0.45f;   // how far back the band is pulled (of all the way) before he crams them
constexpr float CHEEKS_BLOW_AT = 0.12f;    // off the sling: when the balloons come out (s)
constexpr float CHEEKS_PUFF = 0.34f;       // the air one bounce lets out
constexpr float CHEEKS_PFFT = 0.9f;        // the landing's PFFT lasts this long (s); then the hop
// Slosh (FL_SLOSH) rolls, through the air and along the ground, as he does at home: his outline stays as it is (it's
// his skin that goes round) and his face turns with how far he has gone, right round and round. He is never scaled:
// wobbling in flight and squashed by each bounce like the others, his outline broke up and his liquid lost dots. A
// bounce squashes him by a single row, and nothing of him is lost (drawYeetSlosh). The liquid in him is the one he
// has at home, on its spring (sloshMove): pressed to his back while he flies, piling up his front as he slows, and
// sloshing on for a while after he has stopped. Stopped, he rolls the shorter way round till his face is upright.
// Drawing only: his physics is any Lil Blunkus's.
constexpr float SLOSH_YEET_GAIN = 2.0f;    // how much further the liquid is thrown here than by the same move at home
constexpr float TOAST_FLIP_AT = 0.3f, TOAST_FLIP_STEP = 0.06f;   // when the flip starts, and each quarter turn of it
constexpr int TOAST_FLIP_STEPS = 5;                               // a turn and a quarter, ending rear-first
struct Style { uint8_t fly, trail, land; const char* cry; };
const Style STYLE[F_COUNT] = {   // one row per Form, in enum order (the comment names the Form, then the look)
  {FL_STRETCH, TR_GOO, LD_SPLAT, "WHEE!"},      // F_DROPPER: (the dropper: never plays)
  {FL_STRETCH, TR_GOO, LD_STILL, "WHEE!"},      // F_BABY: Lil Blob: a teardrop of goo (stopped, it just sits there: so small, the splat was a jumble)
  {FL_SPIN, TR_STAR, LD_DIZZY, "WOO!"},         // F_S0: Blobbert: round, so it spins
  {FL_FLAT, TR_PUFF, LD_HOP, "MOCHI!"},         // F_S0B: Mochi: a frisbee
  {FL_BALLOON, TR_BUBBLE, LD_PFFT, "MMPH!"},    // F_S0C: Cheeks: cheeks blown up like balloons, PFFT when he's down
  {FL_FLIP, TR_CRUMB, LD_FACE, "BEAN!"},        // F_TN_BEAN: Bean: somersaults, lands with a thud (on his head, if that's how he came down)
  {FL_SPINB, TR_SPARK, LD_SPLAT, "BUN!"},       // F_TN_BUN: Bun
  {FL_ROLL, TR_LINES, LD_DIZZY, "NETI!"},       // F_TN_CURL: Neti: rolls like a wheel
  {FL_SPIN, TR_LINES, LD_POSE, "HUZZAH!"},      // F_S1C: Dapper: cartwheels head over heels (forwards: he faces the way he flies), then a bow
  {FL_STIFF, TR_CRUMB, LD_HOP, "BREAD!"},       // F_AD_LOAF: Loaf
  {FL_FLAT, TR_GOO, LD_PUDDLE, "SPLOOSH"},      // F_AD_PUDDLE: Puddles
  {FL_WOBBLE, TR_BUBBLE, LD_HOP, "WIBBLE"},     // F_AD_JELLY: Jelly
  {FL_FLAIL, TR_LEAF, LD_FACE, "SPROING"},      // F_TN_SPROUT: Sprout: leaves everywhere
  {FL_STIFF, TR_LINES, LD_HOP, "BOING!"},       // F_AD_DANGO: SpikyBoi (drawn his own way: his head on its spring)
  {FL_PUFF, TR_PUFF, LD_SPLAT, "POOF!"},        // F_AD_PUFF: Puff
  {FL_SLOSH, TR_GOO, LD_SLOSH, "SLOSH!"},       // F_TN_SLOSH: Slosh: rolls, his liquid sloshing; never scaled
  {FL_WOBBLE, TR_STAR, LD_DIZZY, "WOBBLE"},     // F_TN_WOBBLES: Wobbles
  {FL_TUMBLE, TR_HEART, LD_HOP, "MALLOW"},      // F_TN_MALLOW: Mallow: light as air: tumbles over, barely squashes, stops any side up
  {FL_TOAST, TR_TOAST, LD_HERO, "TOAST!"},      // F_TN_TOASTY: Toasty: flies rear-first, lands like a hero
  {FL_STRETCH, TR_HEART, LD_HOP, "MARSH!"},     // F_AD_MARSHY: Marshy
  {FL_FLAIL, TR_STAR, LD_POSE, "BOOP!"},        // F_AD_BOOP: Boop
  {FL_FLAIL, TR_HEART, LD_DIZZY, "FUBZ!"},      // F_AD_FUBZ: Fubz
  {FL_STIFF, TR_PUFF, LD_HOP, "ZOOM!"},         // F_AD_NIMBUS: Nimbus: a cloud with places to be (hops to be off)
  {FL_ROLL, TR_SPARK, LD_POSE, "ROLLIN"},       // F_AD_BALLBOI: Ballboi
  {FL_WOBBLE, TR_LINES, LD_SPLAT, "BLORB!"},    // F_BB_BLOBBERT: Big Blorbus Blobbert
  {FL_ROLL, TR_STAR, LD_STILL, "WHEEE"},        // F_BB_BALLBOI: Big Blorbus Ballboi (his ball has rolled to a stop)
  {FL_SPINB, TR_STAR, LD_POSE, "MEOW!"},        // F_BB_ALIEN: Big Blorbus Alien Cat
};
int obW(uint8_t k) { return k == OB_WALL ? 3 : k == OB_GUST ? 14 : k == OB_MUD ? 8 : k == OB_CLOUD ? 8 : k == OB_TRAMP ? 7 : k == OB_ROCK ? 6 : 5; }
int obH(uint8_t k) { return k == OB_WALL ? 13 : k == OB_GUST ? 7 : k == OB_MUD ? 2 : k == OB_CLOUD ? 4 : k == OB_TRAMP ? 3 : k == OB_ROCK ? 4 : k == OB_BIRD ? 3 : k == OB_SPRING ? 6 : 5; }
// How far below its top row a solid thing's outline starts, down its column c. The rock's is read off its picture (its
// shoulders are lower than its top: as a plain box, they were hit, and stood on, where nothing is drawn).
int obTop(uint8_t k, int c) {
  if (k != OB_ROCK) return 0;
  const Sprite& sp = SPRITES[SPR_Y_ROCK];
  int r = 0;
  while (r < sp.h - 1 && !sp.px[r * sp.w + c]) r++;
  return r;
}
bool obInAir(uint8_t k) { return k == OB_BIRD || k == OB_CLOUD || k == OB_GUST || k == OB_BUMPER; }
// a line of dots (the sling's band)
void line(Matrix& m, int x0, int y0, int x1, int y1, uint8_t sh) {
  int dx = abs(x1 - x0), dy = -abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
  for (int guard = 0; guard < 200; guard++) {
    m.set(x0, y0, sh);
    if (x0 == x1 && y0 == y1) break;
    const int e2 = 2 * e;
    if (e2 >= dy) { e += dy; x0 += sx; }
    if (e2 <= dx) { e += dx; y0 += sy; }
  }
}
// The fella is solid: what flies past behind them (clouds, birds, their trail) doesn't show through. A picture's
// dots (on: w x h, 0 = none) go down at (x0, y0) with the dots inside it blanked first. Outside is what can be
// reached from beyond the picture without ever stepping towards its top (up: where that is on the screen, 0 above,
// 1 right, 2 below, 3 left: it turns with them). So the dips that open up or sideways (between the ears, by the
// cheeks) stay see-through, but an outline open at the bottom is still closed: Dapper's, once open between his legs, let
// the clouds up into his whole body (and a rule of "between its dots along the row and the column" left a slot of
// sky down his belly from his bow tie).
constexpr int SOLID_MAX = 96;
void putSolid(Matrix& m, int x0, int y0, int w, int h, const uint8_t* on, int up) {
  if (w <= SOLID_MAX && h <= SOLID_MAX) {
    constexpr int CELLS = (SOLID_MAX + 2) * (SOLID_MAX + 2);
    static uint8_t* const out = bigNew<uint8_t>(CELLS);   // (bigNew: 29 KB of scratch from the PSRAM, see lcd.h)
    static int16_t* const st = bigNew<int16_t>(CELLS);
    const int bw = w + 2, bh = h + 2;   // (a dot of room all round to start from)
    const int ux = up == 1 ? 1 : up == 3 ? -1 : 0, uy = up == 0 ? -1 : up == 2 ? 1 : 0;
    int n = 0;
    for (int i = 0; i < bw * bh; i++) {
      const int px = i % bw, py = i / bw;
      out[i] = !px || !py || px == bw - 1 || py == bh - 1;
      if (out[i]) st[n++] = (int16_t)i;
    }
    static const int DX[4] = {-1, 1, 0, 0}, DY[4] = {0, 0, -1, 1};
    while (n) {
      const int p = st[--n], px = p % bw, py = p / bw;
      for (int k = 0; k < 4; k++) {
        if (DX[k] == ux && DY[k] == uy) continue;   // (never towards their top)
        const int nx = px + DX[k], ny = py + DY[k];
        if (nx < 0 || ny < 0 || nx >= bw || ny >= bh) continue;
        const int q = ny * bw + nx;
        if (out[q] || on[(ny - 1) * w + nx - 1]) continue;
        out[q] = 1; st[n++] = (int16_t)q;
      }
    }
    for (int r = 0; r < h; r++) for (int c = 0; c < w; c++)
      if (!on[r * w + c] && !out[(r + 1) * bw + c + 1]) m.set(x0 + c, y0 + r, 0);
  }
  for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) if (on[r * w + c]) m.set(x0 + c, y0 + r, on[r * w + c]);
}
// Squashed or stretched, a picture keeps every bit of its outline. (It used to be drawn by skipping rows and columns, and
// each one skipped left a gap where a corner had been.) Shorter: two rows are folded into one, so whatever touched still
// touches; the pair folded is the one that changes the look least (straight sides first, never the eyes into the mouth).
// Wider: a column is repeated, best where the outline runs level, and the copy has no face on it, so eyes and mouth stay
// the size they are, just further apart. The other way round (a fella on their side) is the same with the picture turned.
// The pictures are in b, SOLID_MAX to a row.
inline int foldRank(uint8_t v) { return v == 2 || v == 3 ? 3 : v == 1 ? 2 : v == 4 ? 1 : 0; }   // the face over the outline, that over grey
void foldRows(uint8_t* b, int w, int& h, int n, bool pairs) {   // pairs: from both ends alike (an even n)
  uint8_t used[SOLID_MAX] = {0};
  auto cost = [&](int r) {
    const uint8_t* p = b + r * SOLID_MAX, *q = p + SOLID_MAX;
    int k = used[r] * 3 + used[r + 1] * 3 + (r == 0 || r == h - 2 ? 4 : 0);
    bool eye = false, mouth = false;
    int grey = 0;   // (grey against nothing)
    for (int c = 0; c < w; c++) {
      const uint8_t u = p[c], v = q[c];
      if (u != v) { if (u && v) k += u == 4 || v == 4 ? 2 : 12; else if (u == 4 || v == 4) grey++; else k++; }   // (12: a face dot would land on the outline. Grey folds best into grey)
      else if (u == 2) k += 2;                                   // (tall eyes get shorter: if need be)
      if (u == 2 || v == 2) eye = true;
      if (u == 3 || v == 3) mouth = true;
      if (u == 3 || v == 3) k += 2;
    }
    return k + grey / 3 + (eye && mouth ? 40 : 0);
  };
  auto fold = [&](int r) {
    uint8_t* p = b + r * SOLID_MAX, *q = p + SOLID_MAX;
    for (int c = 0; c < w; c++) if (foldRank(q[c]) > foldRank(p[c])) p[c] = q[c];
    memmove(q, q + SOLID_MAX, (size_t)(h - r - 2) * SOLID_MAX);
    used[r] = (uint8_t)(used[r] + used[r + 1] + 1);
    memmove(used + r + 1, used + r + 2, (size_t)(h - r - 2));
    h--;
  };
  while (n > 0 && h > 2) {
    const int last = pairs && n > 1 ? (h - 2) / 2 : h - 2;
    int best = 0, bk = 1 << 30;
    for (int r = 0; r <= last; r++) { const int k = cost(r) + (pairs ? cost(h - 2 - r) : 0); if (k < bk) { bk = k; best = r; } }
    const int other = h - 2 - best;
    if (pairs && n > 1 && other > best) { fold(other); n--; }
    fold(best); n--;
  }
}
void addCols(uint8_t* b, int& w, int h, int n, bool pairs) {
  uint8_t used[SOLID_MAX] = {0};
  auto at = [&](int c, int r) -> uint8_t { return c < 0 || r < 0 || c >= w || r >= h ? 0 : b[r * SOLID_MAX + c]; };
  auto cost = [&](int c) {
    int k = used[c] * 4 + abs(2 * c - (w - 1)) / 4;   // (towards the middle, and spread out)
    for (int r = 0; r < h; r++) {
      const uint8_t v = at(c, r);
      if (v == 1 && (at(c, r - 1) == 1 || at(c, r + 1) == 1)) k += 4;        // a side: it would come out two thick
      else if (v == 1 && at(c - 1, r) != 1 && at(c + 1, r) != 1) k += 3;     // a tip (an ear)
      else if (v == 2 || v == 3) k += 1;
    }
    return k;
  };
  auto add = [&](int c, bool before) {   // a copy of column c next to it
    for (int r = 0; r < h; r++) {
      uint8_t* p = b + r * SOLID_MAX;
      uint8_t v = p[c];
      if (v == 2 || v == 3) v = at(c - 1, r) == 4 || at(c + 1, r) == 4 ? 4 : 0;   // (no face on the copy, only the grey it's set in)
      memmove(p + c + 1, p + c, (size_t)(w - c));
      p[before ? c : c + 1] = v;
    }
    memmove(used + c + 1, used + c, (size_t)(w - c));
    used[c]++; used[c + 1]++;
    w++;
  };
  while (n > 0 && w < SOLID_MAX - 2) {
    const bool two = pairs && n > 1;
    int best = 0, bk = 1 << 30;
    for (int c = 0; c <= (two ? (w - 1) / 2 : w - 1); c++) { const int k = two ? cost(c) + cost(w - 1 - c) : cost(c); if (k < bk) { bk = k; best = c; } }
    if (two) { const int m = w - 1 - best; add(m, true); add(best, false); n -= 2; }   // (both on the inner side)
    else { add(best, false); n--; }
  }
}
void turnOver(uint8_t* b, int& w, int& h) {   // rows for columns
  const int n = w > h ? w : h;
  for (int r = 0; r < n; r++) for (int c = r + 1; c < n; c++) { const uint8_t t = b[r * SOLID_MAX + c]; b[r * SOLID_MAX + c] = b[c * SOLID_MAX + r]; b[c * SOLID_MAX + r] = t; }
  const int t = w; w = h; h = t;
}
// The size a picture is drawn at, stretched sx by sy. The width grows and shrinks by an even number of dots, so a
// picture that is the same both sides stays so. A tiny one (Lil Blob's 7x5) has no dot to spare: it is never drawn smaller.
void yeetSize(const Sprite& sp, float sx, float sy, int& W2, int& H2) {
  W2 = (int)lroundf(sp.w * sx); H2 = (int)lroundf(sp.h * sy);
  if (W2 < 1) W2 = 1;
  if (H2 < 1) H2 = 1;
  if ((W2 - sp.w) & 1) W2++;
  if (sp.w <= 8 && sp.h <= 6) { if (W2 < sp.w) W2 = sp.w; if (H2 < sp.h) H2 = sp.h; }
}
// how much a bounce squashes them (wider by this share, and shorter): Mallow weighs next to nothing
// (and Lil Ballboi is in a hard shell: squashed more, his face was crushed)
inline float bounceSquash(Form f) { return f == F_TN_MALLOW || f == F_AD_BALLBOI ? 0.1f : 0.25f; }
}  // namespace

void Game::startYeet() {
  memset(&yt_, 0, sizeof yt_);
  yt_.x = seatX(spriteW(gameSprite())); yt_.y = restY(spikyYeet(form()), spriteH(gameSprite())); yt_.nextOb = 46.0f;   // (the first thing is just past the edge of the screen)
  yt_.bodyX = yt_.x;
  yt_.lastHit = -1; yt_.gyScr = -1;   // (nothing drawn yet)
  yt_.lastFx = yt_.x; sloshQ_ = sloshV_ = 0;   // (Slosh: the liquid level)
  selIcon_ = IC_PLAY;
  setScreen(S_YEET);
}

// The flier's own noises: a set for each stage, the secret looks one each (scene_sounds.inc). (The things out there
// sound the same whoever hits them.) Only Lil Blub and Lil Blunkus have looks with a flourish.
Sound Game::yeetSound(int form, int which) {
  static const Sound SET[7][YS_COUNT] = {   // STRETCH, LAUNCH, BOUNCE, SPLAT, PUFF, GLINT
    {SND_Y_BLOB_STRETCH, SND_Y_BLOB_LAUNCH, SND_Y_BLOB_BOUNCE, SND_Y_BLOB_SPLAT, SND_BLOW, SND_SPARKLE},
    {SND_Y_BLUB_STRETCH, SND_Y_BLUB_LAUNCH, SND_Y_BLUB_BOUNCE, SND_Y_BLUB_SPLAT, SND_Y_BLUB_PUFF, SND_Y_BLUB_GLINT},
    {SND_Y_BLUNK_STRETCH, SND_Y_BLUNK_LAUNCH, SND_Y_BLUNK_BOUNCE, SND_Y_BLUNK_SPLAT, SND_BLOW, SND_Y_BLUNK_GLINT},
    {SND_Y_FELLA_STRETCH, SND_Y_FELLA_LAUNCH, SND_Y_FELLA_BOUNCE, SND_Y_FELLA_SPLAT, SND_BLOW, SND_SPARKLE},
    {SND_Y_BIGBBT_STRETCH, SND_Y_BIGBBT_LAUNCH, SND_Y_BIGBBT_BOUNCE, SND_Y_BIGBBT_SPLAT, SND_BLOW, SND_SPARKLE},
    {SND_Y_BIGBALL_STRETCH, SND_Y_BIGBALL_LAUNCH, SND_Y_BIGBALL_BOUNCE, SND_Y_BIGBALL_SPLAT, SND_BLOW, SND_SPARKLE},
    {SND_Y_ALIEN_STRETCH, SND_Y_ALIEN_LAUNCH, SND_Y_ALIEN_BOUNCE, SND_Y_ALIEN_SPLAT, SND_BLOW, SND_SPARKLE},
  };
  const int stage = stageOfForm((Form)form);
  return SET[stage < 4 ? stage : form == F_BB_BALLBOI ? 5 : form == F_BB_ALIEN ? 6 : 4][which];
}

void Game::yeetLaunch(float pullX, float pullY) {
  Yeet& Y = yt_;
  const YeetPhys& P = PHYS[stageOfForm(form())];
  const float len = sqrtf(pullX * pullX + pullY * pullY);
  if (len > YEET_PULL) { pullX *= YEET_PULL / len; pullY *= YEET_PULL / len; }
  if (pullX > 0) pullX = 0;   // (the band only pulls back)
  const int id = gameSprite();
  const bool spk = spikyYeet(form());
  const float sy = restY(spk, spriteH(id)) - (spk ? Y.raise : 0.0f), hh = spk ? SPIKY_HEAD : spriteH(id);
  if (sy + pullY + hh * 0.5f > GY) pullY = GY - hh * 0.5f - sy;   // (not down through the ground)
  Y.x = seatX(spriteW(id)) + pullX; Y.y = sy + pullY;
  Y.vx = -pullX * P.k; Y.vy = -pullY * P.k;
  Y.phase = 2; Y.t = 0; Y.aiming = false; Y.splatDone = false; Y.touched = false; Y.air = 1;
  sound(yeetSound(form(), YS_LAUNCH));
}

// the fella drawn turned (rot: quarter turns clockwise) and stretched (sx, sy), centred on (cx, cy) in screen dots
void Game::drawYeetFella(float cx, float cy, int rot, float sx, float sy, bool flip, int mode, int own) {
  const int id = own >= 0 ? own : gameArtSprite();   // (a Big Blorbus: its own look, shrunk to its Lil Fella's size)
  sx *= gameFit(); sy *= gameFit();
  const Sprite& sp = SPRITES[id];
  const int w = sp.w, h = sp.h;
  int W2, H2; yeetSize(sp, sx, sy, W2, H2);
  if (id == SPR_BB_BLOBBERT && H2 < 5) H2 = 5;   // (Big Blob, drawn by his shape below: no flatter than this)
  rot &= 3;
  // Puddles is all outline and thin: squashed flat (FLAT flight, the SPLOOSH landing) folding rows leaves
  // him a solid line. He is scaled by his shape instead (shapeScale), which keeps every bit of it. So is Big Blob: shrunk to
  // his Lil Fella's size, there would be little left of him. (He's never drawn under 5 dots tall, see
  // above: flatter than that, a SPLAT with his eyes shut, his eyes sit in the outline and the shut ones leave holes.)
  static uint8_t* const shp = bigNew<uint8_t>(SHAPE_MAX * SHAPE_MAX);
  const bool byShape = (id == SPR_AD_PUDDLE || id == SPR_BB_BLOBBERT) && (W2 != w || H2 != h) && W2 <= SHAPE_MAX && H2 <= SHAPE_MAX;
  if (byShape) shapeScale(id, W2, H2, shp);
  // everyone else: folded and filled out to size (foldRows, addCols)
  static uint8_t* const art = bigNew<uint8_t>(SOLID_MAX * SOLID_MAX);
  if (W2 > SOLID_MAX - 2) W2 = SOLID_MAX - 2;   // (never, today)
  if (H2 > SOLID_MAX - 2) H2 = SOLID_MAX - 2;
  if (!byShape) {
    memset(art, 0, SOLID_MAX * SOLID_MAX);
    for (int r = 0; r < h; r++) memcpy(art + r * SOLID_MAX, sp.px + r * w, (size_t)w);
    int aw = w, ah = h;
    if (H2 < ah) foldRows(art, aw, ah, ah - H2, false);
    if (W2 > aw) addCols(art, aw, ah, W2 - aw, true);
    if (W2 < aw || H2 > ah) {
      turnOver(art, aw, ah);   // (now aw is the height, ah the width)
      if (W2 < ah) foldRows(art, aw, ah, ah - W2, true);
      if (H2 > aw) addCols(art, aw, ah, H2 - aw, false);
      turnOver(art, aw, ah);
    }
    W2 = aw; H2 = ah;
  }
  const int RW = rot & 1 ? H2 : W2, RH = rot & 1 ? W2 : H2;
  const int x0 = (int)lroundf(cx - RW / 2.0f), y0 = (int)lroundf(cy - RH / 2.0f);
  // drawn into pic first, then put down solid (putSolid); one too big for it (never, today) goes straight down
  static uint8_t* const pic = bigNew<uint8_t>(SOLID_MAX * SOLID_MAX);
  const bool solid = RW <= SOLID_MAX && RH <= SOLID_MAX;
  if (solid) memset(pic, 0, (size_t)RW * RH);
  auto dot = [&](int rx, int ry, uint8_t s) { if (solid) pic[ry * RW + rx] = s; else m_.set(x0 + rx, y0 + ry, s); };
  for (int ry = 0; ry < RH; ry++)
    for (int rx = 0; rx < RW; rx++) {
      int u, v;
      switch (rot) {
        case 1: u = ry; v = H2 - 1 - rx; break;
        case 2: u = W2 - 1 - rx; v = H2 - 1 - ry; break;
        case 3: u = W2 - 1 - ry; v = rx; break;
        default: u = rx; v = ry; break;
      }
      if (byShape) {
        const int uu = flip ? W2 - 1 - u : u;
        const uint8_t p = shp[v * W2 + uu];
        if (!p) continue;
        if (p == 2 && mode == 1 && v + 1 < H2 && shp[(v + 1) * W2 + uu] == 2) continue;   // eyes squeezed shut
        dot(rx, ry, p == 4 ? SH_MID : SH_INK);
        continue;
      }
      const int c = flip ? W2 - 1 - u : u;
      const uint8_t* const at = art + v * SOLID_MAX + c;
      uint8_t p = *at;
      if (mode == 2) {   // eyes moved a row up the picture (Toasty flying rear-first: looking back over his crust)
        if (p == 2) p = 0;
        if (v + 1 < H2 && at[SOLID_MAX] == 2) p = 2;
      }
      if (!p) continue;
      if (p == 2 && mode == 1 && v + 1 < H2 && at[SOLID_MAX] == 2) continue;   // eyes squeezed shut
      dot(rx, ry, p == 4 ? SH_MID : SH_INK);
    }
  if (solid) putSolid(m_, x0, y0, RW, RH, pic, rot);   // (turned rot quarters clockwise: their top is that way round)
}

// Slosh in YEET, drawn as at home and never scaled (slosh::picture): his outline as it is, his face turned by how far
// he has rolled (Y.spin, in quarter turns), the liquid where it has sloshed to, the lump of what he has eaten riding
// in it. squashed (a bounce): one row shorter, two rows of his middle drawn as one, so every dot of his outline and
// face is still there; his bottom stays where it is. Put down solid, like everyone. cx, cy: his middle, in screen
// dots. False, and nothing drawn, if his picture isn't the one slosh::picture was written for.
bool Game::drawYeetSlosh(float cx, float cy, bool squashed) {
  const Sprite& sp = SPRITES[SPR_TN_SLOSH];
  const int w = sp.w, h = sp.h;
  uint8_t px[slosh::PX];
  slosh::Look L; L.turn = yt_.spin * (PI_F * 0.5f); L.q = sloshQ_; L.lump = sloshLump();
  if (!slosh::picture(px, L)) return false;
  int H = h;
  if (squashed && h >= 8) {
    const int ra = h / 2 + 1;   // (rows 7 and 8 of his 12: the widest of him, where his sides are straight)
    auto rank = [](uint8_t v) { return v == 2 || v == 3 ? 3 : v == 1 ? 2 : v == 4 ? 1 : 0; };   // his face over his outline, that over what's in him
    for (int c = 0; c < w; c++) { const uint8_t a = px[ra * w + c], b = px[(ra + 1) * w + c]; if (rank(b) > rank(a)) px[ra * w + c] = b; }
    memmove(px + (ra + 1) * w, px + (ra + 2) * w, (size_t)(h - ra - 2) * w);
    H = h - 1;
  }
  for (int i = 0; i < w * H; i++) px[i] = !px[i] ? 0 : px[i] == 4 ? SH_MID : SH_INK;
  putSolid(m_, (int)lroundf(cx - w / 2.0f), (int)lroundf(cy - h / 2.0f) + (h - H), w, H, px, 0);
  return true;
}

// Toasty hits something: crumbs jump off him both ways (n of them; the oldest of his contrail make room)
void Game::yeetCrumbs(float y, int n) {
  Yeet& Y = yt_;
  for (int i = 0; i < n; i++) {
    int s = 0;
    for (int k = 1; k < YEET_PARTS; k++) if (Y.pt[k].life < Y.pt[s].life) s = k;
    const float side = i & 1 ? 1.0f : -1.0f, out = (float)(i / 2);
    Y.pt[s] = {Y.x + side * (3.0f + out), y - 1.0f, side * (7.0f + out * 5.0f) + Y.vx * 0.3f, -15.0f + out * 3.5f, 0.75f + 0.05f * (i % 3), (uint8_t)(i % 4 == 2 ? TR_POWDER : TR_TOAST)};
  }
}

// what flies off them (the trail, feathers, crumbs), on its way
void Game::yeetParts(float dtReal) {
  for (int k = 0; k < YEET_PARTS; k++) if (yt_.pt[k].life > 0) {
    auto& q = yt_.pt[k];
    q.life -= dtReal; q.x += q.vx * dtReal; q.y += q.vy * dtReal;
    if (q.k == TR_GOO || q.k == TR_FEATHER || q.k == TR_TOAST || q.k == TR_POWDER) q.vy += 30.0f * dtReal;
    if ((q.k == TR_TOAST || q.k == TR_POWDER) && q.y > GY - 1) { q.y = GY - 1; q.vy = 0; q.vx *= 0.5f; }   // (crumbs come down on the ground and lie there)
  }
}

void Game::yeetStep(float dtReal) {
  Yeet& Y = yt_;
  if (Y.phase != 2) return;
  const int stage = stageOfForm(form());
  const YeetPhys& P = PHYS[stage];
  const int id = gameSprite();
  const bool spk = spikyYeet(form());
  const int sw = spriteW(id), sh = spk ? SPIKY_HEAD : spriteH(id);   // (SpikyBoi: only his head flies)
  const bool turns = boxTurns(form());
  const bool cheeks = STYLE[form() < F_COUNT ? form() : 0].fly == FL_BALLOON;
  // more things out past the edge of the screen
  while (Y.nextOb < Y.camX + 90.0f) {
    int slot = -1;
    for (int i = 0; i < YEET_OBS; i++) if (!Y.ob[i].on) { slot = i; break; }
    if (slot < 0) break;
    int total = 0; for (int k = 0; k < OB_KINDS; k++) total += OB_WEIGHT[k];
    int r = (int)(pet.rnd() % (uint32_t)total), kind = 0;
    while (r >= OB_WEIGHT[kind]) { r -= OB_WEIGHT[kind]; kind++; }
    YeetOb& o = Y.ob[slot];
    o.on = true; o.kind = (uint8_t)kind; o.t = 0; o.x = Y.nextOb;
    o.y = obInAir(o.kind) ? GY - obH(o.kind) - pet.rndRange(6.0f, 32.0f) : GY - obH(o.kind);
    if (o.kind == OB_MUD) o.y = GY - 1;   // (mud lies in the ground)
    Y.nextOb += pet.rndRange(22.0f, 46.0f);
  }
  const int steps = 4;
  const float h = dtReal / steps;
  const float squashed = Y.squash;
  const bool wasDown = Y.splatDone;
  for (int s = 0; s < steps; s++) {
    Y.t += h;
    if (Y.hitT > 0) Y.hitT -= h;
    if (Y.squash > 0) Y.squash -= h;
    const bool odd = turns && (Y.rot & 1) != 0;
    const float hx = (odd ? sh : sw) * 0.5f, hy = (odd ? sw : sh) * 0.5f;
    const float px = Y.x, py = Y.y;
    const bool tired = Y.t > 18.0f;   // (a very long flight: everything stops helping and they come down to rest)
    if (Y.vy < 0) Y.cloudE = 0;   // (sent up again: whatever a cloud took up has been given back, or is done with)
    Y.vy += P.g * h;
    Y.vx -= Y.vx * (P.drag + (tired ? 3.0f : 0.0f)) * h;
    Y.vy -= Y.vy * P.drag * 0.5f * h;
    Y.x += Y.vx * h; Y.y += Y.vy * h;
    // the back wall (the sling's post)
    if (Y.x - hx < 0) { Y.x = hx; Y.vx = fabsf(Y.vx) * 0.5f; }
    Y.onGround = false; Y.inMud = false;
    auto landing = [&] { Y.vy = sqrtf(Y.vy * Y.vy + Y.cloudE); Y.cloudE = 0; };   // coming down on something: with the fall a cloud took up
    // things out there
    for (int i = 0; i < YEET_OBS; i++) {
      YeetOb& o = Y.ob[i];
      if (!o.on) continue;
      if (o.kind == OB_BIRD) { o.x -= 5.0f * h; o.t += h; }
      if (o.x < Y.camX - 40.0f) { o.on = false; continue; }
      const float ow = (float)obW(o.kind), oh = (float)obH(o.kind);
      const bool over = Y.x + hx - 0.5f > o.x && Y.x - hx + 0.5f < o.x + ow && Y.y + hy - 0.5f > o.y && Y.y - hy + 0.5f < o.y + oh;
      const bool fresh = !(Y.lastHit == i && Y.hitT > 0);
      if (tired && o.kind != OB_ROCK && o.kind != OB_MUD) continue;
      switch (o.kind) {
        case OB_TRAMP:
          if (over && Y.vy > 0 && py + hy <= o.y + 1.5f) { landing(); Y.y = o.y - hy; Y.vy = -(fabsf(Y.vy) * 0.8f + 26.0f); Y.vx += 4.0f; Y.squash = 0.15f; if (fresh) sound(SND_BOING); Y.lastHit = i; Y.hitT = 0.25f; }
          break;
        case OB_SPRING:
          if (over && fresh) { Y.y = o.y - hy; Y.vy = -40.0f; Y.vx = (Y.vx > 18.0f ? Y.vx : 18.0f) + 6.0f; sound(SND_BOING); Y.lastHit = i; Y.hitT = 0.3f; o.t = 0.3f; }
          break;
        case OB_ROCK: case OB_WALL: {
          // Its outline, a column at a time: the highest one under them is what they land on, and the first one in their
          // way (higher than their feet) is what they run into.
          const int cols = obW(o.kind);
          const float feet = Y.y + hy;
          float top = GY;
          int first = -1, last = -1;
          for (int c = 0; c < cols; c++) {
            if (Y.x + hx - 0.5f <= o.x + c || Y.x - hx + 0.5f >= o.x + c + 1) continue;
            const float ct = o.y + obTop(o.kind, c);
            if (ct < top) top = ct;
            if (feet - 0.5f > ct) { if (first < 0) first = c; last = c; }
          }
          const bool hit = over && first >= 0;
          const bool onTop = top < GY && Y.vy >= 0 && py + hy <= top + 1.0f && feet >= top - 0.6f;   // (resting on it counts, not just landing)
          if (!hit && !onTop) break;
          if (P.heavy && fabsf(Y.vx) > 26.0f) { o.on = false; Y.vx *= 0.75f; sound(SND_POOF); break; }   // smashed
          if (onTop) {   // landed on top
            landing();
            Y.y = top - hy;
            if (Y.vy > 10.0f) { Y.vy = -Y.vy * P.rest; Y.squash = 0.12f; } else { Y.vy = 0; Y.onGround = true; }
          } else if (px < o.x + ow * 0.5f) { Y.x = o.x + first - hx; Y.vx = -fabsf(Y.vx) * 0.45f; if (fresh) sound(SND_GRUMBLE); Y.lastHit = i; Y.hitT = 0.3f; }
          else { Y.x = o.x + last + 1 + hx; Y.vx = fabsf(Y.vx) * 0.45f; }
          break;
        }
        case OB_BIRD:   // hit any way at all, it's gone in a burst of feathers
          if (!over || !fresh) break;
          o.on = false;
          sound(SND_Y_BIRD);   // (pop! tweet-tweet)
          for (int k = 0; k < YEET_PARTS; k++) if (Y.pt[k].life <= 0) { Y.pt[k] = {o.x + 2, o.y + 1, pet.rndRange(-8, 8), pet.rndRange(-10, 2), 0.7f, TR_FEATHER}; }
          if (Y.vy > 0 && py + hy <= o.y + BIRD_BACK) {   // come down on its back: they bounce off it, losing nothing
            landing();   // (with the fall a cloud took up)
            Y.y = o.y - hy; Y.vy = -Y.vy; Y.squash = 0.15f;
            sound(yeetSound(form(), YS_BOUNCE));
          } else {   // flown into, from under it or the side: it knocks them down and slows them
            if (P.heavy) Y.vx *= 0.9f;
            else { Y.vx *= 0.55f; Y.vy = (Y.vy > 0 ? Y.vy : 0) + 18.0f; }
            sound(SND_LOSE);
          }
          break;
        case OB_CLOUD:
          if (o.t > 0) o.t -= h;   // (still counting: the same float, no second puff)
          if (!over || Y.vy <= 0 || Y.y + hy >= GY - 0.6f) break;   // (on their way up, or down on the ground under a low one: it leaves them be)
          {   // it holds them up, and keeps the fall it takes up...
            const float was = Y.vy;
            Y.vy -= P.g * h;
            Y.vy += (CLOUD_SINK - Y.vy) * clampFloat(CLOUD_CATCH * h, 0, 1);
            Y.cloudE += was * was - Y.vy * Y.vy;
            if (Y.cloudE < 0) Y.cloudE = 0;
          }
          if (Y.vx < CLOUD_DRIFT) Y.vx += (CLOUD_DRIFT - Y.vx) * clampFloat(6.0f * h, 0, 1);   // ...and carries on a slow one
          else Y.vx += Y.vx * P.drag * h;   // (no air drag in it)
          if (o.t <= 0) sound(SND_BLOW);
          o.t = 0.25f;
          break;
        case OB_GUST:
          if (over) { Y.vx += 45.0f * h; Y.vy -= 30.0f * h; if (Y.gustT <= 0) sound(SND_BLOW); Y.gustT = 0.5f; }
          break;
        case OB_BUMPER: {
          const float cx = o.x + 2.5f, cy = o.y + 2.5f, R = 2.5f + (hx < hy ? hx : hy) * 0.8f;
          const float ddx = Y.x - cx, ddy = Y.y - cy, d = sqrtf(ddx * ddx + ddy * ddy);
          if (d < R && d > 0.01f) {
            const float nx = ddx / d, ny = ddy / d;
            Y.x = cx + nx * R; Y.y = cy + ny * R;
            const float vn = Y.vx * nx + Y.vy * ny;
            if (vn < 0) { Y.vx -= 2 * vn * nx; Y.vy -= 2 * vn * ny; }
            Y.vx *= 1.1f; Y.vy *= 1.1f;
            const float sp = sqrtf(Y.vx * Y.vx + Y.vy * Y.vy);
            if (sp < 30.0f && sp > 0.01f) { Y.vx *= 30.0f / sp; Y.vy *= 30.0f / sp; }
            if (fresh) sound(SND_COIN);
            Y.lastHit = i; Y.hitT = 0.2f; o.t = 0.25f;
          }
          break;
        }
        case OB_MUD:
          if (Y.x > o.x && Y.x < o.x + ow && Y.y + hy >= GY - 0.6f) Y.inMud = true;
          break;
        default: break;
      }
    }
    if (Y.gustT > 0) Y.gustT -= h;
    // the ground
    if (Y.y + hy >= GY) {
      Y.y = GY - hy; Y.touched = true;
      if (Y.vy >= 0) landing();
      if (Y.vy > 10.0f && !Y.inMud) {
        Y.vy = -Y.vy * P.rest; Y.squash = 0.15f; sound(yeetSound(form(), YS_BOUNCE));
        if (cheeks && Y.air > 0) {   // a puff of air squeezed out of each cheek
          Y.air -= CHEEKS_PUFF;
          for (int side = -1, k = 0; side <= 1 && k < YEET_PARTS; k++) if (Y.pt[k].life <= 0) { Y.pt[k] = {Y.x + side * 4.0f, Y.y, side * 9.0f, -5.0f, 0.45f, TR_PUFF}; side += 2; }
        }
      }
      else if (Y.vy >= 0) { if (!Y.splatDone) { Y.splatDone = true; sound(yeetSound(form(), YS_SPLAT)); } Y.vy = 0; Y.onGround = true; }   // (on their way up off the ground: leave them be)
    }
    if (Y.onGround) {   // rolling to a stop (mud stops them dead)
      const float dec = P.fric * (Y.inMud ? 9.0f : 1.0f) * h;
      if (fabsf(Y.vx) <= dec) Y.vx = 0; else Y.vx -= Y.vx > 0 ? dec : -dec;
    }
  }
  // Toasty: crumbs at every bounce, and when he comes down for good
  if (form() == F_TN_TOASTY && (Y.squash > squashed || (Y.splatDone && !wasDown))) yeetCrumbs(Y.y + (turns && (Y.rot & 1) ? sw : sh) * 0.5f, 8);
  // SpikyBoi's pot: left behind (off the screen) until the cactus is down and slowing, then it slides in after it
  if (spk && Y.onGround && fabsf(Y.vx) < SPIKY_CATCHUP) {
    if (Y.bodyX < Y.camX - sw) Y.bodyX = Y.camX - sw;   // (just off the left edge: it comes in from there)
    const float target = Y.x - (Y.vx >= 0 ? sw + 2.0f : -(sw + 2.0f));
    const float step = 45.0f * dtReal;
    if (fabsf(target - Y.bodyX) <= step) Y.bodyX = target; else Y.bodyX += target > Y.bodyX ? step : -step;
  }
  // spinning: how fast depends on how fast they're going. Rolling looks turn with the ground, and so do the spinners
  // once they're down: they used to spin on at a rate of their own, the same way whichever way they went (SPINB
  // backwards along the ground), then stop dead at 5 dots/s while still sliding.
  const Style& st = STYLE[form() < F_COUNT ? form() : 0];
  const float speed = sqrtf(Y.vx * Y.vx + Y.vy * Y.vy);
  const float rolled = Y.vx * dtReal / (sw * 0.8f) * 4.0f / PI_F;   // quarter turns along the ground this frame
  if (st.fly == FL_ROLL || st.fly == FL_SLOSH) Y.spin += rolled;   // (Slosh: in the air too, and his face turns smoothly with it)
  else if (st.fly == FL_SPIN || st.fly == FL_SPINB || st.fly == FL_TUMBLE) {
    if (!Y.onGround) Y.spin += dtReal * speed * (st.fly == FL_TUMBLE ? 0.06f : 0.12f);
    else Y.spin += st.fly == FL_SPINB ? -rolled : rolled;   // (SPINB's turns are drawn the other way round)
  }
  // Bun, all but stopped, rolls over the shorter way till sat the right way up (as at home), and only then has
  // stopped. (Bun used to come to rest on a side or upside down, wherever the roll left off.)
  bool settling = false;
  if (form() == F_TN_BUN && Y.onGround && fabsf(Y.vx) < 0.8f) {
    const int r = (-(int)floorf(Y.spin)) & 3;   // the quarter turn Bun's drawn at (FL_SPINB)
    if (r) {
      settling = true;
      // spin going down turns her on (r+1), going up back (r-1); level pegging, the way she was rolling
      const bool down = r == 2 ? Y.vx >= 0 : r == 3;
      const float step = clampFloat(dtReal * 7.0f, 0, 0.5f);
      Y.spin += down ? -step : step;
      if (((-(int)floorf(Y.spin)) & 3) == 0) Y.spin = floorf(Y.spin) + 0.5f;   // (well inside upright: no flicker back)
    }
  }
  // Neti never stops on his right side, balanced on his tail: he rolls on a quarter turn more, the way he was going.
  if (form() == F_TN_CURL && Y.onGround && fabsf(Y.vx) < 0.8f && ((int)floorf(Y.spin) & 3) == 1) {
    settling = true;
    const float step = clampFloat(dtReal * 7.0f, 0, 0.5f);
    Y.spin += Y.vx >= 0 ? step : -step;
    if (((int)floorf(Y.spin) & 3) != 1) Y.spin = floorf(Y.spin) + 0.5f;   // (well inside it: no flicker back)
  }
  // Slosh, all but stopped, rolls the shorter way round till his face is the right way up (4 quarter turns is once
  // round), and only then has stopped.
  if (st.fly == FL_SLOSH && Y.onGround && fabsf(Y.vx) < 0.8f) {
    const float up = roundf(Y.spin / 4.0f) * 4.0f, off = up - Y.spin;
    if (fabsf(off) > 0.02f) {
      settling = true;
      const float step = fmaxf(fabsf(off) * (1.0f - expf(-7.0f * dtReal)), 1.2f * dtReal);   // (eases in, and gets there)
      Y.spin += fabsf(off) <= step ? off : off > 0 ? step : -step;
    } else Y.spin = up;
  }
  // a trail behind them
  const bool toast = st.trail == TR_TOAST;
  const float rate = toast ? 20.0f : 12.0f;   // (Toasty's contrail: thicker)
  if (st.trail != TR_NONE && !Y.onGround && speed > 8.0f && ((int)(Y.t * rate) != (int)((Y.t - dtReal) * rate))) {
    for (int k = 0; k < YEET_PARTS; k++) if (Y.pt[k].life <= 0) {
      const float back = (turns && (Y.rot & 1) ? sh : sw) * 0.5f;   // (from behind them, however they're turned)
      if (toast)   // crumbs and flecks of powder that drift off behind and fall
        Y.pt[k] = {Y.x - (Y.vx > 0 ? back : -back), Y.y + pet.rndRange(-2, 2), -Y.vx * 0.1f + pet.rndRange(-3, 3), pet.rndRange(-5, 0), 0.6f, (uint8_t)(pet.rnd() % 3 ? TR_TOAST : TR_POWDER)};
      else Y.pt[k] = {Y.x - (Y.vx > 0 ? sw * 0.5f : -sw * 0.5f), Y.y + pet.rndRange(-2, 2), -Y.vx * 0.1f, st.trail == TR_GOO ? 6.0f : st.trail == TR_LEAF ? 3.0f : -1.0f, 0.6f, st.trail};
      break;
    }
  }
  yeetParts(dtReal);
  // the camera follows (up too, when they go high)
  const float tx = Y.x - 13.0f > 0 ? Y.x - 13.0f : 0;
  Y.camX += (tx - Y.camX) * clampFloat(dtReal * 7.0f, 0, 1);
  const bool odd = turns && (Y.rot & 1) != 0;
  const float top = Y.y - (odd ? sw : sh) * 0.5f;
  const float ty = top < 8.0f ? top - 8.0f : 0.0f;   // (clear of the HUD at the top)
  Y.camY += (ty - Y.camY) * clampFloat(dtReal * 7.0f, 0, 1);
  // ...but never so far up that their feet leave the bottom of the screen: coming down fast, the camera used to
  // lag behind and the ground (and their bottom rows) were still off the screen when they landed
  {
    const float tall = (sw > sh ? sw : sh) * 0.75f + 1.0f;        // half their height, with room for a stretch or a turn
    const float lo = Y.y + tall - GY;                              // the camera may not be above this
    if (Y.camY < lo) Y.camY = lo < 0 ? lo : 0;
  }
  Y.meters = (int)((Y.x - seatX(sw)) / DOTS_PER_M + 0.5f);
  if (Y.meters < 0) Y.meters = 0;
  // stopped?
  if (Y.onGround && fabsf(Y.vx) < 0.8f && !settling) Y.rest += dtReal; else Y.rest = 0;
  if (Y.rest > 0.5f || Y.t > 30.0f) {
    Y.phase = 3; Y.landT = 0;
    // the score
    const int m = Y.meters;
    Y.hearts = m >= 150 ? 4 : m >= 100 ? 3 : m >= 60 ? 2 : m >= 30 ? 1 : 0;
    pet.exercise(4.0f + 5.0f * Y.hearts, 0.3f + 0.2f * Y.hearts, 0.8f + 0.2f * Y.hearts);
    sv.lifeGames++;
    if (m > sv.yeetBest) { Y.best = true; sv.yeetBest = (uint16_t)(m > 65535 ? 65535 : m); }
  }
}

void Game::screenYeet() {
  Yeet& Y = yt_;
  // (No icons here: the game has the whole screen, and BACK leaves it. The icons used to stay live where they'd be on
  // the home screen, unseen: a tap or a short pull near the top or bottom fed them, switched the light or quit.)
  char b[16];
  const Form f = form();
  const Style& st = STYLE[f < F_COUNT ? f : 0];
  if (Y.phase == 0) {   // the card: how to play, and the best so far
    m_.smallCenter(YOY + 1, "PULL BACK");
    m_.smallCenter(YOY + 7, "AND RELEASE");
    m_.smallCenter(YOY + 13, "TO YEET!");
    if (sv.yeetBest) snprintf(b, sizeof b, "BEST %uM", (unsigned)sv.yeetBest); else snprintf(b, sizeof b, "BEST -");
    m_.smallCenter(YOY + 22, b, SH_MID);
    Y.t += dt;
    if (Y.t > 0.3f && in.tap && !onBack()) { Y.phase = 1; Y.t = 0; sound(SND_TAP); }
    return;
  }
  const int id = gameSprite();
  const bool spk = spikyYeet(f);
  const int fullH = spriteH(id), sw = spriteW(id), sh = spk ? SPIKY_HEAD : fullH;   // (sh: the part that flies)
  if (spk && Y.phase == 1) {   // touched: the spring lifts the cactus up over the pot (and lets it down if you let go)
    const float want = Y.aiming ? SPIKY_RAISE : 0.0f;
    Y.raise += (want - Y.raise) * clampFloat(dt * 12.0f, 0, 1);
  }
  const float rY = restY(spk, fullH) - (spk ? Y.raise : 0.0f);
  int dx, dy;
  if (Y.phase == 1) {   // aiming: press anywhere and drag back
    Y.t += dt;
    if (in.pressed && !onBack() && inMatrix(in.px, in.py, dx, dy) && Y.t > 0.2f) Y.aiming = true;
    if (Y.aiming && in.down) {   // the band gives a little: a finger dragged ~15 mm pulls it all the way
      float pxv = (in.x - in.px) * YEET_DRAG / DOT, pyv = (in.y - in.py) * YEET_DRAG / DOT;
      if (pxv > 0) pxv = 0;
      const float len = sqrtf(pxv * pxv + pyv * pyv);
      if (len > YEET_PULL) { pxv *= YEET_PULL / len; pyv *= YEET_PULL / len; }
      if (rY + pyv + sh * 0.5f > GY) pyv = GY - sh * 0.5f - rY;   // (not down through the ground)
      if ((int)(sqrtf(pxv * pxv + pyv * pyv) / 3.0f) != (int)(sqrtf(Y.pullX * Y.pullX + Y.pullY * Y.pullY) / 3.0f)) sound(yeetSound(form(), YS_STRETCH));   // the band creaks as it gives
      Y.pullX = pxv; Y.pullY = pyv;
    }
    if (Y.aiming && !in.down) {   // let go
      Y.aiming = false;
      if (sqrtf(Y.pullX * Y.pullX + Y.pullY * Y.pullY) >= 2.0f) yeetLaunch(Y.pullX, Y.pullY);
      Y.pullX = Y.pullY = 0;
    }
  } else if (Y.phase == 2) yeetStep(dt);
  else {
    if (Y.phase == 3 && Y.landT == 0 && f == F_TN_TOASTY) yeetCrumbs(Y.y + sh * 0.5f, 10);   // the hero lands
    Y.landT += dt;
    if (Y.phase == 3) yeetParts(dt);
  }
  if (Y.phase == 4) {   // the result, on a clear screen
    snprintf(b, sizeof b, "%dM", Y.meters);
    m_.textCenter(YOY + 2, b);
    m_.hearts(YOY + 11, Y.hearts);
    if (Y.best) m_.smallCenter(YOY + 21, ((int)(anim_ * 3) & 1) ? "NEW BEST!" : "", SH_INK);
    else { snprintf(b, sizeof b, "BEST %uM", (unsigned)sv.yeetBest); m_.smallCenter(YOY + 21, b, SH_MID); }
    endChoice_ = Y.landT > 0.6f;
    return;
  }
  if (Y.phase == 3 && Y.landT > 1.8f) { Y.phase = 4; Y.landT = 0; sloshQ_ = sloshV_ = 0; sound(Y.hearts >= 3 ? SND_WIN : Y.hearts ? SND_COO : SND_SAD); return; }   // (Slosh's liquid: level again for home)
  // ---- the world ----
  const float cx0 = Y.camX, cy0 = Y.camY;
  auto SXo = [&](float wx) { return (int)lroundf(wx - cx0); };
  auto SYo = [&](float wy) { return (int)lroundf(wy - cy0); };
  // the ground: a dotted line that scrolls by, and a marker every 20 m
  const int gy = SYo(GY);
  if (gy >= 0 && gy < GAME_MH) for (int x = 0; x < MW; x++) if (((int)floorf(x + cx0)) % 4 != 0) m_.set(x, gy, SH_MID);
  for (int mk = 20; mk < 2000; mk += 20) {
    const int x = SXo(seatX(sw) + mk * DOTS_PER_M);
    if (x < -8) continue;
    if (x > MW) break;
    m_.sprite(x, gy - 3, SPR_Y_POST, false, 0, 0, SH_MID);
    snprintf(b, sizeof b, "%d", mk);
    m_.small(x + 2, gy - 8, b, SH_FAINT);
  }
  // the sling
  const int slx = SXo(seatX(sw) - 2), sly = SYo(seatY(sh) + sh * 0.5f - 3);   // (the prongs cup their bottom)
  if (!spk) {   // (SpikyBoi brings his own)
    m_.sprite(slx, sly, SPR_Y_SLING);
    for (int y = sly + spriteH(SPR_Y_SLING); y < gy; y++) m_.set(slx + 2, y, SH_INK);   // (a taller post for a bigger fella)
  }
  // things
  for (int i = 0; i < YEET_OBS; i++) {
    const YeetOb& o = Y.ob[i];
    if (!o.on) continue;
    const int x = SXo(o.x), y = SYo(o.y);
    if (x > MW || x < -16) continue;
    switch (o.kind) {
      case OB_TRAMP: m_.sprite(x, y, SPR_Y_TRAMP); break;
      case OB_ROCK: m_.sprite(x, y, SPR_Y_ROCK); break;
      case OB_BIRD: m_.sprite(x, y, ((int)(o.t * 6) & 1) ? SPR_Y_BIRD1 : SPR_Y_BIRD2); break;
      case OB_CLOUD: m_.sprite(x, y, SPR_Y_CLOUD, false, 0, 0, SH_MID); break;
      case OB_MUD: m_.sprite(x, y, SPR_Y_MUD); break;
      case OB_WALL:   // a tall post: solid sides and cap, grey between
        m_.rect(x, y, 3, 13, SH_MID);
        for (int r = 0; r < 13; r++) { m_.set(x, y + r, SH_INK); m_.set(x + 2, y + r, SH_INK); }
        m_.rect(x, y, 3, 1, SH_INK);
        break;
      case OB_SPRING: m_.sprite(x, y + (o.t > 0 && Y.hitT > 0 ? 1 : 0), SPR_Y_SPRING); break;
      case OB_BUMPER: m_.sprite(x, y, SPR_Y_BUMPER); if (Y.lastHit == i && Y.hitT > 0) { m_.set(x - 1, y + 2, SH_INK); m_.set(x + 5, y + 2, SH_INK); m_.set(x + 2, y - 1, SH_INK); m_.set(x + 2, y + 5, SH_INK); } break;
      case OB_GUST:   // wind: streaks blowing to the right
        for (int r = 0; r < 3; r++) {
          const int off = ((int)(anim_ * 20) + r * 5) % 14;
          for (int k = 0; k < 4; k++) m_.set(x + (off + k) % 14, y + 1 + r * 2, SH_MID);
        }
        break;
      default: break;
    }
  }
  // particles (the trail; feathers)
  for (int k = 0; k < YEET_PARTS; k++) {
    const auto& q = Y.pt[k];
    if (q.life <= 0) continue;
    const int x = SXo(q.x), y = SYo(q.y);
    switch (q.k) {
      case TR_STAR: case TR_SPARK: if (q.life > 0.3f || (q.k == TR_SPARK && ((int)(anim_ * 10) & 1))) m_.sprite(x - 1, y - 1, SPR_SPARK); else m_.set(x, y, SH_MID); break;
      case TR_BUBBLE: m_.set(x, y - 1, SH_MID); m_.set(x - 1, y, SH_MID); m_.set(x + 1, y, SH_MID); m_.set(x, y + 1, SH_MID); break;
      case TR_LINES: for (int j = 0; j < 3; j++) m_.set(x - j, y, SH_MID); break;
      case TR_LEAF: m_.set(x, y, SH_INK); m_.set(x + 1, y - 1, SH_MID); break;
      case TR_HEART: m_.set(x - 1, y, SH_INK); m_.set(x + 1, y, SH_INK); m_.set(x, y + 1, SH_INK); break;
      case TR_PUFF: m_.rect(x, y, 2, 2, SH_MID); break;
      case TR_GOO: m_.set(x, y, SH_MID); break;
      case TR_FEATHER: m_.set(x, y, SH_INK); break;   // (the look the feathers always had)
      case TR_POWDER: m_.set(x, y, SH_MID); break;
      default: m_.set(x, y, SH_INK); break;   // crumbs
    }
  }
  // the fella
  float fx, fy;
  if (Y.phase == 1) { fx = seatX(sw) + Y.pullX; fy = rY + Y.pullY; }
  else { fx = Y.x; fy = Y.y; }
  float sxs = 1, sys = 1;
  int rot = 0, mode = 0;
  bool flip = Y.phase >= 2 && Y.vx < -1.0f;
  if (f == F_AD_LOAF) flip = !flip;   // (his head is at the left of his picture: turned, he faces the way he flies)
  float bob = 0;
  if (Y.phase == 2) {
    const float sp = sqrtf(Y.vx * Y.vx + Y.vy * Y.vy);
    const bool air = !Y.onGround;
    switch (st.fly) {
      case FL_SPIN: rot = (int)floorf(Y.spin) & 3; break;
      case FL_SPINB: rot = (-(int)floorf(Y.spin)) & 3; break;
      case FL_ROLL: rot = (int)floorf(Y.spin) & 3; break;
      case FL_STRETCH: if (air && Y.squash <= 0) { sxs = 1.0f + clampFloat(sp / 110.0f, 0, sw < 10 ? 0.3f : 0.5f); sys = 1.0f / sxs; } break;   // (a tiny one stretches less: it would lose its face)
      case FL_FLAT: if (air && Y.squash > 0) { sxs = 1.1f; sys = 0.9f; } else if (air) {   // (a bounce squashes them enough: on top of this they were a line)
        sxs = 1.3f; sys = 0.65f + 0.1f * sinf(Y.t * 20.0f); } break;
      case FL_FLIP: rot = air ? ((int)(Y.t * 4) & 1) * 2 : Y.rot; break;   // (down, they stay the way up they came down: it used to flip them upright as they touched)
      case FL_WOBBLE: { const float k = 0.2f * sinf(Y.t * 14.0f); sxs = 1 + k; sys = 1 - k; break; }
      case FL_STIFF: mode = 1; break;
      case FL_FLAIL: if (air) { flip = (int)(Y.t * 7) & 1; bob = Y.squash <= 0 && ((int)(Y.t * 10) & 1) ? -1.0f : 0.0f; } break;   // (no kick up off the bounce they're squashed by)
      case FL_TUMBLE: rot = (int)floorf(Y.spin) & 3; if (air) { sxs = sys = 1.2f; } break;
      case FL_PUFF: if (air) { sxs = sys = 1.2f; } break;
      case FL_TOAST: {   // upright off the sling, then the flip: quarter turns backwards till his rear leads
        if (Y.touched) break;   // (down once: the stunt's over, he bounces along upright like anyone)
        const int n = Y.t < TOAST_FLIP_AT ? 0 : (int)((Y.t - TOAST_FLIP_AT) / TOAST_FLIP_STEP) + 1;
        const bool right = fabsf(Y.vx) >= 1.0f ? Y.vx > 0 : Y.rot != 1;   // (all but stopped: whichever way he was)
        if (n < TOAST_FLIP_STEPS) rot = n ? (right ? -n : n) & 3 : 0;
        else { rot = right ? 3 : 1; mode = 2; }   // flat out, rear first, crust trailing, looking back over it
        break;
      }
      default: break;
    }
    // a bounce squashes them wider and flatter on the screen: turned on their side, that's the picture's other way
    // round (squashed the picture's way, a turned fella was pulled up tall and thin, his corners into spikes)
    // (Not Slosh: he is never scaled. His squash is a single row, see drawYeetSlosh.)
    if (Y.squash > 0 && st.fly != FL_SLOSH) { const float q = bounceSquash(f); if (rot & 1) { sxs *= 1 - q; sys *= 1 + q; } else { sxs *= 1 + q; sys *= 1 - q; } }
    // Turned a quarter on the ground (rolling, or touching down), the body's box is the other way round: its bottom
    // stays on what it's on. (Turned about its middle, a box getting shorter left them in the air: Neti, 16 by 13,
    // hopped a dot and a half off the ground and fell back every other quarter turn as he rolled along.)
    if (((rot ^ Y.rot) & 1) && boxTurns(f)) {
      const float was = ((Y.rot & 1) ? sw : sh) * 0.5f, now = ((rot & 1) ? sw : sh) * 0.5f;
      if (Y.onGround || Y.y + was >= GY - 1.0f) { Y.y += was - now; fy = Y.y; }
    }
    Y.rot = rot;
  } else if (Y.phase == 3) {   // landed: their own landing, the way up they stopped (turned upright here, they rolled over in place)
    const float t = Y.landT;
    rot = Y.rot;
    const bool side = rot & 1, box = side && boxTurns(f);
    const float hw = (box ? sh : sw) * 0.5f, hh = (box ? sw : sh) * 0.5f;   // half their size as they lie
    switch (st.land) {
      case LD_SPLAT: { const float k = clampFloat(1 - t / 0.8f, 0, 1); sxs = 1 + 0.5f * k; sys = 1 - 0.5f * k; mode = t < 0.8f; break; }
      case LD_DIZZY: {   // stars round the head
        const float a = t * 7.0f;
        for (int k = 0; k < 2; k++) m_.set(SXo(fx + cosf(a + k * PI_F) * hw * 0.9f), SYo(fy - hh - 2 + sinf(a + k * PI_F) * 1.2f), SH_INK);
        mode = 1; break;
      }
      case LD_FACE: if (t < 1.2f) { mode = 1; fx += ((int)(t * 12) & 1) ? 0.5f : -0.5f; } break;   // the thud: eyes screwed shut, a shudder
      case LD_POSE: bob = -fabsf(sinf(t * 6.0f)) * 2.0f * clampFloat(1 - t / 1.2f, 0, 1); if ((int)(t * 5) & 1) m_.sprite(SXo(fx + hw), SYo(fy - hh - 2), SPR_SPARK); break;
      case LD_SLOSH: break;   // he sits where he stopped, and the liquid in him goes on sloshing till it's level (he used to sway side to side himself)
      case LD_PUDDLE: { const float k = t < 0.6f ? t / 0.6f : t < 1.2f ? 1 : clampFloat(1 - (t - 1.2f) / 0.5f, 0, 1); sxs = 1 + 0.5f * k; sys = 1 - 0.65f * k; break; }
      case LD_HOP: bob = -fabsf(sinf(t * 9.0f)) * 2.5f * clampFloat(1 - t / 1.5f, 0, 1); break;
      case LD_PFFT:   // Cheeks lets the air out (the jet is drawn after him) and it scoots him back; then a happy hop
        fx -= 2.0f * clampFloat((t - 0.1f) / 0.4f, 0, 1);
        if (t >= 0.1f && t - dt < 0.1f) sound(yeetSound(form(), YS_PUFF));
        if (t >= CHEEKS_PFFT) {
          const float u = t - CHEEKS_PFFT;
          if (u - dt < 0) sound(yeetSound(form(), YS_GLINT));
          bob = -fabsf(sinf(u * 8.0f)) * 2.0f * clampFloat(1 - u / 0.8f, 0, 1);
          if ((int)(u * 5) & 1) m_.sprite(SXo(fx + hw), SYo(fy - hh - 2), SPR_SPARK);
        }
        break;
      case LD_HERO: {   // the superhero landing: a big squash, then he springs up straight and holds it, stock still, a glint off his crust
        if (t < 0.3f) { const float k = 1 - t / 0.3f; sxs = 1 + 0.35f * k; sys = 1 - 0.38f * k; }   // (no stretch after: a taller toast doubled his eyes)
        if (t >= 0.3f && t - dt < 0.3f) sound(yeetSound(form(), YS_GLINT));
        if (t > 0.45f && t < 1.15f && ((int)(t * 8) & 1)) m_.sprite(SXo(fx + hw - 1), SYo(fy - hh - 3), SPR_SPARK);
        break;
      }
      default: break;
    }
    if (side) { const float k = sxs; sxs = sys; sys = k; }   // (lying on their side: flattened on the screen, not stood up tall)
  }
  // Ballboi is a ball, but his picture is wider than it is tall: turned on its side it stood taller, and when he
  // stopped and turned upright he seemed to squash down. Turned, he's drawn to his upright size (and the physics
  // keeps his upright box: boxTurns).
  if (f == F_AD_BALLBOI && Y.phase >= 2 && (rot & 1)) { sxs *= (float)sh / sw; sys *= (float)sw / sh; }
  // Cheeks's own pictures (FL_BALLOON, above): crammed in the sling, ballooned in the air, letting it out (PFFT)
  int pic = -1;
  if (st.fly == FL_BALLOON) {
    if (Y.phase == 1) { if (sqrtf(Y.pullX * Y.pullX + Y.pullY * Y.pullY) >= YEET_PULL * CHEEKS_STUFF_AT) pic = SPR_Y_CHEEKS_STUFF; }
    else if (Y.phase == 2) {
      if (Y.t >= CHEEKS_BLOW_AT && Y.t - dt < CHEEKS_BLOW_AT) sound(yeetSound(form(), YS_PUFF));
      pic = Y.t < CHEEKS_BLOW_AT ? SPR_Y_CHEEKS_STUFF : Y.air > 0.5f ? SPR_Y_CHEEKS_BALLOON : Y.air > 0 ? SPR_Y_CHEEKS_STUFF : -1;
    } else if (Y.phase == 3 && Y.landT < CHEEKS_PFFT) pic = SPR_Y_CHEEKS_BLOW;
  }
  // Sprout's bounce is drawn by hand: squashed row by row, his leaves and his head ran together
  if (f == F_TN_SPROUT && Y.phase == 2 && Y.squash > 0 && !(rot & 1)) { pic = SPR_Y_SPROUT_SQUASH; sxs = sys = 1; }
  // a Big Blorbus's own touches (drawing only: the physics is its Lil Fella's). Big Blob jiggles after every bounce
  // and landing; Big Ballboi is drawn as his ball (upright and round: the shell spins, see below)
  static float s_jig = 0;
  if (f == F_BB_BLOBBERT) {
    if (Y.squash > 0 || (Y.phase == 3 && Y.landT < 0.05f)) s_jig = 1;
    if (s_jig > 0) { const float k = 0.22f * s_jig * sinf(Y.t * 24.0f); sxs *= 1 + k; sys *= 1 - k; s_jig -= dt * 1.8f; }
  }
  if (f == F_BB_BALLBOI || f == F_BB_ALIEN) { rot = 0; sxs = sys = 1; }   // (Y.rot, which the physics reads, stays as it was set)
  if (f == F_BB_ALIEN) { flip = false; bob = 0; }   // the saucer: always level, never turned over
  if (spk) { sxs = sys = 1; }   // (only his cactus flies, and it's drawn as it is: see below)
  // Where the picture goes. Squashed, stretched or puffed up, it's drawn about their feet: the bottom of the body the
  // physics knows about. (Drawn about its middle, a bounce's squash left them hanging two dots over the ground the
  // moment they hit it, and dropped them back when it ended; Mochi and Puddles, flattened in flight, never seemed to
  // touch down before they bounced; on a rock's top a splat floated.) Turning, in the air, is about their middle.
  // On the ground they stand on it, and a hop (bob) lifts them off it. Never drawn into the ground: turned on its
  // side, stretched or puffed up, the picture can be taller than the body (that cut their bottom rows off).
  if (st.fly == FL_SLOSH) {   // Slosh's liquid: left behind by however far he has just moved (in the sling too)
    sloshMove(clampFloat((fx - Y.lastFx) * SLOSH_YEET_GAIN, -2.9f, 2.9f));   // (kept under the jump sloshMove takes for his being put somewhere)
    Y.lastFx = fx;
  }
  const bool odd = rot & 1, turns = boxTurns(f);
  const int pw = pic >= 0 ? spriteW(pic) : sw, ph = pic >= 0 ? spriteH(pic) : sh;   // (the picture: Cheeks's own can be bigger than his body)
  int W2, H2;
  if (gameFit() == 1.0f && !spk) yeetSize(SPRITES[pic >= 0 ? pic : id], sxs, sys, W2, H2);   // (as drawYeetFella works it out)
  else { W2 = (int)lroundf(pw * sxs) < 1 ? 1 : (int)lroundf(pw * sxs); H2 = (int)lroundf(ph * sys) < 1 ? 1 : (int)lroundf(ph * sys); }   // (a Big Blorbus; SpikyBoi's head)
  const float RH = (float)(odd ? W2 : H2);   // drawn height, as drawYeetFella works it out
  if (Y.phase >= 2) {
    const float bodyH = (float)((Y.rot & 1) && turns ? sw : sh);   // the physics' body, turned as it last was
    const float RH0 = (float)(odd && turns ? sw : sh);               // the picture's height as turned, before any squash
    if (Y.onGround || Y.phase == 3) fy += (bodyH - RH) * 0.5f;      // down: its bottom on the body's (the ground, a rock)
    else fy += (RH0 - RH) * 0.5f;
  }
  if (fy + bob + RH * 0.5f > GY) fy = GY - RH * 0.5f - bob;
  if (spk) {   // SpikyBoi: his body on the ground, his head on its spring (as when he eats: eatfx.cpp spiky)
    rot = 0; Y.rot = 0;
    const Sprite& sp = SPRITES[id];
    const int bh = fullH - SPIKY_HEAD;
    if (Y.phase == 3) Y.bodyX += (fx - Y.bodyX) * clampFloat(dt * 8.0f, 0, 1);   // landed: his body catches up...
    const int bx = (int)lroundf(Y.bodyX - cx0 - sw * 0.5f), by = gy - bh;
    float hx = fx, hy = fy;
    if (Y.phase == 3) {   // ...and the head twangs back down onto it, with a wobble
      const float k = clampFloat(Y.landT / 0.45f, 0, 1), e = 1 - (1 - k) * (1 - k);
      hx = fx + (Y.bodyX - fx) * e;
      hy = fy + (restY(true, fullH) - fy) * e - (k >= 1 ? 3.0f * expf(-(Y.landT - 0.45f) * 6) * cosf((Y.landT - 0.45f) * 18) : 0.0f);
    }
    const int hxs = (int)lroundf(hx - cx0 - sw * 0.5f), hys = (int)lroundf(hy - cy0 - SPIKY_HEAD * 0.5f + bob);
    const int byS = by;
    // the body (the bottom rows of his sprite): squashes a dot while the spring is pulled hard
    const bool squat = Y.phase == 1 && sqrtf(Y.pullX * Y.pullX + Y.pullY * Y.pullY) > YEET_PULL * 0.6f;
    static uint8_t* const part = bigNew<uint8_t>(SOLID_MAX * SOLID_MAX);   // (each half put down solid: putSolid)
    if (sw <= SOLID_MAX && bh <= SOLID_MAX) {
      for (int r = 0; r < bh; r++) for (int c = 0; c < sw; c++) {
        const uint8_t p = sp.px[(SPIKY_HEAD + r) * sw + c];
        part[r * sw + c] = !p || (squat && r == 0) ? 0 : p == 4 ? SH_MID : SH_INK;
      }
      putSolid(m_, bx, byS, sw, bh, part, 0);
    }
    // the spring: a zig-zag from the top of his body to the bottom of his head, however far apart they are
    const float ax = bx + sw * 0.5f, ay = byS + (squat ? 1 : 0), ex = hxs + sw * 0.5f, ey = hys + SPIKY_HEAD - 1;
    const float n = roundf(sqrtf((ex - ax) * (ex - ax) + (ey - ay) * (ey - ay)));
    if (n > 1) for (int i = 0; i <= (int)n && i < 2000; i++) {   // (long: the pot can be far off the screen)
      const float k = i / n, px = ax + (ex - ax) * k, py = ay + (ey - ay) * k, nx = -(ey - ay) / n, ny = (ex - ax) / n;
      const float z = i % 3 == 1 ? 1.0f : i % 3 == 2 ? -1.0f : 0.0f;
      m_.set((int)lroundf(px + nx * z), (int)lroundf(py + ny * z), SH_MID);
    }
    // the cactus (it has no face: it never changes)
    if (sw <= SOLID_MAX) {
      for (int r = 0; r < SPIKY_HEAD; r++) for (int c = 0; c < sw; c++) {
        const uint8_t p = sp.px[r * sw + (flip ? sw - 1 - c : c)];
        part[r * sw + c] = !p ? 0 : p == 4 ? SH_MID : SH_INK;
      }
      putSolid(m_, hxs, hys, sw, SPIKY_HEAD, part, 0);
    }
    Y.drawBot = byS + bh - 1; Y.gyScr = gy;
  } else if (f == F_BB_BALLBOI) {   // the ball: turning as it's pulled back in the sling, spinning in flight, rolling along the ground
    // (Kept as it goes, a turn at a time. It was worked out afresh every frame, with the flight's spin added only in
    // the air: every touch of the ground snapped it back, every bounce forward again. And it rolled on after it stopped.)
    const int d = sw < sh ? sw : sh;
    const float R = d * 0.5f > 1 ? d * 0.5f : 1;
    static float s_roll = 0;
    if (Y.phase <= 1) s_roll = fx / R;
    else if (Y.phase == 2) s_roll += Y.vx * dt / R + (Y.onGround ? 0.0f : dt * 9.0f);
    const float bcx = fx - cx0, bcy = fy - cy0 + bob + (sh - d) * 0.5f;
    {   // solid: the inside of the shell blanked first (drawRollBall draws only the shell, its seams and him)
      const int dd = d < 5 ? 5 : d;
      const float Rb = dd * 0.5f;
      const int bx0 = (int)lroundf(bcx - Rb), by0 = (int)lroundf(bcy - Rb);
      for (int yy = 0; yy < dd; yy++) for (int xx = 0; xx < dd; xx++) {
        const float px = xx + 0.5f - Rb, py = yy + 0.5f - Rb;
        if (px * px + py * py < Rb * Rb) m_.set(bx0 + xx, by0 + yy, 0);
      }
    }
    drawRollBall(bcx, bcy, d, s_roll, 0);   // (the hamster sits still: no bobbing into the bottom of the shell as it stops)
  } else if (f == F_BB_ALIEN) {
    // The Alien Cat: his flying saucer, thrown like a frisbee. It stays level the whole way (no tumbling, no turning
    // over) and spins flat: the lights run round the rim, faster the faster it goes. The cat looks out of the dome.
    const int cxs = (int)lroundf(fx - cx0), yb = (int)lroundf(fy - cy0 + RH * 0.5f) - 1;   // yb: the lowest row
    const int hw = sw / 2 + 1;                                  // half the disc
    const int dw = hw * 2 / 3 < 2 ? 2 : hw * 2 / 3;             // half the dome
    const int dh = sh - 4 < 3 ? 3 : sh - 4 > dw + 3 ? dw + 3 : sh - 4;   // the dome's height
    const int top = yb - 2 - dh;
    for (int y = 0; y < dh; y++) {                               // the dome: a half oval of glass
      const float k = 1.0f - (y + 0.5f) / dh;
      const int half = (int)lroundf(dw * sqrtf(1.0f - k * k));
      for (int x = -half; x <= half; x++) m_.set(cxs + x, top + y, abs(x) == half || y == 0 ? SH_MID : 0);
    }
    const int ey = top + dh - (dh >= 5 ? 3 : 2), eg = dw >= 4 ? 2 : 1;
    m_.set(cxs - eg, ey, SH_INK); m_.set(cxs + eg, ey, SH_INK);                      // the cat's eyes
    if (dh >= 5) { m_.set(cxs - eg - 1, ey - 2, SH_INK); m_.set(cxs + eg + 1, ey - 2, SH_INK); }   // and ears
    if (mode == 1) { m_.set(cxs - eg, ey, SH_MID); m_.set(cxs + eg, ey, SH_MID); }   // (eyes shut)
    for (int x = -hw + 1; x <= hw - 1; x++) m_.set(cxs + x, yb - 2, SH_INK);          // the disc: three rows
    for (int x = -hw; x <= hw; x++) m_.set(cxs + x, yb - 1, SH_INK);
    for (int x = -hw + 2; x <= hw - 2; x++) m_.set(cxs + x, yb, SH_MID);
    const float sp2 = Y.phase == 2 ? sqrtf(Y.vx * Y.vx + Y.vy * Y.vy) : 0;
    static float s_lights = 0;
    s_lights += dt * (Y.phase == 1 ? 3.0f : 2.0f + sp2 * 0.35f);                      // the spin (a slow turn while it waits)
    const int ph = (int)s_lights % 3;
    for (int x = -hw + ph; x <= hw; x += 3) m_.set(cxs + x, yb - 1, 0);               // the lights, running round the rim
  } else if (st.fly == FL_SLOSH && id == SPR_TN_SLOSH && drawYeetSlosh(fx - cx0, fy - cy0 + bob, Y.phase == 2 && Y.squash > 0)) {
    // (drawn: Slosh, his own way)
  } else drawYeetFella(fx - cx0, fy - cy0 + bob, rot, sxs, sys, flip, mode, pic);
  if (st.land == LD_PFFT && Y.phase == 3 && Y.landT >= 0.1f && Y.landT < CHEEKS_PFFT) {   // Cheeks's PFFT: air streaming out ahead of his mouth
    const float t = Y.landT - 0.1f;
    const int yb = (int)lroundf(fy - cy0 + bob - RH * 0.5f) + (int)RH - 1;   // his bottom row: his mouth is the row above
    const int mx0 = SXo(fx) + 4;
    for (int s = -1; s <= 1; s++) for (int k = 0; k < 3; k++) {   // three streams fanning out, three dashes each, the far end puffs
      const float d = fmodf(t * 40.0f + k * 7.0f, 21.0f);
      const int x = mx0 + (int)d, y = yb - 1 + (int)lroundf(d * (s < 0 ? -0.3f : s == 0 ? -0.08f : 0.1f));
      if (y >= gy) continue;
      if (d < 15.0f) for (int j = 0; j < 3; j++) m_.set(x + j, y, SH_MID);
      else m_.rect(x, y - 1, 2, 2, SH_MID);
    }
    m_.rect(0, 0, Matrix::smallWidth("PFFT!") + 2, 7, 0); m_.small(1, 1, "PFFT!");
  }
  if (!spk) { Y.drawBot = (int)lroundf(fy - cy0 + bob - RH * 0.5f) + (int)RH - 1; Y.gyScr = gy; }   // (tests: the lowest row drawn, the ground's row)
  // the band, from the prongs to their back, while aiming (and the dotted line where they'll go)
  if (Y.phase == 1) {
    if (!spk) {   // (SpikyBoi's spring is drawn with him)
      const int bx = SXo(fx - sw * 0.35f), by = SYo(fy);
      line(m_, slx, sly, bx, by, SH_MID);
      line(m_, slx + 4, sly, bx, by, SH_MID);
    }
    if (Y.aiming && sqrtf(Y.pullX * Y.pullX + Y.pullY * Y.pullY) >= 2.0f) {
      const YeetPhys& P = PHYS[stageOfForm(f)];
      const float vx = -Y.pullX * P.k, vy = -Y.pullY * P.k;
      for (int k = 1; k <= 9; k++) {   // (the tall screen shows more of the arc; the far end fainter)
        const float t = k * 0.08f, ay = fy + vy * t + 0.5f * P.g * t * t;
        if (ay > GY - 1) break;
        m_.set(SXo(fx + vx * t), SYo(ay), k > 6 ? SH_MID : SH_INK);
      }
    }
    if (!Y.aiming && ((int)(anim_ * 2) & 1) && Y.t < 6.0f) { m_.rect(MW - 21, 0, 21, 7, 0); m_.small(MW - 19, 1, "PULL!", SH_MID); }
  }
  // the shout as they go, then how far so far
  // (the words get a clear patch behind them so they read over whatever's flying past)
  if (Y.phase == 2 && Y.t < 0.9f) { m_.rect(0, 0, Matrix::smallWidth(st.cry) + 2, 7, 0); m_.small(1, 1, st.cry); }
  if (Y.phase >= 2) { snprintf(b, sizeof b, "%dM", Y.meters); const int w = Matrix::smallWidth(b); m_.rect(MW - w - 1, 0, w + 1, 7, 0); m_.small(MW - w, 1, b); }
}

}  // namespace lf
