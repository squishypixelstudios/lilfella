// One-of-a-kind trips to the litter box (see pottyfx.h). Drawn with the same little toolkit as the eating routines.
#include "pottyfx.h"
#include "sprites.h"
#include "lcd.h"
#include "slosh.h"
#include <math.h>
#include <string.h>
#include <initializer_list>

namespace lf {
namespace pottyfx {
namespace {

typedef double D;
constexpr int EW = 40, EH = 28;
static_assert(EW == MW && EH == MH, "the potty scenes are drawn on the matrix-sized frame");
constexpr D PI = 3.141592653589793;

// the litter box, exactly where the home screen has it
constexpr int FL = 27;   // the floor row
constexpr int BX_HOME = 29, BWD_HOME = 11;   // the box where the home screen has it: left wall column, width
int BX = BX_HOME, BWD = BWD_HOME;            // the box in this frame (a few looks get a bigger one: see render)
constexpr int BX_WIDE = 23;   // the left wall of the big box (see bigBox)
constexpr D G = 0.45;                       // seconds between one poop and the next in a trip

uint8_t* B = nullptr;      // the frame being drawn (or the fella's layer)
uint8_t* MAIN = nullptr;   // the frame, while a layer is open
uint8_t LAY[EW * EH];
int NP = 1, BEFORE = 0;    // poops this trip, poops already in the box
D X0 = 4;                  // where the fella starts
From FROM;                 // ...and how (pottyfx.h: Slosh carries on from it)
Cue* CQ = nullptr; int CN = 0, CMAX = 0;   // collecting the sound cues (render: CQ == nullptr)

inline D jr(D x) { return floor(x + 0.5); }
inline long fl(D x) { return (long)floor(x); }
inline D cl(D v) { return v < 0 ? 0 : (v > 1 ? 1 : v); }
inline D pr(D t, D a, D b) { return cl((t - a) / (b - a)); }
inline D ez(D k) { return k * k * (3 - 2 * k); }
inline D lerp(D a, D b, D k) { return a + (b - a) * k; }
inline D hop(D k, D n, D amp) { return jr(fabs(sin(k * n * PI)) * amp); }
inline D mx(D a, D b) { return a > b ? a : b; }
inline D mn(D a, D b) { return a < b ? a : b; }

void cue(D t, Sound s) { if (CQ && CN < CMAX) CQ[CN++] = Cue{(float)t, s}; }

inline void set(D x, D y, int v) {
  x = jr(x); y = jr(y);
  if (x >= 0 && x < EW && y >= 0 && y < EH) B[(int)y * EW + (int)x] = (uint8_t)v;
}

// ---- sprites (and the two halves of SpikyBoi)
enum { X_CACTUS = 200, X_POT, X_POTH };
struct Spr { int w, h; const uint8_t* px; };
Spr sp(int id) {
  if (id == X_CACTUS) { const Sprite& s = SPRITES[SPR_AD_DANGO]; return {s.w, 6, s.px}; }
  if (id == X_POT) { const Sprite& s = SPRITES[SPR_AD_DANGO]; return {s.w, s.h - 6, s.px + 6 * s.w}; }
  if (id == X_POTH) { const Sprite& s = SPRITES[SPR_AD_DANGO_EAT]; return {s.w, s.h - 6, s.px + 6 * s.w}; }
  const Sprite& s = SPRITES[id]; return {s.w, s.h, s.px};
}
// a sprite dot as a shade: ink, eye (0 when shut), mouth, grey
inline int shadeOf(const Spr& s, int r, int c, bool shut) {
  switch (s.px[r * s.w + c]) { case 1: case 3: return 3; case 2: return shut ? 0 : 3; case 4: return 2; default: return 0; }
}
struct PO {
  bool shut = false, flipX = false, flipY = false, mid = false, face = false;   // face: only the eyes, mouth and grey (no outline)
  int rmin = -1, rmax = -1, cmin = -1, cmax = -1;
  PO& S(bool v) { shut = v; return *this; }
  PO& FX(bool v) { flipX = v; return *this; }
  PO& FY(bool v) { flipY = v; return *this; }
  PO& Mi(bool v) { mid = v; return *this; }
  PO& Face() { face = true; return *this; }
  PO& R(int a, int b) { rmin = a; rmax = b; return *this; }
  PO& C(int a, int b) { cmin = a; cmax = b; return *this; }
};
void put(int id, D x, D y, const PO& o = PO()) {
  const Spr s = sp(id);
  for (int r = 0; r < s.h; r++) {
    if (o.rmin >= 0 && (r < o.rmin || r > o.rmax)) continue;
    for (int c = 0; c < s.w; c++) {
      if (o.cmin >= 0 && (c < o.cmin || c > o.cmax)) continue;
      const int sr = o.flipY ? s.h - 1 - r : r, sc = o.flipX ? s.w - 1 - c : c;
      if (o.face && s.px[sr * s.w + sc] < 2) continue;
      int v = shadeOf(s, sr, sc, o.shut);
      if (!v) continue;
      if (o.mid && v == 3) v = 2;
      set(x + c, y + r, v);
    }
  }
}
// stretched or squashed to w x h. dy: per-column lift (dots up), dxr: per-row shift
void warp(int id, D x, D y, D w, D h, const PO& o = PO(), D (*dyc)(D) = nullptr, D (*dxr)(D) = nullptr) {
  w = mx(1, jr(w)); h = mx(1, jr(h));
  const Spr s = sp(id);
  for (D dy = 0; dy < h; dy++) for (D dx = 0; dx < w; dx++) {
    const D sx = w > 1 ? jr(dx * (s.w - 1) / (w - 1)) : 0, sy = h > 1 ? jr(dy * (s.h - 1) / (h - 1)) : 0;
    const int sr = o.flipY ? s.h - 1 - (int)sy : (int)sy, sc = o.flipX ? s.w - 1 - (int)sx : (int)sx;
    if (o.face && s.px[sr * s.w + sc] < 2) continue;
    int v = shadeOf(s, sr, sc, o.shut);
    if (!v) continue;
    if (o.mid && v == 3) v = 2;
    set(x + dx + (dxr ? dxr(h > 1 ? dy / (h - 1) : 0) : 0), y + dy - (dyc ? dyc(w > 1 ? dx / (w - 1) : 0) : 0), v);
  }
}
// rotated about (cx, cy) by ang (radians, clockwise on screen), nearest neighbour
void rot(int id, D cx, D cy, D ang, const PO& o = PO()) {
  const Spr s = sp(id);
  const D mxs = (s.w - 1) / 2.0, mys = (s.h - 1) / 2.0, c = cos(ang), sn = sin(ang);
  const int N = (int)(s.w > s.h ? s.w : s.h) + 4;
  for (int dy = -N; dy <= N; dy++) for (int dx = -N; dx <= N; dx++) {
    const D ix = jr(c * dx + sn * dy + mxs), iy = jr(-sn * dx + c * dy + mys);
    if (ix < 0 || iy < 0 || ix >= s.w || iy >= s.h) continue;
    const int v = shadeOf(s, (int)iy, (int)ix, o.shut);
    if (v) set(cx + dx, cy + dy, v);
  }
}
void line(D x0, D y0, D x1, D y1, int v) { const D n = mx(mx(fabs(x1 - x0), fabs(y1 - y0)), 1); for (D i = 0; i <= n; i++) set(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, v); }
void rect(D x, D y, D w, D h, int v) { for (D j = 0; j < h; j++) for (D i = 0; i < w; i++) set(x + i, y + j, v); }
void ring(D cx, D cy, D r, int v) {
  for (D dy = -r - 1; dy <= r + 1; dy++) for (D dx = -r - 1; dx <= r + 1; dx++) {
    const D d2 = dx * dx + dy * dy, lo = r - 0.5, hi = r + 0.5;
    if ((lo <= 0 || d2 >= lo * lo) && d2 < hi * hi) set(cx + dx, cy + dy, v);
  }
}
void spark(D x, D y) { put(SPR_SPARK, x, y); }
void bubble(D x, D y) { put(SPR_BUBBLE, x, y); }

// ---- the fella's layer: whatever is drawn between open() and close() hides what's inside its outline
void open() { MAIN = B; memset(LAY, 0, sizeof LAY); B = LAY; }
void close(int fill = 0) {
  static uint8_t out[EW * EH]; static int16_t q[EW * EH];
  memset(out, 0, sizeof out);
  int qh = 0, qt = 0;
  auto seed = [&](int x, int y) { const int i = y * EW + x; if (!LAY[i] && !out[i]) { out[i] = 1; q[qt++] = (int16_t)i; } };
  for (int x = 0; x < EW; x++) { seed(x, 0); seed(x, EH - 1); }
  for (int y = 0; y < EH; y++) { seed(0, y); seed(EW - 1, y); }
  while (qh < qt) {
    const int i = q[qh++], x = i % EW, y = i / EW;
    if (x > 0) seed(x - 1, y); if (x < EW - 1) seed(x + 1, y); if (y > 0) seed(x, y - 1); if (y < EH - 1) seed(x, y + 1);
  }
  B = MAIN;
  for (int i = 0; i < EW * EH; i++) { if (LAY[i]) B[i] = LAY[i]; else if (!out[i]) B[i] = (uint8_t)fill; }
}
// a soft tube (a chain of discs) as one outlined shape, drawn into the open layer
uint8_t MASK[EW * EH];
void maskClear() { memset(MASK, 0, sizeof MASK); }
void maskDisc(D cx, D cy, D r) { for (D y = -r; y <= r; y++) for (D x = -r; x <= r; x++) if (x * x + y * y <= r * r + r * 0.5) { const D px = jr(cx + x), py = jr(cy + y); if (px >= 0 && px < EW && py >= 0 && py < EH) MASK[(int)py * EW + (int)px] = 1; } }
void maskOutline() {
  for (int y = 0; y < EH; y++) for (int x = 0; x < EW; x++) {
    if (MASK[y * EW + x] != 1) continue;   // (2: a notch, see below: not him, but no edge is drawn against it)
    const bool edge = x == 0 || y == 0 || x == EW - 1 || y == EH - 1 || !MASK[y * EW + x - 1] || !MASK[y * EW + x + 1] || !MASK[(y - 1) * EW + x] || !MASK[(y + 1) * EW + x];
    if (edge) B[y * EW + x] = 3;
  }
}

// a body's silhouette into the mask: draw it between silBegin() and silEnd(); everything inside its outline (up to
// column maxCol) joins the mask, so a limb grown from it can be outlined together with it as one shape
uint8_t SIL[EW * EH]; uint8_t* silKeep = nullptr;
void silBegin() { silKeep = B; memset(SIL, 0, sizeof SIL); B = SIL; }
void silEnd(D maxCol = EW) {
  B = silKeep;
  static uint8_t out[EW * EH]; static int16_t q[EW * EH];
  memset(out, 0, sizeof out);
  int qh = 0, qt = 0;
  auto seed = [&](int x, int y) { const int i = y * EW + x; if (!SIL[i] && !out[i]) { out[i] = 1; q[qt++] = (int16_t)i; } };
  for (int x = 0; x < EW; x++) { seed(x, 0); seed(x, EH - 1); }
  for (int y = 0; y < EH; y++) { seed(0, y); seed(EW - 1, y); }
  while (qh < qt) { const int i = q[qh++], x = i % EW, y = i / EW; if (x > 0) seed(x - 1, y); if (x < EW - 1) seed(x + 1, y); if (y > 0) seed(x, y - 1); if (y < EH - 1) seed(x, y + 1); }
  for (int i = 0; i < EW * EH; i++) if (!out[i] && (i % EW) <= maxCol) MASK[i] = 1;
}

// ---- the litter box: the tray, its two walls, and the pile (the same spots as the home screen)
void pileXY(int i, D& x, D& y) {
  static const int PX[6] = {1, 4, 7, 2, 6, 4}, PY[6] = {2, 2, 2, 4, 4, 6};
  static const int LEAN[6] = {1, 0, -1, 0, 1, 0};
  if (i < 6) { x = BX + PX[i]; y = FL - PY[i]; }
  else { x = BX + 4 + LEAN[(i - 6) % 6]; y = FL - 6 - 2 * (i - 5); }
}
void tray() { for (int x = BX; x < BX + BWD; x++) set(x, FL, 3); for (int y = FL - 3; y < FL; y++) { set(BX, y, 3); set(BX + BWD - 1, y, 3); } }
D TNOW = 0;   // the time in the trip being drawn (for the stink lines' wiggle)
bool PREWALK = false;   // drawing the walk in from the right, before the trip itself (render)
void box(int k) {
  tray();
  if (k > 12) k = 12;
  for (int i = 0; i < k; i++) { D x, y; pileXY(i, x, y); put(SPR_POO, x, y); }
  // Every poop of this trip in: stink lines rise off the pile, as on the home screen (where they carry on after).
  if (NP > 0 && k >= BEFORE + NP) {
    const bool st = fl(TNOW * 2.5) % 2;
    const int top = k > 6 ? 6 + 2 * (k - 6) : k > 5 ? 6 : k > 3 ? 4 : 2;
    if (k > 6) { put(st ? SPR_STINK1 : SPR_STINK2, BX + 8, FL - top + 1); put(st ? SPR_STINK2 : SPR_STINK1, BX, FL - top - 1); }
    else {
      put(st ? SPR_STINK1 : SPR_STINK2, BX + 6, FL - top - 5);
      if (k >= 3) put(st ? SPR_STINK2 : SPR_STINK1, BX + 1, FL - top - 7);
    }
  }
}
// poop number i of this trip falls from (sx, sy) to its spot in the box from t0 (dur seconds): drawn while falling.
// Returns 1 once it has landed (count those into box()).
int fall(int i, D t, D t0, D sx, D sy, D dur = 0.35) {
  if (t < t0) return 0;
  D px, py; pileXY(BEFORE + i, px, py);
  if (t >= t0 + dur) return 1;
  const D k = pr(t, t0, t0 + dur);
  put(SPR_POO, jr(lerp(sx, px, k)), jr(lerp(sy, py, k * k)));
  return 0;
}
// the poop's arc from (sx, sy), up to apex row ay, down into its spot
int arc(int i, D t, D t0, D sx, D sy, D ay, D dur = 0.7) {
  if (t < t0) return 0;
  D px, py; pileXY(BEFORE + i, px, py);
  if (t >= t0 + dur) return 1;
  const D k = pr(t, t0, t0 + dur);
  const D x = lerp(sx, px, k);
  // a parabola through (0, sy), (kt, ay), (1, py) with the top a little past the middle
  const D kt = 0.45, a = (sy - ay) / (kt * kt);
  D y = k < kt ? ay + a * (k - kt) * (k - kt) * 1.0 : ay + (py - ay) * ((k - kt) / (1 - kt)) * ((k - kt) / (1 - kt));
  put(SPR_POO, jr(x), jr(y));
  return 0;
}
void strain(D x, D y, D t) { if (fl(t * 4) % 2) { set(x, y + 1, 3); set(x + 1, y, 3); } }
inline D EX() { return G * (NP - 1); }   // the extra time a 2- or 3-poop trip takes
inline int stepBob(D t) { return (int)(fl(t * 8) % 2); }

// ---------------------------------------------------------------------------------------------------------
// LIL BLOB: hops over and squeezes into the box (it's a tight fit: tall and thin), goes, and hops out.
// ---------------------------------------------------------------------------------------------------------
void blob(D t) {
  const D tIn = 1.0, tGo = 1.7, tOut = 2.2 + EX();
  cue(tIn, SND_P_BLOB_HOPIN); cue(1.45, SND_P_BLOB_SQUEEZE); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_BLOB_PLOP); cue(tOut, SND_P_BLOB_HOPOUT); cue(tOut + 0.6, SND_P_BLOB_DONE);
  int landed = 0; for (int k = 0; k < NP; k++) landed += t >= tGo + k * G;
  box(BEFORE + landed);
  open();
  D x = X0, y = FL - 7, w = 11, h = 7;
  if (t < tIn) { const D k = pr(t, 0, tIn); x = jr(lerp(X0, 18, k)); y -= hop(k, 3, 3); }
  else if (t < tIn + 0.45) { const D k = ez(pr(t, tIn, tIn + 0.45)); x = jr(lerp(18, 30, k)); w = jr(lerp(11, 9, k)); h = jr(lerp(7, 9, k)); y = FL - h - jr(sin(k * PI) * 8); }
  else if (t < tOut) { x = 30; w = 9; h = (t > 1.4 && t < tOut - 0.2) ? 8 : 9; y = FL - h; }
  else if (t < tOut + 0.5) { const D k = ez(pr(t, tOut, tOut + 0.5)); x = jr(lerp(30, 17, k)); w = jr(lerp(9, 11, k)); h = jr(lerp(9, 7, k)); y = FL - h - jr(sin(k * PI) * 9); }
  else { const D k = pr(t, tOut + 0.5, tOut + 1.3); x = jr(lerp(17, X0, k)); y -= hop(k, 2, 2); }
  const bool in = t >= tIn + 0.45 && t < tOut;
  // (stretched, the eyes would double up into a block: they're placed by hand, two dots, one apart)
  warp(SPR_BABY_IDLE, x, y, w, h, PO().S(true));
  if (!(in && t > 1.4)) { const D ecx = x + jr((w - 1) / 2), ey = y + jr(3 * (h - 1) / 6.0); set(ecx - 1, ey, 3); set(ecx + 1, ey, 3); }
  // the ears, by hand: squeezed narrow, the stretch dropped a dot from one and slid the other's over
  { const D ecx = x + jr((w - 1) / 2);
    for (D i = 0; i < w; i++) { set(x + i, y, 0); set(x + i, y + 1, 0); }
    set(ecx - 2, y, 3); set(ecx + 2, y, 3);                                                         // the tips
    set(ecx - 3, y + 1, 3); set(ecx + 3, y + 1, 3); for (D i = -1; i <= 1; i++) set(ecx + i, y + 1, 3); }   // their sides, the head between
  close();
  if (in) { tray(); strain(x + w, y + 2, t); }
  if (t > tOut + 0.5 && t < tOut + 0.9) spark(x + 12, FL - 9);
}

// ---------------------------------------------------------------------------------------------------------
// BLOBBERT: oozes over the box like a tea cozy (eyes peeking out of the top), wobbles, and slides back off.
// ---------------------------------------------------------------------------------------------------------
D wobA = 0, wobT = 0;
D wobRow(D k) { return jr(sin(wobT * 16 + k * 5) * wobA); }
// BLOBBERT: rolls up to the box, hops over its wall and plops down inside, filling it from wall to wall. Goes, wobbling,
// then hops back out and rolls home. (The box is the big one for him, see bigBox: he's exactly as wide as its inside.)
void blobbert(D t) {
  const D tHop = 0.8, tIn = 1.5, tGo = 2.1, tOut = 3.9 + EX(), tBack = tOut + 0.7, tHome = tBack + 1.0;
  cue(tHop, SND_P_BBT_HOP); cue(tIn, SND_P_BBT_FLOP); cue(tGo - 0.3, SND_P_BBT_STRAIN);
  for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_BBT_PLOP);
  cue(tOut, SND_P_BBT_OUT); cue(tHome, SND_P_BBT_DONE);
  int landed = 0; for (int k = 0; k < NP; k++) landed += t >= tGo + k * G;
  box(BEFORE + landed);
  open();
  wobA = 0; wobT = t;
  const D xBy = BX - 16, xIn = BX + 1;   // his left column beside the box, and between its walls
  if (t < tHop) {   // rolls right up to the box
    const D x = jr(lerp(X0, xBy, pr(t, 0, tHop)));
    warp(SPR_S0_IDLE, x, FL - 12 + stepBob(t), 15, 12 - stepBob(t));
  } else if (t < tIn) {   // up and over the wall
    const D k = pr(t, tHop, tIn), feet = lerp(FL, FL - 1, k) - jr(sin(k * PI) * 10);
    warp(SPR_S0_IDLE, jr(lerp(xBy, xIn, k)), feet - 11, 15, 12);
  } else if (t < tOut) {   // in: a squash as he lands, then going, bouncing on the spot (never wider than the box)
    const bool shut = t > tGo - 0.3 && t < tGo + EX() + 0.3;
    const D k = pr(t, tIn, tIn + 0.3), h = k < 1 ? 12 - jr(sin(k * PI) * 3) : shut ? 12 - fl(t * 8) % 2 : 12;
    warp(SPR_S0_IDLE, xIn, FL - h, 15, h, PO().S(shut));
  } else if (t < tBack) {   // and back out
    const D k = pr(t, tOut, tBack), feet = lerp(FL - 1, FL, k) - jr(sin(k * PI) * 10);
    warp(SPR_S0_IDLE, jr(lerp(xIn, xBy, k)), feet - 11, 15, 12);
  } else {   // rolls home, wobbling
    const D k = pr(t, tBack, tHome);
    wobA = (1 - k) * 1.2;
    warp(SPR_S0_IDLE, jr(lerp(xBy, X0, k)), FL - 12, 15, 12, PO(), nullptr, wobRow);
  }
  close();
  if (t >= tIn && t < tOut) tray();   // (the walls are in front of him)
  if (t > tGo - 0.3 && t < tGo + EX()) strain(BX - 2, FL - 12, t);
}

// ---------------------------------------------------------------------------------------------------------
// MOCHI: taffy. Plants his left side and stretches the rest of him right over the box, goes from the far end,
// and snaps back with a BOING (and a wobble).
// ---------------------------------------------------------------------------------------------------------
void boxMochi(D x, D y, D w, D h, bool shut) {   // Mochi squeezed into a box shape: square, ears, his face
  for (D i = 0; i < w; i++) { set(x + i, y, 3); set(x + i, y + h - 1, 3); }
  for (D j = 0; j < h; j++) { set(x, y + j, 3); set(x + w - 1, y + j, 3); }
  set(x + 1, y - 1, 3); set(x + w - 2, y - 1, 3);   // ears
  const D cx = x + jr((w - 1) / 2);
  if (shut) { set(x + 2, y + 3, 3); set(x + 3, y + 3, 3); set(x + w - 4, y + 3, 3); set(x + w - 3, y + 3, 3); }
  else { set(x + 2, y + 3, 3); set(x + w - 3, y + 3, 3); }
  set(cx, y + 4, 3); set(cx - 1, y + 5, 3); set(cx + 1, y + 5, 3);   // mouth
}
void mochi(D t) {
  const D tHop = 0.7, tOn = 1.2, tIn = 2.0, tGo = 2.3, tOut = 2.8 + EX(), tLand = tOut + 0.5, tPop = tLand + 0.4;
  cue(tHop, SND_P_MOCHI_HOP); cue(tOn + 0.1, SND_P_MOCHI_STRETCH); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_MOCHI_PLOP); cue(tOut, SND_P_MOCHI_SNAP); cue(tPop, SND_P_MOCHI_BOING); cue(tPop + 0.6, SND_P_MOCHI_DONE);
  int landed = 0; for (int k = 0; k < NP; k++) landed += t >= tGo + k * G;
  box(BEFORE + (t >= tOut ? NP : 0));
  open();
  bool inBox = false;
  if (t < tHop) put(SPR_S0B_IDLE, jr(lerp(X0, 15, pr(t, 0, tHop))), FL - 9 - stepBob(t));
  else if (t < tOn) { const D k = ez(pr(t, tHop, tOn)); put(SPR_S0B_IDLE, jr(lerp(15, 27, k)), jr(lerp(FL - 9, FL - 13, k) - sin(k * PI) * 6)); }
  else if (t < tIn) {   // sitting on the rim, he squeezes down into it: narrower, squarer, lower
    const D k = ez(pr(t, tOn + 0.1, tIn));
    const D w = jr(lerp(13, 9, k)), h = jr(lerp(10, 8, k)), bottom = jr(lerp(FL - 4, FL - 1, k));
    if (k < 0.6) warp(SPR_S0B_IDLE, jr(lerp(27, 30, k)), bottom - h + 1, w, h, PO().S(true));
    else boxMochi(30, bottom - h + 1, w, h, true);
    inBox = k > 0.3;
  }
  else if (t < tOut) { boxMochi(30, FL - 8, 9, 8, t > tGo - 0.3 && t < tGo + EX()); inBox = true; }
  else if (t < tLand) { const D k = ez(pr(t, tOut, tLand)); boxMochi(jr(lerp(30, 16, k)), jr(lerp(FL - 8, FL - 7, k) - sin(k * PI) * 8), 9, 8, false); }
  else if (t < tPop) boxMochi(16, FL - 7 + (fl(t * 10) % 2), 9, 8, false);   // a square Mochi, wobbling
  else { const D k = t - tPop; const D w = jr(13 + sin(k * 18) * 2 * exp(-k * 5)), h = jr(10 - sin(k * 18) * 1.5 * exp(-k * 5)); warp(SPR_S0B_IDLE, jr(lerp(14, X0, pr(k, 0.5, 1.2))), FL - h + 1, w, h); }
  close();
  if (inBox) tray();
  if (t >= tPop && t < tPop + 0.3) { spark(12, FL - 13); spark(25, FL - 11); }
  (void)landed;
}

