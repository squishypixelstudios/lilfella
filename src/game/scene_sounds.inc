// Every look's own sounds: its meal, its trip to the box, the YEET sets and the secret looks' voices.
// One list, read twice: platform.h makes an id of each name (SND_<name>), synth.cpp its notes, so the two can't
// fall out of step.
//   X1(name, notes...)          one track
//   X2(name, (notes), (notes))  two tracks played together
//   XP(name, SND_base, pitch)   base's notes, pitched down (the big secret looks sound like the small ones, but bigger)
// Notes (see synth.cpp): Nd drop, Ns sine, Nc coo, Nq squelch, Nb bubbles, Np puff of air, Nm purr, Nr rest.
//   Nd(f0, f1, ms, amp)  Ns/Nc(f0, f1, ms, amp, vibrato)  Nq(f0, f1, ms, amp, wobbles)  Nb(f0, f1, ms, amp, per second)
//   Np(bright0, bright1, ms, amp)  Nm(rate0, rate1, ms, amp)  Nr(ms)
// Meals are E_, trips to the box P_ (in the order of the animation; each cue is in eatfx.cpp / pottyfx.cpp).

// ======================================== Lil Blob ========================================
// meal: the belly swallows the food whole, then gurgles it away
X2(E_BLOB_GULP, (Nq(1100, 420, 120, 0.50f, 1), Nd(640, 260, 110, 0.55f)), (Nr(130), Nd(360, 640, 80, 0.35f)))
X1(E_BLOB_DIGEST, Nb(420, 820, 480, 0.34f, 16), Nd(520, 380, 90, 0.35f))
X2(E_BLOB_YUM, (Nc(760, 940, 100, 0.45f, 0.02f), Nr(40), Nc(900, 1300, 170, 0.45f, 0.03f)), (Nr(190), Nd(1500, 2100, 130, 0.22f)))
// box: hops in, squeezes into the tight fit, pops out
X1(P_BLOB_HOPIN, Nd(380, 900, 140, 0.55f), Nq(900, 500, 90, 0.35f, 1))
X1(P_BLOB_SQUEEZE, Nq(500, 1400, 220, 0.45f, 3), Ns(900, 1250, 120, 0.25f, 0.05f))
X1(P_BLOB_PLOP, Nd(760, 300, 100, 0.65f))
X1(P_BLOB_HOPOUT, Nq(1300, 500, 60, 0.40f, 1), Nd(300, 1100, 170, 0.55f))
X1(P_BLOB_DONE, Nd(1200, 1500, 70, 0.35f), Nc(1000, 1350, 160, 0.35f, 0.02f))

// ======================================== Lil Blub: Blobbert ========================================
// meal: oozes over, soaks the food up... ah... ah... CHOO! charges, soaks it up again, wobbles
X1(E_BBT_SLIDE, Nq(380, 620, 340, 0.45f, 3), Nq(620, 420, 260, 0.40f, 2))
X2(E_BBT_ABSORB, (Nq(700, 260, 420, 0.55f, 4)), (Nr(150), Nb(380, 700, 380, 0.22f, 18)))
X1(E_BBT_AH, Nc(520, 640, 220, 0.40f, 0.03f))
X1(E_BBT_AH2, Nc(640, 920, 260, 0.50f, 0.06f))
X2(E_BBT_CHOO, (Np(1.0f, 0.3f, 180, 0.90f), Nc(900, 380, 200, 0.55f, 0.04f)), (Nq(1700, 500, 140, 0.55f, 1)))
X1(E_BBT_SPLAT, Nd(420, 170, 100, 0.55f), Nr(190), Nd(380, 200, 80, 0.35f))
X1(E_BBT_CHARGE, Nq(300, 900, 420, 0.50f, 6), Nd(460, 760, 110, 0.40f))
X1(E_BBT_GULP, Nd(560, 240, 120, 0.55f), Nd(300, 420, 80, 0.35f))
X1(E_BBT_WOBBLE, Nc(560, 440, 520, 0.45f, 0.16f), Nc(440, 620, 240, 0.35f, 0.08f))
X2(E_BBT_YUM, (Nc(640, 860, 140, 0.50f, 0.03f), Nr(40), Nc(820, 680, 260, 0.50f, 0.12f)), (Nb(800, 1300, 300, 0.14f, 20)))
// box: hops over the wall, flops in, strains, goes, hops out and rolls home
X1(P_BBT_HOP, Nq(500, 900, 90, 0.35f, 1), Nd(320, 760, 190, 0.55f))
X2(P_BBT_FLOP, (Nq(800, 260, 240, 0.65f, 2)), (Nd(280, 150, 170, 0.45f)))
X1(P_BBT_STRAIN, Nc(420, 560, 260, 0.35f, 0.09f), Nq(400, 700, 180, 0.30f, 4))
X1(P_BBT_PLOP, Nd(520, 190, 130, 0.65f), Nq(600, 300, 70, 0.30f, 1))
X1(P_BBT_OUT, Nq(350, 1000, 140, 0.45f, 2), Nd(400, 880, 180, 0.50f))
X2(P_BBT_DONE, (Nc(600, 820, 140, 0.45f, 0.02f), Nc(820, 640, 240, 0.40f, 0.10f)), (Nr(200), Nd(1400, 1900, 120, 0.20f)))

// ======================================== Lil Blub: Mochi ========================================
// meal: squashes flat, slides under, wraps the food up like a daifuku, three gulps, ears pop back
X1(E_MOCHI_SQUASH, Nq(900, 350, 220, 0.50f, 1), Nd(520, 360, 100, 0.35f))
X1(E_MOCHI_TOSS, Nd(500, 1100, 170, 0.50f), Nr(150), Nd(700, 520, 70, 0.35f))
X1(E_MOCHI_WRAP, Nq(400, 1300, 380, 0.45f, 2), Nc(600, 900, 260, 0.30f, 0.02f))
X1(E_MOCHI_PINCH, Nq(1600, 2200, 60, 0.45f, 0), Nr(40), Nd(1100, 1500, 90, 0.45f))
X1(E_MOCHI_GULP, Nd(680, 320, 110, 0.55f), Nq(700, 500, 80, 0.30f, 1))
X2(E_MOCHI_EARS, (Nd(700, 1400, 80, 0.55f), Nr(50), Nd(900, 1800, 100, 0.55f)), (Nq(1800, 2400, 50, 0.30f, 0)))
X1(E_MOCHI_HOP, Nd(440, 880, 140, 0.50f), Nr(180), Nq(700, 400, 70, 0.35f, 1))
X1(E_MOCHI_YUM, Nc(880, 1180, 130, 0.45f, 0.01f), Nr(30), Nc(1180, 1050, 300, 0.45f, 0.03f))
// box: taffy stretch over the box, goes square, snaps back
X1(P_MOCHI_HOP, Nq(700, 1100, 70, 0.40f, 1), Nd(480, 820, 140, 0.50f))
X2(P_MOCHI_STRETCH, (Ns(360, 900, 620, 0.35f, 0.04f)), (Nq(500, 1300, 620, 0.25f, 5)))
X1(P_MOCHI_PLOP, Nd(820, 360, 90, 0.60f), Nq(1100, 700, 70, 0.35f, 1))
X1(P_MOCHI_SNAP, Nq(2000, 700, 70, 0.55f, 0), Nd(900, 260, 220, 0.55f))
X1(P_MOCHI_BOING, Nc(400, 820, 130, 0.50f, 0.03f), Nc(820, 520, 130, 0.45f, 0.14f), Nc(520, 700, 160, 0.35f, 0.14f))
X1(P_MOCHI_DONE, Nd(880, 1180, 80, 0.45f), Nd(1180, 1560, 160, 0.40f))

// ======================================== Lil Blub: Cheeks ========================================
// meal: waddles over, chipmunk nibbling, floats up on full cheeks, GULP, drops
X1(E_CHEEK_WADDLE, Nd(520, 420, 50, 0.40f), Nr(100), Nd(600, 500, 50, 0.40f), Nr(100), Nd(520, 420, 50, 0.40f), Nr(100), Nd(600, 500, 50, 0.40f))
X1(E_CHEEK_NIB, Nq(2400, 2000, 35, 0.60f, 0), Nr(55), Nq(2600, 2200, 35, 0.55f, 0), Nr(55), Nq(2400, 2000, 35, 0.60f, 0), Nr(55), Nq(2700, 2300, 35, 0.55f, 0), Nr(55), Nd(1100, 1400, 50, 0.35f))
X2(E_CHEEK_FLOAT, (Ns(440, 880, 900, 0.30f, 0.05f)), (Np(0.2f, 0.6f, 500, 0.30f)))
X2(E_CHEEK_GULP, (Nd(880, 220, 200, 0.70f)), (Nq(1000, 300, 180, 0.35f, 1)))
X1(E_CHEEK_LAND, Nd(260, 180, 110, 0.60f), Nq(600, 900, 90, 0.35f, 1))
X1(E_CHEEK_YUM, Nc(980, 1200, 80, 0.45f, 0.01f), Nr(30), Nc(980, 1200, 80, 0.45f, 0.01f), Nr(30), Nc(1100, 1500, 180, 0.48f, 0.03f))
// box: puffs up, floats over, goes from up there, lets the air down
X2(P_CHEEK_PUFF, (Np(0.15f, 0.55f, 330, 0.60f), Np(0.3f, 0.7f, 300, 0.55f)), (Ns(500, 700, 300, 0.18f, 0), Ns(700, 960, 300, 0.20f, 0)))
X1(P_CHEEK_FLOAT, Ns(700, 960, 500, 0.30f, 0.06f), Ns(960, 880, 400, 0.22f, 0.06f))
X1(P_CHEEK_PLOP, Nd(960, 300, 140, 0.60f))
X2(P_CHEEK_DEFLATE, (Np(0.9f, 0.2f, 620, 0.60f)), (Ns(1100, 320, 620, 0.25f, 0.12f)))
X1(P_CHEEK_LAND, Nd(300, 220, 90, 0.55f), Nr(50), Nd(380, 300, 70, 0.35f))
X1(P_CHEEK_DONE, Nd(1000, 1400, 60, 0.45f), Nr(20), Nd(1200, 1700, 60, 0.45f), Nr(20), Nd(1500, 2000, 130, 0.40f))

