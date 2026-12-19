// Full-screen pages (still 4 shades): first-time setup, settings, confirmations.
#include "game.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

namespace lf {

static int daysInMonth(int y, int m) {
  static const int dm[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  int d = dm[(m - 1) % 12];
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) d = 29;
  return d;
}

bool Game::tapIn(int x, int y, int w, int h) const {
  return in.tap && in.px >= x && in.px < x + w && in.py >= y && in.py < y + h;
}

bool Game::pageButton(Frame& f, int x, int y, int w, int h, const char* label, bool enabled, int reach) {
  // The touch area. A lone button is given some reach around it, and one at the foot of the page takes everything
  // below it too: touch panels read poorly along their edges, so a press on a low button can land under it.
  const int x0 = x - reach, x1 = x + w + reach, y0 = y - reach, y1 = (reach && y + h >= H - 30) ? H : y + h + reach;
  auto hit = [&](int px, int py) { return px >= x0 && px < x1 && py >= y0 && py < y1; };
  // (where the finger went down, or where it rested: a fingertip lands on its edge and rolls flat, see iconTapped)
  const bool on = hit(in.px, in.py) || (reach && hit(in.ax, in.ay));
  const bool press = enabled && in.down && on;
  if (press) { f.rect(x, y, w, h, SH_INK); }
  f.roundFrame(x, y, w, h, enabled ? SH_INK : SH_FAINT);
  f.textCenter(x + w / 2, y + (h - 7) / 2, label, press ? SH_BG : (enabled ? SH_INK : SH_MID));
  if (enabled && in.tap && on) { sound(SND_TAP); return true; }
  return false;
}

// ---------------------------------------------------------------------------------------------
// clock: tap above a number to raise it, below to lower it
// ---------------------------------------------------------------------------------------------
void Game::pageClock(Frame& f) {
  f.textCenter(W / 2, 16, "SET CLOCK", SH_INK, 2);
  // (The clock chip keeps two digits of the year, so 2099 is the last it can hold: past the end of that year it rolls
  // over to a date the game rejects, and the clock has to be set again. The page stops a few years short of that.)
  constexpr int CLOCK_YEAR_MIN = 2026, CLOCK_YEAR_MAX = 2096;
  int* c = clockSel_;
  if (c[0] > CLOCK_YEAR_MAX) c[0] = CLOCK_YEAR_MAX;
  if (c[0] < CLOCK_YEAR_MIN) c[0] = CLOCK_YEAR_MIN;
  char b[24];
  // field boxes: {x, y, w, h, index, min, max}
  struct Fld { int x, y, w, h, i, lo, hi; };
  const int dy = 62, ty = 126;
  const Fld flds[5] = {
    {32, dy, 47, 14, 0, CLOCK_YEAR_MIN, CLOCK_YEAR_MAX}, {92, dy, 23, 14, 1, 1, 12}, {128, dy, 23, 14, 2, 1, 31},
    {48, ty, 35, 21, 3, 0, 23}, {102, ty, 35, 21, 4, 0, 59}};
  snprintf(b, sizeof b, "%04d-%02d-%02d", c[0], c[1], c[2]);
  f.text(32, dy, b, SH_INK, 2);
  snprintf(b, sizeof b, "%02d:%02d", c[3], c[4]);
  f.text(48, ty, b, SH_INK, 3);
  // which arrow (if any) is the finger on right now?
  int holdFld = -1, holdDir = 0;
  if (in.down) {
    for (int k = 0; k < 5; k++) {
      const Fld& fl = flds[k];
      if (in.px < fl.x - 4 || in.px >= fl.x + fl.w + 4) continue;
      if (in.py >= fl.y - 22 && in.py < fl.y + fl.h / 2) { holdFld = k; holdDir = 1; }
      else if (in.py >= fl.y + fl.h / 2 && in.py < fl.y + fl.h + 22) { holdFld = k; holdDir = -1; }
    }
  }
  bool step = false, landed = false;
  if (holdFld < 0) { clockHoldFld_ = -1; clockHoldDir_ = 0; clockHoldT_ = 0; }
  else if (holdFld != clockHoldFld_ || holdDir != clockHoldDir_) {   // finger just landed (or slid to another arrow)
    clockHoldFld_ = holdFld; clockHoldDir_ = holdDir; clockHoldT_ = 0; step = true; landed = true;
  } else {
    const float before = clockHoldT_;
    clockHoldT_ += dt;
    const float delay = 0.45f;                                         // then it speeds up the longer you hold
    if (clockHoldT_ >= delay) {
      const float rate = clockHoldT_ > 2.0f ? 0.05f : (clockHoldT_ > 1.0f ? 0.1f : 0.18f);
      if (before < delay || (int)((clockHoldT_ - delay) / rate) != (int)((before - delay) / rate)) step = true;
    }
  }
  if (step) {
    const Fld& fl = flds[clockHoldFld_];
    const int hi = fl.i == 2 ? daysInMonth(c[0], c[1]) : fl.hi;
    if (clockHoldDir_ > 0) c[fl.i] = c[fl.i] >= hi ? fl.lo : c[fl.i] + 1;
    else c[fl.i] = c[fl.i] <= fl.lo ? hi : c[fl.i] - 1;
    if (landed) sound(SND_KEY);   // click on the first press only (the finger landing); the repeats stay quiet
  }
  for (const Fld& fl : flds) {
    const char up[2] = {30, 0}, dn[2] = {31, 0};
    f.textCenter(fl.x + fl.w / 2, fl.y - 12, up, SH_MID);
    f.textCenter(fl.x + fl.w / 2, fl.y + fl.h + 5, dn, SH_MID);
  }
  const int dim = daysInMonth(c[0], c[1]);
  if (c[2] > dim) c[2] = dim;
  f.textCenter(W / 2, 92, "date", SH_FAINT);
  if (clockFromCall_) f.textCenter(W / 2, 36, "UP ALL NIGHT?", SH_MID);   // (CLOCK?: the morning after a night of wake-ups)
  const bool fromSettings = clockNext_ == S_SETTINGS || clockFromCall_;   // (both can be cancelled)
  if (fromSettings && pageButton(f, 22, 182, 66, 26, "CANCEL", true, 4)) { clockFromCall_ = false; setScreen(clockNext_); return; }
  if (pageButton(f, fromSettings ? 96 : 52, 182, fromSettings ? 66 : 80, 26, "OK", true, fromSettings ? 4 : 10)) {
    DateTime d = {(uint16_t)c[0], (uint8_t)c[1], (uint8_t)c[2], (uint8_t)c[3], (uint8_t)c[4], 0};
    plat->rtcSet(d);
    sv.clockSet = 1;
    turboOffset_ = 0;
    sv.fallbackClock = toEpoch(d) - nowMs / 1000;
    updateClock();
    clockFromCall_ = false;
    // CLOCK? answered (from the call icon or from Settings): it was the clock's fault, so last night's wake-ups are
    // forgiven and the trust they cost comes back. Once a fella.
    if (sv.nightFlags & NF_CLOCK_ASK) {
      pet.d.resent = pet.d.resent - sv.wakeLoss < 0 ? 0 : pet.d.resent - sv.wakeLoss;
      sv.wakeLoss = 0;
      sv.nightFlags = (uint8_t)((sv.nightFlags & ~NF_CLOCK_ASK) | NF_FORGIVEN);
      sound(SND_COO_SOFT); say("THANKS!", 2.5f);
    }
    // The clock was lost while the device was off (battery out, or a date the clock chip can't hold): the time away
    // couldn't be worked out at the start, so it is now, from the time just given. (It used to cost nothing.)
    if (catchUpOwed_) {
      catchUpOwed_ = false;
      applyOfflineCatchUp();
      if (offlineEnding_) { const int e = offlineEnding_; offlineEnding_ = 0; endLife(e); return; }
    }
    autosave(true);
    if (clockNext_ == S_SETUP_NAME) { titleBar_ = -1; setScreen(S_TITLE); }   // a brand new device: the title comes first
    else setScreen(clockNext_);
  }
}


// ---------------------------------------------------------------------------------------------
// title: shown once the clock is set on a brand new device. "LiL FeLLa" drops in a letter at a time, then rides
// a wave; all ten Lil Fellas parade past, hopping in step. Everything repeats every 20 s (8 bars of the tune),
// so the loop has no seam. Tap to start.
// ---------------------------------------------------------------------------------------------
static float wrapf(float a, float b) { a = fmodf(a, b); return a < 0 ? a + b : a; }
static float bounceOut(float u) {
  const float n = 7.5625f, d = 2.75f;
  if (u < 1 / d) return n * u * u;
  if (u < 2 / d) { u -= 1.5f / d; return n * u * u + 0.75f; }
  if (u < 2.5f / d) { u -= 2.25f / d; return n * u * u + 0.9375f; }
  u -= 2.625f / d; return n * u * u + 0.984375f;
}
// a sprite stretched to sx by sy, centred on cx and standing on by (the hop's squash and stretch).
// flip = it walks to the right. Most of them are drawn looking left (or straight at you); Jelly is drawn looking
// right, so it is turned the other way round to keep its face pointing where it is going.
static void titleSprite(Frame& f, int id, float cx, float by, float sx, float sy, uint8_t ink, bool flip) {
  if (id == SPR_AD_JELLY) flip = !flip;
  const Sprite& sp = SPRITES[id];
  const int dw = (int)lroundf(sp.w * sx), dh = (int)lroundf(sp.h * sy);
  if (dw < 1 || dh < 1) return;
  const int x0 = (int)lroundf(cx - dw / 2.0f), y0 = (int)lroundf(by - dh);
  for (int j = 0; j < dh; j++) {
    const int r = (int)((j + 0.5f) / dh * sp.h);
    for (int i = 0; i < dw; i++) {
      int c = (int)((i + 0.5f) / dw * sp.w);
      if (flip) c = sp.w - 1 - c;
      const uint8_t v = sp.px[r * sp.w + c];
      if (v) f.set(x0 + i, y0 + j, v == 4 ? (uint8_t)(ink > 1 ? ink - 1 : 1) : ink);
    }
  }
}
// The title tune: one bar (2.5 s) at a time, so it stops within a bar when it is no longer asked for. It plays on the
// title page and carries on over the name page that follows it.
void Game::titleTune(float t) {
  const int bar = (int)(t / 2.5f);
  if (bar != titleBar_) { titleBar_ = bar; sound((Sound)(SND_TITLE1 + bar % 8)); }
}


void Game::pageTitle(Frame& f) {
  static const uint8_t fellas[10] = {SPR_AD_LOAF, SPR_AD_PUDDLE, SPR_AD_JELLY, SPR_AD_DANGO, SPR_AD_PUFF,
                                     SPR_AD_MARSHY, SPR_AD_BOOP, SPR_AD_FUBZ, SPR_AD_NIMBUS, SPR_AD_BALLBOI};
  constexpr float BEAT = 0.625f;   // (four to a bar of the tune: titleTune)
  const float t = scrT_;
  titleTune(t);
  // bubbles drifting up
  for (int i = 0; i < 7; i++) {
    const float y = 240 - wrapf(i * 37 + t * ((i & 1) ? 26 : 13), 260), x = 14 + i * 26 + 6 * sinf(2 * PI_F * t / 5 + i);
    f.ring((int)lroundf(x), (int)lroundf(y), 3 + i % 3, SH_FAINT);
  }
  // the title
  static const char* const lines[2] = {"LiL", "FeLLa"};
  static const int lineY[2] = {22, 68};
  for (int l = 0, k = 0; l < 2; l++) {
    const int n = (int)strlen(lines[l]);
    for (int c = 0; c < n; c++, k++) {
      const float u = (t - 0.2f - k * 0.18f) / 0.7f;
      if (u <= 0) continue;
      const float y = u < 1 ? -50 + (lineY[l] + 50) * bounceOut(u) : lineY[l] + 3 * sinf(2 * PI_F * t / (BEAT * 2) - k * 0.7f);
      const char ch[2] = {lines[l][c], 0};
      f.text(W / 2 - (n * 30 - 5) / 2 + c * 30, (int)lroundf(y), ch, SH_INK, 5);
    }
  }
  // far row: small and grey, strolling right
  f.hline(0, 150, W, SH_FAINT);
  for (int i = 0; i < 10; i++) {
    const float x = wrapf(i * 30 + t * 15, 300) - 30, p = wrapf(t / BEAT + i * 0.37f, 1);
    titleSprite(f, fellas[(i * 3) % 10], x, 150 - 12 * p * (1 - p), 1, 1, SH_MID, true);
  }
  // near row: big, hopping left in a wave, squashing as they land
  f.hline(0, 196, W, SH_INK);
  for (int i = 0; i < 12; i++) f.set((int)wrapf(i * 16 - t * 23, 192) - 4, 198, SH_MID);
  for (int i = 0; i < 10; i++) {
    const float x = wrapf(i * 46 - t * 23, 460) - 40, p = wrapf(t / BEAT + i * 0.5f, 1);
    if (x > W + 30) continue;
    const float sq = p < 0.18f ? 1 - p / 0.18f : p > 0.9f ? (p - 0.9f) / 0.1f * 0.5f : -0.4f * sinf(PI_F * (p - 0.18f) / 0.72f);
    titleSprite(f, fellas[i], x, 196 - 56 * p * (1 - p), 2 * (1 + 0.14f * sq), 2 * (1 - 0.14f * sq), SH_INK, false);
  }
  if (t > 2.5f && wrapf(t, BEAT * 2) < BEAT * 1.5f) f.textCenter(W / 2, 211, "TAP TO START", SH_MID);
  if (in.tap) { sound(SND_MENU); tuneOn_ = true; tuneT_ = t; setScreen(S_SETUP_NAME); }   // (the tune plays on while the name is picked)
}
// ---------------------------------------------------------------------------------------------
void Game::pageName(Frame& f) {
  // the title tune plays while the name is picked: carried on from the title page, or started here (after an ending,
  // a new blob from Settings, or a restart with no fella)
  if (!tuneOn_) { tuneOn_ = true; tuneT_ = 0; titleBar_ = -1; }
  tuneT_ += dt; titleTune(tuneT_);
  // type a name on the keyboard (up to 10 letters), or take a random one; then "Let's goo!"
  static const int MAXN = 10;
  int len = (int)strlen(nameBuf_);
  f.roundFrame(12, 6, W - 24, 26, SH_INK);
  if (len) f.textCenter(W / 2, 12, nameBuf_, SH_INK, 2);
  else f.textCenter(W / 2, 14, "type a name", SH_FAINT);
  // letters A-Z, then delete and space: 7 keys across
  static const char LET[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  const int kw = 22, kh = 20, gx = 2, gy = 2, x0 = (W - (7 * kw + 6 * gx)) / 2, y0 = 38;
  for (int i = 0; i < 28; i++) {
    const int x = x0 + (i % 7) * (kw + gx), y = y0 + (i / 7) * (kh + gy);
    char lab[4] = {0, 0, 0, 0};
    if (i < 26) lab[0] = LET[i]; else if (i == 26) { lab[0] = 'D'; lab[1] = 'E'; lab[2] = 'L'; } else lab[0] = '_';
    if (!pageButton(f, x, y, kw, kh, lab)) continue;
    if (nameFresh_) { len = 0; nameBuf_[0] = 0; nameFresh_ = false; if (i == 26) continue; }   // the first key starts a name of your own
    if (i == 26) { if (len) nameBuf_[--len] = 0; }
    else if (len < MAXN && !(i == 27 && (!len || nameBuf_[len - 1] == ' '))) {
      char c = i == 27 ? ' ' : (char)(LET[i] + ((!len || nameBuf_[len - 1] == ' ') ? 0 : 32));   // Capital first letters
      nameBuf_[len++] = c; nameBuf_[len] = 0;
    }
  }
  if (pageButton(f, 22, 130, 140, 28, "Random name")) { pickName(); }
  bool any = false;
  for (int i = 0; i < len; i++) if (nameBuf_[i] != ' ') any = true;
  // (reach 10, as the clock's OK before it: it is the page's bottom button, so it also takes everything under it, and
  // a fingertip that lands a little off still counts. Its reach upward stops at y 158, where Random name ends.)
  if (pageButton(f, 22, 168, 140, 28, "Let's goo!", any, 10)) {
    while (len && nameBuf_[len - 1] == ' ') nameBuf_[--len] = 0;
    newPet();
    tuneOn_ = false;   // the tune stops here (the bar that is playing rings out)
    setScreen(S_MAIN);
  }
}

// ---------------------------------------------------------------------------------------------
// Settings opens with a long press on the LCD: from the home screen (the dropper waiting for its push included), in
// the middle of any animation (the fall from the dropper, the medicine, eating, growing) and during an ending.
// An animation or ending is frozen meanwhile, and Back picks it up exactly where it stopped.
void Game::openSettings() {
  setFrom_ = scr; setFromT_ = scrT_;
  squeezing_ = false;   // (an ending: the press that opened Settings is not a squeeze of the dropper)
  sound(SND_MENU);
  setPage_ = 0;
  setScreen(S_SETTINGS);
}

void Game::leaveSettings() {
  const Screen from = setFrom_;
  setFrom_ = S_MAIN;
  if (from == S_ENDING && !sv.hasBlob) { setScreen(S_ENDING); scrT_ = setFromT_; }
  else if (from == S_ANIM && sv.hasBlob && an_ != AN_NONE && anT_ < anLen_) setScreen(S_ANIM);
  else setScreen(sv.hasBlob ? S_MAIN : S_SETUP_NAME);
}

void Game::pageSettings(Frame& f) {
  // (The developer options, Speed, Stage select and LEVEL UP, are on a page of their own: see pageDev.)
  // three short pages of four tall rows, so each one is easy to hit with a finger; the two that wipe things are on
  // the last page, with Battery under them. Under the rows, on every page, the BACK and MORE buttons sit side by side.
  enum Act { A_NONE, A_SOUND, A_BRIGHT, A_SCREEN, A_AUTOOFF, A_FRIENDS, A_JOURNAL, A_CLOCK, A_NEWBLOB, A_ERASE, A_BATTERY, A_CARE, A_ABOUT };
  static const Act pages[3][SETTINGS_ROWS] = {
    {A_SOUND, A_BRIGHT, A_SCREEN, A_AUTOOFF},
    {A_FRIENDS, A_JOURNAL, A_CLOCK, A_ABOUT},
    {A_NEWBLOB, A_ERASE, A_BATTERY, A_CARE}};
  static const char* const vol[6] = {"0 OFF", "1", "2", "3", "4", "5 MAX"};
  if (setPage_ < 0 || setPage_ > 2) setPage_ = 0;
  const Act* acts = pages[setPage_];
  int n = 0; while (n < SETTINGS_ROWS && acts[n] != A_NONE) n++;
  char title[20]; snprintf(title, sizeof title, "SETTINGS %d/3", setPage_ + 1);
  f.textCenter(W / 2, 8, title, SH_INK);
  if (n < SETTINGS_ROWS) {   // the version, where a page has room for it (it is on the About page too)
    char ver[16]; snprintf(ver, sizeof ver, "v%s", LF_VERSION);
    f.textCenter(W / 2, (SETTINGS_Y0 + n * SETTINGS_STEP + SETTINGS_NAV_Y - 7) / 2, ver, SH_MID);
  }
  for (int i = 0; i < n; i++) {
    const Act a = acts[i];
    char val[12] = "";
    const char* lab = "";
    switch (a) {
      case A_SOUND: lab = "Sound"; snprintf(val, sizeof val, "%s", vol[sv.volume > 5 ? 2 : sv.volume]); break;
      case A_BRIGHT: lab = "Brightness"; snprintf(val, sizeof val, "%d", sv.brightness); break;
      case A_SCREEN: lab = "Screen"; snprintf(val, sizeof val, "%s", sv.eq[0] == 1 ? "AMOLED" : "LCD"); break;
      case A_AUTOOFF: lab = "Auto off"; snprintf(val, sizeof val, "%s", sv.eq[2] == 1 ? "Never" : sv.eq[2] == 2 ? "15 Sec" : sv.eq[2] == 3 ? "30 Sec" : sv.eq[2] == 4 ? "1 Min" : "5 Sec"); break;
      case A_FRIENDS: lab = "Old friends"; snprintf(val, sizeof val, "%d >", sv.hallCount); break;
      case A_JOURNAL: { int tot = 0; const int got = journalCount(-1, &tot); lab = "Journal"; snprintf(val, sizeof val, "%d/%d >", got, tot); break; }
      case A_CLOCK: lab = "Clock"; snprintf(val, sizeof val, plat->clockFromHost() ? "%02d:%02d AUTO" : "%02d:%02d", hour, minute); break;
      case A_NEWBLOB: lab = "New blob"; break;
      case A_ERASE: lab = "Erase everything"; break;
      case A_BATTERY: {   // the level, when there is one to read; it opens the page of battery-use numbers
        const int pc = plat->batteryPercent(); lab = "Battery";
        if (pc >= 0) snprintf(val, sizeof val, "%d%% >", pc > 100 ? 100 : pc); else snprintf(val, sizeof val, ">");
        break;
      }
      case A_CARE: lab = "Battery care"; snprintf(val, sizeof val, "%s", sv.eq[3] == 0 ? "ON" : "OFF"); break;
      case A_ABOUT: lab = "About"; snprintf(val, sizeof val, ">"); break;
      case A_NONE: break;
    }
    const int y = SETTINGS_Y0 + i * SETTINGS_STEP;
    const bool press = in.down && in.py >= y && in.py < y + SETTINGS_ROW_H && in.px >= 16 && in.px < W - 16;
    if (press) f.rect(16, y, W - 32, SETTINGS_ROW_H, SH_INK);
    const uint8_t fg = press ? SH_BG : SH_INK;
    const int ty = y + (SETTINGS_ROW_H - 7) / 2;
    f.text(24, ty, lab, fg);
    f.text(W - 24 - Frame::textWidth(val), ty, val, press ? SH_BG : SH_MID);
    if (i < n - 1) f.hline(24, y + SETTINGS_STEP - 2, W - 48, SH_FAINT);
    if (!tapIn(16, y, W - 32, SETTINGS_ROW_H)) continue;
    sound(SND_TAP);
    switch (a) {
      // Sound and Brightness both go up a step with each tap, then round again: Sound 4, 5 MAX, 0 OFF, 1, 2, 3;
      // Brightness 4, 5, 1, 2, 3 (it has no 0: a dark screen couldn't be tapped back). (Sound used to step down.)
      case A_SOUND: sv.volume = (uint8_t)((sv.volume + 1) % 6); sound(SND_COO_SOFT); break;
      case A_BRIGHT: sv.brightness = (uint8_t)(sv.brightness % 5 + 1); break;
      case A_SCREEN: sv.eq[0] = sv.eq[0] == 1 ? 0 : 1; break;
      case A_AUTOOFF: { static const uint8_t nxt[5] = {2, 0, 3, 4, 1}; sv.eq[2] = nxt[sv.eq[2] < 5 ? sv.eq[2] : 0]; break; }   // 5 Sec -> 15 -> 30 -> 1 Min -> Never
      case A_FRIENDS: friendsPage_ = 0; setScreen(S_FRIENDS); return;
      case A_JOURNAL: stageSelect_ = false; journalSel_ = -1; setScreen(S_JOURNAL); return;
      case A_CLOCK: {
        if (plat->clockFromHost()) { sound(SND_NOPE); break; }   // (the computer's clock: nothing to set)
        DateTime d = fromEpoch(epoch);
        clockSel_[0] = d.year; clockSel_[1] = d.month; clockSel_[2] = d.day; clockSel_[3] = d.hour; clockSel_[4] = d.minute;
        clockNext_ = S_SETTINGS; clockFromCall_ = false; setScreen(S_SETUP_CLOCK); return;
      }
      case A_NEWBLOB: confirm_ = CF_NEWBLOB; setScreen(S_CONFIRM); return;
      case A_ERASE: confirm_ = CF_ERASE; setScreen(S_CONFIRM); return;
      case A_BATTERY: setScreen(S_POWER); return;
      case A_CARE: sv.eq[3] = sv.eq[3] == 0 ? 1 : 0; plat->setBatteryCare(sv.eq[3] == 0); break;
      case A_ABOUT: setScreen(S_ABOUT); return;
      case A_NONE: break;
    }
    autosave(false);
  }
  // BACK (the page before; from page 1, out of Settings) and MORE (the next page), side by side under the rows
  const bool more = setPage_ < 2;
  if (pageButton(f, SETTINGS_BACK_X, SETTINGS_NAV_Y, more ? SETTINGS_NAV_W : W - 32, SETTINGS_ROW_H, "BACK")) {
    if (setPage_ > 0) { setPage_--; return; }
    autosave(true); leaveSettings(); return;
  }
  if (more && pageButton(f, SETTINGS_MORE_X, SETTINGS_NAV_Y, SETTINGS_NAV_W, SETTINGS_ROW_H, "MORE")) { setPage_++; return; }
}

// ---------------------------------------------------------------------------------------------
// About: who made it and the version (Settings page 2), in big letters.
// ---------------------------------------------------------------------------------------------
void Game::pageAbout(Frame& f) {
  f.textCenter(W / 2, 8, "ABOUT", SH_INK, 2);
  f.textCenter(W / 2, 34, "Made by", SH_MID);
  f.textCenter(W / 2, 48, "Squishy Pixel", SH_INK, 2);
  f.textCenter(W / 2, 66, "Studios", SH_INK, 2);
  f.textCenter(W / 2, 90, "squishypixelstudios.com", SH_MID);
  char b[24]; snprintf(b, sizeof b, "v%s", LF_VERSION);
  f.textCenter(W / 2, 116, "Lil Fella", SH_INK, 2);
  f.textCenter(W / 2, 136, b, SH_MID, 2);
  if (pageButton(f, ABOUT_BACK_X, ABOUT_BACK_Y, ABOUT_BACK_W, ABOUT_BTN_H, "BACK", true, 10)) setScreen(S_SETTINGS);
}

// ---------------------------------------------------------------------------------------------
// The developer options, two buttons side by side and a wide one under them, on a page of their own. The way in: Game::devHook, run before
// every page is drawn (a 3 s hold on the version number).
// Speed: timeScale. Stage select: stageSelect_ and Game::debugSetLook.
// LEVEL UP: Game::debugNextLevel, Game::debugLevelUp and devLevelUp_.
// ---------------------------------------------------------------------------------------------
void Game::pageDev(Frame& f) {
  f.textCenter(W / 2, 8, "DEVELOPER", SH_INK, 2);
  char b[24];
  const int x0 = ABOUT_X0, x1 = ABOUT_X1, y0 = ABOUT_DEV_Y, y1 = ABOUT_DEV_Y + ABOUT_BTN_H + ABOUT_GAP;
  // Speed: time runs faster (x1, x5, x100, x1000)
  static const int speeds[4] = {1, 5, 100, 1000};
  snprintf(b, sizeof b, "Speed x%d", timeScale);
  f.textCenter(W / 2, 44, timeScale == 1 ? "Time runs as usual" : "Time is running fast", timeScale == 1 ? SH_FAINT : SH_MID);
  if (pageButton(f, x0, y0, ABOUT_BTN_W, ABOUT_BTN_H, b)) { int k = 3; for (int j = 0; j < 4; j++) if (speeds[j] == timeScale) k = j; timeScale = speeds[(k + 1) % 4]; }
  // Stage select: the Journal's grid with every look shown; a tap makes the fella that look
  if (pageButton(f, x1, y0, ABOUT_BTN_W, ABOUT_BTN_H, "Stage select")) { stageSelect_ = true; journalSel_ = sv.hasBlob ? (int)form() : -1; setScreen(S_JOURNAL); return; }
  // LEVEL UP: grow up now, from the look they are: home, and the picker opens with what comes next
  const int next = debugNextLevel();
  if (pageButton(f, x0, y1, x1 + ABOUT_BTN_W - x0, ABOUT_BTN_H, "LEVEL UP", next != 0) && debugLevelUp()) { setFrom_ = S_MAIN; setScreen(S_MAIN); return; }
  static const char* const kNext[5] = {"", "Level up: Lil Blub", "Level up: Lil Blunkus", "Level up: Lil Fella", "Level up: Big Blorbus"};
  f.textCenter(W / 2, y1 + ABOUT_BTN_H + 6, next ? kNext[next] : !sv.hasBlob ? "Level up: no fella yet" : locked() ? "Level up: unlock first" : pet.d.age < DROP_AGE ? "Level up: in the dropper" : "Level up: fully grown", SH_FAINT);
  if (pageButton(f, ABOUT_BACK_X, ABOUT_BACK_Y, ABOUT_BACK_W, ABOUT_BTN_H, "BACK", true, 10)) setScreen(devFrom_ == S_SETTINGS ? S_SETTINGS : S_ABOUT);
}

// The way in to the developer page: hold a finger on the version number for DEV_HOLD_MS (on the About page, or on a
// Settings page that shows it). The finger that is still down then counts for nothing there: it is swallowed until it
// lifts (swallow_), so its release is not a tap on whatever button is under it.
constexpr int DEV_HOLD_MS = 3000;

void Game::devHook() {
  if (!in.down) return;
  int y0, y1;   // the version's touch band on this page (a little taller than the text)
  if (scr == S_ABOUT) { y0 = 128; y1 = 156; }   // (pageAbout: v1.x.y at y 136, scale 2)
  else if (scr == S_SETTINGS) {
    // (pageSettings: shown only where the page has room under its rows, at the same place it is drawn)
    static const int rows[3] = {4, 4, 3};   // rows on each Settings page (pageSettings' table)
    const int pg = setPage_ < 0 || setPage_ > 2 ? 0 : setPage_;
    const int n = rows[pg];
    if (n >= SETTINGS_ROWS) return;
    const int vy = (SETTINGS_Y0 + n * SETTINGS_STEP + SETTINGS_NAV_Y - 7) / 2;
    y0 = vy - 5; y1 = vy + 12;
  } else return;
  auto hit = [&](int x, int y) { return x >= W / 2 - 50 && x < W / 2 + 50 && y >= y0 && y < y1; };
  if (!hit(in.px, in.py) || !hit(in.x, in.y) || in.heldMs < DEV_HOLD_MS) return;
  devFrom_ = scr;
  sound(SND_TAP);
  setScreen(S_DEV);
  in.longDone = true;   // (the press can't end as a tap) ...
  swallow_ = true;      // ... and is not seen at all until it lifts
}

// The Battery page (Settings page 3): is the processor really sleeping with the screen off, and how fast is the battery going? (For
// tracking down battery drain on the device: leave it a few hours, then look.) Numbers since the device started.
void Game::pagePower(Frame& f) {
  f.textCenter(W / 2, 8, "BATTERY", SH_INK);
  Platform::PowerStats p;
  char b[40];
  if (!plat->powerStats(p)) {
    f.textCenter(W / 2, 80, "Only on the device.", SH_MID);
  } else {
    int y = 26;
    auto line = [&](const char* s, uint8_t sh) { f.text(10, y, s, sh); y += 12; };
    snprintf(b, sizeof b, "Up %luh %02lum", (unsigned long)(p.upS / 3600), (unsigned long)(p.upS / 60 % 60)); line(b, SH_INK);
    snprintf(b, sizeof b, "Asleep %lu%%", (unsigned long)(p.upS ? (uint64_t)p.asleepS * 100 / p.upS : 0)); line(b, SH_INK);
    snprintf(b, sizeof b, "Naps %lu", (unsigned long)p.naps); line(b, SH_MID);
    snprintf(b, sizeof b, " woke: touch %lu btn %lu", (unsigned long)p.napsTouch, (unsigned long)p.napsButton); line(b, SH_MID);
    // (on USB the screen-off loop runs 10 times a second, so the count is tenths of a second: shown as h:mm)
    snprintf(b, sizeof b, "Kept awake: USB %lu:%02lu", (unsigned long)(p.skipUsb / 36000), (unsigned long)(p.skipUsb / 600 % 60)); line(b, SH_MID);
    snprintf(b, sizeof b, " snd %lu btn %lu err %lu", (unsigned long)p.skipSound, (unsigned long)p.skipButton, (unsigned long)p.pmuFail); line(b, p.pmuFail ? SH_INK : SH_MID);
    if (p.pmuStatus >= 0) snprintf(b, sizeof b, "USB power: %s (%02X)", p.usb ? "YES" : "no", p.pmuStatus);
    else snprintf(b, sizeof b, "USB power: %s (no PMU)", p.usb ? "YES" : "no");
    line(b, p.usb ? SH_INK : SH_MID);
    if (p.rails >= 0) snprintf(b, sizeof b, "CPU %d MHz  rails %02X %02X %02X", p.cpuMhz, p.rails >> 8, p.rails & 0xFF, p.dcdcMode & 0xFF);
    else snprintf(b, sizeof b, "CPU %d MHz", p.cpuMhz);
    line(b, SH_MID);
    static const char* const TOUCH[] = {"-", "dozing", "NOT dozing?", "off"};
    if (p.touch == 1 && p.touchLp >= 0) snprintf(b, sizeof b, "Touch off: dozing (w%d f%d)", p.touchLp >> 8, p.touchLp & 0xFF);
    else snprintf(b, sizeof b, "Touch off: %s", TOUCH[p.touch >= 0 && p.touch <= 3 ? p.touch : 0]); line(b, p.touch == 2 ? SH_INK : SH_MID);
    const int pct = plat->batteryPercent();
    if (pct >= 0 && p.battStart >= 0) {
      if (p.battMv > 0) snprintf(b, sizeof b, "Battery %d%% > %d%% (%d.%02dV)", p.battStart, pct, p.battMv / 1000, p.battMv % 1000 / 10);
      else snprintf(b, sizeof b, "Battery %d%% > %d%%", p.battStart, pct);
      line(b, SH_INK);
      const uint32_t span = p.upS > p.battStartS ? p.upS - p.battStartS : 0;
      if (span >= 1800) {
        const int drop10 = (int)((int64_t)(p.battStart - pct) * 36000 / span);   // tenths of a percent an hour
        snprintf(b, sizeof b, " %d.%d%% an hour", drop10 / 10, (drop10 < 0 ? -drop10 : drop10) % 10); line(b, SH_INK);
      } else line(" (rate after 30 min)", SH_MID);
    } else line("Battery: not read", SH_MID);
  }
  if (pageButton(f, 62, 196, 60, 26, "BACK", true, 10)) setScreen(S_SETTINGS);
}

// ---------------------------------------------------------------------------------------------
// old friends: the fellas that came before, newest first (the save keeps the last HALL_MAX)
// ---------------------------------------------------------------------------------------------
void Game::pageFriends(Frame& f) {
  constexpr int PER = 4, Y0 = 26, ROW = 40;
  const int n = sv.hallCount > HALL_MAX ? HALL_MAX : sv.hallCount;
  const int pages = n > PER ? (n + PER - 1) / PER : 1;
  if (friendsPage_ >= pages) friendsPage_ = pages - 1;
  char b[32];
  if (pages > 1) snprintf(b, sizeof b, "OLD FRIENDS %d/%d", friendsPage_ + 1, pages);
  else snprintf(b, sizeof b, "OLD FRIENDS");
  f.textCenter(W / 2, 8, b, SH_INK);
  if (!n) {
    f.textCenter(W / 2, 80, "No one yet.", SH_MID);
    f.textCenter(W / 2, 96, "Fellas you raise are", SH_MID);
    f.textCenter(W / 2, 108, "remembered here.", SH_MID);
  }
  for (int r = 0; r < PER; r++) {
    const int i = friendsPage_ * PER + r;
    if (i >= n) break;
    const HallEntry& e = sv.friendAt(i);
    const int y = Y0 + r * ROW;
    if (e.look) {   // their look, standing on the row's floor: at 2x, or 1x for a Big Blorbus (at 2x it covered the name and the row above)
      const int spr = lookSprite(e.look - 1);
      const int k = spriteW(spr) * 2 <= 40 && spriteH(spr) * 2 <= ROW - 8 ? 2 : 1, sw = spriteW(spr) * k, sh = spriteH(spr) * k;
      f.sprite(14 + (40 - sw) / 2, y + ROW - 6 - sh, spr, SH_INK, k);
    }
    char nm[13]; memcpy(nm, e.name, 12); nm[12] = 0;
    f.text(60, y + 1, nm, SH_INK);   // (four lines to a row, 9 px apart: name, ending and age, look, gifts)
    const char* how = endingName(e.ending);
    if (!(e.flags & HE_HOURS)) snprintf(b, sizeof b, "%s, %d %s", how, e.age, e.age == 1 ? "day" : "days");
    else if (e.age < 48) snprintf(b, sizeof b, "%s, %d h", how, e.age < 1 ? 1 : e.age);
    else snprintf(b, sizeof b, "%s, %d days", how, e.age / 24);
    f.text(60, y + 10, b, SH_MID);
    if (e.look) f.text(60, y + 19, lookName(e.look - 1), SH_MID);
    snprintf(b, sizeof b, "Gifts found: %u", (unsigned)e.gift);
    f.text(60, y + 28, b, SH_MID);
    f.hline(14, y + ROW - 2, W - 28, SH_FAINT);
  }
  {   // how many blobs this device has raised: in the first free row (never when the log is empty, never over the buttons)
    const int onPage = n - friendsPage_ * PER < PER ? n - friendsPage_ * PER : PER;
    if (n && onPage < PER && sv.lifeBlobs) {
      snprintf(b, sizeof b, sv.lifeBlobs == 1 ? "%u blob raised so far" : "%u blobs raised so far", (unsigned)sv.lifeBlobs);
      f.textCenter(W / 2, Y0 + onPage * ROW + 12, b, SH_MID);
    }
  }
  const int by = 196, bh = 26;
  if (pages > 1) {
    if (pageButton(f, 16, by, 40, bh, "<", friendsPage_ > 0)) { friendsPage_--; return; }
    if (pageButton(f, W - 56, by, 40, bh, ">", friendsPage_ < pages - 1)) { friendsPage_++; return; }
  }
  if (pageButton(f, 62, by, 60, bh, "BACK", true, 4)) setScreen(S_SETTINGS);
}

// ---------------------------------------------------------------------------------------------
// the Journal: every look, by stage; the ones you've raised show their picture, the rest a "?". Tap one for its name.
// ---------------------------------------------------------------------------------------------
static const uint8_t JOURNAL[5][11] = {   // each stage's looks, in the order the tree lists them (0 ends a short list)
  {F_BABY},
  {F_S0, F_S0B, F_S0C},
  {F_TN_SPROUT, F_TN_BUN, F_TN_CURL, F_TN_SLOSH, F_TN_WOBBLES, F_TN_MALLOW, F_TN_TOASTY, F_TN_BEAN},
  {F_AD_JELLY, F_AD_DANGO, F_AD_MARSHY, F_AD_PUDDLE, F_AD_PUFF, F_AD_FUBZ, F_AD_BOOP, F_AD_NIMBUS, F_AD_BALLBOI, F_AD_LOAF, F_S1C},
  {F_BB_BLOBBERT, F_BB_BALLBOI, F_BB_ALIEN}};
static const char* const JOURNAL_STAGE[5] = {"LIL BLOB", "LIL BLUB", "LIL BLUNKUS", "LIL FELLA", "BIG BLORBUS"};
static int journalLen(int s) { int n = 0; while (n < 11 && JOURNAL[s][n]) n++; return n; }

int Game::journalCount(int stage, int* total) const {   // stage -1: all of them
  int got = 0, tot = 0;
  for (int s = 0; s < 5; s++) {
    if (stage >= 0 && s != stage) continue;
    for (int i = 0; i < journalLen(s); i++) { tot++; if (seenLook(JOURNAL[s][i])) got++; }
  }
  if (total) *total = tot;
  return got;
}

// a look shrunk to fit a cell: each dot of the result is lit if any dot of its block is (grey only if the whole block is)
static void spriteFit(Frame& f, int cx, int bottom, int id, int maxW, int maxH) {
  const Sprite& sp = SPRITES[id];
  int s = 1;
  while ((sp.w + s - 1) / s > maxW || (sp.h + s - 1) / s > maxH) s++;
  const int w = (sp.w + s - 1) / s, h = (sp.h + s - 1) / s, x0 = cx - w / 2, y0 = bottom - h;
  for (int y = 0; y < h; y++) for (int x = 0; x < w; x++) {
    bool ink = false, grey = false;
    for (int dy = 0; dy < s; dy++) for (int dx = 0; dx < s; dx++) {
      const int sx = x * s + dx, sy = y * s + dy;
      if (sx >= sp.w || sy >= sp.h) continue;
      const uint8_t v = sp.px[sy * sp.w + sx];
      if (v == 4) grey = true; else if (v) ink = true;
    }
    if (ink || grey) f.set(x0 + x, y0 + y, ink ? SH_INK : SH_MID);
  }
}

void Game::pageJournal(Frame& f) {
  constexpr int CW = 21, CH = 18, PER = 8, HEAD = 10;   // cells: 21 x 18 logical px, 8 to a row
  char b[32];
  int tot = 0; const int got = journalCount(-1, &tot);
  const bool pick = stageSelect_;   // the developer's Stage select: every look shown, a tap makes the fella that look
  if (pick) snprintf(b, sizeof b, "STAGE SELECT");
  else snprintf(b, sizeof b, "JOURNAL %d/%d", got, tot);
  f.textCenter(W / 2, 6, b, SH_INK);
  // A tap picks the cell nearest to where the finger rested (in.ax / in.ay, as iconTapped does), not only one it went
  // down exactly inside: the cells are tiny (about 3 mm on the LCD-1.83) and the first reading is a fingertip's edge,
  // so a tap a little off, or in the gap between rows, used to do nothing, and one on the bottom row (Big Blorbus)
  // could slip down to BACK.
  int bestLook = -1, bestD = 1 << 30;
  const bool tapped = in.tap;
  int y = 18;
  for (int s = 0; s < 5; s++) {
    const int n = journalLen(s);
    int st = 0; const int sg = journalCount(s, &st);
    snprintf(b, sizeof b, "%s %d/%d", JOURNAL_STAGE[s], sg, st);
    f.text(8, y + 1, b, SH_MID);
    f.hline(8 + Frame::textWidth(b) + 4, y + 4, W - 16 - Frame::textWidth(b) - 4, SH_FAINT);
    y += HEAD;
    for (int r = 0; r * PER < n; r++) {
      const int inRow = n - r * PER < PER ? n - r * PER : PER, x0 = (W - inRow * CW) / 2;
      for (int k = 0; k < inRow; k++) {
        const int i = r * PER + k, look = JOURNAL[s][i], cx = x0 + k * CW;
        const bool sel = journalSel_ == look;
        if (sel) f.roundFrame(cx, y, CW, CH, SH_INK);
        if (pick || seenLook(look)) spriteFit(f, cx + CW / 2, y + CH - 2, lookSprite(look), CW - 3, CH - 3);
        else f.text(cx + (CW - 5) / 2, y + (CH - 7) / 2, "?", SH_FAINT);
        if (tapped) {   // (distance to the cell's box: 0 inside it)
          const int ex = in.ax < cx ? cx - in.ax : in.ax >= cx + CW ? in.ax - (cx + CW - 1) : 0;
          const int ey = in.ay < y ? y - in.ay : in.ay >= y + CH ? in.ay - (y + CH - 1) : 0;
          // within a cell's width / height of it (a header strip or the gap beside a short row still counts)
          if (ex <= CW && ey <= CH && ex * ex + ey * ey < bestD) { bestD = ex * ex + ey * ey; bestLook = look; }
        }
      }
      y += CH;
    }
  }
  // the grid takes the tap only above the name line, so a tap meant for BACK below it stays BACK's
  if (bestLook >= 0 && in.ay < y + 2) {
    sound(SND_TAP);
    if (!pick) journalSel_ = bestLook;
    else if (debugSetLook((Form)bestLook)) { journalSel_ = bestLook; sound(SND_LEVEL); }
    else sound(SND_NOPE);
    in.tap = false;   // (taken: BACK doesn't get it too)
  }
  // the name of the one tapped (or a "?" for one you haven't raised yet)
  if (pick && !sv.hasBlob) f.textCenter(W / 2, y + 4, "No fella yet", SH_FAINT);
  else if (journalSel_ >= 0) f.textCenter(W / 2, y + 4, pick || seenLook(journalSel_) ? lookName(journalSel_) : "???", SH_INK);
  else f.textCenter(W / 2, y + 4, pick ? "Tap one to become it" : "Tap one to see its name", SH_FAINT);
  if (pageButton(f, 62, 198, 60, 24, "BACK", true, 10)) setScreen(pick ? S_DEV : S_SETTINGS);   // (Stage select was opened from the developer page)
}

void Game::pageConfirm(Frame& f) {
  char b[32];
  const bool erase = confirm_ == CF_ERASE;
  if (erase) {
    f.textCenter(W / 2, 24, "Erase everything?", SH_INK);
    f.textCenter(W / 2, 40, "Your fella, old friends,", SH_MID);
    f.textCenter(W / 2, 52, "journal and settings", SH_MID);
    f.textCenter(W / 2, 64, "are all wiped.", SH_MID);
    f.textCenter(W / 2, 80, "You start over from scratch", SH_MID);
    f.textCenter(W / 2, 92, "from the main title screen.", SH_MID);
  } else {
    f.textCenter(W / 2, 50, "Start a new blob?", SH_INK);
    snprintf(b, sizeof b, "%s will be gone.", pet.d.name);
    f.textCenter(W / 2, 66, b, SH_MID);
  }
  if (pageButton(f, 22, 110, 66, 30, "NO")) { setScreen(S_SETTINGS); return; }
  if (pageButton(f, 96, 110, 66, 30, "YES")) {
    if (erase) { eraseAll(); return; }
    logFriend(END_RESET);
    sv.hasBlob = 0;
    pickName();
    autosave(true);
    setScreen(S_SETUP_NAME);
  }
}

// Settings → Erase everything: back to a brand new device (the clock is kept, but you're asked to check it).
void Game::eraseAll() {
  const uint32_t clock = sv.fallbackClock;
  saveDefaults(sv);
  platformDefaults();   // (the device's own defaults, as on a new one)
  sv.fallbackClock = clock;   // mode stays MODE_UNSET: a restart now also starts at the clock, like a new device
  pet.ended = false; pet.sleeping = false; pet.nap = 0; pet.sadAcc = 0;
  timeScale = 1; showTouch = false; setPage_ = 0; friendsPage_ = 0; journalSel_ = -1;
  pottyPending_ = 0; pottyN_ = 1; tutWant_ = -1; tuneOn_ = false;
  pickName();
  autosave(true);
  DateTime d = fromEpoch(epoch);
  clockSel_[0] = d.year; clockSel_[1] = d.month; clockSel_[2] = d.day; clockSel_[3] = d.hour; clockSel_[4] = d.minute;
  clockNext_ = S_SETUP_NAME;
  setScreen(S_SETUP_CLOCK);
}

}  // namespace lf