// ---------------------------------------------------------------------------------------------------------
// CHEEKS: puffs his cheeks till he floats, drifts over the box and goes from up there, then floats back down.
// ---------------------------------------------------------------------------------------------------------
// his two cheeks, a disc each, inflating over the sides of his face. Inked as one shape with him: only the outline
// round the outside, so they never read as two circles laid on top. (The screen's edge just cuts them off.)
void cheeksPuffed(D x, D top, D R, bool shut) {
  maskClear();
  silBegin(); put(SPR_S0C_IDLE, x, top); silEnd();
  const D o = jr(R * 0.6);
  for (int side = 0; side < 2; side++) {
    const D cx = side ? x + 9 + o : x + 1 - o, cy = top + 6;
    for (D dy = -R; dy <= R; dy++) for (D dx = -R; dx <= R; dx++) {
      const D px = cx + dx, py = cy + dy;
      if (dx * dx + dy * dy < (R + 0.5) * (R + 0.5) && px >= 0 && px < EW && py >= 0 && py < EH) MASK[(int)py * EW + (int)px] = 1;
    }
  }
  auto in = [](int xx, int yy) { return xx < 0 || xx >= EW || (yy >= 0 && yy < EH && MASK[yy * EW + xx]); };
  for (int y = 0; y < EH; y++) for (int xx = 0; xx < EW; xx++)
    if (MASK[y * EW + xx]) set(xx, y, in(xx - 1, y) && in(xx + 1, y) && in(xx, y - 1) && in(xx, y + 1) ? 0 : 3);
  put(SPR_S0C_IDLE, x, top, PO().Face().S(shut));      // eyes and mouth, where they were
  set(x + 5, top + 5, 3);                              // nose
}
void cheeks(D t) {
  const D tPuff = 0.9, tUp = 1.6, tGo = 2.8, tDown = 3.2 + EX();
  cue(tPuff, SND_P_CHEEK_PUFF); cue(tUp, SND_P_CHEEK_FLOAT); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_CHEEK_PLOP); cue(tDown, SND_P_CHEEK_DEFLATE); cue(tDown + 0.7, SND_P_CHEEK_LAND); cue(tDown + 1.5, SND_P_CHEEK_DONE);
  D x = X0, lift = 0, r = 0;
  int stepFoot = -1;
  if (t < tPuff) { const D k = pr(t, 0, tPuff); x = jr(lerp(X0, 16, k)); const int ph = (int)fl(k * 8); if (ph % 2) { lift = 1; stepFoot = (ph / 2) % 2; } }
  else if (t < tUp) { x = 16; r = 0.5 + pr(t, tPuff, tUp) * 3.5; }
  else if (t < tDown) { const D k = ez(pr(t, tUp, tUp + 1.0)); x = jr(lerp(16, 29, k)); lift = jr(k * 10 + sin(t * 5)); r = 4; }
  else if (t < tDown + 0.7) { const D k = pr(t, tDown, tDown + 0.7); x = jr(lerp(29, 17, k)); r = 4 * (1 - mn(1, k * 4)); lift = jr(10 * (1 - k * k)); }
  else { const D k = pr(t, tDown + 0.7, tDown + 1.5); x = jr(lerp(17, X0, k)); }
  const D top = FL - 9 - lift;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, x + 4, top + 10);
  box(BEFORE + landed);
  open();
  const bool shut = t > tGo - 0.2 && t < tDown;
  if (jr(r) <= 0) put(SPR_S0C_IDLE, x, top, PO().S(shut));
  else cheeksPuffed(x, top, jr(r), shut);
  close();
  if (stepFoot >= 0) { const D fx = x + (stepFoot ? 6 : 3); set(fx, FL, 3); set(fx + 1, FL, 3); }
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, x + 4, top + 10);
  if (t >= tDown && t < tDown + 0.25) spark(x + 12, top - 2);
}

