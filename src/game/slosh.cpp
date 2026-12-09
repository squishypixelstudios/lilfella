// Slosh's picture (see slosh.h).
#include "slosh.h"
#include "sprites.h"
#include <math.h>
#include <string.h>

namespace lf {
namespace slosh {
namespace {

constexpr int MAXW = 16, MAXH = 12;
static_assert(MAXW * MAXH == PX, "the picture's buffer");

// What every drawing of him starts from: his sprite, the inside of each of its rows, and where the liquid is.
struct Tank {
  const Sprite& s;
  int w, h;
  float tilt, midc, midr;
  int shift;                 // columns the liquid's bubbles, drops and lump are carried along by
  int8_t lo[MAXH], hi[MAXH];   // each row's inside: the columns between the outline at its left and at its right
  bool ok;
  explicit Tank(float q) : s(SPRITES[SPR_TN_SLOSH]), w(s.w), h(s.h) {
    ok = w <= MAXW && h <= MAXH && h > SURF + 3 && w >= 2 * (LUMP_MAX / 2) + 5;
    tilt = -q * TILT;   // + : the liquid's top is lower at his right
    shift = (int)lroundf(q * 1.3f);
    midc = (w - 1) * 0.5f; midr = (h - 1) * 0.5f;
    for (int r = 0; r < MAXH; r++) { lo[r] = 1; hi[r] = 0; }
    if (!ok) return;
    for (int r = 1; r < h - 1; r++) {
      int l = 0, rr = w - 1;
      while (l < w && at(l, r) != 1) l++;
      while (rr >= 0 && at(rr, r) != 1) rr--;
      if (l > rr) continue;
      while (l + 1 < w && at(l + 1, r) == 1) l++;
      while (rr - 1 >= 0 && at(rr - 1, r) == 1) rr--;
      lo[r] = (int8_t)(l + 1); hi[r] = (int8_t)(rr - 1);
    }
  }
  uint8_t at(int c, int r) const { return s.px[r * w + c]; }
  bool inside(int c, int r) const { return r > 0 && r < h - 1 && c >= lo[r] && c <= hi[r]; }
  int surf(int c) const { return SURF + (int)lroundf(tilt * (c - midc) / midc); }   // the last row of air over the liquid, in column c
  // the lump of size g: the column of its middle (carried along with the liquid, but kept a dot clear of his sides)
  // and the row of its lower half (the first row of liquid there)
  void lump(int g, int& c0, int& rb) const {
    const int a = g / 2, b = (g - 1) / 2, r = SURF + 1;
    c0 = (w - 1) / 2 + shift;
    if (c0 - a - 1 < lo[r]) c0 = lo[r] + a + 1;
    if (c0 + b + 1 > hi[r]) c0 = hi[r] - b - 1;
    rb = surf(c0) + 1;
  }
};

int lumpSize(const Look& L) { return L.lump < 0 ? 0 : L.lump > LUMP_MAX ? LUMP_MAX : L.lump; }

}  // namespace

double rollTurn(double d, double k) { return rollAmp(d) * 0.5 * sin(3.141592653589793 * k); }
// (the liquid is slow to get going: it doesn't leap to one side the moment he moves)
double rollSlop(double d, double k) { return -rollAmp(d) * 1.2 * sin(2 * 3.141592653589793 * k) * rollEase(k * 3); }
double rollAfter(double d, double s) { return s < 0 ? 0 : -rollAmp(d) * 0.8 * sin(s * 7) * exp(-s * 2.2); }
double carryOn(double q0, double v0, double t) {
  const double g = SPRING_DRAG / 2, wd = sqrt(SPRING_K - g * g);   // (a damped spring: q'' = -K q - DRAG q')
  return t < 0 ? q0 : exp(-g * t) * (q0 * cos(wd * t) + (v0 + g * q0) / wd * sin(wd * t));
}

bool lumpSpot(const Look& L, int& col, int& row) {
  const Tank T(L.q);
  if (!T.ok) return false;
  const int g = lumpSize(L);
  T.lump(g ? g : 1, col, row);
  return true;
}

bool picture(uint8_t* px, const Look& L) {
  const Tank T(L.q);
  if (!T.ok) return false;
  const Sprite& s = T.s;
  const int w = T.w, h = T.h;
  memset(px, 0, (size_t)w * h);
  // his outline, as it is; and the liquid under its top
  for (int r = 0; r < h; r++) {
    if (r == 0 || r == h - 1) { for (int c = 0; c < w; c++) px[r * w + c] = T.at(c, r) == 1; continue; }
    for (int c = 0; c < w; c++) {
      if (c < T.lo[r] || c > T.hi[r]) { if (T.at(c, r) == 1) px[r * w + c] = 1; continue; }
      if (r > T.surf(c)) px[r * w + c] = 4;
    }
  }
  // what else his picture has in the liquid goes where the liquid has: the bubbles in it (blank dots under its top)
  // and the drops over it (grey ones above; where it has surged up his side, they're thrown a row higher)
  for (int r = 1; r < h - 1; r++)
    for (int c = T.lo[r]; c <= T.hi[r]; c++) {
      const uint8_t v = T.at(c, r);
      const bool bubble = r > SURF && v == 0, drop = r < SURF && v == 4;
      if (!bubble && !drop) continue;
      const int nc = c + T.shift;
      if (nc < 0 || nc >= w) continue;
      const int rise = T.surf(nc) - SURF, nr = r + rise - (drop && rise < 0 ? 1 : 0);
      if (!T.inside(nc, nr)) continue;
      if (bubble && px[nr * w + nc] == 4) px[nr * w + nc] = 0;
      if (drop && px[nr * w + nc] == 0 && nr < T.surf(nc)) px[nr * w + nc] = 4;
    }
  // the lump: a dome, its lower half in the liquid and its upper half out of it, with a dot of blank between it and
  // the liquid at its sides and underneath (so it reads as a thing in the liquid, not as more liquid)
  bool lump[PX];
  memset(lump, 0, sizeof lump);
  if (const int g = lumpSize(L)) {
    int c0, rb;
    T.lump(g, c0, rb);
    const int a = g / 2, b = (g - 1) / 2;
    for (int c = c0 - a; c <= c0 + b; c++) if (T.inside(c, rb)) lump[rb * w + c] = true;
    for (int c = c0 - a + 1; c <= c0 + b - 1; c++) if (T.inside(c, rb - 1)) lump[(rb - 1) * w + c] = true;
    static const int8_t NB[4][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    for (int r = 1; r < h - 1; r++) for (int c = 1; c < w - 1; c++) {
      if (!lump[r * w + c]) continue;
      for (const auto& n : NB) {
        const int nc = c + n[0], nr = r + n[1];
        if (T.inside(nc, nr) && !lump[nr * w + nc] && px[nr * w + nc] == 4) px[nr * w + nc] = 0;
      }
    }
    for (int i = 0; i < w * h; i++) if (lump[i]) px[i] = 4;
  }
  // his face, turned about his middle (over whatever of the liquid has got that far up)
  const Sprite& f = L.open ? SPRITES[SPR_TN_SLOSH_EAT] : s;
  const bool same = f.w == w && f.h == h;
  const float cs = cosf(L.turn), sn = sinf(L.turn);
  for (int r = 1; r < h - 1; r++)
    for (int c = T.lo[r]; c <= T.hi[r]; c++) {
      const uint8_t v = same ? f.px[r * w + c] : T.at(c, r);
      if (v != 2 && v != 3) continue;
      const float fx = c - T.midc, fy = r - T.midr;
      const int nc = (int)lroundf(T.midc + fx * cs - fy * sn), nr = (int)lroundf(T.midr + fx * sn + fy * cs);
      if (!T.inside(nc, nr)) continue;
      for (int j = -1; j <= 1; j++) for (int i = -1; i <= 1; i++) {   // (no drop right beside an eye or his mouth: it would read as part of his face)
        if (!T.inside(nc + i, nr + j) || lump[(nr + j) * w + nc + i]) continue;
        uint8_t& d = px[(nr + j) * w + nc + i];
        if (d == 4 && nr + j < T.surf(nc + i)) d = 0;
      }
      px[nr * w + nc] = v;
    }
  return true;
}

}  // namespace slosh
}  // namespace lf
