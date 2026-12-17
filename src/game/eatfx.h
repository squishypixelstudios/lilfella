// One-of-a-kind eating routines, one per look (Lil Blob keeps the absorb in view.cpp).
// A line-for-line port of the Eating Lab (art/eating/engine.js): same maths, same rounding, so the game
// draws exactly what the previews showed. Each routine draws a whole 40x28 scene for a time t (seconds).
#pragma once
#include <stdint.h>
#include "platform.h"

namespace lf {
namespace eatfx {

enum Routine : uint8_t {
  R_NONE,
  R_WOBBLES, R_JELLY, R_PUDDLE, R_TOASTY, R_MARSHY, R_BOOP, R_NETI, R_PUFF, R_LOAF, R_NIMBUS, R_BALLBOI,
  R_SPROUT, R_FUBZ, R_DAPPER, R_BEAN, R_BUN, R_SLOSH, R_MALLOW, R_SPIKY, R_BLOBBERT, R_MOCHI, R_CHEEKS,
  R_BIG_BLOBBERT, R_BIG_BALLBOI, R_ALIEN,
  R_COUNT
};

// Where the fella stood when the food came, and how, for the routines that carry on from it instead of starting from
// their own mark. Slosh's does: he rolls over to the food from where he is, on the row home has him on, and his first
// frame is the picture home was showing (how far over he was rolled, where his liquid was, the lump in him). The
// others start from their own marks and don't look at this.
struct From {
  int x = 2;            // their left dot column
  int fill = 0;         // Slosh: the meals already in his lump (0..slosh::FILL_MAX); this one makes it a size bigger
  float turn = 0;       // Slosh: how far his face was turned (radians, see slosh::Look)
  float q = 0, v = 0;   // Slosh: how far his liquid was off to one side (dots), and how fast it was going (dots a second)
};

// how long the routine runs (seconds)
float duration(int routine);
// draw routine r at time t into buf (40x28 shades 0..3, cleared first). meal: the big meal (else the snack).
// variant: see VARIANTS below (Marshy's wall, Toasty's seasoning). Returns true when the frame should be shown inverted (a lightning flash).
bool render(int routine, double t, bool meal, int variant, uint8_t* buf, const From& from = From());
// does routine r start from where the fella stood (From), on home's own row? (Else from its own mark, a row lower.)
bool startsInPlace(int routine);
// the routine's sounds, each at its time (seconds); the number of them returned through count
struct Cue { float t; Sound s; };
const Cue* cues(int routine, int& count);
// the happy noise as the last of it goes (view.cpp plays it just before the scene ends)
Sound yum(int routine);

// The variant is picked every feed as rnd % VARIANTS. Bit 0: Marshy's wall. 0 or 5 (1 feed in 5): Toasty seasons
// his fish: before the crust comes down he gives himself a shake (SND_E_TOAST_SHAKE at SEASON_SHAKE) and grey powder sprinkles
// onto it.
constexpr int VARIANTS = 10;
inline bool seasoned(int variant) { return variant % 5 == 0; }
constexpr float SEASON_SHAKE = 2.55f;

}  // namespace eatfx
}  // namespace lf