// ---------------------------------------------------------------------------------------------------------
// BEAN: a jumping bean. One wild leap over the box per poop: it shakes out of him at the top of the leap, he hits the
// right wall and bounces back. After the last one he carries right on across the floor, bonks off the left wall too, and
// boings back to where he was, squashing at every bump.
// ---------------------------------------------------------------------------------------------------------
// his picture squashed (shape -1: two dots wider, one shorter), as drawn (0) or stretched (1: one taller). Whole rows
// and columns away from his face are doubled or dropped, so his eyes stay as they are.
void beanShape(D x, D feet, int shape, bool shut) {
  const Spr s = sp(SPR_TN_BEAN);
  int cs[16], rs[16], w = 0, h = 0;
  for (int c = 0; c < s.w; c++) { cs[w++] = c; if (shape < 0 && (c == 2 || c == 10)) cs[w++] = c; }
  for (int r = 0; r < s.h; r++) { if (shape < 0 && r == 5) continue; rs[h++] = r; if (shape > 0 && r == 5) rs[h++] = r; }
  const D left = x - (w - s.w) / 2;
  for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
    const int v = shadeOf(s, rs[j], cs[i], shut);
    if (v) set(left + i, feet - h + 1 + j, v);
  }
}
void bean(D t) {
  constexpr D tRun = 0.8, L = 0.8;                 // each leap
  constexpr D xBox = 15, xRight = 28, xLeft = 0;   // where a leap starts and lands; hard against each wall
  constexpr D BACK = 0.55, HOME = 0.6, SETTLE = 0.3;
  const D tLeft = tRun + NP * L;                   // off across to the left wall
  const D tOff = tLeft + BACK, tHome = tOff + HOME;
  cue(0.1, SND_P_BEAN_WINDUP);
  for (int k = 0; k < NP; k++) { cue(tRun + k * L, SND_P_BEAN_LEAP); cue(tRun + k * L + 0.35, SND_P_BEAN_PLOP); cue(tRun + k * L + L / 2, SND_P_BEAN_BONK); }
  cue(tOff, SND_P_BEAN_BONK); cue(tHome, SND_P_BEAN_LAND); cue(tHome + SETTLE + 0.1, SND_P_BEAN_DONE);
  D x = X0, lift = 0, tilt = 0; int shape = 0, bonk = 0;   // bonk: -1 against the left wall, 1 the right
  if (t < tRun) { const D k = pr(t, 0, tRun); x = jr(lerp(X0, xBox, k)); lift = hop(k, 2, 5); shape = lift >= 3 ? 1 : (k > 0.4 && lift < 1) ? -1 : 0; tilt = jr(sin(k * 2 * PI)); }
  else if (t < tLeft) {
    const D k = fmod(t - tRun, L) / L;             // out over the box, BONK, and back
    x = jr(xBox + sin(k * PI) * (xRight - xBox)); lift = jr(sin(k * PI) * 13);
    if (k < 0.1 || k > 0.9) shape = -1; else if (k > 0.43 && k < 0.57) { shape = 1; bonk = 1; } else { shape = 1; tilt = k < 0.5 ? 1 : -1; }
  }
  else if (t < tOff) {                             // the long bounce back, over to the left wall
    const D k = pr(t, tLeft, tOff); x = jr(lerp(xBox, xLeft, k)); lift = jr(sin(k * PI) * 10);
    shape = k < 0.15 ? -1 : k < 0.85 ? 1 : 0; tilt = k > 0.2 && k < 0.8 ? -1 : 0;
  }
  else if (t < tHome) {                            // BONK: flat against it, then off again, home
    const D k = pr(t, tOff, tHome);
    if (k < 0.2) { x = xLeft; shape = -1; bonk = -1; }
    else { const D m = pr(k, 0.2, 1); x = jr(lerp(xLeft, X0, m)); lift = jr(sin(m * PI) * 8); shape = m < 0.85 ? 1 : 0; }
  }
  else { const D k = pr(t, tHome, tHome + SETTLE + 0.1); x = X0; lift = jr(fabs(sin(k * 2 * PI)) * 3 * (1 - k)); shape = k < 0.2 || (k > 0.45 && k < 0.65) ? -1 : 0; }
  const D feet = FL - lift, top = feet - 10;
  const D bx = shape < 0 ? (x < 1 ? 1 : x > xRight - 1 ? xRight - 1 : x) : x;   // (squashed he's wider: keep it all on screen)
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tRun + k * L + 0.35, x + 5, top + 10, 0.3);
  box(BEFORE + landed);
  open();
  beanShape(bx + tilt, feet, shape, bonk != 0);
  close();
  for (int k = 0; k < NP; k++) fall(k, t, tRun + k * L + 0.35, x + 5, top + 10, 0.3);
  if (t > tRun && t < tLeft && fl(t * 12) % 2) { set(x - 2, top + 3, 3); set(x + 15, top + 5, 3); }   // rattle
  if (bonk) {   // stars off the wall he's hit
    const D wx = bonk < 0 ? 0 : EW - 1, in = -bonk;
    for (int i = -1; i <= 1; i++) { set(wx, top - 3 + i * 2, 3); set(wx + in * 2, top - 3 + i * 3, 3); }
  }
}

// ---------------------------------------------------------------------------------------------------------
// BUN: tumbles over to the box and lands on top of it upside down, goes, then tumbles back right side up.
// ---------------------------------------------------------------------------------------------------------
void bun(D t) {
  const D tOn = 1.4, tGo = 1.9, tOff = 2.3 + EX(), tHome = tOff + 1.2;
  cue(0.3, SND_P_BUN_TUMBLE); cue(0.9, SND_P_BUN_TUMBLE); cue(tOn, SND_P_BUN_FLUMP); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_BUN_PLOP); cue(tOff, SND_P_BUN_UP); cue(tHome, SND_P_BUN_DONE);
  D cx = X0 + 7, cy = FL - 5, ang = 0;
  if (t < tOn) { const D k = ez(pr(t, 0, tOn)); cx = lerp(X0 + 7, 34, k); ang = k * PI; cy = lerp(FL - 5, FL - 9, k) - fabs(sin(k * 2 * PI)) * 2; }
  else if (t < tOff) { cx = 34; cy = FL - 9; ang = PI; }
  else if (t < tHome) { const D k = ez(pr(t, tOff, tHome)); cx = lerp(34, X0 + 7, k); ang = PI + k * PI; cy = lerp(FL - 9, FL - 5, k) - fabs(sin(k * 2 * PI)) * 2; }
  else { cx = X0 + 7; ang = 0; }
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, 33, FL - 4, 0.2);
  box(BEFORE + landed);
  open();
  rot(SPR_TN_BUN, jr(cx), jr(cy), ang, PO().S(t > tOn && t < tOff));
  close();
  if (t > tOn && t < tOff) for (int i = 0; i < 2; i++) { const D k = fmod(t * 1.3 + i * 0.5, 1); bubble(jr(30 + i * 6 + sin(k * 6) * 1.5), jr(FL - 14 - k * 10)); }   // steam
}

// ---------------------------------------------------------------------------------------------------------
// NETI: a little teapot. Walks up to the box, tips over, and pours them out of his spout; the lid rattles.
// ---------------------------------------------------------------------------------------------------------
void neti(D t) {
  const D tTip = 1.0, tGo = 1.8, tUp = 2.2 + EX(), tHome = tUp + 1.4;
  cue(tTip, SND_P_NETI_TIP); cue(tGo - 0.3, SND_P_NETI_LID); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_NETI_PLOP); cue(tUp + 0.1, SND_P_NETI_RIGHT); cue(tHome, SND_P_NETI_DONE);
  D x = X0, ang = 0;
  if (t < tTip) { x = jr(lerp(X0, 17, pr(t, 0, tTip))); }
  else if (t < tUp) { x = 17; ang = ez(pr(t, tTip, tTip + 0.6)) * 0.85; }
  else if (t < tUp + 0.5) { x = 17; ang = 0.85 * (1 - ez(pr(t, tUp, tUp + 0.5))); }
  else { x = jr(lerp(17, X0, pr(t, tUp + 0.5, tHome))); }
  // tip about his bottom right corner: the centre swings round it
  const D w = 16, h = 13, px = x + 11, py = FL;   // pivot (under the spout side of his body)
  const D ox = x + (w - 1) / 2 - px, oy = FL - h + 1 + (h - 1) / 2 - py;
  const D cx = px + ox * cos(ang) - oy * sin(ang), cy = py + ox * sin(ang) + oy * cos(ang);
  // the spout tip (sprite col 15, row 7) after the tip
  const D sx0 = x + 15 - px, sy0 = FL - h + 1 + 7 - py;
  const D sx = px + sx0 * cos(ang) - sy0 * sin(ang), sy = py + sx0 * sin(ang) + sy0 * cos(ang);
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, sx, sy, 0.3);
  box(BEFORE + landed);
  open();
  rot(SPR_TN_CURL, jr(cx), jr(cy), ang, PO().S(ang != 0 || (t > tTip && t < tUp)));
  if (ang != 0 && !(t > tTip && t < tUp))   // tipped, his eyes by hand, two dots each: turned with the sprite, one came out three
    for (int col : {3, 8}) {    // (their columns in his picture; rows 6 and 7, about its middle)
      const D ex = col - 7.5, ey = 0.5;
      const D px2 = jr(jr(cx) + ex * cos(ang) - ey * sin(ang)), py2 = jr(jr(cy) + ex * sin(ang) + ey * cos(ang) - 0.5);
      set(px2, py2, 3); set(px2, py2 + 1, 3);
    }
  close();
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, sx, sy, 0.3);
  if (t > tGo - 0.3 && t < tUp && fl(t * 14) % 2) set(jr(cx - 2), jr(cy - 8), 3);   // the lid rattles
}

// ---------------------------------------------------------------------------------------------------------
// DAPPER: sits on the edge of the box like a toilet, flushes (the box is left empty: he cleans up after himself),
// then washes his hands at a little sink.
// ---------------------------------------------------------------------------------------------------------
void sink(D x, D t, bool on) {
  // basin on a pedestal, with a tap
  for (int i = 0; i < 9; i++) set(x + i, FL - 9, 3);
  set(x, FL - 10, 3);   // (no lip on his side: it read as stray dots by his cheek)
  for (int i = 1; i < 8; i++) set(x + i, FL - 8, i == 1 || i == 7 ? 3 : 0);
  for (int i = 2; i < 7; i++) set(x + i, FL - 7, 3);
  for (int y = FL - 6; y <= FL; y++) { set(x + 3, y, 3); set(x + 5, y, 3); }
  set(x + 2, FL, 3); set(x + 6, FL, 3);
  line(x + 1, FL - 13, x + 1, FL - 11, 3); line(x + 1, FL - 13, x + 4, FL - 13, 3); set(x + 4, FL - 12, 3);   // the tap
  if (on) for (int i = 0; i < 2; i++) set(x + 4, FL - 11 + (fl(t * 12) + i) % 2, 2);   // running water
}
// he reads while he sits: a page is turned, then one goes; once for each poop (1 to 3 pages)
constexpr D DP_READ = 2.2, DP_FLIP0 = 2.8, DP_EACH = 1.0, DP_FLIP = 0.35;
inline D dpFlip(int k) { return DP_FLIP0 + k * DP_EACH; }                  // a page starts to turn
inline D dpPoop(int k) { return dpFlip(k) + DP_FLIP + 0.25; }              // then one goes
void magazine(D x, D y, D t) {   // held open: curved pages dipping to the spine, a picture on one, columns of print on the other
  static const char* const M[7] = {
    ".###...###.",
    "#   # #   #",
    "# oo # oo #",
    "# oo #    #",
    "# oo # oo #",
    "#    #    #",
    ".#### ####.",
  };
  for (int r = 0; r < 7; r++) for (int c = 0; c < 11; c++) {
    const char p = M[r][c];
    if (p != '.') set(x + c, y + r, p == '#' ? 3 : p == 'o' ? 2 : 0);
  }
  set(x + 5, y + 6, 3);                                                   // the foot of the spine
  for (int k = 0; k < NP; k++) {                                          // a page turning: right to left over the spine
    const D a = pr(t, dpFlip(k), dpFlip(k) + DP_FLIP);
    if (a <= 0 || a >= 1) continue;
    const D edge = jr(x + 5 + cos(a * PI) * 5), lift = jr(sin(a * PI) * 3), top = y + 1 - lift;
    for (D i = mn(edge, x + 5); i <= mx(edge, x + 5); i++) for (D j = 1; j < 4; j++) set(i, top + j, 0);
    line(x + 5, y + 1, edge, top, 3); line(edge, top, edge, top + 4, 3); line(x + 5, y + 5, edge, top + 4, 3);
  }
}
void dapper(D t) {
  // sits, reads, goes; hops down right beside the box, pulls the flush (a little lever on its wall) and everything
  // in the box swirls away; then hops over to the sink and washes his hands
  const D tSit = 1.7, tGo = dpPoop(0), tOff = dpPoop(NP - 1) + 0.6, tBeside = tOff + 0.5, tPull = tBeside + 0.1,
          tSwirl = tPull + 0.25, tGone = tSwirl + 0.95, tSink = tGone + 0.45, tWash = tSink + 0.2, tDone = tWash + 1.8;
  cue(tSit, SND_P_DAP_SIT); cue(DP_READ, SND_P_DAP_OPEN); for (int k = 0; k < NP; k++) { cue(dpFlip(k), SND_P_DAP_PAGE); cue(dpPoop(k), SND_P_DAP_PLOP); } cue(tOff, SND_P_DAP_OFF);
  cue(tPull, SND_P_DAP_LEVER); cue(tSwirl, SND_P_DAP_FLUSH); cue(tSwirl + 0.35, SND_P_DAP_GURGLE); cue(tGone - 0.1, SND_P_DAP_GURGLE); cue(tSink, SND_P_DAP_HOP);
  cue(tWash, SND_P_DAP_WASH); cue(tWash + 0.8, SND_P_DAP_WASH); cue(tDone - 0.2, SND_P_DAP_DONE);
  // standing hard by the box, his paw on the lever (any nearer and his body would cover it); the sink is a hop away
  constexpr D xBeside = 14, xSink = 10;
  D x = X0, y = FL - 15;
  if (t < 1.3) { x = jr(lerp(X0, 21, pr(t, 0, 1.3))); y -= stepBob(t); }
  else if (t < tSit) { const D k = ez(pr(t, 1.3, tSit)); x = jr(lerp(21, 24, k)); y = jr(lerp(FL - 15, FL - 19, k) - sin(k * PI) * 4); }
  else if (t < tOff) { x = 24; y = FL - 19; }
  else if (t < tBeside) { const D k = ez(pr(t, tOff, tBeside)); x = jr(lerp(24, xBeside, k)); y = jr(lerp(FL - 19, FL - 15, k) - sin(k * PI) * 4); }
  else if (t < tGone) { x = xBeside; }
  else if (t < tSink) { const D k = ez(pr(t, tGone, tSink)); x = jr(lerp(xBeside, xSink, k)); y = jr(FL - 15 - sin(k * PI) * 3); }
  else { x = xSink; }
  const bool sinkOn = t >= tGone;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += t < tSwirl ? fall(k, t, dpPoop(k), 33, FL - 4, 0.15) : 0;
  // the box: the pile, then the flush: it all goes round and round and down, and the box is empty
  const int inBox = BEFORE + landed;
  if (t < tSwirl) box(inBox);
  else {
    tray();
    if (t < tGone) {
      const D k = pr(t, tSwirl, tGone), cx = BX + BWD / 2.0, cy = FL - 2.5;
      const int n = BEFORE + NP < 12 ? BEFORE + NP : 12;
      for (int i = 0; i < n; i++) {   // each poop round the plughole, closing in and sinking
        const D a = k * 14 + i * 2 * PI / n, r = 4.2 * (1 - k);
        if (k < 0.85) put(SPR_POO, jr(cx - 1 + cos(a) * r), jr(cy - 0.5 + sin(a) * r * 0.45 + k * 1.5));
      }
      for (int i = 0; i < 6; i++) { const D a = -k * 18 + i * PI / 3, r = 1.2 + 3.5 * (1 - k * 0.6); set(jr(cx + cos(a) * r), jr(cy + sin(a) * r * 0.4), 2); }   // the water swirling
    }
  }
  // the lever on the box's left wall: up, then down while he pulls it
  const bool pulled = t >= tPull && t < tSwirl + 0.3;
  if (t >= tOff && t < tGone) { set(BX - 1, FL - 4, 3); if (pulled) { set(BX - 2, FL - 3, 3); } else { set(BX - 2, FL - 5, 3); } }
  if (sinkOn) sink(xSink - 10, t, t >= tWash && t < tDone);
  open();
  // He faces the way he goes, his tail out behind him: right on the way to the box and while he's at it (sat, and at
  // the lever), left when walking in from the right, hopping over to the sink and washing at it. His picture faces
  // right with his body in its cols 1..15: drawn a dot left that way, his body stands where the routine puts it.
  const bool left = PREWALK || t >= tGone;
  bool shut = t >= tWash && t < tDone && fmod(t - tWash, 0.6) >= 0.42;   // happy blinks while he washes
  for (int k = 0; k < NP; k++) shut = shut || (t > dpPoop(k) - 0.15 && t < dpPoop(k) + 0.3);   // a little strain as each goes
  // From climbing on until the flush is done his tail is tucked away: hanging off the seat over the box (or by the
  // lever) it looked like he was weeing. Its dots are the ones left of his body's left side, low down (he faces
  // right all that time).
  constexpr int TAIL_ROW = 12, BODY_LEFT = 3;
  if (t >= 1.3 && t < tGone) {
    put(SPR_S1C_IDLE, x - 1, y, PO().S(shut).R(0, TAIL_ROW - 1));
    put(SPR_S1C_IDLE, x - 1, y, PO().S(shut).R(TAIL_ROW, 99).C(BODY_LEFT, 99));
  } else put(SPR_S1C_IDLE, left ? x : x - 1, y, PO().S(shut).FX(left));
  close();
  if (t >= tBeside && t < tSwirl + 0.3) { set(x + 13, pulled ? FL - 4 : FL - 5, 3); set(x + 13, pulled ? FL - 3 : FL - 4, 3); }   // his paw on the lever
  if (t > DP_READ && t < tOff) magazine(x - 7, y + 7, t);   // reading a magazine while he sits
  if (t >= tWash && t < tDone) {   // suds
    for (int i = 0; i < 3; i++) { const D k = fmod(t * 0.9 + i / 3.0, 1); bubble(jr(xSink - 8 + i * 2 + sin(k * 7 + i)), jr(FL - 12 - k * 8)); }
  }
  if (t >= tGone - 0.1 && t < tGone + 0.3) spark(BX + 4, FL - 9);   // all clean
  if (t >= tDone - 0.2 && t < tDone + 0.4) spark(x - 3, FL - 18);
}

