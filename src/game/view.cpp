// The dot-matrix LCD: the fella, their mess, icons, animations, meters and the two mini-games.
#include "game.h"
#include "eatfx.h"
#include "pottyfx.h"
static_assert((int)lf::pottyfx::P_BLOB == (int)lf::F_BABY && (int)lf::pottyfx::P_ALIEN == (int)lf::F_BB_ALIEN, "one potty routine per look, in Form order");
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

namespace lf {

static constexpr int FLOOR = MH - 1;    // bottom dot row things stand on
static constexpr float SLOSH_JIGGLE = 0.7f;   // Slosh's way of hopping: his liquid thrown this far to one side (dots; he never leaves the floor)
static constexpr float ROLL_TURN = 0.11f;     // Slosh: how far his face turns for each dot he rolls (radians): 0.55 at the end of a full roll
static constexpr int FLOOR_MESS_SHOWN = 4;   // floor mess drawn (and tappable) at most this many
static constexpr int FLOOR_MESS_STEP = 4;    // dots between one floor mess and the next

// which of the four icon columns an x (in logical px) is over
static int iconColumn(int ax) { return ax < 54 ? 0 : ax < 92 ? 1 : ax < 130 ? 2 : 3; }

// ---------------------------------------------------------------------------------------------
// sprites for each form
// ---------------------------------------------------------------------------------------------
void Game::blobSprite(Form f, int& idle, int& alt, int& sleep) const {
  alt = -1;
  switch (f) {
    case F_DROPPER: idle = sleep = SPR_DROPPER; break;
    case F_BABY: idle = SPR_BABY_IDLE; alt = SPR_BABY_HOP; sleep = SPR_BABY_SLEEP1; break;
    case F_S0: idle = SPR_S0_IDLE; sleep = SPR_S0_SLEEP; break;
    case F_S0B: idle = sleep = SPR_S0B_IDLE; break;
    case F_S0C: idle = sleep = SPR_S0C_IDLE; break;
    case F_TN_BEAN: idle = sleep = SPR_TN_BEAN; break;
    case F_TN_BUN: idle = sleep = SPR_TN_BUN; break;
    case F_TN_CURL: idle = sleep = SPR_TN_CURL; break;
    case F_S1C: idle = sleep = SPR_S1C_IDLE; break;
    case F_AD_LOAF: idle = sleep = SPR_AD_LOAF; break;
    case F_AD_PUDDLE: idle = sleep = SPR_AD_PUDDLE; break;
    case F_AD_JELLY: idle = sleep = SPR_AD_JELLY; break;
    case F_TN_SPROUT: idle = sleep = SPR_TN_SPROUT; break;
    case F_AD_DANGO: idle = sleep = SPR_AD_DANGO; break;
    case F_AD_PUFF: idle = sleep = SPR_AD_PUFF; break;
    case F_TN_SLOSH: idle = sleep = SPR_TN_SLOSH; break;
    case F_TN_WOBBLES: idle = sleep = SPR_TN_WOBBLES; break;
    case F_TN_MALLOW: idle = sleep = SPR_TN_MALLOW; break;
    case F_TN_TOASTY: idle = sleep = SPR_TN_TOASTY; break;
    case F_AD_MARSHY: idle = sleep = SPR_AD_MARSHY; break;
    case F_AD_BOOP: idle = sleep = SPR_AD_BOOP; break;
    case F_AD_FUBZ: idle = sleep = SPR_AD_FUBZ; break;
    case F_AD_NIMBUS: idle = sleep = SPR_AD_NIMBUS; break;
    case F_AD_BALLBOI: idle = sleep = SPR_AD_BALLBOI; break;
    case F_BB_BLOBBERT: idle = sleep = SPR_BB_BLOBBERT; break;
    case F_BB_BALLBOI: idle = sleep = SPR_BB_BALLBOI; break;
    case F_BB_ALIEN: idle = sleep = SPR_BB_ALIEN; break;
    default: idle = sleep = SPR_TN_BEAN; break;
  }
}

// each look's own eating routine (eatfx.cpp, ported from the Eating Lab previews)
int Game::eatRoutine() const {
  using namespace eatfx;
  switch (form()) {
    case F_S0: return R_BLOBBERT;
    case F_S0B: return R_MOCHI;
    case F_S0C: return R_CHEEKS;
    case F_TN_BEAN: return R_BEAN;
    case F_TN_BUN: return R_BUN;
    case F_TN_CURL: return R_CURLY;
    case F_TN_SLOSH: return R_SLOSH;
    case F_TN_WOBBLES: return R_WOBBLES;
    case F_TN_MALLOW: return R_MALLOW;
    case F_TN_TOASTY: return R_TOASTY;
    case F_TN_SPROUT: return R_SPROUT;
    case F_S1C: return R_DAPPER;
    case F_AD_LOAF: return R_LOAF;
    case F_AD_PUDDLE: return R_PUDDLE;
    case F_AD_JELLY: return R_JELLY;
    case F_AD_DANGO: return R_SPIKY;
    case F_AD_PUFF: return R_PUFF;
    case F_AD_MARSHY: return R_MARSHY;
    case F_AD_BOOP: return R_BOOP;
    case F_AD_FUBZ: return R_FUBZ;
    case F_AD_NIMBUS: return R_NIMBUS;
    case F_AD_BALLBOI: return R_BALLBOI;
    case F_BB_BLOBBERT: return R_BIG_BLOBBERT;
    case F_BB_BALLBOI: return R_BIG_BALLBOI;
    case F_BB_ALIEN: return R_ALIEN;
    default: return R_NONE;
  }
}
float Game::eatSecs() const {
  if (absorbsFood()) return ABSORB_SECS;
  const int r = eatRoutine();
  return r ? eatfx::duration(r) + 0.6f : EAT_SECS;   // a moment's hold on the last frame (EAT_SECS: safety fallback, e.g. the dropper fed from the debug page)
}

// the open-mouth eating frame drawn for each look (only the safety-fallback bites below use it)
int Game::eatSprite(int idle) const {
  switch (idle) {
    case SPR_TN_BEAN: return SPR_TN_BEAN_EAT;
    case SPR_TN_BUN: return SPR_TN_BUN_EAT;
    case SPR_TN_CURL: return SPR_TN_CURL_EAT;
    case SPR_S1C_IDLE: return SPR_S1C_EAT;
    case SPR_AD_PUDDLE: return SPR_AD_PUDDLE_EAT;
    case SPR_AD_JELLY: return SPR_AD_JELLY_EAT;
    case SPR_TN_SPROUT: return SPR_TN_SPROUT_EAT;
    case SPR_AD_DANGO: return SPR_AD_DANGO_EAT;
    case SPR_AD_PUFF: return SPR_AD_PUFF_EAT;
    case SPR_AD_LOAF: return SPR_AD_LOAF_EAT;
    case SPR_TN_SLOSH: return SPR_TN_SLOSH_EAT;
    case SPR_TN_WOBBLES: return SPR_TN_WOBBLES_EAT;
    case SPR_TN_MALLOW: return SPR_TN_MALLOW_EAT;
    case SPR_TN_TOASTY: return SPR_TN_TOASTY_EAT;
    case SPR_AD_MARSHY: return SPR_AD_MARSHY_EAT;
    case SPR_AD_BOOP: return SPR_AD_BOOP_EAT;
    case SPR_AD_FUBZ: return SPR_AD_FUBZ_EAT;
    case SPR_AD_NIMBUS: return SPR_AD_NIMBUS_EAT;
    case SPR_AD_BALLBOI: return SPR_AD_BALLBOI_EAT;
    default: return idle;
  }
}

// The life stage names: Lil Blob, Lil Blub, Lil Blunkus, Lil Fella, Big Blorbus (or the dropper).
// Named from the look they actually have, so a new stage shows only once they've grown into it (awake, picked).
const char* Game::lifeStageName() const {
  const Form f = form();
  if (f == F_DROPPER) return "DROPPER";
  if (f == F_BABY) return "LIL BLOB";
  const int st = stageOfForm(f);
  if (st == 1) return "LIL BLUB";
  if (st == 2) return "LIL BLUNKUS";
  if (st == 4) return "BIG BLORBUS";
  return "LIL FELLA";
}

// The same, as the line announced when they reach it ("LIL BLOB STAGE"): too long to sit still, it scrolls (sayLong)
const char* Game::lifeStageTitle() const {
  const Form f = form();
  if (f == F_DROPPER) return "DROPPER";
  if (f == F_BABY) return "LIL BLOB STAGE";
  const int st = stageOfForm(f);
  if (st == 1) return "LIL BLUB STAGE";
  if (st == 2) return "LIL BLUNKUS STAGE";
  if (st == 4) return "BIG BLORBUS STAGE";
  return "LIL FELLA STAGE";
}

// a look's name for the friends log: the life stage, then the look picked
const char* Game::lookName(int f) {
  switch (f) {
    case F_BABY: return "Lil Blob";
    case F_S0: return "Lil Blub Blobbert";
    case F_S0B: return "Lil Blub Mochi";
    case F_S0C: return "Lil Blub Cheeks";
    case F_TN_BEAN: return "Lil Blunkus Bean";
    case F_TN_BUN: return "Lil Blunkus Bun";
    case F_TN_CURL: return "Lil Blunkus Curly";
    case F_S1C: return "Lil Fella Dapper";
    case F_AD_LOAF: return "Lil Fella Loaf";
    case F_AD_PUDDLE: return "Lil Fella Puddle";
    case F_AD_JELLY: return "Lil Fella Jelly";
    case F_TN_SPROUT: return "Lil Blunkus Sprout";
    case F_AD_DANGO: return "Lil Fella SpikyBoi";
    case F_AD_PUFF: return "Lil Fella Puff";
    case F_TN_SLOSH: return "Lil Blunkus Slosh";
    case F_TN_WOBBLES: return "Lil Blunkus Wobbles";
    case F_TN_MALLOW: return "Lil Blunkus Mallow";
    case F_TN_TOASTY: return "Lil Blunkus Toasty";
    case F_AD_MARSHY: return "Lil Fella Marshy";
    case F_AD_BOOP: return "Lil Fella Boop";
    case F_AD_FUBZ: return "Lil Fella Fubz";
    case F_AD_NIMBUS: return "Lil Fella Nimbus";
    case F_AD_BALLBOI: return "Lil Fella Ballboi";
    case F_BB_BLOBBERT: return "Big Blorbus Blobbert";
    case F_BB_BALLBOI: return "Big Blorbus Ballboi";
    case F_BB_ALIEN: return "Big Blorbus Alien Cat";
    default: return "";
  }
}
// each look's own noise when you pet it (synth.cpp: what each sounds like); Lil Blob has the first one, the purr-squish
Sound Game::petSound(int f) {
  switch (f) {
    case F_S0: return SND_PET_BLOBBERT;
    case F_S0B: return SND_PET_MOCHI;
    case F_S0C: return SND_PET_CHEEKS;
    case F_TN_BEAN: return SND_PET_BEAN;
    case F_TN_BUN: return SND_PET_BUN;
    case F_TN_CURL: return SND_PET_CURLY;
    case F_S1C: return SND_PET_DAPPER;
    case F_AD_LOAF: return SND_PET_LOAF;
    case F_AD_PUDDLE: return SND_PET_PUDDLE;
    case F_AD_JELLY: return SND_PET_JELLY;
    case F_TN_SPROUT: return SND_PET_SPROUT;
    case F_AD_DANGO: return SND_PET_SPIKY;
    case F_AD_PUFF: return SND_PET_PUFF;
    case F_TN_SLOSH: return SND_PET_SLOSH;
    case F_TN_WOBBLES: return SND_PET_WOBBLES;
    case F_TN_MALLOW: return SND_PET_MALLOW;
    case F_TN_TOASTY: return SND_PET_TOASTY;
    case F_AD_MARSHY: return SND_PET_MARSHY;
    case F_AD_BOOP: return SND_PET_BOOP;
    case F_AD_FUBZ: return SND_PET_FUBZ;
    case F_AD_NIMBUS: return SND_PET_NIMBUS;
    case F_AD_BALLBOI: return SND_PET_BALLBOI;
    case F_BB_BLOBBERT: return SND_PET_BIG_BLOBBERT;
    case F_BB_BALLBOI: return SND_PET_BIG_BALLBOI;
    case F_BB_ALIEN: return SND_PET_ALIEN_CAT;
    default: return SND_PET;
  }
}
int Game::lookSprite(int f) const { int idle, alt, sl; blobSprite((Form)f, idle, alt, sl); return idle; }   // a look's standing sprite

// Big Ballboi: the ball and, inside it, a hamster that slides around with the ball's motion
void Game::drawBallboi(int x, int y, bool still) {
  m_.sprite(x, y, SPR_BB_BALL_SHELL);
  const int hw = spriteW(SPR_BB_BALL_HAM), hh = spriteH(SPR_BB_BALL_HAM);
  const float hx = still ? 0 : ballHx_, hy = still ? 0 : ballHy_;
  const int px = x + 5 + (int)lroundf(hx), py = y + 6 + (int)lroundf(hy);
  if (!still && ballSq_ > 0) {   // pressed flat against the ball's wall: narrower and taller
    const int sw = hw - 2, sh = hh + 1;
    drawSquish(hx > 0 ? px + 2 : px, py - 1, SPR_BB_BALL_HAM, sw, sh, false, sickShade());
    return;
  }
  m_.sprite(px, py, SPR_BB_BALL_HAM, false, sickShade() && !still ? 1 : 0, 0, SH_INK, sickShade());
}

void Game::updateBall() {
  const bool moving = fabsf(blobX_ - blobTx_) >= 1 && !pet.sleeping;
  const float step = blobX_ - ballPrevX_;
  ballPrevX_ = blobX_;
  if (step > 0.01f) ballRun_ = 1; else if (step < -0.01f) ballRun_ = -1;
  if (moving && !ballWasMoving_) ballHv_ -= ballRun_ * 7;                  // starting to roll: the hamster lags behind
  if (!moving && ballWasMoving_) { ballHv_ += ballRun_ * 22; }  // stopping: the hamster carries on into the wall
  if (moving && step != 0) ballHv_ -= (step > 0 ? 1 : -1) * 1.5f;        // each roll step shakes it a little
  ballWasMoving_ = moving;
  ballHv_ += (-26.0f * ballHx_ - 3.0f * ballHv_) * dt;                      // a spring pulls it back to the middle
  ballHx_ += ballHv_ * dt;
  if (ballHx_ > 4) { ballHx_ = 4; if (ballHv_ > 3) ballSq_ = 0.35f; if (ballHv_ > 0) ballHv_ = -ballHv_ * 0.45f; }
  if (ballHx_ < -4) { ballHx_ = -4; if (ballHv_ < -3) ballSq_ = 0.35f; if (ballHv_ < 0) ballHv_ = -ballHv_ * 0.45f; }
  ballHy_ = -fabsf(ballHx_) * 0.5f;                                          // up the curve of the wall
  if (ballSq_ > 0) ballSq_ -= dt;
}

// Sick: a speckled body, droopy half-shut eyes and a shiver now and then (every look, the same way)
// How sick they look, 1 (sick) to 0 (well). It is what they are, except while the medicine that cures them plays:
// the dose works the moment it's given (doIcon), but they go on looking every bit as sick until the needle is in
// (MEDS_JAB), and then get better over MEDS_HEAL seconds: the speckle goes dot by dot, the shivering stops, and
// last of all the eyes open. (A dose that leaves them with another sickness changes nothing: they still are sick.)
// Toasty's medicine has no needle: a knife comes down from the top and slices the sickness off him (drawToastyMeds).
// It drops in over his head and glints; strikes, and knocks against him (a recoil); then saws its way down through
// him, stroke by stroke (behind his face: only its point and its handle show), breaks through to the floor and goes
// back up. The sick face it cut off the front of him teeters, falls forward, lands flat with a thud and a puff of
// dust, and slowly dissolves away: grey, then motes drifting up. His own face is behind it.
static constexpr float KNIFE_IN = 0.7f, KNIFE_STRIKE = 1.15f, KNIFE_HIT = 1.25f, KNIFE_SAW = 1.4f;   // drop, glint, strike, knock
static constexpr int KNIFE_STROKES = 6;
static constexpr float KNIFE_STROKE = 0.22f, KNIFE_THROUGH = KNIFE_SAW + KNIFE_STROKES * KNIFE_STROKE;   // sawing (to 2.72)
static constexpr float KNIFE_FLOOR = KNIFE_THROUGH + 0.1f, KNIFE_UP = 3.05f, KNIFE_GONE = 3.4f;         // through, a beat, up and away
static constexpr float KNIFE_TIP0 = 3.4f, KNIFE_FALL = 3.8f, KNIFE_LAND = 4.35f;                        // the face: teeters, falls, lands
static constexpr float KNIFE_D0 = 4.65f, KNIFE_D1 = 6.65f;                                              // ...and dissolves
static_assert(KNIFE_FLOOR < KNIFE_UP && KNIFE_GONE <= KNIFE_TIP0 && KNIFE_D1 + 0.3f < TOASTY_MEDS_MORE_SECS && TOASTY_MEDS_MORE_SECS < TOASTY_MEDS_SECS, "the knife's times fit Toasty's medicine");
float Game::medsSecs(bool more) const {
  if (form() == F_TN_TOASTY) return more ? TOASTY_MEDS_MORE_SECS : TOASTY_MEDS_SECS;
  return more ? MEDS_MORE_SECS : MEDS_SECS;
}
float Game::sickLook() const {
  if (scr == S_ANIM && an_ == AN_MEDS && anArg_ == 0 && form() == F_TN_TOASTY) return anT_ < KNIFE_TIP0 ? 1.0f : 0.0f;   // (the sick slice comes off him in one go)
  if (scr == S_ANIM && an_ == AN_MEDS && anArg_ == 0) return anT_ < MEDS_JAB ? 1.0f : anT_ >= MEDS_JAB + MEDS_HEAL ? 0.0f : 1.0f - (anT_ - MEDS_JAB) / MEDS_HEAL;
  return pet.sick() ? 1.0f : 0.0f;
}
uint8_t Game::sickShade() const { return sickLook() > 0 ? SH_MID : 0; }

// mode: 0 awake, 1 eyes closed, 2 mouth open, 3 asleep. alt: second frame (walk / hop)
// flip: facing left. The looks are drawn facing right (or straight on), except Loaf: his head is at the left of his
// picture, so he's mirrored the other way (he used to walk, run and fly tail first).
void Game::drawBlob(int x, int y, bool flip, int mode, bool alt) {
  const Form f = form();
  // Slosh is drawn as he is right now (how far he's rolled, where his liquid is, the lump in him), so a scene that
  // draws him where he stands carries straight on from home. He has no sides to turn to (flip does nothing), and he
  // never hops: his second frame is his liquid thrown to one side.
  if (f == F_TN_SLOSH) { drawSlosh(x, y, mode, alt ? (((int)(anim_ * 3) & 1) ? SLOSH_JIGGLE : -SLOSH_JIGGLE) : 0.0f); return; }
  if (f == F_AD_LOAF) flip = !flip;
  int idle, a2, sl;
  blobSprite(f, idle, a2, sl);
  const uint8_t sk = sickShade();
  // Dapper puts his monocle in now and then, on the home screen while he's up and well: every 40 s a roll of the
  // dice, and one time in three he wears it for 12 s (never asleep, sick, or in a game, a meal or a trip)
  if (f == F_S1C && scr == S_MAIN && !pet.d.exploring && mode != 3 && !sk) {   // (out exploring the screen is S_MAIN too: the walk)
    uint32_t n = ((uint32_t)(anim_ / 40.0f) + 1) * 2654435761u;
    n ^= n >> 15;
    if (n % 3 == 0 && fmodf(anim_, 40.0f) < 12.0f) idle = SPR_S1C_MONO;
  }
  if (sk) {
    if (mode == 0) mode = 1;                                         // too poorly to open their eyes properly
    if (mode != 3 && sickLook() > 0.5f && ((int)(anim_ * 9) % 7) == 0) x += ((int)(anim_ * 18) & 1) ? 1 : -1;   // a shiver (it stops halfway through getting better)
  }
  if (f == F_BB_BALLBOI) { drawBallboi(x, y - (alt && mode != 3 ? 1 : 0), mode == 3); return; }
  if (f == F_BB_BLOBBERT) {   // pushed against a side of the screen it squashes: narrower and taller
    const int w = spriteW(idle), h = spriteH(idle);
    const int ov = (x < 0 ? -x : 0) + (x + w > MW ? x + w - MW : 0);
    if (ov) {
      const int nx = x < 0 ? 0 : x, nw = w - ov, nh = h + (ov > 2 ? 2 : (ov + 1) / 2);
      drawSquish(nx, y + h - nh, idle, nw, nh, flip, sk);
      return;
    }
  }
  if (mode == 3) {
    if (f == F_BABY) { m_.sprite(x, y, alt ? SPR_BABY_SLEEP2 : SPR_BABY_SLEEP1, flip, 0, 0, SH_INK, sk); return; }
    if (sl != idle) { m_.sprite(x, y + spriteH(idle) - spriteH(sl), sl, flip, 0, 0, SH_INK, sk); return; }
    m_.sprite(x, y, idle, flip, 1, 0, SH_INK, sk);
    return;
  }
  if (f == F_BABY && mode == 1) { m_.sprite(x, y, SPR_BABY_BLINK, flip, 0, 0, SH_INK, sk); return; }
  if (alt && a2 >= 0) { m_.sprite(x + (spriteW(idle) - spriteW(a2)) / 2, y + spriteH(idle) - spriteH(a2), a2, flip, mode, 0, SH_INK, sk); return; }
  m_.sprite(x, y - (alt ? 1 : 0), idle, flip, mode, 0, SH_INK, sk);
}

// The games draw the young smaller, so they fit between falling things; older looks play full size.
int Game::gameSprite() const {
  switch (form()) {
    case F_BABY: return SPR_MINI_BLOB;
    case F_S0: return SPR_MINI_ROUND;
    case F_S0B: return SPR_MINI_MOCHI;
    case F_S0C: return SPR_MINI_CHEEKS;
    case F_BB_BLOBBERT: case F_BB_BALLBOI: case F_BB_ALIEN: return lookSprite(lilFellaForm());   // the games use the Lil Fella they grew from
    default: return lookSprite(form());
  }
}
// A Big Blorbus is too big to play (Big Blob is 36 dots across a 40-dot screen), so the games keep the size of the Lil
// Fella it grew from (gameSprite: the hit box, the jumps, everything) and draw its own look shrunk into that box.
int Game::jumpSprite() const {
  const int sp = gameSprite();
  return sp == lookSprite(F_AD_PUFF) ? SPR_MINI_PUFF : sp == lookSprite(F_AD_LOAF) ? SPR_MINI_LOAF : sp == lookSprite(F_AD_PUDDLE) ? SPR_MINI_PUDDLE : sp;
}
int Game::gameArtSprite() const { return stageOfForm(form()) == 4 ? lookSprite(form()) : gameSprite(); }
float Game::gameFit() const {
  const int art = gameArtSprite(), box = gameSprite();
  if (art == box) return 1.0f;
  const float fx = (float)spriteW(box) / spriteW(art), fy = (float)spriteH(box) / spriteH(art);
  return fx < fy ? fx : fy;
}
void Game::drawGameBlob(int x, int y, bool flip, int mode, bool alt) {
  if (form() == F_TN_SLOSH) {   // upright (whatever he was doing at home), his lump in him; a step is his liquid thrown to one side
    slosh::Look L; L.lump = sloshLump(); L.open = mode == 2;
    if (alt) L.q = ((int)(anim_ * 3) & 1) ? SLOSH_JIGGLE : -SLOSH_JIGGLE;
    drawSloshLook(x, y, mode, L);
    return;
  }
  const int sp = gameSprite();
  if (sp == lookSprite(form())) { drawBlob(x, y, flip, mode, alt); return; }
  const int art = gameArtSprite();
  if (art != sp) {   // a Big Blorbus: its own look, shrunk into the Lil Fella's box (standing on its floor, in the middle)
    const float k = gameFit();
    int w = (int)lroundf(spriteW(art) * k), h = (int)lroundf(spriteH(art) * k);
    if (w < 3) w = 3;
    if (h < 3) h = 3;
    drawSquish(x + (spriteW(sp) - w) / 2, y + spriteH(sp) - h - (alt ? 1 : 0), art, w, h, flip, sickShade());
    return;
  }
  m_.sprite(x, y - (alt ? 1 : 0), sp, flip, mode);
}

// Big Ballboi in the games: a round shell (d dots across) with a cross of seams that turns with roll, so the ball
// reads as rolling, and the hamster inside, upright, bobbing by hamDy
void Game::drawRollBall(float cx, float cy, int d, float roll, int hamDy) {
  if (d < 5) d = 5;
  const float R = d * 0.5f, cs = cosf(roll), sn = sinf(roll);
  int hs = (int)lroundf(d * 17.0f / 27.0f);
  if (hs < 3) hs = 3;
  const float hr = hs * 0.5f;
  const int x0 = (int)lroundf(cx - R), y0 = (int)lroundf(cy - R);
  for (int yy = 0; yy < d; yy++) for (int xx = 0; xx < d; xx++) {
    const float px = xx + 0.5f - R, py = yy + 0.5f - R, d2 = px * px + py * py;
    if (d2 >= R * R) continue;
    if (d2 >= (R - 1) * (R - 1)) { m_.set(x0 + xx, y0 + yy, SH_INK); continue; }   // the shell
    if (d2 > hr * hr && (fabsf(-sn * px + cs * py) < 0.55f || fabsf(cs * px + sn * py) < 0.55f)) m_.set(x0 + xx, y0 + yy, SH_MID);   // its seams, turning
  }
  // The hamster: drawn by hand for this size. (His big picture shrunk to a few dots lost its eyes and half its outline.)
  const int hx = x0 + (d - hs) / 2, hy = y0 + d - hs - 1 + hamDy;
  auto dot = [&](int x, int y, uint8_t s) { m_.set(hx + x, hy + y, s); };
  for (int y = 0; y < hs; y++) for (int x = 0; x < hs; x++) dot(x, y, 0);   // (clear of the seams)
  if (hs < 5) {   // a tiny one: two eyes over a chin
    dot(0, hs - 2, SH_INK); dot(hs - 1, hs - 2, SH_INK);
    for (int x = 0; x < hs; x++) dot(x, hs - 1, SH_INK);
    return;
  }
  const int in = hs >= 7 ? 1 : 0;   // ears: set in a dot on the bigger heads
  dot(in, 0, SH_INK); dot(hs - 1 - in, 0, SH_INK);
  for (int x = 1; x < hs - 1; x++) { dot(x, 1, SH_INK); dot(x, hs - 1, SH_INK); }   // the head: a rounded box under the ears
  for (int y = 2; y < hs - 1; y++) { dot(0, y, SH_INK); dot(hs - 1, y, SH_INK); }
  const int g = hs >= 9 ? 2 : 1, ey = hs >= 7 ? 3 : 2, cl = (hs - 1) / 2, cr = hs / 2;
  dot(cl - g, ey, SH_INK); dot(cr + g, ey, SH_INK);                           // eyes
  if (hs >= 8) { dot(cl - g, ey + 1, SH_INK); dot(cr + g, ey + 1, SH_INK); }   // (tall ones on a big head)
  if (hs >= 6) { dot(cl, hs - 3, SH_MID); dot(cr, hs - 3, SH_MID); }          // nose
  if (sickShade()) { dot(1, hs - 2, SH_MID); dot(hs - 2, hs - 2, SH_MID); }    // poorly: green about the cheeks
}

// JUMP: the fella at (x, y) in jumpSprite()'s box. A Big Blorbus gets its own way of moving (drawing only: the box, the
// jumps and the hits are the Lil Fella's): Big Blob is jelly (stretched going up, squashed and wobbling after a landing),
// Big Ballboi rolls (the shell turns with the distance, the hamster bobs), the Alien Cat runs in jet boots.
static float s_runPrevY = 0, s_runJig = 0;
void Game::drawJumpFella(int x, int y, int mode, bool alt) {
  const Form f = form();
  const int sp = jumpSprite();
  if (stageOfForm(f) != 4) {
    if (sp != gameSprite()) m_.sprite(x, y - (alt ? 1 : 0), sp, f == F_AD_LOAF, mode);   // (a smaller Puff, Loaf or Puddle; Loaf turned to face the way he runs)
    else drawGameBlob(x, y, false, mode, alt);
    return;
  }
  const Jump& r = jp_;
  const int art = gameArtSprite(), bw = spriteW(sp), bh = spriteH(sp);
  const float k = fminf((float)bw / spriteW(art), (float)bh / spriteH(art));   // (gameFit(), but into JUMP's box)
  const int w0 = (int)lroundf(spriteW(art) * k), h0 = (int)lroundf(spriteH(art) * k);
  if (s_runPrevY > 0 && r.y <= 0) s_runJig = 0.45f;   // just landed
  s_runPrevY = r.y;
  if (s_runJig > 0) s_runJig -= dt;
  if (f == F_BB_BLOBBERT) {
    int w = w0, h = h0;
    if (r.y > 0 && r.vy > 0) { w -= 2; h += 2; }                 // stretched on the way up
    else if (r.y > 0) { w -= 1; h += 1; }
    else if (s_runJig > 0) {                                       // squashed on landing, then a wobble that dies away
      const float a = (s_runJig / 0.45f) * cosf((0.45f - s_runJig) * 28.0f);
      const int dd = (int)lroundf(2.5f * a);
      w += dd; h -= dd;
    } else if (alt) { w += 1; h -= 1; }                            // a jelly jog
    if (w < 3) w = 3;
    if (h < 3) h = 3;
    drawSquish(x + (bw - w) / 2, y + bh - h, art, w, h, false, sickShade());
    return;
  }
  if (f == F_BB_BALLBOI) {
    int d = w0 < h0 ? w0 : h0;
    if (d > bw) d = bw;
    if (d > bh) d = bh;
    const float R = d * 0.5f;
    drawRollBall(x + bw * 0.5f, y + bh - R, d, r.dist / (R > 1 ? R : 1),   // (clockwise: he's rolling to the right)
                 (r.y <= 0 && ((int)(r.t * 10) & 1)) ? -1 : 0);
    return;
  }
  // the Alien Cat: a small one drawn for this game, running in his jet boots. They fire when he jumps: a long flame
  // on the way up (longer still for the second jump), a flicker on the way down, nothing on the ground.
  (void)art; (void)k; (void)w0; (void)h0;
  const int w = spriteW(SPR_MINI_ALIEN) < bw ? spriteW(SPR_MINI_ALIEN) : bw, h = spriteH(SPR_MINI_ALIEN) < bh ? spriteH(SPR_MINI_ALIEN) : bh;
  const int ax = x + (bw - w) / 2, top = y + bh - h - (alt ? 1 : 0);
  if (w == spriteW(SPR_MINI_ALIEN) && h == spriteH(SPR_MINI_ALIEN)) m_.sprite(ax, top, SPR_MINI_ALIEN, false, mode, 0, SH_INK, sickShade());
  else drawSquish(ax, top, SPR_MINI_ALIEN, w, h, false, sickShade());   // (a Lil Fella's box smaller than he is: squeezed to fit)
  if (r.phase == 1 && r.y > 0) {
    const int flick = (int)(r.t * 22) & 1;
    const int len = r.vy > 0 ? (r.air2 ? 4 : 3) + flick : flick;
    for (int side = 0; side < 2; side++) {
      const int bx = side ? ax + w - 2 : ax + 1;
      for (int i = 0; i < len; i++) m_.set(bx, top + h + i, i == len - 1 ? SH_MID : SH_INK);
      if (r.vy > 0 && len > 2) { m_.set(bx - 1, top + h, SH_MID); m_.set(bx + 1, top + h, SH_MID); }   // the flame's flare at the boot
    }
  }
}

// ---------------------------------------------------------------------------------------------
// icons
// ---------------------------------------------------------------------------------------------
void Game::drawIcons(Frame& f) {
  static const uint8_t ids[IC_COUNT] = {SPR_IC_FEED, SPR_IC_LIGHT, SPR_IC_PLAY, SPR_IC_MEDS, SPR_IC_LITTER, SPR_IC_METER, SPR_IC_UNLOCK, SPR_IC_CALL};
  const bool call = callReason() != CR_NONE || chatReady_;   // (all well: they may just have something to say)
  const uint16_t needs = scr == S_MAIN || scr == S_ANIM ? needIcons() : 0;   // home: the icons that would fix what's wrong light up too
  const bool off = iconsOff();   // the dropper's push and what it sets off: every icon stays unlit, the one under a finger too
  int pressed = -1;   // the slot under the finger
  if (in.down && !off) {   // (the same spot a tap will be judged by, so the icon that lights is the one that fires)
    const int col = iconColumn(in.ax);
    if (in.py < MY - 4) pressed = col;
    else if (in.py > MY1 + 4) pressed = 4 + col;
  }
  if (scr == S_EVOLVE) f.textCenter(W / 2, ICON_TOP_Y + 4, "Pick new form:", SH_INK);   // the look picker's heading
  for (int s = 0; s < IC_COUNT; s++) {
    if (s < 4 && (scr == S_DODGE || scr == S_JUMP || scr == S_ORBIT || scr == S_EVOLVE)) continue;   // Dodge, Jump, Orbit and the look picker: no icons above the LCD
    const int i = ICON_AT[s];
    const int x = ICON_X[s % 4], y = s < 4 ? ICON_TOP_Y : ICON_BOT_Y;
    bool on = !off && (i == selIcon_ || s == pressed || (i == IC_CALL && call) || (i == IC_LOCK && locked()) || (needs >> i & 1));// the padlock stays lit (and shut) while they're locked
    f.sprite(x, y, i == IC_LOCK && locked() ? SPR_IC_LOCK : ids[i], on ? SH_INK : (sv.eq[0] == 1 ? SH_MID : SH_FAINT));   // Night: the off icons are a clear mid grey (the faint one is nearly black there)
  }
}

// The icons do nothing while the dropper waits for its push (the opening scene's PUSH, and an ending's), and stay
// that way until what the push sets off has played out: the blob's fall and landing, the goo going up the glass.
bool Game::iconsOff() const {
  if (scr == S_ENDING) return true;
  if (scr == S_ANIM) return an_ == AN_SQUEEZE && anT_ < anLen_;
  return scr == S_MAIN && sv.hasBlob && form() == F_DROPPER;
}

bool Game::iconTapped(int& which) const {
  if (!in.tap || iconsOff()) return false;
  // Which icon: by where the finger rested over the whole press (in.ax), not the very first spot it touched. A
  // fingertip lands on its edge and rolls flat, so the first reading can be a few mm to one side: enough to turn
  // Meter into Medicine, its neighbour. (Top or bottom row is still decided by where it went down.)
  const int col = iconColumn(in.ax);
  if (in.py < MY - 4) { which = ICON_AT[col]; return true; }
  if (in.py > MY1 + 4) { which = ICON_AT[4 + col]; return true; }
  return false;
}

// The LCD's touch area runs edge to edge and right up to the icon rows (no dead strips in between). In the games
// the LCD is taller (m_.y0 / m_.h), so this is the matrix as it is drawn right now.
bool Game::inMatrix(int x, int y, int& dx, int& dy) const {
  if (x < 0 || x >= W || y < m_.y0 - 4 || y > m_.y0 + m_.h * DOT + 4) return false;
  dx = clampInt((x - MX) / DOT, 0, MW - 1);
  dy = clampInt((y - m_.y0) / DOT, 0, m_.h - 1);
  return true;
}

void Game::startAnim(AnimId a, float len, int arg) {
  if (scr == S_ANIM && an_ == AN_MEDS && anT_ < anLen_) return;   // the medicine plays out: nothing cuts it short
  an_ = a; anT_ = 0; anLen_ = len; anArg_ = arg;
  sloshLump_ = -1; sceneFromX_ = blobX_;
  if (a == AN_EAT_MEAL || a == AN_EAT_SNACK || a == AN_EAT_DIET) {
    eatVar_ = (uint8_t)(pet.rnd() % eatfx::VARIANTS); eatFromX_ = (int)blobX_;
    eatFrom_ = eatfx::From(); eatFrom_.x = (int)blobX_;
    if (form() == F_TN_SLOSH) {   // his routine carries on from the picture home is showing, and this meal goes into his lump
      const slosh::Look L = sloshLook();
      eatFrom_.fill = fill(); eatFrom_.turn = L.turn; eatFrom_.q = L.q; eatFrom_.v = sloshV_;
      setFill(fill() + 1);
    }
  }
  if (scr != S_ANIM) setScreen(S_ANIM);
}

static const char* reasonText(CallReason r) {
  switch (r) {
    case CR_HUNGRY: return "HUNGRY";
    case CR_BORED: return "BORED";
    case CR_SICK: return "SICK";   // (the count: see doIcon)
    case CR_MESS: return "MESSY";
    case CR_LIGHT: return "SLEEPY";
    case CR_UPSET: return "UPSET";
    case CR_HELLO: return "HELLO!";
    case CR_CHECK: return "CHECK ME";
    case CR_CLOCK: return "CLOCK?";
    default: return "HAPPY";
  }
}

void Game::doIcon(int ic) {
  sound(SND_TAP);
  const CallReason why = callReason();
  // first-hour lessons: this kind of care has been tried. Medicine and the light only count when they're done for
  // real: a sickness cured, the light turned off for a sleeping fella (see below).
  // The call icon's lesson is seeing HELLO!: a tap that shows something else (HUNGRY, say) doesn't count (see below).
  if (sv.hasBlob && form() != F_DROPPER && ic != IC_MEDS && ic != IC_LIGHT && ic != IC_CALL) markIcon(ic);
  if (scr == S_MENU && selIcon_ == ic) { sound(SND_BACK); setScreen(S_MAIN); return; }   // same icon again: back out
  if (ic == IC_METER) { sound(SND_MENU); selIcon_ = ic; meterPage_ = 0; setScreen(S_METER); return; }
  if (ic == IC_LIGHT) {   // the bulb is a switch: a soft click off, a bright one on
    setLight(!lightOff()); sound(lightOff() ? SND_LIGHT_OFF : SND_LIGHT_ON);
    if (lightOff() && pet.sleeping && sv.hasBlob && form() != F_DROPPER) markIcon(IC_LIGHT);   // the light lesson: off while they sleep
    setScreen(S_MAIN); return;
  }
  if (ic == IC_CALL) {
    if (why == CR_CLOCK) {   // the morning after a night of wake-ups: was the clock wrong? To the clock page (pageClock)
      if (plat->clockFromHost()) {   // (the computer's clock can't be wrong: so it was you, up all night)
        sv.nightFlags = (uint8_t)(sv.nightFlags & ~NF_CLOCK_ASK); sv.wakeLoss = 0;
        sayLong("YOUR CLOCK IS RIGHT? THEN WHY WERE WE UP ALL NIGHT?"); setScreen(S_MAIN); return;
      }
      const DateTime d = fromEpoch(epoch);
      clockSel_[0] = d.year; clockSel_[1] = d.month; clockSel_[2] = d.day; clockSel_[3] = d.hour; clockSel_[4] = d.minute;
      clockNext_ = S_MAIN; clockFromCall_ = true; sound(SND_MENU); setScreen(S_SETUP_CLOCK); return;
    }
    if (why == CR_SICK && pet.sickStack() > 1) { char b[12]; snprintf(b, sizeof b, "SICK X%d", pet.sickStack()); say(b, 2.5f); }
    else if (why != CR_NONE) { say(reasonText(why), 2.5f); if (why == CR_HELLO && sv.hasBlob && form() != F_DROPPER) markIcon(IC_CALL); }
    else if (chatReady_) { chatReady_ = false; sayLong(chatLine()); }
    setScreen(S_MAIN); return;
  }
  if (!sv.hasBlob || form() == F_DROPPER) { setScreen(S_MAIN); return; }
  if (ic == IC_LITTER) { startScrub(); return; }   // the mess can be cleaned up with them out or asleep (no fella needed)
  if (pet.d.exploring) { sound(SND_NOPE); say("EXPLORING"); setScreen(S_MAIN); return; }
  const bool asleep = pet.sleeping;
  switch (ic) {
    case IC_FEED:
      if (asleep && pet.d.hunger >= 40) {   // a hungry fella wakes up for food (free); one that isn't can be woken, at a cost
        if (bedtimeAsleep() && pet.d.hunger <= 98) { askWake(IC_FEED); return; }
        sound(SND_NOPE); say("ZZZ"); setScreen(S_MAIN); return;
      }
      feedMeal(); return;   // the Feed icon serves a meal, straight away
    case IC_PLAY:
      if (asleep) {
        if (bedtimeAsleep()) { askWake(IC_PLAY); return; }
        sound(SND_NOPE); say("ZZZ"); setScreen(S_MAIN); return;   // (a nap: let them be)
      }
      sound(SND_MENU); setScreen(S_MENU); selIcon_ = ic; return;
    case IC_MEDS:
      if (pet.sick()) { pet.vetVisit(); markIcon(IC_MEDS); sound(SND_MEDS); startAnim(AN_MEDS, medsSecs(pet.sick()), pet.sickStack()); }   // the dose works at once (arg: sicknesses left). The medicine lesson: a sickness cured
      else startAnim(AN_REFUSE, 1.6f);
      selIcon_ = ic; return;
    case IC_LOCK:   // asks first, either way
      sound(SND_MENU); lockSel_ = -1; setScreen(S_LOCK); selIcon_ = ic; return;
    default: break;
  }
}

// ---------------------------------------------------------------------------------------------
// the home LCD
// ---------------------------------------------------------------------------------------------
// Loaf's rare idle: with all his hearts full, now and then (a chance at each step he'd take) he turns into a big round
// loaf of bread: squashes down into a lump and pops up as the bread (quick), sits a few loops of heat lines rising
// off him, and squashes back to himself.
static constexpr float BREAD_CHANCE = 1.0f / 300.0f, BREAD_IN = 0.25f, BREAD_OUT = 0.25f, BREAD_LOOP = 1.0f, BREAD_LOOPS = 3;
static constexpr float BREAD_T = BREAD_IN + BREAD_LOOP * BREAD_LOOPS + BREAD_OUT;
static bool heartsFull(float v) { return lroundf(v / 6.25f) >= 16; }   // (as the hearts page draws them: four whole)
void Game::updateBlobWalk() {
  const int w = spriteW(lookSprite(form()));
  const int fm = pet.d.floorMess > FLOOR_MESS_SHOWN ? FLOOR_MESS_SHOWN : pet.d.floorMess;
  const bool boxOut = pet.d.droppings > 0;   // the litter box is out (bottom right) while there's poop in it
  // the whole floor is theirs, except the box and the mess at the right
  int xmax = fm || boxOut ? BOX_X - 1 - w - fm * FLOOR_MESS_STEP : MW - w;
  if (xmax < 0) xmax = 0;
  // and keep off a gift at the left, so it can be tapped on its own (a very wide fella with a full floor may
  // still have to stand partly over it)
  const int items = pet.d.giftOnFloor ? 9 : 0;
  int xmin = items ? items + 1 : 0;
  if (xmin > xmax) xmin = xmax;
  if (form() == F_BB_BLOBBERT) { if (!items) xmin = -3; if (!fm && !boxOut) xmax = MW - w + 3; }   // too big for the screen: it squishes against the sides
  updateBall();
  if (blobTx_ > xmax) blobTx_ = (float)xmax;
  if (blobTx_ < xmin) blobTx_ = (float)xmin;
  blinkT_ -= dt;
  if (blinkT_ < -0.15f) blinkT_ = pet.rndRange(2.0f, 5.0f);
  if (form() == F_TN_SLOSH) { rollSlosh(xmin, xmax); return; }   // (he rolls: no steps, no hop frame)
  stillSlosh();
  if (fill()) setFill(0);   // (the lump is Slosh's: nothing of it is kept by another look)
  // Off their part of the floor (a scene left them over the box or a gift or against the wall, or the box came out
  // under them): they hurry back onto it, a quick step every tenth of a second. (They used to jump there in one
  // frame. Asleep, or a dropper, they're just put there.)
  if (blobX_ > xmax || blobX_ < xmin) {
    if (pet.sleeping || form() == F_DROPPER) { blobX_ = blobX_ > xmax ? (float)xmax : (float)xmin; hurryT_ = 0; }
    else {
      slideV_ = 0; inch_ = 0; breadT_ = -1;
      if (stepT_ < 0.3f) stepT_ = 0.3f;   // (a moment's rest once they're back on it)
      if ((hurryT_ -= dt) > 0) return;
      hurryT_ = 0.1f;
      const bool left = blobX_ > xmax;
      const int x = (int)lroundf(blobX_) + (left ? -1 : 1);
      blobX_ = (float)(left ? (x < xmax ? xmax : x) : (x > xmin ? xmin : x));
      faceLeft_ = left; stepPhase_ = stepPhase_ ? 0 : 1;
      return;
    }
  }
  hurryT_ = 0;
  stepT_ -= dt;
  if (form() == F_AD_PUDDLE) { slidePuddle(xmin, xmax); return; }
  slideV_ = 0;
  if (form() != F_AD_LOAF) { inch_ = 0; breadT_ = -1; }
  if (breadT_ >= 0) {   // a loaf of bread doesn't walk (and wakes up a fella again if he dozes off or gets poorly)
    breadT_ += dt;
    if (breadT_ >= BREAD_T || pet.sleeping || sickShade()) { breadT_ = -1; stepT_ = 1.0f; }
    stepPhase_ = 0;
    return;
  }
  if (stepT_ > 0) return;
  stepT_ = pet.rndRange(0.45f, 0.9f);
  if (form() == F_AD_LOAF) { loafStep(xmin, xmax); return; }
  // (the hop / bob frame alternates only while a step is really taken: standing still they rest on the idle look.
  // Toggling it every tick kept a stopped Lil Blob flicking into its squashed hop frame, which read as the
  // landing's squash-and-wobble playing again, and could leave them stuck mid-hop when they stopped.)
  const int wasPhase = stepPhase_;
  stepPhase_ = 0;
  if (pet.sleeping || form() == F_DROPPER) return;
  if (pet.rndf() < 0.3f) blobTx_ = (float)(int)pet.rndRange((float)xmin, (float)xmax + 0.99f);
  if (fabsf(blobX_ - blobTx_) >= 1) { faceLeft_ = blobTx_ < blobX_; blobX_ += blobTx_ < blobX_ ? -1 : 1; stepPhase_ = wasPhase ? 0 : 1; }
  else if (pet.rndf() < 0.15f) faceLeft_ = !faceLeft_;
}

// Puddle has no feet: it slides. A glide over to the far side of the floor (speeding up, then easing to a stop), a
// rest of a second or two, and back the other way. Sick, it goes slowly.
void Game::slidePuddle(int xmin, int xmax) {
  stepPhase_ = 0;
  if (pet.sleeping) { slideV_ = 0; return; }
  const float vmax = sickShade() ? 2.5f : 6.0f, acc = 9.0f;
  const float d = blobTx_ - blobX_;
  if (fabsf(d) < 0.05f) {   // resting: then off to the other side
    slideV_ = 0;
    blobX_ = blobTx_;
    if (stepT_ > 0) return;
    if (xmax - xmin < 3) { stepT_ = 2; return; }
    const float span = (float)(xmax - xmin), mid = xmin + span * 0.5f;
    blobTx_ = (float)(int)(blobX_ > mid ? pet.rndRange((float)xmin, xmin + span * 0.3f + 0.99f)
                                        : pet.rndRange(xmax - span * 0.3f, (float)xmax + 0.99f));
    if (blobTx_ > xmax) blobTx_ = (float)xmax;
    faceLeft_ = blobTx_ < blobX_;
    return;
  }
  faceLeft_ = d < 0;
  const float want = (d > 0 ? 1 : -1) * fminf(vmax, sqrtf(2 * acc * fabsf(d)));   // (eases into the stop)
  const float dv = want - slideV_, step = acc * dt * 2;
  slideV_ += dv > step ? step : dv < -step ? -step : dv;
  blobX_ += slideV_ * dt;
  if ((d > 0) != (blobTx_ - blobX_ > 0) || fabsf(blobTx_ - blobX_) < 0.05f) {   // there
    blobX_ = blobTx_; slideV_ = 0; stepT_ = pet.rndRange(0.8f, 2.4f);
    if (pet.rndf() < 0.3f) faceLeft_ = !faceLeft_;   // (a look back the way they came)
  }
}

// Slosh has no feet either, and he doesn't hop: he rolls. A go of it is two or three times over to one side and back
// to the other (a small roll to set off, full ones, and a smaller one to end on), then he sits a second or two. His
// outline stays as it is (he's a bag of liquid: it's his skin that goes round) and his face turns with how far he has
// rolled (drawSlosh). The liquid in him is a weight on a spring: it trails behind him as he goes, piles up the wall
// he stops against, and goes on sloshing for a while after he has stopped. Now and then a go takes him somewhere
// else on the floor (a little further one way than the other each time). Asleep or sick he doesn't roll.
static constexpr float ROLL_A = 5.0f;        // how far a full roll takes him each way from where he sits upright (dots)
static constexpr float ROLL_SECS = 3.0f;     // one roll there and back
static constexpr float ROLL_END = 0.55f;     // how much of his swing is left when he stops at the end: he pulls up short, and the liquid carries on
static constexpr float SLOSH_K = slosh::SPRING_K, SLOSH_DRAG = slosh::SPRING_DRAG;   // the liquid's spring (it sloshes about once a second) and its drag
static constexpr float SLOSH_MAX = slosh::Q_MAX;             // ...and as far off to one side as it can get (dots)
void Game::rollSlosh(int xmin, int xmax) {
  stepPhase_ = 0; slideV_ = 0;
  faceLeft_ = false;   // (he has no sides: his picture is never mirrored, here or in any scene)
  stepT_ -= dt;
  const float x0 = blobX_;
  const bool off = blobX_ > xmax || blobX_ < xmin;
  auto ease = [](float k) { k = clampFloat(k, 0, 1); return k * k * (3 - 2 * k); };
  if (off || pet.sleeping || sickShade() || rollT_ < 0) {
    // not rolling: he rights himself where he is. Off his part of the floor (a scene left him there, or the box came
    // out under him) he scoots back onto it first (asleep he's just put there).
    rollT_ = -1;
    roll_ *= expf(-10.0f * dt);
    if (fabsf(roll_) < 0.3f) roll_ = 0;
    if (off) {
      const float to = blobX_ > xmax ? (float)xmax : (float)xmin, step = 10.0f * dt;
      blobX_ = pet.sleeping || fabsf(to - blobX_) <= step ? to : blobX_ + (to > blobX_ ? step : -step);
      if (stepT_ < 0.3f) stepT_ = 0.3f;   // (a moment's rest once he's back on it)
    } else if (!pet.sleeping && !sickShade() && stepT_ <= 0) {   // off he goes
      const int room = xmax - xmin;
      if (room < 3) stepT_ = 2;   // (nowhere to roll to)
      else {
        const float a = fminf(ROLL_A, room * 0.5f), lo = xmin + a, hi = xmax - a;   // (where he can sit upright and have room both ways)
        const float c = clampFloat(roundf(blobX_), lo, hi);
        rollIn_ = c - blobX_;
        rollD_ = 0;
        if (pet.rndf() < 0.35f) rollD_ = clampFloat(roundf(pet.rndRange(lo, hi)), fmaxf(lo, c - 6), fminf(hi, c + 6)) - c;
        rollN_ = pet.rndf() < 0.5f ? 2 : 3;
        const bool right = rollIn_ > 0 || (rollIn_ == 0 && pet.rndf() < 0.5f);   // (away from a wall he's up against)
        rollA_ = right ? a : -a;
        rollT_ = 0;
      }
    }
  } else {
    const float dur = rollN_ * ROLL_SECS, halves = 2.0f * rollN_;
    const float u0 = rollT_ / dur;
    rollT_ += dt;
    const bool done = rollT_ >= dur;
    const float u = done ? 1.0f : rollT_ / dur;
    // (the swing builds up over the first half roll and dies down over the last, but not to nothing)
    const float env = ease(u * halves) * (1.0f - (1.0f - ROLL_END) * ease((u - 1.0f) * halves + 1.0f));
    const float o = done ? 0.0f : rollA_ * sinf(TAU_F * rollN_ * u) * env;
    blobX_ += (o - roll_) + rollIn_ * (ease(u * halves) - ease(u0 * halves)) + rollD_ * (ease(u) - ease(u0));
    blobX_ = clampFloat(blobX_, (float)xmin, (float)xmax);
    roll_ = o;
    if (done) { rollT_ = -1; blobX_ = roundf(blobX_); stepT_ = pet.rndRange(0.9f, 2.4f); }
  }
  sloshMove(blobX_ - x0);
}

// The liquid in him: left behind by however far he has just moved (dx dots, + to the right), pulled back to his middle
// by the spring. (At home, rollSlosh; in YEET, screenYeet.)
void Game::sloshMove(float dx) {
  const int n = (int)(dt * 90.0f) + 1;
  if (n > 12 || fabsf(dx) > 3) sloshQ_ = sloshV_ = 0;   // (a long gap, or he was put somewhere: it's level)
  else {
    const float h = dt / n;
    for (int i = 0; i < n; i++) {
      sloshQ_ -= dx / n;
      sloshV_ += (-SLOSH_K * sloshQ_ - SLOSH_DRAG * sloshV_) * h;
      sloshQ_ += sloshV_ * h;
    }
    if (fabsf(sloshQ_) > SLOSH_MAX) { sloshQ_ = sloshQ_ > 0 ? SLOSH_MAX : -SLOSH_MAX; sloshV_ = dt > 0 ? dx / dt : 0; }   // (up against his side: it's carried along)
    if (dx == 0 && fabsf(sloshQ_) < 0.05f && fabsf(sloshV_) < 0.3f) sloshQ_ = sloshV_ = 0;   // (settled: too little to show)
  }
}

// A frame of sitting still, for the scenes that draw him where he is (a pet, a gift, his medicine): he rights himself
// and the liquid goes on settling, as it does at home when he stops rolling.
void Game::settleSlosh() {
  rollT_ = -1;
  roll_ *= expf(-10.0f * dt);
  if (fabsf(roll_) < 0.3f) roll_ = 0;
  sloshMove(0);
}

// Slosh as he is right now: his face turned by how far he has rolled, the liquid where it has sloshed to, the lump of
// what he has eaten floating in it (slosh::picture). Sitting upright with the liquid level and nothing eaten, it is his
// sprite exactly. slop: his liquid thrown that much further to one side.
slosh::Look Game::sloshLook(float slop) const {
  slosh::Look L;
  L.turn = roll_ * ROLL_TURN;
  L.q = clampFloat(sloshQ_ + slop, -slosh::Q_MAX, slosh::Q_MAX);
  L.lump = sloshLump();
  return L;
}
void Game::drawSlosh(int x, int y, int mode, float slop) {
  slosh::Look L = sloshLook(slop);
  L.open = mode == 2;
  drawSloshLook(x, y, mode, L);
}
// mode: as drawBlob's (0 awake, 1 eyes closed, 2 mouth open, 3 asleep)
void Game::drawSloshLook(int x, int y, int mode, const slosh::Look& L) {
  const Sprite& s = SPRITES[SPR_TN_SLOSH];
  uint8_t sk = sickShade();
  if (sk) {   // (as drawBlob: too poorly to open his eyes properly, and a shiver)
    if (mode == 0) mode = 1;
    if (mode != 3 && sickLook() > 0.5f && ((int)(anim_ * 9) % 7) == 0) x += ((int)(anim_ * 18) & 1) ? 1 : -1;
  }
  const int eyes = mode == 1 || mode == 3 ? 1 : 0;
  uint8_t px[slosh::PX];   // (on the stack: it is small, and drawn every frame)
  if (!slosh::picture(px, L)) { m_.sprite(x, y, L.open ? SPR_TN_SLOSH_EAT : SPR_TN_SLOSH, false, eyes, 0, SH_INK, sk); return; }
  const Sprite st = {s.w, s.h, px};
  m_.sprite(x, y, st, false, eyes, 0, SH_INK, sk);
}

// Loaf walks like an inchworm, his belly on the floor: his front half creeps out (one or two dots: more of his
// middle), and when it stops his back half follows. Each step is one or the other.
void Game::loafStep(int xmin, int xmax) {
  stepPhase_ = 0;
  if (inch_) {   // the back half catches up (asleep, the front just draws back in)
    if (!pet.sleeping) blobX_ += faceLeft_ ? -inch_ : inch_;
    inch_ = 0;
    stepT_ = pet.rndRange(0.5f, 1.0f);
    return;
  }
  if (pet.sleeping) return;
  if (!sickShade() && heartsFull(pet.d.hunger) && heartsFull(pet.d.fun) && heartsFull(100 - pet.d.resent) && pet.rndf() < BREAD_CHANCE) {
    breadT_ = 0;
    return;
  }
  if (pet.rndf() < 0.3f) blobTx_ = (float)(int)pet.rndRange((float)xmin, (float)xmax + 0.99f);
  const float d = blobTx_ - blobX_;
  if (fabsf(d) >= 1) { faceLeft_ = d < 0; inch_ = fabsf(d) >= 2 ? 2 : 1; stepT_ = pet.rndRange(0.3f, 0.45f); }
  else if (pet.rndf() < 0.15f) faceLeft_ = !faceLeft_;
}

// Loaf mid-creep: his picture with inch_ more columns of his middle let in, his back where it was and his front out.
void Game::drawLoafInch(int x, int y, int mode) {
  const Sprite& s = SPRITES[SPR_AD_LOAF];
  uint8_t px[(20 + 2) * 11];   // (on the stack: the RAM for statics is full)
  const int w = s.w + inch_, at = 16;   // (column 16: plain body, between his head and his tail end)
  if (w * s.h > (int)sizeof px) return;
  for (int r = 0; r < s.h; r++)
    for (int c = 0; c < w; c++) px[r * w + c] = s.px[r * s.w + (c < at ? c : c < at + inch_ ? at : c - inch_)];
  const uint8_t sk = sickShade();
  if (sk && mode == 0) mode = 1;
  const Sprite st = {(uint8_t)w, s.h, px};
  m_.sprite(faceLeft_ ? x - inch_ : x, y, st, !faceLeft_, mode, 0, SH_INK, sk);   // (his head is at the left of his picture)
}

// Loaf as a loaf of bread (breadT_ seconds in): the morph in and out goes through a squashed lump, so the swap
// happens while he's small. As bread his eyes are shut, content, and steam curls up off him.
void Game::drawBread() {
  const int lw = spriteW(SPR_AD_LOAF), lh = spriteH(SPR_AD_LOAF);
  const int id = SPR_BREAD, bw = spriteW(id), bh = spriteH(id);
  const int lx = (int)blobX_, bx = clampInt(lx + (lw - bw) / 2, 0, MW - bw);
  const float t = breadT_;
  const float k = t < BREAD_IN ? t / BREAD_IN : t > BREAD_T - BREAD_OUT ? (BREAD_T - t) / BREAD_OUT : 1.0f;   // 0 Loaf .. 1 bread
  if (k < 0.5f) {   // Loaf, squashing down and out
    const float q = k * 2;
    const int w = (int)lroundf(lw + 3 * q), h = (int)lroundf(lh - 5 * q);
    drawSquish(lx - (w - lw) / 2, FLOOR - h, SPR_AD_LOAF, w, h, !faceLeft_, 0);
    return;
  }
  if (k < 1.0f) {   // the bread, rising out of the lump
    const float q = (1 - k) * 2;
    const int w = (int)lroundf(bw + 2 * q), h = (int)lroundf(bh - 7 * q);
    drawSquish(bx - (w - bw) / 2, FLOOR - h, id, w, h, false, 0);
    return;
  }
  m_.sprite(bx, FLOOR - bh, id, false, 1);
  // heat lines: three short wavy lines rising off his crust, each a third of a loop behind the last. One loop is
  // BREAD_LOOP seconds, and the bread sits for a whole number of them.
  const Sprite& s = SPRITES[id];
  const float lt = t - BREAD_IN;
  for (int n = 0; n < 3; n++) {
    const int c = bw / 2 + (n - 1) * 5;
    int top = 0;
    while (top < s.h && !s.px[top * s.w + c]) top++;
    const float p = fmodf(lt / BREAD_LOOP + n / 3.0f, 1.0f);
    const int rise = (int)(p * 4), y = FLOOR - bh + top - 2 - rise;
    for (int i = 0; i < 3; i++) {   // three dots up, the middle one out to the side: a little squiggle that flips as it rises
      const int sway = i == 1 ? (((rise + n) & 1) ? 1 : -1) : 0;
      m_.set(bx + c + sway, y - i, SH_MID);
    }
  }
}

// Puddle at speed v (dots a second): stretched out along the floor and flattened as it goes faster, the top
// leaning ahead, a ripple running through it; with a wet streak on the floor behind (streak). Drawn by its shape, so
// the outline never breaks. x: where its own (unstretched) picture's left column would be.
void Game::drawPuddle(float x, int floorY, bool flip, int mode, float v, bool streak) {
  const int id = SPR_AD_PUDDLE, w0 = spriteW(id), h0 = spriteH(id);
  const float s = fminf(1.0f, fabsf(v) / 6.0f);
  const bool goLeft = v < 0;
  const int ripple = s > 0.1f ? (int)lroundf(s * (0.5f + 0.5f * sinf(anim_ * 13.0f))) : 0;
  const int W = w0 + (int)lroundf(2.0f * s) + ripple, H = h0 - (int)lroundf(s);
  const int left = (int)lroundf(x) - (W - w0) / 2, top = floorY - H;
  static uint8_t sh[SHAPE_MAX * SHAPE_MAX];
  shapeScale(id, W, H, sh);
  if (streak && s > 0.2f) {   // wet on the floor behind: every other dot, fading out
    const int n = (int)(s * 6);
    for (int i = 1; i <= n; i++) {
      const int sx = goLeft ? left + W - 1 + i : left - i;
      if (i & 1) m_.set(sx, floorY - 1, i <= n / 2 + 1 ? SH_MID : SH_FAINT);
    }
  }
  const int lean = s > 0.45f ? (goLeft ? -1 : 1) : 0, leanRows = H / 3;
  for (int r = 0; r < H; r++)
    for (int c = 0; c < W; c++) {
      const uint8_t k = sh[r * W + (flip ? W - 1 - c : c)];
      if (!k) continue;
      if (k == 2 && mode == 1 && r + 1 < H && sh[(r + 1) * W + (flip ? W - 1 - c : c)] == 2) continue;   // a blink: only the eyes' bottom row
      m_.set(left + c + (r < leanRows ? lean : 0), top + r, k == 4 ? SH_MID : SH_INK);
      if (lean && k == 1 && r == leanRows - 1) m_.set(left + c, top + r, SH_INK);   // (where the lean starts: the outline stays closed)
    }
}

// What's wrong with them, beside the head: the sickness (cycling through each kind they have) with how many
// they've got when it's more than one. Very low health without a sickness (neglect) shows the skull.
void Game::drawSickIcon(int cx, int cy, int w) {
  if (!((int)(anim_ * 2) & 1)) return;   // blinks
  const int n = pet.sickStack();
  int sp = -1;
  if (n) {
    int kinds[SICK_KINDS], nk = 0;
    for (int k = 0; k < SICK_KINDS; k++) if (pet.d.sick[k]) kinds[nk++] = k;
    const int k = kinds[((int)anim_) % nk];
    sp = k == SICK_BUG ? SPR_SICK_BUG : k == SICK_HUNGER ? SPR_SICK_HUNGER : SPR_SICK_LIGHT;
  } else if (pet.d.health < 20) sp = SPR_SKULL;
  if (sp < 0) return;
  const int iw = spriteW(sp), tw = n > 1 ? 4 : 0;
  int ix = cx + w;                                       // right of the head, or left when there's no room
  if (ix + iw + tw > MW) ix = cx - iw - tw - 1;
  ix = clampInt(ix, 0, MW - iw - tw);   // (kept on the screen either way)
  const int iy = clampInt(cy - 3, 0, MH - spriteH(sp));
  m_.sprite(ix, iy, sp);
  if (n > 1) { char b[2] = {(char)('0' + (n > 9 ? 9 : n)), 0}; m_.small(ix + iw + 1, iy, b); }
}

// Draws the room contents (fella, mess, gifts). withBlob=false leaves the fella out.
void Game::drawScene(bool withBlob) {
  const Form f = form();
  const int idle = lookSprite(f);
  const int h = spriteH(idle);
  const int cx = (int)blobX_, cy = FLOOR - h;
  if (withBlob && !pet.d.exploring) {
    if (f == F_DROPPER) {   // hanging over the floor, goo inside: push it
      m_.sprite((MW - spriteW(SPR_DROPPER)) / 2, 2, SPR_DROPPER);
      if ((int)(anim_ * 2) & 1) m_.smallCenter(21, "PUSH");   // blinks under the dropper's tip
    } else if (pet.sleeping) {
      if (f == F_TN_SLOSH) drawSlosh(cx, cy, 3);   // (dozed off mid-roll: he rights himself and the liquid settles)
      else drawBlob(cx, cy, faceLeft_, 3, ((int)(anim_ * 1.2f) & 1));
      drawZzz(cx, cy, spriteW(idle), SH_INK);
    } else {
      const bool blink = blinkT_ < 0;
      if (f == F_AD_PUDDLE && !sickShade()) drawPuddle(blobX_, FLOOR, faceLeft_, blink ? 1 : 0, slideV_, true);
      else if (f == F_TN_SLOSH) drawSlosh(cx, cy, blink ? 1 : 0);
      else if (f == F_AD_LOAF && breadT_ >= 0) drawBread();
      else if (f == F_AD_LOAF && inch_) drawLoafInch(cx, cy, blink ? 1 : 0);
      else drawBlob(cx, cy, faceLeft_, blink ? 1 : 0, stepPhase_ == 1);
      drawSickIcon(cx, cy, spriteW(idle));
      if (pet.grump > 0 && ((int)(anim_ * 2) & 1)) m_.sprite(clampInt(cx - 3, 0, MW), clampInt(cy - 2, 0, MH), SPR_ANGRY);
    }
  }
  drawLitter(pet.d.droppings, pet.d.floorMess);
  // the exploring gift, bottom-left: wrapped (what's inside shows when it is tapped open: AN_GIFT)
  if (pet.d.giftOnFloor) m_.sprite(0, FLOOR - spriteH(SPR_GIFT), SPR_GIFT);
}

// The litter box (bottom right) is only out while there's poop in it waiting to be cleaned: a tray, every poop
// they've done since it was last cleaned (up to BOX_MAX) and the smell. Six make a tidy pile. Leave it longer and
// it's a tower, one on another, swaying more the taller it gets, and somebody plants a flag on the top at 10. Even one poop
// smells (2 wavy lines) and has a fly; more poop, more lines (up to 4) and more flies (up to 5). Floor mess sits in front of it, to the left.
void Game::drawLitter(int boxPoos, int floorPoos, bool box) {
  const bool st = (int)(anim_ * 2.5f) & 1;
  if (boxPoos > BOX_MAX) boxPoos = BOX_MAX;
  if (boxPoos >= 1 || box) {
    for (int x = BOX_X; x < BOX_X + BOX_W; x++) m_.set(x, FLOOR, SH_INK);                                  // the tray
    for (int y = FLOOR - 3; y < FLOOR; y++) { m_.set(BOX_X, y, SH_INK); m_.set(BOX_X + BOX_W - 1, y, SH_INK); }
    constexpr int PILE = 6;   // the first six sit in a tidy pile
    static const int8_t PX[PILE] = {1, 4, 7, 2, 6, 4}, PY[PILE] = {2, 2, 2, 4, 4, 6};   // three along the bottom, two on those, one on top
    static const int8_t LEAN[BOX_MAX - PILE] = {1, 0, -1, 0, 1, 0};               // then the tower: none of it quite straight
    int tx = BOX_X + 4, ty = FLOOR - 2;   // the one on top
    for (int i = 0; i < boxPoos; i++) {
      if (i < PILE) { tx = BOX_X + PX[i]; ty = FLOOR - PY[i]; }
      else { tx = BOX_X + 4 + LEAN[i - PILE] + (int)lroundf(sinf(anim_ * 1.7f) * (i - 5) * 0.3f); ty = FLOOR - 6 - 2 * (i - 5); }
      m_.sprite(tx, ty, SPR_POO);
    }
    const int top = boxPoos > 6 ? 6 + 2 * (boxPoos - 6) : boxPoos > 5 ? 6 : boxPoos > 3 ? 4 : 2;
    // The smell: 2 wavy lines for 1-2 poops, 3 for 3-4, 4 from 5 up.
    const int lines = boxPoos >= 5 ? 4 : boxPoos >= 3 ? 3 : boxPoos >= 1 ? 2 : 0;
    if (boxPoos > 6) {   // it comes off the sides of a tower (the top is taken)
      m_.sprite(BOX_X + 8, FLOOR - top + 1, st ? SPR_STINK1 : SPR_STINK2);
      m_.sprite(BOX_X, FLOOR - top - 1, st ? SPR_STINK2 : SPR_STINK1);
      m_.sprite(BOX_X, FLOOR - top / 2 - 3, st ? SPR_STINK1 : SPR_STINK2);
      m_.sprite(BOX_X + 8, FLOOR - top / 2 - 5, st ? SPR_STINK2 : SPR_STINK1);
    } else {
      static const int8_t LX[4] = {5, 1, 8, 4}, LY[4] = {5, 7, 7, 10};
      for (int k = 0; k < lines; k++) m_.sprite(BOX_X + LX[k], FLOOR - top - LY[k], (st ^ (k & 1)) ? SPR_STINK1 : SPR_STINK2);
    }
    // Flies (one dot each): 1 for 1-2 poops, 2 for 3-5, 3 for 6-8, 4 for 9-10, 5 from 11. Each has its own loop.
    const int flies = boxPoos >= 11 ? 5 : boxPoos >= 9 ? 4 : boxPoos >= 6 ? 3 : boxPoos >= 3 ? 2 : boxPoos >= 1 ? 1 : 0;
    for (int k = 0; k < flies; k++) {
      const float a = anim_ * (6.0f + k * 1.7f) + k * 2.3f;
      const float rx = 5.0f - (k % 3), ry = 3.0f + (k & 1);
      m_.set(BOX_X + 5 + (int)lroundf(cosf(a) * rx), FLOOR - 5 - top / 2 - (k % 3) + (int)lroundf(sinf(a * 1.3f) * ry), SH_INK);
    }
    if (boxPoos >= 10) {   // the flag: it flaps
      for (int y = ty - 4; y < ty; y++) m_.set(tx + 1, y, SH_INK);
      m_.set(tx + 2, ty - 4, SH_INK); m_.set(tx + 2, ty - 3, SH_INK); m_.set(tx + 3, st ? ty - 4 : ty - 3, SH_INK);
    }
  }
  for (int i = 0; i < floorPoos && i < FLOOR_MESS_SHOWN; i++) {
    const int x = BOX_X - FLOOR_MESS_STEP - i * FLOOR_MESS_STEP;
    m_.sprite(x, FLOOR - 1, SPR_POO);
    m_.sprite(x, FLOOR - 5, st ^ (i & 1) ? SPR_STINK1 : SPR_STINK2);
  }
}

// Three Zs float up from the sleeper's head, growing as they rise (z, Z, then a big Z), on a loop.
void Game::drawZzz(int cx, int cy, int w, uint8_t shade) {
  const bool right = cx + w + 6 <= MW;           // drift away from the nearer wall
  const int x0 = right ? cx + w - 3 : cx - 2, y0 = cy - 2;
  for (int i = 0; i < 3; i++) {
    float p = fmodf(anim_ * 0.45f + i / 3.0f, 1.0f);   // 0 = just appeared, 1 = gone
    const int sp = p < 0.33f ? SPR_ZSMALL : p < 0.66f ? SPR_ZZ : SPR_ZBIG;
    const int x = x0 + (right ? 1 : -1) * (int)(p * 7) - (right ? 0 : spriteW(sp));
    const int y = y0 - spriteH(sp) - (int)(p * 12) + (((int)(p * 12)) & 1);   // a little wobble on the way up
    if (y < -spriteH(sp)) continue;
    m_.sprite(clampInt(x, 0, MW - spriteW(sp)), y, sp, false, 0, 0, shade);
  }
}

// ---------------------------------------------------------------------------------------------
// out exploring: the walk
// ---------------------------------------------------------------------------------------------
// While they're out the LCD follows them: the fella walks to the right through the place this trip went to (the
// neighbourhood, the forest or the city: pet.d.exploring, a Place), and the place goes by behind them on a loop.
// A place is two strips (drawn in art/sprites.py): a far one in grey that moves slowly, and in front of it the near
// one, the ground included, that moves at their walking pace. Birds cross the sky everywhere; cars and vans drive
// past in the neighbourhood, blobs on bikes ride past in the city, and nothing drives in the forest.
// Everything here is worked out from the time into the walk (walkT_): there is no other state.
static constexpr float WALK_SPEED = 7.0f;     // their walking pace: dots a second (two dots a step)
static constexpr float WALK_FAR = 0.3f;       // the far strip moves this much slower
static constexpr int WALK_X = 6;              // where they walk: their left dot column
static constexpr int WALK_GROUND = MH - 1;    // the ground's row: they (and whatever drives past) stand on it
static constexpr int WALK_FAR_FOOT = 22;      // the far strip stands on this row (behind the near strip's street)
static constexpr int WALK_BIG_W = 22, WALK_BIG_H = 16;   // Big Blob and Big Ballboi are drawn shrunk into this (see drawWalkFella)

struct WalkPlace {
  uint8_t far, near;        // the two strips
  uint8_t traffic[2];       // what goes past (one of the two each time)
  float trafficSpeed;       // its own speed over the ground, dots a second (0 = no traffic here)
  float trafficEvery;       // seconds from one to the next
  float birdsEvery;         // seconds from one flight of birds to the next
};
static const WalkPlace kWalk[PLACE_COUNT] = {
  {SPR_EX_HOOD_FAR, SPR_EX_HOOD, {SPR_EX_CAR, SPR_EX_VAN}, 26.0f, 10.0f, 11.0f},    // (PLACE_NONE: never shown)
  {SPR_EX_HOOD_FAR, SPR_EX_HOOD, {SPR_EX_CAR, SPR_EX_VAN}, 26.0f, 10.0f, 11.0f},
  {SPR_EX_WOODS_FAR, SPR_EX_WOODS, {0, 0}, 0.0f, 0.0f, 6.0f},
  {SPR_EX_CITY_FAR, SPR_EX_CITY, {SPR_EX_RIDER, SPR_EX_RIDER2}, 15.0f, 11.0f, 13.0f},
};

// a strip of scenery, looping sideways: the LCD shows the MW columns of it that start at `off`, its top on row y
static void drawStrip(Matrix& m, int id, int off, int y) {
  const Sprite& sp = SPRITES[id];
  off %= sp.w;
  if (off < 0) off += sp.w;
  for (int x = 0; x < MW; x++) {
    const uint8_t* col = sp.px + (x + off) % sp.w;
    for (int r = 0; r < sp.h; r++) {
      const uint8_t v = col[r * sp.w];
      if (v) m.set(x, y + r, v == 5 ? (uint8_t)SH_BG : v == 4 ? (uint8_t)SH_MID : (uint8_t)SH_INK);
    }
  }
}
// a number that is different (and always the same) for every n: which way the next car comes, how high the birds fly
static uint32_t walkRoll(uint32_t n) { n = (n + 1) * 2654435761u; n ^= n >> 15; n *= 2246822519u; n ^= n >> 13; return n; }

// The fella on the walk, standing on row floorY - 1, facing right: drawn as at home, bobbing a dot with every step.
// Big Blob (36 dots across) and Big Ballboi (27) leave no room for a place to go by in a 40-dot world, so those two
// are shrunk into WALK_BIG_W x WALK_BIG_H and go their own way, as in JUMP: Big Blob jogs like jelly, Big Ballboi
// rolls (his shell turns with the distance, the hamster bobs).
void Game::drawWalkFella(int x, int floorY, bool blink, bool alt, float dist) {
  const Form f = form();
  const int art = lookSprite(f);
  if (f == F_AD_PUDDLE && !sickShade()) { drawPuddle((float)x, floorY, false, blink ? 1 : 0, 4.5f, false); return; }   // (it slides along: the goo trail behind is the walk's own)
  if (f == F_TN_SLOSH) {   // he rolls along: over and back with the distance, his liquid a beat behind (no bobbing: he has no feet)
    const float a = dist * (TAU_F / 12.0f);
    slosh::Look L; L.turn = 0.4f * sinf(a); L.q = 0.9f * sinf(a - 1.2f); L.lump = sloshLump();
    drawSloshLook(x, floorY - spriteH(art), blink ? 1 : 0, L);
    return;
  }
  if (f != F_BB_BLOBBERT && f != F_BB_BALLBOI) { drawBlob(x, floorY - spriteH(art), false, blink ? 1 : 0, alt); return; }
  const float k = fminf((float)WALK_BIG_W / spriteW(art), (float)WALK_BIG_H / spriteH(art));
  const int w = (int)lroundf(spriteW(art) * k), h = (int)lroundf(spriteH(art) * k);
  if (f == F_BB_BALLBOI) {
    const int d = w < h ? w : h;
    drawRollBall(x + d * 0.5f, floorY - d * 0.5f, d, dist / (d * 0.5f), alt ? -1 : 0);
    return;
  }
  drawSquish(x, floorY - h + (alt ? 1 : 0), art, w + (alt ? 1 : 0), h - (alt ? 1 : 0), false, sickShade());
}

void Game::drawWalk() {
  const WalkPlace& P = kWalk[pet.d.exploring < PLACE_COUNT ? (int)pet.d.exploring : (int)PLACE_HOOD];
  const float t = walkT_, dist = t * WALK_SPEED;
  const int off = (int)dist;

  // the sky: two clouds, hardly moving
  for (int c = 0; c < 2; c++) {
    const int span = MW + 24, cx = MW - ((int)(dist * 0.12f) + c * 37 + 9) % span;
    m_.sprite(cx, 1 + c * 5, SPR_Y_CLOUD, false, 0, 0, SH_MID);
  }
  drawStrip(m_, P.far, (int)(dist * WALK_FAR), WALK_FAR_FOOT - spriteH(P.far));
  // birds, two together, flapping across from the right (behind the houses and the trees)
  {
    const uint32_t n = (uint32_t)(t / P.birdsEvery), r = walkRoll(n);
    const float tb = t - n * P.birdsEvery - 1.0f;   // (a second's pause, then they come)
    const int flap = (int)(t * 6) & 1;
    for (int b = 0; b < 2 && tb > 0; b++) {
      const int bx = MW + b * 8 - (int)(tb * 13.0f), by = 1 + (int)(r % 6) + b * 2 + (int)lroundf(sinf(tb * 2.4f + b));
      if (bx > -6) m_.sprite(bx, by, (flap ^ b) ? SPR_Y_BIRD1 : SPR_Y_BIRD2);
    }
  }
  drawStrip(m_, P.near, off, 0);
  // the goo trail they leave: a drop every few dots of the way behind them
  for (int x = -2; x < WALK_X; x++) if ((x + off) % 9 == 0) m_.sprite(x, WALK_GROUND - spriteH(SPR_TRAIL), SPR_TRAIL);
  // traffic: now one way, now the other. Going their way it overtakes them slowly; coming at them it is soon past
  if (P.trafficSpeed > 0) {
    const uint32_t n = (uint32_t)(t / P.trafficEvery), r = walkRoll(n + 77);
    const float tt = t - n * P.trafficEvery - 1.0f;
    const int sp = P.traffic[(r >> 4) & 1], w = spriteW(sp);
    const bool oncoming = r & 1;
    const int vx = oncoming ? MW - (int)(tt * (P.trafficSpeed + WALK_SPEED)) : -w + (int)(tt * (P.trafficSpeed - WALK_SPEED));
    if (tt > 0 && vx > -w && vx < MW) m_.sprite(vx, WALK_GROUND - spriteH(sp), sp, oncoming);
  }

  // The fella goes on top. Their picture is an outline, so what is inside it has to cover the scenery too, and a
  // dot's gap is kept clear all round them: without it their outline runs into every wall and tree they pass.
  // They're drawn alone first; the unlit dots that can be reached from the edges of the LCD (4 ways, above the
  // ground row) are outside them, and everything else is the fella, outline and inside.
  static uint8_t back[MW * MH], outside[MW * MH];
  static int16_t todo[MW * MH];
  memcpy(back, m_.d, sizeof back);
  memset(m_.d, 0, sizeof back);
  drawWalkFella(WALK_X, WALK_GROUND, blinkT_ < 0, (off / 2) & 1, dist);
  memset(outside, 0, sizeof outside);
  int n = 0;
  auto reach = [&](int x, int y) { const int p = y * MW + x; if (!outside[p] && !m_.d[p]) { outside[p] = 1; todo[n++] = (int16_t)p; } };
  for (int x = 0; x < MW; x++) reach(x, 0);
  for (int y = 0; y < WALK_GROUND; y++) { reach(0, y); reach(MW - 1, y); }
  while (n) {
    const int p = todo[--n], x = p % MW, y = p / MW;
    if (x > 0) reach(x - 1, y);
    if (x < MW - 1) reach(x + 1, y);
    if (y > 0) reach(x, y - 1);
    if (y < WALK_GROUND - 1) reach(x, y + 1);
  }
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
    const int p = y * MW + x;
    if (y >= WALK_GROUND) { if (!m_.d[p]) m_.d[p] = back[p]; continue; }   // the ground stays under their feet
    if (!outside[p]) continue;                                           // the fella
    bool beside = false;
    for (int yy = y - 1; yy <= y + 1 && !beside; yy++) for (int xx = x - 1; xx <= x + 1; xx++)
      if (xx >= 0 && xx < MW && yy >= 0 && yy < WALK_GROUND && !outside[yy * MW + xx]) { beside = true; break; }
    if (!beside) m_.d[p] = back[p];
  }
}