// ======================================== Lil Blunkus: Bean ========================================
// meal: hops over, swallows it whole, it rattles about inside, three wild hops, a little pop
X1(E_BEAN_SWALLOW, Nd(520, 900, 80, 0.45f), Nr(240), Nq(1200, 500, 90, 0.45f, 1), Nd(700, 180, 220, 0.65f))
X1(E_BEAN_RATTLE, Nd(1300, 1100, 40, 0.45f), Nr(30), Nd(900, 760, 40, 0.45f), Nr(20), Nd(1500, 1250, 40, 0.40f), Nr(40), Nd(1000, 850, 40, 0.40f))
X1(E_BEAN_HOP, Nd(360, 780, 160, 0.55f), Nd(1200, 1000, 40, 0.30f), Nr(30), Nd(850, 700, 40, 0.30f))
X1(E_BEAN_LAND, Nd(280, 160, 90, 0.60f), Nd(1400, 1200, 40, 0.30f), Nr(20), Nd(950, 800, 40, 0.28f))
X2(E_BEAN_POP, (Nd(600, 1700, 70, 0.60f)), (Nq(2200, 1200, 110, 0.35f, 1)))
X1(E_BEAN_YUM, Nc(560, 720, 90, 0.48f, 0.01f), Nr(30), Nc(700, 900, 90, 0.48f, 0.01f), Nr(30), Nc(880, 1140, 180, 0.50f, 0.03f))
// box: wild leaps over it, bonking off the walls
X1(P_BEAN_WINDUP, Nq(300, 900, 180, 0.40f, 4), Nd(420, 560, 70, 0.40f))
X1(P_BEAN_LEAP, Ns(380, 1100, 190, 0.40f, 0.03f), Nd(1300, 1100, 40, 0.25f))
X1(P_BEAN_PLOP, Nd(580, 240, 100, 0.60f), Nr(30), Nd(820, 700, 40, 0.30f))
X2(P_BEAN_BONK, (Nd(240, 130, 110, 0.70f)), (Nd(1600, 1300, 40, 0.35f), Nr(30), Nd(1100, 900, 40, 0.30f)))
X1(P_BEAN_LAND, Nd(340, 260, 70, 0.55f), Nr(60), Nd(400, 320, 60, 0.35f), Nr(60), Nd(440, 380, 50, 0.22f))
X1(P_BEAN_DONE, Ns(700, 1400, 130, 0.35f, 0), Nd(1600, 2100, 140, 0.35f))

// ======================================== Lil Blunkus: Bun ========================================
// meal: unpinches, flips over onto the food, stuffs itself, pinches shut, chews with puffs of steam
X1(E_BUN_OPEN, Nq(500, 900, 130, 0.45f, 1), Nr(40), Nq(700, 1300, 150, 0.45f, 2))
X1(E_BUN_FLIP, Np(0.15f, 0.7f, 260, 0.55f), Nd(420, 700, 90, 0.35f))
X2(E_BUN_WHUMP, (Nd(200, 110, 180, 0.75f)), (Np(0.3f, 0.1f, 200, 0.45f), Nq(350, 600, 260, 0.30f, 5)))
X1(E_BUN_PINCH, Nq(1400, 1900, 50, 0.45f, 0), Nr(40), Nd(760, 1100, 100, 0.45f))
X2(E_BUN_CHEW, (Nq(480, 300, 130, 0.60f, 1), Nd(330, 250, 80, 0.40f)), (Nr(140), Np(0.5f, 0.2f, 230, 0.35f)))
X2(E_BUN_WHISTLE, (Ns(980, 1320, 260, 0.30f, 0.02f), Ns(1320, 1240, 220, 0.22f, 0.04f)), (Np(0.7f, 0.4f, 420, 0.22f)))
X1(E_BUN_YUM, Nc(520, 640, 150, 0.50f, 0.01f), Nc(640, 540, 140, 0.45f, 0.01f), Nc(540, 760, 180, 0.45f, 0.02f))
// box: tumbles over, lands upside down on it, goes, tumbles back
X1(P_BUN_TUMBLE, Nd(300, 230, 80, 0.55f), Nr(130), Nd(340, 260, 80, 0.50f), Np(0.3f, 0.15f, 120, 0.30f))
X2(P_BUN_FLUMP, (Nd(230, 120, 160, 0.70f)), (Np(0.5f, 0.15f, 300, 0.50f)))
X1(P_BUN_PLOP, Nd(440, 220, 110, 0.60f), Np(0.4f, 0.2f, 110, 0.30f))
X1(P_BUN_UP, Np(0.2f, 0.6f, 160, 0.45f), Nd(360, 620, 130, 0.50f))
X2(P_BUN_DONE, (Nc(580, 720, 130, 0.42f, 0.01f), Nc(720, 620, 200, 0.40f, 0.02f)), (Np(0.3f, 0.5f, 300, 0.20f)))

// ======================================== Lil Blunkus: Neti ========================================
// meal: the lid hops, the food drops in the pot, simmer, rattle, whistle, one big blast
X1(E_NETI_LID, Nd(1500, 1800, 55, 0.45f), Nr(30), Nd(1700, 2000, 45, 0.30f))
X1(E_NETI_PLUNK, Np(0.3f, 0.6f, 100, 0.25f), Nr(550), Nd(900, 320, 130, 0.65f), Nb(500, 800, 160, 0.28f, 24))
X1(E_NETI_SIMMER, Nb(340, 620, 500, 0.30f, 14), Nb(500, 900, 450, 0.34f, 26))
X1(E_NETI_RATTLE, Nd(1600, 1500, 35, 0.40f), Nr(35), Nd(1400, 1300, 35, 0.40f), Nr(35), Nd(1700, 1600, 35, 0.42f), Nr(35), Nd(1500, 1400, 35, 0.42f), Nr(35), Nd(1800, 1700, 35, 0.45f))
X2(E_NETI_WHISTLE, (Ns(760, 1180, 500, 0.32f, 0.01f), Ns(1180, 1320, 450, 0.38f, 0.03f)), (Np(0.3f, 0.8f, 900, 0.22f)))
X2(E_NETI_BLAST, (Ns(1400, 1560, 180, 0.42f, 0.04f), Ns(1560, 700, 300, 0.30f, 0.02f)), (Np(1.0f, 0.3f, 520, 0.75f)))
X1(E_NETI_YUM, Ns(660, 660, 110, 0.35f, 0), Nr(30), Ns(830, 830, 110, 0.35f, 0), Nr(30), Ns(990, 1040, 240, 0.38f, 0.02f))
// box: tips over like a pot and pours them out of the spout
X2(P_NETI_TIP, (Ns(420, 640, 420, 0.28f, 0.03f)), (Nb(600, 1000, 560, 0.24f, 20)))
X1(P_NETI_LID, Nd(1600, 1500, 35, 0.40f), Nr(30), Nd(1350, 1250, 35, 0.38f), Nr(30), Nd(1700, 1600, 35, 0.35f))
X1(P_NETI_PLOP, Nb(700, 1100, 110, 0.35f, 30), Nd(640, 260, 110, 0.60f))
X2(P_NETI_RIGHT, (Ns(900, 560, 380, 0.30f, 0.02f)), (Np(0.5f, 0.15f, 380, 0.28f)))
X1(P_NETI_DONE, Ns(880, 1175, 90, 0.35f, 0), Ns(1175, 1175, 220, 0.35f, 0.03f))

