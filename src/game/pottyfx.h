// One-of-a-kind trips to the litter box, one per look (the same idea as eatfx's eating routines).
// Each routine draws the whole 40x28 home-screen scene for a time t: the fella, the litter box at the bottom
// right and every prop. The fella is drawn solid (the inside of its outline hides what's behind it), so the
// box never shows through a body.
#pragma once
#include <stdint.h>
#include "platform.h"

namespace lf {
namespace pottyfx {

// one routine per look, in the same order as the game's Form enum (F_BABY = 1 ... F_BB_ALIEN = 26)
enum Routine : uint8_t {
  P_NONE,
  P_BLOB, P_BLOBBERT, P_MOCHI, P_CHEEKS, P_BEAN, P_BUN, P_CURLY, P_DAPPER, P_LOAF, P_PUDDLE, P_JELLY, P_SPROUT,
  P_SPIKY, P_PUFF, P_SLOSH, P_WOBBLES, P_MALLOW, P_TOASTY, P_MARSHY, P_BOOP, P_FUBZ, P_NIMBUS, P_BALLBOI,
  P_BIG_BLOBBERT, P_BIG_BALLBOI, P_ALIEN,
  P_COUNT
};

struct Cue { float t; Sound s; };

// how long routine r runs (seconds) for a trip of n poops (1-3), for a fella starting at x0 (see render)
float duration(int r, int n, int x0);
// draw routine r at time t into buf (40x28 shades 0..3, cleared first). n: poops this trip (1-3);
// before: poops already in the box; x0: where the fella stands when the trip starts (left dot column). A fella
// standing well to the right walks over first.
void render(int r, double t, int n, int before, int x0, uint8_t* buf);
// the sounds, in time order: fills out (up to max) and returns how many
int cues(int r, int n, int x0, Cue* out, int max);
// where the fella stands (left dot column) when routine r is over
int endX(int r, int x0);
// the routine's name for previews ("Squeeze in", "Tea cozy", ...)
const char* title(int r);

}  // namespace pottyfx
}  // namespace lf