void Game::drawMain(bool interactive) {
  if (form() != F_DROPPER && sv.hasBlob) updateBlobWalk();
  auto drawClock = [&](uint8_t shade) {   // the time in a cleared strip at the top
    char b[8];
    snprintf(b, sizeof b, "%02d:%02d", hour, minute);
    m_.rect(4, 0, 32, 9, 0);
    if (vcrClock()) {   // a night of wake-ups: surely the clock is wrong. It blinks 12:00, like a video recorder nobody set
      if ((int)(anim_ * 2) & 1) return;
      snprintf(b, sizeof b, "12:00");
    }
    m_.textCenter(1, b, shade);
  };
  if (lightOff()) {   // lights out: a dark LCD, only the Zs
    if (pet.sleeping && sv.hasBlob) {   // the Zs drift up from where they're sleeping
      const int idle = lookSprite(form());
      drawZzz((int)blobX_, FLOOR - spriteH(idle), spriteW(idle), SH_FAINT);   // (shade 0 would read as an unlit dot)
    }
    if (clockShowT_ > 0) drawClock(SH_FAINT);   // a tap in the dark shows the time too (light dots on the dark LCD, over the Zs)
  } else {
    if (pet.d.exploring && sv.hasBlob && form() != F_DROPPER) drawWalk();   // they're out: the LCD goes with them
    else drawScene(true);
    if (clockShowT_ > 0) drawClock(SH_INK);
    else if (msgT_ > 0) {
      m_.rect(0, 0, MW, 6, 0);
      m_.smallCenter(0, msg_);
    } else if (longMsg_) {   // in from the right, out at the left, once (18 dots a second: about 4 letters)
      const int x = MW - (int)(longT_ * 18.0f);
      if (x + Matrix::smallWidth(longMsg_) < 0) longMsg_ = nullptr;
      else { m_.rect(0, 0, MW, 6, 0); m_.small(x, 0, longMsg_); }
    }
  }
  if (interactive) mainInput();
}