// ======================================== Lil Blunkus: Sprout ========================================
// meal: hops over, the food fizzles up the stem, the stem shoots up, a flower blooms and drops its petals
X1(E_SPROUT_HOPS, Nd(420, 640, 80, 0.45f), Nr(290), Nd(470, 720, 80, 0.45f), Nr(290), Nd(520, 800, 80, 0.45f))
X1(E_SPROUT_SIP, Nq(800, 1700, 180, 0.45f, 3), Nb(700, 1500, 180, 0.28f, 34))
X1(E_SPROUT_GROW, Ns(300, 900, 750, 0.34f, 0.03f), Nq(900, 1400, 80, 0.25f, 0))
X2(E_SPROUT_BLOOM, (Nd(700, 1400, 90, 0.50f), Nc(1050, 1320, 260, 0.40f, 0.03f)), (Nr(90), Nb(1400, 2400, 500, 0.18f, 22)))
X1(E_SPROUT_PETALS, Nd(2000, 1500, 70, 0.40f), Nr(90), Nd(1700, 1300, 70, 0.35f), Nr(110), Nd(1500, 1100, 80, 0.30f), Nr(130), Nd(1300, 950, 90, 0.25f))
X1(E_SPROUT_YUM, Nc(660, 990, 180, 0.45f, 0.02f), Nr(30), Nc(880, 1320, 220, 0.45f, 0.03f))
// box: spins the leaf like a helicopter, hovers, flies home
X2(P_SPROUT_SPIN, (Np(0.2f, 0.5f, 80, 0.55f), Nr(60), Np(0.3f, 0.6f, 70, 0.55f), Nr(45), Np(0.35f, 0.65f, 60, 0.55f), Nr(30), Np(0.4f, 0.7f, 50, 0.55f), Nr(20), Np(0.4f, 0.7f, 50, 0.55f)), (Ns(200, 520, 450, 0.18f, 0)))
X2(P_SPROUT_LIFT, (Ns(420, 760, 700, 0.28f, 0.06f)), (Np(0.5f, 0.6f, 60, 0.45f), Nr(30), Np(0.5f, 0.6f, 60, 0.45f), Nr(30), Np(0.5f, 0.6f, 60, 0.45f), Nr(30), Np(0.5f, 0.6f, 60, 0.45f), Nr(30), Np(0.5f, 0.6f, 60, 0.45f), Nr(30), Np(0.5f, 0.6f, 60, 0.45f)))
X1(P_SPROUT_PLOP, Nd(700, 220, 150, 0.60f), Nq(1400, 1800, 50, 0.25f, 0))
X2(P_SPROUT_HOME, (Ns(760, 440, 700, 0.28f, 0.06f)), (Np(0.5f, 0.4f, 70, 0.40f), Nr(45), Np(0.45f, 0.35f, 70, 0.38f), Nr(60), Np(0.4f, 0.3f, 70, 0.34f), Nr(80), Np(0.35f, 0.2f, 70, 0.28f)))
X1(P_SPROUT_LAND, Nd(420, 280, 80, 0.50f), Nq(900, 600, 90, 0.30f, 1))
X1(P_SPROUT_DONE, Nd(1320, 1650, 80, 0.38f), Nb(1500, 2400, 250, 0.28f, 24))

// ======================================== Lil Blunkus: Slosh ========================================
// meal: rolls over, slurps it up as a stream, happy sloshing, chases the drop that flew out
X2(E_SLOSH_ROLL, (Nq(300, 650, 280, 0.55f, 2), Nq(650, 350, 260, 0.45f, 2)), (Nb(240, 420, 500, 0.22f, 12)))
X1(E_SLOSH_SLURP, Nq(700, 1900, 340, 0.50f, 5))
X1(E_SLOSH_GLUG, Nd(300, 520, 90, 0.60f), Nd(220, 340, 90, 0.40f))
X2(E_SLOSH_SWISH, (Nq(350, 800, 450, 0.55f, 2), Nq(800, 300, 450, 0.50f, 2)), (Nr(200), Nd(420, 600, 90, 0.30f), Nr(360), Nd(380, 540, 90, 0.30f)))
X1(E_SLOSH_DRIP, Nd(1100, 2100, 70, 0.55f), Nr(40), Nd(800, 1300, 60, 0.25f))
X1(E_SLOSH_YUM, Nc(380, 520, 180, 0.50f, 0.10f), Nc(520, 400, 160, 0.48f, 0.14f), Nb(400, 700, 180, 0.25f, 18))
// box: up on the rim like a lava lamp, the lump sinks slowly through and out
X2(P_SLOSH_UP, (Nd(340, 620, 180, 0.50f)), (Nr(120), Nq(600, 300, 280, 0.40f, 2)))
X2(P_SLOSH_SINK, (Ns(520, 190, 850, 0.30f, 0.07f)), (Nb(220, 380, 850, 0.22f, 7)))
X1(P_SLOSH_PLOP, Nd(380, 150, 180, 0.70f), Nb(260, 440, 150, 0.25f, 16))
X2(P_SLOSH_OFF, (Nd(500, 300, 150, 0.50f)), (Nr(100), Nq(350, 700, 260, 0.45f, 2)))
X1(P_SLOSH_DONE, Nd(520, 780, 110, 0.45f), Nd(690, 1040, 110, 0.42f), Nc(880, 1000, 220, 0.35f, 0.12f))

// ======================================== Lil Blunkus: Wobbles ========================================
// meal: an accordion: stretches up, arches over, clamps the food, it travels the whole U, boings back
X2(E_WOB_STRETCH, (Ns(220, 440, 750, 0.32f, 0.02f)), (Ns(277, 554, 750, 0.20f, 0.02f)))
X2(E_WOB_ARCH, (Ns(440, 660, 350, 0.30f, 0.05f), Ns(660, 330, 750, 0.30f, 0.03f)), (Ns(554, 830, 350, 0.18f, 0.05f), Ns(830, 415, 750, 0.18f, 0.03f)))
X2(E_WOB_CHOMP, (Nq(1200, 400, 90, 0.65f, 1), Nd(380, 220, 90, 0.45f)), (Ns(330, 330, 160, 0.20f, 0)))
X1(E_WOB_TRAVEL, Nd(880, 760, 90, 0.40f), Nr(90), Nd(740, 640, 90, 0.40f), Nr(90), Nd(620, 540, 90, 0.40f), Nr(90), Nd(520, 450, 90, 0.40f), Nr(90), Nd(430, 370, 110, 0.40f))
X1(E_WOB_FIZZ, Nb(1100, 2200, 650, 0.30f, 28))
X2(E_WOB_BOING, (Ns(330, 660, 180, 0.32f, 0.20f), Ns(660, 440, 220, 0.30f, 0.16f), Ns(440, 550, 260, 0.22f, 0.08f)), (Ns(415, 830, 180, 0.18f, 0.20f), Ns(830, 554, 220, 0.16f, 0.16f)))
X2(E_WOB_YUM, (Ns(523, 523, 120, 0.30f, 0.01f), Nr(30), Ns(784, 784, 320, 0.32f, 0.03f)), (Ns(659, 659, 120, 0.20f, 0.01f), Nr(30), Ns(988, 988, 320, 0.20f, 0.03f)))
// box: two wheezes, springs over with the bellows out, pumps as he goes, springs back
X2(P_WOB_WHEEZE, (Ns(300, 390, 270, 0.30f, 0.02f), Nr(40), Ns(390, 300, 270, 0.30f, 0.02f)), (Np(0.2f, 0.4f, 270, 0.30f), Nr(40), Np(0.4f, 0.2f, 270, 0.30f)))
X2(P_WOB_SPRING, (Ns(300, 780, 480, 0.30f, 0.04f)), (Ns(380, 980, 480, 0.18f, 0.04f)))
X2(P_WOB_PLOP, (Nd(600, 250, 100, 0.55f)), (Ns(415, 280, 180, 0.22f, 0.02f)))
X2(P_WOB_BACK, (Ns(780, 300, 500, 0.30f, 0.04f)), (Ns(980, 380, 500, 0.18f, 0.04f)))
X1(P_WOB_LAND, Ns(330, 220, 130, 0.35f, 0.20f), Ns(220, 280, 220, 0.30f, 0.14f))
X2(P_WOB_DONE, (Ns(587, 587, 100, 0.30f, 0), Ns(740, 740, 100, 0.30f, 0), Ns(880, 880, 300, 0.30f, 0.04f)), (Ns(740, 740, 100, 0.18f, 0), Ns(880, 880, 100, 0.18f, 0), Ns(1109, 1109, 300, 0.18f, 0.04f)))

// ======================================== Lil Blunkus: Mallow ========================================
// meal: sits on the food and toasts by a tiny campfire till it melts
X1(E_MALLOW_HOP, Nd(380, 620, 210, 0.45f), Np(0.3f, 0.15f, 120, 0.30f))
X1(E_MALLOW_SIT, Nq(550, 280, 200, 0.55f, 1))
X2(E_MALLOW_FIRE, (Np(0.2f, 0.7f, 250, 0.55f), Np(0.45f, 0.35f, 500, 0.30f)), (Nr(280), Nd(1900, 1500, 25, 0.35f), Nr(110), Nd(2300, 1800, 20, 0.30f), Nr(160), Nd(1700, 1300, 25, 0.30f)))
X2(E_MALLOW_MELT, (Ns(640, 440, 520, 0.28f, 0.03f)), (Nr(120), Nd(900, 500, 90, 0.35f), Nr(150), Nd(780, 420, 100, 0.32f), Nd(1900, 1500, 25, 0.25f)))
X1(E_MALLOW_HISS, Np(1.0f, 0.6f, 650, 0.45f))
X1(E_MALLOW_SLUMP, Nq(700, 220, 320, 0.55f, 2), Nd(240, 160, 130, 0.40f))
X1(E_MALLOW_PLUMP, Ns(360, 720, 620, 0.28f, 0.05f), Nd(900, 1200, 80, 0.40f))
X1(E_MALLOW_YUM, Nc(600, 700, 200, 0.45f, 0.02f), Nc(700, 500, 380, 0.45f, 0.05f))
// box: skewered on a toasting stick (EEK), swung over, put back
X1(P_MALLOW_EEK, Nq(1800, 1200, 50, 0.45f, 0), Nc(900, 1600, 110, 0.55f, 0.02f), Nc(1600, 1350, 220, 0.50f, 0.12f))
X1(P_MALLOW_LIFT, Np(0.2f, 0.6f, 200, 0.35f), Nc(900, 1150, 350, 0.30f, 0.10f))
X1(P_MALLOW_PLOP, Nd(540, 260, 120, 0.55f), Nq(500, 250, 120, 0.35f, 1))
X1(P_MALLOW_BACK, Np(0.6f, 0.2f, 250, 0.35f), Nc(1050, 700, 420, 0.30f, 0.10f))
X1(P_MALLOW_DOWN, Nq(600, 250, 190, 0.60f, 1), Nd(280, 200, 100, 0.40f))
X1(P_MALLOW_DONE, Nc(700, 560, 180, 0.40f, 0.02f), Nr(60), Nc(620, 930, 260, 0.40f, 0.03f))