// ---------------------------------------------------------------------------------------------------------
// LOAF: stays put and sends his long loaf of a butt up, over the wall of the box and down into it.
// ---------------------------------------------------------------------------------------------------------
D loafPath(D s, D& px, D& py, D x) {
  // the middle of his butt: out of the back of the loaf (the body is 5 dots thick, centred on FL-2), round and up,
  // across to over the box, and down into it. Returns the path's length.
  const D ax = x + 14, ay = FL - 2, rx = x + 17, upY = FL - 13, bx = 34, by = FL - 4;
  const D l0 = rx - ax, l1 = ay - upY, l2 = bx - rx, l3 = by - upY, L = l0 + l1 + l2 + l3;
  if (s < l0) { px = ax + s; py = ay; }
  else if (s < l0 + l1) { px = rx; py = ay - (s - l0); }
  else if (s < l0 + l1 + l2) { px = rx + (s - l0 - l1); py = upY; }
  else { px = bx; py = upY + (s - l0 - l1 - l2); }
  return L;
}
void loaf(D t) {
  const D tUp = 0.9, tGo = 2.4, tBack = 2.8 + EX(), tHome = tBack + 1.6;
  cue(tUp, SND_P_LOAF_STRETCH); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_LOAF_PLOP); cue(tBack, SND_P_LOAF_RETRACT); cue(tHome - 0.3, SND_P_LOAF_DONE);
  D x = 9;
  if (t < tUp) x = jr(lerp(X0, 9, pr(t, 0, tUp - 0.1)));
  else if (t > tBack + 0.9) x = jr(lerp(9, X0, pr(t, tBack + 0.9, tHome)));
  D dummy, L = loafPath(0, dummy, dummy, x);
  const D stub = 3;   // the back of the loaf, before the butt starts to grow
  D reach = 0;
  if (t >= tUp && t < tBack) reach = ez(pr(t, tUp, tUp + 1.1));
  else if (t >= tBack && t < tBack + 0.9) reach = 1 - ez(pr(t, tBack, tBack + 0.9));
  const D len = stub + reach * (L - stub);
  D ex, ey; loafPath(len, ex, ey, x);
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, ex - 1, ey + 2, 0.15);
  box(BEFORE + landed);
  const bool shut = t > tGo - 0.4 && t < tBack + 0.2;
  open();
  if (reach < 0.01) put(SPR_AD_LOAF, x, FL - 10, PO().S(shut));
  else {
    // one body: the front of the loaf (head and all) and the butt growing out of its back, outlined as one shape
    maskClear();
    silBegin(); put(SPR_AD_LOAF, x, FL - 10); silEnd(x + 14);   // the loaf, cut off just past his head
    for (D s = 0; s <= len; s += 0.5) { D px, py; loafPath(s, px, py, x); maskDisc(px, py, 2); }
    maskOutline();
    put(SPR_AD_LOAF, x, FL - 10, PO().Face().S(shut));
  }
  close();
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, ex - 1, ey + 2, 0.15);
  if (reach > 0.95 && t > tGo - 0.4 && t < tGo + EX()) strain(ex + 3, ey - 3, t);
}

// ---------------------------------------------------------------------------------------------------------
// PUDDLE: flows up to the box and pours itself against its wall: up the outside, over the top and down in, until
// all of it is in the box (the box's shape, bulging over the walls). Goes, then reverses out the same way, back over
// the wall, and backs off home, leaving it behind.
// ---------------------------------------------------------------------------------------------------------
// Puddles at w x h, left column x, bottom row on the floor. outline: the outline's shade (into the silhouette: 1);
// face: the eyes and mouth too (eyes left out when shut). Scaled by its shape, so the outline never breaks.
void puddleShape(D x, D w, D h, int outline, bool face, bool shut) {
  const int W = (int)mn(SHAPE_MAX, mx(1, jr(w))), H = (int)mn(SHAPE_MAX, mx(1, jr(h)));
  static uint8_t* const s = bigNew<uint8_t>(SHAPE_MAX * SHAPE_MAX);
  shapeScale(SPR_AD_PUDDLE, W, H, s);
  for (int r = 0; r < H; r++) for (int c = 0; c < W; c++) {
    const uint8_t v = s[r * W + c];
    if (v == 1 ? outline : face && (v == 3 || (v == 2 && !shut))) set(x + c, FL - H + 1 + r, v == 1 ? outline : 3);
  }
}
// the pour's path, s 0..1: up the outside of the wall, over the top, down the inside
void pourAt(D s, D& px, D& py) {
  const D xw = BX - 1.5, top = FL - 3.5, xi = BX + 2.5, a = 0.38, b = 0.66;   // (a, b: where the legs meet)
  if (s < a) { px = xw; py = lerp(FL - 2, top, s / a); }
  else if (s < b) { const D k = (s - a) / (b - a); px = lerp(xw, xi, k); py = top - sin(k * PI) * 1.5; }
  else { px = xi; py = lerp(top, FL - 2, (s - b) / (1 - b)); }
}
// ^ (eyes shut)
void caret(D x, D y) { set(x - 1, y + 1, 3); set(x, y, 3); set(x + 1, y + 1, 3); }
// One frame of the pour: k 0 = all of them outside, pressed to the wall (left column x); 1 = all of them in the box.
// Body, stream and pool are one shape with one outline; the face goes with whichever holds most of them.
void puddlePour(D k, D x, bool shut) {
  const D head = ez(pr(k, 0, 0.35)), tail = ez(pr(k, 0.72, 1));   // the stream's front and back, along its path
  const D body = 1 - ez(pr(k, 0.2, 0.85)), pool = ez(pr(k, 0.3, 0.95));
  const D bw = jr(lerp(4, 20, body)), bh = jr(lerp(2, 9, sqrt(body))), bl = x + 20 - bw;   // (right side stays at the wall)
  const int ph = (int)jr(lerp(1, 7, pool));
  maskClear();
  if (body > 0.02) { silBegin(); puddleShape(bl, bw, bh, 1, false, false); silEnd(); }
  if (head > tail) for (D s = tail; s <= head + 1e-9; s += 0.02) { D px, py; pourAt(s, px, py); maskDisc(px, py, 1.5); }
  if (pool > 0.02)   // the box's shape from the floor up, wall to wall; over the walls its top corners round off
    for (int y = FL - ph + 1; y <= FL; y++) {
      const int in = y == FL - ph + 1 && ph > 3 ? 1 : 0;
      for (int xx = BX + in; xx <= BX + BWD - 1 - in; xx++) if (y >= 0 && xx >= 0 && xx < EW) MASK[y * EW + xx] = 1;
    }
  maskOutline();
  if (k < 0.45) {   // on the body
    puddleShape(bl, bw, bh, 0, true, shut);
    if (shut) { const D ey = FL - bh + 1 + jr(3 * (bh - 1) / 8); caret(bl + jr(6 * (bw - 1) / 19), ey); caret(bl + jr(12 * (bw - 1) / 19), ey); }
  } else if (k > 0.75 && ph >= 6) {   // in the box
    const D ey = FL - ph + 3;
    for (D ex : {(D)BX + 3, (D)BX + 7}) { if (shut) caret(ex, ey); else { set(ex, ey, 3); set(ex, ey + 1, 3); } }
    set(BX + 5, ey + 2, 3);
  }   // (in between, it's all on its way over the wall)
}
void puddle(D t) {
  const D tAt = 0.6, tIn = tAt + 1.6, tGo = tIn + 0.3, tOut = tGo + 0.4 + EX(), tOff = tOut + 1.6, tHome = tOff + 0.7;
  cue(tAt, SND_P_PUDDLE_POUR); cue(tIn, SND_P_PUDDLE_SETTLE); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_PUDDLE_PLOP);
  cue(tOut + 0.2, SND_P_PUDDLE_UNPOUR); cue(tOff, SND_P_PUDDLE_LAND); cue(tHome, SND_P_PUDDLE_DONE);
  const D wallX = BX - 20;   // their left column, pressed up to the box's wall
  int landed = 0; for (int k = 0; k < NP; k++) landed += t >= tGo + k * G;
  box(BEFORE + landed);   // (hidden under them while they're in the box: left behind when they pour back out)
  open();
  if (t < tAt || t >= tOff) {   // flowing over to the wall, and backing off home after: themselves, sloshing a little
    const D k = t < tAt ? ez(pr(t, 0, tAt)) : 1 - ez(pr(t, tOff, tHome));
    const D slosh = sin((t < tAt ? k : 1 - k) * PI);
    puddleShape(jr(lerp(X0, wallX, k)), jr(20 + slosh), jr(9 - slosh), 3, true, false);
  } else {
    const D k = t < tIn ? pr(t, tAt, tIn) : t < tOut ? 1 : 1 - pr(t, tOut, tOff);   // (back out: the pour in reverse)
    puddlePour(k, wallX, (k > 0.15 && k < 0.95) || (t > tGo - 0.3 && t < tGo + EX() + 0.2));
    if (t >= tIn && t < tOut && fl(t * 6) % 2) set(BX + 4 + (fl(t * 3) % 3) - 1, FL - 3, 2);   // bubbles while they go
  }
  close();
  if (t >= tAt && t < tOff) tray();   // (the box's walls in front of the part of them that's in it)
}

// ---------------------------------------------------------------------------------------------------------
// JELLY: a jellyfish. Swims up in pulses (squeeze and glide), across over the box, and lets go from the frills.
// ---------------------------------------------------------------------------------------------------------
void jelly(D t) {
  const D tSwim = 0.3, tOver = 2.0, tGo = 2.6, tBack = 3.1 + EX(), tHome = tBack + 1.6;   // (a moment's hover over the box before he goes)
  for (int i = 0; i < 4; i++) cue(tSwim + i * 0.45, SND_P_JELLY_PULSE); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_JELLY_PLOP); cue(tBack + 1.3, SND_P_JELLY_LAND); cue(tHome, SND_P_JELLY_DONE);
  D x = X0, lift = 0, w = 14, h = 14;
  const D pulse = fmod(t * 2.2, 1);   // each swim stroke: squeeze (narrow, tall), then glide
  const bool swim = t >= tSwim && t < tBack + 1.3;
  if (swim) { w = pulse < 0.3 ? 12 : 14 + (pulse < 0.5 ? 1 : 0); h = pulse < 0.3 ? 15 : 13; }
  if (t < tSwim) {}
  else if (t < tOver) { const D k = ez(pr(t, tSwim, tOver)); x = jr(lerp(X0, 26, k)); lift = jr(k * 9); }
  else if (t < tBack) { x = 26; lift = 9 + jr(sin(t * 4)); }
  else if (t < tBack + 1.3) { const D k = ez(pr(t, tBack, tBack + 1.3)); x = jr(lerp(26, X0, k)); lift = jr(9 * (1 - k)); }
  const D top = FL - h + 1 - lift, cx = x + 7;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, cx - 1, top + h, 0.3);
  box(BEFORE + landed);
  open();
  const D lx = jr(cx - w / 2);
  const bool shut = t > tGo - 0.1 && t < tBack;
  warp(SPR_AD_JELLY, lx, top, w, h, PO().S(true));
  // the eyes by hand: squeezed thin mid-stroke, the picture's two-dot eyes dropped out (cols 6 and 10, rows 5-6 of 14)
  const D e1 = lx + jr(6 * (w - 1) / 13.0), e2 = lx + jr(10 * (w - 1) / 13.0), ey = top + jr(5 * (h - 1) / 13.0);
  if (!shut) { set(e1, ey, 3); set(e1, ey + 1, 3); set(e2, ey, 3); set(e2, ey + 1, 3); }
  else { set(e1 - 1, ey + 1, 3); set(e1, ey + 1, 3); set(e2, ey + 1, 3); set(e2 + 1, ey + 1, 3); }   // (squeezed shut while he goes)
  close();
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, cx - 1, top + h, 0.3);
}

// ---------------------------------------------------------------------------------------------------------
// SPROUT: spins his leaf like a helicopter, lifts off, hovers over the box, and flies home.
// ---------------------------------------------------------------------------------------------------------
void sprout(D t) {
  const D tSpin = 0.6, tLift = 1.2, tGo = 2.4, tBack = 2.8 + EX(), tLand = tBack + 1.3;
  cue(tSpin, SND_P_SPROUT_SPIN); cue(tLift + 0.4, SND_P_SPROUT_LIFT); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_SPROUT_PLOP); cue(tBack + 0.4, SND_P_SPROUT_HOME); cue(tLand, SND_P_SPROUT_LAND); cue(tLand + 0.4, SND_P_SPROUT_DONE);
  D x = X0, lift = 0;
  if (t < tLift) { x = X0; }
  else if (t < tGo - 0.1) { const D k = ez(pr(t, tLift, tGo - 0.1)); x = jr(lerp(X0, 26, k)); lift = jr(k * 11); }
  else if (t < tBack) { x = 26; lift = 11 + jr(sin(t * 6) * 0.6); }
  else if (t < tLand) { const D k = ez(pr(t, tBack, tLand)); x = jr(lerp(26, X0, k)); lift = jr(11 * (1 - k)); }
  const bool spin = t >= tSpin && t < tLand + 0.2;
  const D top = FL - 14 - lift;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, x + 6, top + 15, 0.3);
  box(BEFORE + landed);
  open();
  put(SPR_TN_SPROUT, x, top, PO().R(5, 14).S(t > tGo - 0.2 && t < tBack));
  // the leaf: spinning, it squashes from full width to a line and back
  if (spin) { const D sw = fabs(cos(t * 22)); const D w = mx(1, jr(15 * sw)); warp(SPR_TN_SPROUT, jr(x + 7 - (w - 1) / 2), top, w, 4, PO().R(0, 3)); set(x + 7, top + 4, 3); }
  else put(SPR_TN_SPROUT, x, top, PO().R(0, 4));
  close();
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, x + 6, top + 15, 0.3);
  if (spin && fl(t * 10) % 2) { set(x - 1, top + 1, 2); set(x + 15, top + 1, 2); }   // whirr
}