void Game::mainInput() {
  int ic;
  if (iconTapped(ic)) { doIcon(ic); return; }
  int dx, dy;
  if (in.longPress && inMatrix(in.px, in.py, dx, dy)) { openSettings(); return; }
  if (sv.hasBlob && form() == F_DROPPER) {   // push the dropper (anywhere on the LCD): out comes the Lil Blob
    if (in.tap && inMatrix(in.px, in.py, dx, dy)) { squeezeOut(); sound(SND_POOF); }
    return;
  }
  if (!in.tap || !inMatrix(in.px, in.py, dx, dy)) return;
  if (lightOff()) { clockShowT_ = 3.0f; sound(SND_TAP); return; }   // in the dark nothing can be touched, but a tap still shows the time
  // Everything on the floor is small next to a finger, so the tap goes to the nearest thing within reach
  // (TOUCH_REACH dots of its outline), not only to a dead-on hit.
  auto dist = [&](int x, int y, int w, int h) {   // dots from the tap to a rectangle (0 = inside)
    const int ex = dx < x ? x - dx : dx >= x + w ? dx - (x + w - 1) : 0;
    const int ey = dy < y ? y - dy : dy >= y + h ? dy - (y + h - 1) : 0;
    return ex > ey ? ex : ey;
  };
  enum { T_NONE, T_GIFT, T_BOX, T_BLOB };
  int best = T_NONE, bestD = TOUCH_REACH + 1, bestC = 1 << 20;
  // nearest outline wins; when two overlap (a wide fella over a gift) the one whose middle is nearer wins
  auto consider = [&](int kind, int x, int y, int w, int h) {
    const int d = dist(x, y, w, h), cdx = 2 * dx - (2 * x + w - 1), cdy = 2 * dy - (2 * y + h - 1), c = cdx * cdx + cdy * cdy;
    if (d < bestD || (d == bestD && c < bestC)) { bestD = d; bestC = c; best = kind; }
  };
  const bool hasPet = sv.hasBlob && form() != F_DROPPER;
  const bool home = !(hasPet && pet.d.exploring);   // (out exploring the LCD shows their walk, not the room: nothing in the room can be tapped)
  if (home && pet.d.giftOnFloor) consider(T_GIFT, 0, FLOOR - spriteH(SPR_GIFT), spriteW(SPR_GIFT), spriteH(SPR_GIFT) + 1);
  if (hasPet && home && !pet.sleeping) {
    const int idle = lookSprite(form());
    const int h = spriteH(idle);
    consider(T_BLOB, (int)blobX_, FLOOR + 1 - h, spriteW(idle), h);
  }
  if (hasPet && home) {
    const int boxH = pet.d.droppings > 6 ? 10 + 2 * (pet.d.droppings - 6) : 10;   // (a tower of it is taller)
    if (pet.d.droppings) consider(T_BOX, BOX_X, FLOOR + 1 - boxH, BOX_W, boxH);   // the litter box: tap it to clean up
    for (int i = 0; i < pet.d.floorMess && i < FLOOR_MESS_SHOWN; i++) consider(T_BOX, BOX_X - FLOOR_MESS_STEP - i * FLOOR_MESS_STEP, FLOOR - 2, 3, 3);   // mess in front
  }
  switch (best) {
    case T_GIFT: {   // their gift, for you: it opens (it is yours from the tap: nothing that cuts the opening short loses it)
      const int kind = pet.d.giftOnFloor;
      pet.takeGift(); pet.petIt(5); sound(SND_BOING); startAnim(AN_GIFT, GIFT_SECS, kind);
      return;
    }
    case T_BOX: doIcon(IC_LITTER); return;   // tap the litter box to clean it
    case T_BLOB:
      // one pet a heart: no more until it has floated up. Past this hour's petting they've had enough: a shake of the head
      if (petCd_ <= 0) {
        if (pet.petOnce()) { petCd_ = PET_SECS; sound(petSound(form())); startAnim(AN_PET, PET_SECS); }
        else { petCd_ = 1.6f; sound(SND_NOPE); startAnim(AN_REFUSE, 1.6f); }
      }
      return;
  }
  clockShowT_ = 3.0f;   // empty spot: show the time
  sound(SND_TAP);
}