// ======================================== Lil Blunkus: Toasty ========================================
// meal: hops over, the crust pops up like a toaster, the fish slides in, crust down: a sandwich, crunch crunch
X1(E_TOAST_HOPS, Nd(700, 560, 45, 0.45f), Nr(175), Nd(760, 610, 45, 0.45f), Nr(175), Nd(700, 560, 45, 0.45f), Nr(175), Nd(760, 610, 45, 0.45f), Nr(175), Nd(820, 660, 45, 0.45f))
X2(E_TOAST_POP, (Nq(2200, 2400, 30, 0.45f, 0), Nr(30), Nd(330, 900, 120, 0.50f)), (Nr(60), Ns(2093, 2093, 360, 0.20f, 0.01f)))
X1(E_TOAST_FISH, Nd(520, 1000, 180, 0.45f), Nr(90), Nq(900, 600, 90, 0.35f, 1))
X2(E_TOAST_SHAKE, (Nq(2600, 1800, 55, 0.50f, 0), Nr(30), Nq(2400, 1700, 55, 0.50f, 0), Nr(30), Nq(2600, 1800, 55, 0.50f, 0), Nr(30), Nq(2400, 1700, 55, 0.45f, 0)), (Np(1.0f, 0.7f, 340, 0.20f)))
X1(E_TOAST_LID, Nq(1500, 700, 60, 0.50f, 0), Nd(300, 210, 120, 0.55f))
X1(E_TOAST_CRUNCH, Nq(2500, 900, 45, 0.70f, 0), Nr(25), Nq(1800, 700, 55, 0.60f, 0), Nr(30), Nd(280, 220, 60, 0.35f))
X1(E_TOAST_YUM, Nc(520, 520, 90, 0.48f, 0), Nr(40), Nc(660, 880, 220, 0.50f, 0.02f), Nd(2093, 2093, 120, 0.20f))
// box: each one pops up out of the top (DING!) and sails into the box
X2(P_TOAST_POP, (Nq(2200, 2400, 30, 0.50f, 0), Nd(360, 1050, 130, 0.55f)), (Nr(40), Ns(1760, 1760, 420, 0.22f, 0.01f)))
X1(P_TOAST_PLOP, Nd(480, 210, 90, 0.60f), Nq(2000, 1200, 50, 0.30f, 0))
X2(P_TOAST_DONE, (Nd(1760, 1760, 80, 0.35f), Nr(40), Nd(2093, 2093, 300, 0.40f)), (Nr(120), Ns(2637, 2637, 260, 0.12f, 0.02f)))

// ======================================== Lil Fella: Dapper ========================================
// meal: fine dining with a knife and fork, two polite bites, a dab of the napkin
X1(E_DAP_CUTLERY, Nd(2300, 2300, 90, 0.35f), Nr(70), Nd(2750, 2750, 140, 0.30f))
X1(E_DAP_CUT, Nq(1900, 2500, 110, 0.35f, 0), Nq(2500, 1700, 110, 0.32f, 0), Nq(1900, 2500, 110, 0.35f, 0), Nq(2500, 1700, 110, 0.32f, 0), Nq(1900, 2500, 110, 0.35f, 0), Nq(2500, 1700, 110, 0.32f, 0), Nq(1900, 2500, 110, 0.35f, 0), Nq(2500, 1700, 110, 0.30f, 0))
X2(E_DAP_BITE, (Nq(700, 450, 70, 0.50f, 1), Nr(60), Nc(392, 440, 220, 0.42f, 0.01f)), (Nd(2600, 2600, 80, 0.20f)))
X1(E_DAP_DAB, Np(0.5f, 0.3f, 100, 0.40f), Nr(110), Np(0.55f, 0.3f, 100, 0.40f), Nr(110), Np(0.5f, 0.2f, 140, 0.35f))
X1(E_DAP_YUM, Nc(392, 392, 110, 0.45f, 0), Nr(30), Nc(494, 494, 110, 0.45f, 0), Nr(30), Nc(587, 570, 320, 0.48f, 0.02f))
// box: a seat, a magazine, a proper flush, and washes his hands
X1(P_DAP_SIT, Nd(260, 180, 130, 0.55f), Nc(330, 294, 180, 0.30f, 0.01f))
X1(P_DAP_OPEN, Np(0.6f, 0.9f, 90, 0.35f), Nr(30), Np(0.9f, 0.5f, 140, 0.30f))
X1(P_DAP_PAGE, Np(0.4f, 1.0f, 140, 0.45f), Nq(2600, 2200, 40, 0.25f, 0))
X1(P_DAP_PLOP, Nd(400, 230, 120, 0.60f), Nr(60), Nc(349, 330, 130, 0.22f, 0.01f))
X1(P_DAP_OFF, Nd(330, 520, 100, 0.45f), Nr(110), Nd(250, 200, 70, 0.40f))
X1(P_DAP_LEVER, Nq(1600, 900, 50, 0.45f, 0), Nd(520, 400, 80, 0.50f), Nr(20), Nd(780, 700, 60, 0.35f))
X2(P_DAP_FLUSH, (Np(0.9f, 0.4f, 500, 0.65f), Np(0.4f, 0.15f, 600, 0.55f)), (Ns(520, 190, 1100, 0.22f, 0.12f)))
X1(P_DAP_GURGLE, Nb(220, 480, 300, 0.40f, 12), Nd(260, 150, 130, 0.40f))
X1(P_DAP_HOP, Nd(380, 640, 110, 0.45f), Nr(150), Nd(280, 210, 80, 0.45f))
X2(P_DAP_WASH, (Np(0.8f, 0.8f, 700, 0.30f)), (Nb(900, 1700, 700, 0.20f, 24)))
X2(P_DAP_DONE, (Nc(440, 440, 100, 0.42f, 0), Nr(20), Nc(554, 554, 100, 0.42f, 0), Nr(20), Nc(659, 690, 280, 0.45f, 0.02f)), (Nr(260), Nd(2637, 2637, 180, 0.18f)))

// ======================================== Lil Fella: Loaf ========================================
// meal: butt wiggle, pounce, sploot on the food; a lump travels down the loaf; rises like bread
X1(E_LOAF_WIGGLE, Nq(600, 850, 70, 0.45f, 0), Nr(85), Nq(850, 600, 70, 0.45f, 0), Nr(85), Nq(600, 850, 70, 0.45f, 0), Nr(85), Nq(850, 600, 70, 0.45f, 0), Nr(85), Nq(600, 850, 70, 0.45f, 0))
X2(E_LOAF_POUNCE, (Nc(330, 660, 260, 0.45f, 0.03f)), (Np(0.15f, 0.6f, 350, 0.30f)))
X2(E_LOAF_SPLOOT, (Nd(210, 110, 220, 0.75f)), (Nq(500, 200, 300, 0.45f, 2)))
X1(E_LOAF_LUMP, Nq(260, 420, 500, 0.40f, 4), Nq(420, 620, 500, 0.40f, 4), Nd(420, 200, 200, 0.55f))
X2(E_LOAF_RISE, (Ns(196, 392, 900, 0.34f, 0.01f)), (Nb(300, 700, 900, 0.16f, 9)))
X1(E_LOAF_SLUMP, Np(0.35f, 0.1f, 300, 0.45f), Nc(360, 260, 200, 0.30f, 0.02f))
X1(E_LOAF_YUM, Nc(262, 392, 240, 0.52f, 0.02f), Nc(392, 330, 200, 0.45f, 0.03f), Nm(70, 70, 260, 0.40f))
// box: stretches the long loaf up and over the wall of the box
X2(P_LOAF_STRETCH, (Ns(220, 440, 500, 0.28f, 0.02f), Ns(440, 520, 400, 0.22f, 0.04f)), (Nq(300, 900, 900, 0.30f, 7)))
X1(P_LOAF_PLOP, Nd(340, 160, 150, 0.70f), Nq(400, 250, 80, 0.30f, 1))
X1(P_LOAF_RETRACT, Nq(900, 300, 500, 0.35f, 4), Ns(480, 230, 260, 0.28f, 0.03f), Nd(260, 190, 90, 0.45f))
X1(P_LOAF_DONE, Nc(300, 340, 160, 0.40f, 0.02f), Nc(340, 500, 240, 0.42f, 0.02f), Nm(75, 75, 200, 0.35f))