// ---------------------------------------------------------------------------------------------------------
// SPIKYBOI: throws his cactus up into the ceiling (where it sticks, wobbling), carries his pot over and puts it
// upside down on the box, goes, carries it back, and the cactus drops back in.
// ---------------------------------------------------------------------------------------------------------
void spiky(D t) {
  const D tThrow = 0.7, tStick = 1.0, tHop = 1.4, tOn = 2.0, tGo = 2.4, tOff = 2.8 + EX(), tBackPot = tOff + 0.6, tDrop = tBackPot + 0.5, tEnd = tDrop + 0.6;
  cue(tThrow, SND_P_SPIKY_THROW); cue(tStick, SND_P_SPIKY_STICK); cue(tHop, SND_P_SPIKY_HOP); cue(tOn, SND_P_SPIKY_POTON); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_SPIKY_PLOP);
  cue(tOff, SND_P_SPIKY_POTOFF); cue(tDrop + 0.3, SND_P_SPIKY_CATCH); cue(tEnd, SND_P_SPIKY_DONE);
  const D home = X0;
  // the cactus
  D cxp = home, cyp = FL - 12, wob = 0;
  if (t < tThrow) { cxp = jr(lerp(X0, home, pr(t, 0, tThrow))); }
  else if (t < tStick) { const D k = pr(t, tThrow, tStick); cyp = jr(lerp(FL - 12, 0, k * (2 - k))); }
  else if (t < tDrop) { cyp = 0; wob = jr(sin((t - tStick) * 25) * 1.5 * exp(-(t - tStick) * 3)); }
  else if (t < tDrop + 0.3) { const D k = pr(t, tDrop, tDrop + 0.3); cyp = jr(lerp(0, FL - 12, k * k)); }
  // the pot
  D px = home, py = FL - 6; bool up = false; D potAng = 0;
  if (t < tThrow) px = jr(lerp(X0, home, pr(t, 0, tThrow)));
  else if (t >= tHop && t < tOn) { const D k = ez(pr(t, tHop, tOn)); px = jr(lerp(home, 27, k)); py = jr(lerp(FL - 6, FL - 10, k) - sin(k * PI) * 6); potAng = k * PI; }
  else if (t >= tOn && t < tOff) { px = 27; py = FL - 10; up = true; }
  else if (t >= tOff && t < tBackPot) { const D k = ez(pr(t, tOff, tBackPot)); px = jr(lerp(27, home, k)); py = jr(lerp(FL - 10, FL - 6, k) - sin(k * PI) * 6); potAng = PI - k * PI; }
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, 33, FL - 4, 0.2);
  box(BEFORE + landed);
  open();
  const bool happy = t >= tEnd - 0.4;
  if (potAng > 0.01 && potAng < PI - 0.01) rot(happy ? X_POTH : X_POT, px + 6, py + 3, potAng);
  else put(happy ? X_POTH : X_POT, px, py, PO().FY(up).S(up && t > tGo - 0.2 && t < tGo + EX()));
  close();
  put(X_CACTUS, cxp + wob, cyp);
  if (t >= tStick && t < tStick + 0.25) { spark(cxp - 2, 1); spark(cxp + 12, 1); }
  if (t >= tStick && t < tDrop) { set(cxp + 2, 0, 2); set(cxp + 10, 0, 2); }   // cracks in the ceiling
}

// ---------------------------------------------------------------------------------------------------------
// PUFF: lets his air out and zips round the room like a let-go balloon, lands in the box tiny, goes, and
// puffs himself back up as he bounces out.
// ---------------------------------------------------------------------------------------------------------
void puff(D t) {
  const D tLet = 0.5, tIn = 2.0, tGo = 2.3, tOut = 2.7 + EX(), tHome = tOut + 1.0;
  cue(tLet, SND_P_PUFF_LETGO); cue(tLet + 0.4, SND_P_PUFF_ZIP); cue(tLet + 0.9, SND_P_PUFF_ZIP); cue(tIn, SND_P_PUFF_LAND); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_PUFF_PLOP); cue(tOut, SND_P_PUFF_INFLATE); cue(tHome, SND_P_PUFF_DONE);
  D cx = X0 + 9, by = FL, w = 19, h = 13;
  if (t < tLet) {}
  else if (t < tIn) {
    const D k = pr(t, tLet, tIn);
    w = jr(lerp(19, 9, mn(1, k * 2.5))); h = jr(lerp(13, 7, mn(1, k * 2.5)));
    // a wild loop round the room, ending over the box
    cx = lerp(X0 + 9, BX + BWD / 2, k) + sin(k * 11) * 10 * (1 - k); by = lerp(FL, FL - 1, k) - sin(k * PI) * 16 + cos(k * 13) * 3 * (1 - k);
  }
  else if (t < tOut) { cx = BX + BWD / 2; by = FL - 1; w = 9; h = 7; }
  else if (t < tHome) { const D k = ez(pr(t, tOut, tHome)); w = jr(lerp(9, 19, mn(1, k * 2))); h = jr(lerp(7, 13, mn(1, k * 2))); cx = lerp(BX + BWD / 2, X0 + 9, k); by = FL - sin(k * PI) * 6; }
  int landed = 0; for (int k = 0; k < NP; k++) landed += t >= tGo + k * G;
  box(BEFORE + (t >= tOut ? NP : 0));
  open();
  if (w >= 15) warp(SPR_AD_PUFF, jr(cx - w / 2), jr(by - h + 1), w, h, PO().S(t > tLet && t < tOut));
  else {   // shrunk: a little round balloon of himself (an ellipse, two ears, two shut eyes)
    const D rx = (w - 1) / 2, ry = (h - 1) / 2, ccx = jr(cx), ccy = jr(by - ry);
    for (D a = 0; a < 2 * PI; a += 0.05) set(ccx + jr(cos(a) * rx), ccy + jr(sin(a) * ry), 3);
    set(ccx - 2, ccy - ry - 1, 3); set(ccx + 2, ccy - ry - 1, 3);
    set(ccx - 2, ccy, 3); set(ccx - 1, ccy, 3); set(ccx + 1, ccy, 3); set(ccx + 2, ccy, 3);
  }
  close();
  if (t >= tIn && t < tOut) tray();
  if (t > tLet && t < tIn) { const D k = pr(t, tLet, tIn); for (int i = 0; i < 3; i++) set(jr(cx - (w / 2 + 2 + i * 2) * cos(k * 11)), jr(by - h / 2 + i), 2); }   // air rushing out
  if (t >= tOut && t < tOut + 0.25) spark(jr(cx + 8), jr(by - 12));
  (void)landed;
}

// ---------------------------------------------------------------------------------------------------------
// SLOSH: a lava lamp. Rolls over to the box and up onto its rim. The lump of what he has eaten, floating in his
// liquid, draws itself in and darkens into a poop, which sinks slowly down through him and out. (Nothing eaten: a
// lump gathers out of his liquid first. Two or three poops: the lump gives a piece to each.)
// He is drawn with slosh::picture, the picture home draws him with, on the row home stands him on, from where he
// stood and how (FROM), and he ends upright with his liquid level: no jump into the trip and none out of it. On the
// floor he rolls; the only time he leaves it is up onto the box and down again.
// ---------------------------------------------------------------------------------------------------------
constexpr D SL_FLOOR = FL - 12, SL_RIM = FL - 15;   // his top row on the floor (home's) and sat up on the rim
constexpr D SL_HOP = 18, SL_ON = 25, SL_OFF = 16;   // his left column where he leaves the floor, on the rim, and where he comes down
constexpr D SL_SINK = 0.9, SL_TURN = 0.36, SL_DARK = 0.12;   // seconds: a poop sinking through him; the lump drawing in for it; the last of that, darkening
inline D sloshEnd(D x0) { return mn(x0, 13); }      // where he ends up: where he was, or beside the box if that's where the box now is
struct SloshT { D tA, tUp, tSink, tOff, tDown, tHome, end; };
SloshT sloshTimes(D x0, int np) {
  SloshT T;
  T.tA = 0.3 + fabs(SL_HOP - x0) / 20;                        // over to the box
  T.tUp = T.tA + 0.4;                                          // up onto its rim
  T.tSink = T.tUp + 0.4;                                       // the first poop starts down
  T.tOff = T.tSink + SL_SINK + 0.3 + G * (np - 1);             // the last is out: off he comes
  T.tDown = T.tOff + 0.5;
  T.tHome = T.tDown + 0.3 + fabs(SL_OFF - sloshEnd(x0)) / 20;  // and back
  T.end = T.tHome + 0.2;
  return T;
}
using slosh::rollTurn; using slosh::rollSlop;   // (how a roll turns his face and throws his liquid: slosh.h, as in his meal)
inline D landSlop(D way, D s) { return s < 0 ? 0 : way * 0.9 * sin(s * 7) * exp(-s * 2.5); }   // he comes down: it surges on the way he was going, and swings back
void sloshPut(D x, D y, D turn, D q, int lump, bool shut) {
  slosh::Look L;
  L.turn = (float)turn; L.q = (float)mx(-slosh::Q_MAX, mn(slosh::Q_MAX, q)); L.lump = lump;
  const Sprite& s = SPRITES[SPR_TN_SLOSH];
  uint8_t px[slosh::PX];
  if (!slosh::picture(px, L)) { put(SPR_TN_SLOSH, x, y, PO().S(shut)); return; }
  for (int r = 0; r < s.h; r++) for (int c = 0; c < s.w; c++) {
    const uint8_t v = px[r * s.w + c];
    if (!v) continue;
    set(x + c, y + r, v == 4 ? 2 : 3);
    if (v == 2 && shut && c + 1 < s.w && !px[r * s.w + c + 1]) set(x + c + 1, y + r, 3);   // (eyes closed: a dash each, as home's blink)
  }
}
void slosh(D t) {
  const SloshT T = sloshTimes(X0, NP);
  cue(T.tUp, SND_P_SLOSH_UP); for (int k = 0; k < NP; k++) { cue(T.tSink + k * G, SND_P_SLOSH_SINK); cue(T.tSink + k * G + SL_SINK, SND_P_SLOSH_PLOP); } cue(T.tOff, SND_P_SLOSH_OFF); cue(T.tHome, SND_P_SLOSH_DONE);
  // where he is, how far over he's rolled, where his liquid is, at any moment of the trip
  const D endX = sloshEnd(X0), d1 = SL_HOP - X0, d2 = endX - SL_OFF;
  auto pose = [&](D tt, D& x, D& y, D& turn, D& q) {
    x = X0; y = SL_FLOOR; turn = 0; q = 0;
    if (tt < T.tA) { const D k = pr(tt, 0, T.tA); x = X0 + d1 * ez(k); turn = rollTurn(d1, k); q = rollSlop(d1, k); }
    else if (tt < T.tUp) { const D kl = pr(tt, T.tA, T.tUp), k = ez(kl); x = lerp(SL_HOP, SL_ON, k); y = lerp(SL_FLOOR, SL_RIM, k) - sin(k * PI) * 4; turn = 0.6 * sin(kl * PI); q = -1.0 * sin(kl * PI) * ez(mn(1, kl * 3)); }
    else if (tt < T.tOff) { x = SL_ON; y = SL_RIM; q = landSlop(1, tt - T.tUp); }
    else if (tt < T.tDown) { const D kl = pr(tt, T.tOff, T.tDown), k = ez(kl); x = lerp(SL_ON, SL_OFF, k); y = lerp(SL_RIM, SL_FLOOR, k) - sin(k * PI) * 4; turn = -0.6 * sin(kl * PI); q = 1.0 * sin(kl * PI) * ez(mn(1, kl * 3)); }
    else { const D k = pr(tt, T.tDown, T.tHome); x = SL_OFF + d2 * ez(k); if (tt < T.tHome) { turn = rollTurn(d2, k); q = rollSlop(d2, k); } q += landSlop(-1, tt - T.tDown); }
    for (int k = 0; k < NP; k++) { const D s = tt - (T.tSink + k * G + SL_SINK); if (s >= 0) q += 0.3 * sin(s * 9) * exp(-s * 5); }   // each one out ripples it
    // (as home left him: still rolled over a little, his liquid still swinging)
    turn += FROM.turn * (1 - ez(pr(tt, 0, 0.35)));
    q += slosh::carryOn(FROM.q, FROM.v, tt);
    q *= 1 - ez(pr(tt, T.tHome - 0.15, T.tHome + 0.1));   // level by the end: home picks up from there
    x = jr(x); y = jr(y);
  };
  D x, y, turn, q;
  pose(t, x, y, turn, q);
  // the lump: g0 to begin with. Each poop takes its piece: the lump draws in to the size of one (SL_TURN), darkens
  // (SL_DARK), and that goes down, leaving what's left for the next
  const int g0 = slosh::lumpOf(FROM.fill);
  auto left = [&](int k) { return g0 * (NP - 1 - k) / NP; };   // the lump once poop k has gone
  int lump = g0, dark = 0;                                     // dark: 1 its lower half has darkened, 2 all of it
  for (int k = 0; k < NP; k++) {
    const D t0 = T.tSink + k * G;
    const int was = k ? left(k - 1) : g0, one = (int)mx(left(k), slosh::LUMP_POO);
    if (t < t0 - SL_TURN) break;
    if (t < t0 - SL_DARK) { lump = (int)jr(lerp(was, one, pr(t, t0 - SL_TURN, t0 - SL_DARK))); dark = 0; }
    else if (t < t0) { lump = one; dark = t < t0 - SL_DARK / 2 ? 1 : 2; }
    else { lump = left(k); dark = 0; }
  }
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, T.tSink + k * G + SL_SINK, SL_ON + 6, SL_RIM + 10, 0.15);
  box(BEFORE + landed);
  open();
  sloshPut(x, y, turn, q, lump, t > T.tSink - SL_TURN && t < T.tOff);
  close();
  if (dark) {   // the lump, turning: where it floats
    slosh::Look L; L.q = (float)q; L.lump = lump;
    int c, r;
    if (slosh::lumpSpot(L, c, r)) { for (int i = -1; i <= 1; i++) set(x + c + i, y + r, 3); if (dark > 1) set(x + c, y + r - 1, 3); }
  }
  for (int k = 0; k < NP; k++) {   // sinking through him, slowly, like wax: from where it floated, a wander to one side and back, out of his bottom
    const D t0 = T.tSink + k * G;
    if (t < t0 || t >= t0 + SL_SINK) continue;
    D sx, sy, st, sq; pose(t0, sx, sy, st, sq);
    slosh::Look L; L.q = (float)sq; L.lump = (int)mx(left(k), slosh::LUMP_POO);
    int c = 7, r = slosh::SURF + 1;
    slosh::lumpSpot(L, c, r);
    const D kk = pr(t, t0, t0 + SL_SINK);
    put(SPR_POO, x + jr(lerp(c, 7, mn(1, kk * 3)) + sin(kk * 2 * PI) * 1.5) - 1, y + jr(lerp(r, 11, kk)) - 1);
  }
  for (int k = 0; k < NP; k++) fall(k, t, T.tSink + k * G + SL_SINK, SL_ON + 6, SL_RIM + 10, 0.15);
}