// ---------------------------------------------------------------------------------------------
// feeding, and the Play menu
// ---------------------------------------------------------------------------------------------
// Feed: a meal, every time (no menu)
void Game::feedMeal() {
  selIcon_ = IC_FEED;
  if (pet.sleeping && pet.d.hunger < 40) pet.wakeGently();       // they wake for a meal (and doze off again after)
  if (!pet.canFeed()) { startAnim(AN_REFUSE, 1.6f); return; }
  bool over = false;
  pet.feed(FOOD_KIBBLE, over);
  sound(SND_SCOOP);   // the food is served
  sv.lifeFed++;
  startAnim(AN_EAT_MEAL, eatSecs());
}

// The Play menu: four games in big cells (small letters). A Big Blorbus has ORBIT (catch the planets) where MOVE is.
//   MOVE | JUMP
//   YEET | POP
void Game::screenMenu() {
  const bool big = stageOfForm(form()) == 4;
  const char* const play[4] = {big ? "ORBIT" : "MOVE", "JUMP", "YEET", "POP"};
  static const int8_t CX[4] = {10, 30, 10, 30}, CY[4] = {4, 4, 18, 18};   // the middle of each cell, the text's top
  int dx, dy;
  auto cellAt = [&](int x, int y) { return (y < 14 ? 0 : 2) + (x < 20 ? 0 : 1); };
  const int hover = in.down && inMatrix(in.px, in.py, dx, dy) ? cellAt(dx, dy) : -1;
  for (int x = 1; x < MW; x += 2) m_.set(x, 13, SH_MID);
  for (int y = 1; y < MH; y += 2) m_.set(20, y, SH_MID);
  for (int i = 0; i < 4; i++) {
    const int w = Matrix::smallWidth(play[i]);
    m_.small(CX[i] - w / 2, CY[i], play[i]);
    if (i == hover) m_.rect(CX[i] - w / 2, CY[i] + 6, w, 1, SH_INK);   // pressed: underlined
  }
  if (scrT_ > 15) { setScreen(S_MAIN); return; }
  int ic;
  if (iconTapped(ic)) { doIcon(ic); return; }
  if (!in.tap || !inMatrix(in.px, in.py, dx, dy)) return;
  sound(SND_TAP);
  switch (cellAt(dx, dy)) {
    case 0:
      if (big) { memset(&orb_, 0, sizeof orb_); setScreen(S_ORBIT); }   // Big Blorbus: ORBIT CATCH
      else { memset(&dg_, 0, sizeof dg_); setScreen(S_DODGE); }         // MOVE is Dodge's name on screen
      break;
    case 1: memset(&jp_, 0, sizeof jp_); setScreen(S_JUMP); break;
    case 2: startYeet(); break;
    default: startPop(); break;                                      // POP: the bubble shooter (pop.cpp)
  }
  selIcon_ = IC_PLAY;
}

// ---------------------------------------------------------------------------------------------
// animations
// ---------------------------------------------------------------------------------------------
// A sprite stretched (or squashed) to w x h dots, nearest-neighbour: the body flowing toward the food.
void Game::drawSquish(int x, int y, int id, int w, int h, bool flip, uint8_t sick) {
  const Sprite& sp = SPRITES[id];
  int8_t rmin[32], rmax[32], cmin[40], cmax[40];   // (sick: the body's spans, for the speckle, as in Matrix::sprite)
  const bool spans = sick && sp.w <= 40 && sp.h <= 32;
  if (spans) {
    for (int r = 0; r < sp.h; r++) { rmin[r] = 127; rmax[r] = -1; }
    for (int c = 0; c < sp.w; c++) { cmin[c] = 127; cmax[c] = -1; }
    for (int r = 0; r < sp.h; r++) for (int c = 0; c < sp.w; c++) if (sp.px[r * sp.w + c]) {
      if (c < rmin[r]) rmin[r] = (int8_t)c;
      if (c > rmax[r]) rmax[r] = (int8_t)c;
      if (r < cmin[c]) cmin[c] = (int8_t)r;
      if (r > cmax[c]) cmax[c] = (int8_t)r;
    }
  }
  // Big Blob is an outline, two eyes and a shine: he's scaled by his shape (shapeScale), so his outline is whole and
  // even at any size. (Below, squeezed against a wall or shrunk for the games, it came out lopsided, doubled up on
  // one side and thin on the other, with a flat double lid when he was stretched taller.)
  static uint8_t shp[SHAPE_MAX * SHAPE_MAX];
  int8_t srmin[SHAPE_MAX], srmax[SHAPE_MAX], scmin[SHAPE_MAX], scmax[SHAPE_MAX];   // (sick: his spans at this size)
  const bool byShape = id == SPR_BB_BLOBBERT && (w != sp.w || h != sp.h) && w >= 1 && h >= 1 && w <= SHAPE_MAX && h <= SHAPE_MAX;
  if (byShape) {
    shapeScale(id, w, h, shp);
    if (spans) {
      for (int r = 0; r < h; r++) { srmin[r] = 127; srmax[r] = -1; }
      for (int c = 0; c < w; c++) { scmin[c] = 127; scmax[c] = -1; }
      for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) if (shp[r * w + c]) {
        if (c < srmin[r]) srmin[r] = (int8_t)c;
        if (c > srmax[r]) srmax[r] = (int8_t)c;
        if (r < scmin[c]) scmin[c] = (int8_t)r;
        if (r > scmax[c]) scmax[c] = (int8_t)r;
      }
    }
  }
  for (int dy = 0; dy < h; dy++)
    for (int dx = 0; dx < w; dx++) {
      // (end points map to end points, so squashing never drops the bottom row of the outline)
      const int mx = flip ? w - 1 - dx : dx;
      const int sx = w > 1 ? mx * (sp.w - 1) / (w - 1) : 0, sy = h > 1 ? dy * (sp.h - 1) / (h - 1) : 0;
      // Drawn smaller than it is, each dot stands for a little block of the picture: it's lit if any dot of the block
      // is (grey only if grey is all there is). Taking one dot of the block dropped the rest: squashed against a
      // wall, Big Blobbert's outline came out with gaps.
      uint8_t v = byShape ? (shp[dy * w + mx] == 4 ? 4 : shp[dy * w + mx] ? 1 : 0) : sp.px[sy * sp.w + sx];
      if (!byShape && v != 1 && (w < sp.w || h < sp.h)) {
        const int ax = w < sp.w ? mx * sp.w / w : sx, bx = w < sp.w ? (mx + 1) * sp.w / w : sx + 1;   // (blocks side by side, none shared: nothing is drawn twice as thick)
        const int ay = h < sp.h ? dy * sp.h / h : sy, by = h < sp.h ? (dy + 1) * sp.h / h : sy + 1;
        for (int yy = ay; yy < by && yy < sp.h && v != 1; yy++) for (int xx = ax; xx < bx && xx < sp.w; xx++) {
          const uint8_t q = sp.px[yy * sp.w + xx];
          if (q && q != 4) { v = 1; break; }
          if (q == 4 && !v) v = 4;
        }
      }
      if (v) { m_.set(x + dx, y + dy, v == 4 ? SH_MID : SH_INK); continue; }
      if (!spans || ((x + dx + y + dy) & 1)) continue;
      const bool inner = byShape ? mx > srmin[dy] && mx < srmax[dy] && dy > scmin[mx] && dy < scmax[mx]
                                 : sx > rmin[sy] && sx < rmax[sy] && sy > cmin[sx] && sy < cmax[sx];
      if (inner && m_.speckleAt(sx, sy)) m_.set(x + dx, y + dy, sick);
    }
}

// A sprite with extra dots let into it: `ew` columns in its side (between the face and the edge the food is on) and
// `eh` rows in its belly (under the eyes). The face keeps its shape and the outline stays one dot thick, so a body
// can reach out, or swell round a meal, without the eyes stretching (drawSquish scales everything).
void Game::drawBelly(int x, int y, int id, int ew, int eh, bool flip) {
  const Sprite& sp = SPRITES[id];
  int eyeR = sp.h / 2;
  for (int r = 0; r < sp.h; r++) for (int c = 0; c < sp.w; c++) if (sp.px[r * sp.w + c] == 2) eyeR = r;
  const int splitR = eyeR + 1 < sp.h - 1 ? eyeR + 1 : sp.h - 2, splitC = sp.w - 3;
  const int W2 = sp.w + ew, H2 = sp.h + eh;
  for (int dy = 0; dy < H2; dy++)
    for (int dx = 0; dx < W2; dx++) {
      const int mx = flip ? W2 - 1 - dx : dx;
      const int sx = mx <= splitC ? mx : mx <= splitC + ew ? splitC : mx - ew;
      const int sy = dy <= splitR ? dy : dy <= splitR + eh ? splitR : dy - eh;
      const uint8_t v = sp.px[sy * sp.w + sx];
      if (v) m_.set(x + dx, y + dy, v == 4 ? SH_MID : SH_INK);
    }
}

// The Lil Blob eats by absorbing, in one unbroken shot (no zoom, no cuts): the food lands on the floor, they wobble
// over to it, a side of the body flows out over the food and closes round it, the rest of the body follows and
// swells into a belly with the meal inside, under the eyes. There it dissolves dot by dot while the belly gurgles,
// and they shrink back to their own size, content. The food never jumps: it stays where it landed, lifting a
// little as the belly forms round it.
void Game::drawAbsorb(float t) {
  const int idle = lookSprite(form());
  const int bw = spriteW(idle), bh = spriteH(idle), by = FLOOR - bh;
  const int food = an_ == AN_EAT_SNACK ? SPR_SNACK : SPR_MEAL;
  const Sprite& fs = SPRITES[food];
  const int fw = fs.w, fh = fs.h, fy = FLOOR - fh;
  // The food lands on the roomier side. If it lands close by, they hop back in surprise first, so there's a walk.
  // (From where they stood when it began, not blobX_: that is moved to where they end up before the last frame is
  // drawn, and laying the scene out again from there put the food, and them, on the other side for a frame.)
  const int startX = clampInt(eatFromX_, 0, MW - bw);
  const bool right = startX + bw / 2 < MW / 2;          // food on the right, so they walk right
  const int fx0 = right ? MW - fw - 3 : 3;               // (room on its far side for the body to close round it)
  constexpr int GAP = 3;                                 // dots between them and the food when they stop
  const int stopX = right ? fx0 - GAP - bw : fx0 + fw + GAP;
  const int backX = right ? 1 : MW - bw - 1;             // where a startled hop back takes them
  const bool hopBack = abs(stopX - startX) < 10;
  const int walkFrom = hopBack ? backX : startX;
  // the belly: wide enough for the food with a dot to spare each side, tall enough to hold it under the eyes
  const int bellyW = (fw + 4 > bw ? fw + 4 - bw : 0), bellyH = fh;        // extra columns / rows at its fullest
  const int reachW = GAP + fw + 2;                                          // extra columns when it has flowed right over the food
  const int endX = right ? fx0 + fw + 2 - bw : fx0 - 2;                     // where they end up: round where the food was
  constexpr float T_HOP = 0.5f, T_WALK = 2.0f, T_REACH = 2.35f, T_ENGULF = 2.75f, T_PULL = 3.35f, T_DONE = 5.3f;
  auto ease = [](float k) { k = k < 0 ? 0 : k > 1 ? 1 : k; return k * k * (3 - 2 * k); };
  if (t < T_WALK) {
    if (t < T_HOP && hopBack) {      // boing: a startled hop back, away from the food
      const float k = t / T_HOP;
      drawBlob(startX + (int)((backX - startX) * k), by - (int)(4 * sinf(k * PI_F)), right, 0, true);
      if (t < 0.3f) m_.small(clampInt(startX + bw / 2 - 1, 0, MW - 3), clampInt(by - 9, 0, MH), "!");
    } else {                         // a slow wobble over, a dot at a time
      const float k = (t - (hopBack ? T_HOP : 0)) / (T_WALK - (hopBack ? T_HOP : 0));
      drawBlob(walkFrom + (int)((stopX - walkFrom) * k), by - (((int)(t * 5)) & 1), !right, 0, ((int)(t * 5)) & 1);
    }
    m_.sprite(fx0, fy - (t < 0.25f ? (int)((0.25f - t) * 40) : 0), food);   // it drops in
    return;
  }
  if (t >= T_DONE) {                 // full and content, eyes shut, where the food was
    drawBlob(endX, by, !right, 1, false);
    if (t < T_DONE + 0.6f && ((int)(t * 6) & 1)) m_.sprite(clampInt(right ? endX - 3 : endX + bw, 0, MW - 3), clampInt(by - 3, 0, MH), SPR_SPARK);
    blobX_ = blobTx_ = (float)endX; faceLeft_ = !right;   // they stay where they ate
    return;
  }
  // from here to T_DONE the body is drawn with drawBelly: ew extra columns, eh extra rows
  int ew = 0, eh = 0, lift = 0;
  bool nearFixed = false;            // which side stays put: the far one while reaching, the food's side after that
  float d = -1;                      // digesting: 0 -> 1
  if (t < T_REACH) ew = (int)lroundf(GAP * ease((t - T_WALK) / (T_REACH - T_WALK)));               // a side of the body reaches the food
  else if (t < T_ENGULF) {                                                                             // ...flows over it and closes round it
    const float k = ease((t - T_REACH) / (T_ENGULF - T_REACH));
    ew = GAP + (int)lroundf((reachW - GAP) * k); eh = (int)lroundf(k);
  } else if (t < T_PULL) {                                                                             // the rest of the body follows: a belly, the food in it
    const float k = ease((t - T_ENGULF) / (T_PULL - T_ENGULF));
    ew = reachW + (int)lroundf((bellyW - reachW) * k); eh = 1 + (int)lroundf((bellyH - 1) * k);
    lift = (int)lroundf(2 * k); nearFixed = true;
  } else {                                                                                             // digesting
    d = (t - T_PULL) / (T_DONE - T_PULL);
    const float shrink = d < 0.72f ? 0.0f : ease((d - 0.72f) / 0.28f);                              // back to their own size once it's gone
    ew = (int)lroundf(bellyW * (1 - shrink)); eh = (int)lroundf(bellyH * (1 - shrink));
    lift = 2; nearFixed = true;
  }
  const bool gurgle = d >= 0 && d < 0.72f && ((int)(t * 5) & 1);   // the belly gurgles: a dot wider each side and a dot flatter, and back
  if (gurgle) { ew += 2; eh -= 1; }
  const int W2 = bw + ew, H2 = bh + eh;
  int bx;
  if (nearFixed) bx = right ? fx0 + fw + 2 - W2 : fx0 - 2;
  else bx = right ? stopX : stopX + bw - W2;
  if (gurgle) bx += right ? 1 : -1;
  drawBelly(bx, FLOOR - H2, idle, ew, eh, !right);
  // the food: whole until it's in the belly, then it goes soft and dissolves, each dot in its own time
  for (int r = 0; r < fh; r++) for (int c = 0; c < fw; c++) {
    if (!fs.px[r * fw + c]) continue;
    uint8_t sh = SH_INK;
    if (d >= 0) {
      uint32_t hx = (uint32_t)(r * fw + c + 1) * 0x9E3779B1u; hx ^= hx >> 15; hx *= 0x85EBCA6Bu; hx ^= hx >> 13;   // scrambled, so the bits left over never line up into shapes
      const float gone = 0.12f + (hx & 15) / 16.0f * 0.45f;   // when this dot starts to go
      if (d >= gone + 0.1f) continue;
      if (d >= gone) sh = SH_MID;
    }
    m_.set(fx0 + c, fy - lift + r, sh);
  }
  if (d > 0.2f && d < 0.8f) for (int i = 0; i < 2; i++) {   // little bubbles rise off them as it goes down
    const float a = fmodf((d - 0.2f) * 3.0f + i * 0.5f, 1.0f);
    m_.set(bx + W2 / 2 + (i ? 3 : -2) + (((int)(a * 6)) & 1), FLOOR - H2 - 1 - (int)(a * 5), SH_MID);
  }
  if (t - dt < T_ENGULF && t >= T_ENGULF) sound(SND_GULP);
  if (d >= 0.3f && (t - dt - T_PULL) / (T_DONE - T_PULL) < 0.3f) sound(SND_BUBBLE);
}

// The topmost lit row of a sprite across columns c0..c1 (either way round, so a look drawn flipped is covered too);
// h if none of those columns has anything in it.
static int spriteTop(int id, int c0, int c1) {
  const Sprite& sp = SPRITES[id];
  int top = sp.h;
  for (int c = c0; c <= c1; c++)
    for (int k = 0; k < 2; k++) {
      const int cc = k ? sp.w - 1 - c : c;
      if (cc < 0 || cc >= sp.w) continue;
      for (int r = 0; r < top; r++) if (sp.px[r * sp.w + cc]) { top = r; break; }
    }
  return top;
}

// The petting heart: a full heart with a one-dot blank rim cut round it, so it reads over anything it crosses.
// (Woken in the night it is the broken one, SPR_HEART_B.)
static void drawPetHeart(Matrix& m, int x, int y, int id = SPR_HEART) {
  const Sprite& sp = SPRITES[id];
  auto on = [&](int c, int r) { return c >= 0 && r >= 0 && c < sp.w && r < sp.h && sp.px[r * sp.w + c]; };
  for (int r = -1; r <= sp.h; r++)
    for (int c = -1; c <= sp.w; c++) {
      if (on(c, r)) continue;
      bool near = false;
      for (int dy = -1; dy <= 1 && !near; dy++) for (int dx = -1; dx <= 1; dx++) if (on(c + dx, r + dy)) { near = true; break; }
      if (near) m.set(x + c, y + r, SH_BG);
    }
  m.sprite(x, y, id);
}

// Toasty's medicine (see KNIFE_IN above sickLook). The face in front is what he looked like (sick, eyes half shut);
// behind it is what he is now: well, or, if this dose leaves another sickness to cure, the next sick face.
void Game::drawToastyMeds(float t) {
  const Sprite& sp = SPRITES[SPR_TN_TOASTY];
  const int id = SPR_TN_TOASTY, w = sp.w, h = sp.h, kw = spriteW(SPR_KNIFE), kh = spriteH(SPR_KNIFE);
  const int cx = clampInt((int)blobX_, 1, MW - kw + 1), cy = FLOOR - h;   // where he stands (room for the handle on his right)
  blobX_ = blobTx_ = (float)cx; faceLeft_ = false;
  const bool frontSick = anArg_ >= 0 || pet.sick();   // (anArg_ -1: the debug page's dose, and he wasn't sick)
  auto once = [&](float at) { return t >= at && t - dt < at; };

  // the knife (its edge is its bottom row): over his head; resting on it; two rows off the floor; on the floor
  const int ky0 = -kh, kyOver = cy - 1 - kh, kyOn = cy - kh, kySawn = FLOOR - 1 - kh, kyFloor = FLOOR - kh + 1;
  int ky = ky0, kdx = 0;
  if (t < KNIFE_IN) { const float e = 1.0f - t / KNIFE_IN; ky = ky0 + (int)lroundf((kyOver - ky0) * (1.0f - e * e)); }
  else if (t < KNIFE_STRIKE) ky = kyOver;
  else if (t < KNIFE_HIT) ky = kyOver + (int)lroundf((kyOn - kyOver) * (t - KNIFE_STRIKE) / (KNIFE_HIT - KNIFE_STRIKE));
  else if (t < KNIFE_SAW) ky = kyOn - (t < KNIFE_HIT + 0.08f ? 1 : 0);   // it knocks against him (a recoil), then sits on him
  else if (t < KNIFE_THROUGH) {   // sawing: each stroke pushes it along (to the left) and a little deeper; drawn back, it holds
    const float u = (t - KNIFE_SAW) / KNIFE_STROKE, f = u - (int)u, push = f < 0.6f ? f / 0.6f : 1.0f;
    ky = kyOn + (int)lroundf((kySawn - kyOn) * ((int)u + push) / KNIFE_STROKES);
    kdx = -(int)lroundf(2.0f * (f < 0.6f ? push : 1.0f - (f - 0.6f) / 0.4f));
  }
  else if (t < KNIFE_FLOOR) ky = kySawn + (int)lroundf((kyFloor - kySawn) * (t - KNIFE_THROUGH) / (KNIFE_FLOOR - KNIFE_THROUGH));   // through
  else if (t < KNIFE_UP) ky = kyFloor;
  else if (t < KNIFE_GONE) { const float e = (t - KNIFE_UP) / (KNIFE_GONE - KNIFE_UP); ky = kyFloor + (int)lroundf((ky0 - kyFloor) * e * e); }
  if (once(KNIFE_STRIKE)) sound(SND_WHOOSH);
  if (once(KNIFE_HIT)) sound(SND_BOUNCE);   // the knock
  for (int i = 0; i < KNIFE_STROKES; i++) if (once(KNIFE_SAW + i * KNIFE_STROKE)) sound(SND_SCRATCH);   // each stroke of the saw
  if (once(KNIFE_FLOOR)) sound(SND_BOUNCE);   // through, onto the floor

  if (t < KNIFE_TIP0) {
    // whole: the knife goes in behind his face, so only its point and its handle stick out of him
    if (ky > ky0) m_.sprite(cx - 1 + kdx, ky, SPR_KNIFE);
    int sx = cx;   // (where drawBlob's shiver puts him this frame)
    if (sickLook() > 0.5f && ((int)(anim_ * 9) % 7) == 0) sx += ((int)(anim_ * 18) & 1) ? 1 : -1;
    for (int r = 0; r < h; r++) {
      int a = w, b = -1;
      for (int c = 0; c < w; c++) if (sp.px[r * w + c]) { if (c < a) a = c; b = c; }
      for (int c = a; c <= b; c++) m_.set(sx + c, cy + r, 0);
    }
    drawBlob(cx, cy, false, 0, false);   // (sickLook: sick, eyes half shut, the shiver)
    if (t > KNIFE_IN && t < KNIFE_STRIKE && ((int)(t * 10) & 1)) m_.sprite(cx - 2, ky - 1, SPR_SPARK);   // the glint on its point
  } else {
    // behind: his own face (or the next sickness). The thud makes him jump a dot; well again, two little hops for joy
    const float jolt = t - KNIFE_LAND, hop = t - (KNIFE_D1 + 0.2f);
    int by = cy;
    if (jolt >= 0 && jolt < 0.12f) by = cy - 1;
    else if (!pet.sick() && hop > 0 && hop < 1.0f && fmodf(hop, 0.5f) < 0.3f) by = cy - (int)lroundf(sinf(fmodf(hop, 0.5f) / 0.3f * PI_F) * 2);
    drawBlob(cx, by, false, t < KNIFE_LAND + 0.5f ? 1 : 0, false);   // (eyes shut till the old face is down, then open)

    // the old face: teeters (leans out, rocks back, twice), falls forward faster and faster, its top coming down and
    // its bottom edge forward, lands flat in front of him with a bounce, and lies there
    int hs = h, bot = cy + h - 1;
    if (t < KNIFE_FALL) {
      const float k = (t - KNIFE_TIP0) / (KNIFE_FALL - KNIFE_TIP0);
      hs = h - (fabsf(sinf(k * 2.0f * PI_F)) * (1.0f - 0.5f * k) > 0.45f ? 1 : 0);
    } else if (t < KNIFE_LAND) {
      const float k = (t - KNIFE_FALL) / (KNIFE_LAND - KNIFE_FALL), a = k * k * PI_F * 0.5f;
      hs = clampInt((int)lroundf(h * cosf(a)), 3, h);
      bot = cy + h - 1 + (a > PI_F * 0.25f ? 1 : 0);
    } else {
      const float b = t - KNIFE_LAND;
      hs = 3 + (b < 0.25f && sinf(b / 0.25f * PI_F) > 0.5f ? 1 : 0);
      bot = cy + h;
    }
    // ...then it slowly dissolves: dot by dot each goes grey, then is gone, and some drift up as motes as they go
    const float g = clampFloat((t - KNIFE_D0) / (KNIFE_D1 - KNIFE_D0), 0, 1);
    if (g < 1) {
      const int top = bot - hs + 1;
      static uint8_t* const s = bigNew<uint8_t>(SHAPE_MAX * SHAPE_MAX);
      shapeScale(id, w, hs, s);   // (at his own height, the picture exactly)
      const bool flat = hs <= 4;   // lying down: just its edges and the speckle (a face squashed that flat is a black bar)
      for (int r = 0; r < hs; r++) {
        int a = w, b = -1;
        for (int c = 0; c < w; c++) if (s[r * w + c]) { if (c < a) a = c; b = c; }
        for (int c = a; c <= b; c++) {
          const int x = cx + c, y = top + r;
          uint32_t q = (uint32_t)(x * 73 + y * 151 + 11) * 0x9E3779B1u; q ^= q >> 15;
          const float th = (q & 255) / 256.0f * 0.55f;   // when this dot starts to go
          if (g >= th + 0.25f) {
            const float m = (g - th - 0.25f) / 0.2f;
            if ((q >> 8) % 3 == 0 && m < 1) m_.set(x, y - 1 - (int)(m * 3), m < 0.5f ? SH_MID : SH_FAINT);   // a mote
            continue;
          }
          const uint8_t v = flat && (s[r * w + c] == 2 || s[r * w + c] == 3) ? 0 : s[r * w + c];
          const bool spot = frontSick && !((x + y) & 1);   // the sick speckle (and dark spots on his grey crust)
          uint8_t sh = v == 4 ? (spot ? SH_INK : SH_MID) : v ? SH_INK : spot ? SH_MID : 0;   // (blank: it covers him)
          if (g > th && sh) sh = sh == SH_INK ? SH_MID : SH_FAINT;   // going
          m_.set(x, y, sh);
        }
        for (int c = a; c <= b; c++)   // its eyes, half shut when sick (as Matrix::sprite draws them: a dot longer)
          if (s[r * w + c] == 2 && frontSick && !flat && c + 1 <= b && s[r * w + c + 1] != 2) m_.set(cx + c + 1, top + r, SH_INK);
      }
    }
    // the landing kicks up a puff of dust either side
    const float b = t - KNIFE_LAND;
    if (b >= 0 && b < 0.45f)
      for (int i = 0; i < 3; i++) {
        const float k = b / 0.45f;
        const int out = (int)lroundf(k * (2.0f + i * 1.5f)), up = (int)lroundf(sinf(k * PI_F) * (1 + (i & 1)));
        const uint8_t sh = k < 0.6f ? SH_MID : SH_FAINT;
        m_.set(cx + 1 - out, FLOOR - up, sh);
        m_.set(cx + w - 2 + out, FLOOR - up, sh);
      }
  }
  if (once(KNIFE_LAND)) sound(SND_SPLAT);   // the thud
  if (once(KNIFE_D0)) sound(SND_MELT);      // dissolving
  // the sparkle: it's gone (to the end for a cure; a moment of it when there's another sickness behind)
  const float s0 = KNIFE_D1 - 0.2f;
  if (once(s0)) sound(SND_SPARKLE);
  if (t > s0 && (anArg_ <= 0 || t < s0 + 0.6f) && ((int)(t * 6) & 1)) {
    m_.sprite(clampInt(cx + w, 0, MW - 3), clampInt(cy - 3, 0, MH), SPR_SPARK);
    if (anArg_ <= 0 && t > s0 + 0.3f) m_.sprite(clampInt(cx - 3, 0, MW - 3), clampInt(cy + h / 2 - 1, 0, MH), SPR_SPARK);
  }
}