// ======================================== Lil Fella: Puddles ========================================
// meal: flows flat over the food, three glugs with bubbles, bunches into a dome, burps, slumps
X1(E_PUDDLE_FLOW, Nq(600, 260, 560, 0.45f, 4), Nq(320, 480, 560, 0.40f, 5))
X2(E_PUDDLE_GLUG, (Nd(280, 480, 110, 0.60f), Nd(200, 340, 120, 0.50f)), (Nb(300, 600, 340, 0.22f, 16)))
X1(E_PUDDLE_BUNCH, Nq(240, 700, 600, 0.45f, 3))
X1(E_PUDDLE_BURP, Nd(220, 520, 130, 0.60f), Nc(330, 220, 200, 0.45f, 0.14f), Nd(700, 1200, 70, 0.30f))
X2(E_PUDDLE_SLUMP, (Nq(700, 300, 240, 0.50f, 2), Nq(400, 300, 280, 0.30f, 3)), (Nd(320, 200, 130, 0.40f)))
X1(E_PUDDLE_YUM, Nc(300, 420, 200, 0.50f, 0.08f), Nc(420, 300, 240, 0.48f, 0.12f), Nb(350, 600, 220, 0.24f, 14))
// box: pours up and over the wall, goes, pours back out
X2(P_PUDDLE_POUR, (Nq(350, 900, 500, 0.45f, 5), Nq(900, 300, 700, 0.45f, 6)), (Nr(350), Nb(250, 450, 800, 0.20f, 14)))
X1(P_PUDDLE_SETTLE, Nb(200, 400, 500, 0.35f, 9), Nd(260, 180, 130, 0.40f))
X1(P_PUDDLE_PLOP, Nd(300, 120, 200, 0.70f), Nb(220, 380, 120, 0.25f, 18))
X2(P_PUDDLE_UNPOUR, (Nq(300, 900, 700, 0.45f, 6), Nq(900, 350, 600, 0.45f, 5)), (Nb(250, 450, 700, 0.20f, 14)))
X1(P_PUDDLE_LAND, Nq(800, 250, 260, 0.60f, 1), Nd(240, 140, 130, 0.45f))
X1(P_PUDDLE_DONE, Nd(400, 620, 100, 0.45f), Nd(500, 780, 100, 0.45f), Nc(620, 700, 260, 0.40f, 0.12f))

// ======================================== Lil Fella: Jelly ========================================
// meal: hops over, belly-flops on it, springs up with it inside, fizzles it away, bubble burp
X1(E_JELLY_HOP, Ns(440, 700, 130, 0.35f, 0.18f), Nd(380, 300, 70, 0.35f))
X2(E_JELLY_LEAP, (Ns(350, 980, 500, 0.32f, 0.08f)), (Np(0.2f, 0.7f, 400, 0.22f)))
X2(E_JELLY_FLOP, (Nq(900, 280, 240, 0.70f, 2)), (Nd(260, 140, 180, 0.50f)))
X1(E_JELLY_WIBBLE, Ns(400, 620, 260, 0.34f, 0.24f), Ns(620, 420, 260, 0.30f, 0.20f), Ns(420, 520, 300, 0.22f, 0.14f))
X1(E_JELLY_FIZZ, Nb(600, 1900, 750, 0.30f, 16), Nb(1200, 2400, 600, 0.22f, 30))
X1(E_JELLY_BURP, Nd(300, 700, 130, 0.60f), Nd(900, 1600, 80, 0.40f), Nr(60), Nd(1500, 2400, 70, 0.30f))
X1(E_JELLY_YUM, Ns(600, 900, 190, 0.35f, 0.20f), Ns(900, 750, 300, 0.32f, 0.22f))
// box: swims up in pulses, lets go from the frills, drifts down
X2(P_JELLY_PULSE, (Np(0.1f, 0.55f, 160, 0.55f), Np(0.55f, 0.15f, 220, 0.30f)), (Ns(300, 480, 160, 0.20f, 0.10f), Ns(480, 360, 220, 0.12f, 0.10f)))
X1(P_JELLY_PLOP, Nd(900, 450, 90, 0.55f), Ns(450, 380, 140, 0.25f, 0.24f))
X1(P_JELLY_LAND, Nq(600, 350, 120, 0.45f, 1), Ns(380, 440, 320, 0.28f, 0.22f))
X1(P_JELLY_DONE, Nd(800, 1600, 70, 0.45f), Nr(50), Nd(1100, 2200, 70, 0.40f), Nr(50), Nd(1400, 2600, 110, 0.35f))

// ======================================== Lil Fella: SpikyBoi ========================================
// meal: the cactus boings out, spears the fish, reels it into the pot, the pot munches and burps
X1(E_SPIKY_BOING, Ns(200, 720, 160, 0.42f, 0.22f), Ns(720, 560, 260, 0.30f, 0.16f))
X2(E_SPIKY_THUNK, (Nd(300, 130, 90, 0.75f), Nr(50), Nd(520, 430, 60, 0.30f), Nr(40), Nd(520, 450, 60, 0.20f)), (Nq(2600, 1200, 50, 0.45f, 0)))
X1(E_SPIKY_REEL, Ns(720, 260, 620, 0.30f, 0.20f))
X1(E_SPIKY_SPLOSH, Nq(1200, 400, 130, 0.50f, 1), Nd(240, 420, 130, 0.50f))
X1(E_SPIKY_CLACK, Nd(1300, 1000, 45, 0.55f), Nr(40), Nd(560, 480, 80, 0.45f), Ns(440, 440, 180, 0.18f, 0.20f))
X1(E_SPIKY_MUNCH, Nd(700, 500, 55, 0.55f), Nq(1100, 500, 90, 0.45f, 1), Nr(40), Nd(850, 650, 45, 0.30f))
X2(E_SPIKY_BURP, (Nd(200, 480, 160, 0.65f), Nc(300, 210, 220, 0.40f, 0.10f)), (Ns(160, 250, 300, 0.20f, 0.05f)))
X1(E_SPIKY_YUM, Ns(500, 750, 140, 0.35f, 0.20f), Ns(750, 750, 120, 0.30f, 0.20f), Nd(1200, 1000, 50, 0.35f), Nr(40), Nd(1500, 1250, 60, 0.35f))
// box: throws the cactus at the ceiling, sits the pot on the box, takes it back, catches the cactus
X1(P_SPIKY_THROW, Ns(220, 900, 300, 0.40f, 0.14f))
X2(P_SPIKY_STICK, (Nd(340, 140, 100, 0.70f), Ns(520, 500, 500, 0.24f, 0.22f)), (Nq(2400, 900, 80, 0.45f, 0)))
X1(P_SPIKY_HOP, Nd(320, 560, 100, 0.45f), Ns(480, 700, 200, 0.22f, 0.04f))
X1(P_SPIKY_POTON, Nd(620, 420, 80, 0.60f), Nr(40), Nd(800, 640, 60, 0.35f), Nr(30), Nd(900, 780, 50, 0.20f))
X1(P_SPIKY_PLOP, Nd(440, 250, 130, 0.60f), Ns(250, 240, 180, 0.22f, 0.01f))
X1(P_SPIKY_POTOFF, Nd(520, 820, 100, 0.50f), Ns(700, 420, 240, 0.22f, 0.04f))
X2(P_SPIKY_CATCH, (Ns(800, 260, 220, 0.38f, 0.18f), Ns(260, 420, 340, 0.30f, 0.16f)), (Nd(220, 160, 110, 0.55f)))
X1(P_SPIKY_DONE, Ns(660, 660, 80, 0.32f, 0.20f), Nr(30), Ns(990, 990, 260, 0.32f, 0.20f))

// ======================================== Lil Fella: Puff ========================================
// meal: a vacuum inhale, puffs up like a balloon, hiccup, leaks air and drifts down
X2(E_PUFF_SUCK, (Np(0.1f, 0.5f, 800, 0.55f), Np(0.5f, 1.0f, 800, 0.65f)), (Ns(150, 300, 800, 0.14f, 0), Ns(300, 620, 800, 0.20f, 0.02f)))
X1(E_PUFF_GULP, Nd(600, 160, 190, 0.70f), Ns(200, 320, 150, 0.30f, 0))
X1(E_PUFF_HIC, Nd(500, 1100, 70, 0.60f), Nr(90), Nd(560, 1250, 70, 0.55f), Nr(90), Nd(620, 1400, 70, 0.50f))
X2(E_PUFF_LEAK, (Ns(980, 640, 800, 0.22f, 0.10f), Ns(640, 360, 800, 0.20f, 0.14f)), (Np(0.8f, 0.5f, 800, 0.35f), Np(0.5f, 0.15f, 800, 0.30f)))
X1(E_PUFF_LAND, Nd(240, 180, 120, 0.55f), Np(0.3f, 0.1f, 200, 0.35f))
X1(E_PUFF_YUM, Nc(300, 450, 200, 0.50f, 0.01f), Nr(40), Np(0.5f, 0.2f, 100, 0.40f), Nc(500, 600, 180, 0.45f, 0.02f))
// box: a let-go balloon zipping round the room, lands tiny, puffs back up
X2(P_PUFF_LETGO, (Np(0.9f, 0.6f, 450, 0.55f)), (Ns(500, 1100, 180, 0.28f, 0.14f), Ns(1100, 800, 270, 0.28f, 0.18f)))
X2(P_PUFF_ZIP, (Ns(900, 1400, 180, 0.28f, 0.16f), Ns(1400, 700, 220, 0.25f, 0.20f)), (Np(0.7f, 0.9f, 180, 0.35f), Np(0.9f, 0.5f, 220, 0.30f)))
X1(P_PUFF_LAND, Nd(560, 340, 70, 0.55f), Nr(50), Np(0.4f, 0.1f, 140, 0.35f))
X1(P_PUFF_PLOP, Nd(1100, 520, 90, 0.55f))
X2(P_PUFF_INFLATE, (Np(0.1f, 0.6f, 350, 0.60f), Nd(300, 620, 100, 0.50f)), (Ns(220, 440, 350, 0.20f, 0)))
X1(P_PUFF_DONE, Nc(350, 520, 150, 0.45f, 0.02f), Nc(520, 780, 130, 0.45f, 0.02f), Nd(1200, 1800, 120, 0.30f))