// ---------------------------------------------------------------------------------------------------------
// WOBBLES: an accordion. Pumps a couple of wheezy squeezes, springs over to the box with his bellows pulled out, goes,
// and springs back. His face sits inside the bellows: the folds are only ever in his sides and below his chin.
// ---------------------------------------------------------------------------------------------------------
// w wide (odd), h tall, standing on row `bottom`, centred on cx; lean: how far his top trails to one side
void accordion(D cx, D bottom, int w, int h, D lean, bool shut) {
  const int hw = (w - 1) / 2;
  const D top = bottom - h + 1;
  auto at = [&](int r) { return cx + jr(lean * (h - 1 - r) / (h - 1)); };
  for (int r = 0; r < h; r++) {
    const D c = at(r);
    if (r == 0 || r == h - 1) { for (int i = -(hw - 2); i <= hw - 2; i++) set(c + i, top + r, 3); continue; }
    const int side = (r % 2) ? hw - 2 : hw - 1;      // the pleats: in, out, in, out
    set(c - side, top + r, 3); set(c + side, top + r, 3);
    if (r >= 7 && !(r % 2)) for (int i = 1 - side; i < side; i++) set(c + i, top + r, 2);   // the bellows' folds, all under his chin
  }
  const int ey = h > 7 ? 3 : 2;                      // (squeezed right down, his face rides lower in him)
  if (!shut) { set(at(ey) - 1, top + ey, 3); set(at(ey) + 1, top + ey, 3); }
  else for (int i = 1; i <= 2; i++) { set(at(ey) - i, top + ey, 3); set(at(ey) + i, top + ey, 3); }   // screwed shut
  set(at(ey + 2), top + ey + 2, 3);                  // mouth
}
void wobbles(D t) {
  const D tGo = 2.3, tBack = 2.8 + EX(), T1 = 0.6, T2 = 1.9;
  cue(0.05, SND_P_WOB_WHEEZE); cue(T1, SND_P_WOB_SPRING); cue(T2 - 0.15, SND_P_WOB_LAND); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_WOB_PLOP); cue(tBack, SND_P_WOB_BACK); cue(tBack + 1.3, SND_P_WOB_LAND); cue(tBack + 1.7, SND_P_WOB_DONE);
  box(BEFORE + (t >= tBack ? NP : 0));
  open();
  constexpr D xBox = BX_WIDE + 8;         // the middle of the box (a big one for him: see render)
  constexpr int W = 13;                   // his width, always: only his height ever changes
  const D xHome = X0 + 6;
  // a spring from one spot to the other (k 0..1): crouched, then pulled out long in the air, then squashed
  auto spring = [&](D k, D from, D to) {
    if (k < 0.15) { accordion(from, FL, W, (int)jr(lerp(10, 7, k / 0.15)), 0, false); return; }
    const D m = pr(k, 0.15, 0.9), way = to > from ? 1 : -1;
    if (k < 0.9) accordion(jr(lerp(from, to, m)), FL - jr(sin(m * PI) * 9), W, (int)jr(8 + sin(m * PI) * 8), -way * jr(sin(m * 2 * PI) * 3), false);
    else accordion(to, FL, W, 7, 0, false);
  };
  if (t <= 0) put(SPR_TN_WOBBLES, X0, FL - 9);
  else if (t < T1) accordion(xHome, FL, W, (int)jr(10 + sin(pr(t, 0, T1) * 4 * PI) * 3), 0, false);   // two squeezes
  else if (t < T2) spring(pr(t, T1, T2), xHome, xBox);
  else if (t < tBack) {   // in the box: squeezed down to go, pumping once for each
    const D a = tGo - 0.3, z = tGo + EX() + 0.15;
    int h = 10; bool shut = false;
    if (t >= a && t < z) { shut = true; h = 6 + (int)(fl((t - a) / (G / 2)) % 2); }          // way down, eyes shut, pumping once for each
    else if (t >= a - 0.1 && t < a) h = 8;                                                   // on the way down
    else if (t >= z && t < z + 0.15) h = 8;                                                  // and up again
    accordion(xBox, FL, W, h, 0, shut);
  }
  else if (t < tBack + 1.3) spring(pr(t, tBack, tBack + 1.3), xBox, xHome);
  else if (t < tBack + 1.9) { const D k = t - tBack - 1.3; accordion(xHome, FL, W, (int)jr(10 - sin(k * 16) * 3 * exp(-k * 5)), 0, false); }   // one last wheeze
  else put(SPR_TN_WOBBLES, X0, FL - 9);
  close();
  if (t >= T2 && t < tBack) tray();
  // the air puffing out of him as he squeezes
  if ((t > 0.2 && t < 0.3) || (t > 0.5 && t < T1)) for (int d = -1; d <= 1; d += 2) { set(xHome + d * 8, FL - 4, 2); set(xHome + d * 9, FL - 6, 2); }
}

// ---------------------------------------------------------------------------------------------------------
// MALLOW: a toasting stick comes down, skewers him, carries him over the box (EEK), and puts him back.
// ---------------------------------------------------------------------------------------------------------
void mallow(D t) {
  const D tStick = 0.4, tUp = 1.0, tOver = 1.8, tGo = 2.1, tBack = 2.6 + EX(), tDown = tBack + 0.8, tOut = tDown + 0.5;
  cue(tStick + 0.3, SND_P_MALLOW_EEK); cue(tUp, SND_P_MALLOW_LIFT); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_MALLOW_PLOP); cue(tBack, SND_P_MALLOW_BACK); cue(tDown, SND_P_MALLOW_DOWN); cue(tOut + 0.3, SND_P_MALLOW_DONE);
  D x = X0, lift = 0, stickY = -12;
  if (t < tStick) stickY = -12;
  else if (t < tUp) { stickY = lerp(-12, FL - 14, ez(pr(t, tStick, tStick + 0.4))); }
  else if (t < tOver) { const D k = ez(pr(t, tUp, tOver)); x = jr(lerp(X0, 28, k)); lift = jr(sin(mn(1, k * 1.6) * PI / 2) * 10); }
  else if (t < tBack) { x = 28; lift = 10; }
  else if (t < tDown) { const D k = ez(pr(t, tBack, tDown)); x = jr(lerp(28, X0, k)); lift = jr(10 * (1 - k)); }
  else if (t < tOut) stickY = lerp(FL - 14, -12, ez(pr(t, tDown, tOut)));
  if (t >= tUp && t < tDown) stickY = FL - 14 - lift;
  const D top = FL - 9 - lift;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, x + 5, top + 10, 0.3);
  box(BEFORE + landed);
  open();
  put(SPR_TN_MALLOW, x, top, PO().S(t > tStick + 0.3 && t < tDown));
  close();
  // the stick: down from the top right, angled, its tip in his top
  const D tipX = x + 6, tipY = stickY + 7;
  if (tipY > -2) line(tipX, tipY, tipX + 10, tipY - 14, 3);
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, x + 5, top + 10, 0.3);
  if (t > tStick + 0.3 && t < tDown && fl(t * 8) % 2) { set(x - 2, top + 2, 3); set(x - 3, top + 4, 3); }   // wriggle
}

// ---------------------------------------------------------------------------------------------------------
// TOASTY: a toaster. Each poop pops up out of his top (DING!) like toast and sails into the box.
// ---------------------------------------------------------------------------------------------------------
void toasty(D t) {
  const D tPop = 1.0, P = 0.8;
  for (int k = 0; k < NP; k++) { cue(tPop + k * P, SND_P_TOAST_POP); cue(tPop + k * P + 0.7, SND_P_TOAST_PLOP); }
  const D tEnd = tPop + NP * P + 0.2; cue(tEnd, SND_P_TOAST_DONE);
  D x = 14, y = FL - 8;
  if (t < tPop - 0.2) { x = jr(lerp(X0, 14, pr(t, 0, tPop - 0.3))); y -= stepBob(t) * (t < tPop - 0.3); }
  else if (t > tEnd) x = jr(lerp(14, X0, pr(t, tEnd, tEnd + 0.9)));
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += arc(k, t, tPop + k * P, x + 5, y - 2, 1, 0.7);
  box(BEFORE + landed);
  open();
  D lid = 0;
  for (int k = 0; k < NP; k++) { const D k0 = tPop + k * P; if (t >= k0 && t < k0 + 0.35) lid = jr(sin(pr(t, k0, k0 + 0.35) * PI) * 4); }
  put(SPR_TN_TOASTY, x, y, PO().R(4, 8));
  put(SPR_TN_TOASTY, x, y - lid, PO().R(0, 3));
  put(SPR_TN_TOASTY, x, y, PO().R(4, 4).S(lid > 0));
  close();
  for (int k = 0; k < NP; k++) arc(k, t, tPop + k * P, x + 5, y - 2, 1, 0.7);
  for (int k = 0; k < NP; k++) { const D k0 = tPop + k * P; if (t >= k0 && t < k0 + 0.3 && fl(t * 14) % 2) { rect(x + 13, y - 6, 1, 3, 3); set(x + 13, y - 2, 3); } }   // DING!
}

// ---------------------------------------------------------------------------------------------------------
// MARSHY: pinball. Goes where he sits, then flips each one off his head: up to the ceiling, off the wall, BONK off
// his head (he squashes), up again, off the wall again, and down into the box. Sparks and a sound on every hit.
// ---------------------------------------------------------------------------------------------------------
constexpr int MB_N = 6;     // the path's points: start, ceiling, wall, his head, ceiling, wall
constexpr D MB_SPEED = 62;  // dots a second
constexpr D MB_LAUNCH = 0.7;   // seconds between one poop's flip and the next
// where poop k is along its flight at s seconds in; returns false once it has left the last point. hit: the point
// it most recently bounced off (1..5), -1 before the first
bool mbAt(D x0, int k, D s, D& px, D& py, int& hit, D* hitT = nullptr) {
  const D P[MB_N][2] = {{x0 + 18 + k * 3, FL - 1}, {24, 0}, {38, 8}, {x0 + 7, FL - 11}, {20, 0}, {37, 12}};
  D T[MB_N]; T[0] = 0;   // when it reaches each point
  for (int i = 1; i < MB_N; i++) T[i] = T[i - 1] + hypot(P[i][0] - P[i - 1][0], P[i][1] - P[i - 1][1]) / MB_SPEED;
  if (hitT) for (int i = 0; i < MB_N; i++) hitT[i] = T[i];
  for (int i = 0; i < MB_N - 1; i++)
    if (s < T[i + 1]) { const D q = (s - T[i]) / (T[i + 1] - T[i]); px = lerp(P[i][0], P[i + 1][0], q); py = lerp(P[i][1], P[i + 1][1], q); hit = i; return true; }
  px = P[MB_N - 1][0]; py = P[MB_N - 1][1]; hit = MB_N - 1; return false;
}
D mbFlight(D x0) { D h[MB_N]; D px, py; int hit; mbAt(x0, 0, 0, px, py, hit, h); return h[MB_N - 1]; }
void marshy(D t) {
  const D x = X0, tGo = 1.0, tFlip = 1.6 + EX(), FLT = mbFlight(x);
  for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_MARSHY_DROP);
  for (int k = 0; k < NP; k++) {
    const D t0 = tFlip + k * MB_LAUNCH; D h[MB_N], px, py; int hit; mbAt(x, k, 0, px, py, hit, h);
    cue(t0, SND_P_MARSHY_FLIP);
    for (int i = 1; i < MB_N; i++) cue(t0 + h[i], i == 3 ? SND_P_MARSHY_BONK : SND_P_MARSHY_PING);
    cue(t0 + FLT + 0.4, SND_P_MARSHY_PLOP);
  }
  const D tEnd = tFlip + (NP - 1) * MB_LAUNCH + FLT + 0.6; cue(tEnd, SND_P_MARSHY_DONE);
  int landed = 0; bool bonk = false, flip = false;
  for (int k = 0; k < NP; k++) {
    const D t0 = tFlip + k * MB_LAUNCH;
    if (t >= t0 - 0.2 && t < t0) flip = true;
    D h[MB_N], px, py; int hit; mbAt(x, k, 0, px, py, hit, h);
    if (t >= t0 + h[3] - 0.03 && t < t0 + h[3] + 0.12) bonk = true;
  }
  // the poops: waiting beside him, in flight, then falling into the box
  for (int k = 0; k < NP; k++) {
    const D t0 = tFlip + k * MB_LAUNCH;
    if (t >= t0 + FLT) landed += fall(k, t, t0 + FLT, 37, 12, 0.4);
  }
  box(BEFORE + landed);
  open();
  D h = 10, w = 17;
  if (flip) { h = 8; w = 19; }
  if (bonk) { h = 8; w = 19; }
  warp(SPR_AD_MARSHY, x - jr((w - 17) / 2), FL - h + 1, w, h, PO().S(bonk || (t > tGo - 0.2 && t < tGo + EX() + 0.2)));
  close();
  for (int k = 0; k < NP; k++) {
    const D t0 = tFlip + k * MB_LAUNCH;
    if (t >= tGo + k * G && t < t0) put(SPR_POO, x + 18 + k * 3, FL - 1);
    D px, py; int hit; D hs[MB_N];
    if (t >= t0 && mbAt(x, k, t - t0, px, py, hit, hs)) put(SPR_POO, jr(px - 1), jr(py));
    mbAt(x, k, 0, px, py, hit, hs);
    for (int i = 1; i < MB_N; i++) if (t >= t0 + hs[i] && t < t0 + hs[i] + 0.15) {   // a spark where it hit
      const D sx = i == 1 ? 23 : i == 2 ? 36 : i == 3 ? x + 6 : i == 4 ? 19 : 36, sy = i == 1 || i == 4 ? 0 : i == 3 ? FL - 13 : i == 2 ? 7 : 11;
      spark(sx, sy);
    }
    fall(k, t, t0 + FLT, 37, 12, 0.4);
  }
}

