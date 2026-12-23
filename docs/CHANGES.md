# Lil Fella: changes

## v1.2.1 YEET: bounce off birds (2026-12-23)

- **YEET: bounce off birds.** Come down on a bird's back and you bounce off it without losing any speed. Fly into one from below or the side and it knocks you down and slows you, as before. Either way, the bird bursts into feathers with a pop and a tweet.
- **Checked:** both firmware images build and the simulator suites pass, `fuzz 8` among them.

## v1.2.0 Trust drains more slowly, Big Blobbert shivers without changing size (2026-12-19)

- **Trust is lost about half as fast.** Every kind of neglect costs roughly 0.53 of what it did, so with everything wrong at once (starving, bored, four piles on the floor, a full box, frail) a heart of trust is gone in an hour, not about 40 minutes. Sicknesses, night wake-ups, petting and the +5 an hour for good care are as before. See the table in the Status Effects wiki page.
- **Fixed: a sick Big Blorbus Blobbert pressed against the wall.** His shiver changed how far he counted as squashed, so he was a different size from one frame to the next, and the medicine scene's last frame didn't match home. The shiver now moves him a dot and leaves the squash alone. This was the `seams` check that failed in v1.1.8 and v1.1.9.
- **Puddle is now Puddles,** in the picker, the looks list, the wiki, the eating lab and the comments. (The old changelog entries keep the name they were written with.)
- **The random starter name "Puddles" is now "Goober"** (the look is called Puddles).
- **Simulator: `players`.** `sim/players.cpp` raises many fellas for five kinds of player (devoted, casual, busy, flaky, overfeeder) and counts how their lives end.
- **Battery care, on by default.** The charger stops at 4.1 V (about 80-85%) so a device left on its charger overnight is not held full. While it is on, the battery level counts that limit as 100%. Settings, page 3 has a Battery care row to turn it off (the charger goes back to 4.2 V and the real level shows). The 85% figure is an estimate (`LF_CARE_FULL_PCT` in board.cpp), still to be checked on a device.
- **Locked fellas find no gifts.** A locked fella still goes exploring when eligible, but brings nothing back (and leaves no gift while you are away) until you unlock. A gift already on the floor stays.
- **LOW BATTERY now scrolls at 9%, 4% and 1%** (it was 14%, 9% and 4%).
- **Checked:** both firmware images build and the simulator suites pass, `seams` among them. `shots` still prints its one old `dodge left early` line.

## v1.1.9 A full fella stops eating, clouds help in YEET, ten old friends (2026-12-17)