// ======================================== Lil Fella: Marshy ========================================
// meal: pinball: off the head, off the wall, into the open mouth, squishy chews
X1(E_MARSHY_BONK, Nd(280, 500, 120, 0.60f), Nq(500, 300, 90, 0.40f, 1))
X1(E_MARSHY_WALL, Nd(1760, 1760, 160, 0.45f))
X1(E_MARSHY_IN, Nd(900, 260, 110, 0.60f), Nd(1320, 1980, 90, 0.30f))
X1(E_MARSHY_CHEW, Nq(380, 620, 170, 0.60f, 1), Nq(620, 350, 150, 0.45f, 1))
X1(E_MARSHY_YUM, Nc(700, 880, 120, 0.45f, 0.01f), Nr(30), Nc(880, 1180, 120, 0.45f, 0.01f), Nr(30), Nd(1568, 1568, 80, 0.30f), Nd(2093, 2093, 150, 0.30f))
// box: flicks each one off the head: pinball all round the room
X1(P_MARSHY_DROP, Nd(520, 260, 100, 0.55f), Nq(500, 350, 80, 0.30f, 1))
X1(P_MARSHY_FLIP, Nq(350, 800, 90, 0.45f, 1), Nd(440, 1100, 140, 0.55f))
X1(P_MARSHY_PING, Nd(1760, 1760, 110, 0.45f))
X1(P_MARSHY_BONK, Nd(240, 420, 110, 0.65f), Nq(450, 280, 100, 0.45f, 1), Nd(1320, 1320, 80, 0.30f))
X1(P_MARSHY_PLOP, Nd(700, 280, 110, 0.60f), Nd(1980, 2000, 90, 0.20f))
X1(P_MARSHY_DONE, Nd(1047, 1047, 60, 0.35f), Nd(1319, 1319, 60, 0.35f), Nd(1568, 1568, 60, 0.35f), Nd(2093, 2093, 70, 0.38f), Nr(60), Nd(1568, 1568, 60, 0.32f), Nd(2093, 2093, 260, 0.38f))

// ======================================== Lil Fella: Boop ========================================
// meal: a potion flask: cork pops, the food arcs in, the liquid rises and fizzes, cork back, steam puff
X1(E_BOOP_UNCORK, Nd(300, 1200, 80, 0.70f), Nr(40), Nd(900, 1100, 50, 0.25f))
X1(E_BOOP_ARC, Ns(500, 1300, 500, 0.24f, 0.03f), Ns(1300, 800, 350, 0.22f, 0.03f))
X1(E_BOOP_SPLASH, Nq(1600, 500, 100, 0.55f, 1), Nd(800, 1500, 90, 0.50f))
X1(E_BOOP_FILL, Ns(330, 660, 850, 0.20f, 0.04f), Nb(700, 1300, 150, 0.30f, 26))
X1(E_BOOP_FIZZ, Nb(1300, 2600, 700, 0.30f, 40))
X1(E_BOOP_CORK, Nq(1900, 2600, 90, 0.35f, 0), Nd(700, 300, 120, 0.65f))
X1(E_BOOP_STEAM, Np(0.6f, 0.2f, 350, 0.45f), Nd(900, 1500, 90, 0.35f))
X1(E_BOOP_YUM, Nc(660, 830, 90, 0.45f, 0.02f), Nb(900, 1600, 160, 0.30f, 30), Nd(1100, 1700, 130, 0.45f))
// box: cork off, each one floats out in a magic bubble and pops over the box
X1(P_BOOP_CORK, Nd(320, 1000, 70, 0.70f), Np(0.6f, 0.2f, 180, 0.35f))
X2(P_BOOP_BUBBLE, (Ns(520, 1040, 700, 0.26f, 0.08f)), (Nb(800, 1600, 700, 0.18f, 18)))
X1(P_BOOP_POP, Nd(1400, 2800, 55, 0.60f), Nr(30), Nd(2000, 1500, 60, 0.20f))
X1(P_BOOP_PLOP, Nd(880, 340, 90, 0.60f), Nb(600, 1000, 100, 0.25f, 30))
X1(P_BOOP_SHUT, Nq(1900, 2500, 80, 0.30f, 0), Nd(520, 260, 110, 0.65f))
X1(P_BOOP_DONE, Nd(784, 988, 80, 0.40f), Nd(1175, 1480, 80, 0.40f), Nd(1568, 1976, 80, 0.40f), Nb(1800, 3000, 300, 0.22f, 30))

// ======================================== Lil Fella: Fubz ========================================
// meal: three polite bites... heaving... a fuzzball rolls out
X1(E_FUBZ_NIB, Nd(900, 700, 50, 0.50f), Nq(1400, 800, 70, 0.45f, 1), Nr(130), Nq(900, 600, 60, 0.30f, 1))
X2(E_FUBZ_HEAVE, (Nc(260, 420, 200, 0.40f, 0.12f), Nr(80), Nc(280, 460, 220, 0.45f, 0.14f)), (Nq(300, 700, 200, 0.40f, 3), Nr(80), Nq(300, 800, 220, 0.45f, 3)))
X2(E_FUBZ_HOCK, (Nc(620, 300, 160, 0.60f, 0.06f)), (Np(0.9f, 0.3f, 150, 0.60f), Nd(300, 200, 120, 0.45f)))
X1(E_FUBZ_ROLL, Nq(500, 700, 300, 0.40f, 6), Nq(700, 400, 300, 0.25f, 5))
X1(E_FUBZ_YUM, Nc(520, 660, 90, 0.45f, 0.02f), Nc(660, 560, 120, 0.42f, 0.02f), Nm(95, 95, 380, 0.45f))
// box: a proper cat: hops up, digs, goes, buries the lot, hops down proud
X1(P_FUBZ_UP, Nd(320, 640, 160, 0.45f), Nr(60), Nq(1000, 700, 60, 0.35f, 0))
X2(P_FUBZ_DIG, (Nq(1800, 700, 90, 0.55f, 0), Nr(40), Nq(2000, 800, 90, 0.55f, 0), Nr(40)), (Nr(90), Np(0.9f, 0.6f, 90, 0.30f), Nr(40), Np(0.9f, 0.6f, 90, 0.30f)))
X1(P_FUBZ_PLOP, Nd(360, 220, 90, 0.55f), Nq(1600, 1100, 90, 0.35f, 1))
X2(P_FUBZ_BURY, (Nq(900, 1600, 100, 0.50f, 0), Nr(30), Nq(1000, 1700, 100, 0.50f, 0)), (Np(0.4f, 0.7f, 230, 0.28f)))
X1(P_FUBZ_DOWN, Nd(560, 340, 100, 0.45f), Nr(80), Nd(260, 190, 90, 0.45f))
X1(P_FUBZ_DONE, Nc(500, 760, 120, 0.45f, 0.02f), Nc(760, 720, 140, 0.40f, 0.02f), Nm(100, 100, 340, 0.45f))

// ======================================== Lil Fella: Nimbus ========================================
// meal: vortexes the food into its belly, goes dark, thunder, rain, a rainbow
X1(E_NIMBUS_FLOAT, Np(0.1f, 0.4f, 500, 0.40f), Np(0.4f, 0.15f, 500, 0.35f))
X2(E_NIMBUS_VORTEX, (Ns(240, 520, 500, 0.30f, 0.14f), Ns(520, 1100, 500, 0.30f, 0.20f)), (Np(0.2f, 0.6f, 500, 0.30f), Np(0.6f, 1.0f, 500, 0.30f)))
X2(E_NIMBUS_THUNDER, (Nq(2800, 1200, 70, 0.90f, 0), Nq(400, 90, 350, 0.70f, 3), Nq(200, 80, 450, 0.45f, 3)), (Nr(70), Nd(110, 70, 500, 0.45f)))
X2(E_NIMBUS_RAIN, (Np(0.8f, 0.9f, 800, 0.30f), Np(0.9f, 0.6f, 800, 0.26f)), (Nb(1500, 2600, 1600, 0.20f, 30)))
X2(E_NIMBUS_RAINBOW, (Ns(523, 523, 180, 0.28f, 0), Ns(659, 659, 180, 0.28f, 0), Ns(784, 784, 180, 0.28f, 0), Ns(1047, 1047, 420, 0.30f, 0.02f)), (Nr(540), Nb(2000, 3200, 420, 0.14f, 24)))
X1(E_NIMBUS_YUM, Nc(440, 660, 160, 0.45f, 0.03f), Np(0.5f, 0.2f, 140, 0.30f), Nc(660, 880, 220, 0.42f, 0.04f))
// box: rises high, rains, and they come down like hail
X2(P_NIMBUS_RISE, (Np(0.1f, 0.6f, 600, 0.50f), Np(0.6f, 0.3f, 500, 0.35f)), (Ns(300, 600, 1100, 0.18f, 0.03f)))
X2(P_NIMBUS_RAIN, (Np(0.7f, 0.8f, 700, 0.28f), Np(0.8f, 0.5f, 600, 0.22f)), (Nb(1700, 2800, 1300, 0.22f, 26)))
X1(P_NIMBUS_HAIL, Nd(1500, 900, 50, 0.55f), Nr(40), Nd(700, 300, 100, 0.60f), Nr(30), Nd(1200, 900, 40, 0.25f))
X2(P_NIMBUS_HOME, (Np(0.5f, 0.3f, 500, 0.45f), Np(0.3f, 0.1f, 500, 0.35f)), (Ns(600, 300, 1000, 0.18f, 0.03f)))
X1(P_NIMBUS_DONE, Ns(784, 1047, 200, 0.32f, 0.02f), Nd(1800, 1400, 50, 0.30f), Nr(60), Nd(2100, 1600, 60, 0.28f))