// The scene's last frame is still in m_: try the fella standing on the floor at every x, facing either way, as home
// will draw them, and keep the place their dots fit best (a dot where the scene has one of the same shade counts
// most; where it has nothing, it counts against). Props in the scene can't fool it much: they would have to match
// the fella's own outline. If nothing fits well enough (the scene ends with them somewhere home can't draw them),
// blobX_ stays as the scene left it.
static uint8_t sceneBuf[MW * MH];   // a whole scene's dots: the box trips draw into it, then pickUpFromScene keeps the last frame in it
void Game::pickUpFromScene() {
  const int idle = lookSprite(form());
  const int w = spriteW(idle), cy = FLOOR - spriteH(idle), n = MW * (m_.h < MH ? m_.h : MH);
  uint8_t* const last = sceneBuf;
  memcpy(last, m_.d, n);
  const int sickKeep = m_.sickKeep;
  m_.sickKeep = 0;   // (the scenes draw them without the sickly speckle: with it, a sick fella's dots never fitted and they jumped back)
  int best = -(1 << 30), bestX = (int)blobX_, need = 0;
  bool bestFlip = faceLeft_;
  // (the scenes' floor isn't always home's: some stand them a row or two lower or higher, so those heights are tried
  // too; home can only draw them on its own floor, a dot's drop or hop at most)
  static constexpr int8_t DYS[] = {0, 1, -1, 2, -2};
  for (const int dy : DYS)
    for (int flip = 0; flip < 2; flip++)
      for (int x = -w / 2; x <= MW - w + w / 2; x++) {
        m_.clear();
        drawBlob(x, cy + dy, flip, 0, false);
        int s = 0, lit = 0;
        for (int i = 0; i < n; i++) {
          if (!m_.d[i]) continue;
          lit++;
          s += last[i] == m_.d[i] ? 3 : last[i] ? 1 : -3;
        }
        // (ties: the nearer to where they were)
        if (s > best || (s == best && abs(x - (int)blobX_) < abs(bestX - (int)blobX_))) { best = s; bestX = x; bestFlip = flip; need = lit * 2; }
      }
  memcpy(m_.d, last, n);
  m_.sickKeep = sickKeep;
  if (best < need) return;   // (under two-thirds of their dots in place: that's not them)
  blobX_ = blobTx_ = (float)bestX; faceLeft_ = bestFlip; stepPhase_ = 0; slideV_ = 0;
}

void Game::screenAnim() {
  anT_ += dt;
  const float t = anT_;
  const int idle = lookSprite(form());
  const int w = spriteW(idle), h = spriteH(idle);
  const int cy = FLOOR - h;
  // (a routine that draws the whole scene itself, fella and all: a look's own meal, its own trip to the box)
  const bool wholeScene = ((an_ == AN_EAT_MEAL || an_ == AN_EAT_SNACK || an_ == AN_EAT_DIET) && !absorbsFood() && eatRoutine()) || (an_ == AN_POTTY && anArg_ == 1);
  const bool isSlosh = form() == F_TN_SLOSH;
  if (isSlosh && !wholeScene) settleSlosh();   // (the other scenes draw him where he sits: he rights himself and his liquid settles, as at home)
  switch (an_) {
    case AN_EAT_MEAL: case AN_EAT_SNACK: case AN_EAT_DIET: {
      constexpr float YUM_LEAD = 0.5f;   // all eaten: the happy "yum" lands this long before the scene ends
      if (t - dt < anLen_ - YUM_LEAD && t >= anLen_ - YUM_LEAD) sound(SND_YUM);
      if (absorbsFood()) { drawAbsorb(t); break; }
      if (const int r = eatRoutine()) {   // their own routine: a whole scene, frame for frame as previewed
        const bool flash = eatfx::render(r, t, an_ != AN_EAT_SNACK, eatVar_, m_.d, eatFrom_);
        if (flash) for (int i = 0; i < MW * MH; i++) m_.d[i] = m_.d[i] == 0 ? SH_INK : m_.d[i] == SH_INK ? 0 : m_.d[i];
        int n = 0; const float* cue = eatfx::chomps(r, n);
        for (int i = 0; i < n; i++) if (t - dt < cue[i] && t >= cue[i]) sound(SND_EAT);
        if (r == eatfx::R_TOASTY && eatfx::seasoned(eatVar_) && t - dt < eatfx::SEASON_SHAKE && t >= eatfx::SEASON_SHAKE) sound(SND_SCRUB);   // seasoning: shake shake
        break;
      }
      // Safety fallback (every look has a routine or absorbs; only the dropper fed from the debug page lands here):
      // 3 bites: mouth wide open on the food, then a chomp (mouth shut, eyes closed) that takes a piece off
      const int bite = (int)(t / 0.8f);
      const bool open = bite < 3 && fmodf(t, 0.8f) < 0.4f;
      const int left = bite >= 3 ? 3 : bite + (open ? 0 : 1);   // pieces eaten so far
      const int bw = spriteW(idle);
      const int cx = (MW - bw - 11) / 2;
      if (open) m_.sprite(cx, cy, eatSprite(idle), false, 0, 0);
      else drawBlob(cx, cy - (bite < 3 && fmodf(t, 0.8f) < 0.55f ? 1 : 0), false, 1, false);   // chomp: a little bounce
      static const uint8_t meal[3] = {SPR_MEAL, SPR_MEAL2, SPR_MEAL3};
      static const uint8_t snack[3] = {SPR_SNACK, SPR_SNACK2, SPR_SNACK3};
      if (left < 3) {
        const int sp = an_ == AN_EAT_SNACK ? snack[left] : meal[left];
        m_.sprite(cx + bw + 2, FLOOR - spriteH(sp), sp);
      }
      if (bite < 3 && fabsf(fmodf(t, 0.8f) - 0.4f) < dt * 0.75f) sound(SND_EAT);   // on the chomp
      break;
    }
    case AN_REFUSE: {
      const bool fl = ((int)(t * 4)) & 1;
      const int cx = clampInt((int)blobX_, 0, MW - w);   // (where they stand: no jump to the middle and back)
      if (isSlosh) drawSlosh(cx, cy, 0, 0.9f * sinf(t * TAU_F * 2.5f) * clampFloat(t / 0.3f, 0, 1) * clampFloat((anLen_ - t) / 0.3f, 0, 1));   // (he has no sides to shake his head to: his liquid goes from side to side, and settles)
      else drawBlob(cx, cy, fl, 0, false);
      m_.sprite(clampInt(cx + w, 0, MW - 3), clampInt(cy - 2, 0, MH), SPR_ANGRY);
      if (t < dt * 1.5f) sound(SND_NOPE);
      break;
    }
    case AN_MEDS: {
      if (form() == F_TN_TOASTY) { drawToastyMeds(t); break; }   // (no needle for him: a knife slices the sickness off)
      int cx = w > MW - 12 ? (MW - 8 - w < -3 ? -3 : MW - 8 - w) : 4;   // (the very widest squeeze up against the wall to leave room for it, no further than home lets them)
      if (isSlosh) {   // he takes it where he sits; too far right for the needle to be seen coming, he slides over as it comes
        const float room = (float)(MW - w - spriteW(SPR_SYRINGE)), k = clampFloat(t / 0.6f, 0, 1);
        cx = sceneFromX_ <= room ? (int)sceneFromX_ : (int)lroundf(sceneFromX_ + (room - sceneFromX_) * k * k * (3 - 2 * k));
      }
      // Sick until the needle is in, then better bit by bit (sickLook): the speckle thins out, the shiver stops, and
      // at the end their eyes open: their own self again, for a moment before BETTER. Still sick after this dose
      // (anArg_ more to cure): nothing about them changes, they wince at the jab and that's all.
      const float look = sickLook();
      const bool wince = t > MEDS_JAB && t < MEDS_JAB + 0.5f;
      m_.sickKeep = (int)(look * 256.0f);
      drawBlob(cx, cy, false, wince ? 1 : 0, false);   // (while they look sick at all their eyes are half shut anyway)
      m_.sickKeep = 256;
      blobX_ = blobTx_ = (float)cx; faceLeft_ = false;   // (they stay where the dose was given: no jump back at the end)
      // The needle goes to where their side really is: the dot of them furthest right at the needle's height, or
      // at the nearest height they have any (a short fella is jabbed lower down). It comes in until it touches
      // them, then goes in by a dot.
      int ny = FLOOR - 6, nx = -1;
      for (int k = 0; k < 2 * MH && nx < 0; k++) {   // FLOOR - 6, then a row lower, a row higher, two lower...
        const int y = FLOOR - 6 + ((k & 1) ? (k + 1) / 2 : -(k / 2));
        if (y < 0 || y > FLOOR) continue;
        for (int x = MW - 1; x >= 0 && nx < 0; x--) if (m_.get(x, y)) { nx = x; ny = y; }
      }
      if (nx < 0) nx = cx + w - 1;
      // in over the first second, a beat touching them, in by a dot (MEDS_JAB), held there, then drawn back out
      constexpr float OUT_AT = MEDS_JAB + 0.5f, OUT_SECS = 0.6f;
      const int sx = t < 1.0f ? MW - (int)((MW - (nx + 1)) * t) : t < MEDS_JAB ? nx + 1 : t < OUT_AT ? nx
                   : nx + 1 + (int)((MW - (nx + 1)) * (t - OUT_AT) / OUT_SECS);
      if (sx < MW) m_.sprite(sx, ny - 2, SPR_SYRINGE);
      // the sparkle: while it's working (to the end for a cure; a second of it when there's more to cure)
      const bool spark = t > MEDS_JAB + 0.1f && (anArg_ <= 0 || t < MEDS_JAB + 1.1f);
      if (spark && ((int)(t * 6) & 1)) {
        m_.sprite(clampInt(cx + w, 0, MW - 3), clampInt(cy - 3, 0, MH), SPR_SPARK);
        if (anArg_ <= 0 && t > OUT_AT + OUT_SECS) m_.sprite(clampInt(cx - 3, 0, MW - 3), clampInt(cy + h / 2 - 1, 0, MH), SPR_SPARK);   // (and one at their other side once the needle is away)
      }
      if (t >= MEDS_JAB + 0.1f && t - dt < MEDS_JAB + 0.1f) sound(SND_SPARKLE);   // it's working
      break;
    }
    case AN_POTTY: {
      if (anArg_ == 1) {   // in the box: the look's own routine draws the whole scene (fella, box, props) and cues the sounds
        const int r = (int)form(), n = clampInt(anPottyN_, 1, 3);
        uint8_t* const buf = sceneBuf;
        drawLitter(0, pet.d.floorMess);   // (floor mess stays where it is)
        pottyfx::render(r, t, n, pet.d.droppings > n ? pet.d.droppings - n : 0, anPottyX0_, buf, anPottyFrom_);
        for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (buf[y * MW + x]) m_.set(x, y, buf[y * MW + x]);
        pottyfx::Cue cs[32];
        const int nc = pottyfx::cues(r, n, anPottyX0_, cs, 32);
        for (int i = 0; i < nc; i++) if (t >= cs[i].t && t - dt < cs[i].t) sound(cs[i].s);
        if (anT_ >= anLen_) {
          blobX_ = blobTx_ = (float)pottyfx::endX(r, anPottyX0_); faceLeft_ = r == pottyfx::P_DAPPER;   // (Dapper ends at the sink, facing it)
          if (r == pottyfx::P_DAPPER) pet.d.droppings = 0;   // Dapper flushed: the box is empty (he cleans up after himself)
        }
        break;
      }
      // on the floor (a protest): they squat where they are, with a grumble, and leave a pile
      const int x = clampInt((int)blobX_, 0, MW - w);
      const bool done = t > 1.9f, squat = t >= 0.5f && t < 2.2f;
      if (isSlosh) {   // his lump is what he leaves: it shrinks away as he strains, and is gone as the pile lands
        const int g = slosh::lumpOf(anPottyFrom_.fill);
        sloshLump_ = t < 1.3f ? g : done ? 0 : (int)lroundf(g * (1.9f - t) / 0.6f);
      }
      drawLitter(pet.d.droppings, pet.d.floorMess - (done ? 0 : 1));
      drawBlob(x, cy, false, squat ? 1 : 0, (t < 0.5f || t >= 2.2f) && ((int)(t * 6) & 1));
      if (anT_ >= anLen_) { blobX_ = blobTx_ = (float)x; faceLeft_ = false; }
      if (squat && !done && ((int)(t * 4) & 1)) { m_.set(clampInt(x + w, 0, MW - 1), cy + 1, SH_INK); m_.set(clampInt(x + w + 1, 0, MW - 1), cy, SH_INK); }   // straining
      if ((int)(t * 3) & 1) m_.sprite(clampInt(x + w, 0, MW - 3), clampInt(cy - 2, 0, MH), SPR_ANGRY);
      if (t >= 0.5f && t - dt < 0.5f) sound(SND_GRUMBLE);
      if (t >= 1.9f && t - dt < 1.9f) sound(SND_PLOP);
      break;
    }
    case AN_LOCK: {   // the padlock snaps shut (arg 1) or springs open (arg 0) over them
      const int cx = isSlosh ? clampInt((int)blobX_, 0, MW - w) : (MW - w) / 2;   // (Slosh: where he sits, the lock over him there)
      blobX_ = blobTx_ = (float)cx; faceLeft_ = false;   // (the lock is shown over the middle: they stay there after)
      drawBlob(cx, cy, false, anArg_ && t > 0.5f ? 1 : 0, !anArg_ && ((int)(t * 6) & 1));
      const bool shut = anArg_ ? t > 0.5f : t < 0.4f;
      const int lx = isSlosh ? clampInt(cx + w / 2 - 4, 0, MW - 12) : MW / 2 - 4, ly = clampInt(cy - 11, 0, MH - 9);
      // a little padlock: the body, and the shackle shut or swung open
      m_.rect(lx, ly + 4, 8, 5, SH_INK); m_.rect(lx + 3, ly + 5, 2, 2, SH_BG);
      if (shut) { m_.rect(lx + 1, ly + 1, 1, 3, SH_INK); m_.rect(lx + 6, ly + 1, 1, 3, SH_INK); m_.rect(lx + 2, ly, 4, 1, SH_INK); }
      else { m_.rect(lx + 6, ly, 1, 4, SH_INK); m_.rect(lx + 7, ly - 1 < 0 ? 0 : ly - 1, 4, 1, SH_INK); m_.rect(lx + 11, ly, 1, 2, SH_INK); }
      if (anArg_ && t > 0.5f && t - dt <= 0.5f) sound(SND_LOCK);
      if (!anArg_ && t > 0.4f && t - dt <= 0.4f) sound(SND_UNLOCK);
      if (t > 0.6f && ((int)(t * 6) & 1)) { m_.sprite(clampInt(lx - 5, 0, MW - 3), ly + 2, SPR_SPARK); m_.sprite(clampInt(lx + 13, 0, MW - 3), ly + 5, SPR_SPARK); }
      break;
    }
    case AN_GIFT: {   // the gift opens: it shakes, the lid pops up and away, and what they found rises out of the box
      const int cx = clampInt((int)blobX_, 0, MW - w);
      drawLitter(pet.d.droppings, pet.d.floorMess);
      if (pet.sleeping) { drawBlob(cx, cy, faceLeft_, 3, false); drawZzz(cx, cy, w, SH_INK); }   // (opened while they sleep)
      else { faceLeft_ = true; drawBlob(cx, cy, true, 0, t >= GIFT_SHOWN && ((int)(t * 6) & 1)); }   // they watch, and hop when it's out
      const int gt = anArg_;
      const int sp = gt == GIFT_SHELL ? SPR_SHELL : gt == GIFT_PEBBLE ? SPR_STONE : gt == GIFT_BERRY ? SPR_BERRY : gt == GIFT_GEM ? SPR_GEM : SPR_FLOWER;
      const int gw = spriteW(SPR_GIFT), boxTop = FLOOR - spriteH(SPR_GIFT), lidH = spriteH(SPR_GIFT_LID);
      if (t < GIFT_POP) { m_.sprite(((int)(t * 12) & 1) && t > 0.1f ? 1 : 0, boxTop, SPR_GIFT); break; }   // something's in there
      if (t - dt < GIFT_POP) sound(SND_POOF);
      // the treasure: up from inside the box (the box, drawn after it, hides the part still in), then it bobs
      const int iw = spriteW(sp), ih = spriteH(sp), ix = (gw - iw) / 2;
      const float r = clampFloat((t - GIFT_RISE) / (GIFT_SHOWN - GIFT_RISE), 0, 1), e = 1 - (1 - r) * (1 - r);
      const int bottom = FLOOR - 2 - (int)lroundf(e * 5) - (t >= GIFT_SHOWN && ((int)(t * 4) & 1) ? 1 : 0);   // (5 dots up: clear of the box's rim)
      const int iy = bottom + 1 - ih;
      if (t >= GIFT_RISE) m_.sprite(ix, iy, sp);
      m_.sprite(0, FLOOR - spriteH(SPR_GIFT_OPEN), SPR_GIFT_OPEN);
      // the lid: straight up off the top of the screen, faster and faster
      const float k = (t - GIFT_POP) / 0.55f;
      const int ly = boxTop - (int)(k * k * (boxTop + lidH + 1));
      if (ly > -lidH) m_.sprite((int)(k * 2), ly, SPR_GIFT_LID);
      if (t >= GIFT_SHOWN) {   // there it is: sparkles twinkle round it (a gem gets one more)
        if (t - dt < GIFT_SHOWN) sound(SND_SPARKLE);
        const bool a = (int)(t * 6) & 1;
        if (a) m_.sprite(gw + 1, iy - 2, SPR_SPARK); else m_.sprite(0, clampInt(iy - 5, 0, MH), SPR_SPARK);
        if (gt == GIFT_GEM && !a) m_.sprite(gw + 2, iy + 3, SPR_SPARK);
      }
      break;
    }
    case AN_PET: case AN_WOKEN: {   // eyes closed, a heart floats up (woken in the night: eyes open, and the heart is broken)
      // Above their head, clear of it (it used to start four rows down into the head and only cleared it at the
      // end). A Big Blorbus fills the screen and there is no room above: the heart floats up over the top of them,
      // in front, its blank rim cutting it out of whatever it crosses.
      const int cx = (int)blobX_;
      drawBlob(cx, cy, faceLeft_, an_ == AN_WOKEN ? 0 : 1, false);
      const int hw = spriteW(SPR_HEART), hh = spriteH(SPR_HEART), RISE = 3;
      const int hx = clampInt(cx + w / 2 - hw / 2, 0, MW - hw);
      const int head = cy + spriteTop(idle, hx - cx - 1, hx - cx + hw);   // (the rim's columns too)
      const int rise = (int)(t * 2.4f) < RISE ? (int)(t * 2.4f) : RISE;
      const bool above = head - 1 - hh - RISE >= 1;                      // room for it (and its rim) above the head
      const int hy = above ? head - 1 - hh - rise : 1 + RISE - rise;   // (a dot clear of the head)
      drawPetHeart(m_, hx, hy, an_ == AN_WOKEN ? SPR_HEART_B : SPR_HEART);
      break;
    }
    case AN_SQUEEZE: {
      // Push: the bulb squeezes and a drop swells at the tip. Then it falls a long way, as if from the sky: the view
      // follows it down (the dropper slides off the top, clouds and streaks rush up past it), the floor comes up to
      // meet it, splat, and there's the Lil Blob.
      const int dw = spriteW(SPR_DROPPER), dx0 = (MW - dw) / 2, tipX = dx0 + dw / 2, tipY = 2 + spriteH(SPR_DROPPER);
      const int bx = tipX - spriteW(SPR_BLOBDROP) / 2;
      const float T_SWELL = 0.9f, T_FLOOR = 4.3f, T_LAND = 5.0f;
      if (t >= T_SWELL && t - dt < T_SWELL) sound(SND_BLOW);     // the drop lets go and whistles down
      if (t >= T_LAND - 0.42f && t - dt < T_LAND - 0.42f) sound(SND_SAD);   // "uh oh": the floor is right there
      { const float L = t - T_LAND; if (L >= 1.10f && L - dt < 1.10f) sound(SND_BOING);   // it springs up out of the goo
        if (L >= 2.40f && L - dt < 2.40f) sound(SND_COO); }                                // hello!
      if (t < T_SWELL) {
        m_.sprite(dx0, 2, t < 0.5f ? SPR_DROPPER_SQ : SPR_DROPPER);
        if (t < 0.5f) m_.set(tipX, tipY, SH_MID);                          // a bead of goo at the tip
        else m_.sprite(bx, tipY - 1, SPR_BLOBDROP);                          // it swells
      } else if (t < T_LAND) {
        const float ft = t - T_SWELL;
        const int scroll = (int)(ft * 28);                                  // how far the view has followed it down
        if (2 - scroll + spriteH(SPR_DROPPER) > 0) m_.sprite(dx0, 2 - scroll, SPR_DROPPER);
        if (t < T_FLOOR) {
          for (int i = 0; i < 7; i++) {                                     // streaks rushing up past the drop
            const int sx = (i * 6 + 2) % MW;
            if (sx >= tipX - 3 && sx <= tipX + 3) continue;
            const int sy = MH - ((i * 13 + (int)(ft * 45)) % (MH + 8));
            m_.rect(sx, sy, 1, 3, SH_MID);
          }
          for (int c = 0; c < 2; c++) {                                     // two clouds float by
            const int cy0 = MH + 4 - (int)((ft - 0.4f - c * 1.3f) * 18);
            if (cy0 > -4 && cy0 < MH + 4) m_.sprite(c ? MW - 9 : 1, cy0, SPR_SKYCLOUD);
          }
        }
        const float k = t < T_FLOOR ? 0 : (t - T_FLOOR) / (T_LAND - T_FLOOR);   // the last stretch: down to the floor
        const int fallY = 11 + (t < T_FLOOR && ((int)(t * 5) & 1) ? 1 : 0);
        const int dy = (int)(fallY + k * k * (FLOOR - 3 - fallY));
        m_.sprite(bx, dy, ((int)(t * 7) & 1) ? SPR_DROPLONG : SPR_BLOBDROP);
      } else {
        // Splat! The goo spreads flat and flings a few droplets. It pulls itself back into a heap, springs up too
        // tall, squishes down, bounces and wobbles until it settles as the Lil Blob; the droplets slide back in.
        const float L = t - T_LAND;
        if (L < dt * 1.5f) sound(SND_POOF);
        struct Key { float at; int spr; };
        static const Key keys[] = {{0.00f, SPR_GOO_SPLAT}, {0.30f, SPR_GOO_POOL}, {0.50f, SPR_GOO_MOUND}, {0.65f, SPR_GOO_POOL},
                                   {0.85f, SPR_GOO_MOUND}, {1.10f, SPR_BLOB_RISE}, {1.35f, SPR_BLOB_SQUASH}, {1.55f, SPR_BLOB_TALLISH},
                                   {1.75f, SPR_BLOB_WIDE}, {1.92f, -1}, {2.10f, SPR_BLOB_WIDE}, {2.22f, -1}};
        int spr = -1;
        for (const Key& k : keys) if (L >= k.at) spr = k.spr;
        int bw = w;
        if (spr < 0) drawBlob((MW - w) / 2, cy, false, L > 2.4f && L < 2.55f ? 1 : 0, false);   // settled (and a blink)
        else { bw = spriteW(spr); m_.sprite((MW - bw) / 2, FLOOR - spriteH(spr), spr); }
        // the flung droplets: up and out, back down to the floor, then they slide back into the blob
        static const float vx[4] = {-15, -8, 9, 16}, vy[4] = {-20, -27, -26, -19};
        constexpr float G = 70.0f;
        for (int i = 0; i < 4; i++) {
          const float tl = -2 * vy[i] / G;                                   // time in the air
          float x = tipX + vx[i] * (L < tl ? L : tl), y = FLOOR - 1 + vy[i] * L + 0.5f * G * L * L;
          if (L >= tl) {
            y = FLOOR - 1;
            const float back = L - 1.1f;                                      // they creep back once it's a blob again
            if (back > 0) { const float edge = vx[i] < 0 ? (MW - bw) / 2.0f : (MW + bw) / 2.0f - 1; x += (edge - x) * (back * 1.6f > 1 ? 1 : back * 1.6f); }
            if (back > 0.62f) continue;                                       // absorbed
          }
          m_.set((int)x, (int)y, SH_MID);
        }
        if (L > 2.4f && ((int)(t * 8) & 1)) { m_.sprite(4, 6, SPR_SPARK); m_.sprite(MW - 8, 4, SPR_SPARK); }
      }
      // it lands in the middle: home picks up from there, facing the way it was drawn, on its idle frame (newPet left
      // blobX_ at 14, a dot or two off, so the Lil Blob hopped sideways the moment the landing ended)
      blobX_ = blobTx_ = (float)((MW - w) / 2); faceLeft_ = false; stepPhase_ = 0;
      break;
    }
    case AN_LEVELUP: {   // small, big, small, big, small, BIG: each swell a little bigger, more stars each time
      constexpr float BEAT = 0.36f;                      // one small-or-big beat; six of them, then a flash
      const int beat = (int)(t / BEAT);
      float sc;
      if (beat < 6) {
        static const float S[7] = {1.0f, 0.84f, 1.16f, 0.84f, 1.24f, 0.82f, 1.36f};
        const float k = fmodf(t, BEAT) / BEAT, e = k * k * (3 - 2 * k);
        sc = S[beat] + (S[beat + 1] - S[beat]) * e;
      } else sc = 1.36f;
      const int sw = (int)lroundf(w * sc), sh = (int)lroundf(h * sc);
      if (t >= 6 * BEAT + 0.12f && ((int)(t * 14) & 1)) m_.rect(0, 0, MW, MH, SH_INK);   // the flash: here it comes
      else if (form() == F_TN_TOASTY) {
        // Toasty doesn't swell: on every beat his crust pops up like a toaster and a burst of toast crumbs flies out
        // of him, a bigger one each time (the last with a glint or two). They rain down and stay where they land.
        const Sprite& sp = SPRITES[idle];
        const int x0 = (MW - w) / 2, y0 = FLOOR - h;
        constexpr float G = 70.0f;                 // crumbs fall (dots/s/s)
        const float gy = (float)(FLOOR - 1);       // ...onto the floor, where he stands
        for (int b = 0; b <= beat && b < 6; b++) {
          const int n = 4 + 2 * b;
          for (int i = 0; i < n; i++) {
            uint32_t hs = (uint32_t)(b * 131 + i * 977 + 7);   // (each crumb's own way out: the same every time)
            hs ^= hs >> 16; hs *= 0x7feb352du; hs ^= hs >> 15; hs *= 0x846ca68bu; hs ^= hs >> 16;
            const float r1 = (hs & 255) / 255.0f, r2 = ((hs >> 8) & 255) / 255.0f, r3 = ((hs >> 16) & 255) / 255.0f, r4 = (hs >> 24) / 255.0f;
            const float tb = t - b * BEAT - 0.04f - r4 * 0.06f;   // since it left (each beat's pop, a little ragged)
            if (tb < 0) continue;
            const float vx = (r1 - 0.5f) * (26.0f + b * 8.0f), vy = -(16.0f + b * 5.0f) * (0.4f + 0.6f * r2);
            const float sx = x0 + w * 0.5f + (r3 - 0.5f) * (w - 4), sy = (float)(y0 + 3);   // out of the gap under his crust
            const float land = (-vy + sqrtf(vy * vy + 2 * G * (gy - sy))) / G, tt = tb < land ? tb : land;
            const int cx = (int)lroundf(sx + vx * tt), cy2 = (int)lroundf(sy + vy * tt + 0.5f * G * tt * tt);
            if (b == 5 && i < 3 && tb < land && (((int)(t * 10) + i) & 1)) m_.sprite(cx - 1, cy2 - 1, SPR_SPARK);
            else m_.set(cx, cy2, i % 3 == 0 ? SH_MID : SH_INK);   // (every third a fleck of grey powder)
          }
        }
        // him (drawn over the crumbs: the ones under his feet don't break his outline). The crust and the eyes on it
        // lift together, as when he eats (eatfx.cpp toasty)
        const float k = fmodf(t, BEAT) / BEAT;
        const int lid = beat < 6 && k < 0.5f ? (int)lroundf(sinf(k * 2.0f * PI_F) * (2.0f + beat * 0.6f)) : 0;
        for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) {
          const uint8_t p = sp.px[r * w + c];
          if (!p) continue;
          const bool crust = r <= 3 || (r == 4 && p == 2);
          m_.set(x0 + c, y0 + r - (crust ? lid : 0), p == 4 ? SH_MID : SH_INK);
        }
      } else {
        if (isSlosh) {
          // Slosh swells where the others do, in the middle, but he gets there: over the first two beats he slides
          // across from where he sat. (At his own size he's drawn as himself, lump and all: the scene starts as home left off.)
          const float k = clampFloat(t / (2 * BEAT), 0, 1), e = k * k * (3 - 2 * k);
          const float mid = (MW - w) * 0.5f, cxf = sceneFromX_ + (mid - sceneFromX_) * e + w * 0.5f;   // his middle
          if (sw == w && sh == h) drawBlob((int)lroundf(cxf - w * 0.5f), FLOOR - h, false, 0, false);
          else drawSquish((int)lroundf(cxf - sw * 0.5f), FLOOR - sh, idle, sw, sh, false);
        } else drawSquish((MW - sw) / 2, FLOOR - sh, idle, sw, sh, false);
        // stars around them: two to start, a pair more with every swell, twinkling
        static const int8_t ST[6][2] = {{3, 5}, {MW - 8, 8}, {8, 14}, {MW - 6, 17}, {1, 20}, {MW - 12, 2}};
        const int stars = 2 + 2 * ((beat + 1) / 2 > 2 ? 2 : (beat + 1) / 2);
        for (int i = 0; i < stars && i < 6; i++) if (((int)(t * 9) + i) % 3) m_.sprite(ST[i][0], ST[i][1], SPR_SPARK);
      }
      // sounds: a soft blip going small, a boing on each swell, a coin sparkle on the last and biggest
      for (int i = 0; i < 6; i++) {
        const float at = i * BEAT + BEAT * 0.5f;
        if (t >= at && t - dt < at) sound(i == 5 ? SND_COIN : (i & 1) ? SND_BOING : SND_TAP);
      }
      blobX_ = blobTx_ = (float)((MW - w) / 2);
      break;
    }
    case AN_GROW: {
      if (t >= 1.2f && t - dt < 1.2f) sound(SND_COO);   // the new look says hello
      if (t < 1.2f && ((int)(t * 6) & 1)) m_.rect(0, 0, MW, MH, SH_INK);
      else {
        drawBlob((MW - w) / 2, cy, false, 0, false);
        if ((int)(t * 8) & 1) { m_.sprite(2, 4, SPR_SPARK); m_.sprite(MW - 6, 8, SPR_SPARK); }
      }
      blobX_ = blobTx_ = (float)((MW - w) / 2);
      break;
    }
    default: break;
  }
  if (anT_ < anLen_) return;
  // finished: no hard cut back home. The routines that draw the whole scene themselves leave the fella wherever the
  // scene took them (Curly ate at the left, then popped up back where he'd stood): home carries on from there.
  // (Big Ballboi's hamster sits still in the middle, as the scenes leave him. Before the pick-up: it draws him as home
  // will, and with the hamster still where a step had slid him his dots didn't fit the scene's.)
  ballHx_ = ballHy_ = ballHv_ = ballSq_ = 0; ballWasMoving_ = false;
  sloshLump_ = -1;                    // (Slosh's lump: what he has eaten again, whatever the scene made of it)
  // (Slosh: his own routines end with him upright and his liquid level, so that is how home finds him. The scenes that
  // drew him where he sat leave him as he is: still settling, and home carries that on.)
  if (wholeScene) { stillSlosh(); pickUpFromScene(); }
  if (stepT_ < 0.8f) stepT_ = 0.8f;   // and a still beat before they wander off (no step, turn or slide on home's first frame),
  stepPhase_ = 0; slideV_ = 0;        // standing on their idle frame (not a walk frame left over from before the scene)
  inch_ = 0; breadT_ = -1;            // (Loaf: not mid-creep or a loaf of bread left over from before the scene, which stretched him or turned him to bread the moment he was home)
  ballPrevX_ = blobX_;
  // finished: apply the effect
  switch (an_) {
    case AN_MEDS: {   // one dose cured one sickness (when it was given)
      const int left = anArg_;
      if (left > 0) { char b[12]; snprintf(b, sizeof b, "%d MORE", left); say(b); sound(SND_COO_SOFT); }
      else { say("BETTER"); sound(SND_WIN); }
      break;
    }
    case AN_LOCK: say(anArg_ ? "LOCKED" : "UNLOCKED", 2.0f); break;
    case AN_GIFT: {   // what was inside, by name
      static const char* const kGiftNames[] = {"A GIFT", "A FLOWER", "A SHELL", "A PEBBLE", "A BERRY", "A GEM"};
      say(anArg_ > 0 && anArg_ <= GIFT_GEM ? kGiftNames[anArg_] : "A GIFT"); sound(SND_COIN);
      break;
    }
    case AN_WOKEN: {   // up: now what they were woken for
      const int ic = wakeFor_; wakeFor_ = -1; an_ = AN_NONE; setScreen(S_MAIN);
      if (ic == IC_FEED) feedMeal();
      else if (ic == IC_PLAY) { sound(SND_MENU); selIcon_ = IC_PLAY; setScreen(S_MENU); }
      return;
    }
    case AN_SQUEEZE: case AN_GROW: sayLong(lifeStageTitle()); sound(SND_LEVEL); break;   // the stage ("LIL BLOB STAGE" etc.) scrolls across; the fanfare lands with the title
    case AN_LEVELUP:
      if (pendingEvolution() && (!pet.sleeping || devLevelUp_)) {   // now the picker (not if they've fallen asleep since: it comes back when they're up)
        an_ = AN_NONE; devLevelUp_ = false;
        evoSel_ = 0; sound(SND_WIN); setScreen(S_EVOLVE);
        if (in.down) swallow_ = true;   // a finger that was already down doesn't pick a look
        return;
      }
      break;
    default: break;
  }
  an_ = AN_NONE;
  setScreen(S_MAIN);
}