// ---------------------------------------------------------------------------------------------------------
// BOOP: a potion flask. His cork pops, and each poop floats out of his neck in a magic bubble that drifts over
// the box and pops. A few little empty ones (how many differs every trip) slip out too and just float away.
// ---------------------------------------------------------------------------------------------------------
// a number from 0 to 1 that stays the same all trip (every frame is drawn from scratch)
D boopRnd(int i) { const D s = sin((FROM.seed % 10007 + i * 31) * 12.9898 + 4.1) * 43758.5453; return s - floor(s); }
void boop(D t) {
  const D tCork = 0.8, tB = 1.3, BD = 1.4, tShut = tB + BD + EX() + 0.1;
  cue(tCork, SND_P_BOOP_CORK); for (int k = 0; k < NP; k++) { cue(tB + k * G, SND_P_BOOP_BUBBLE); cue(tB + k * G + BD, SND_P_BOOP_POP); cue(tB + k * G + BD + 0.25, SND_P_BOOP_PLOP); } cue(tShut, SND_P_BOOP_SHUT); cue(tShut + 0.6, SND_P_BOOP_DONE);
  const D x = jr(lerp(X0, 10, pr(t, 0, 0.6))), y0 = FL - 13;
  D cork = 0;
  if (t >= tCork && t < tShut) cork = jr(ez(pr(t, tCork, tCork + 0.2)) * 7);
  else if (t >= tShut && t < tShut + 0.2) cork = jr((1 - pr(t, tShut, tShut + 0.2)) * 7);
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tB + k * G + BD, 34, 9, 0.35);
  box(BEFORE + landed);
  open();
  put(SPR_AD_BOOP, x, y0, PO().R(4, 13).S(t > tB && t < tShut));
  put(SPR_AD_BOOP, x, y0 - cork, PO().R(0, 3));
  close();
  // the little ones: 3 to 7, each with its own start, way and size, gone off the top before the end
  const int little = 3 + (int)(boopRnd(0) * 5);
  for (int i = 1; i <= little; i++) {
    const D t0 = tB + boopRnd(i * 5) * (tShut - 0.4 - tB), life = 0.8 + boopRnd(i * 5 + 1) * 0.2;
    if (t < t0 || t >= t0 + life) continue;
    const D kk = pr(t, t0, t0 + life), bx = x + 6 + (boopRnd(i * 5 + 2) * 22 - 11) * kk + sin(kk * 9 + i) * 1.2;
    ring(jr(bx), jr(lerp(y0 + 1, -3, kk)), boopRnd(i * 5 + 3) < 0.5 ? 1 : 2, 2);
  }
  for (int k = 0; k < NP; k++) {
    const D t0 = tB + k * G;
    if (t >= t0 && t < t0 + BD) {
      const D kk = pr(t, t0, t0 + BD), bx = lerp(x + 6, 34, ez(kk)) + sin(kk * 9) * 1.5, by = lerp(y0 + 2, 9, kk) - sin(kk * PI) * 6;
      ring(jr(bx), jr(by), 3, 2); put(SPR_POO, jr(bx - 1), jr(by - 1));
    }
    if (t >= t0 + BD && t < t0 + BD + 0.2) spark(33, 7);
    fall(k, t, t0 + BD, 34, 9, 0.35);
  }
}

// ---------------------------------------------------------------------------------------------------------
// FUBZ: a cat. Hops up onto the box (never through its side) and digs: the litter flies out from INSIDE it, over the
// wall, and patters down on the floor. Turns round, wiggles, goes (a puff of litter at each landing), then paws it all
// back over and buries the lot before hopping down proud.
// ---------------------------------------------------------------------------------------------------------
// one grain thrown from (x0, y0) to (x1, y1), rising `up` dots over the straight line on the way
void grain(D k, D x0, D y0, D x1, D y1, D up, int v) {
  if (k < 0 || k > 1) return;
  set(jr(lerp(x0, x1, k)), jr(lerp(y0, y1, k) - sin(k * PI) * up), v);
}
void fubz(D t) {
  const D tIn = 1.1, tDig = 1.2, tTurn = 2.5, tGo = 2.95, tCover = 3.35 + EX(), tOut = tCover + 1.35, tHome = tOut + 1.2;
  cue(tIn - 0.3, SND_P_FUBZ_UP); for (int i = 0; i < 3; i++) cue(tDig + i * 0.4, SND_P_FUBZ_DIG); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_FUBZ_PLOP);
  for (int i = 0; i < 3; i++) cue(tCover + i * 0.4, SND_P_FUBZ_BURY); cue(tOut, SND_P_FUBZ_DOWN); cue(tHome, SND_P_FUBZ_DONE);
  // on top: his feet up on the rim of the box (its walls are 3 high)
  const D xTop = BX + (BWD - 17) / 2, yTop = FL - 12 - 4;   // (over the middle of the box: for him it's a big one, see render)
  D x = X0, y = FL - 12; bool flip = false;
  if (t < tIn - 0.5) { x = jr(lerp(X0, 12, pr(t, 0, tIn - 0.5))); y -= stepBob(t); }
  else if (t < tIn) { const D k = ez(pr(t, tIn - 0.5, tIn)); x = jr(lerp(12, xTop, k)); y = jr(lerp(FL - 12, yTop, k) - sin(k * PI) * 6); }   // the hop up
  else if (t < tOut) { x = xTop; y = yTop; flip = t >= tTurn; }
  else if (t < tOut + 0.5) { const D k = ez(pr(t, tOut, tOut + 0.5)); x = jr(lerp(xTop, 13, k)); y = jr(lerp(yTop, FL - 12, k) - sin(k * PI) * 5); flip = true; }   // and down
  else { x = jr(lerp(13, X0, pr(t, tOut + 0.4, tHome))); y = FL - 12 - (t < tHome ? stepBob(t) : 0); flip = true; }
  const bool in = t >= tIn && t < tOut;
  const bool dig = t >= tDig && t < tTurn - 0.1, cover = t >= tCover && t < tOut - 0.15;
  const bool going = t > tGo - 0.2 && t < tCover;
  D dy = 0, dx = 0;
  if (dig || cover) { dy = fl(t * 10) % 2; dx = fl(t * 5) % 2 ? 1 : 0; }              // working away with his paws
  else if (in && t >= tTurn + 0.1 && t < tGo - 0.2) dx = fl(t * 12) % 2 ? 1 : -1;     // the wiggle, settling in
  else if (in && going) dy = 1;
  int landed = 0; for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, BX + BWD / 2, yTop + 12, 0.2);   // (dropped from under him into the box)
  box(BEFORE + landed);
  open();
  put(SPR_AD_FUBZ, x + dx, y + dy, PO().FX(flip).S(going || cover));
  close();
  if (in) tray();
  // the litter inside: a speckled bed along the bottom, only while he's up there
  if (in) for (int i = 1; i < BWD - 1; i++) { if (!B[(FL - 1) * EW + BX + i]) set(BX + i, FL - 1, (i % 3) ? 2 : 0); }
  // DIG: two streams of grains scooped up off the bed, high over the left wall, and down onto the floor
  if (dig) for (int i = 0; i < 12; i++) {
    const D k = fmod(t * 1.9 + i / 12.0, 1), far = 3 + (i * 5) % 9;
    if (t - k / 1.9 < tDig) continue;
    grain(k, BX + 3 + (i % 3), FL - 2, BX - far, FL, 7 + (i % 4), i % 4 == 0 ? 3 : 2);
  }
  // what's landed outside stays lying there, building up as he digs, until it's scattered away
  const int strewn = t < tDig + 0.5 ? 0 : (int)(mn(8, (t - tDig - 0.5) * 9) * (1 - pr(t, tGo, tCover)));   // (gone before he covers)
  static const int SX[8] = {4, 7, 2, 9, 5, 11, 3, 8};
  for (int i = 0; i < strewn; i++) set(BX - SX[i], FL, 2);
  // each one that lands kicks up a little puff
  for (int i = 0; i < NP; i++) { const D k = pr(t, tGo + i * G + 0.2, tGo + i * G + 0.5); if (k > 0 && k < 1) for (int d = -1; d <= 1; d += 2) grain(k, BX + BWD / 2, FL - 3, BX + BWD / 2 + d * 6, FL - 2, 3, 2); }
  // COVER: he paws it over the pile from one side of the box to the other, never leaving the box
  if (cover) for (int i = 0; i < 12; i++) {
    const D k = fmod(t * 1.9 + i / 12.0, 1);
    if (t - k / 1.9 < tCover) continue;
    const D from = BX + 2 + (i * 5) % (BWD - 4), to = BX + BWD / 2 + (i * 3) % 5 - 2;
    grain(k, from, FL - 1, to, FL - 2, 3 + (i % 3), i % 4 == 0 ? 3 : 2);
  }
  if (t >= tOut - 0.15 && t < tOut + 0.35) { spark(BX + 2, FL - 5); spark(BX + BWD - 5, FL - 6); }   // all buried: ta-da
  if (t >= tOut && t < tHome && fl(t * 5) % 2) spark(x + 18, y - 2);
}

// ---------------------------------------------------------------------------------------------------------
// NIMBUS: rises right up high over the box, rains, and they come down like hail; then drifts home.
// ---------------------------------------------------------------------------------------------------------
void nimbus(D t) {
  const D tUp = 1.4, tGo = 1.8, tBack = 2.4 + EX(), tHome = tBack + 1.4;
  cue(0.3, SND_P_NIMBUS_RISE); cue(tUp, SND_P_NIMBUS_RAIN); for (int k = 0; k < NP; k++) cue(tGo + k * G + 0.45, SND_P_NIMBUS_HAIL); cue(tBack, SND_P_NIMBUS_HOME); cue(tHome, SND_P_NIMBUS_DONE);
  D x = X0, by = FL - 11;
  const D hover = jr(sin(t * 3) * (1 - pr(t, tHome - 0.4, tHome)));   // (the bobbing dies away as he gets home: he ends where home floats him)
  const D xOver = BX + (BWD - 17) / 2;   // (over the middle of the box)
  if (t < tUp) { const D k = ez(pr(t, 0, tUp)); x = jr(lerp(X0, xOver, k)); by = jr(lerp(FL - 11, 1, k)); }
  else if (t < tBack) { x = xOver; by = 1; }
  else if (t < tHome) { const D k = ez(pr(t, tBack, tHome)); x = jr(lerp(xOver, X0, k)); by = jr(lerp(1, FL - 11, k)); }
  by += hover;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, x + 7, by + 9, 0.45);
  box(BEFORE + landed);
  const bool rain = t >= tUp - 0.2 && t < tBack + 0.3;
  if (rain) for (int c = 0; c < 3; c++) for (int i = 0; i < 3; i++) { const D yy = by + 9 + fmod(t * 14 + c * 2 + i * 6.1, 18); if (yy < FL - 3 || (yy < FL && (x + 2 + c * 5 < BX || x + 2 + c * 5 > BX + BWD - 1))) set(x + 2 + c * 5 + (i % 2), yy, 2); }
  open();
  put(SPR_AD_NIMBUS, x, by, PO().R(0, 8).S(t > tGo - 0.2 && t < tGo + EX() + 0.2));
  close();
  if (!rain) put(SPR_AD_NIMBUS, x, by, PO().R(9, 11));
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, x + 7, by + 9, 0.45);
}

// ---------------------------------------------------------------------------------------------------------
// BALLBOI: rolls over and hops up onto the box in his ball; a hatch in the bottom of the ball opens.
// ---------------------------------------------------------------------------------------------------------
void ballboi(D t) {
  const D tUp = 1.2, tHatch = 1.6, tGo = 1.8, tOff = 2.3 + EX(), tHome = tOff + 1.3;
  cue(0.2, SND_P_BALL_ROLL); cue(tUp, SND_P_BALL_HOPON); cue(tHatch, SND_P_BALL_HATCH); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_BALL_PLOP); cue(tOff - 0.2, SND_P_BALL_SHUT); cue(tOff, SND_P_BALL_HOPOFF); cue(tHome, SND_P_BALL_DONE);
  D x = X0, y = FL - 14;
  const D xOn = BX + (BWD - 17) / 2;   // (on the middle of the box)
  if (t < 0.9) x = jr(lerp(X0, 14, ez(pr(t, 0, 0.9))));
  else if (t < tUp) { const D k = ez(pr(t, 0.9, tUp)); x = jr(lerp(14, xOn, k)); y = jr(lerp(FL - 14, FL - 18, k) - sin(k * PI) * 4); }
  else if (t < tOff) { x = xOn; y = FL - 18; }
  else if (t < tOff + 0.5) { const D k = ez(pr(t, tOff, tOff + 0.5)); x = jr(lerp(xOn, 13, k)); y = jr(lerp(FL - 18, FL - 14, k) - sin(k * PI) * 4); }
  else x = jr(lerp(13, X0, pr(t, tOff + 0.5, tHome)));
  const bool hatch = t >= tHatch && t < tOff - 0.2;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, x + 7, y + 15, 0.2);
  box(BEFORE + landed);
  open();
  put(SPR_AD_BALLBOI, x, y, PO().S(t > tGo - 0.2 && t < tGo + EX()));
  close();
  if (hatch) { for (int c = 6; c <= 10; c++) set(x + c, y + 14, 0); set(x + 5, y + 15, 3); set(x + 11, y + 15, 3); }   // the hatch swings open
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, x + 7, y + 15, 0.2);
  if (t < 0.9 || (t > tOff + 0.5 && t < tHome)) if (fl(t * 8) % 2) { set(x - 1, FL, 2); set(x - 3, FL - 1, 2); }   // dust
}

// ---------------------------------------------------------------------------------------------------------
// BIG BLOBBERT: too big to get near it. He squishes up against the far wall, and a long arm of goo reaches over
// the box and lets go.
// ---------------------------------------------------------------------------------------------------------
void bigBlobbert(D t) {
  const D tSq = 0.8, tArm = 1.2, tGo = 2.3, tBack = 2.7 + EX(), tUn = tBack + 0.9;
  cue(0.2, SND_P_BIGBBT_SQUISH); cue(tArm, SND_P_BIGBBT_ARM); for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_BIGBBT_PLOP); cue(tBack, SND_P_BIGBBT_RETRACT); cue(tUn + 0.4, SND_P_BIGBBT_BOING); cue(tUn + 1.0, SND_P_BIGBBT_DONE);
  D w = 36, h = 25;
  D sq = 0;
  if (t < tSq) sq = ez(pr(t, 0, tSq)); else if (t < tUn) sq = 1; else sq = 1 - ez(pr(t, tUn, tUn + 0.5));
  w = jr(lerp(36, 24, sq)); h = jr(lerp(25, 27, sq));
  D x = t < tUn ? jr(lerp(2, 0, sq)) : 0;   // (he stays against the wall after: home keeps him there while the box is out)
  if (t > tUn + 0.5) { const D k = t - tUn - 0.5; w = jr(36 + sin(k * 14) * 2 * exp(-k * 4)); }
  // the arm: from his right side, over to above the box
  D reach = 0;
  if (t >= tArm && t < tBack) reach = ez(pr(t, tArm, tArm + 0.9)); else if (t >= tBack && t < tBack + 0.7) reach = 1 - ez(pr(t, tBack, tBack + 0.7));
  const D ax = x + w - 3, ay = FL - 12, bx = 34, by = FL - 9;
  const D ex = lerp(ax, bx, reach), ey = lerp(ay, by, reach) - sin(reach * PI) * 6;
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tGo + k * G, ex - 1, ey + 2, 0.2);
  box(BEFORE + landed);
  open();
  const PO face = PO().S(t > tGo - 0.3 && t < tGo + EX() + 0.1);
  {   // his body (and the arm, while it's out): one outlined shape. (His picture, squeezed narrow against the wall,
      // lost dots from its outline: he's drawn as a smooth oval instead, the whole time.)
    maskClear();
    // his body as a solid oval (his picture squeezed this narrow has gaps in its outline, and the gap let a line
    // show where the arm comes out of him); the arm is added to the same shape, so one outline goes round both
    { const D rx = w / 2.0, ry = h / 2.0, cx = x + rx, cy = FL - h + 1 + ry;
      for (int yy = 0; yy < EH; yy++) for (int xx = 0; xx < EW; xx++) { const D u = (xx + 0.5 - cx) / rx, v = (yy + 0.5 - cy) / ry; if (u * u + v * v <= 1.0) MASK[yy * EW + xx] = 1; } }
    if (reach > 0.02) for (D s = 0; s <= 1.0001; s += 0.04) { const D px = lerp(ax, ex, s), py = lerp(ay, ey, s) - sin(s * PI) * 4 * reach; maskDisc(px, py, s < 0.15 ? 2.5 - s * 6 : s > 0.9 ? 2 : 1.5); }   // (thicker where it leaves him: it flows out, no neck)
    maskOutline();
    PO f; f.face = true; f.shut = true; warp(SPR_BB_BLOBBERT, x, FL - h + 1, w, h, f);   // (his shine; the eyes are drawn below)
  }
  // his eyes, placed by hand (stretching can skip their one-dot columns): three dots tall, or ^ ^ while he goes
  const D top = FL - h + 1, eyy = top + jr(10 * (h - 1) / 24);
  for (D ex2 : {x + jr(11 * (w - 1) / 35), x + jr(24 * (w - 1) / 35)}) {
    if (face.shut) { set(ex2 - 1, eyy + 2, 3); set(ex2, eyy + 1, 3); set(ex2 + 1, eyy + 2, 3); }
    else for (int i = 0; i < 3; i++) set(ex2, eyy + i, 3);
  }
  close();
  for (int k = 0; k < NP; k++) fall(k, t, tGo + k * G, ex - 1, ey + 2, 0.2);
}