- **Overfeeding has a limit.** A fella with all four hunger hearts full eats two extra meals, and after the second the screen says FULL. A third makes them sick once it's eaten. After that they refuse food while they're full, and say FULL again. The count starts again at the first meal after they drop below three hearts. The sickness is a bug like any other: one dose of medicine, and a heart of trust (half a heart for a Lil Blob).
- **YEET: clouds help.** Fall into one and you float gently across it, then drop from there and bounce as high as ever. They used to slow you down.
- **YEET: squashed and stretched fellas keep their whole outline.** Rows and columns used to be skipped, which left gaps. Sprout has a bounce picture of his own.
- **YEET: some looks move differently.** Mallow tumbles over lazily and stops any side up, Toasty throws crumbs at every bounce and when he lands, and Neti no longer stops balanced on his tail.
- **YEET: the rock is solid where it's drawn.** Its low shoulders were hit, and stood on, as if they were as high as its top.
- **Old friends remembers ten fellas** (it was eight), and shows how many gifts each one found. Saves carry over.
- **Small Cheeks is redrawn** for the mini-games.
- **Checked:** both firmware images build and the web game runs headless. The simulator suites pass, `fuzz 8` among them, except one `seams` check (Big Blobbert's medicine scene), which failed the same way in v1.1.8.

## v1.1.8 new sounds for every look, Curly is now Neti, upset ends sooner, a low battery warning (2026-12-17)

- **Meals, litter box trips and YEET have new sounds.** Every look's meal and trip to the box have their own, timed to the animation. YEET has a set for each stage. The three secret looks also have their own YEET sets and voices; Big Blobbert and Big Ballboi sound like lower Blobbert and Ballboi.
- **Curly is now called Neti.** Same look, same place in the evolution tree (a Lil Blunkus, after Blobbert), same animations: the name is new everywhere it shows, and the YEET cry is NETI! (it was CURL!). One you are already raising carries on as Neti.
- **UPSET goes once trust is back to 1 heart.** It starts when less than a heart of trust is left (more than 75 of 100 lost; it was 60), and with it the sad sound and the litter box protest over two or more in the box.
- **LOW BATTERY scrolls across the home screen** at 14%, again at 9% and again at 4%. One not seen whole is shown again. Charging starts them afresh.
- **Plugging in the charger should not wake a screen that timed out.** A touch as the power arrives, and for 4 s after, is ignored; one that lights the screen just before the power is noticed is undone.
- **Battery details are in Settings, page 3.** The row shows the battery level and opens the details.
- **Checked:** both firmware images build and the web game runs headless. The simulator suites pass, `fuzz 8` among them, except one `seams` check (Big Blobbert's medicine scene), which failed the same way in v1.1.7.

## v1.1.7 Full fellas eat, sickness costs trust, new eating and litter box animations (2026-12-14)

- **A full fella still eats.** Food given when all four hunger hearts are full is overfeeding, meal or treat: a little health and happiness lost, and weight gained. It was refused before, and overfeeding started lower.
- **Each sickness costs a heart of trust,** all at once. The starter bug costs none.
- **A full litter box can make them sick.** Each use of a box holding 12 has a 1 in 10 chance of a bug, which counts like any sickness.
- **Trust moves much faster.** Lost an hour (of 100): hunger at 0, 6.25; hunger below 20, 2.5; fun below 10, 6.25; a floor mess, 2.5 to 10; a box with 3 poops, 2.5; 4 or more, 5; full, 12.5; health below 10, 12.5. Good care wins back 5 an hour (was 1).
- **Petting:** 25 pets count in half an hour, each worth half a point (was 23 an hour, 1 point each).
- **Toasty takes the syringe** like everyone else. The knife is gone.
- **New eating animations:** Wobbles is an accordion, and Slosh, Boop and Blobbert are reworked.
- **New litter box animations,** among them Blobbert hopping in, Bean bouncing wall to wall, Wobbles' accordion, Fubz digging and Dapper reading a magazine. The Lil Blob keeps both ears in the box.
- **Sounds keep their spacing** when several are asked for while the speaker amp wakes, instead of starting together.
- **The art tools and wiki picture script run in Node;** Python is no longer needed.
- **Checked:** the lcd183 and amoled18 firmware builds, and the web game starts and runs (300 frames, headless in Node). The simulator suites (built without sanitizers) pass except one `seams` check: Big Blobbert's medicine with a sickness left to cure. He shivers against the wall there, and whether the scene's last frame matches home's first depends on the frame it starts on.

## v1.1.6 Trust lost by the hour for each kind of neglect, the clock's year runs 2026 to 2096 (2026-12-11)

- **Trust is lost by the hour, a set amount for each kind of neglect.** Hunger at 0 costs 3 an hour, hunger below 20 costs 1, fun below 10 costs 2, a floor mess left more than 20 minutes costs 0.45 for one pile up to 1 for four, a litter box holding 4 or more costs 1, health below 10 costs 1.5. They add up, asleep or awake. Before, each was a weight times one shared factor (0.06), which came to much less: 0.72 an hour at hunger 0, for instance. The wiki's Status Effects page lists the new amounts.
- **Feeding wins no trust back.** A treat used to give 3 back; now no food gives any. Trust comes back through petting, games, medicine and an hour of good care, as before.
- **Every tap can be heard, not only the first.** A sound that came less than 3 s after the last one was silent on the devices, the SET CLOCK arrows' click for one: only the first after a longer pause was heard. The speaker amp switches off 128 ms after a sound, and it takes between about 110 and 170 ms to pass anything once switched on again. The first sound after a pause had been getting about 200 ms by accident: the sound channel restarting from its power-down added some 80 ms to the silence written ahead of the sound. The others got 48 ms (96 ms in an earlier v1.1.6 image). Now the wait is timed, 200 ms from the amp switching on, the same for every sound. A sound that wakes the amp therefore starts about 200 ms after the tap, as the first one always has; a sound that comes while the amp is still on starts as soon as before. The click is as long and loud as the tap (55 ms). The same click plays in two of the litter box routines.
- **SET CLOCK: the year runs 2026 to 2096.** It was 2025 to 2089. The year still wraps: down from 2026 gives 2096, up from 2096 gives 2026. The clock chip holds a year up to 2099, so a device set to 2096 has three years before the clock has to be set again.
- **Words at the top wait while you look at the time.** The time (a tap on the LCD) is drawn over the words at the top, which used to run on underneath it. A short word like HUNGRY could be gone, and a scrolling line could have moved on, by the time the clock cleared. Now they hold still while the time shows and carry on from where they were.
- **Play in your browser on https://squishypixelstudios.com.** The web version is played on the home page there; it is v1.1.6 and starts with Auto off on Never, as before. The test page that `web/build.sh` makes (with its developer controls) is no longer kept in the project's `web` folder: build it to use it. It now declares UTF-8 (a dot in it showed as another character) and fits a phone's width.
- **The meter icon is a half-filled heart.** It was a pair of scales. The HUNGRY, HAPPY and TRUST pages behind it are rows of hearts.
- **Checked:** the lcd183 and amoled18 firmware builds, and the web page starts and runs (300 frames, headless in Node). The simulator suites pass (`flows`, `endings`, `lessons`, `touch`, `touchmap`, `pop`, `v010`, `blub`, `journal`, `new`, `growth`, `eat`, `name`, `newborn`, `hello`, `tree`, `blorbus`, `newgames`, `seams`, `slosh`, `fuzz 8`), built without the sanitizers. Three of their checks were out of date and are brought up to the game: the clock page's last year (2096), the clock touch map (it started on the first year, where a step down wraps round), and the Meter icon while the dropper waits (no icons then). `life` over three seeds: a fella checked on only every 12 hours now ends by lost trust in two of the three (too sick before, on the same day), and the other players end as they did. The tap fix was tried on a device: every tap is heard. The rest was not played on a device. The images in `firmware/` and the website are this version (the tap fix is in the device's own sound code, which the web page doesn't use).

## v1.1.5 An ending waits for you, three squeezes alike, a plain About page (2026-12-09)

- **An ending waits for you.** A life that ends while the screen is off no longer plays its ending to a dark screen: it waits, and plays from the start (OH NO, the melt, the dropper coming down) when the screen is next on. Before, you came back to the dropper already down with PUSH showing. The fella is saved as they were at that moment, so a restart before you look ends the same way. An ending under way stands still while the screen is off (PWR pressed part-way).
- **The third squeeze is like the first two.** Each of the three squeezes takes a third of the puddle up in half a second and adds a dot of goo to the glass; the last one used to be a slow two-second suck of its own. The dropper then rises and the name page opens 2 s after the last squeeze (was 3). A squeeze counts once the finger has been off the glass for a moment (0.08 s), so a touch that drops out under a held finger is one squeeze, not several. `./sim endings` checks all of this.
- **About, in big letters.** The About page (Settings 2/3) shows its title, Squishy Pixel Studios, Lil Fella and the version at twice the size. The version is still under the rows of Settings 3/3 as well.
- **The developer options are off the About page.** Speed, Stage select, Battery and LEVEL UP are on a page of their own that no row leads to. Stage select and Battery go back to that page.
- **Speed steps.** Speed is now x1, x5, x100, x1000 (was x1, x1000, x3000).
- **Screen: AMOLED.** The dark screen is called AMOLED in Settings (it was NIGHT). Only the name changed: the picture, the defaults and saves are as they were.
- **No icons while the dropper waits, or while the blob falls.** While PUSH shows under the dropper the icons stay unlit and do nothing, a finger on one included, and they stay that way through the fall and the landing: they are back when the Lil Blob is home. The same in an ending, until the name page opens. A long press on the LCD still opens Settings.
- **Checked:** all 22 simulator suites pass, and the lcd183 and amoled18 firmware builds. Not played on a device. The two changes above were added after that and checked in the web build only (run in headless Edge): the simulator suites and the firmware builds were not run again, and the images in `firmware/` do not have them.

## v1.1.4 Slosh rolls, Loaf inches along, sound back on the AMOLED-1.8 (2026-12-06)

- **Slosh rolls.** On the home screen he no longer steps and hops: he rolls over to one side and back to the other, two or three times, then sits still for a second or two. His outline stays put and his face turns with the roll (up to about 30 degrees each way). The liquid in him sloshes: it trails behind as he goes, surges up the side he stops against, and keeps rocking for a moment after he's stopped; its bubbles and drops move with it. Now and then a go of rolling leaves him somewhere else on the floor. He keeps clear of the litter box and a gift, and doesn't roll while asleep or sick. Sitting still with nothing eaten he is his usual picture. New `./sim slosh` checks it.
- **Slosh's YEET: he rolls, and is never squashed out of shape.** He rolls through the air and along the ground the way he rolls at home: his outline stays as it is and his face goes round with how far he has gone (he used to wobble fatter and thinner the whole way). He is never scaled any more: stretched in flight and squashed a third flatter by every bounce, his outline came apart and his liquid lost dots. A bounce now squashes him by a single row, with every dot of him still there. The liquid in him is the one he has at home, on its spring: pressed to his back while he flies, piling up his front as he slows, and sloshing back and forth for a couple of seconds after he has stopped (he used to sway from side to side himself). Stopped, he rolls the shorter way round till his face is upright. In the sling the liquid moves as he is pulled back. Drawing only: his physics is any Lil Blunkus's. `./sim slosh` checks it (his outline whole in every frame of six flights, his face and outline complete at any roll and any slosh).
- **Slosh: no wave marks.** The three dashes that were drawn on his liquid are gone. They were in his two pictures (`TN_SLOSH`, `TN_SLOSH_EAT`) and were drawn again, moving, by the home screen, YEET, his meal and the Eating Lab: all four now leave them out. Everything else that shows him is drawn from those pictures (MOVE, JUMP, the walk, the look picker, the Journal and Old friends pages), so it follows; POP and Orbit Catch don't show him. The top of his liquid is where the grey stops; its bubbles and the two drops over it are as they were.
- **Slosh's lump.** What he eats no longer raises his liquid. It gathers into a grey lump that floats in it: a dome, its lower half in the liquid with a dot of blank round it, its upper half out. One meal makes a dot over three (the shape of a poop), two make three over five, three make five over seven, which is as much as he holds. It stays in him: at home it rides his liquid as he rolls, and it is in him in YEET, MOVE and JUMP, on the walk and in every scene. It is kept in the save, in two spare bits (the layout is unchanged; an older save reads as nothing eaten). Another look has no lump: growing out of Slosh drops it.
- **Slosh's meal, redone.** The food lands on the side he has more room on, and he rolls over to it from wherever he sits (he used to appear at the left wall and hop). He slurps it up as a stream of dots; each gulp drops into him and the lump grows a step, a size bigger by the end. Then a happy slosh from side to side, a drop is flung out over his rim, and he rolls over, slurps that up too and rolls back. He never leaves the floor. The length (6.8 s) and the gulp sounds are when they were.
- **Slosh's trip to the box.** He rolls over to the box from wherever he sits (no bobbing walk, and no slide into place first), goes up onto the rim in an arc, and there the lump turns into the poop: it draws in to the size of one, darkens where it floats (its lower half, then all of it), and that sinks slowly down through him and out into the box. Two or three poops each take a piece of the lump; with nothing eaten, a lump gathers out of his liquid first. Then down and back: to where he was, or to beside the box if he had been where the box now stands. The trip's length goes by how far he has to roll (4.4 s from column 6, where the old one began; it was 4.0). A protest on the floor leaves his lump there too: it shrinks away as he strains.
- **Slosh never jumps.** Every scene of his starts as the picture home was showing and ends as the one home goes on with:
  - his meal and his box trip start where he sits, on the row home stands him on (they used to draw him a row lower), from how far over he was rolled and where his liquid was and how fast it was going; they end upright with the liquid level;
  - a pet, a no, a gift, the lock and a protest on the floor draw him as he is at that moment, and he goes on righting himself and settling through them (they used to snap him upright); the lock is shown over him where he sits, not in the middle;
  - his medicine is given where he sits; too far right for the needle to be seen coming (past column 13), he slides over as it comes;
  - at a level-up he slides to the middle over the first two beats;
  - he has no sides, so his picture is never mirrored (a gift used to turn him round, which moved his bubbles and drops across);
  - he never hops: where the other looks' second frame lifts them a dot (a gift, the lock, a protest, MOVE), his liquid is thrown to one side instead, and on the walk he rocks over and back with the distance. His no is his liquid going from side to side.
  The other looks still go to their own marks at the start of a meal, the medicine and the lock, as before: only Slosh's were changed here.
- **One picture of Slosh.** `src/game/slosh.cpp` draws him for the home screen, YEET, the games, his meal and the box (it was the home screen's code, with a second copy in the meal). `eatfx::render` and `pottyfx::render` take where the fella stood and how (`From`); only Slosh's routines read it.
- **Eating Lab, version 7.** Slosh's card is the new meal. Each replay starts him somewhere else with one more meal in him. The lab's frames and the game's are the same dot for dot (1,640 frames of eight meals and snacks compared, run in headless Edge). `art/slosh-preview.html` plays every scene of his as the game draws it, with a little of the home screen before and after each to watch the hand-over (`art/slosh-preview.py` makes it from `./sim sloshframes`, which prints any scene of his frame by frame).
- **Checked (Slosh):** `./sim slosh` has new checks and passes: nothing black inside his sprites or any picture of him but his face (11,520 pictures); the lump's shape and sizes, and a restart keeps it; 40 meals and snacks and 60 box trips from every part of the floor with 0 to 3 meals in him, and four of each started mid-roll, each begin and end without a dot of him changing, never move him more than a dot in a frame, and (the meal) never lift him off the floor; his liquid has the same four rows after a meal; the lump darkens where it floats, sinks through him and is gone; a pet, a no, a gift, the lock, a protest and the medicine leave him where he sits. The other 21 suites print exactly what they printed before, and the 138 screenshots of `./sim shots` are the same byte for byte. Not played on a device. `docs/sprite-sheet.png` still shows the dashes (making it needs Pillow, which this machine hasn't got).
- **Loaf inches along.** He no longer bobs as he walks: he stays flat on the floor like an inchworm, his front half creeps out a dot or two, then his back half catches up. With all his hearts full (hungry, happy and trust), now and then he squashes down and pops up as a big round loaf of bread (three slashes in his top, his ears still on; new sprite `BREAD`), sits a few seconds with his eyes shut and heat lines rising off him, then squashes back to himself.
- **Dapper's monocle.** Now and then on the home screen he puts a monocle in for a while (new sprite `S1C_MONO`). His tuxedo no longer has a button.
- **Cheeks's YEET, redone.** In the sling he crams his cheeks, fuller the harder it's pulled (eyes squeezed shut); just off it they blow up into two balloons (MMPH!, was PFFT! and a plain 1.2x puff-up). Each bounce squeezes a puff of air out of each cheek, down to crammed and then to nothing. Down for good, he lets the rest out: PFFT!, a jet of air that scoots him back a dot or two, then a happy hop. Drawing only: his physics is any Lil Blub's. New sprites `Y_CHEEKS_STUFF`, `Y_CHEEKS_BALLOON`, `Y_CHEEKS_BLOW`.
- **Bun lands upright.** In YEET, Bun's roll ends sitting the right way up, as on the home screen: once all but stopped, Bun rolls over the shorter way till upright (it used to stop on a side or upside down, wherever the roll left off).
- **No jump at the end of a meal or a trip to the box.** When an eating routine or a litter-box routine ends, home picks the fella up where its last frame left them, facing the same way. Before, most looks snapped back to where they stood before the meal (Curly ate at the left, then popped up on the right), and Dapper, Boop, Jelly, Fubz, Mallow, Wobbles, Slosh and Big Blobbert did the same after the box. Blobbert, Loaf, Big Blobbert, Big Ballboi and Nimbus also end their meal looking as they do at home, instead of puffed up, stretched or floating high (Nimbus +0.2 s, Big Blobbert and Big Ballboi +0.4 s; the Eating Lab matches). Nimbus's bobbing dies away as he floats home from the box; Big Blobbert and Big Ballboi finish their box trip where home keeps them while the box is out (they used to end partly over it). After any scene they stand still on their idle frame for a moment before wandering off, and Big Ballboi's hamster starts at rest. A fella who finds themselves off their part of the floor (over the box or a gift, or past the wall) now hurries back onto it a dot every tenth of a second instead of jumping there. New `./sim seams` checks every look's meal, snack, box trips, floor protest and medicine (715 scenes).
- **Games win less trust.** A finished game (Move, Jump, Pop, YEET, Orbit) now wins back 0.2 trust per heart instead of 1 to 1.2, on top of the same base (0.8, or 1 for Orbit): a 4-heart game is worth about 1.6 trust, was about 5. The fun it gives is unchanged; petting is now the way to win trust back quickly.
- **How-to cards wait for a tap.** The cards that open Jump, Pop and Orbit Catch no longer go by themselves after 4 seconds: each stays up until it is tapped, as YEET's does, and Move has one now too (TOUCH OR HOLD TO AVOID OBJECTS). A card left untouched dims after Auto off's time and goes back to the home screen 5 seconds later; with Auto off on Never it stays up.
- **An opened gift says what it was.** Once the treasure has risen out, the message is its name (A FLOWER, A SHELL, A PEBBLE, A BERRY, A GEM); it used to be THANKS! every time.
- **Sound and Brightness start at 4, and both step up.** A new save (a new device, or after Erase everything) starts with Sound 4 and Brightness 4 on every board; it was Sound 3, and Brightness 2 on the LCD or 3 on an AMOLED. A save that already exists keeps what it has. Each tap on Sound is now one step louder (4, 5 MAX, then round to 0 OFF, 1, 2, 3), the same way Brightness goes (4, 5, then round to 1, 2, 3); Sound used to step down. Brightness 4 is 150 of 255 where 2 was 50, so a new device's screen draws more than before.
- **Sound is back on the AMOLED-1.8.** v1.1.3's solid YEET fellas added about 47 KB of static buffers, and on this board that left no DMA-capable internal RAM for the audio channel at start: `[audio] i2s begin failed`, then every sound skipped as "not ready", at every start. The 41 KB copy of the picture on the panel (`shown`, `board.cpp`) now comes from the 8 MB PSRAM, on every board.
- **More internal RAM left over, on every board.** The scratch buffers that only one game or one animation uses (YEET's solid drawing, the path of Wobbles's meal, Puddle's shape at dinner and at the box, Toasty's medicine: 83 KB) are no longer static arrays. They are declared with `bigNew` (`lcd.h`), which takes them from the PSRAM the first time they're used and keeps them (the simulator: the ordinary heap). The buffers the home screen draws with every frame stay in internal RAM, so home is as fast as before. With `shown`, the firmware's fixed share of internal RAM (`.dram0.bss`) is 119 KB, down from 243 KB. The boot log ends with a `[hal] memory:` line (internal RAM free, the largest DMA block, PSRAM free), to see how close it is. On the AMOLED-1.8 it reads 124 KB of internal RAM free after start (v1.1.3 had none left for the audio channel). The simulator's suites print the same as before the change, and its 138 screenshots are the same byte for byte.
- **The screenshot tour reaches the endings again.** In `./sim shots` a trip to the box used to start straight after the padlock's animation: the taps meant to unlock landed on the box scene, the fella stayed locked, and a locked fella has no ending. So `locked_home` and every ending picture after it were of something else, and the tour printed four FAIL lines. It now keeps the box out of the way there, and says so if the unlock doesn't take.

## v1.1.3 Dapper in a tux, gem gifts while away, solid YEET fellas (2026-12-06)

- **Dapper in a tux.** His chest is a tuxedo now (grey jacket, white shirt front, a bow tie, one button, dark trousers) instead of a lone X. His picture faces right, so his tail trails behind him everywhere: walking, the walk out, the games, YEET. At the potty he turns to hop over to the sink and wash, and stays facing it after. At dinner he sticks out lil nub hands, and tips one up to meet the fork. In YEET he cartwheels head over heels (was stiff as a board).
- **A gift left while you're away can be a gem.** It has the same odds as one brought back from a trip (it used to be flower 50%, shell 30%, pebble 15%, berry 5%, never a gem).
- **Solid in flight.** Every fella in YEET is solid: clouds, birds and the trail no longer show through their body (or SpikyBoi's pot and head, or Big Ballboi's ball).
- **Stage titles scroll.** Reaching a stage announces it in full (LIL BLOB STAGE, LIL BLUB STAGE...), scrolling across.
- The Erase everything? page says you start over from the main title screen.

## v1.1.2 wrapped gifts, petting, night wake-ups, YEET landings (2026-12-06)

- **A fresh start.** The save layout changed, so a fella, Old friends, Journal, YEET best and settings from v1.1.1 or earlier don't carry over: the device starts over at the clock page.
- **Gifts wait, wrapped, until you open them.** A gift no longer disappears after 15 minutes: it stays on the floor (a little box with a bow, new sprites `GIFT`, `GIFT_LID`, `GIFT_OPEN`) until it is tapped. The tap opens it (`AN_GIFT`, 3 seconds): the box shakes, the lid pops up off the screen, and the treasure rises out and sparkles, then THANKS!. What is inside is decided when it arrives and only shown when it is opened. No new trip starts while a gift is waiting, as before. `art/gift-preview.html` shows the opening for each treasure.
- **Trust starts at half.** A new Lil Blob starts with two hearts of trust instead of full.
- **Night wake-ups cost trust.** Feed or Play while they're asleep for the night asks WAKE UP?: it costs trust (6, 14, 22...), and nothing won while they're up gives it back. Three in a night blink the clock 12:00; next morning they ask CLOCK?, and setting it gives the night's trust back (once a fella).
- **Petting.** The petting heart starts just above the head and floats up clear of it (over the top on a Big Blorbus), and every look has its own pet sound (25 new sounds; Lil Blob keeps the purr-squish).
- **Looks.** Puddle slides about the floor with a wet streak, and pours up and over the litter box wall. Dapper dines at a little table and stands at the lever on the potty. Toasty's medicine is a knife that slices the sickness off him. Fubz coughs up a fuzzball. Big Blob and Puddle keep a whole, even outline when squashed, shrunk or flung; Orbit's ring has no holes when squashed.
- **YEET landings.** A fella that has stopped stays the way up it stopped (no flip or spin on landing), spinners turn with the ground once down, squash and stretch are drawn about the feet, and Big Ballboi's ball keeps its roll.
- **Quieter when idle.** The amp's silent tail is shorter, the audio channel stops while the codec sleeps, and the tap sound is pitched higher for the small speaker.
- The forest walk's trees stand back from the path; the setup page's Let's goo! button takes taps a little off it.

## v1.1.1 the exploring walk, tidier Settings, no trips at bedtime (2026-12-02)

- **Settings tidied, with bigger rows.** Every row is a third taller (37 px, was 28) and a page has four of them. BACK and MORE are now two buttons side by side under the rows, on every page, instead of two rows of their own. Page 1: Sound, Brightness, Screen, Auto off. Page 2: Old friends, Journal, Clock, About. Page 3: New blob, Erase everything (and the version number).
- **The developer options are on the About page**, under squishypixelstudios.com: Speed, Stage select and Battery are no longer rows in Settings but buttons there (34 px tall, two by two), with the new LEVEL UP. Back from Stage select and from the Battery page returns to About.
- **Developer option: LEVEL UP** (About). It grows the fella up from the look it is: its age jumps to the start of the next stage (or Big Blorbus's, for a Lil Fella that has one), the lessons are finished, and on the home screen the level-up plays and the look picker opens with what comes next, at night and with the light off too. Off with no fella, in the dropper, while locked, and once fully grown.
- **Checked:** the LCD-1.83 and AMOLED-1.8 builds succeed. `./sim touchmap` now taps every pixel of the three Settings pages and of the About page (each row and button answers over exactly its own rectangle, nothing else answers, nothing overlaps) and passes, as do `growth` (with a LEVEL UP check), `touch`, `journal` and `v010`. `flows`, `new` and `endings` fail the same checks they failed before these changes (5, 6 and 14, left over from v1.1.0). Not played on a device.
- **Out exploring, the LCD goes with them.** When a fella goes out to look for a gift, the home screen no longer shows an empty room with a goo trail: it shows them on their walk. They walk to the right through one of three places, picked at random for each trip, which goes by behind them on a loop: the **neighbourhood** (houses, trees, fences, mailboxes and parked cars across the street, a little town on the hills behind; cars and vans drive past), the **forest** (pines, oaks, bushes, ferns, mushrooms and flowers along the path, the deep forest behind; nothing drives there) or the **city** (the DELI, GOO, SOAP and SNAX shops, walk-ups with fire escapes, towers, a water tower, a subway entrance and parked bikes across the street, the skyline behind; blobs ride past on bikes). Birds fly over in all three, and the fella leaves a little goo trail. Each place is a near strip (240 dots long) and a grey far one that moves slower.
- The fella on the walk is the look they have at home, bobbing a dot with every step, with a dot's gap kept clear round them so they stand out from what they pass. Big Blob and Big Ballboi are too wide for anything else to fit on a 40-dot LCD, so those two are drawn smaller there (Big Ballboi rolls).
- **It says EXPLORING, not OUT.** Feed, Play, Medicine and Lock answer `EXPLORING` while they're out.
- While they're out a tap on the LCD shows the time. The litter box is at home, so it isn't on the LCD to tap: clean it with the soap icon (a tap on the box used to work as well). With the light off the LCD stays dark, as before.
- Nothing else about trips changed: when they go, how long they're out, and what they bring back are as they were, and so is the save. The saved `exploring` byte now holds the place (1 neighbourhood, 2 forest, 3 city); a save made mid-trip by an older version shows the neighbourhood.
- **Art:** the places are in `art/sprites.py`, each put together from small pieces (a house, a tree, a shop) standing along a strip. A new character, `-`, is a blank dot that still covers what is behind it (walls and tree tops hide the far strip). `sheet.png` puts the strips underneath the tiles. The wiki has a picture of each place ([Exploring and Gifts](wiki/Exploring-and-Gifts.md)).
- **Checked:** the LCD-1.83 and AMOLED-1.8 builds succeed. `./sim v010` has new checks (each place has its own picture and it moves, the icons say EXPLORING, the soap icon still opens the scrub, a tap shows the time, 40 trips reach all three places) and passes; `./sim walkshots <dir> [look]` photographs the walk. Every other suite prints exactly what it printed before this change (so `flows`, `new`, `endings`, `eat` and `pop` still fail the checks they failed before), and the 138 screenshots of `./sim shots` are identical. Not played on a device: there is no quick way to start a trip there.
- **No exploring in their sleep hours.** A trip that was under way at bedtime used to run on (up to 4 minutes into the night), and bedtime waited for them. Now:
  - no trip starts in the last 5 minutes before bedtime (a trip is 2 to 4 minutes, so every one is home in time). Its timer waits, like it does for the other conditions, and carries on in the morning;
  - no trip starts during their sleep hours, whatever has them up;
  - if bedtime comes with them still out anyway (the clock was changed in Settings, or the game was closed with them out), they come straight home, with a treasure or not at the usual odds, and are asleep a second later.
- **Fixed: closed with them out, they were up all night.** A trip in progress waits while the game is closed, and a fella that is out never sleeps, so one left out when the device went off stayed awake for as long as it was off: hungry and bored at the daytime rate, right through the nights. Now bedtime brings them home there too, and they sleep.
- **Clean: a poop scrubbed away is gone at once.** Each poop leaves the litter box (or the floor) the moment it is scrubbed away, not when the whole scrub is finished. So leave the scrub part-way, by the soap icon, by leaving it untouched for 30 seconds or by switching the screen off, and the litter box on the home screen holds what is left: fewer poops, less smell, fewer flies, and no MESSY call once fewer than three are left in the box and none on the floor. It used to show everything until the last poop was gone ("leaving early cleans nothing"). Coming back, the poops that were left are where they were and as worn as they were; a poop done in between still joins them. The cleaning counts toward their habits poop by poop.
- **Checked:** the LCD-1.83 and AMOLED-1.8 builds succeed. `./sim v010` has new checks for both and passes: a scrub left part-way (the box's count, the home screen's picture of it, coming back, a new poop joining), and trips against bedtime (none at night, none 4 minutes before bed, 40 trips started at the last possible second all home before 10pm, sent home when the clock is changed, home and asleep when the game is closed over a night). The same checks fail with the two changes taken out. Every other suite prints what it printed before, except `./sim life`: one of its twelve month-long lives ends 2 points lighter (a trip of theirs fell at bedtime, which shifts the dice after it); every ending, age and mistake count there is unchanged. Not played on a device.
- **Fixed: Journal and Stage select cells hard to tap.** The cells are tiny (about 3 mm on the LCD-1.83), and a tap counted only when its first touch reading fell inside one, so a tap a little off did nothing, and one on the bottom row (Big Blorbus) could slip down to BACK. A tap now picks the cell nearest to where the finger rested (as the home screen's icons do), a header strip or the gap beside a short row included, and BACK no longer also takes a tap a cell used. Checked in the simulator (every spot over the Big Blorbus row, and a tap that lands low then rests on a cell); the AMOLED-1.8 runs the build but the taps haven't been tried on it yet.
- **Fixed: ready-built images that never started.** The merged images were made with `--flash_mode qio`, which writes QIO into the bootloader's header; an AMOLED-1.8 flashed that way restarted over and over before the game ran. The images (and the GitHub build) now keep the header as PlatformIO builds it (DIO), as the v1.0.6 image did. The v1.1.0 images were made the same way (QIO).
- **README:** a picture of a Lil Fella out exploring the forest.

## v1.1.0 one pick at a time, a hidden life clock, getting better (2026-11-29)

- The LCD-1.83 and AMOLED-1.8 builds succeed. The simulator suites were **not** run for this release (some of their checks set an age past a pick that hasn't been made, which the age stop now pulls back, so a few may need updating), and it has not been played on a device. The web page stays at v1.0.6 (paused).

- **They look sick until the needle is in, then get better.** The dose works the moment it is given, so a fella cured by it used to look well (no speckle, eyes open, no shiver) while the syringe was still on its way. Now every look stays fully sick until the syringe sticks them, then gets better over 3 seconds: the speckle goes dot by dot, the shivering stops halfway, and the eyes open at the end, with a moment as their own self again before BETTER. The syringe is drawn back out instead of staying in. A dose that leaves another sickness to cure is shorter (2.6 s) and they stay sick throughout, then `1 MORE`. The cure now takes 4.8 s (it was 2.2 s) and still can't be cut short.

- **No more two pickers in a row.** Their age now stops at the start of a stage (1 hour, 1 day, 3 days) until that stage's look has been picked. Come back after a long time away and there is one pick waiting, and the stage it starts is lived in full. Their needs run on while they wait; the waiting time is not charged to their life. A save already past a pick it hasn't made is brought back to that pick's start. Big Blorbus (8 days) is unchanged.
- **Poor care no longer brings the next stage sooner.** Being unwell, overweight, upset or neglected used to make them age up to about 3 times as fast, which also brought every stage sooner. Now there are two clocks. Their age, which the stages go by, runs at the normal pace with good care and slower with poor care (down to half speed at the worst). A hidden wear takes everything poor care costs, and age plus wear is what brings the Recycled ending. A life is as long as it was for the same care; it just no longer rushes through the stages. Nothing on screen shows the wear.

- **Marshy's cap is closed.** A dot of the outline was missing at the top right of his mushroom cap, which left it open there. The cap is now the same on both sides.
- **The Clean game smells, and has flies.** Every poop with nothing lying on it gives off wavy stink lines all the time (they used to blink on and off), and flies loop over the whole mess: as many as the home screen shows for that much poop (1 for 1-2, 2 for 3-5, 3 for 6-8, 4 for 9-10, 5 from 11), fewer as it is scrubbed away. The toughest poops still have a fly or two of their own circling close.
- **The tip says both things.** The tip a new blob gives 15 minutes in is now "TAP FOR TIME. HOLD FOR SETTINGS." (it was "HOLD FINGER ON CLOCK FOR OPTIONS").
- **REPLAY is top left; QUIT is gone.** On every game's result, REPLAY is now a button in the top left corner, the twin of BACK in the top right. The QUIT button is removed: BACK does that. Nothing is under the LCD any more.

- **Auto off: Never no longer dims.** The screen stays on at the brightness you set (it used to dim to 15% after 20 seconds untouched). The other Auto off settings still dim after 20 seconds and go off at their time.
- **Battery page: a truer picture.** The power chip not answering the USB check no longer counts as "on USB" (each miss used to keep the processor awake for 5 seconds); misses are counted and shown (`err`). "Kept awake: USB" is shown as time (h:mm). The battery's starting point is taken again whenever USB is unplugged, so "% an hour" covers only time on the battery.
- **Neglect no longer greys a fella out.** A fella neglected for half its first day used to be drawn, from Lil Blunkus on, filled in dark grey for good, which read as sick. Neglect no longer does that, no look is filled in, and a fella saved that way carries on as a normal one (nothing else about them changes).

## v1.0.9 the body clock is gone (2026-11-28)

- The simulator suites pass and the LCD-1.83 and AMOLED-1.8 builds succeed; not yet played on a device. The web page stays at v1.0.6 (paused).

- **The body clock is gone.** Bedtime simply follows the clock again, so changing the clock in Settings can skip sleep (or bring it on). The v1.0.7 rule that kept sleep and waking in honest proportions whatever the clock said (slept out after a night and 2 hours, worn out after a day and 4 hours) is removed; its two save fields stay in the save, at 0. The other clock fixes are unchanged: a lost clock is still charged when it is set again, and the clock page still stops at 2089.

## v1.0.8 more battery savers, the AMOLED-1.8 is back, sayings, REPLAY / QUIT (2026-11-28)

- The simulator suites pass and the LCD-1.83 and AMOLED-1.8 builds succeed. **This release is for the LCD-1.83 and the AMOLED-1.8:** the web page is still paused, so `web/lil-fella.html` stays at v1.0.6. Battery drain was measured on the LCD-1.83 (about 2% an hour in v1.0.7; 1.1% with the screen put out by a button, 1.4% timed out before the lighter touch scan); the newest game changes (icon highlights, sayings, REPLAY / QUIT, the litter box's flies) have not been played on a device yet.
- **Settings > Battery (page 3; first added as About > POWER): a page for tracking down battery drain** (on the device). Since it started: time up, the share of it the processor spent asleep, naps and what woke them early (touch, BOOT), screen-off moments it stayed awake instead and why (USB power, a sound playing, BOOT held), whether it thinks USB power is in (with the power chip's status byte), the processor speed, and the battery then and now with the drop per hour (after 30 minutes).
- **Dapper flushes.** After he goes, he hops down beside the box, pulls a little lever on its wall, and everything in it swirls round and away; then he washes his hands at the sink. The box is left empty: Dapper cleans up after himself (a protest on the floor still needs you). His trip is about 0.6 s longer.
- **Stink lines at the end of every trip to the box.** Once all of a trip's poops are in, stink lines rise off the pile and wiggle, exactly where the home screen draws them, so they carry straight on when the trip ends.
- **Lil Blob in Yeet keeps every dot.** Stretched out in flight or squashed on a bounce, his 7x5 picture lost a row or a column (an ear, or the top of his head). Tiny pictures are now never drawn smaller than they are: they're made wider by repeating the middle column, with the eyes kept together in the middle.
- **Trips to the box.** Lil Blob keeps both ears when he squeezes into the box (one used to drop out). Blobbert no longer rolls through the box: he rolls up to it and bumps into it, then, as if something unseen were pushing him, slowly spills up and over the top of its wall (never through it: the wall stays solid inside him the whole time) and drapes right over the box like a tea cozy; afterwards he pours himself back out the same way. The trip is about 2 s longer. Dapper's newspaper is held open with its spine up and down, and he turns a page before each poop (1 to 3 pages, so the trip is longer); walking to the sink and washing his hands he no longer turns round, so his tail stays behind him. Big Blobbert is drawn as a smooth oval for his whole trip (squeezed against the wall, his picture lost dots from its outline), and his goo arm flows straight out of him: one outline round body and arm, with no line where it leaves him, thickest at the root. Fubz hops up onto the box instead of walking through its side. For Fubz, Nimbus, Ballboi and Puff (all wider than the box) the scene zooms in on the box: it grows to 17 dots wide over the first moments of the trip, so they're centred on it and wholly on the screen, and shrinks back to its home-screen size as they finish. The Alien Cat holds his gravity gun at the end of his arm (it used to float beside him). Jelly keeps his eyes open the whole swim and hovers over the box a moment before he goes; they close only while he's going.

## v1.0.7 battery savers, clock cheats closed, chaos-test fixes (2026-11-23)
- The simulator suites pass and the LCD-1.83 build succeeds. **This release is for the LCD-1.83 only:** the AMOLED boards and the web page are paused until the LCD version is finished, so their images in `firmware/` and `web/lil-fella.html` stay at v1.0.6. None of this version has been played on a device yet.
- **Orbit Catch: PERFECT means perfect.** The fourth heart now needs 26 planets and not a single spiky one; a round with a tummy ache in it tops out at GREAT (three hearts). It used to count planets only.
- **More battery savers (LCD-1.83).** A new save starts at Brightness 2 (it was 3; existing saves keep theirs), and the screen dims after 20 s untouched (it was 45 s). With the screen on the processor runs at 160 MHz (it was 240; `LF_CPU_MHZ_ON` in `board.cpp`).
- **A screen turned off with PWR / BOOT stays off until a button is pressed.** Touches are ignored (in a pocket, they kept turning it back on), and on the LCD-1.83 a touch doesn't even wake the processor. A screen that went off by itself (Auto off) still comes back with a tap.
- **Big Blobbert keeps all his dots.** Squashed against the side of the screen (or stretched and squashed in the games) his outline came out with gaps and an eye could vanish: a picture drawn smaller than it is took one dot from each little block of the original and dropped the rest. Each dot is now lit if any dot of its block is. His three grey shine dots are moved in from the outline (touching it, he looked like a cracked egg).
- **Orbit Catch no longer flashes SNACK!** on its score screen, or plays the snack-eating animation after a 3-heart round: the game gives fun, not food.
- **Big Blorbus in the games.** The Alien Cat in Yeet is his flying saucer thrown like a frisbee: it stays level (no flipping or turning over) and spins flat, lights running round the rim, the cat's eyes and ears in the dome. In Jump he is a small cat drawn for the game, running in jet boots that fire when he jumps (a long flame on the way up, longer for the second jump, a flicker coming down); the saucer is gone there. In Orbit Catch his UFO is redrawn as a proper saucer (a dome with his eyes in it on a wide disc, a light running along the underside) and no longer tips. Big Ballboi's ball rolls the right way in Jump, and the hamster inside is drawn by hand for the games' sizes (shrunk from his big picture he lost his eyes and parts of his outline).
- **Battery (LCD-1.83 only for now; not yet tried on a device).** Three switches in `src/hal/board.h`, each of which can be set to 0 on its own:
  - `LF_LIGHT_SLEEP`: with the screen off the processor sleeps, woken every 3 seconds, at once by a touch (the touch chip's interrupt line) or by BOOT; the PWR key is answered within 3 seconds. It used to stay awake at 80 MHz and ask the touch chip 10 times a second. The game takes the whole 3 seconds in one step (a frame may be up to 5 s long with the screen off). It doesn't sleep on USB power (the battery isn't in use, and sleeping drops the USB serial port), or within 3 s of a sound.
  - `TOUCH_SLEEP_SCREEN_OFF`: with the screen off the touch chip may fall asleep (a touch wakes it); when the screen comes on it's told to stay awake again, after a reset if it was a button that woke the screen.
  - `LF_CODEC_SUSPEND`: after 3 s with no sound the sound chip is powered down, and set up again from scratch for the next sound (it was left running all day).
  - `LF_RAILS_OFF`: at start, the power chip outputs the board doesn't use are switched off (DCDC2-4, ALDO2-4, BLDO1-2, CPUSLDO, DLDO1-2: per the schematic only DCDC1 and ALDO1 go anywhere), and the microphone chip (ES7210), which the game never uses, is powered down. The POWER page shows the output registers ("rails").
  - **The AMOLED-1.8 is back** and gets the same battery savers (its schematic wires the power chip like the LCD-1.83's): light sleep, codec suspend, unused outputs and microphone chip off, and the touch chip's light doze (timed out) or full power-down (put out with a button). Its touch chip runs at its own defaults and dozes by itself, so it's reset through the IO expander (EXIO2) before it's told anything, and again to wake it from a full power-down. Its screen's own power (DSI_PWR_EN, EXIO1) is switched off while it's dark (`LF_PANEL_POWER_OFF`), not just put to sleep; waking, the panel is powered, reset and started from scratch, and the whole picture is sent. Built, not yet tried on the board.
- **The icons that fix what's wrong light up.** On the home screen, beside the Attention icon, every need lights the icon that answers it: Feed (hungry), Play (bored, or upset), Medicine (sick), Clean (a mess), Light (asleep with the light on), and the icon a first-hour lesson is asking for. The more that's wrong, the more icons are lit.
- **The litter box smells from the first poop, and has flies.** Stink lines: 2 for 1-2 poops, 3 for 3-4, 4 from 5 (it was 1, then 2 from 3). Flies, one dot each, every one on its own loop: 1 for 1-2 poops, 2 for 3-5, 3 for 6-8, 4 for 9-10, 5 from 11 (the first used to come at 8).
- **Every game's result has REPLAY and QUIT** (Move, Orbit Catch, Jump, Yeet, Pop), two buttons under the LCD. REPLAY starts the same game again from its how-to card; QUIT goes home. A tap anywhere no longer leaves the result (BACK, top right, still does).
- **Yeet: Lil Blob just stops** where he lands (his splat, on so small a picture, was a jumble of dots).
- **Something to say.** When all is well (fed and happy above half, healthy, clean, awake, and past the Lil Blob stage) the Attention icon lights every 20-45 minutes (10 minutes after a restart). Tap it and one of 18 lines scrolls once across the top of the LCD (`kChat` in game.cpp; never the same one twice running). The tip (below) joins the pool once it has been read the first time. The three Big Blorbus looks have 3 lines of their own each (`kChatBig`), which make up half of what they say. A real need takes the icon over and the line waits. A saying makes no sound when it appears, and if it isn't read within 15 minutes the icon goes out again.
- **A tip, 15 minutes in.** Once the player has seen the new blob's HELLO! and the blob is 15 minutes old, the Attention icon lights with "HOLD FINGER ON CLOCK FOR OPTIONS". It is silent, and goes out if not read in 15 minutes, but comes back an hour later until it has been read; then it is never shown to that fella again (saved).
- **HELLO! is a lesson of its own.** The first-hour HELLO! keeps its coo (the jokes and the tip are silent) and waits as long as it takes (it never expires). The Attention icon's lesson now counts only when HELLO! itself is seen: a tap that shows a real need (HUNGRY, say) no longer counts.
- **Settings: Touch is gone, Battery is in its place** (page 3). The row shows the battery level and opens the battery-use page that was behind About > POWER (now headed BATTERY; BACK returns to Settings). The touch overlay is switched off in any save that had it on.
- **AMOLED defaults: Sound 3, Brightness 3** (and NIGHT) for a new save and after Erase everything. The LCD-1.83 stays at Sound 3, Brightness 2.
- **NIGHT is the default screen on the AMOLED boards** (an AMOLED lights only the bright dots, so a black background costs far less). New saves start on NIGHT, an existing save is switched to it once when this version first runs, and Erase everything goes back to it; the player can still pick LCD in Settings, and that choice is kept. The LCD-1.83 is unchanged.
  - `LF_TOUCH_LP_WIN` / `LF_TOUCH_LP_FREQ`: when the screen times out (a tap still wakes it), the touch chip's doze scan is made lighter than the factory setting (scan window 3 to 2, scan frequency setting 7 to 14: it looks for a finger less often), which saves power; a tap on the dark screen may need to be a touch firmer. The POWER page shows the settings as read back from the chip.
  - `LF_TOUCH_DEEP`: when a button puts the screen out (only a button can bring it back), the touch chip is powered down completely instead of dozing; it is reset to wake it. The POWER page also shows the touch chip's state with the screen off, the power chip's DCDC mode register and the battery voltage.
- **Clock cheats closed** (from the chaos testing). Each has a test in the `new` suite ("clock cheats").
  - **A body clock.** Bedtime still follows the clock, but they keep count of sleep and waking of their own (saved with them). Slept a night and 2 hours more: they're up whatever the clock says, until most of a day has gone by. Up a day and 4 hours more: they sleep whatever it says, for most of a night. Holding the clock at night no longer gives endless sleep (asleep, hunger barely falls and health never does), and holding it at noon no longer keeps them up for ever: either way, sleep and waking stay within a few percent of an honest day. With the clock left alone it never steps in (checked over 3 weeks at each stage).
  - **The look picker waits for them to be awake** (setting the clock to night during the level-up made them change look asleep).
  - **A lost clock costs what it should.** If the device starts with no clock (battery out), the time away is charged when the clock is set again, from the time entered; it used to cost nothing. The clock page stops at 2089: set to the last minutes of 2099, the clock chip rolled over to a date the game rejects, which was a way to lose the clock on purpose. Entering a false time at that page is still possible: the game has no other clock to check it against.
  - **Web page: the clock is the computer's.** A new game goes straight to the title, and Settings' Clock row shows the time with AUTO and opens nothing. (Set there, the game's clock and the computer's came apart: set ahead, closing the tab cost nothing; set back, a reload aged them hours at a time.) Changing the computer's own clock still works as a cheat; a web page can't stop that.
  - **A tab left in the background is time away.** When the frames stop for 2 minutes or more, the gap is charged like time switched off; it used to pass as a single frame.
- **Fixes from chaos testing** (agents playing like a wild kid or a hacker: wild touches, clock cheats, damaged saves, odd names). Each has a test in the `new` suite ("chaos fixes").
  - **Erase everything, then a restart, no longer opens the new fella's LOCK and wipes its sicknesses.** Erase left two "old save already upgraded" marks unset, so the next restart ran the old-save upgrades on the new fella. A fresh save now has them all set, and a save already made that way is recognised and left alone.
  - **A blob named but not yet squeezed out waits while the device is off**, as it does while it's on. It used to age, starve and even die in the dropper, unseen.
  - **YEET has no hidden icons.** The eight home-screen icons stayed live where they'd be on the home screen, unseen: a tap (or a short pull) at the top or bottom of the play, or beside BACK, fed them, switched the light, gave medicine or quit the game. Only BACK leaves now.
  - **A damaged save is no longer replaced by a blank one just by leaving the device alone.** A game that started from defaults (nothing stored, or a save that failed its check) writes nothing until the player does something to keep (OK on the clock page is the first). The 3-minute timer, the screen going off and the PWR button don't count. A restart gets another go at reading it.
  - **A gift on the floor waits while the device is off.** Its 15 minutes kept counting while off, so it went a second after you were back.
  - **Old friends: a Big Blorbus's picture fits its row.** At double size it covered the name and the row above; the three Big Blorbus looks are drawn at normal size there.
  - **After a night switched off, the light is on in the morning**, as it is when the game is left running (back at night, it stays off).
- **Unlocking changes nothing.** Unlocking used to top a neglected fella up (health to 30, trust and weight eased, sadness cleared) however briefly it had been locked, so lock-then-unlock was a free rescue. Health, trust, weight and sadness are now exactly as they were.
- **Docs corrected: a fella can die while the device is off.** The README, the wiki (Caring for Your Fella, FAQ, Status Effects) and a comment in `pet.h` said being away never ends a life. The game has let a neglected fella die while off for some time (and a suite checks it); the ending plays when the device is next switched on. LOCK still holds while off.
- **Loaf faces the way he's going:** his picture has his head at the left, but the game mirrored him as if he faced right like the others, so he walked, ran (Jump) and flew (Yeet) tail first. He's now turned the other way, everywhere he's drawn the usual way (home screen, Jump, Yeet and the other games). After eating he also stays facing the food instead of flipping round.
- **Loaf's open mouth while eating** is a little diamond now. Its filled bottom row, stretched wide as he pounces and squashed as he lands, made a dark bar under his nose that looked like a toothbrush moustache.
- **Brightness levels** are now 20, 50, 100, 150 and 220 out of 255 (they were 40, 80, 130, 190 and 255). Dimmed after 45 s untouched, that's 8, 8, 15, 22 and 33.
- **No more crackle at Sound 5:** the Sound settings' gains are now 0.01, 0.0178, 0.0316, 0.0562 and 0.1, an even 5 dB apart (they were 0.01, 0.025, 0.05, 0.1 and 0.3). The loudest is what Sound 4 used to be, so the biggest sounds no longer crackle. Sound 1 is unchanged.
- **The screen turns off after 1 min 30 s untouched** wherever Auto off doesn't apply (it was 3 minutes), unless Auto off is Never. The look picker keeps the screen on for 2 minutes untouched (it was 5).
- **Yeet landings, no more squashing at the end:** Slosh sways side to side as he settles instead of flattening into a puddle. Ballboi is drawn the same size whether he's rolling on his side or upright (his picture is wider than tall, so turning upright as he stopped made him look squashed). Big Ballboi's hamster sits still once the ball stops instead of bobbing into the bottom of the shell.
- **Puff, Loaf and Puddle are smaller in Jump:** at 19-20 dots wide, a crate or a spiky mat sat under them for most of a jump, leaving 1-3 frames (about a tenth of a second or less) to time a single jump. In Jump they're now hand-drawn 13-dot versions (`SPR_MINI_PUFF`, `SPR_MINI_LOAF`, `SPR_MINI_PUDDLE`), the width of Bean and SpikyBoi, with the same timing window as them (8-9 frames early in a run). The other games keep their full size.

## v1.0.6 a trip to the box for every look, far fewer poops (2026-11-23)
- The simulator suites pass and the firmware builds succeed. None of this version has been played on a device yet. The ready-built images in `firmware/` are v1.0.6.
- **Every look has its own trip to the litter box** (`src/game/pottyfx.cpp`, one routine per look, the same idea as the eating routines). Each draws the whole scene itself and the fella is drawn solid, so the box never shows through a body. Lil Blob squeezes into the box; Blobbert covers it like a tea cozy; Mochi hops on, squeezes in till he's box shaped and hops out as a box; Cheeks floats over on his cheeks; Bean drops one from the top of each wild leap; Bun tumbles onto it upside down; Curly tips over and pours like a teapot; Dapper sits on the edge like a toilet, reads the paper, then washes his hands at a sink; Loaf sends his long butt up, over the wall and down into the box; Puddle fills the box and leaves them behind; Jelly swims over like a jellyfish; Sprout helicopters over; SpikyBoi throws his cactus into the ceiling and puts his pot upside down on the box; Puff zips round like a let-go balloon and lands in the box tiny; Slosh is a lava lamp; Wobbles slinkies over; Mallow is carried over on a toasting stick; Toasty pops them out like toast; Marshy pinballs them off the ceiling, the wall and his own head; Boop floats them over in magic bubbles; Fubz digs and covers like a cat; Nimbus rises up high and hails them in; Ballboi perches on the box and opens a hatch; Big Blobbert reaches over with a goo arm; Big Ballboi fires them across like a pellet cannon; the Alien Cat carries his in a gravity-gun bubble. A fella standing further right walks over first. The floor protest is unchanged.
- **New sound, `SND_BEAM`:** the Alien Cat's gravity gun (a "pew", then a wobbly sci-fi hum with a fizz on top, 1.4 s, as long as the beam).
- **Far fewer poops:** a trip to the box now leaves 1 poop (65%), 2 (27%) or, rarely, 3 (8%), and trips are hours apart: Lil Blub every 2 h, Lil Blunkus 3 h, Lil Fella 4 h, Big Blorbus 5 h of awake time (they were 6, 10, 15 and 20 minutes, one poop each). That is about 9, 6, 5 and 4 poops a day instead of about 120, 78, 56 and 42. Lil Blob is unchanged (one every 3 minutes, for its first hour). On the home screen they squat a little longer for each extra poop, with a plop for each.
- **Cheeks's eating:** the flickering dot under his foot while he floats (it looked like a rocket) is gone, and he waddles over to the food in four steps, rising onto each planted foot in turn, instead of hopping.

## v1.0.5 clean up while they are out, quieter defaults (2026-11-23)
- The simulator suites pass and the firmware builds succeed. None of this version has been played on a device yet. The ready-built images in `firmware/` are v1.0.5.
- **Fixed:** the litter box can be cleaned while the fella is out exploring (the soap icon and a tap on the box both said OUT).
- New saves start at sound 3 and brightness 3 (they were 4 and 4). Existing saves keep their settings.

## v1.0.4 SpikyBoi's spring launcher, a "yum" after eating, battery and sound fixes (2026-11-22)
- The simulator suites pass and the firmware builds succeed. None of this version has been played on a device yet. The ready-built images in `firmware/` are v1.0.4.
- **SpikyBoi is a cactus in a pot:** his top half is a spiky cactus with no face (it never changes: no blinking, no mouth), and his eyes are on the pot, which is also his mouth. While eating, his pot eyes go happy (^ ^).
- **SpikyBoi eats differently:** the cactus boings out on its spring and spears the fish on its side spikes, reels it back and dunks it into the pot (the fish goes in first, then the cactus settles back on top). Then he chews with happy eyes and a little bounce, and burps.
- **SpikyBoi in YEET:** no sling. His pot is the launcher and fires the cactus off on its spring. Touch him and the spring lifts the cactus well above the pot, so there's room for steep shots. Only the cactus flies and can be hit, so his hit box is smaller than anyone else's at his stage (launch strength and physics are the same). The pot stays behind (off the screen, the spring trailing off the edge) until the cactus is down and slowing; then it slides in, and the cactus twangs back on when it stops.
- **RUN is now called JUMP:** the Play menu button, its how-to card, the code (`S_JUMP`, `screenJump`, `jumpStep`...), the tests, the web page's debug button, the README and the wiki. The game itself is unchanged. (Older entries below keep the old name.)
- **A happy sound after eating:** every meal, snack and diet meal ends with a contented "mm-hmm!" (`SND_YUM`), half a second before the eating scene ends.
- **Fixed:** Stage select put the fella to sleep straight away (the one-time light-lesson nap fired because the age jumped past it), and could give it the starter bug. Both are now marked as already done.
- **Battery:** while the screen is off, the display controller is put to sleep (not just dimmed) and the processor runs at 80 MHz instead of 240. Both come back before the next picture on wake.
- **Audio:** a sound that produces invalid samples is left out of the mix instead of silencing everything; after more than a minute of silence the speaker amp gets ~100 ms to wake (was 48 ms). Every sound played or skipped is logged to serial as `[audio] ...` (`LF_AUDIO_LOG 0` turns it off), to track down sound going silent after a night left on. Overnight simulator runs found no game-side cause.
- **New title tune, Wobble Polka:** a scampering cartoon-chase polka (oom-pah bass with squelchy "pahs", boings, a slide whistle and a "shave and a haircut... two bits!" tag). It is the only title tune now: the original and the alternatives from v1.0.3 are gone, and so is the `LF_TITLE_TUNE` build flag. Same 96 bpm, 20 s loop, so the parade stays on the beat. A preview is in `art/title-tunes/wobble-polka.wav`.
- The title tune now plays on the name page too (carried on from the title, or started there after an ending or a new blob from Settings), stopping at "Let's goo!" (the bar that is playing rings out).
- New saves start at volume 4 (brightness stays 4).

## v1.0.3 full-screen games, smooth melts, Big Blorbus eats, code review clean-up (2026-11-21)
- The simulator suites pass and the firmware builds succeed; none of this version has been played on a device yet. The ready-built images in `firmware/` are v1.0.3.
- **Fixed:** while playing MOVE, RUN or ORBIT, the hidden top-right icon column started the litter scrub and the visible Medicine icon did nothing. The games now check the icon's slot, not its id.
- **Fixed:** Nimbus's eyes now stay shut for the whole last blink of its meal; Puff, Nimbus and Mochi trails in YEET no longer fall like feathers (feathers have their own trail type); the Meter page dots are centred and turning the page by its icon restarts the 20 s timeout; the set-clock arrows click only when the finger lands, not on the first auto-repeat; the Erase page no longer mentions bubbles.
- **Changed:** the end of a life is one smooth melt now. The fella's own dots turn to goo a few at a time and run down into the puddle, so every look melts as itself: most sag from the top, jellies slide over to one side, puffs cave in, a Ballboi's face drops to the bottom of its ball and melts there before the ball goes, marshmallows drip, beans and buns sink into their own puddle (Dapper's hat goes last), the Alien Cat fizzes away, and Big Blob or an overfed fella lets go all at once. A sad fella sinks slowly. The melt takes about 4.5 s (it was 2.4), so the dropper arrives at 6.8 s.
- **Removed:** unused code (`giftValue`, `EV_UNUSED`, the touch-release debounce option, four training-era sprites, unused YEET fields, duplicate helpers), and `-Wno-unused-variable` so the compiler tells you about unused variables again.
- **Games use the whole screen:** MOVE, RUN, ORBIT, POP and YEET hide the icon rows, run on a taller 43-row LCD and share one BACK button in the top right corner (a touch that starts on BACK is ignored by the game). MOVE drops fall faster so the difficulty is unchanged; RUN gets clouds; ORBIT gets bigger orbits; YEET has its ground at the bottom with high lobs, a longer aim guide, higher birds and clouds, and tall walls. Clean (the scrub) is unchanged.
- **Big Blorbus eats again:** the Feed icon serves meals to the three secret looks (they get hungry like a Lil Fella now), and ORBIT CATCH moved into the Play menu in place of MOVE. In the games they are drawn as themselves, shrunk to the size of the Lil Fella they grew from (same hit box), instead of as that Lil Fella.
- **ORBIT how-to card and Big Blorbus moves:** ORBIT CATCH opens each round with a how-to card (tap to hop, eat the planets, avoid the spiky ones; 4 seconds or a tap). In ORBIT, RUN and YEET each secret look now moves its own way: Big Blob wobbles and squashes like jelly, Big Ballboi rolls in his ball, and the Alien Cat flies a little UFO (ORBIT and YEET) or hovers on a saucer (RUN). Drawing only: the hit box and physics are unchanged.
- **Title music alternatives:** three new title tunes to try (Puddle Hop, Sleepy Moon, Goo Groove), picked with `-DLF_TITLE_TUNE=` in platformio.ini (0 keeps the original). Same 20 s, 96 bpm loop, so the parade stays on the beat.
- **Hunger and happiness while away:** they now drain at the same rate whether the game is open or closed (the offline catch-up used to be a third as fast).
- **Quieter sound:** the five volume settings are now gains of 0.01, 0.025, 0.05, 0.1 and 0.3 (they were 0.025, 0.055, 0.11, 0.225 and 0.425).
- **Easier page buttons:** BACK on the About, Journal and Old friends pages and OK / CANCEL on the clock page take a touch a little outside the button, and the low ones take anything under them too (touch reads poorly along the bottom edge of the panel).
- **Animation fix:** a standing Lil Blob no longer kept swapping between its idle and squashed frames (it looked like the landing repeating); the hop frame is centred; the refuse, medicine, lock and potty animations no longer snap the fella back to another spot when they end.
- **Developer option:** Settings page 3 has a "Stage select" row. It opens a list of every look (the Journal's grid, all shown); tap one and the fella becomes it at once, wherever they are in life: the age and the looks picked so far are replaced with ones that lead there, and the lessons are finished. Tap another to jump again. (Remove it with the Speed option before release.)
- **Tidied:** stale and rambling comments; shared `PI_F`, `clampInt`, `Matrix::hearts`; one list of source files (`sim/sources.txt`) for the simulator and web builds; the web page takes its version from `LF_VERSION`; the touch coordinate log is off by default (`LF_TOUCH_LOG 1` turns it on); ES8311 driver docs and return-value checks.

## v1.0.2 Alien Cat for Dapper, Jelly faces the right way (2026-11-20)
- **The Alien Cat in a Tuxedo is for Dapper now, not Loaf.** Big Blorbus's Alien Cat is offered at 8 days to Nimbus and Dapper (it was Nimbus and Loaf). A Loaf gets no Big Blorbus any more. A Loaf that had already become an Alien Cat stays one. Dapper has no other Big Blorbus to choose from, so it's offered the Alien Cat from every line it can be reached through.
- **Title parade: Jelly now faces the way it walks.** Jelly is drawn looking right, while the rest look left or straight at you, so in the near row (which walks left) it was walking backwards. It's turned round in both rows (the far row walks right, and is flipped), so everyone's face points where they are going. Only the title page is affected.
- `./sim titleshots <dir>` writes a frame every 2 s over one 20 s loop of the title page.
- **`./sim endings` is up to date** with the shorter goodbye. It was still pressing and holding for the old shake-and-tap ending, and its held finger (4 s) ran into the new long-press-opens-Settings rule. It now holds for 1 s just as the name page is due, which still checks that the name page waits for a finger to lift.
- The web page (`web/lil-fella.html`) is rebuilt from this code (it was still the v0.10 build).
- The ready-built images in `firmware/` are v1.0.2 (built for amoled18 and lcd183).

## v1.0.1 shorter goodbye, half volume, battery savings (2026-11-20)
- **A shorter goodbye:** when a fella dies you still squeeze the dropper three times to suck the puddle up, but the shaking and the extra tap are gone. The dropper rises and the name page opens by itself; "Let's goo!" goes to the opening scene, where one tap squeezes out the new blob.
- **Every sound setting is half as loud.** It was too loud all the way up. Sound is still 0-5 and 5 is still MAX; each of 1-5 is now 50% of its old level, so the speaker draws about a quarter of the power at every setting.
- **Battery:** the audio task now sleeps until a sound is queued instead of waking 40 times a second to check, and the amp is switched off before it sleeps. With the screen off, the touch controller is asked every 25 ms instead of every 8 ms.
- **The motion sensor is switched off.** Nothing in the game uses motion any more: no shaking, and a napping fella is no longer woken by a jolt. The chip is put to sleep at start-up and never read (it was read 10-30 times a second).
- **Auto off no longer needs the device laid flat:** left untouched on the home screen, a menu or the Meter, the screen turns off after the Auto off time. The default is now 30 Sec; a save still on the old 5 Sec default moves to 30 Sec once, and after that your own pick is kept. An animation is never cut off part-way. The browser page keeps its screen lit as before.
- The PWR key is checked once a second (it was 12 times a second); a press is never missed, the screen just answers up to a second late.
- **Settings from more places:** the long press on the LCD now also opens Settings in the middle of any animation (the fall from the dropper, the medicine, eating, growing) and during an ending. Whatever was playing is frozen and carries on from the same spot after Back.
- **Speed** (the developer option) is now x1, x1000, x3000.
- The name page waits for a finger still on the screen to lift before it opens, so a press that began on the ending can't type a letter.
- **Wiki:** the player's guide is one set of pages in `docs/wiki/` (getting started, caring, lessons, growing up, mini-games, gifts, LOCK, endings, settings, hardware, FAQ, with the status effects and POP pages), brought up to date with v0.10 and this version.
- The ready-built images in `firmware/` are v1.0.1. The web page (`web/lil-fella.html`) is still the v0.10 build: it has not been rebuilt.

## v0.10 POP is a bubble shooter, no more energy, a wiki (2026-11-19)
- **POP is a new game**, after the arcade's Puzzle Bobble. Bubbles hang from the ceiling in staggered rows (8 across,
  7 on the rows between). Slide a finger left and right to aim (a dotted line shows the way, wall bounces included),
  let go to fire. Three or more of a kind touching pop, and whatever was hanging from them drops off. Every 8 shots
  the ceiling comes down a row; a bubble pushed below the line ends the game. No colours on this LCD, so the five
  kinds are an X, a triangle, a square, an empty ring and a black one. Hearts: 4 for clearing the field before the
  ceiling moves, 3 after one drop, 2 after more, 1 for losing with a good many popped. The old POP (poop bubbles) is
  gone. The game is in `src/game/pop.cpp`; `./sim pop` tests it.
- **POP has the whole screen.** The icons above and below are put away while it's played and its LCD is half as tall
  again (43 rows of dots, not 28): seven rows of bubbles fit above the line where four did, and a game starts with
  three full rows, not two. The only button is a small BACK, top right. A finger anywhere else aims, so one resting
  low on the screen can't press an icon by mistake. (The dot matrix can now be given a taller size by a game:
  `Matrix::h`, `Matrix::y0`.)
- **POP's square is a diamond.** The square was a block in a round grey skin, and read as a third, faded circle
  beside the empty ring and the black one. It's a grey diamond with a black edge now.
- **Stats (the Meter) and Medicine have swapped places:** the Meter is bottom left, Medicine next to it.
- **No more energy.** They used to have a hidden energy level: each game cost 8 (6 for YEET and POP), under 12 they
  fell asleep and under 10 they refused to play (TIRED). A young fella needs dozens of games a day to stay happy, so
  a Lil Blub that was played with properly napped 7 times (2.5 hours) between 10:30 and 20:00. Energy is removed
  from the code altogether: **every game is free, as often as you like**; nothing wears them out; there are no
  naps from tiredness and no TIRED. Turning the light off in the day no longer sends them to sleep. The one daytime
  nap left is the Lil Blob's test nap (the light lesson), which is now simply timed: 10 minutes, about 7 with the
  light off. Night sleep is unchanged. (The save keeps an unused field where energy was, so saves carry over.)
- **Lil Blub at 1 hour** (it was 15 minutes), still with all 7 lessons learned first. It's an hour of their own age,
  which runs a little fast while they're hungry or unhappy. A blob made at night still falls asleep at 30 minutes,
  so that one now always grows up in the morning.
- **The motion sensor is switched off** to save battery: the chip is powered down at boot and never read. Auto
  off now goes by time untouched alone (it also used to need the device lying flat and still), and waits for an
  animation to finish. In the ending, where the dropper asked for three shakes it now says SQUEEZE! and takes three
  taps. Moving the device no longer wakes a napping Lil Blob, so the grumpy YAWN is gone. `-DLF_MOTION=1` brings it all back.
- **Auto off is 15 Sec by default** (it was 5 Sec). A device still on the old 5 Sec default is moved to 15 Sec
  once; 5 Sec can be picked again in Settings.
- **WiFi and Bluetooth are off at all times.** Neither was ever started by this firmware, so neither was scanning;
  boot now makes sure of it (stops and frees both drivers if anything had brought one up) and says so in the boot
  log: `[hal] radios: wifi off (never started), bluetooth off (never started)`.
- **Scrub:** leave the scrub and come back, and it is as you left it: the same poops, in the same places, worn
  down as far. A poop done in between joins the others. It is kept until the scrub is finished, a new blob arrives
  or the device restarts.
- **The litter box holds every poop** they've done since it was last cleaned, up to 12 (it stopped counting at 6).
  On the home screen six still make a tidy pile; past that it's a tower that sways, with a fly round it at 8, a flag
  planted on top at 10 and a second fly at 11. In the scrub they're all there, heaped three deep, and each one is
  more to scrub: about 2 s of brisk rubbing for one easy poop and a second more for every other (it used to be 3-5 s
  whatever the number). Stuck-on ones take up to twice the rubbing, not 5 times. A full box and a full floor is 17 s
  if they're all easy, 20 s or so as they come. Health and trust are as before (four or more in the box drains them).
- **Suds** in the scrub are gone in under half a second (it was 1.25 s), and CLEAN! is on screen for 1.5 s (2 s).
- **Bun is a bao bun**, not a hot-dog bun, and eats like one: the pinched top comes undone, it flips over onto the
  food, which goes in through the top as the filling, flips back, pinches itself shut and steams, a puff with every
  chew. (The Eating Lab in `art/eating/` still has the old routine.)
- **Big Blorbus Blobbert's meal:** the food fell towards his forehead and then jumped to the top of his head. It
  falls onto the top of his head.
- **Medicine:** the syringe stopped short of them. It now goes to where their side really is, at the needle's
  height, touches it, and goes in by a dot. Big Blorbus Blobbert squeezes up against the wall to leave room for it
  (the syringe used to be off the screen).
- **Lil Blob's meal** is one unbroken shot. The zoom-in and zoom-out, and the cuts either side of them, are gone
  (the food also used to vanish for a moment as it was swallowed). Now a side of the body flows over the food and
  closes round it, the body follows and swells into a belly with the meal in it, under the eyes; it dissolves
  there, the belly gurgles, and they shrink back.
- **Sound** (Settings): each tap is one step quieter (2, 1, 0 OFF, then round to 5 MAX). It used to go up. A new
  save still starts at 2.
- **Meter and Medicine:** a tap meant for the Meter sometimes gave Medicine, its neighbour. Icons were chosen by the
  very first spot the finger touched; they're now chosen by where it rested over the whole press, and the icon that
  lights under your finger is the one that will fire. This is a fix for the likely cause (a fingertip lands on its
  edge and rolls flat); it hasn't been confirmed on a device.
- **Meter, first page:** the battery is a percentage only; the bar is gone.
- **YEET:** the bottom of their outline was missing in flight. A fella drawn shorter than its sprite (a Lil Blob
  stretched out in the air, anyone squashed on a bounce) lost its last rows. All of the outline is drawn now, and
  the eyes are kept when rows have to go.
- **RUN:** a card before the run says tap = jump, tap in the air = double jump (a tap puts it away; it goes by
  itself after 4 s). Power-ups are no longer in the same place: how many things pass before one comes (2 to 9), its
  height (on the ground, a jump up, or high up) and how far out it sits are drawn fresh each time, and the first can
  come from about 6 seconds in.
- **Look picker:** the row of dots under the looks is gone.
- **Wiki:** `docs/wiki/`: every status effect with a picture of each (made by the simulator from the real game), and
  how to play POP.
- The simulator: `./sim pop`, `v010`, `blub`, `wikishots`, `popshots`; `litter` is gone with the old POP.
- The ready-built images in `firmware/` and the web page (`web/lil-fella.html`) are v0.10. They were built on
  Windows this time (PlatformIO for the firmware; zig's clang in place of g++ and wasi-sdk for the simulator and the
  web page). None of v0.10 has been run on a board yet.

## v0.09 merge, volume 0-5, hold-to-repeat clock (2026-11-18)
- **Merged** the browser-built v0.08 (LOCK, no training, wet synthesised sounds, litter box, Tree page) with the v0.07 follow-up work.
- **Sound volume is 0-5** (0 off, 5 max). The default is 2, a quarter of the old MID: the first-run clock page was far too loud.
- **Auto off** gains **30 Sec** and **1 Min** (5 Sec, 15 Sec, 30 Sec, 1 Min, Never).
- **Set clock:** hold a finger on an arrow to keep changing the value; it speeds up the longer you hold. Only the first press clicks.
- **Sound reliability:** the amp gets a short run of silence to wake up before a sound, so short taps are no longer swallowed, and a full queue drops the oldest sound instead of the newest.
- **New level-up fanfare** (`SND_LEVEL`): a brighter, higher, rising run that plays with the new stage title (LIL BLUNKUS etc.) instead of at the start of the animation.
- **New blob landing:** the "uh oh" cry now ends as the drop lands; the old jingle that played as it began to fall is gone.
- **Title screen:** after the clock is set on a brand new device, "LiL FeLLa" drops in a letter at a time and all ten Lil Fellas parade past to a looping tune; tap to start. (`art/title-preview.html` shows the three designs that were tried.)
- **Digesting:** the food inside a Lil Blob now dissolves in a scrambled order (the leftover dots used to read "54").
- Sprout is named `TN_SPROUT` in the code (it is a Lil Blunkus; it was `AD_SPROUT`). Saves are unaffected.
- Speed (Settings, page 2) is a developer option and is to be removed before the final version.

## v0.08 LOCK, no training, sounds for everything (2026-11-13)
- **Sounds for everything, and they're wet:** all the old beeps are gone. 39 synthesised sounds made of water-drop bloops, squelches and bubbles: taps, menus opening and backing out, page flips, refusals (ZZZ, TIRED, OUT, full up), the light switch, serving food, gulps and chomps, the medicine glug and its sparkle, a queasy gurgle when they fall ill, the squat and the plop, wet scrubbing with a pop per poop, the padlock, POP's bubbles and splats, hearts earned, the YEET band stretching, the whoosh, bounces and the landing splat. Their voice (the coos, yawn, grumble, purr when petted) is rounder and gargly. Every sound comes out slightly different each time.
- Up to four sounds play at once on the device (it was one, each cutting off the last). A tap only makes its plain bloop when it didn't cause a sound of its own.
- The sounds are defined once, in `src/game/synth.cpp`, and the web page plays the very same ones (it has a "hear the sounds" panel). They were tuned by the numbers, not by ear: say which ones to change.
- **LOCK** (the padlock icon, where Train was): for when you love the fella you have. It asks LOCK? (YES / NO); locked, they don't age, don't grow into the next stage and can't die (no ending of any kind, not even old age). Everything else carries on: hunger, poop, sickness, sleep and their calls. The padlock stays lit while locked. Tap it again for UNLOCK? and the game goes on from exactly where it stopped; a badly neglected fella gets a little health and trust back at that moment so nothing ends the second you unlock.
- **Training is gone:** no more mischief (knocked-over cup, scratch marks), good moments, feather wand, clicker or TRAIN bar. The Meter has 5 pages (it was 6). Feeding is never refused for mischief.
- **Big Blorbus** is offered at 8 days old with nothing else needed (it used to need a full TRAIN bar).
- **Lessons:** a Lil Blob now has 7 things to learn (the NAUGHTY lesson is gone; Lock isn't a lesson).
- Saves from v0.07 carry over; the old training points are dropped and everyone starts unlocked.
- **The litter box is on the home screen** (bottom right), but only while there's poop in it waiting to be cleaned: a tray with the poops piled in it (up to 6 shown) and the smell above. They keep off it, walk over to it when they need to go (it comes out for them), and it's put away once it's scrubbed clean. Tap it to clean.
- **Tree page:** each stage now shows when they reach it and what else it takes (15 minutes + every care icon tried; 1 day; 3 days; 8 days), with a "Growing up" section spelling it out.
- **No more "chonk":** nothing on screen mentions weight or chonk. It still works under the hood; the ending it can cause is called **Overfed** (it was "Too chonky"), in the ending caption and in Old friends.

## v0.07 lessons for real, battery, YEET feet (2026-11-11)
- **"ALL LEARNED" has to be earned:** the medicine lesson only counts when a sickness is actually cured, and the
  light lesson only when the light is turned off while they're asleep (tapping those icons at other times no longer
  counts). The starter bug is never skipped any more, and the test nap now comes at 6-9 minutes old (it was 45-58,
  long after a Lil Blob should have grown up). A nap slept through with the light on comes round again 3 minutes
  after they wake; a bug that went by without medicine is given again.
- **Bedtime waits 30 minutes for a new Lil Blob:** one made during sleep time falls asleep 30 minutes afterwards. Naps aren't held back: the test nap comes inside those 30 minutes, and one still going at the 30-minute mark runs on into the night (the light lesson counts the moment the light goes off). If the lessons
  aren't finished when it falls asleep, the rest carry on in the morning.
- **Tap in the dark:** with the light off, a tap on the LCD shows the time.
- **Name and age page:** CHONK is gone; in its place the device's battery (percent, a "+" while charging, and a
  10-segment cell). "H" is now "HRS", one dot further from the number.
- **YEET:** coming down fast, the camera lagged behind and their bottom rows were off the screen when they landed.
  The camera now always keeps their feet (and the ground) in view.
- The simulator's tests (`sim/`) haven't been re-run against these rule changes: its lesson tests expect the old rules.

## v0.07 touch fix for the LCD-1.83, fading suds (2026-11-11)
- **LCD-1.83 touch:** its touch chip is now told to stay awake and report the finger continuously (as Waveshare's
  demo does). At its defaults it only reported now and then, so drags (the scrub, MOVE, YEET) barely registered and
  taps could land on a stale spot (the clock page's OK). The boot log says whether both settings took.
- **Scrub:** the suds fade about a second after they're made instead of piling up (all boards).

## v0.07 with sound (2026-11-11)
- **Sound is switched on** on every board (it was compiled out): the ES8311 codec and speaker, volume in
  Settings → Sound. The LCD-1.83 uses the same audio pins as the AMOLED-1.8.
- **Sounds added where there were none:** the light switch (a soft click off, a bright one on), a tap on the empty
  LCD (the clock), plain play with the wand, the dropper's fall (whistle, "uh oh", the spring up, a hello), the new
  look's hello after growing up, MOVE (a chime for each heart earned, a thud for every miss), the ending (the melt,
  the last suck up the tube, a coo when the dropper wants a shake, a rattle per shake), going exploring and waking
  up in the morning. An ending's caption is now a sad sound (a fanfare when recycled), with the melt sound when
  the melting starts.
- **Not heard yet:** it compiles; nobody has listened to it on one.

## v0.07 on the LCD-1.83 (2026-11-11)
- **A third board:** the Waveshare ESP32-S3-Touch-LCD-1.83 (240x284 IPS LCD, ST7789 over SPI, CST816 touch). Build
  it with `pio run -e lcd183`. The game is identical; only `src/hal/` and `platformio.ini` changed.
- **Picture:** the panel is smaller than the frame at 2x, so the frame is scaled by 5/4 (to 230x280) with
  area blending; it comes out about the same physical size as on the AMOLED. Touches are scaled back to match.
- **Brightness** is the backlight (PWM), not a panel command. Sound isn't set up for this board.
- **Touch:** one shared read path for every board now; the AMOLED-1.8's behaviour is unchanged.
- **Not yet run on a board:** it compiles. The README has a first-run checklist (row offset, colours, backlight, touch).

## v0.07 (2026-11-10): hardware release
- **Sickness, reworked:** no more random sickness. There's one starter bug in the first 5 minutes (the medicine lesson: it doesn't count as one of their sicknesses, and leaving it isn't a care mistake). After that they only get sick when **hunger hits 0** (once, until they've been fed back up) or when **the light stays on for more than 15% of a night's sleep** (sick when they wake). Sicknesses **stack**: each needs its own dose of medicine ("1 MORE" until the last), and each untreated one drains health faster. A sickness knocks 25 health off; each dose gives 25 back. The meter's last page counts this fella's sicknesses.
- **Sick looks for every fella:** a speckled body, droopy half-shut eyes and a shiver, plus an icon beside the head for each kind (a germ, a crossed-out bowl, a lit bulb), with the count when there's more than one ("SICK X2" from the attention icon too). A fella very low on health without a sickness shows the skull.
- **Night feeds:** waking them in the night (to feed them) no longer turns the light on.
- **Clean is a scrub now:** the box and the mess fill the screen; rub a finger back and forth and the suds build up until it wipes clean (3-5 s scrubbing briskly; you can't fail). Leaving early cleans nothing.
- **POOP UP** (the old clean-up game) is in the Play menu: a "POP EMPTY ONLY" card first, 6 poop bubbles to float away, then a score (hearts by splats).
- **YEET** (Play menu): a card ("PULL BACK AND RELEASE TO YEET!" and the best so far), tap, then press anywhere and drag back to stretch the sling (a dotted line shows the way), let go. Out past the edge: trampolines, springs, bumpers and gusts help; rocks, birds, clouds and mud don't. Score in metres; the best is saved; hearts raise fun. Physics is shared by each life stage (Big Blorbus is heavy: barely bounces, rolls far, ploughs through birds and smashes rocks); every look has its own flight, trail, landing and shout.
- **GUESS is gone.** The Play menu is four games in four big cells: MOVE | RUN, YEET | POP.
- **Renamed:** DODGE is now **MOVE**, POOP UP is now **POP**.
- **Feed is a meal, every time:** no more MEAL / SNACK / DIET menu; the Feed icon just serves a meal (still refused while they're up to mischief or completely stuffed). Big Blorbus's Feed is still Orbit Catch.
- **Scrub, more dynamic:** the litter box is long now (most of the screen), floor mess in front of it at the left. Every poop is different: four shapes (nugget, swirl, log, pile), placed differently each time, and each is easy or stuck-on (1-5x the rubbing; tough ones look crusty, the toughest have flies). Rubbing wears away the poop nearest your finger, dot by dot. All easy still takes 3-5 s; on average a clean takes about twice that, never more than 5x.
- **Medicine can't be cut short:** the dose works the moment you give it, and the animation always plays out (no icon, tap, hold, growing up or the web page's Home button interrupts it).
- **YEET: no more cut-off feet.** Turned on their side, stretched or puffed up, a fella's picture could be taller than its body and was drawn into the ground; now it's always drawn above the ground line.
- **Games left alone** go home after 30 s (they used to keep the screen on for 5 minutes).
- **Bubbles currency removed:** no more floor bubbles or rewards; a found gift is now a "THANKS!" and a little happiness.
- **Overlaps fixed:** POOP UP's hint has its own card; "CLEAN!" is on a clear screen; Dodge/Run/Orbit scores are drawn on a clear screen with the rows spaced; Old friends shows "N blobs raised so far" only in a free row (never over the buttons, never with an empty log); the meter's last page clears the page dots; the dropper's PUSH sits under the tip.

## v0.06 (2026-11-09)
- **Journal (Settings, page 2):** every look you've grown is marked, sorted by stage: Lil Blob, Lil Blub, Lil Blunkus, Lil Fella, Big Blorbus, each with a got/total count. Looks you haven't met yet show "?"; tap one to see its name. Lil Blob is in from the start, and old saves fill in from your old friends and the current fella.
- **Name page:** NEW NAME and FILL IT are gone. Type your own name on the keyboard (up to 10 letters, DEL and a space key), or tap Random name to cycle through the random ones, then tap Let's goo! to start.
- **The end-of-life dropper takes more work:** squeeze and let go three times to suck up the puddle (a third each time), then shake the device three times to shake the dropper, then tap once to squeeze out a new blob. (If the motion sensor never answers, taps count as shakes after 15 s.)
- **RUN is harder:** double jump (tap in the air), birds (stay low), holes (jump them), tall pillars (double jump), and a power-up bolt (5 s faster + invincible, but holes still get you). A look-ahead test proves there's always a way through.
- **Clean icon is soap and bubbles; the litter game is now BUBBLE POP RUSH:** poop bubbles float up and away (that's the cleaning); clear bubbles hover in their way and block them, so pop the clear ones. Tapping a poop bubble splats it (a miss, redone). No splats = perfect (+1 bubble). RUN's bird is now a gull.
- **Eating is absorption now (Lil Blob and Lil Blub):** the body swells to a bit bigger than the food, wraps round it, and draws back with it inside. Stretching no longer drops the bottom row of pixels off the LCD.
- **Bubble Pop Rush look:** empty bubbles are dark (pop these), poop bubbles are greyed out (leave them), way more empty bubbles (a screenful), and the "x LEFT" counter is gone. A row of little grey poops along the top shows how many are left (each leaves a faint dot when its bubble floats away).
- **RUN:** the bird is now one steady bird with both wings spread (no flapping or blinking). 4 hearts (PERFECT) now needs 300 m and a double jump over a tall wall; one tall wall is always sent your way after 120 m if you haven't cleared one. 1-3 hearts are unchanged (12 / 35 / 65 m).
- **Lil Blob lasts 15 minutes** (was 90). **Poop pacing by stage:** Lil Blob every 3 min, Lil Blub 6, Lil Blunkus 10, Lil Fella 15, Big Blorbus 20; the first poop comes within 3 minutes. The cleaning game is tested at every stage of life.
- **No sleep in a new Fella's first 30 minutes,** even at bedtime. After that, normal night sleep hours apply.
- **Bubble Pop Rush checked for winnability:** a bubble can only be blocked by a clear bubble you can tap, no deadlock is possible, and sim players (careful, careless and button-mashing) win every board.
- **ORBIT CATCH replaces STARS (Big Blorbus, in the Feed slot):** the fella is a little planet; a satellite circles it on one of two orbits, tap to hop orbits, catch stars, dodge rocks (3 hits = over, 30 s). Never an unavoidable rock.
- **Every look eats its own way.** Lil Blob keeps the absorb; every other look has a one-of-a-kind routine, ported dot for dot
  from the approved Eating Lab previews (`src/game/eatfx.cpp`, checked frame by frame against `art/eating/engine.js`):
  Blobbert sneezes it out (ah... CHOO!) and re-absorbs it, Mochi wraps it into a daifuku, Cheeks balloons up and floats,
  Bean rattles and hops, Bun splits open, Slosh slurps and spills, Mallow toasts over a campfire, Wobbles slinkies,
  Toasty makes a sandwich, Curly whistles like a teapot, Sprout blooms, Jelly belly-flops, Puddle glugs, SpikyBoi's head
  springs over, Marshy plays pinball (left or right wall, random each feed), Boop is a potion flask, Fubz coughs a hairball,
  Nimbus storms, Ballboi rolls in in his hamster ball and stuffs his cheeks, Puff vacuums, Loaf sploots, Dapper dines with
  a knife and fork. Chomp sounds play on the bites and gulps.
- **Big Blorbus snacks:** a good ORBIT CATCH round (3+ hearts, GREAT or PERFECT) ends with a snack, eaten their own way: Big
  Blobbert is a trampoline, Big Ballboi carries a pancake round his ball, the Alien Cat uses a tractor beam. They still never
  get hungry.
- **Fix:** the ORBIT CATCH result screen couldn't be tapped away (its clock stood still); a tap now leaves it.
- **Fubz:** the bottom of his body now meets the outline on both sides, and his open mouth is wide instead of a stray dot under it.
- **Bubble Pop Rush:** the hint now reads POP EMPTY ONLY (two lines, with a thin outline so it reads over the bubbles), and there are more empty bubbles: a row of up to 3 across the middle and another along the bottom, each on a free spot. The top is unchanged, and so are the rules.
- **Bubble Pop Rush:** empty bubbles now move for real: bubbles that land on top of each other ease apart to make room, rims that touch bounce off each other (and off the screen edges and poop bubbles), and a gentle drift replaces the old fixed sway. Poop bubbles rise and get blocked exactly as before.
- **ORBIT CATCH is now about eating planets:** the fella is a little round chomper circling a sun on the two orbits. Its mouth faces the way it's going, opens wide as a tasty planet comes up (ringed ones, ones with a moon) and gulps it with a chomp and a burst of crumbs; it gets a little fatter with every planet. Spiky planets give it a tummy ache (eyes go x_x; 3 and the round is over). A hint of who's playing: Big Ballboi rolls in his hamster ball, the Alien Cat has ears, Big Blobbert drips. Rules, timing, scoring and fairness are unchanged.
- **Level-up animation:** before the "Pick new form" screen opens, the fella swells and shrinks three times (a little bigger each time) with stars gathering round, a boing on each swell and a sparkle on the last, then a flash and the picker with its fanfare. 2.5 s; never while they're asleep.
- **Code clean-up (no change to how the game plays):** removed unused code (two functions, three sprites, a constant, a dead parameter); the display now sends only the rectangle that changed inside each band, comparing against a copy of what's on screen instead of fingerprinting all 41 KB every frame; the dot matrix and the icons are written straight into the frame; the eating routines' circle tests no longer take a square root per dot (same dots, checked against the lab). Checked with two static analyzers, address/undefined-behaviour sanitizers and a memory checker for uninitialized reads: no bugs found beyond the ORBIT CATCH one fixed above. `./sim bench` times a frame. A full copy of the code before this pass is kept as `lilfella-backup-2026-11-09-v0.06`.

## v0.05 (2026-11-05)
- Eating (Lil Blob and Lil Blub): the food drops in, they hop back in surprise, wobble slowly over, stretch their whole body
  round the food and draw back with it inside; the view zooms in (2x), the food sits inside for a moment, then softens and
  dissolves in place (a few small motes rise).
  Lil Blunkus and Lil Fella still eat in bites. (Their old mouth-open eating frames are gone.)
- The Lil Blub look "Round" is now **Blobbert**: bigger and perfectly round, just eyes (no ears, mouth, tail or legs),
  asleep and in the games too.
- Mochi is smaller (13 dots wide instead of 16), in line with Blobbert and Cheeks; its game-size version too.
- **Evolution tree:** each pick limits the next. Blobbert leads to Sprout, Bun, Curly or Slosh; Mochi to Wobbles, Mallow or
  Toasty; Cheeks to Bean, Bun or Slosh. Final forms depend on the path (see the tree page).
- New looks: Slosh, Wobbles, Mallow, Toasty (Lil Blunkus) and Marshy, Boop, Fubz, Nimbus, Ballboi (Lil Fella). Sprout moves to
  Lil Blunkus, Puff to Lil Fella, Dango is now SpikyBoi, Curly has a silly curl on top. Wobbles' finals (Jelly, Puddle) are a
  stand-in until it gets its own.
- The picked looks are packed differently in the save (the save layout is unchanged); a fella from before is re-packed on start,
  and keeps its look where the tree still has it.
- "Caught being good" (the blinking +) is much rarer: about 2 in the first hour, then every 1-2 h as a Lil Blub, 2-4 h as a Lil
  Blunkus, 4-7 h as a Lil Fella; it lasts 30 s (was 45), and stops once the TRAIN bar is full.
- **New game, RUN (for every look):** a side-scroller in the PLAY menu. They run on the spot, tap anywhere to jump crates, rocks and
  spiky mats coming from the right; it speeds up. Hearts for distance (4 hearts at 100 m).
- **New game, STARS (Big Blorbus, in the Feed slot):** four stars flash in an order, tap them back; each round adds one.
- **Big Blorbus (stage 5):** from 8 days old, a fella with a full TRAIN bar can grow into one (pick it or STAY as they are):
  Big Blobbert (Blobbert line: from Jelly or Puff), Big Ballboi (Cheeks line: from Ballboi), Alien Cat in a Tuxedo (from Nimbus or Loaf).
  They never get hungry (hunger hearts always full) and don't eat: the Feed icon opens STARS instead. Big Blobbert is wider than
  the screen's roaming room and squishes against the sides; Big Ballboi's hamster slides around inside the ball and slams into
  the wall when the ball stops. The games use the Lil Fella they grew from.
- Tree: Wobbles can also become Nimbus, Toasty can also become Marshy, Curly gets Fubz instead of Jelly.
- Night theme: the unselected icons are a clear mid grey.
- **Big Blorbus (stage 5):** from 8 days old, a fella with a full TRAIN bar can grow into one (pick it or STAY as they are):
  Big Blobbert (Blobbert line: from Jelly or Puff), Big Ballboi (Cheeks line: from Ballboi), Alien Cat in a Tuxedo (from Nimbus or Loaf).
  They never get hungry (hunger hearts always full) and don't eat: the Feed icon opens STARS instead. Big Blobbert is wider than
  the screen's roaming room and squishes against the sides; Big Ballboi's hamster slides around inside the ball and slams into
  the wall when the ball stops. The games use the Lil Fella they grew from.
- Tree: Wobbles can also become Nimbus, Toasty can also become Marshy, Curly gets Fubz instead of Jelly.
- Night theme: the unselected icons are a clear mid grey.
- **New litter game:** a side view of one litter box split into three sections (L, M, R). A poop is buried in one; tap a section
  to dig there. Digging is slow, so a wrong guess costs time (the shovel works for ~2 s, then an X). Right first time on every
  round is a perfect clean (+1 bubble). One round per poop; leaving early keeps what you got; floor mess is swept up when you finish.
- The litter box is no longer on the main screen: a full one just smells (stink at the right edge, tap it to clean), the
  fella goes in place, and mess on the floor still shows.
- Fixed: the eating zoom drew the fella a row below the bottom of the screen.
- Fixed: after a trip to the litter box a fella could occasionally stay standing beside it instead of wandering back.
- The first HELLO! asks for attention 1-2 s after the drop splats (it used to be about 90 s later).
- Look picker: "Pick new form:" above the screen (the top icons step aside), and the look's name sits a little lower.

## v0.04 (2026-11-05): hardware release
Ready-built firmware: flash `lil-fella-v0.04-merged.bin` at address 0x0 (see the README). Saves carry over.

- Icons: the litter scoop moved to the top right, medicine to the bottom left.
- Litter game:
  - it takes three swipes over a spot to uncover the poop (the litter thins with each; a hint after two; scrubbing
    back and forth counts every stroke);
  - a quick scoop tap counts even if the finger rolls a little as it lifts (before, many real taps were taken as
    raking, so the game couldn't be finished);
  - once something is uncovered and you lift your finger for a moment, the uncovered clumps blink and the top line
    alternates "TAP POOP" with the count;
  - a little more time for the fast-clean bonus.
- A fella no longer poops in their sleep (they hold it until they wake), so they don't wake up for a trip to the box
  and doze off beside it; after the box they wander back to where they were.
- Text on the full-screen pages (name, Settings, Old friends) shows the tails of g, j, p, q and y (they were cut off).

## v0.03 (2026-11-05): hardware release
Ready-built firmware: flash `lil-fella-v0.03-merged.bin` at address 0x0 (see the README), or build with PlatformIO as
before. The save carries over from v0.02 and v0.01.

- The litter box only appears when there's poop in it (or while they go to use it); the rest of the time the whole
  floor is theirs.
- Picking the device up no longer turns the screen on: a tap or the PWR / BOOT button does, and that first tap only
  wakes the screen. A poop, growing up or an ending no longer switch the screen on by themselves either.
- A gooier landing: the drop splats flat and spatters, the puddle (eyes first) pulls itself back together, springs
  up too tall, squishes and wobbles into the Lil Blob; the spattered droplets slide back in (the squeeze is now 7.6 s).
- A brand new Lil Blob stays awake for its first 2 minutes, even at bedtime, so you can look after it first.
- No more cats anywhere: bubbles (which they blow) replace hairballs as the currency, exploring replaces hunting and
  they bring back found treasures (flower, shell, pebble, berry, gem) instead of mice and birds; a goo trail replaces
  paw prints; the sounds have blob names. The attention icon is a round blob (no ears) with a !.
- Auto off: 5 Sec (default), 15 Sec or Never; Never really keeps the screen on now (dimmed after 45 s untouched).
- Faster screen updates: only the parts of the screen that changed are sent to the display.
- Smaller firmware: with sound off, the audio code isn't compiled in; leftover code and save fields from the old cat
  game are gone (the save layout is unchanged, so existing fellas carry over; the save moves to its own storage name).
- No fixed default name: every new blob starts with a random name (NEW NAME for another).
- Settings has a third page: New blob and **Erase everything** (asks first; back to the first-start clock page).

## v0.02 (2026-11-04): hardware release
Flash with PlatformIO (VS Code: open the folder, **Upload**). The save format is unchanged: a v0.01 fella carries over.

**Birth and the dropper**
- First start: a lab eyedropper (grey rubber bulb, thin glass, goo inside) hangs on the LCD. Push it and a drop
  squeezes out and falls a long way, past the clouds, to splat on the floor as a Lil Blob (6.4 s).

**Endings**
- Every life ends as a liquid. Captions: BYE BYE / THANK YOU (recycled) or OH NO and the reason. They melt into a
  puddle, the dropper comes down and waits: **press to squeeze the bulb, let go to suck them up** (a tap does both).
  It rises, shakes, then NEW BLOB.
- Endings: **Recycled** (was Retired, ~1 month of good care; keeps bubbles + bonus), **Too chonky**, **Too sick**
  (health runs out), **Too sad** (12 awake hours in a row at zero happiness), **Lost trust** (was Ran away).
- An untreated sickness now gets worse until you give medicine. Health and sadness only drop while they're awake, so
  a night's sleep is safe; time with the device off never ends a life. Simulated: 3 check-ins a day (8am, 3pm, 10pm)
  is a full life; twice a day isn't.
- No more black hole.

**Old friends**
- Settings page 2 → Old friends: the last 8 fellas with their look, name, how it ended, age and stage, plus how many
  blobs you've raised. Starting over from Settings is logged too.

**Growing up and upkeep**
- Stages: Lil Blob → Lil Blub at 90 min → Lil Blunkus at 1 day → Lil Fella at 3 days (was 2 and 7 days).
- Bedtimes by stage: Lil Blob 8pm-10am, Lil Blub 9pm-9am, Lil Blunkus 9:30pm-8:30am, Lil Fella 10pm-8am.
- First hours: 5 poops in hour 1 and 4 in hour 2; a sickness by 30 min (the medicine lesson) and another at 1-2 h;
  one sleepy nap at 45-60 min (the light lesson); 4-5 good moments in hour 1, 2-3 in hour 2. All of it eases off
  as they grow.

**Controls and screen**
- The light icon is a plain on/off switch (no menu).
- Auto off: laid flat and untouched for 5 s, the screen turns off (Settings → Auto off: FLAT 5S / NEVER).
- Settings is two pages with taller rows.
- Bubbles are no longer collected automatically; a buried one in the litter must be found before the last clump.
- Touch: the nearest target wins when two are close; every icon, page row and home-screen object is checked in the
  simulator (`./sim touchmap`).

**Games**
- Guess: the young lean toward the side they'll jump.
- Dodge: Lil Blob and Lil Blub play small; drops vary in shape and size; bigger looks get smaller, fewer drops.

**Cleanup**
- Old looks, the light menu, hard mode, the alarm sound, the black hole, the angel wings and the
  run-away walk-off are removed from the code.

Sound is still off in this build (`LF_AUDIO 0` in `src/hal/hal.h`) until the audio chip is checked on the board.

## v0.01
First labelled build.