// ---------------------------------------------------------------------------------------------
// meter pages
// ---------------------------------------------------------------------------------------------
// A meter (0-100) as four hearts of 25 each, filled to the nearest quarter (6.25). A part heart fills from the left:
// the outline, with the full heart's first 2, 4 or 5 columns of 7 drawn in (about a quarter, a half and three
// quarters of its dots).
static void hearts(Matrix& m, int y, float v) {
  static constexpr int CUT[4] = {0, 2, 4, 5};
  int q = (int)lroundf(v / 6.25f);
  q = q < 0 ? 0 : q > 16 ? 16 : q;
  const Sprite& full = SPRITES[SPR_HEART];
  for (int i = 0; i < 4; i++) {
    const int x = 3 + i * 9, part = q - i * 4;
    if (part >= 4) { m.sprite(x, y, SPR_HEART); continue; }
    m.sprite(x, y, SPR_HEART_E);
    if (part <= 0) continue;
    for (int r = 0; r < full.h; r++)
      for (int c = 0; c < CUT[part]; c++) if (full.px[r * full.w + c]) m.set(x + c, y + r, SH_INK);
  }
}

// The games' result cards: the score needed for each of the four hearts, and the word that goes with the count.
static constexpr float DODGE_HEART_AT[4] = {6.0f, 13.0f, 20.0f, 27.0f};   // seconds lasted
static constexpr float JUMP_HEART_AT[4] = {12.0f, 35.0f, 65.0f, 300.0f};   // metres (the 4th heart also needs the tall wall)
static constexpr int ORBIT_HEART_AT[4] = {5, 11, 18, 26};                 // planets eaten
template <typename T> static int heartsFor(T score, const T (&at)[4]) { int n = 0; for (T a : at) if (score >= a) n++; return n; }
static const char* resultWord(int count) { static const char* const WORD[5] = {"OOPS", "OK", "GOOD", "GREAT", "PERFECT!"}; return WORD[count]; }

// LOCK (the padlock icon): asks before locking or unlocking.
//   locked: they stay at this stage and nothing ends their life (hunger, mess and sickness carry on)
void Game::screenLock() {
  const bool was = locked();
  if (was) { m_.smallCenter(1, "UNLOCK?"); m_.smallCenter(8, "THEY GROW"); m_.smallCenter(14, "AGAIN"); }
  else { m_.smallCenter(1, "LOCK?"); m_.smallCenter(8, "NO GROWING"); m_.smallCenter(14, "NO DYING"); }
  int dx, dy;
  const int hover = in.down && inMatrix(in.px, in.py, dx, dy) && dy >= 18 ? (dx < 20 ? 0 : 1) : -1;
  for (int x = 1; x < MW; x += 2) m_.set(x, 20, SH_MID);
  for (int y = 21; y < MH; y += 2) m_.set(20, y, SH_MID);
  m_.small(10 - Matrix::smallWidth("YES") / 2, 22, "YES"); m_.small(30 - Matrix::smallWidth("NO") / 2, 22, "NO");
  if (hover == 0) m_.rect(4, 27, 12, 1, SH_INK); else if (hover == 1) m_.rect(26, 27, 8, 1, SH_INK);
  if (scrT_ > 15) { setScreen(S_MAIN); return; }
  int ic;
  if (iconTapped(ic)) { if (ic == IC_LOCK) { sound(SND_BACK); setScreen(S_MAIN); } else doIcon(ic); return; }
  if (!in.tap || !inMatrix(in.px, in.py, dx, dy) || dy < 18) return;
  sound(SND_TAP);
  if (dx < 20) { setLocked(!was); startAnim(AN_LOCK, 1.8f, was ? 0 : 1); }   // (the padlock makes its own sound)
  else { sound(SND_BACK); setScreen(S_MAIN); }
}

// WAKE UP? Feed or Play while they're asleep for the night (and not hungry enough to wake for a meal): it asks first,
// like LOCK, with a broken heart beside TRUST for what it costs.
void Game::askWake(int ic) { sound(SND_MENU); wakeFor_ = ic; selIcon_ = ic; setScreen(S_WAKE); }
void Game::screenWake() {
  if (!bedtimeAsleep()) { wakeFor_ = -1; setScreen(S_MAIN); return; }   // (morning came, or they're up: nothing to ask)
  m_.smallCenter(1, "WAKE UP?");
  const int hw = spriteW(SPR_HEART_B), tw = Matrix::smallWidth("TRUST"), x0 = (MW - hw - 2 - tw) / 2;
  m_.sprite(x0, 9, SPR_HEART_B);
  m_.small(x0 + hw + 2, 10, "TRUST");
  int dx, dy;
  const int hover = in.down && inMatrix(in.px, in.py, dx, dy) && dy >= 18 ? (dx < 20 ? 0 : 1) : -1;
  for (int x = 1; x < MW; x += 2) m_.set(x, 20, SH_MID);
  for (int y = 21; y < MH; y += 2) m_.set(20, y, SH_MID);
  m_.small(10 - Matrix::smallWidth("YES") / 2, 22, "YES"); m_.small(30 - Matrix::smallWidth("NO") / 2, 22, "NO");
  if (hover == 0) m_.rect(4, 27, 12, 1, SH_INK); else if (hover == 1) m_.rect(26, 27, 8, 1, SH_INK);
  if (scrT_ > 15) { wakeFor_ = -1; setScreen(S_MAIN); return; }
  int ic;
  if (iconTapped(ic)) { if (ic == wakeFor_) { sound(SND_BACK); wakeFor_ = -1; setScreen(S_MAIN); } else { wakeFor_ = -1; doIcon(ic); } return; }
  if (!in.tap || !inMatrix(in.px, in.py, dx, dy) || dy < 18) return;
  sound(SND_TAP);
  if (dx < 20) nightWake();
  else { sound(SND_BACK); wakeFor_ = -1; setScreen(S_MAIN); }
}

// YES: they're up. The n-th of the night costs 6 + 8 (n - 1) trust, though wake-ups alone never take it past
// WAKE_COST_CAP lost; what it cost is kept for CLOCK? (nightTick). A broken heart floats up (AN_WOKEN), then the
// meal or the Play menu.
void Game::nightWake() {
  if (sv.nightWakes < 250) sv.nightWakes++;
  const float cost = WAKE_COST_FIRST + WAKE_COST_STEP * (sv.nightWakes - 1);
  const float before = pet.d.resent;
  if (before < WAKE_COST_CAP) pet.d.resent = before + cost > WAKE_COST_CAP ? WAKE_COST_CAP : before + cost;
  const int lost = (int)lroundf(pet.d.resent - before);
  sv.wakeLoss = (uint8_t)(sv.wakeLoss + lost > 255 ? 255 : sv.wakeLoss + lost);
  pet.wakeAtNight(nightSecs() * WAKE_LOST_FRAC);   // (GRR! and a grumble: handleEvents)
  startAnim(AN_WOKEN, WOKEN_SECS);
}

static constexpr int METER_PAGES = 5;
void Game::screenMeter() {
  const PetData& d = pet.d;
  char b[16];
  switch (meterPage_) {
    case 0: {
      char nm[11]; strncpy(nm, d.name, 10); nm[10] = 0;
      for (char* p = nm; *p; p++) if (*p >= 'a' && *p <= 'z') *p = (char)(*p - 32);
      m_.smallCenter(2, nm);
      {   // "AGE 5 HRS": the unit sits a few dots away from the number
        const char* unit = d.age < DAY ? "HRS" : "D";
        snprintf(b, sizeof b, "AGE %d", d.age < DAY ? (int)(d.age / HOUR) : (int)(d.age / DAY));
        const int uw = Matrix::smallWidth(unit), gap = 4;
        const int tw = Matrix::smallWidth(b) + gap + uw;
        const int x0 = (MW - tw) / 2;
        m_.small(x0, 10, b);
        m_.small(x0 + tw - uw, 10, unit);
      }
      {   // the device's battery: the percentage, nothing else ("+" while it's charging)
        const int pct = plat->batteryPercent();
        if (pct < 0) m_.smallCenter(18, "BATT -");
        else {
          snprintf(b, sizeof b, "BATT %d%%%s", pct > 100 ? 100 : pct, plat->batteryCharging() ? "+" : "");
          m_.smallCenter(18, b);
        }
      }
      break;
    }
    case 1: m_.textCenter(2, "HUNGRY"); hearts(m_, 15, d.hunger); break;
    case 2: m_.textCenter(2, "HAPPY"); hearts(m_, 15, d.fun); break;
    case 3: m_.textCenter(2, "TRUST"); hearts(m_, 15, 100 - d.resent); break;
    default: {   // page 4: their treasures found, the sicknesses so far and their life stage
      snprintf(b, sizeof b, "GIFTS %u", (unsigned)(d.giftCount > 999 ? 999 : d.giftCount));
      m_.smallCenter(2, b);
      snprintf(b, sizeof b, "SICK %u", (unsigned)sv.sickCount);
      m_.smallCenter(9, b);
      m_.smallCenter(17, lifeStageName(), SH_MID);   // (clear of the page dots on the bottom row)
      break;
    }
  }
  // page dots
  for (int i = 0; i < METER_PAGES; i++) m_.set((MW - (METER_PAGES * 2 - 1)) / 2 + i * 2, MH - 1, i == meterPage_ ? SH_INK : SH_MID);
  if (scrT_ > 20) { setScreen(S_MAIN); return; }
  int ic;
  if (iconTapped(ic)) {
    if (ic == IC_METER) { scrT_ = 0; if (++meterPage_ >= METER_PAGES) { sound(SND_BACK); setScreen(S_MAIN); } else sound(SND_PAGE); }
    else doIcon(ic);
    return;
  }
  int dx, dy;
  if (in.tap && inMatrix(in.px, in.py, dx, dy)) { scrT_ = 0; if (++meterPage_ >= METER_PAGES) { sound(SND_BACK); setScreen(S_MAIN); } else sound(SND_PAGE); }
}


// ---------------------------------------------------------------------------------------------
// MOVE (Dodge in the code). Things drop from the ceiling; tap or slide a finger anywhere to move them.
// One hit ends it. The score is how long they lasted: it speeds up until nobody can survive past ~30 s.
// ---------------------------------------------------------------------------------------------
static int dodgeHearts(float secs) { return heartsFor(secs, DODGE_HEART_AT); }
// a Move or Jump game is over: the exercise it earns (by hearts), the count, the best so far
static void gameDone(Game& g, int hs, float score, float& best) {
  g.pet.exercise(4.0f + 6.0f * hs, 0.4f + 0.3f * hs, 0.8f + 0.2f * hs);
  g.sv.lifeGames++;
  if (score > best) best = score;
}
// What falls: the young (playing small) get the full mix, books included; for bigger looks the drops get
// smaller and lighter, so a wide fella still has a chance but has a harder time.
static const uint8_t DROP_KINDS[3][4] = {
  {SPR_BALL, SPR_BOOK, SPR_SOCK, SPR_BOOK},      // Lil Blob, Lil Blub
  {SPR_DROP, SPR_SOCK, SPR_PEBBLE, SPR_BALL},    // Lil Blunkus
  {SPR_PEBBLE, SPR_DROP, SPR_PEBBLE, SPR_PEBBLE},  // Lil Fella
};
// The games have the whole (taller) LCD: their floor is its bottom row, and cards laid out for 28 rows sit in the middle.
static constexpr int GFLOOR = GAME_MH - 1;
static constexpr int GOY = (GAME_MH - MH) / 2;
void Game::screenDodge() {
  const int sp = gameSprite();
  const int w = spriteW(sp), h = spriteH(sp), cy = GFLOOR - h;
  const int tier = stageOfForm(form()) <= 1 ? 0 : stageOfForm(form()) == 2 ? 1 : 2;
  const float roomy = 1.0f + 0.04f * (w > 10 ? w - 10 : 0);   // wider fellas get fewer drops (still harder, not hopeless)
  // the fall is longer on the tall screen: drops fall faster by as much, so they arrive as soon as they did on 28 rows
  const float fall = (float)(GFLOOR - h + 6) / (float)(FLOOR - h + 6);
  Dodge& g = dg_;
  char b[16];
  if (g.phase == 0) {
    memset(&g, 0, sizeof g);
    g.x = g.tx = (float)((MW - w) / 2); g.next = 1.2f; g.phase = 1; g.card = 1;
  }
  if (g.card > 0) {   // the card: how to play, before anything drops (it stays until a tap)
    m_.smallCenter(GOY + 2, "TOUCH OR");
    m_.smallCenter(GOY + 8, "HOLD TO");
    m_.smallCenter(GOY + 14, "AVOID");
    m_.smallCenter(GOY + 20, "OBJECTS");
    if (in.tap && !onBack() && scrT_ > CARD_TAP_SECS) { g.card = 0; sound(SND_TAP); }
    return;
  }
  g.t += dt;
  if (g.phase == 1) {
    for (float th : DODGE_HEART_AT) if (g.t >= th && g.t - dt < th) sound(SND_HEART);   // another heart earned
    // steer: they run toward the finger, anywhere on the screen
    if (in.down && !onBack()) g.tx = (float)((in.x - MX) / DOT - w / 2);
    if (g.tx < 0) g.tx = 0;
    if (g.tx > MW - w) g.tx = (float)(MW - w);
    const float walk = 34.0f * dt;
    if (g.x < g.tx) { g.x += walk; if (g.x > g.tx) g.x = g.tx; g.left = false; }
    else if (g.x > g.tx) { g.x -= walk; if (g.x < g.tx) g.x = g.tx; g.left = true; }
    // difficulty: gentle at first, then it climbs steeply: k = 1 at 30 s, where it's meant to be unbeatable
    const float k = g.t / 30.0f;
    g.next -= dt;
    if (g.next <= 0) {
      const int n = (k < 0.7f ? 1 : k < 0.9f ? 2 : 3) + (tier == 0 && k > 0.8f ? 1 : 0);   // the small young get one more at the end
      for (int m = 0; m < n; m++)
        for (int i = 0; i < 10; i++) if (!g.it[i].on) {
          auto& it = g.it[i];
          it.on = true; it.y = -4 - m * 3;
          it.kind = DROP_KINDS[tier][pet.rnd() % 4];
          it.w = (uint8_t)spriteW(it.kind); it.h = (uint8_t)spriteH(it.kind);
          const bool aim = k > 0.6f && pet.rndf() < 1.5f * (k - 0.6f) / roomy;   // drop it right on top of them
          it.x = aim ? (float)clampInt((int)g.x + (int)pet.rndRange(-1, (float)w - 1), 0, MW - it.w) : (float)(int)pet.rndRange(0, MW - it.w - 0.01f);
          it.v = (8.0f + 30.0f * k * k * k + pet.rndRange(0, 2)) * fall;
          break;
        }
      float gap = 1.0f - 0.8f * k * k;
      g.next = ((gap < 0.1f ? 0.1f : gap) + pet.rndRange(0, 0.25f * (1 - k > 0 ? 1 - k : 0))) * roomy;
    }
    const int cx = (int)g.x;
    for (int i = 0; i < 10; i++) {
      auto& it = g.it[i];
      if (!it.on) continue;
      it.y += it.v * dt;
      if (it.y + it.h - 1 >= cy + 2 && it.y < GFLOOR && it.x + it.w > cx + 1 && it.x < cx + w - 1) {   // hit: game over
        g.phase = 2; g.score = g.t; g.t = 0; g.hitX = (int)it.x; it.on = false;
        sound(SND_GRUMBLE);
        gameDone(*this, dodgeHearts(g.score), g.score, dodgeBest_);
        break;
      }
      if (it.y > GFLOOR) { it.on = false; sound(SND_PLOP); }   // a miss: it thuds on the floor
    }
    if (g.phase == 1) {
      drawGameBlob(cx, cy, g.left, 0, ((int)(g.t * 6) & 1) && g.x != g.tx);
      for (int i = 0; i < 10; i++) if (g.it[i].on) m_.sprite((int)g.it[i].x, (int)g.it[i].y, g.it[i].kind);
      snprintf(b, sizeof b, "%d", (int)g.t);
      m_.small(MW - Matrix::smallWidth(b), 0, b, SH_MID);
      return;
    }
  }
  if (g.phase == 2) {   // the hit: a moment to see it, then the score
    drawGameBlob((int)g.x, cy, g.left, 1, false);
    m_.sprite(clampInt(g.hitX, 0, MW - 3), clampInt(cy - 3, 0, GAME_MH), SPR_ANGRY);
    if (g.t > 1.0f) { g.phase = 3; g.t = 0; sound(dodgeHearts(g.score) >= 3 ? SND_WIN : SND_LOSE); }
    return;
  }
  // score: seconds lasted, hearts for how close to the 27-30 s "perfect" run
  m_.clear();   // (the score on a clear screen: nothing of the game behind it)
  snprintf(b, sizeof b, "%.1fS", (double)g.score);
  m_.textCenter(GOY, b);
  m_.hearts(GOY + 9, dodgeHearts(g.score));
  m_.smallCenter(GOY + 17, resultWord(dodgeHearts(g.score)));
  snprintf(b, sizeof b, "BEST %.1f", (double)dodgeBest_);
  m_.smallCenter(GOY + MH - 5, b, SH_MID);
  endChoice_ = g.t > 0.6f;
}

