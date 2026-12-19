#include "synth.h"
#include <math.h>
#include "lcd.h"   // (PI_F, TAU_F)

namespace lf {

// A note: one stretch of one track.
//   DROP  a water drop / bloop: a sine that glides f0 -> f1 fast, then rings out (exp decay)
//   SINE  a plain soft tone, f0 -> f1 (vib = vibrato depth)
//   COO   their voice: a round tone with a little throat in it (vib = wobble depth)
//   SQSH  a squelch: noise squeezed through a moving resonance, f0 -> f1 (vib = how many wobbles in the note)
//   BUB   bubbles: a froth of tiny rising chirps between f0 and f1 (vib = bubbles per second)
//   PUFF  soft air (low-passed noise), f0 -> f1 = brightness sweep (0..1)
//   PURR  a low rumble, chopped
//   REST  silence
struct SynthNote {
  uint8_t wave;
  float f0, f1;
  uint16_t ms;
  float amp;
  float vib;
};
enum { REST, DROP, SINE, COO, SQSH, BUB, PUFF, PURR };

#define T(name) static const SynthNote name[] =
// ---- touch ----
T(A_TAP) {{DROP, 600, 950, 55, 0.55f, 0}};   // (was 420 -> 760 Hz: too low for the little speaker, lost under the amp's hiss)
T(A_KEY) {{DROP, 620, 980, 55, 0.55f, 0}};   // (was 40 ms at 0.40: too short and quiet to hear on the device; now as long and loud as the tap)
T(A_MENU) {{DROP, 380, 620, 60, 0.50f, 0}, {DROP, 520, 900, 80, 0.50f, 0}};
T(A_BACK) {{DROP, 700, 480, 60, 0.45f, 0}, {DROP, 520, 320, 90, 0.45f, 0}};
T(A_PAGE) {{DROP, 560, 700, 45, 0.40f, 0}, {REST, 0, 0, 15, 0, 0}, {DROP, 680, 860, 45, 0.35f, 0}};
T(A_NOPE) {{DROP, 300, 210, 90, 0.60f, 0}, {REST, 0, 0, 40, 0, 0}, {DROP, 280, 180, 130, 0.60f, 0}};
T(B_NOPE) {{SQSH, 500, 300, 260, 0.25f, 2}};
T(A_LIGHT_ON) {{DROP, 500, 1000, 50, 0.45f, 0}, {DROP, 900, 1400, 90, 0.40f, 0}};
T(A_LIGHT_OFF) {{DROP, 900, 520, 60, 0.45f, 0}, {DROP, 480, 260, 120, 0.45f, 0}};
// ---- their voice ----
T(A_COO_SOFT) {{COO, 560, 860, 110, 0.40f, 0.02f}, {COO, 860, 500, 230, 0.40f, 0.05f}};
T(B_COO_SOFT) {{DROP, 300, 520, 70, 0.30f, 0}};
T(A_COO) {{COO, 460, 860, 140, 0.65f, 0.03f}, {COO, 860, 380, 380, 0.65f, 0.06f}};
T(B_COO) {{DROP, 260, 520, 80, 0.40f, 0}, {REST, 0, 0, 260, 0, 0}, {BUB, 500, 900, 180, 0.18f, 26}};
T(A_COO_LOUD) {{COO, 500, 980, 170, 0.95f, 0.03f}, {COO, 980, 420, 500, 0.95f, 0.07f}, {REST, 0, 0, 110, 0, 0},
               {COO, 480, 900, 120, 0.9f, 0.03f}, {COO, 900, 360, 380, 0.9f, 0.07f}};
T(B_COO_LOUD) {{DROP, 260, 560, 90, 0.45f, 0}, {REST, 0, 0, 690, 0, 0}, {DROP, 250, 520, 90, 0.45f, 0}};
T(A_PET) {{PURR, 62, 62, 650, 0.50f, 0}};
T(B_PET) {{SQSH, 380, 700, 160, 0.35f, 1}, {REST, 0, 0, 120, 0, 0}, {DROP, 500, 760, 70, 0.30f, 0}, {REST, 0, 0, 60, 0, 0}, {DROP, 600, 900, 80, 0.28f, 0}};
T(A_YAWN) {{COO, 330, 420, 220, 0.35f, 0.02f}, {COO, 420, 240, 520, 0.38f, 0.05f}};
T(B_YAWN) {{REST, 0, 0, 600, 0, 0}, {DROP, 300, 220, 120, 0.25f, 0}};
T(A_SAD) {{COO, 500, 300, 420, 0.42f, 0.07f}, {REST, 0, 0, 40, 0, 0}, {DROP, 260, 170, 160, 0.35f, 0}};
T(A_GRUMBLE) {{SQSH, 260, 140, 200, 0.70f, 3}, {SQSH, 200, 110, 240, 0.65f, 3}};
T(B_GRUMBLE) {{DROP, 170, 110, 180, 0.45f, 0}, {REST, 0, 0, 40, 0, 0}, {DROP, 150, 95, 200, 0.45f, 0}};
T(A_SICK) {{SQSH, 320, 180, 260, 0.50f, 4}, {REST, 0, 0, 60, 0, 0}, {SQSH, 260, 420, 220, 0.45f, 3}};
T(B_SICK) {{BUB, 180, 420, 540, 0.30f, 14}};
// ---- food and care ----
T(A_EAT) {{SQSH, 900, 380, 70, 0.60f, 1}, {DROP, 300, 190, 70, 0.50f, 0}};
T(A_GULP) {{DROP, 520, 200, 110, 0.60f, 0}, {REST, 0, 0, 30, 0, 0}, {DROP, 240, 560, 120, 0.55f, 0}};
T(B_GULP) {{SQSH, 700, 300, 140, 0.30f, 1}};
T(A_MEDS) {{DROP, 480, 300, 80, 0.50f, 0}, {REST, 0, 0, 50, 0, 0}, {DROP, 440, 280, 80, 0.50f, 0}, {REST, 0, 0, 50, 0, 0}, {DROP, 400, 700, 160, 0.50f, 0}};
T(B_MEDS) {{BUB, 500, 1100, 420, 0.22f, 22}};
T(A_COIN) {{DROP, 700, 1050, 70, 0.50f, 0}, {DROP, 940, 1500, 170, 0.50f, 0}};
T(A_HEART) {{DROP, 640, 1280, 110, 0.45f, 0}};
T(A_PLOP) {{DROP, 460, 150, 120, 0.70f, 0}};
T(B_PLOP) {{REST, 0, 0, 30, 0, 0}, {SQSH, 600, 250, 110, 0.40f, 1}};
T(A_SCRUB) {{SQSH, 1300, 2300, 60, 0.38f, 1}, {SQSH, 2300, 1200, 60, 0.34f, 1}};
T(A_BUBBLE) {{DROP, 500, 1500, 45, 0.55f, 0}};
T(B_BUBBLE) {{PUFF, 0.7f, 0.7f, 30, 0.25f, 0}};
T(A_SPLAT) {{SQSH, 1500, 300, 160, 0.75f, 1}};
T(B_SPLAT) {{DROP, 300, 110, 150, 0.55f, 0}};
T(A_SPARKLE) {{BUB, 900, 2200, 380, 0.34f, 30}};
T(B_SPARKLE) {{DROP, 660, 990, 90, 0.35f, 0}, {DROP, 880, 1320, 90, 0.35f, 0}, {DROP, 1100, 1760, 200, 0.35f, 0}};
T(A_SCOOP) {{SQSH, 500, 1400, 110, 0.50f, 1}, {DROP, 380, 620, 70, 0.40f, 0}};
T(A_POOF) {{PUFF, 0.5f, 0.2f, 130, 0.50f, 0}};
T(B_POOF) {{DROP, 330, 200, 120, 0.40f, 0}};
// all done eating: a contented "mm-hmm!" (two rising coos, the second higher) with a little twinkle on top
T(A_YUM) {{COO, 520, 700, 150, 0.55f, 0.02f}, {REST, 0, 0, 40, 0, 0}, {COO, 660, 1040, 230, 0.55f, 0.04f}};
T(B_YUM) {{REST, 0, 0, 230, 0, 0}, {DROP, 1050, 1570, 80, 0.30f, 0}, {DROP, 1320, 1980, 160, 0.28f, 0}};
// the Alien Cat's gravity gun: a "pew" up, then a wobbly sci-fi hum with a fizz of sparkle on top (1.4 s, as long as the beam)
T(A_BEAM) {{DROP, 600, 1500, 60, 0.40f, 0}, {SINE, 330, 470, 1340, 0.34f, 0.10f}};
T(B_BEAM) {{REST, 0, 0, 60, 0, 0}, {BUB, 900, 1700, 1340, 0.12f, 16}};
T(A_SCRATCH) {{SQSH, 800, 500, 70, 0.45f, 1}};
// ---- petting: each look's own happy noise (Lil Blob has A_PET / B_PET above; Game::petSound picks) ----
// Lil Blub (high)
// Blobbert: an "ah... ah... ahhh~" that nearly turns into his sneeze, then melts into a wobbly, happy sigh
T(A_PET_BLOBBERT) {{COO, 720, 790, 90, 0.42f, 0.02f}, {REST, 0, 0, 50, 0, 0}, {COO, 820, 900, 90, 0.45f, 0.02f}, {REST, 0, 0, 60, 0, 0},
                   {COO, 940, 1180, 140, 0.55f, 0.03f}, {COO, 1180, 760, 380, 0.55f, 0.09f}};
T(B_PET_BLOBBERT) {{REST, 0, 0, 290, 0, 0}, {DROP, 600, 1000, 70, 0.22f, 0}, {REST, 0, 0, 130, 0, 0}, {BUB, 900, 1400, 260, 0.13f, 20}};
// Mochi: a squishy little "mmp!" and a soft, stretchy coo that pulls up like rice dough, then settles
T(A_PET_MOCHI) {{SQSH, 700, 1100, 90, 0.55f, 1}, {COO, 760, 1120, 300, 0.48f, 0.02f}, {COO, 1120, 980, 220, 0.42f, 0.03f}};
T(B_PET_MOCHI) {{REST, 0, 0, 80, 0, 0}, {DROP, 520, 760, 70, 0.25f, 0}, {REST, 0, 0, 300, 0, 0}, {SQSH, 900, 1300, 160, 0.30f, 1}};
// Cheeks: a quick chipmunk chitter, "chk-chk-chk-chk!", then a happy "pfff" of air out of his full cheeks
T(A_PET_CHEEKS) {{DROP, 900, 1150, 45, 0.60f, 0}, {REST, 0, 0, 20, 0, 0}, {DROP, 950, 1200, 45, 0.60f, 0}, {REST, 0, 0, 20, 0, 0},
                 {DROP, 1000, 1250, 45, 0.60f, 0}, {REST, 0, 0, 20, 0, 0}, {DROP, 1050, 1350, 60, 0.62f, 0}, {REST, 0, 0, 40, 0, 0},
                 {PUFF, 0.6f, 0.15f, 200, 0.55f, 0}};
T(B_PET_CHEEKS) {{SQSH, 1500, 1800, 260, 0.22f, 4}, {REST, 0, 0, 30, 0, 0}, {COO, 1000, 820, 200, 0.30f, 0.03f}};
// Lil Blunkus (mid-high)
// Bean: hop, hop, HOP! three bouncy bloops climbing up, with the bean rattling about inside him
T(A_PET_BEAN) {{DROP, 420, 600, 90, 0.55f, 0}, {REST, 0, 0, 30, 0, 0}, {DROP, 500, 700, 90, 0.55f, 0}, {REST, 0, 0, 30, 0, 0},
               {DROP, 580, 880, 200, 0.60f, 0}};
T(B_PET_BEAN) {{SQSH, 1200, 1600, 440, 0.25f, 9}};
// Bun: a warm puff of steam, then a soft pillowy "mmm~" that sinks in like a squeezed bao and puffs back up
T(A_PET_BUN) {{PUFF, 0.25f, 0.45f, 130, 0.35f, 0}, {COO, 600, 490, 240, 0.52f, 0.015f}, {COO, 490, 640, 320, 0.52f, 0.02f}};
T(B_PET_BUN) {{REST, 0, 0, 130, 0, 0}, {SQSH, 500, 300, 240, 0.30f, 1}, {REST, 0, 0, 120, 0, 0}, {PUFF, 0.4f, 0.1f, 200, 0.22f, 0}};
// Neti: a little teapot simmer, then a happy kettle whistle that wobbles as it peaks
T(A_PET_NETI) {{BUB, 450, 750, 220, 0.30f, 24}, {SINE, 640, 860, 200, 0.38f, 0.01f}, {SINE, 860, 820, 260, 0.38f, 0.035f}};
T(B_PET_NETI) {{REST, 0, 0, 200, 0, 0}, {PUFF, 0.35f, 0.75f, 300, 0.25f, 0}, {PUFF, 0.75f, 0.3f, 180, 0.18f, 0}};
// Sprout: a long "sproing" of a coo growing up and up, then a little bloom that pops into petals
T(A_PET_SPROUT) {{COO, 430, 860, 380, 0.52f, 0.015f}, {DROP, 760, 1150, 120, 0.42f, 0}};
T(B_PET_SPROUT) {{SQSH, 400, 900, 380, 0.18f, 2}, {REST, 0, 0, 40, 0, 0}, {BUB, 1200, 1800, 220, 0.13f, 30}};
// Slosh: a happy slosh from side to side, "blup-blup-blop", like a jar of water being rocked
T(A_PET_SLOSH) {{SQSH, 450, 800, 520, 0.58f, 3}};
T(B_PET_SLOSH) {{DROP, 440, 620, 90, 0.40f, 0}, {REST, 0, 0, 80, 0, 0}, {DROP, 520, 700, 90, 0.40f, 0}, {REST, 0, 0, 80, 0, 0},
                {DROP, 600, 860, 180, 0.42f, 0}};
// Wobbles: a slinky "wibble-wobble", a big wobbly coo that boings down and back up
T(A_PET_WOBBLES) {{COO, 760, 540, 260, 0.50f, 0.13f}, {COO, 540, 820, 340, 0.50f, 0.13f}};
T(B_PET_WOBBLES) {{DROP, 300, 700, 120, 0.22f, 0}, {REST, 0, 0, 300, 0, 0}, {DROP, 450, 1000, 140, 0.18f, 0}};
// Mallow: a gooey squish and a soft, melty sigh, with two drips of chocolate at the end
T(A_PET_MALLOW) {{SQSH, 500, 850, 140, 0.50f, 1}, {SINE, 820, 560, 500, 0.40f, 0.025f}};
T(B_PET_MALLOW) {{REST, 0, 0, 120, 0, 0}, {COO, 640, 800, 140, 0.25f, 0.02f}, {REST, 0, 0, 260, 0, 0}, {DROP, 760, 430, 100, 0.30f, 0},
                 {REST, 0, 0, 20, 0, 0}, {DROP, 640, 360, 120, 0.28f, 0}};
// Toasty: "tick-tick-tick... POP!" like a toaster, then a warm, pleased "hm!"
T(A_PET_TOASTY) {{SQSH, 2200, 2400, 30, 0.40f, 0}, {REST, 0, 0, 60, 0, 0}, {SQSH, 2200, 2400, 30, 0.40f, 0}, {REST, 0, 0, 60, 0, 0},
                 {SQSH, 2200, 2400, 30, 0.40f, 0}, {REST, 0, 0, 50, 0, 0}, {DROP, 420, 1000, 110, 0.60f, 0}, {REST, 0, 0, 30, 0, 0},
                 {COO, 640, 820, 200, 0.50f, 0.02f}};
T(B_PET_TOASTY) {{REST, 0, 0, 260, 0, 0}, {SQSH, 1400, 700, 90, 0.30f, 1}};
// Lil Fella (mid)
// Dapper: a gentleman's pleased "hm-hm-HUZZAH!": three steady stepped coos up a major chord, then a little glass clink
T(A_PET_DAPPER) {{COO, 330, 330, 110, 0.48f, 0.01f}, {REST, 0, 0, 25, 0, 0}, {COO, 415, 415, 110, 0.48f, 0.01f}, {REST, 0, 0, 25, 0, 0}, {COO, 494, 523, 330, 0.50f, 0.025f}};
T(B_PET_DAPPER) {{DROP, 220, 330, 90, 0.22f, 0}, {REST, 0, 0, 380, 0, 0}, {DROP, 1760, 1980, 130, 0.14f, 0}};
// Loaf: a warm, doughy "mmmrrp" that slowly swells up like rising bread, then settles with a cosy sigh
T(A_PET_LOAF) {{COO, 230, 400, 380, 0.52f, 0.02f}, {COO, 400, 300, 280, 0.48f, 0.04f}, {PUFF, 0.25f, 0.08f, 220, 0.30f, 0}};
T(B_PET_LOAF) {{SQSH, 240, 380, 300, 0.30f, 1}};
// Puddles: a happy sloshy glug-glug-glug, three wet bloops running downhill into a gurgle and a bubbly coo
T(A_PET_PUDDLE) {{DROP, 560, 360, 90, 0.42f, 0}, {DROP, 500, 320, 90, 0.42f, 0}, {DROP, 440, 280, 110, 0.42f, 0}, {COO, 300, 460, 300, 0.45f, 0.04f}};
T(B_PET_PUDDLE) {{SQSH, 700, 300, 160, 0.30f, 2}, {REST, 0, 0, 120, 0, 0}, {BUB, 260, 520, 310, 0.22f, 22}};
// Jelly: a wibbly-wobbly "wib-bleee": a coo that shakes like jelly on a plate, then a tiny bubble burp
T(A_PET_JELLY) {{COO, 360, 560, 420, 0.48f, 0.11f}, {COO, 560, 420, 200, 0.42f, 0.14f}};
T(B_PET_JELLY) {{SQSH, 400, 800, 120, 0.22f, 3}, {REST, 0, 0, 480, 0, 0}, {DROP, 300, 520, 80, 0.30f, 0}};
// SpikyBoi: his head on its spring: a "sproing" up and a long doy-oy-oyng wobble that slowly settles
T(A_PET_SPIKY) {{DROP, 240, 600, 110, 0.48f, 0}, {SINE, 540, 470, 180, 0.42f, 0.22f}, {SINE, 470, 440, 200, 0.30f, 0.14f}, {SINE, 440, 430, 220, 0.18f, 0.07f}};
T(B_PET_SPIKY) {{SQSH, 500, 1000, 100, 0.25f, 1}, {REST, 0, 0, 500, 0, 0}, {DROP, 330, 440, 90, 0.22f, 0}};
// Puff: a big happy breath in (he puffs up), a round "pooh" coo, then a little balloon-squeak of air leaking out
T(A_PET_PUFF) {{PUFF, 0.10f, 0.55f, 200, 0.42f, 0}, {COO, 280, 440, 260, 0.50f, 0.02f}, {SINE, 620, 540, 220, 0.20f, 0.05f}};
T(B_PET_PUFF) {{REST, 0, 0, 200, 0, 0}, {DROP, 200, 300, 120, 0.25f, 0}, {REST, 0, 0, 140, 0, 0}, {PUFF, 0.45f, 0.20f, 220, 0.22f, 0}};
// Marshy: squeezed like a marshmallow: two soft pillowy squishes and a muffled, melty "mmmm"
T(A_PET_MARSHY) {{SQSH, 300, 520, 130, 0.55f, 1}, {REST, 0, 0, 30, 0, 0}, {SQSH, 340, 580, 130, 0.55f, 1}, {COO, 340, 400, 200, 0.40f, 0.02f}, {COO, 400, 320, 260, 0.36f, 0.03f}};
T(B_PET_MARSHY) {{DROP, 260, 200, 120, 0.30f, 0}, {REST, 0, 0, 40, 0, 0}, {DROP, 280, 210, 120, 0.30f, 0}};
// Boop: a little potion flask: the cork goes "pop!", a fizzy giggle bubbles up, and a bright "boop!"
T(A_PET_BOOP) {{DROP, 360, 900, 60, 0.50f, 0}, {REST, 0, 0, 40, 0, 0}, {BUB, 380, 700, 300, 0.30f, 28}, {COO, 520, 640, 160, 0.45f, 0.02f}};
T(B_PET_BOOP) {{SQSH, 1400, 900, 50, 0.32f, 1}, {REST, 0, 0, 350, 0, 0}, {DROP, 300, 520, 70, 0.28f, 0}};
// Fubz: a fuzzy little chirrup, a fast purring trill of tiny coos over a soft furry hush
T(A_PET_FUBZ) {{COO, 400, 480, 50, 0.45f, 0}, {COO, 420, 500, 50, 0.45f, 0}, {COO, 440, 540, 50, 0.45f, 0}, {COO, 460, 580, 50, 0.45f, 0}, {COO, 480, 620, 50, 0.45f, 0},
               {REST, 0, 0, 40, 0, 0}, {COO, 560, 420, 240, 0.42f, 0.05f}};
T(B_PET_FUBZ) {{PUFF, 0.18f, 0.30f, 280, 0.30f, 0}, {REST, 0, 0, 40, 0, 0}, {PUFF, 0.20f, 0.10f, 240, 0.18f, 0}};
// Nimbus: a cloud in a hurry: a breezy whoosh by, a quick "wheee-hm!" and a pitter-patter of raindrops
T(A_PET_NIMBUS) {{SINE, 260, 660, 170, 0.42f, 0.02f}, {COO, 640, 480, 180, 0.42f, 0.03f}, {DROP, 820, 620, 60, 0.26f, 0}, {DROP, 700, 540, 60, 0.24f, 0}, {DROP, 900, 680, 60, 0.22f, 0}, {DROP, 760, 580, 70, 0.20f, 0}};
T(B_PET_NIMBUS) {{PUFF, 0.15f, 0.70f, 170, 0.40f, 0}, {PUFF, 0.70f, 0.30f, 180, 0.22f, 0}};
// Ballboi: rolling in his hamster ball: a rumbly roll, then two happy squeaky "wheek wheek!"s
T(A_PET_BALLBOI) {{SQSH, 260, 360, 300, 0.50f, 6}, {COO, 480, 680, 110, 0.48f, 0}, {REST, 0, 0, 50, 0, 0}, {COO, 500, 700, 150, 0.48f, 0.02f}};
T(B_PET_BALLBOI) {{PURR, 140, 140, 320, 0.30f, 0}};
// Big Blorbus (low, with weight)
// Big Blobbert: a heavy wet squish as you press in, then a deep, jelly-wobbly "blooorb" while he jiggles back
T(A_PET_BIG_BLOBBERT) {{SQSH, 160, 280, 120, 0.60f, 1}, {COO, 105, 200, 160, 0.60f, 0.04f}, {COO, 200, 115, 340, 0.60f, 0.10f}};
T(B_PET_BIG_BLOBBERT) {{DROP, 85, 140, 120, 0.50f, 0}, {REST, 0, 0, 190, 0, 0}, {DROP, 130, 175, 90, 0.30f, 0}, {DROP, 120, 160, 90, 0.25f, 0}, {DROP, 110, 145, 110, 0.20f, 0}};
// Big Ballboi: the ball rocks with a hollow "bomp", rolls a little, and inside it a tiny hamster "wheee!" echoes
T(A_PET_BIG_BALLBOI) {{DROP, 95, 150, 170, 0.65f, 0}, {SQSH, 230, 170, 300, 0.40f, 5}, {DROP, 130, 85, 230, 0.60f, 0}};
T(B_PET_BIG_BALLBOI) {{REST, 0, 0, 110, 0, 0}, {COO, 1000, 1500, 170, 0.22f, 0.03f}, {REST, 0, 0, 70, 0, 0}, {COO, 1000, 1500, 150, 0.10f, 0.03f}, {REST, 0, 0, 50, 0, 0}, {COO, 1000, 1450, 130, 0.05f, 0.03f}};
// Alien Cat: a "mrrp?" chirrup and a happy "meeow" with a ghostly voice a fifth above it, then a little purr
T(A_PET_ALIEN_CAT) {{COO, 180, 320, 110, 0.45f, 0.02f}, {COO, 320, 270, 60, 0.45f, 0.02f}, {REST, 0, 0, 40, 0, 0}, {COO, 250, 390, 150, 0.50f, 0.03f}, {COO, 390, 230, 300, 0.50f, 0.07f}, {PURR, 78, 78, 260, 0.40f, 0}};
T(B_PET_ALIEN_CAT) {{REST, 0, 0, 210, 0, 0}, {SINE, 375, 585, 150, 0.16f, 0.02f}, {SINE, 585, 345, 300, 0.16f, 0.05f}};
// ---- springy things ----
T(A_BOING) {{DROP, 240, 720, 130, 0.60f, 0}};
T(B_BOING) {{SQSH, 400, 900, 90, 0.25f, 1}};
T(A_BOUNCE) {{DROP, 300, 520, 80, 0.55f, 0}};
T(B_BOUNCE) {{SQSH, 700, 350, 70, 0.35f, 1}};
T(A_BLOW) {{BUB, 300, 700, 260, 0.50f, 34}, {PUFF, 0.5f, 0.15f, 160, 0.40f, 0}};
T(B_BLOW) {{SINE, 700, 330, 420, 0.20f, 0.04f}};
T(A_STRETCH) {{SQSH, 500, 900, 80, 0.70f, 2}};
T(A_WHOOSH) {{PUFF, 0.15f, 0.8f, 200, 0.50f, 0}, {PUFF, 0.8f, 0.2f, 160, 0.35f, 0}};
T(B_WHOOSH) {{DROP, 260, 980, 220, 0.50f, 0}};
T(A_LOCK) {{DROP, 520, 300, 50, 0.55f, 0}, {REST, 0, 0, 20, 0, 0}, {DROP, 260, 170, 110, 0.65f, 0}};
T(B_LOCK) {{REST, 0, 0, 70, 0, 0}, {SQSH, 900, 400, 60, 0.35f, 1}};
T(A_UNLOCK) {{DROP, 240, 420, 60, 0.55f, 0}, {REST, 0, 0, 20, 0, 0}, {DROP, 460, 900, 130, 0.55f, 0}};
T(B_UNLOCK) {{REST, 0, 0, 80, 0, 0}, {BUB, 700, 1400, 160, 0.22f, 28}};
// ---- results ----
T(A_WIN) {{DROP, 440, 523, 95, 0.50f, 0}, {DROP, 560, 659, 95, 0.50f, 0}, {DROP, 670, 784, 95, 0.50f, 0}, {DROP, 880, 1047, 300, 0.55f, 0}};
T(B_WIN) {{REST, 0, 0, 285, 0, 0}, {BUB, 900, 2000, 300, 0.20f, 30}};
// level up / new look: a bright rising run, higher and happier than WIN, with a sparkle on top
T(A_LEVEL) {{DROP, 784, 880, 75, 0.50f, 0}, {DROP, 988, 1109, 75, 0.50f, 0}, {DROP, 1175, 1319, 75, 0.50f, 0}, {DROP, 1568, 1760, 130, 0.52f, 0}, {DROP, 1319, 1480, 70, 0.45f, 0}, {DROP, 1760, 2093, 320, 0.52f, 0}};
T(B_LEVEL) {{REST, 0, 0, 280, 0, 0}, {BUB, 1500, 2800, 400, 0.20f, 30}};
T(A_LOSE) {{DROP, 420, 300, 190, 0.50f, 0}, {DROP, 310, 170, 330, 0.50f, 0}};
T(B_LOSE) {{REST, 0, 0, 190, 0, 0}, {SQSH, 400, 180, 300, 0.30f, 3}};
T(A_MELT) {{SINE, 800, 60, 1300, 0.45f, 0.03f}, {SQSH, 300, 120, 300, 0.40f, 3}};
T(B_MELT) {{BUB, 900, 200, 1500, 0.30f, 18}};

// ---- the title tune, Wobble Polka: 8 bars of 4 beats (625 ms, 96 bpm) that loop every 20 s; A the tune, B the bass
// (pages.cpp plays a bar at a time, and the title parade steps to the beat). A scampering cartoon-chase polka in G:
// G, D7, G, D7, C, G, G C D, D7 G. An oom-pah bass with squelchy off-beat "pahs", chase runs, boings, a slide whistle
// and a "shave and a haircut" tag.
#define M(f, ms) {DROP, (f) * 0.88f, (f), ms, 0.50f, 0}   // a tune note: a bloop that glides up onto its pitch
#define L(f, ms, a) {DROP, (f) * 0.85f, (f), ms, a, 0}    // a bass note
#define R(ms) {REST, 0, 0, ms, 0, 0}
#define PAH {SQSH, 1300, 700, 110, 0.28f, 1}, R(203)   // the off-beat "pah": a short wet squelch
#define OOMPAH(r, f) {L(r, 312, 0.42f), PAH, L(f, 312, 0.34f), PAH, L(r, 312, 0.40f), PAH, L(f, 312, 0.34f), PAH}
#define BOING(f, ms) {DROP, (f), (f) * 3, ms, 0.42f, 0}   // a cartoon boing: a bloop that springs up an octave and a half
T(A_TITLE1) {M(493.9, 156), M(523.3, 157), M(587.3, 312), M(784.0, 313), M(587.3, 312), M(987.8, 313), M(880.0, 312), M(784.0, 625)};
T(B_TITLE1) OOMPAH(98.0, 146.8);
T(A_TITLE2) {M(740.0, 312), M(880.0, 313), R(312), M(1046.5, 313), M(987.8, 156), M(880.0, 157), M(740.0, 312), M(587.3, 625)};
T(B_TITLE2) OOMPAH(146.8, 110.0);
T(A_TITLE3) {M(784.0, 156), M(880.0, 157), M(987.8, 312), M(784.0, 312), M(587.3, 313), BOING(330, 312), BOING(440, 313),
             M(587.3, 312), M(622.3, 313)};
T(B_TITLE3) OOMPAH(98.0, 146.8);
T(A_TITLE4) {M(659.3, 312), M(740.0, 313), M(784.0, 312), M(880.0, 313), M(1046.5, 156), M(987.8, 157), M(932.3, 156), M(880.0, 156),
             M(740.0, 156), M(587.3, 157), R(312)};
T(B_TITLE4) {L(146.8, 312, 0.42f), PAH, L(110.0, 312, 0.34f), PAH, L(110.0, 312, 0.36f), L(116.5, 313, 0.36f), L(123.5, 312, 0.38f), PAH};
T(A_TITLE5) {M(1046.5, 312), M(987.8, 156), M(1046.5, 157), M(784.0, 312), M(659.3, 313), {SQSH, 600, 1400, 625, 0.40f, 3},
             M(784.0, 156), M(880.0, 157), M(987.8, 312)};
T(B_TITLE5) OOMPAH(130.8, 196.0);
T(A_TITLE6) {M(1174.7, 312), M(987.8, 313), M(784.0, 312), M(587.3, 313), M(493.9, 156), M(523.3, 157), M(587.3, 156), M(659.3, 156),
             {SINE, 500, 1500, 625, 0.30f, 0.01f}};   // (a slide whistle: wheee)
T(B_TITLE6) OOMPAH(98.0, 146.8);
T(A_TITLE7) {M(784.0, 625), M(587.3, 312), M(587.3, 313), M(659.3, 625), M(587.3, 625)};   // shave and a hair-cut...
T(B_TITLE7) {L(98.0, 312, 0.42f), PAH, L(146.8, 312, 0.34f), PAH, L(130.8, 312, 0.40f), PAH, L(146.8, 312, 0.38f), PAH};
T(A_TITLE8) {R(625), M(740.0, 625), M(784.0, 625), BOING(262, 312), R(313)};                // ...two bits! boing
T(B_TITLE8) {R(625), L(146.8, 625, 0.40f), L(98.0, 625, 0.42f), {SQSH, 900, 300, 200, 0.35f, 1}, R(425)};
#undef PAH
#undef OOMPAH
#undef BOING
#undef M
#undef L
#undef R
#undef T

// ---- every look's own sounds (scene_sounds.inc) ----
#define Nd(f0, f1, ms, a) {DROP, f0, f1, ms, a, 0}
#define Ns(f0, f1, ms, a, v) {SINE, f0, f1, ms, a, v}
#define Nc(f0, f1, ms, a, v) {COO, f0, f1, ms, a, v}
#define Nq(f0, f1, ms, a, v) {SQSH, f0, f1, ms, a, v}
#define Nb(f0, f1, ms, a, v) {BUB, f0, f1, ms, a, v}
#define Np(f0, f1, ms, a) {PUFF, f0, f1, ms, a, 0}
#define Nm(f0, f1, ms, a) {PURR, f0, f1, ms, a, 0}
#define Nr(ms) {REST, 0, 0, ms, 0, 0}
#define UNP(...) __VA_ARGS__
#define X1(name, ...) static const SynthNote name##_a[] = {__VA_ARGS__};
#define X2(name, a, b) static const SynthNote name##_a[] = {UNP a}; static const SynthNote name##_b[] = {UNP b};
#define XP(name, base, pitch)
#include "scene_sounds.inc"
#undef X1
#undef X2
#undef XP

// like, pitch: another sound's notes, played this much lower (XP)
struct SoundDef { const SynthNote* a; uint8_t na; const SynthNote* b; uint8_t nb; uint16_t like = 0; float pitch = 1.0f; };
#define ONE(a) {a, (uint8_t)(sizeof(a) / sizeof(a[0])), nullptr, 0}
#define TWO(a, b) {a, (uint8_t)(sizeof(a) / sizeof(a[0])), b, (uint8_t)(sizeof(b) / sizeof(b[0]))}
// (same order as enum Sound in platform.h)
static const SoundDef kSounds[] = {
  ONE(A_TAP), TWO(A_COO_SOFT, B_COO_SOFT), TWO(A_COO, B_COO), TWO(A_COO_LOUD, B_COO_LOUD), TWO(A_PET, B_PET), ONE(A_EAT), ONE(A_COIN),
  ONE(A_SCOOP), TWO(A_BLOW, B_BLOW), TWO(A_BOING, B_BOING), TWO(A_WIN, B_WIN), TWO(A_LOSE, B_LOSE), ONE(A_SAD), TWO(A_MELT, B_MELT),
  ONE(A_SCRATCH), TWO(A_YAWN, B_YAWN), TWO(A_POOF, B_POOF), TWO(A_GRUMBLE, B_GRUMBLE),
  ONE(A_KEY), ONE(A_MENU), ONE(A_BACK), ONE(A_PAGE), TWO(A_NOPE, B_NOPE), ONE(A_LIGHT_ON), ONE(A_LIGHT_OFF),
  TWO(A_SICK, B_SICK), TWO(A_GULP, B_GULP), TWO(A_MEDS, B_MEDS), ONE(A_HEART), TWO(A_PLOP, B_PLOP), ONE(A_SCRUB),
  TWO(A_BUBBLE, B_BUBBLE), TWO(A_SPLAT, B_SPLAT), TWO(A_SPARKLE, B_SPARKLE), TWO(A_BOUNCE, B_BOUNCE), ONE(A_STRETCH),
  TWO(A_WHOOSH, B_WHOOSH), TWO(A_LOCK, B_LOCK), TWO(A_UNLOCK, B_UNLOCK), TWO(A_LEVEL, B_LEVEL), TWO(A_YUM, B_YUM), TWO(A_BEAM, B_BEAM),
  TWO(A_PET_BLOBBERT, B_PET_BLOBBERT), TWO(A_PET_MOCHI, B_PET_MOCHI), TWO(A_PET_CHEEKS, B_PET_CHEEKS),
  TWO(A_PET_BEAN, B_PET_BEAN), TWO(A_PET_BUN, B_PET_BUN), TWO(A_PET_NETI, B_PET_NETI), TWO(A_PET_SPROUT, B_PET_SPROUT), TWO(A_PET_SLOSH, B_PET_SLOSH), TWO(A_PET_WOBBLES, B_PET_WOBBLES), TWO(A_PET_MALLOW, B_PET_MALLOW), TWO(A_PET_TOASTY, B_PET_TOASTY),
  TWO(A_PET_DAPPER, B_PET_DAPPER), TWO(A_PET_LOAF, B_PET_LOAF), TWO(A_PET_PUDDLE, B_PET_PUDDLE), TWO(A_PET_JELLY, B_PET_JELLY), TWO(A_PET_SPIKY, B_PET_SPIKY), TWO(A_PET_PUFF, B_PET_PUFF),
  TWO(A_PET_MARSHY, B_PET_MARSHY), TWO(A_PET_BOOP, B_PET_BOOP), TWO(A_PET_FUBZ, B_PET_FUBZ), TWO(A_PET_NIMBUS, B_PET_NIMBUS), TWO(A_PET_BALLBOI, B_PET_BALLBOI),
  TWO(A_PET_BIG_BLOBBERT, B_PET_BIG_BLOBBERT), TWO(A_PET_BIG_BALLBOI, B_PET_BIG_BALLBOI), TWO(A_PET_ALIEN_CAT, B_PET_ALIEN_CAT),
  TWO(A_TITLE1, B_TITLE1), TWO(A_TITLE2, B_TITLE2), TWO(A_TITLE3, B_TITLE3), TWO(A_TITLE4, B_TITLE4),
  TWO(A_TITLE5, B_TITLE5), TWO(A_TITLE6, B_TITLE6), TWO(A_TITLE7, B_TITLE7), TWO(A_TITLE8, B_TITLE8),
#define X1(name, ...) ONE(name##_a),
#define X2(name, a, b) TWO(name##_a, name##_b),
#define XP(name, base, pitch) {nullptr, 0, nullptr, 0, base, pitch},
#include "scene_sounds.inc"
#undef X1
#undef X2
#undef XP
};
// the notes a sound plays (its own, or those it is a pitched-down copy of)
static const SoundDef& notesOf(int s) { return kSounds[s].like ? kSounds[kSounds[s].like] : kSounds[s]; }
static_assert(sizeof kSounds / sizeof kSounds[0] == SND_COUNT, "one sound definition per enum Sound entry, in its order");

static constexpr float REF_SR = 16000.0f;   // the sample rate the filter coefficients below were tuned at (scaled to the real rate)

int synthMillis(Sound s) {
  if (s >= SND_COUNT) return 0;
  const SoundDef& d = notesOf(s);
  int a = 0, b = 0;
  for (int i = 0; i < d.na; i++) a += d.a[i].ms;
  for (int i = 0; i < d.nb; i++) b += d.b[i].ms;
  return a > b ? a : b;
}

float SynthVoice::noise() {
  rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5;
  return ((int32_t)(rng_ & 0xFFFF) - 32768) / 32768.0f;
}

void SynthVoice::begin(Track& t) {
  t.i = 0; t.pos = 0; t.phase = 0; t.lp = t.bp = t.bl = 0; t.bubLen = 0; t.bubPos = 0;
  t.len = t.notes ? (uint32_t)t.notes[0].ms * sr_ / 1000 : 0;
}

void SynthVoice::start(Sound s, int sampleRate, uint32_t seed) {
  a_ = Track(); b_ = Track();
  if (s >= SND_COUNT) return;
  sr_ = sampleRate;
  rng_ = seed ? seed : 0x1234567u;
  noise(); noise();
  tune_ = 1.0f + 0.05f * noise();   // never quite the same twice
  if (s >= SND_TITLE1 && s <= SND_TITLE8) tune_ = 1.0f;   // (music stays in tune)
  pitch_ = kSounds[s].pitch;
  tune_ *= pitch_;
  const SoundDef& d = notesOf(s);
  a_.notes = d.a; a_.n = d.na; b_.notes = d.b; b_.n = d.nb;
  begin(a_); begin(b_);
}

float SynthVoice::run(Track& t) {
  if (!t.notes) return 0;
  while (t.pos >= t.len) {
    if (++t.i >= t.n) { t.notes = nullptr; return 0; }
    t.pos = 0; t.len = (uint32_t)t.notes[t.i].ms * sr_ / 1000;
    if (t.notes[t.i].wave != t.notes[t.i - 1].wave) { t.bubLen = 0; t.bubPos = 0; }   // (a glide carries its phase over)
  }
  const SynthNote& n = t.notes[t.i];
  const float u = (float)t.pos / (float)t.len, sec = (float)t.pos / sr_;
  t.pos++;
  const float inv = 1.0f / sr_;
  float s = 0;
  switch (n.wave) {
    case REST: return 0;
    case DROP: {   // most of the glide happens at the start; the tail rings and dies away
      const float g = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
      const float f = (n.f0 + (n.f1 - n.f0) * g) * tune_;
      t.phase += f * inv; if (t.phase >= 1) t.phase -= 1;
      const float atk = sec < 0.004f ? sec / 0.004f : 1.0f;
      const float env = atk * expf(-3.2f * u) * (u > 0.85f ? (1.0f - u) / 0.15f : 1.0f);
      const float p = TAU_F * t.phase;
      s = (sinf(p) + 0.18f * sinf(2 * p)) * env;
      break;
    }
    case SINE: case COO: {
      float f = (n.f0 + (n.f1 - n.f0) * u) * tune_;
      if (n.vib > 0) f *= 1.0f + n.vib * sinf(TAU_F * 6.0f * sec);
      t.phase += f * inv; if (t.phase >= 1) t.phase -= 1;
      float env = (u < 0.08f ? u / 0.08f : 1.0f) * (u > 0.75f ? (1.0f - u) / 0.25f : 1.0f);
      const float p = TAU_F * t.phase;
      if (n.wave == SINE) s = sinf(p) * env;
      else {   // a round, wet little throat: the overtones swell and fade (a gargle), not a steady buzz
        const float wet = 0.5f + 0.5f * sinf(TAU_F * 23.0f * sec);
        s = (0.62f * sinf(p) + (0.20f + 0.18f * wet) * sinf(2 * p) + 0.14f * wet * sinf(3 * p + 0.5f)) * env * (0.88f + 0.12f * wet);
      }
      break;
    }
    case SQSH: {   // noise through a state-variable band-pass whose centre slides and wobbles
      const float wob = n.vib > 0 ? 0.5f - 0.5f * cosf(TAU_F * n.vib * u) : 1.0f;
      float fc = (n.f0 + (n.f1 - n.f0) * u) * (0.7f + 0.6f * wob) * tune_;
      if (fc > sr_ * 0.22f) fc = sr_ * 0.22f;
      const float k = 2.0f * sinf(PI_F * fc * inv), q = 0.22f;
      const float w = noise();
      t.bl += k * t.bp;
      const float hp = w - t.bl - q * t.bp;
      t.bp += k * hp;
      const float env = (u < 0.12f ? u / 0.12f : 1.0f) * (u > 0.6f ? (1.0f - u) / 0.4f : 1.0f);
      s = t.bp * 0.55f * env * (0.35f + 0.65f * wob);
      if (s > 1.5f) s = 1.5f; else if (s < -1.5f) s = -1.5f;
      break;
    }
    case BUB: {   // one tiny rising chirp after another, each at its own pitch
      if (t.bubPos >= t.bubLen) {
        const float r = 0.5f + 0.5f * noise();
        const float lo = n.f0 + (n.f1 - n.f0) * u;   // the froth drifts from f0 towards f1
        t.bubF = lo * (0.75f + 0.6f * r) * tune_;
        const float per = n.vib > 1 ? 1.0f / n.vib : 0.04f;
        t.bubLen = (uint32_t)(per * (0.6f + 0.8f * (0.5f + 0.5f * noise())) * sr_);
        if (t.bubLen < 8) t.bubLen = 8;
        t.bubPos = 0;
      }
      const float bu = (float)t.bubPos / (float)t.bubLen;
      t.bubPos++;
      t.phase += t.bubF * (1.0f + 0.9f * bu) * inv; if (t.phase >= 1) t.phase -= 1;
      const float env = (u < 0.06f ? u / 0.06f : 1.0f) * (u > 0.7f ? (1.0f - u) / 0.3f : 1.0f);
      s = sinf(TAU_F * t.phase) * sinf(PI_F * bu) * env;
      break;
    }
    case PUFF: {
      const float c = (n.f0 + (n.f1 - n.f0) * u) * pitch_;
      t.lp += (noise() - t.lp) * (0.04f + 0.5f * c) * (REF_SR * inv);
      const float env = (u < 0.1f ? u / 0.1f : 1.0f) * (1.0f - u);
      s = t.lp * 1.6f * env;
      break;
    }
    default: {   // PURR
      t.lp += (noise() - t.lp) * 0.07f * (REF_SR * inv);
      t.phase += n.f0 * 0.4f * pitch_ * inv; if (t.phase >= 1) t.phase -= 1;
      const float chop = 0.3f + 0.7f * (0.5f + 0.5f * sinf(TAU_F * t.phase));
      const float env = (u < 0.1f ? u / 0.1f : 1.0f) * (u > 0.8f ? (1.0f - u) / 0.2f : 1.0f);
      s = (t.lp * 3.0f + 0.5f * sinf(TAU_F * t.phase * 2.5f)) * chop * env;
      break;
    }
  }
  return s * n.amp;
}

float SynthVoice::next() { return run(a_) + run(b_); }

}  // namespace lf
