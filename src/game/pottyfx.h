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
  P_BLOB, P_BLOBBERT, P_MOCHI, P_CHEEKS, P_BEAN, P_BUN, P_NETI, P_DAPPER, P_LOAF, P_PUDDLE, P_JELLY, P_SPROUT,
  P_SPIKY, P_PUFF, P_SLOSH, P_WOBBLES, P_MALLOW, P_TOASTY, P_MARSHY, P_BOOP, P_FUBZ, P_NIMBUS, P_BALLBOI,
  P_BIG_BLOBBERT, P_BIG_BALLBOI, P_ALIEN,
  P_COUNT
};

struct Cue { float t; Sound s; };
// How the fella stood when the trip began, for the routines that carry on from it. Slosh's does: its first frame is the
// picture home was showing (his lump, how far over he was rolled, where his liquid was), on the row home has him on,
// and the lump is what turns into the poop. Besides them only Boop does (seed).
struct From {
  int fill = 0;         // Slosh: the meals in his lump (0..slosh::FILL_MAX)
  float turn = 0;       // Slosh: how far his face was turned (radians, see slosh::Look)
  float q = 0, v = 0;   // Slosh: how far his liquid was off to one side (dots), and how fast it was going (dots a second)
  uint32_t seed = 0;    // Boop: this trip's luck (how many little bubbles float off, and where)
};

// how long routine r runs (seconds) for a trip of n poops (1-3), for a fella starting at x0 (see render)
float duration(int r, int n, int x0);
// draw routine r at time t into buf (40x28 shades 0..3, cleared first). n: poops this trip (1-3);
// before: poops already in the box; x0: where the fella stands when the trip starts (left dot column). A fella
// standing well to the right walks over first.
void render(int r, double t, int n, int before, int x0, uint8_t* buf, const From& from = From());
// the sounds, in time order: fills out (up to max) and returns how many
int cues(int r, int n, int x0, Cue* out, int max);
// where the fella stands (left dot column) when routine r is over
int endX(int r, int x0);
// does routine r start from where the fella stood, on home's own row, however far right that is? (Else a fella
// standing well to the right is slid over to its mark first, and it draws them a row lower than home does.)
bool startsInPlace(int r);
// the sound of one landing, this routine's own
Sound plop(int r);
// the routine's name for previews ("Squeeze in", "Hop in", ...)
const char* title(int r);

}  // namespace pottyfx
}  // namespace lf