// ---------------------------------------------------------------------------------------------
// JUMP: a side-scroller. They run on the spot, things come at them from the right, tap to jump.
// ---------------------------------------------------------------------------------------------
// 4 hearts = 300 m AND a double jump cleared over a tall wall
static int jumpHearts(float pts, bool wall) { const int n = heartsFor(pts, JUMP_HEART_AT); return n == 4 && !wall ? 3 : n; }

// kinds: 0 block, 1 crate, 2 spiky mat, 3 hole, 4 bird (stay low!), 5 tall pillar (needs a double jump), 6 power-up bolt
static constexpr float JUMP_GRAV = 110.0f, JUMP_VY = 49.0f, JUMP_VY2 = 45.0f, JUMP_BOOST = 1.6f, JUMP_BOOST_SECS = 5.0f;
static constexpr int JUMP_FX = 3;
static constexpr float JUMP_DOTS_PER_M = 4.0f;   // the distance counter is in dots; the score is in metres

void Game::jumpStep(float dtReal, bool press, bool sim) {
  const int sp = jumpSprite();
  const int w = spriteW(sp), h = spriteH(sp);
  Jump& r = jp_;
  const float dtw = dtReal * (r.boost > 0 ? JUMP_BOOST : 1.0f);   // while boosted the whole world runs faster
  r.t += dtw;
  const float speed = 24.0f + 24.0f * (r.t > 40 ? 1.0f : r.t / 40.0f);
  if (r.boost > 0) r.boost -= dtReal;
  if (r.phase == 1) {
    r.dist += speed * dtw;
    if (press) {
      if (r.y <= 0.01f && r.vy <= 0) { r.vy = JUMP_VY; r.air2 = 0; if (!sim) sound(SND_BOING); }
      else if (!r.air2 && r.y > 0.01f) { r.vy = JUMP_VY2; r.air2 = 1; if (!sim) sound(SND_BOUNCE); }
    }
    if (r.y > 0 || r.vy > 0) { r.vy -= JUMP_GRAV * dtw; r.y += r.vy * dtw; if (r.y <= 0) { r.y = 0; r.vy = 0; r.air2 = 0; } }
    r.next -= speed * dtw;
    if (!sim && r.next <= 0) {
      for (int i = 0; i < 6; i++) if (!r.ob[i].on) {
        auto& o = r.ob[i];
        int pool[8], n = 0;
        pool[n++] = 0; pool[n++] = 1; pool[n++] = 2;
        if (r.t > 6) pool[n++] = 3;
        if (r.t > 12) pool[n++] = 5;
        if (r.t > 16) { pool[n++] = 4; pool[n++] = 3; }
        int kind = pool[pet.rnd() % n];
        // power-ups: never in the same place twice. How many things go by before the next one is drawn fresh each
        // time (2-9, so the first can come within seconds or not for a while), and so are its height and how far
        // out it sits (below).
        if (r.nextP <= 0) r.nextP = 2 + (int)(pet.rnd() % 8);
        if (r.t > 3 && r.boost <= 0 && ++r.sinceP >= r.nextP) { kind = 6; r.sinceP = 0; r.nextP = 2 + (int)(pet.rnd() % 8); }
        if (!r.wallDone && r.dist / JUMP_DOTS_PER_M > 120) {   // the 4th heart needs a tall wall: if none is on the way, send one
          bool wallComing = false;
          for (int k = 0; k < 6; k++) if (r.ob[k].on && r.ob[k].kind == 5) wallComing = true;
          if (!wallComing) kind = 5;
        }
        o.on = true; o.kind = (uint8_t)kind; o.x = (float)MW; o.by = 0; o.dj = 0;
        switch (kind) {
          case 0: o.w = 4; o.h = 4; break;
          case 1: o.w = 3; o.h = r.t < 15 ? 5 : 6; break;
          case 2: o.w = 7; o.h = 3; break;
          case 3: o.w = (uint8_t)(9 + pet.rnd() % 5); o.h = 0; break;
          case 4: o.w = 11; o.h = 6; o.by = (uint8_t)h; break;      // flies just over a standing head
          case 5: o.w = 4; o.h = 13; break;
          default: {   // the power-up: on the ground (run into it), a jump up, or high up (a well-timed jump, or a double)
            static const uint8_t TIER[6] = {0, 1, 1, 2, 2, 1};
            const int tier = TIER[pet.rnd() % 6], hi = h + 7 < 21 ? h + 7 : 21;
            o.w = 5; o.h = 5;
            o.by = (uint8_t)(tier == 0 ? 1 : tier == 1 ? h + 1 + (int)(pet.rnd() % 3) : hi - (int)(pet.rnd() % 2));
            o.x = (float)(MW + (int)(pet.rnd() % 13));   // and a random way further out
            break;
          }
        }
        // always room to land (a double jump takes longer) and see what comes next; later runs leave less spare room
        const float diff = r.t > 40 ? 1.0f : r.t / 40.0f;
        const float recover = kind == 5 ? 1.6f : 1.05f;
        r.next = speed * recover * (1.0f + pet.rndf() * 0.7f * (1.0f - 0.55f * diff)) + w + 10;
        break;
      }
    }
    for (int i = 0; i < 6; i++) {
      auto& o = r.ob[i];
      if (!o.on) continue;
      o.x -= speed * dtw;
      if (o.x + o.w < 0) { o.on = false; continue; }
      const bool over = o.x < JUMP_FX + w - 3 && o.x + o.w > JUMP_FX + 2;
      bool hit = false;
      if (o.kind == 5) {   // a tall wall cleared with a double jump
        if (over && r.air2) o.dj = 1;
        if (!over && o.dj && o.x + o.w <= JUMP_FX + 2) r.wallDone = 1;
      }
      if (o.kind == 6) {
        if (over && r.y + h - 1 >= o.by && r.y < o.by + o.h) { o.on = false; r.boost = JUMP_BOOST_SECS; if (!sim) sound(SND_WHOOSH); }
        continue;
      }
      if (o.kind == 3) {
        const float mx = JUMP_FX + w * 0.5f;
        if (r.y <= 0.01f && mx > o.x + 1 && mx < o.x + o.w - 1) { hit = true; r.cause = 1; }
      } else if (over && r.boost <= 0) {
        hit = o.kind == 4 ? (r.y + h - 1 > o.by) : (r.y < o.h - 1);
        r.cause = 0;
      }
      if (hit) {
        r.phase = 2; r.score = r.dist / JUMP_DOTS_PER_M; r.t = 0; r.hitX = (int)o.x; if (r.cause == 0) o.on = false; else r.vy = 0;
        if (!sim) {
          sound(SND_GRUMBLE);
          gameDone(*this, jumpHearts(r.score, r.wallDone), r.score, runBest_);
        }
        break;
      }
    }
  } else if (r.phase == 2) {
    if (r.cause == 1) { r.vy -= JUMP_GRAV * dtReal; r.y += r.vy * dtReal; }   // down the hole
  }
}

void Game::screenJump() {
  const int sp = jumpSprite();
  const int FLOOR = GFLOOR;   // (the tall game LCD's bottom row)
  const int w = spriteW(sp), h = spriteH(sp), cy = FLOOR - h, fx = JUMP_FX;
  Jump& r = jp_;
  char b[16];
  if (r.phase == 0) { memset(&r, 0, sizeof r); r.next = 40; r.phase = 1; r.card = 1; }
  if (r.card > 0) {   // the card: how to play, before anything comes at them (it stays until a tap starts the run)
    m_.smallCenter(GOY + 1, "TAP = JUMP");
    for (int x = 2; x < MW - 2; x += 2) m_.set(x, GOY + 8, SH_MID);
    m_.smallCenter(GOY + 11, "TAP IN AIR");
    m_.smallCenter(GOY + 17, "= DOUBLE");
    m_.smallCenter(GOY + 23, "JUMP");
    if (in.tap && !onBack() && scrT_ > CARD_TAP_SECS) { r.card = 0; sound(SND_TAP); }
    return;
  }
  // a couple of clouds drifting by in the bigger sky (slower than the ground, so they read as far away)
  for (int c = 0; c < 3; c++) {
    const int span = MW + 12, cx0 = MW - ((int)(r.dist * 0.25f) + c * 17) % span, cy0 = 4 + c * 5;
    for (int k = 0; k < 7; k++) m_.set(cx0 + k, cy0, SH_MID);
    for (int k = 1; k < 5; k++) m_.set(cx0 + k, cy0 - 1, SH_MID);
  }
  jumpStep(dt, in.pressed && !onBack(), false);
  const bool boosted = r.boost > 0;
  // the ground, scrolling, with holes cut out of it
  const int off = (int)r.dist;
  for (int x = 0; x < MW; x++) {
    bool gap = false;
    for (int i = 0; i < 6; i++) if (r.ob[i].on && r.ob[i].kind == 3 && x >= (int)r.ob[i].x && x < (int)r.ob[i].x + r.ob[i].w) gap = true;
    if (!gap && ((x + off) % 7) < 5) m_.set(x, FLOOR, SH_MID);
  }
  if (r.phase == 1) {
    const bool blink = boosted && ((int)(r.t * 14) & 1);
    if (!blink) drawJumpFella(fx, cy - (int)lroundf(r.y), 0, r.y <= 0 && ((int)(r.t * 10) & 1));
    if (boosted) for (int k = 0; k < 3; k++) { const int ly = cy + 2 + k * 3, lx = fx - 2 - (int)(r.dist * 2 + k * 5) % 5; m_.set(lx, ly - (int)lroundf(r.y), SH_MID); m_.set(lx - 1, ly - (int)lroundf(r.y), SH_MID); }
    for (int i = 0; i < 6; i++) {
      const auto& o = r.ob[i];
      if (!o.on) continue;
      const int ox = (int)o.x, oy = FLOOR - o.h;
      switch (o.kind) {
        case 3:   // the edges of a hole
          m_.set(ox, FLOOR - 1, SH_INK); m_.set(ox, FLOOR, SH_INK); m_.set(ox + o.w - 1, FLOOR - 1, SH_INK); m_.set(ox + o.w - 1, FLOOR, SH_INK);
          break;
        case 4: {   // a bird with both wings spread (beak to the left); it holds still, no flapping
          static const char* BIRD[6] = {"XX.....XX..", ".XXX..XXX..", "..XXXXXXXXX", "MXXXXXXXXX.", "..XXXXXX...", "....XX....."};
          const int by = FLOOR - o.by - 6;
          for (int yy = 0; yy < 6; yy++) for (int xx = 0; xx < 11; xx++) if (BIRD[yy][xx] != '.') m_.set(ox + xx, by + yy, BIRD[yy][xx] == 'M' ? SH_MID : SH_INK);
          break;
        }
        case 6: {   // power-up bolt
          const int by = FLOOR - o.by - 5;
          static const uint8_t bolt[5][3] = {{0, 0, 1}, {0, 1, 1}, {1, 1, 1}, {0, 1, 0}, {1, 0, 0}};
          for (int yy = 0; yy < 5; yy++) for (int xx = 0; xx < 3; xx++) if (bolt[yy][xx]) m_.set(ox + 1 + xx, by + yy, ((int)(r.t * 6) & 1) ? SH_INK : SH_MID);
          break;
        }
        default:
          m_.rect(ox, oy, o.w, o.h, SH_INK);
          if (o.kind == 1 && o.w > 2) m_.rect(ox + 1, oy + 1, o.w - 2, o.h - 2, SH_MID);   // a crate
          if (o.kind == 2) for (int k = 0; k < o.w; k += 2) m_.set(ox + k, oy, 0);         // a spiky mat
          if (o.kind == 5) for (int k = 2; k < o.h; k += 3) m_.set(ox + 1, oy + k, 0);      // a pillar
      }
    }
    snprintf(b, sizeof b, "%d", (int)(r.dist / JUMP_DOTS_PER_M));
    m_.small(MW - Matrix::smallWidth(b), 0, b, SH_MID);
    if (boosted) { const int n = (int)(r.boost / JUMP_BOOST_SECS * 14.0f + 0.9f); for (int k = 0; k < n; k++) m_.set(1 + k, 0, SH_INK); }
    return;
  }
  if (r.phase == 2) {
    drawJumpFella(fx, cy - (int)lroundf(r.y), 1, false);
    if (r.cause != 1) m_.sprite(clampInt(fx + w - 2, 0, MW - 3), clampInt(cy - 3, 0, GAME_MH), SPR_ANGRY);   // (a hole has no culprit)
    if (r.t > 1.0f) { r.phase = 3; r.t = 0; sound(jumpHearts(r.score, r.wallDone) >= 3 ? SND_WIN : SND_LOSE); }
    return;
  }
  m_.clear();
  snprintf(b, sizeof b, "%dM", (int)r.score);
  m_.textCenter(GOY, b);
  const int hs = jumpHearts(r.score, r.wallDone);
  m_.hearts(GOY + 9, hs);
  m_.smallCenter(GOY + 17, resultWord(hs));
  snprintf(b, sizeof b, "BEST %d", (int)runBest_);
  m_.smallCenter(GOY + MH - 5, b, SH_MID);
  endChoice_ = r.t > 0.6f;
}

// ---------------------------------------------------------------------------------------------
// ORBIT CATCH (Big Blorbus's game: in the Play menu in place of MOVE): the fella, as a little round chomper, circles a sun on one of two
// orbits; tap to hop to the other one. Eat the planets, but not the spiky ones (3 tummy aches and it's over). 30 s.
// Spiky planets never sit in the same slot on both orbits and always leave time to hop, so nothing is unavoidable.
// Each round opens with a how-to card (up until a tap); the round's clock and spawns wait for it.
// Each Big Blorbus has its own look here (eating is by angle and lane, so the look changes nothing): Big Blob is a
// wobbly chomper, Big Ballboi rolls round in his hamster ball, the Alien Cat flies a little UFO with a tractor beam.
// (o.stars counts the planets eaten, o.hits the tummy aches.)
// ---------------------------------------------------------------------------------------------
// PERFECT (the 4th heart) is 26 planets and not one spiky one: a round with a tummy ache in it tops out at GREAT.
static int orbitHearts(int stars, int hits) { const int n = heartsFor(stars, ORBIT_HEART_AT); return n == 4 && hits > 0 ? 3 : n; }
int Game::orbitResultHearts() const { return orbitHearts(orb_.stars, orb_.hits); }
static constexpr float ORB_SLOT = 0.5236f;   // 30 degrees
static constexpr int ORB_CX = 19, ORB_CY = GAME_MH / 2;   // (centred in the tall game LCD)
static constexpr float ORB_RX[2] = {12.0f, 17.0f}, ORB_RY[2] = {8.0f, 13.0f};   // (room for the chomper at its fattest; eating is by angle and lane, not by distance)
// a tasty planet (ringed, or with a little moon) and a spiky one, centred on (x, y): in the game and on its card
static void orbPlanet(Matrix& m, int x, int y, bool ring) {
  m.set(x, y, SH_MID); m.set(x - 1, y, SH_INK); m.set(x + 1, y, SH_INK); m.set(x, y - 1, SH_INK); m.set(x, y + 1, SH_INK);
  if (ring) { m.set(x - 2, y, SH_INK); m.set(x + 2, y, SH_INK); }
  else m.set(x + 2, y - 2, SH_MID);
}
static void orbSpiky(Matrix& m, int x, int y) {
  static const int8_t SPK[12][2] = {{-2, -2}, {0, -2}, {2, -2}, {-1, -1}, {1, -1}, {-2, 0}, {2, 0}, {-1, 1}, {1, 1}, {-2, 2}, {0, 2}, {2, 2}};
  for (const auto& s : SPK) m.set(x + s[0], y + s[1], SH_INK);
  m.set(x, y - 1, SH_INK); m.set(x - 1, y, SH_INK); m.set(x + 1, y, SH_INK); m.set(x, y + 1, SH_INK);
}

void Game::orbitStep(float dtReal, bool tap, bool sim) {
  Orbit& o = orb_;
  o.t += dtReal;
  const float diff = o.t > 25 ? 1.0f : o.t / 25.0f;
  const float w = 1.5f + 1.1f * diff;
  o.th += w * dtReal;
  if (tap) { o.lane ^= 1; if (!sim) sound(SND_BOUNCE); }
  o.lanePos += ((float)o.lane - o.lanePos) * (dtReal * 16.0f > 1 ? 1 : dtReal * 16.0f);
  if (o.flash > 0) o.flash -= dtReal;
  if (o.gulp > 0) o.gulp -= dtReal;
  // a new slot comes round: set up the one half a lap ahead
  const int slot = (int)(o.th / ORB_SLOT);
  while (!sim && o.slot < slot) {
    o.slot++;
    const int target = o.slot + 6;
    const int gap = (int)ceilf(0.65f * w / ORB_SLOT);
    const int r = (int)(pet.rnd() % 100);
    int kind = -1;
    if (target - o.lastAst >= (gap < 2 ? 2 : gap) && r < 18 + (int)(17 * diff)) kind = 1;
    else if (r < 46) kind = 0;
    if (kind < 0) continue;
    for (int i = 0; i < 14; i++) if (!o.it[i].on) {
      o.it[i].on = true; o.it[i].kind = (uint8_t)kind; o.it[i].lane = (uint8_t)(pet.rnd() & 1); o.it[i].a = target * ORB_SLOT;
      if (kind == 1) o.lastAst = target;
      break;
    }
  }
  for (int i = 0; i < 14; i++) {
    auto& it = o.it[i];
    if (!it.on) continue;
    const float d = o.th - it.a;
    if (d > 0.36f) { it.on = false; continue; }           // sailed past
    if (it.lane == o.lane && d > -0.2f && d < 0.2f) {
      it.on = false;
      if (it.kind == 0) { o.stars++; o.gulp = 0.3f; if (!sim) sound(SND_EAT); }   // chomp
      else { o.hits++; o.flash = 0.6f; if (!sim) sound(SND_GRUMBLE); }               // a spiky one: tummy ache
      o.gx = ORB_CX + cosf(it.a) * ORB_RX[it.lane]; o.gy = ORB_CY + sinf(it.a) * ORB_RY[it.lane]; o.gk = it.kind;
    }
  }
  if (o.phase == 1 && (o.t >= 30.0f || o.hits >= 3)) {
    o.phase = 3; o.t = 0;
    if (!sim) {
      const int hs = orbitHearts(o.stars, o.hits);
      pet.exercise(5.0f + 5.0f * hs, 0.2f * hs, 1.0f + 0.2f * hs);
      sv.lifeGames++;
      if (o.stars > orbitBest_) orbitBest_ = o.stars;
      sound(hs >= 3 ? SND_WIN : SND_LOSE);
    }
  }
}

void Game::screenOrbit() {
  Orbit& o = orb_;
  char b[16];
  if (o.phase == 0) { memset(&o, 0, sizeof o); o.phase = 1; o.lastAst = -9; o.slot = -1; o.th = -1.0f; o.card = 1; }   // (th < 0: the first star is a moment away)
  if (o.phase == 1 && o.card > 0) {   // the card: how to play and what not to eat; the round's clock waits (it stays until a tap starts it)
    m_.smallCenter(GOY + 1, "ORBIT CATCH");
    for (int x = 2; x < MW - 2; x += 2) m_.set(x, GOY + 7, SH_MID);
    m_.smallCenter(GOY + 9, "TAP = HOP");
    m_.small(6, GOY + 16, "EAT");    orbPlanet(m_, 28, GOY + 18, true);
    m_.small(4, GOY + 23, "AVOID");  orbSpiky(m_, 29, GOY + 25);
    if (in.tap && !onBack() && scrT_ > CARD_TAP_SECS) { o.card = 0; sound(SND_TAP); }
    return;
  }
  if (o.phase == 3) o.t += dt;   // the result screen's own clock
  // a little starfield behind
  for (int i = 0; i < 14; i++) {
    const int x = (i * 17 + 5) % MW, y = (i * 31 + 3) % GAME_MH;
    if (((int)(scrT_ * 1.5f) + i) % 5) continue;
    m_.set(x, y, SH_MID);
  }
  if (o.phase == 1) orbitStep(dt, in.pressed && !onBack(), false);
  if (o.phase == 1 || o.phase == 3) {
    // the two orbits, dotted
    for (int l = 0; l < 2; l++) for (int k = 0; k < 30; k++) {
      const float a = k * TAU_F / 30;
      m_.set(ORB_CX + (int)lroundf(cosf(a) * ORB_RX[l]), ORB_CY + (int)lroundf(sinf(a) * ORB_RY[l]), SH_MID);
    }
  }
  // the sun in the middle: a hollow ring with rays that twinkle (nothing like the chomper, which is filled in)
  for (int dy = -2; dy <= 2; dy++) for (int dx = -2; dx <= 2; dx++) {
    const int d2 = dx * dx + dy * dy;
    if (d2 >= 3 && d2 <= 5) m_.set(ORB_CX + dx, ORB_CY + dy, SH_INK);
  }
  {
    const bool diag = ((int)(scrT_ * 3)) & 1;
    static const int8_t RAY[2][4][2] = {{{4, 0}, {-4, 0}, {0, 4}, {0, -4}}, {{3, 3}, {-3, 3}, {3, -3}, {-3, -3}}};
    for (const auto& r : RAY[diag]) m_.set(ORB_CX + r[0], ORB_CY + r[1], SH_INK);
  }
  if (o.phase == 1) {
    // the planets: tasty ones (ringed, or with a moon) and spiky ones
    for (int i = 0; i < 14; i++) {
      const auto& it = o.it[i];
      if (!it.on) continue;
      const int x = ORB_CX + (int)lroundf(cosf(it.a) * ORB_RX[it.lane]), y = ORB_CY + (int)lroundf(sinf(it.a) * ORB_RY[it.lane]);
      if (it.kind == 0) orbPlanet(m_, x, y, i & 1);
      else orbSpiky(m_, x, y);   // spiky: don't eat
    }
    // crumbs where the last one was eaten
    if (o.gulp > 0) {
      const float k = 1 - o.gulp / 0.3f;
      static const int8_t CR[4][2] = {{1, -1}, {-1, -1}, {1, 1}, {-1, 1}};
      for (const auto& c : CR) m_.set((int)lroundf(o.gx + c[0] * (1 + k * 3)), (int)lroundf(o.gy + c[1] * (1 + k * 3)), SH_MID);
    }
    // the chomper: round, facing the way it's going, mouth opening as a tasty planet comes up, fatter with every one eaten
    const float rx = ORB_RX[0] + (ORB_RX[1] - ORB_RX[0]) * o.lanePos, ry = ORB_RY[0] + (ORB_RY[1] - ORB_RY[0]) * o.lanePos;
    const float cx = ORB_CX + cosf(o.th) * rx, cy = ORB_CY + sinf(o.th) * ry;
    const float face = atan2f(cosf(o.th) * ry, -sinf(o.th) * rx);   // along the orbit
    float near = 9;
    for (int i = 0; i < 14; i++) if (o.it[i].on && o.it[i].kind == 0 && o.it[i].lane == o.lane) { const float d = o.it[i].a - o.th; if (d > -0.2f && d < near) near = d; }
    float mouth = near < 0.7f ? 0.9f * (1 - near / 0.7f) + 0.25f : 0.25f + 0.2f * (((int)(o.t * 6)) & 1);   // wide open as one comes up, munching otherwise
    if (o.gulp > 0.15f) mouth = 0;                                                                         // gulp
    const float r = 2.1f + (o.stars > 24 ? 24 : o.stars) * 0.035f + (o.gulp > 0 ? 0.35f * o.gulp / 0.3f : 0);   // 2.1 to about 3
    const bool sick = o.flash > 0, show = !(sick && ((int)(o.t * 16) & 1));
    const Form ff = form();
    const int ix = (int)lroundf(cx), iy = (int)lroundf(cy), ri = (int)lroundf(r);
    if (show && ff == F_BB_BALLBOI) {   // Big Ballboi: his hamster ball rolling along the orbit (the shell turns with the distance)
      const float rr = (rx + ry) * 0.5f;
      drawRollBall(cx, cy, 2 * ri + 2, o.th * rr / (ri + 1.0f), o.gulp > 0 ? -1 : (((int)(o.t * 8)) & 1) ? -1 : 0);
    } else if (show && ff == F_BB_ALIEN) {   // the Alien Cat: in a little UFO that tilts toward the way it's going
      const float vx = -sinf(o.th) * rx;   // which way it's moving across the screen
      const float tilt = 0; (void)vx;   // (level: tipped, at this size, the disc turned into a diagonal smear)
      (void)0;   // (nose down toward the way it's going)
      auto put = [&](int dx, int dy, uint8_t s) { m_.set(ix + dx, iy + dy + (int)lroundf(tilt * dx), s); };
      // A flying saucer: a glass dome with the cat's eyes in it, on a wide disc with a row of lights that run round it.
      static const char* UFO[4] = {
        "..IIIII..",    // the dome
        ".I.I.I.I.",    // (the cat's eyes, looking out)
        "IIIIIIIII",    // the disc
        ".MMMMMMM."};   // its underside
      for (int dy = 0; dy < 4; dy++) for (int dx = 0; dx < 9; dx++) {
        const char c = UFO[dy][dx];
        if (c != '.' || (dy == 1 && dx > 0 && dx < 8)) put(dx - 4, dy - 2, c == 'M' ? SH_MID : c == 'I' ? SH_INK : 0);   // (the glass is clear behind)
      }
      if (sick) put(0, -1, SH_MID);   // a tummy ache: green in the face
      { const int ph = (int)(o.t * 10) % 7; put(-3 + ph, 1, SH_INK); }   // a light running along its underside: the disc spinning
      if (o.gulp > 0) { for (int k = 2; k <= 4; k++) for (int dx = -(k - 1); dx <= k - 1; dx += 2) put(dx, k, SH_MID); }   // a tractor beam: in it goes
      else if (((int)(o.t * 4)) & 1) put(0, 2, SH_INK);                                                                 // its blinking light
    } else if (show) {
      // the chomper; Big Blob's wobbles like jelly as it goes, and squashes wide as it gulps
      float ax = r, ay = r;
      if (ff == F_BB_BLOBBERT) {
        const float wob = 0.12f * sinf(o.t * 13.0f) + (o.gulp > 0 ? 0.3f * o.gulp / 0.3f : 0);
        ax = r * (1 + wob); ay = r * (1 - wob);
      }
      const int R = (int)ceilf((ax > ay ? ax : ay) + 1);
      for (int dy = -R; dy <= R; dy++) for (int dx = -R; dx <= R; dx++) {
        const float fx = (float)(int)lroundf(cx) + dx - cx, fy = (float)(int)lroundf(cy) + dy - cy, d2 = fx * fx + fy * fy;
        const float eo = (fx * fx) / ((ax + 0.5f) * (ax + 0.5f)) + (fy * fy) / ((ay + 0.5f) * (ay + 0.5f));
        if (eo >= 1) continue;
        const float ei = (fx * fx) / ((ax - 0.5f) * (ax - 0.5f)) + (fy * fy) / ((ay - 0.5f) * (ay - 0.5f));
        // squashed into an oval (Big Blob), the band between the two ovals thinned to nothing in places and the ring
        // had holes: a dot with a side neighbour outside the outer oval is on the edge, so it's outline too
        auto outer = [&](float px, float py) { return (px * px) / ((ax + 0.5f) * (ax + 0.5f)) + (py * py) / ((ay + 0.5f) * (ay + 0.5f)) >= 1; };
        const bool edge = ei >= 1 || (ax != ay && (outer(fx + 1, fy) || outer(fx - 1, fy) || outer(fx, fy + 1) || outer(fx, fy - 1)));
        float rel = atan2f(fy, fx) - face;
        while (rel > PI_F) rel -= TAU_F;
        while (rel < -PI_F) rel += TAU_F;
        if (mouth > 0 && fabsf(rel) < mouth && d2 > 0.6f) continue;                 // the open mouth
        m_.set((int)lroundf(cx) + dx, (int)lroundf(cy) + dy, edge ? SH_INK : sick ? SH_MID : 0);   // (green-grey inside with a tummy ache)
      }
      // the eye: a little forward and a quarter turn back from the mouth, so the open mouth never swallows it;
      // a tummy ache screws it shut
      const float ux = cosf(face), uy = sinf(face);
      const float ex0 = cx + ux * r * 0.15f + uy * r * 0.55f, ey0 = cy + uy * r * 0.15f - ux * r * 0.55f;
      const int ex = (int)lroundf(ex0), ey = (int)lroundf(ey0);
      m_.set(ex, ey, SH_INK);
      if (sick) { m_.set(ex - 1, ey - 1, SH_INK); m_.set(ex + 1, ey + 1, SH_INK); m_.set(ex + 1, ey - 1, SH_INK); m_.set(ex - 1, ey + 1, SH_INK); }   // x_x
      if (ff == F_BB_BLOBBERT) m_.set(ix - 1, iy + ri + 1 + (((int)(o.t * 3)) & 1), SH_MID);   // Big Blob: a drip
    }
    for (int k = 0; k < 3 - o.hits; k++) m_.rect(1 + k * 3, 1, 2, 2, SH_INK);   // lives
    snprintf(b, sizeof b, "%d", o.stars);
    m_.small(MW - Matrix::smallWidth(b), 0, b, SH_MID);
    return;
  }
  m_.clear();
  snprintf(b, sizeof b, "%d", o.stars);
  m_.textCenter(GOY, b);
  const int hs = orbitHearts(o.stars, o.hits);
  m_.hearts(GOY + 9, hs);
  m_.smallCenter(GOY + 17, resultWord(hs));
  snprintf(b, sizeof b, "BEST %d", orbitBest_);   // (no SNACK! any more: the game is for fun, it doesn't feed them)
  m_.smallCenter(GOY + MH - 5, b, SH_MID);
  endChoice_ = o.t > 0.6f;
}

