// Slosh's picture. He is a bag of liquid: his outline never changes, his face turns as he rolls, and what is inside
// him moves about: the liquid (its bubbles, the drops over it) and the lump of what he has eaten, floating in it.
// The home screen, YEET, his meal and his trips to the box all draw him with this, so he is the same fella in each
// and one can hand over to the next without a dot of him changing.
#pragma once
#include <stdint.h>

namespace lf {
namespace slosh {

constexpr int PX = 16 * 12;          // room for his picture's dots
constexpr int SURF = 6;              // the row of his picture just over the liquid when it's level (the liquid is every row under it)
constexpr float TILT = 1.9f;         // rows the liquid's top tips at his sides for each dot it is off to one side
constexpr float Q_MAX = 1.4f;        // as far off to one side as the liquid gets (dots)
constexpr float SPRING_K = 42.0f, SPRING_DRAG = 1.8f;   // the liquid's spring (it sloshes about once a second) and its drag

// The lump: what he has eaten, a little grey dumpling floating half out of the liquid with a dot of blank round the
// part that's in it. It comes in sizes 0 (none) to LUMP_MAX: a dot, two, then a dome three dots wide (one meal), four,
// five (two meals), six, seven (three: as much as he holds). The sizes in between are for growing and shrinking.
constexpr int FILL_MAX = 3;                    // the most meals his lump holds
constexpr int LUMP_MAX = 2 * FILL_MAX + 1;
constexpr int LUMP_POO = 3;                    // the size that is SPR_POO's shape: the lump it becomes a poop from
constexpr int lumpOf(int fill) { return fill <= 0 ? 0 : 2 * (fill > FILL_MAX ? FILL_MAX : fill) + 1; }

struct Look {
  float turn = 0;      // his face turned: radians, clockwise, about his middle (any angle)
  float q = 0;         // the liquid: how far it is off to one side (dots, + : to the right of his picture)
  int lump = 0;        // the lump's size (0..LUMP_MAX)
  bool open = false;   // mouth open (eating)
};

// His picture: w * h dots in the codes of Sprite::px (0 empty, 1 outline, 2 eye, 3 mouth, 4 grey), room for PX.
// Upright, the liquid level and no lump, it is SPR_TN_SLOSH exactly. False, and nothing written, if that sprite isn't
// the shape this was written for.
bool picture(uint8_t* px, const Look& look);
// A roll along the floor from standing to standing, d dots (+ right), k of the way through it (0..1): how far his face
// is turned by it (he leans into it and is upright again as he stops), and where it throws his liquid (left behind as
// he sets off, piling up his front as he pulls up). rollAfter: the liquid swinging back and forth once he has stopped,
// s seconds on (it dies away in about a second). His meal and his trip to the box both move him with these.
inline double rollAmp(double d) { const double a = (d < 0 ? -d : d) / 5; return (d > 0 ? 1 : d < 0 ? -1 : 0) * (a > 1 ? 1 : a); }
inline double rollEase(double k) { k = k < 0 ? 0 : k > 1 ? 1 : k; return k * k * (3 - 2 * k); }
double rollTurn(double d, double k);
double rollSlop(double d, double k);
double rollAfter(double d, double s);
// The liquid left to itself, t seconds on from being q0 dots off to one side and going at v0 dots a second: home's own
// spring (view.cpp sloshMove), so a scene that starts from home's liquid carries it on just as home would have.
double carryOn(double q0, double v0, double t);

// Where the lump floats in that picture: the column of its middle and the row of its lower half (its upper half, and
// the top of a poop made from it, is the row above). False if there is no picture.
bool lumpSpot(const Look& look, int& col, int& row);

}  // namespace slosh
}  // namespace lf