// ---------------------------------------------------------------------------------------------------------
// BIG BALLBOI: a pellet cannon. Rolls back to the far wall, a hatch opens in the side of the ball and each one
// is fired across into the box (PTOO), with a little recoil.
// ---------------------------------------------------------------------------------------------------------
void bigBallboi(D t) {
  const D tRoll = 0.9, tFire = 1.5, F = 0.8;
  cue(0.2, SND_P_BIGBALL_ROLL); cue(tFire - 0.3, SND_P_BIGBALL_HATCH); for (int k = 0; k < NP; k++) { cue(tFire + k * F, SND_P_BIGBALL_FIRE); cue(tFire + k * F + 0.65, SND_P_BIGBALL_PLOP); }
  const D tEnd = tFire + NP * F; cue(tEnd, SND_P_BIGBALL_SHUT); cue(tEnd + 0.8, SND_P_BIGBALL_DONE);
  D x = 6;
  if (t < tRoll) x = jr(lerp(6, 0, ez(pr(t, 0, tRoll))));
  else if (t < tEnd + 0.2) x = 0;
  else x = jr(lerp(0, 1, ez(pr(t, tEnd + 0.2, tEnd + 1.0))));   // (only a dot back off the wall: further would be over the box, where home won't have him)
  for (int k = 0; k < NP; k++) { const D t0 = tFire + k * F; if (t >= t0 && t < t0 + 0.12) x -= 1; }
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += arc(k, t, tFire + k * F, x + 27, FL - 13, 3, 0.65);
  box(BEFORE + landed);
  open();
  put(SPR_BB_BALLBOI, x, 0, PO().S(t > tFire - 0.2 && t < tEnd));
  close();
  if (t >= tFire - 0.3 && t < tEnd) for (int y = 12; y <= 15; y++) set(x + 26, y, 0);   // the hatch
  for (int k = 0; k < NP; k++) arc(k, t, tFire + k * F, x + 27, FL - 13, 3, 0.65);
  for (int k = 0; k < NP; k++) { const D t0 = tFire + k * F; if (t >= t0 && t < t0 + 0.2) { set(x + 28, 11, 2); set(x + 28, 16, 2); set(x + 29, 13, 2); } }   // puff
}

// ---------------------------------------------------------------------------------------------------------
// ALIEN CAT: goes right where he stands, then pulls out a gravity gun: a bubble closes round it and the beam
// carries it over to the box. The beam cuts out once it's over the box, the bubble pops and in it drops.
// ---------------------------------------------------------------------------------------------------------
constexpr D BEAM = 1.4;   // as long as SND_BEAM
void alien(D t) {
  const D tGo = 0.6, tGun = 1.4 + EX(), tBeam = tGun + 0.4, tPop = tBeam + BEAM, tAway = tPop + 0.8;
  for (int k = 0; k < NP; k++) cue(tGo + k * G, SND_P_ALIEN_PLOP); cue(tGun, SND_P_ALIEN_GUN); cue(tBeam, SND_BEAM); cue(tPop, SND_P_ALIEN_POP);
  for (int k = 0; k < NP; k++) cue(tPop + 0.3 + k * 0.1, SND_P_ALIEN_DROP); cue(tAway, SND_P_ALIEN_DONE);
  const D x = 3, y = 3;
  // the pile where he went: just right of him; then carried in a bubble over the box
  const D px0 = 22, py0 = FL - 1;
  D bx = px0 + 2, byy = py0 - 1;
  if (t >= tBeam && t < tPop) { const D k = pr(t, tBeam, tPop); bx = lerp(px0 + 2, 34, ez(k)); byy = lerp(py0 - 1, 9, k) - sin(k * PI) * 8; }
  else if (t >= tPop) { bx = 34; byy = 9; }
  int landed = 0;
  for (int k = 0; k < NP; k++) landed += fall(k, t, tPop + 0.05 + k * 0.1, 33 + (k - 1) * 2, 9, 0.35);
  box(BEFORE + landed);
  open();
  put(SPR_BB_ALIEN, x, y + (t > tGo - 0.2 && t < tGo + EX() + 0.1 ? 1 : 0), PO().S(t > tGo - 0.2 && t < tGo + EX() + 0.1));
  close();
  // the pile
  auto pile = [&](D cx, D cy) { for (int k = 0; k < NP; k++) put(SPR_POO, jr(cx - 1 + (k == 1 ? -2 : k == 2 ? 2 : 0)), jr(cy - (k == 0 ? 1 : 0) + (k ? 0 : 0))); };
  if (t >= tGo && t < tBeam) { for (int k = 0; k < NP; k++) if (t >= tGo + k * G) put(SPR_POO, px0 + (k == 1 ? -3 : k == 2 ? 3 : 0), py0 - (k == 0 ? 0 : 0)); }
  if (t >= tBeam - 0.1 && t < tPop) { pile(bx, byy); ring(jr(bx), jr(byy - 1), 4, 2); }
  // the gun: held out in his paw, at the end of his arm, pointing at the pile
  const D gx = x + 18, gy = y + 15;
  if (t >= tGun && t < tAway) {
    line(x + 15, y + 17, gx - 1, gy + 1, 3); line(x + 15, y + 18, gx - 1, gy + 2, 3);   // his arm, out from his side (two dots thick)
    set(gx - 1, gy, 3);                                                                     // his paw round the grip
    line(gx, gy, gx + 3, gy, 3); set(gx, gy + 1, 3); set(gx + 1, gy + 1, 3); set(gx + 3, gy - 1, 3); set(gx + 4, gy, 3);
    if (t >= tBeam && t < tPop) {   // the beam: constant while it carries, dashes running along it
      const D n = mx(1, jr(hypot(bx - (gx + 5), byy - 1 - gy)));
      for (D i = 0; i < n - 4; i++) { const D s = i / n; if (fmod(i + fl(t * 20), 3) < 2) set(jr(lerp(gx + 5, bx, s)), jr(lerp(gy, byy - 1, s)), (int)(fmod(i + fl(t * 20), 3)) == 0 ? 3 : 2); }
    }
  }
  if (t >= tPop && t < tPop + 0.2) { spark(jr(bx) - 4, jr(byy) - 5); spark(jr(bx) + 2, jr(byy) - 3); }
  for (int k = 0; k < NP; k++) fall(k, t, tPop + 0.05 + k * 0.1, 33 + (k - 1) * 2, 9, 0.35);
  if (t >= tAway - 0.2 && t < tAway + 0.3) spark(gx + 1, gy - 3);
}

struct Entry { void (*fn)(D); D base; D perExtra; const char* title; Sound plop; };
// base: the length of a one-poop trip; perExtra: added for each poop after the first
const Entry TABLE[] = {
  {nullptr, 0, 0, "", SND_PLOP},
  {blob, 3.6, G, "Squeeze in", SND_P_BLOB_PLOP},
  {blobbert, 6.2, G, "Hop in", SND_P_BBT_PLOP},
  {mochi, 5.0, G, "Boxed up", SND_P_MOCHI_PLOP},
  {cheeks, 4.9, G, "Balloon cheeks", SND_P_CHEEK_PLOP},
  {bean, 3.5, 0.8, "Leap and drop", SND_P_BEAN_PLOP},
  {bun, 3.9, G, "Tumble bun", SND_P_BUN_PLOP},
  {neti, 3.8, G, "I'm a little teapot", SND_P_NETI_PLOP},
  {dapper, 9.0, 1.0, "The gentleman's toilet", SND_P_DAP_PLOP},   // (a page turned for every poop, then he flushes)
  {loaf, 4.6, G, "Long loaf", SND_P_LOAF_PLOP},
  {puddle, 5.2, G, "Over the wall", SND_P_PUDDLE_PLOP},   // (in over the wall, go, and back out the same way)
  {jelly, 4.9, G, "Jellyfish swim", SND_P_JELLY_PLOP},
  {sprout, 4.7, G, "Helicopter leaf", SND_P_SPROUT_PLOP},
  {spiky, 5.1, G, "Ceiling cactus, pot hat", SND_P_SPIKY_PLOP},
  {puff, 3.9, G, "Let-go balloon", SND_P_PUFF_PLOP},
  {slosh, 4.0, G, "Lava lamp", SND_P_SLOSH_PLOP},   // (his length is sloshTimes': it goes by how far he rolls)
  {wobbles, 5.0, G, "Squeezebox", SND_P_WOB_PLOP},
  {mallow, 4.2, G, "Toasting stick", SND_P_MALLOW_PLOP},
  {toasty, 2.9, 0.8, "Pop-up toaster", SND_P_TOAST_PLOP},
  {marshy, 4.6, G + 0.7, "Pinball", SND_P_MARSHY_PLOP},   // (1.6 + flight ~2.4 + 0.6)
  {boop, 3.5, G, "Magic bubbles", SND_P_BOOP_PLOP},
  {fubz, 6.2, G, "Proper cat", SND_P_FUBZ_PLOP},
  {nimbus, 4.1, G, "Hailstorm", SND_P_NIMBUS_HAIL},
  {ballboi, 4.0, G, "Ball hatch", SND_P_BALL_PLOP},
  {bigBlobbert, 4.8, G, "Goo arm", SND_P_BIGBBT_PLOP},
  {bigBallboi, 3.6, 0.8, "Pellet cannon", SND_P_BIGBALL_PLOP},
  {alien, 4.6, G, "Gravity gun", SND_P_ALIEN_DROP},
};
static_assert(sizeof(TABLE) / sizeof(TABLE[0]) == P_COUNT, "one routine per look");

}  // namespace

// A fella standing further right than the routines start from first walks over (render draws the routine's
// opening frame sliding left), and every time after that moves along by the walk.
constexpr int START_MAX = 6;   // the furthest right a routine starts from
bool fixedSpot(int r) { return r == P_BIG_BLOBBERT || r == P_BIG_BALLBOI || r == P_ALIEN; }   // (the giants stay where they are)
bool startsInPlace(int r) { return r == P_SLOSH; }   // (he rolls over from wherever he is himself)
D preWalk(int r, int x0) { return !fixedSpot(r) && !startsInPlace(r) && x0 > START_MAX ? (x0 - START_MAX) / 16.0 : 0; }

float duration(int r, int n, int x0) {
  if (r <= P_NONE || r >= P_COUNT) return 0;
  n = n < 1 ? 1 : n > 3 ? 3 : n;
  if (r == P_SLOSH) return (float)sloshTimes(x0, n).end;   // (how far he has to roll, there and back)
  return (float)(preWalk(r, x0) + TABLE[r].base + TABLE[r].perExtra * (n - 1));
}

// Fubz, Nimbus, Ballboi, Puff, Wobbles and Blobbert are wider than the box: up on it or over it, part of them went off the screen. For
// them the scene zooms in on the box: it grows over the first moments of the trip (its left wall moving left) so
// they're centred on it, and shrinks back to its home-screen size at the end.
bool bigBox(int r) { return r == P_FUBZ || r == P_NIMBUS || r == P_BALLBOI || r == P_PUFF || r == P_WOBBLES || r == P_BLOBBERT; }
constexpr int BX_BIG = BX_WIDE, BWD_BIG = 17;   // (cols 23..39: 17 wide, as wide as they are)
void boxFor(int r, D t, D len) {
  BX = BX_HOME; BWD = BWD_HOME;
  if (!bigBox(r) || t < 0) return;
  const D k = ez(pr(t, 0, 0.4)) * (1 - ez(pr(t, len - 0.4, len)));
  BX = (int)jr(lerp(BX_HOME, BX_BIG, k)); BWD = EW - BX;
}

void render(int r, double t, int n, int before, int x0, uint8_t* buf, const From& from) {
  memset(buf, 0, EW * EH);
  if (r <= P_NONE || r >= P_COUNT) return;
  const D pre = preWalk(r, x0);
  B = buf; NP = n < 1 ? 1 : n > 3 ? 3 : n; BEFORE = before; CQ = nullptr; FROM = from;
  boxFor(r, t, duration(r, NP, x0));
  TNOW = t;
  PREWALK = t < pre;
  if (t < pre) { X0 = jr(lerp(x0, START_MAX, t / pre)); TABLE[r].fn(0); }
  else { X0 = pre > 0 ? START_MAX : x0; TABLE[r].fn(t - pre); }
  BX = BX_HOME; BWD = BWD_HOME;
  B = nullptr;
}

int cues(int r, int n, int x0, Cue* out, int max) {
  if (r <= P_NONE || r >= P_COUNT) return 0;
  static uint8_t scratch[EW * EH];
  const D pre = preWalk(r, x0);
  B = scratch; NP = n < 1 ? 1 : n > 3 ? 3 : n; BEFORE = 0; X0 = pre > 0 ? START_MAX : x0;
  CQ = out; CN = 0; CMAX = max;
  TABLE[r].fn(-1);   // (drawing a moment before the start: only the cues matter)
  CQ = nullptr; B = nullptr;
  for (int i = 0; i < CN; i++) out[i].t += (float)pre;
  for (int i = 1; i < CN; i++) for (int j = i; j > 0 && out[j].t < out[j - 1].t; j--) { const Cue c = out[j]; out[j] = out[j - 1]; out[j - 1] = c; }
  return CN;
}

int endX(int r, int x0) {
  const int start = preWalk(r, x0) > 0 ? START_MAX : x0;
  switch (r) {
    case P_DAPPER: return 10;          // by the sink
    case P_BOOP: return 10;
    case P_BIG_BLOBBERT: return 0;
    case P_BIG_BALLBOI: return 1;
    case P_ALIEN: return 3;
    case P_SLOSH: return (int)sloshEnd(x0);
    default: return start;
  }
}

Sound plop(int r) { return r > P_NONE && r < P_COUNT ? TABLE[r].plop : SND_PLOP; }

const char* title(int r) { return r > P_NONE && r < P_COUNT ? TABLE[r].title : ""; }

}  // namespace pottyfx
}  // namespace lf