// ---------------------------------------------------------------------------------------------
// evolution: at each new stage the player flips through the looks and taps the one they want
// ---------------------------------------------------------------------------------------------
void Game::screenEvolve() {
  const int stage = pendingEvolution();
  if (!stage) { setScreen(S_MAIN); return; }
  const int n = evoCount(stage);
  if (evoSel_ < 0 || evoSel_ >= n) evoSel_ = 0;
  const EvoChoice& opt = evoOption(stage, evoSel_);
  const int idle = lookSprite(opt.form == F_COUNT ? lilFellaForm() : opt.form);   // (F_COUNT: turning Big Blorbus down)
  const int w = spriteW(idle), h = spriteH(idle);
  m_.smallCenter(2, opt.name);   // ("Pick new form:" is written above the LCD, where the top icons usually are)
  const bool bob = ((int)(scrT_ * 2)) & 1;
  m_.sprite((MW - w) / 2, FLOOR - h - (bob ? 1 : 0), idle);
  m_.sprite(0, 12, SPR_ARROW_R, true);
  m_.sprite(MW - 3, 12, SPR_ARROW_R);
  int dx, dy;
  if (scrT_ < 0.5f) return;   // a moment to see it before a tap counts
  if (!in.tap || !inMatrix(in.px, in.py, dx, dy)) return;
  if (dx < 12) { evoSel_ = (evoSel_ + n - 1) % n; sound(SND_PAGE); return; }   // the 12-dot strips at the left / right edges flip, the middle picks
  if (dx >= MW - 12) { evoSel_ = (evoSel_ + 1) % n; sound(SND_PAGE); return; }
  // pick this one
  evoSetChoice(stage, stage == 4 ? (evoSel_ == 0 ? 1 : 7) : evoSel_ + 1);
  lastForm_ = form();
  blobX_ = blobTx_ = (float)((MW - spriteW(lookSprite(form()))) / 2);
  sound(SND_WIN);
  autosave(true);
  startAnim(AN_GROW, 2.0f);
}

// ---------------------------------------------------------------------------------------------
// endings
// ---------------------------------------------------------------------------------------------
// ---------------------------------------------------------------------------------------------
// The melt (screenEnding). The fella's own dots turn to goo, a few at a time, and the goo runs: it falls, slides off
// whatever is still solid, and levels out on the floor. So every look melts as itself, in one unbroken motion from
// standing there to a puddle, and the looks differ in where the melting starts and how it spreads (MeltStyle).
// It is stepped at a fixed rate from the ending's own clock, so it plays the same on every device.
// ---------------------------------------------------------------------------------------------
namespace {
enum MeltStyle : uint8_t {
  ML_SLUMP,     // from the top down: the head sags and runs down the sides
  ML_DRIP,      // from the top, but some columns go early: long drips
  ML_LEAN,      // from one top corner across: it slides over to one side
  ML_DEFLATE,   // the outside goes first and the middle last: it caves in
  ML_SINK,      // from the feet up: it sinks into its own puddle (whatever is on its head goes last)
  ML_BURST,     // everything lets go at once: a pop and a splash
  ML_FIZZ,      // dots let go here and there all over: it fizzes away
  ML_BALL       // a ball with someone in it: the face drops to the bottom and melts there, then the ball goes
};
constexpr int MELT_HZ = 24;                       // steps a second (goo falls and flows a dot a step)
constexpr uint8_t MG_EMPTY = 0, MG_INK = 1, MG_MID = 2, MG_GOO = 3, MG_FALL_INK = 4, MG_FALL_MID = 5, MG_MOVED = 0x80;   // (FALL: solid, and dropping: ML_BALL)
constexpr int MELT_BALL_END = 66;                 // ML_BALL: the step by which the ball has all let go (just before the settle)
struct Melt {
  uint8_t g[MH][MW];     // what is in each dot
  uint8_t rel[MH][MW];   // the step at which a solid dot lets go
  int steps = -1;        // steps done (-1: not set up)
  int x0 = 0, x1 = MW;   // the goo stays between these columns (the puddle's width)
  int sinkEvery = 0;     // ML_SINK: steps between the body going down a row (0 = not sinking)
  bool ball = false, landed = false;   // ML_BALL: on, and the face has reached the bottom
  int top = 0, high = 1;   // the sprite's top row and height
} ML;
inline uint32_t meltHash(uint32_t a) { a *= 2654435761u; a ^= a >> 15; a *= 2246822519u; a ^= a >> 13; return a; }
inline float meltNoise(int x, int y) { return (float)(meltHash((uint32_t)(x * 73 + y * 151 + 7)) & 0xFF) / 255.0f; }

MeltStyle meltStyleFor(Form f, int ending) {
  if (ending == END_DISSOLVED) return ML_BURST;   // overfed: they pop
  if (ending == END_SAD) return ML_SINK;          // too sad: they sink away
  switch (f) {
    case F_AD_JELLY: case F_TN_WOBBLES: case F_TN_SLOSH: return ML_LEAN;
    case F_AD_PUFF: case F_AD_FUBZ: case F_AD_NIMBUS: case F_TN_CURL: case F_AD_DANGO: return ML_DEFLATE;
    case F_AD_BALLBOI: case F_BB_BALLBOI: return ML_BALL;
    case F_TN_MALLOW: case F_AD_MARSHY: case F_TN_SPROUT: return ML_DRIP;
    case F_TN_BEAN: case F_TN_BUN: case F_AD_LOAF: case F_TN_TOASTY: case F_AD_BOOP: case F_S1C: return ML_SINK;   // (Dapper: the hat goes last)
    case F_BB_BLOBBERT: return ML_BURST;
    case F_BB_ALIEN: return ML_FIZZ;
    default: return ML_SLUMP;
  }
}

// Set up from the fella as drawn on the matrix (sprite box cx, cy, w, h). secs: how long the melting takes to spread.
void meltStart(const Matrix& m, int cx, int cy, int w, int h, MeltStyle style, float secs, int x0, int x1) {
  ML.steps = 0; ML.x0 = x0 < 0 ? 0 : x0; ML.x1 = x1 > MW ? MW : x1;
  ML.sinkEvery = style == ML_SINK ? (int)(secs * MELT_HZ / (h > 1 ? h : 1)) : 0;
  if (style == ML_SINK && ML.sinkEvery < 1) ML.sinkEvery = 1;
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
    const uint8_t s = m.get(x, y);
    ML.g[y][x] = s == SH_INK ? MG_INK : s ? MG_MID : MG_EMPTY;
    const float u = w > 1 ? (float)(x - cx) / (w - 1) : 0.5f, v = h > 1 ? (float)(y - cy) / (h - 1) : 0.5f, n = meltNoise(x, y);
    float r;
    switch (style) {
      case ML_DRIP: r = v * secs * 0.7f + meltNoise(x, 99) * 0.9f + n * 0.1f; break;
      case ML_LEAN: r = (v * 0.65f + u * 0.45f) * secs + n * 0.15f; break;
      case ML_DEFLATE: r = (v * 0.5f + (1.0f - fabsf(2 * u - 1)) * 0.6f) * secs + n * 0.15f; break;
      case ML_SINK: r = 60.0f; break;                       // (never by the clock: a row at a time, at the floor)
      case ML_BURST: r = 0.05f + n * 0.3f; break;
      case ML_FIZZ: r = v * secs * 0.45f + n * secs * 0.6f; break;
      default: r = v * secs + n * 0.25f; break;
    }
    const int st = (int)(r * MELT_HZ);
    ML.rel[y][x] = (uint8_t)(st < 1 ? 1 : st > 255 ? 255 : st);
  }
  // ML_BALL: what is inside the ball (everything not on its rim) is marked to fall; the rim holds until that has landed
  ML.ball = style == ML_BALL; ML.landed = false; ML.top = cy; ML.high = h;
  if (ML.ball) {
    int bx0 = MW, bx1 = -1, by0 = MH, by1 = -1;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (ML.g[y][x]) {
      if (x < bx0) bx0 = x;
      if (x > bx1) bx1 = x;
      if (y < by0) by0 = y;
      if (y > by1) by1 = y;
    }
    const float mx = (bx0 + bx1) * 0.5f, my = (by0 + by1) * 0.5f;
    const float R = ((bx1 - bx0) > (by1 - by0) ? (bx1 - bx0) : (by1 - by0)) * 0.5f;
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
      if (!ML.g[y][x]) continue;
      ML.rel[y][x] = 255;
      const float ddx = x - mx, ddy = y - my;
      if (sqrtf(ddx * ddx + ddy * ddy) < R - 2.0f) ML.g[y][x] = ML.g[y][x] == MG_INK ? MG_FALL_INK : MG_FALL_MID;
    }
  }
}

// One step. settle: the melting is over, so whatever is left lets go and the goo is tidied into the puddle's shape
// (cx: its middle column, full: its half width), ready for the dropper.
void meltStep(bool settle, int cx, int full) {
  ML.steps++;
  const int FL = MH - 1;
  // ML_BALL: the face inside drops, all of a piece, to the bottom of the ball. There it melts (from its top down, the
  // goo pooling in the ball), and only then does the ball itself go, from the top, letting it all out.
  if (ML.ball && !ML.landed && ML.steps >= 6) {
    auto falling = [](uint8_t c) { return c == MG_FALL_INK || c == MG_FALL_MID; };
    bool can = false, any = false;
    if (!settle) {
      can = true;
      for (int y = 0; y < MH && can; y++) for (int x = 0; x < MW; x++) {
        if (!falling(ML.g[y][x])) continue;
        any = true;
        if (y + 1 >= MH || (ML.g[y + 1][x] != MG_EMPTY && !falling(ML.g[y + 1][x]))) { can = false; break; }
      }
    }
    if (can && any) {
      for (int y = MH - 2; y >= 0; y--) for (int x = 0; x < MW; x++) if (falling(ML.g[y][x])) { ML.g[y + 1][x] = ML.g[y][x]; ML.g[y][x] = MG_EMPTY; }
    } else {
      ML.landed = true;
      int fy0 = MH, fy1 = 0;
      for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (falling(ML.g[y][x])) { if (y < fy0) fy0 = y; if (y > fy1) fy1 = y; }
      const int shell0 = ML.steps + 24;                                   // when the ball starts to go...
      const int span = MELT_BALL_END - shell0 < 8 ? 8 : MELT_BALL_END - shell0;   // ...and how many steps it has
      for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
        const uint8_t c = ML.g[y][x];
        if (falling(c)) {
          ML.g[y][x] = c == MG_FALL_INK ? MG_INK : MG_MID;
          const float v = fy1 > fy0 ? (float)(y - fy0) / (fy1 - fy0) : 0;
          ML.rel[y][x] = (uint8_t)(ML.steps + 4 + (int)(v * 14) + (int)(meltNoise(x, y) * 3));
        } else if (c == MG_INK || c == MG_MID) {
          const float v = ML.high > 1 ? (float)(y - ML.top) / (ML.high - 1) : 0;
          ML.rel[y][x] = (uint8_t)(shell0 + (int)((v < 0 ? 0 : v > 1 ? 1 : v) * span));
        }
      }
    }
  }
  // solid dots whose time has come turn to goo
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++)
    if ((ML.g[y][x] == MG_INK || ML.g[y][x] == MG_MID) && (settle || ML.rel[y][x] <= ML.steps)) ML.g[y][x] = MG_GOO;
  // sinking: the body goes down a row, its bottom row dissolving at the floor (goo it lands in is pushed up and runs off)
  if (ML.sinkEvery && !settle && ML.steps % ML.sinkEvery == 0) {
    for (int y = MH - 1; y >= 0; y--) for (int x = 0; x < MW; x++) {
      const uint8_t c = ML.g[y][x];
      if (c != MG_INK && c != MG_MID) continue;
      if (y >= FL - 1) { ML.g[y][x] = MG_GOO; continue; }
      const uint8_t below = ML.g[y + 1][x];
      if (below == MG_INK || below == MG_MID) continue;   // (resting on something solid)
      ML.g[y + 1][x] = c; ML.g[y][x] = below;
    }
  }
  // nothing hangs in the air: solid dots no longer joined (through other solid dots) to something standing on the
  // floor let go too (an eye or a tuft left behind when what held it up has melted)
  if (!settle && !ML.sinkEvery) {   // (a sinking body goes down whole: nothing of it is left behind)
    static uint8_t held[MH][MW];
    static int16_t stack[MH * MW];
    memset(held, 0, sizeof held);
    int n = 0;
    auto solid = [](uint8_t c) { return c == MG_INK || c == MG_MID; };
    for (int x = 0; x < MW; x++) for (int y = FL; y >= 0; y--) {   // each column: solid dots standing on the floor (they stand a row above the bottom one) or on a full column of goo
      if (ML.g[y][x] == MG_EMPTY) { if (y == FL) continue; break; }
      if (solid(ML.g[y][x]) && !held[y][x]) { held[y][x] = 1; stack[n++] = (int16_t)(y * MW + x); }
    }
    while (n > 0) {
      const int at = stack[--n], x = at % MW, y = at / MW;
      for (int dy2 = -1; dy2 <= 1; dy2++) for (int dx2 = -1; dx2 <= 1; dx2++) {
        const int nx = x + dx2, ny = y + dy2;
        if (nx < 0 || nx >= MW || ny < 0 || ny >= MH || held[ny][nx] || !solid(ML.g[ny][nx])) continue;
        held[ny][nx] = 1; stack[n++] = (int16_t)(ny * MW + nx);
      }
    }
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) if (solid(ML.g[y][x]) && !held[y][x]) ML.g[y][x] = MG_GOO;
  }
  // the goo runs: straight down, else down a slope, else along toward the nearest drop
  const bool l2r = ML.steps & 1;
  for (int y = FL - 1; y >= 0; y--) for (int i = 0; i < MW; i++) {
    const int x = l2r ? i : MW - 1 - i;
    if (ML.g[y][x] != MG_GOO) continue;
    if (ML.g[y + 1][x] == MG_EMPTY) { ML.g[y + 1][x] = MG_GOO; ML.g[y][x] = MG_EMPTY; continue; }
    const int dir = (meltHash((uint32_t)(x * 31 + y * 17 + ML.steps * 7)) & 1) ? 1 : -1;
    bool moved = false;
    for (int k = 0; k < 2 && !moved; k++) {
      const int d = k ? -dir : dir, nx = x + d;
      if (nx < ML.x0 || nx >= ML.x1) continue;
      if (ML.g[y][nx] == MG_EMPTY && ML.g[y + 1][nx] == MG_EMPTY) { ML.g[y + 1][nx] = MG_GOO; ML.g[y][x] = MG_EMPTY; moved = true; }
    }
    for (int k = 0; k < 2 && !moved; k++) {
      const int d = k ? -dir : dir;
      for (int j = 1; j <= 8; j++) {
        const int nx = x + d * j;
        if (nx < ML.x0 || nx >= ML.x1 || ML.g[y][nx] != MG_EMPTY) break;
        if (ML.g[y + 1][nx] == MG_EMPTY) { ML.g[y][x + d] = (uint8_t)(MG_GOO | MG_MOVED); ML.g[y][x] = MG_EMPTY; moved = true; break; }
      }
    }
  }
  for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) ML.g[y][x] &= (uint8_t)~MG_MOVED;
  if (!settle) return;
  // tidy up: a dot a step leaves from outside the puddle's shape (the top first), and a hole in it fills (the middle first)
  auto inPuddle = [&](int x, int y) {
    if (y == FL) return x >= cx - full && x < cx + full;
    return y == FL - 1 && full > 2 && x >= cx - full + 2 && x < cx + full - 2;
  };
  for (int y = 0; y < MH; y++) {
    bool done = false;
    for (int x = 0; x < MW && !done; x++) if (ML.g[y][x] == MG_GOO && !inPuddle(x, y)) { ML.g[y][x] = MG_EMPTY; done = true; }
    if (done) break;
  }
  for (int y = FL; y >= FL - 1; y--) {
    bool done = false;
    for (int j = 0; j < MW && !done; j++) {
      const int x = cx + ((j & 1) ? -(j / 2) - 1 : j / 2);
      if (x >= 0 && x < MW && inPuddle(x, y) && ML.g[y][x] == MG_EMPTY) { ML.g[y][x] = MG_GOO; done = true; }
    }
    if (done) break;
  }
}
}  // namespace

void Game::screenEnding() {
  // Every life ends the same way: they melt into a puddle of goo and the dropper comes down over it. Then it's up to
  // you: squeeze the bulb and let go, three times, to suck the puddle up (each squeeze takes a third of it, the last
  // one just like the others). The dropper rises and the name page opens;
  // "Let's goo!" leads to the opening scene, where one tap squeezes out the new blob.
  const int idle = lookSprite(form());
  const int w = spriteW(idle), h = spriteH(idle), cy = FLOOR - h;
  const float t = scrT_;
  const bool recycled = anArg_ == END_RECYCLED;
  const int cx = (MW - w) / 2;
  const int dw = spriteW(SPR_DROPPER), dh = spriteH(SPR_DROPPER), dx0 = (MW - dw) / 2, tipX = dx0 + dw / 2;
  const int lowY = FLOOR - 1 - dh;                                         // dropper's tip just above the puddle
  // T_GULP: how long a squeeze's goo takes to go up. T_RISE / T_UP: after the last squeeze, when the dropper starts up and is up
  constexpr float T_MELT = 0.8f, T_POOL = 5.4f, T_GULP = 0.5f, T_RISE = 0.9f, T_UP = ENDING_UP_AT;
  const bool waiting = t >= ENDING_WAIT_AT && suckAt_ < 0;                 // the dropper is down, waiting for you

  // your finger: press squeezes the bulb, letting go sucks some goo up. Every squeeze is a press of its own: it
  // counts once the finger has really lifted (a touch that drops out for a frame under a held finger is not three
  // squeezes).
  int dx, dy;
  if (waiting) {
    if (in.pressed && !squeezing_ && inMatrix(in.px, in.py, dx, dy)) { squeezing_ = true; liftT_ = 0; sound(SND_STRETCH); }
    if (squeezing_) {
      liftT_ = in.down ? 0 : liftT_ + dt;
      if (liftT_ >= 0.08f) {
        squeezing_ = false; liftT_ = 0; endPulls_++; pullAt_ = t; sound(SND_POOF);
        if (endPulls_ >= ENDING_PULLS) { suckAt_ = t; sound(SND_BLOW); }   // that was the last of it
      }
    }
  }
  if (t >= T_MELT && t - dt < T_MELT) sound(SND_MELT);                     // they start to melt
  const float s = suckAt_ < 0 ? -1 : t - suckAt_;                          // seconds since the last squeeze
  // The dropper is back up top with the goo inside: on to the name page. It waits for a finger still on the glass to
  // lift first, so a press that began here can't land on a key there.
  if (s >= T_UP && !in.down) { pickName(); setScreen(S_SETUP_NAME); return; }

  int pool = 0;                                                            // puddle half-width
  const int full = w / 2 + 4;
  // The melt: their own dots turn to goo and run down into the puddle (see the melt, above). T_SETTLE on, whatever
  // is left lets go and the goo is tidied into the puddle the dropper will find.
  constexpr float T_SETTLE = T_POOL - 1.7f;
  if (t < T_POOL) {
    if (t - dt <= 0.0001f) ML.steps = -1;                                  // a new ending
    if (ML.steps < 0) {
      drawBlob(cx, cy, false, 1, false);                                   // (eyes closed)
      const MeltStyle st = meltStyleFor(form(), anArg_);
      meltStart(m_, cx, cy, w, h, st, anArg_ == END_SAD ? 2.8f : 2.3f, MW / 2 - full, MW / 2 + full);
      m_.clear();
    }
    const int want = t < T_MELT ? 0 : (int)((t - T_MELT) * MELT_HZ);
    while (ML.steps < want) meltStep((ML.steps + 1) >= (int)((T_SETTLE - T_MELT) * MELT_HZ), MW / 2, full);
    for (int y = 0; y < MH; y++) for (int x = 0; x < MW; x++) {
      const uint8_t c = ML.g[y][x];
      if (c) m_.set(x, y, c == MG_INK || c == MG_FALL_INK ? SH_INK : SH_MID);
    }
    if (t >= T_MELT && t < T_MELT + 2.0f) {
      if (recycled) for (int i = 0; i < 2; i++) {                          // a recycled fella goes out sparkling
        const int sy = cy + (int)((t - T_MELT) * 3) - 3 - (int)(fmodf(t * 5 + i * 2.5f, 5.0f));
        if (sy > 5) m_.sprite(i ? cx + w - 2 : cx - 2, sy, SPR_SPARK);
      }
      if (anArg_ == END_SICK && ((int)(t * 4) & 1)) m_.sprite(clampInt(cx + w, 0, MW - 7), clampInt(cy - 2, 0, MH), SPR_SKULL);
    }
    const char* why = anArg_ == END_DISSOLVED ? "OVERFED" : anArg_ == END_SICK ? "TOO SICK" : anArg_ == END_SAD ? "TOO SAD"
                    : anArg_ == END_RAN_AWAY ? "NO TRUST" : "THANK YOU";
    bool room = true;                                                      // (a tall fella stands where the words go: they wait for it to sink)
    for (int y = 0; y < 6 && room; y++) for (int x = 0; x < MW; x++) if (ML.g[y][x]) { room = false; break; }
    if (room) m_.smallCenter(0, t < 1.6f ? (recycled ? "BYE BYE" : "OH NO") : why);
  } else {                                                                // each squeeze takes a third of it, the last one too
    float rem = 1.0f;
    if (endPulls_ > 0) rem = 1.0f - ((endPulls_ - 1) + (t - pullAt_ >= T_GULP ? 1.0f : (t - pullAt_) / T_GULP)) / (float)ENDING_PULLS;
    pool = (int)(full * rem + 0.5f);
  }
  if (pool > 0) {                                                          // the puddle of goo
    m_.rect(MW / 2 - pool, FLOOR, pool * 2, 1, SH_MID);
    if (pool > 2) m_.rect(MW / 2 - pool + 2, FLOOR - 1, pool * 2 - 4, 1, SH_MID);
  }
  if (t >= T_POOL) {
    const int x = dx0;
    int y = lowY, spr = SPR_DROPPER;
    if (t < ENDING_WAIT_AT) y = -dh + (int)((t - T_POOL) / (ENDING_WAIT_AT - T_POOL) * (lowY + dh));   // coming down
    else if (s < T_RISE) {                                                 // waiting for your squeezes (and the last one going up, the same way)
      if (squeezing_) spr = SPR_DROPPER_SQ;
      for (int i = 0; i < endPulls_; i++) m_.set(tipX, y + dh - 2 - i, SH_MID);   // goo already in the glass
      if (s < 0 && fmodf(t, 1.0f) < 0.7f) m_.small(0, 3, "PUSH");           // blinks beside the bulb
      for (int i = 0; i < ENDING_PULLS; i++) m_.rect(i * 3, 9, 2, 2, i < endPulls_ ? SH_INK : SH_MID);   // squeezes so far
    } else if (s < T_UP) y = lowY - (int)((s - T_RISE) / (T_UP - T_RISE) * (lowY - 2));
    else y = 2;                                                            // up top (a finger is still down: see above)
    if (s >= T_RISE) for (int i = 0; i < ENDING_PULLS; i++) m_.set(tipX, y + dh - 2 - i, SH_MID);   // the goo, in the glass
    m_.sprite(x, y, spr);
  }
}

// ---------------------------------------------------------------------------------------------
// tests / web page shortcuts
// ---------------------------------------------------------------------------------------------
void Game::debugAct(int which) {
  if (!sv.hasBlob) return;
  if (scr == S_ANIM && an_ == AN_MEDS && anT_ < anLen_) return;   // (not even the web page's buttons cut the medicine short)
  switch (which) {
    case -1: setScreen(S_MAIN); break;
    case 0: case 1: { bool o = false; pet.d.hunger = 30; pet.feed(which ? FOOD_TREAT : FOOD_KIBBLE, o); startAnim(which ? AN_EAT_SNACK : AN_EAT_MEAL, eatSecs()); break; }
    case 2: startScrub(); break;
    case 4: pet.getSick(SICK_BUG); setScreen(S_MAIN); break;   // make them sick (a bug: it isn't counted against them), to see the medicine
    case 3: if (an_ != AN_MEDS) { const bool was = pet.vetVisit(); startAnim(AN_MEDS, medsSecs(pet.sick() || !was), was ? pet.sickStack() : -1); } break;   // (-1: they weren't sick, so no getting better to show)
    case 5: memset(&dg_, 0, sizeof dg_); setScreen(S_DODGE); break;
    case 6: meterPage_ = 0; setScreen(S_METER); break;
    case 7: setFrom_ = S_MAIN; setPage_ = 0; setScreen(S_SETTINGS); break;
    case 8: if (pet.d.age < DROP_AGE) squeezeOut(); break;   // squeeze the dropper
    case 11: memset(&jp_, 0, sizeof jp_); setScreen(S_JUMP); break;
    case 12: memset(&orb_, 0, sizeof orb_); setScreen(S_ORBIT); break;
    case 13: startPop(); break;
    case 14: startYeet(); break;
    default: break;
  }
}

}  // namespace lf