// ======================================== Lil Fella: Ballboi ========================================
// meal: rolls in inside the hamster ball, stuffs the cheeks a gulp at a time, chews, ptooey: a fish bone
X2(E_BALL_ROLL, (Nq(260, 360, 550, 0.50f, 6), Nq(360, 300, 550, 0.45f, 5), Nq(300, 220, 500, 0.35f, 3)), (Nm(150, 90, 1500, 0.28f)))
X2(E_BALL_STOP, (Nd(330, 200, 110, 0.60f), Nr(60), Nd(300, 220, 80, 0.35f)), (Nr(150), Nc(900, 1300, 160, 0.30f, 0.03f)))
X1(E_BALL_STUFF, Nd(520, 860, 90, 0.55f), Nq(900, 600, 80, 0.35f, 1))
X1(E_BALL_CHEW, Nq(1700, 1200, 50, 0.50f, 0), Nr(60), Nq(1900, 1300, 50, 0.45f, 0), Nr(60), Nq(1700, 1200, 50, 0.50f, 0), Nr(60), Nq(1900, 1300, 50, 0.40f, 0))
X2(E_BALL_PTOO, (Np(0.9f, 0.4f, 90, 0.70f), Ns(700, 1200, 250, 0.22f, 0.02f)), (Nd(420, 900, 80, 0.45f)))
X1(E_BALL_CLINK, Nd(1800, 1600, 45, 0.45f), Nr(70), Nd(2100, 1900, 40, 0.30f), Nr(60), Nd(2300, 2100, 35, 0.20f))
X1(E_BALL_YUM, Nc(780, 1100, 100, 0.45f, 0.01f), Nr(40), Nc(780, 1100, 100, 0.45f, 0.01f), Nr(40), Nc(1000, 1400, 180, 0.45f, 0.03f))
// box: rolls up, hops onto the box, a hatch in the bottom of the ball
X2(P_BALL_ROLL, (Nq(240, 380, 450, 0.55f, 5), Nq(380, 260, 400, 0.45f, 4)), (Nm(120, 160, 850, 0.28f)))
X1(P_BALL_HOPON, Nd(240, 480, 130, 0.60f), Nr(80), Nd(360, 300, 90, 0.40f))
X1(P_BALL_HATCH, Nq(1500, 2100, 60, 0.45f, 0), Nr(30), Ns(600, 900, 160, 0.25f, 0.06f))
X1(P_BALL_PLOP, Nd(460, 200, 120, 0.65f), Nd(230, 210, 90, 0.20f))
X1(P_BALL_SHUT, Nd(700, 500, 60, 0.55f), Nq(1100, 700, 50, 0.35f, 0))
X1(P_BALL_HOPOFF, Nd(360, 600, 100, 0.50f), Nr(90), Nd(280, 180, 120, 0.55f))
X1(P_BALL_DONE, Nc(1000, 1500, 150, 0.42f, 0.02f), Nr(60), Nc(1100, 1700, 220, 0.42f, 0.03f))

// ======================================== Big Blorbus: Blobbert (Blobbert's, pitched down) ========================================
// meal: the food lands on the head (BOING), sinks through, a big burp
XP(E_BIGBBT_BOING, SND_P_BBT_HOP, 0.62f)
XP(E_BIGBBT_CATCH, SND_E_BBT_SPLAT, 0.68f)
XP(E_BIGBBT_SINK, SND_E_BBT_ABSORB, 0.62f)
XP(E_BIGBBT_WOBBLE, SND_E_BBT_WOBBLE, 0.62f)
XP(E_BIGBBT_SWELL, SND_E_BBT_AH2, 0.62f)
XP(E_BIGBBT_BURP, SND_E_BBT_CHOO, 0.60f)
XP(E_BIGBBT_YUM, SND_E_BBT_YUM, 0.62f)
// box: squishes against the wall, a long arm of goo reaches over
XP(P_BIGBBT_SQUISH, SND_E_BBT_SLIDE, 0.65f)
XP(P_BIGBBT_ARM, SND_P_BBT_STRAIN, 0.62f)
XP(P_BIGBBT_PLOP, SND_P_BBT_PLOP, 0.66f)
XP(P_BIGBBT_RETRACT, SND_P_BBT_OUT, 0.62f)
XP(P_BIGBBT_BOING, SND_P_BBT_FLOP, 0.75f)
XP(P_BIGBBT_DONE, SND_P_BBT_DONE, 0.62f)

// ======================================== Big Blorbus: Ballboi (Ballboi's, pitched down) ========================================
// meal: rolls the food flat, rolls back, a hatch, it drops onto the hamster, chews
XP(E_BIGBALL_ROLL, SND_P_BALL_ROLL, 0.70f)
XP(E_BIGBALL_SQUISH, SND_E_BALL_STOP, 0.68f)
XP(E_BIGBALL_HATCH, SND_P_BALL_HATCH, 0.66f)
XP(E_BIGBALL_DROP, SND_E_BALL_PTOO, 0.66f)
XP(E_BIGBALL_BONK, SND_P_BALL_HOPOFF, 0.72f)
XP(E_BIGBALL_GULP, SND_E_BALL_STUFF, 0.66f)
XP(E_BIGBALL_CHEW, SND_E_BALL_CHEW, 0.66f)
XP(E_BIGBALL_HOP, SND_P_BALL_HOPON, 0.72f)
XP(E_BIGBALL_YUM, SND_E_BALL_YUM, 0.66f)
// box: rolls back to the far wall and fires them across: a pellet cannon
XP(P_BIGBALL_ROLL, SND_P_BALL_ROLL, 0.68f)
XP(P_BIGBALL_HATCH, SND_P_BALL_HATCH, 0.68f)
XP(P_BIGBALL_FIRE, SND_E_BALL_PTOO, 0.70f)
XP(P_BIGBALL_PLOP, SND_P_BALL_PLOP, 0.72f)
XP(P_BIGBALL_SHUT, SND_P_BALL_SHUT, 0.68f)
XP(P_BIGBALL_DONE, SND_P_BALL_DONE, 0.66f)

// ======================================== Big Blorbus: Alien Cat ========================================
// meal: eyes glow, a tractor beam, three bites, a hiccup spins the bow tie, burps a galaxy
X2(E_ALIEN_GLOW, (Ns(180, 360, 500, 0.30f, 0.06f)), (Ns(272, 544, 500, 0.20f, 0.08f)))
X2(E_ALIEN_TRACTOR, (Ns(420, 620, 700, 0.30f, 0.12f), Ns(620, 840, 700, 0.30f, 0.14f)), (Nb(1000, 2000, 1400, 0.12f, 18)))
X1(E_ALIEN_BITE, Nq(900, 400, 80, 0.55f, 1), Nc(520, 420, 90, 0.35f, 0.02f))
X1(E_ALIEN_HIC, Nd(400, 1200, 80, 0.60f), Ns(1200, 700, 90, 0.30f, 0.20f), Ns(700, 1100, 120, 0.25f, 0.24f), Ns(1100, 800, 140, 0.20f, 0.24f))
X1(E_ALIEN_PAW, Np(0.4f, 0.2f, 80, 0.35f), Nr(70), Nd(760, 900, 60, 0.40f), Nr(260), Nc(300, 460, 160, 0.35f, 0.02f))
X2(E_ALIEN_GALAXY, (Nd(200, 420, 130, 0.60f), Ns(660, 990, 500, 0.24f, 0.10f), Ns(990, 1480, 700, 0.20f, 0.14f)), (Nr(130), Nb(2000, 3400, 1200, 0.16f, 14)))
X2(E_ALIEN_YUM, (Nc(330, 520, 130, 0.45f, 0.02f), Nc(520, 390, 300, 0.45f, 0.08f)), (Ns(495, 780, 130, 0.15f, 0.02f), Ns(780, 585, 300, 0.15f, 0.08f)))
// box: goes on the spot, then a gravity gun carries the lot over (the beam itself is SND_BEAM)
X2(P_ALIEN_PLOP, (Nd(300, 140, 140, 0.65f)), (Ns(900, 1350, 140, 0.14f, 0.05f)))
X1(P_ALIEN_GUN, Nq(2000, 2400, 30, 0.45f, 0), Nr(30), Ns(300, 1200, 260, 0.30f, 0.02f), Nd(1600, 1600, 70, 0.35f))
X2(P_ALIEN_POP, (Nd(1800, 500, 130, 0.60f)), (Np(0.8f, 0.3f, 150, 0.35f)))
X1(P_ALIEN_DROP, Nd(1100, 600, 60, 0.50f), Nd(500, 260, 80, 0.50f))
X2(P_ALIEN_DONE, (Nc(370, 560, 140, 0.45f, 0.02f), Nc(560, 500, 260, 0.45f, 0.08f)), (Ns(555, 840, 140, 0.15f, 0), Ns(840, 750, 260, 0.15f, 0.06f)))

// ======================================== the secret looks' voices ========================================
// The two big ones have the small ones' voice, lower; the Alien Cat meows, with a ghostly fifth above.
XP(V_BIGBBT_COO_SOFT, SND_COO_SOFT, 0.64f)
XP(V_BIGBBT_COO, SND_COO, 0.64f)
XP(V_BIGBBT_YAWN, SND_YAWN, 0.70f)
XP(V_BIGBBT_SAD, SND_SAD, 0.70f)
XP(V_BIGBBT_GRUMBLE, SND_GRUMBLE, 0.70f)
XP(V_BIGBBT_SICK, SND_SICK, 0.70f)
XP(V_BIGBALL_COO_SOFT, SND_COO_SOFT, 0.77f)
XP(V_BIGBALL_COO, SND_COO, 0.77f)
XP(V_BIGBALL_YAWN, SND_YAWN, 0.82f)
XP(V_BIGBALL_SAD, SND_SAD, 0.82f)
XP(V_BIGBALL_GRUMBLE, SND_GRUMBLE, 0.82f)
XP(V_BIGBALL_SICK, SND_SICK, 0.82f)
X2(V_ALIEN_COO_SOFT, (Nc(420, 640, 100, 0.40f, 0.02f), Nc(640, 430, 220, 0.40f, 0.05f)), (Ns(630, 960, 100, 0.13f, 0), Ns(960, 645, 220, 0.13f, 0.04f)))
X2(V_ALIEN_COO, (Nc(330, 690, 170, 0.60f, 0.03f), Nc(690, 320, 360, 0.60f, 0.07f)), (Ns(495, 1035, 170, 0.18f, 0.02f), Ns(1035, 480, 360, 0.18f, 0.05f)))
X2(V_ALIEN_YAWN, (Nc(260, 520, 320, 0.40f, 0.02f), Nc(520, 220, 540, 0.40f, 0.04f)), (Ns(390, 780, 320, 0.13f, 0), Ns(780, 330, 540, 0.13f, 0.04f)))
X2(V_ALIEN_SAD, (Nc(480, 360, 220, 0.42f, 0.05f), Nc(420, 260, 360, 0.42f, 0.09f)), (Ns(720, 540, 220, 0.12f, 0.05f), Ns(630, 390, 360, 0.12f, 0.09f)))
X2(V_ALIEN_GRUMBLE, (Nm(46, 60, 300, 0.60f), Np(1.0f, 0.5f, 220, 0.60f)), (Nc(210, 180, 300, 0.40f, 0.14f)))
X2(V_ALIEN_SICK, (Nc(300, 420, 240, 0.40f, 0.14f), Nr(60), Nc(380, 230, 320, 0.40f, 0.16f)), (Nb(300, 600, 620, 0.20f, 10)))

// ======================================== YEET: a set per stage (the secret looks each their own) ========================================
// STRETCH the band creaking, LAUNCH off the sling, BOUNCE off the ground, SPLAT down for good;
// PUFF and GLINT are the stage's own flourishes (Cheeks's balloons and PFFT, the landing glints).
// Lil Blob: a squeak of a thing
X1(Y_BLOB_STRETCH, Nq(1100, 1900, 70, 0.60f, 1))
X2(Y_BLOB_LAUNCH, (Ns(600, 1800, 280, 0.34f, 0.02f)), (Np(0.3f, 0.9f, 220, 0.35f)))
X1(Y_BLOB_BOUNCE, Nd(620, 1100, 80, 0.55f))
X1(Y_BLOB_SPLAT, Nq(1900, 500, 130, 0.65f, 1), Nd(520, 240, 110, 0.45f))
// Lil Blub: bright and bouncy
X1(Y_BLUB_STRETCH, Nq(800, 1300, 80, 0.65f, 2), Nd(520, 640, 40, 0.30f))
X2(Y_BLUB_LAUNCH, (Nc(520, 1180, 320, 0.45f, 0.03f)), (Np(0.2f, 0.8f, 260, 0.40f)))
X1(Y_BLUB_BOUNCE, Nd(440, 820, 90, 0.60f), Nq(900, 600, 50, 0.30f, 1))
X2(Y_BLUB_SPLAT, (Nq(1400, 340, 170, 0.70f, 1)), (Nd(340, 150, 150, 0.55f)))
X2(Y_BLUB_PUFF, (Np(0.3f, 0.8f, 120, 0.60f), Np(0.8f, 0.2f, 180, 0.45f)), (Ns(400, 760, 200, 0.22f, 0.04f)))
X1(Y_BLUB_GLINT, Nd(1400, 1900, 70, 0.40f), Nr(20), Nd(1800, 2400, 160, 0.40f))
// Lil Blunkus: springy
X1(Y_BLUNK_STRETCH, Ns(300, 480, 80, 0.30f, 0.14f), Nq(600, 900, 40, 0.35f, 1))
X2(Y_BLUNK_LAUNCH, (Ns(260, 900, 340, 0.36f, 0.12f)), (Np(0.15f, 0.8f, 280, 0.42f)))
X1(Y_BLUNK_BOUNCE, Ns(280, 560, 90, 0.40f, 0.20f), Nd(440, 320, 60, 0.35f))
X2(Y_BLUNK_SPLAT, (Nd(300, 130, 180, 0.65f), Ns(200, 190, 240, 0.20f, 0.20f)), (Nq(1000, 300, 150, 0.45f, 1)))
X1(Y_BLUNK_GLINT, Nd(1175, 1568, 70, 0.40f), Nr(20), Nd(1568, 2093, 180, 0.40f))
// Lil Fella: fuller, with some weight
X1(Y_FELLA_STRETCH, Nq(420, 700, 100, 0.70f, 2), Nd(260, 320, 50, 0.35f))
X2(Y_FELLA_LAUNCH, (Nc(300, 760, 400, 0.50f, 0.03f)), (Np(0.1f, 0.7f, 200, 0.50f), Np(0.7f, 0.2f, 200, 0.35f)))
X2(Y_FELLA_BOUNCE, (Nd(250, 440, 110, 0.65f)), (Nq(500, 320, 80, 0.35f, 1)))
X2(Y_FELLA_SPLAT, (Nq(900, 220, 220, 0.70f, 2)), (Nd(230, 100, 220, 0.65f)))
// Big Blorbus: Blobbert (the Lil Blub set, pitched down) and Ballboi (the Lil Fella set, pitched down)
XP(Y_BIGBBT_STRETCH, SND_Y_BLUB_STRETCH, 0.62f)
XP(Y_BIGBBT_LAUNCH, SND_Y_BLUB_LAUNCH, 0.62f)
XP(Y_BIGBBT_BOUNCE, SND_Y_BLUB_BOUNCE, 0.62f)
XP(Y_BIGBBT_SPLAT, SND_Y_BLUB_SPLAT, 0.66f)
XP(Y_BIGBALL_STRETCH, SND_Y_FELLA_STRETCH, 0.74f)
XP(Y_BIGBALL_LAUNCH, SND_Y_FELLA_LAUNCH, 0.70f)
XP(Y_BIGBALL_BOUNCE, SND_Y_FELLA_BOUNCE, 0.74f)
XP(Y_BIGBALL_SPLAT, SND_Y_FELLA_SPLAT, 0.76f)
// Alien Cat: the little saucer
X1(Y_ALIEN_STRETCH, Ns(500, 760, 90, 0.34f, 0.10f))
X2(Y_ALIEN_LAUNCH, (Ns(300, 1500, 450, 0.32f, 0.10f)), (Ns(450, 2250, 450, 0.14f, 0.10f)))
X2(Y_ALIEN_BOUNCE, (Ns(820, 420, 130, 0.36f, 0.20f)), (Nd(300, 500, 70, 0.35f)))
X2(Y_ALIEN_SPLAT, (Ns(700, 160, 420, 0.36f, 0.14f)), (Nd(240, 120, 150, 0.55f), Nb(900, 1800, 250, 0.14f, 14)))
// The things out there sound the same whoever hits them. A bird, hit any way, bursting into feathers: a bright pop,
// two quick falling tweets, the feathers puffing out under them (over the flier's bounce off its back, or the knock)
X2(Y_BIRD, (Nd(450, 1300, 50, 0.55f), Nr(30), Nd(2500, 1900, 60, 0.40f), Nr(25), Nd(2300, 1700, 80, 0.36f)), (Np(0.7f, 0.2f, 240, 0.28f)))
