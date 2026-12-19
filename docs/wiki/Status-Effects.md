# Status effects

Everything that can be "up" with a Lil Fella: what it looks like, what causes it, what it does to them, and how to
clear it. All numbers are from the game's rules (`src/game/pet.cpp`, `game.cpp`) as of v1.2.0. Every picture is the real
game, set up in that state and photographed by the simulator (`./sim wikishots`).

**Quick finder**

| You see | It is | Do this |
| --- | --- | --- |
| Speckled body, half-shut eyes, an icon blinking by the head | [Sick](#sick) | Medicine, one dose per sickness |
| A skull blinking by the head, body not speckled | [Weak](#weak-the-skull) | Feed, clean, keep them happy |
| Zs floating up | [Asleep or napping](#asleep) | Light off; let them sleep |
| A dark screen | [Asleep with the light off](#asleep) | Nothing. Tap to see the time |
| The attention icon (bottom right) is lit | [They're calling](#calls-the-attention-icon) | Tap it to see why |
| The padlock (bottom row) is lit | [Locked](#locked) | Tap it to unlock |
| The fella walking past houses, trees or shops | [Out exploring](#exploring-and-gifts) | Wait 2-4 minutes |

For comparison, a fella with nothing wrong: clear body, eyes open, no icons lit.

<img src="img/well.png" width="184" alt="A well fella">

---

## Sick

There are three sicknesses. They **stack**: a fella can have several at once (up to 9), and each one needs its own
dose of medicine. There are the causes below, and two more. Each time they use a **full** litter box (12 poops) there
is a 1 in 10 chance they catch a bug. And a third extra meal given to a full fella brings one on (see
[Hungry](#hungry)). Both show the germ, count on the SICK total and cost trust like the others.

| | Starter bug | Hunger sickness | Light sickness |
| --- | --- | --- | --- |
| | <img src="img/sick_bug-lcd.png" width="168" alt="Starter bug"> | <img src="img/sick_hunger-lcd.png" width="168" alt="Hunger sickness"> | <img src="img/sick_light-lcd.png" width="168" alt="Light sickness"> |
| Icon by the head | a germ | a bowl, crossed out | a lit bulb |
| Cause | Every new Lil Blob catches one at 2½ to 4½ minutes old. It's the medicine lesson | Hunger reached **zero** | The light was on for more than **15%** of a night's sleep (nights of 10 minutes or more). Time [woken up](#waking-them-up) counts too: 3 wake-ups in a night is enough. They wake up sick |
| Comes back? | Only if it went by without medicine while the lessons were still on | Once per empty tummy: it re-arms when they've been fed back up to a quarter full | Every lit night |
| Counts on the Meter's SICK total | No | Yes | Yes |

**What you see:** a speckled body, eyes half shut, a shiver now and then, and the sickness's icon blinking beside the
head. With more than one, the icon cycles through the kinds and a number shows how many. The attention icon lights;
tapping it says `SICK`, or `SICK X3`.

<img src="img/sick_three.png" width="184" alt="Three sicknesses"> <img src="img/sick_call.png" width="184" alt="SICK X3">

**What it does**

- The moment a sickness starts: **-25 health** (it never finishes them off on the spot: health stops at 1) and **a
  heart of trust** (25). The starter bug costs no trust, and a Lil Blob sick from overfeeding loses half a heart.
- Each untreated sickness: **-2.5 health per awake hour**. One alone takes about 30 awake hours to end a life; stacked
  ones are faster, and a dirty floor or box adds to it (up to 3.5 an hour per sickness in all).
- While sick, good care **doesn't** restore health. Only medicine does.
- Asleep, they lose no health: a night's sleep is always safe.
- Left unanswered for 15 minutes it counts as a care mistake, and another for every further hour (the starter bug
  never counts).
- Health at zero ends the life: **Too sick**.

**How to clear it:** the Medicine icon (bottom left). One dose cures one sickness and gives **+25 health** and a little
trust. It works the moment you give it, and the animation can't be cut short: they look sick until the syringe sticks them,
then get better over a few seconds (if that was their last sickness). Then `1 MORE` (or however many are
left), or `BETTER` after the last one.

<img src="img/medicine_1-lcd.png" width="168" alt="The syringe"> <img src="img/medicine_2-lcd.png" width="168" alt="It's working"> <img src="img/medicine_better-lcd.png" width="168" alt="BETTER">

Medicine for a fella that isn't sick is refused: a shake of the head and a ×.

<img src="img/refuse-lcd.png" width="168" alt="Refused">

## Weak (the skull)

<img src="img/weak.png" width="184" alt="Weak: the skull">

**What you see:** a skull blinking beside the head, on a fella that is *not* speckled. It means health is under 20
(of 100) with no sickness to blame.

**Causes** (health lost per awake hour):

| Cause | Loss |
| --- | --- |
| Hunger at zero (before it has made them sick) | 2 |
| Mess on the floor for more than 20 minutes | 1, or 2 with three or more |
| Four or more poops in the litter box | 1 |
| Badly overfed | 1, or 3 when it's extreme |

**How to clear it:** there's nothing to cure, so medicine is refused. Health comes back at **+5 an hour** while they
are well kept: at least a third full, happiness above 30, nothing on the floor, fewer than three in the box.

Low health also shortens their life (from health 70 down) and slows their growing up a little; it never brings the next stage sooner.

---

## Asleep

| Asleep, light on | Asleep, light off | A tap in the dark |
| --- | --- | --- |
| <img src="img/asleep_light_on-lcd.png" width="168" alt="Asleep, light on, SLEEPY"> | <img src="img/asleep_dark-lcd.png" width="168" alt="Dark, Zs"> | <img src="img/asleep_dark_clock-lcd.png" width="168" alt="The time, in the dark"> |

**Bedtimes** (by the device's clock):

| Stage | Asleep |
| --- | --- |
| Lil Blob | 8:00 pm to 10:00 am |
| Lil Blub | 9:00 pm to 9:00 am |
| Lil Blunkus | 9:30 pm to 8:30 am |
| Lil Fella, Big Blorbus | 10:00 pm to 8:00 am |

A brand new Lil Blob's bedtime waits 30 minutes, so one made at night can be looked after first.

**What it does**

- Hunger and happiness barely drop, health doesn't drop at all, and they hold their poop until morning.
- **They want the light off.** Asleep with it on, the attention icon lights and says `SLEEPY`. Leaving it on for 15
  minutes is a care mistake; for more than 15% of the night, [light sickness](#sick) in the morning.
- With the light off the screen is dark, with only the Zs. Nothing
  can be touched, but a tap shows the time.
- A hungry fella (under 40% full) wakes for a meal when you tap Feed, and dozes off again. That's free.
- Growing up waits until they're awake with the light on.
- In the morning they wake and the light comes back on by itself.

### Waking them up

<img src="img/wake_ask-lcd.png" width="168" alt="WAKE UP? A broken heart beside TRUST, YES and NO">

Tap Feed (when they aren't hungry) or Play while they're asleep for the night, and the screen asks `WAKE UP?`. NO
lets them sleep. YES wakes them: a broken heart floats up off them, they grumble `GRR!`, then they eat or the Play
menu opens. They stay up while you feed them or play, and fall asleep again half a minute after you leave them be.

It costs trust, more each time in the same night:

| Wake-up that night | Trust lost | In all |
| --- | --- | --- |
| 1st | 6 | 6 |
| 2nd | 14 | 20 |
| 3rd | 22 | 42 |
| 4th | 30 | 72 |

Wake-ups alone never take trust past 85 lost. While they're up in the night, games and petting win no trust back.

A broken night is bad for them too. Each wake-up costs a twentieth of their night's sleep (half an hour for a Lil
Fella), and the time they're up counts like
time with the light on, so **3 wake-ups in a night and they wake up with [light sickness](#sick)**.

**Up all night?** After the 3rd wake-up of a night, the time (tap the screen) blinks `12:00`, like an old video
recorder nobody set: surely the clock is wrong. The next morning the attention icon asks `CLOCK?`, and tapping it opens
the clock page, headed `UP ALL NIGHT?`. Set the clock (OK, even if nothing changed) and they say `THANKS!`: it was the
clock's fault, and the trust that night cost comes back. That works once in a fella's life, and the question goes when
the next night starts. The morning after 2 or more wake-ups they have a joke about it waiting on the attention icon too.
(In the browser the clock is the computer's, so there's nothing to set: `CLOCK?` just asks why you were both up.)

A daytime nap is different: Play is refused with `ZZZ` and there's nothing to ask.

<img src="img/zzz_refusal-lcd.png" width="168" alt="ZZZ">

## Napping (in the day)

<img src="img/nap.png" width="184" alt="A daytime nap">

Looks the same as night sleep, but it's the day. Only one thing causes it:

| Cause | Ends when |
| --- | --- |
| **The test nap:** every Lil Blob gets sleepy at 6 to 9 minutes old (the light lesson) | After 10 minutes, or about 7 with the light off. If you didn't turn the light off while they slept, another nap comes 3 minutes after they wake, until you do |

Once the light lesson is learned there are no more daytime naps, for the rest of their life.

> **There is no energy.** Until v0.10 they had a hidden energy level: every game used some up, under 12 (of 100) they
> fell asleep, and under 10 they refused to play (`TIRED`). A young fella needs a lot of games to stay happy, so one
> that was played with properly was asleep much of the day. Energy is gone: **games are free, play as many as you
> like**, nothing wears them out, and they never nap from tiredness. Turning the light off in the day no longer
> sends them to sleep either; it just makes the room dark.

A napping fella can't be played with or petted.

## Calls (the attention icon)

The attention icon (bottom right, a blob with a `!`) lights when they need something. Tap it and the LCD says what.
If several things are wrong it names the most urgent, in this order:

| Says | Means | Picture | Fix |
| --- | --- | --- | --- |
| `HUNGRY` | Under 15% full | <img src="img/hungry.png" width="150" alt="HUNGRY"> | Feed |
| `BORED` | Happiness under 15 (only while awake) | <img src="img/bored.png" width="150" alt="BORED"> | Play, or pet them |
| `SICK`, `SICK X2`... | One or more [sicknesses](#sick) | <img src="img/sick_call.png" width="150" alt="SICK X3"> | Medicine |
| `MESSY` | Anything on the floor, or 3 or more in the box | <img src="img/messy.png" width="150" alt="MESSY"> | Clean (the soap, or tap the box) |
| `SLEEPY` | Asleep with the light on | <img src="img/asleep_light_on.png" width="150" alt="SLEEPY"> | Light off |
| `CLOCK?` | The morning after 3 or more [wake-ups](#waking-them-up) in a night | | Tap it and set the clock: the night's trust comes back (once a fella) |
| `UPSET` | Trust is low (see below) | <img src="img/upset.png" width="150" alt="UPSET"> | Look after them; it mends slowly |
| `HELLO!`, `CHECK ME` | A first-hour lesson: a Lil Blob asking you to try an icon | <img src="img/lesson_hello.png" width="150" alt="HELLO!"> | Tap the icon it wants |

When nothing is wrong the icon is off, and tapping it shows nothing.

A HUNGRY, BORED, MESSY, SLEEPY or SICK call left for **15 minutes** is a care mistake, and one more for every further
hour.

### Hungry

- **At zero:** [hunger sickness](#sick), trust drains fast, and they lose weight.
- **Under 20%:** trust drains, and they age 35% faster.
- Food given when all four hunger hearts are already full is overfeeding: a little health and happiness lost each time,
  and weight gained (see [Overfed](#overfed-hidden)). They eat two extra meals, and the screen says `FULL` after the
  second. A third makes them [sick](#sick). After that they refuse food (`FULL` again) while all four hearts are full.
  The count starts again at the first meal after they drop below three hearts.

### Bored, and sad

<img src="img/meter_happy_zero-lcd.png" width="168" alt="HAPPY: no hearts">

- **Happiness under 20:** they age 35% faster. **Under 10:** trust drains.
- **At zero, awake:** sadness builds, 10 minutes at a time. After **6 hours** in a row there's a sad sound. After
  **12 hours** in a row the life ends: **Too sad**.
- Getting them back up to **half happy** clears the sadness completely. Sleep doesn't count toward it.
- There's no picture for sadness on the home screen: check the Meter's HAPPY page. No hearts at all is the danger sign.

### Messy

- **How often:** one trip to the box leaves 1 poop, sometimes 2, and now and then 3. Awake, a Lil Blob goes every
  3 minutes (it's only a Lil Blob for about an hour). After that: Lil Blub every 2 hours (about 9 poops a day),
  Lil Blunkus every 3 hours (about 6), Lil Fella every 4 hours (about 5) and Big Blorbus every 5 hours (about 4).
  Asleep, they hold it until morning.
- **Three poops in the box:** they call you (MESSY) and trust starts to drain. **Four or more:** health drains too.
  A **full box** (12) drains trust fastest, and can give them a bug.
- **Every look has its own trip to the box** (Dapper sits on it like a toilet, flushes, and washes his hands after: he cleans up after himself, so his box never needs cleaning, SpikyBoi sticks his cactus in the ceiling, Puddles pours itself over the wall and back...). A protest on the floor is a grumpy squat where they stand.
- **Floor mess older than 20 minutes:** health and trust drain, faster with more of it.
- A content fella always uses the box. One that's upset (trust lost past 75 with two or more already in the box, or
  past 85 whatever the box) goes on the floor in protest, with a grumble.
- **Every poop stays in the box until it's cleaned**, up to 12. Past six the pile becomes a swaying tower, with a
  flag on top at 10. Even one poop smells and draws a fly: 2 stink lines for 1-2 poops, 3 for 3-4, 4 from 5; 1 fly for 1-2 poops, 2 for 3-5, 3 for 6-8, 4 for 9-10 and 5 from 11. More poop is more scrubbing: about 2 s for one, and a
  second more for each one after it. Each poop leaves the box the moment it is scrubbed away, so a scrub left
  part-way leaves a smaller pile.

### Upset (trust)

<img src="img/meter_trust-lcd.png" width="168" alt="TRUST: two hearts">

Trust is the Meter's TRUST page. It's lost through neglect, by the hour, asleep or awake, and the causes add up.
It's lost all at once by [waking them up in the night](#waking-them-up).

| Neglect | Trust lost an hour |
| --- | --- |
| Hunger at 0 | 3.25 |
| Hunger below 20 | 1.25 |
| Fun below 10 | 3.25 |
| A floor mess left more than 20 minutes | 1.25 for 1 pile, up to 5.25 for 4 |
| Poops in the litter box | 1.25 for 3, 2.5 for 4 or more, 6.5 when full (12) |
| Health below 10 | 6.75 |

With everything wrong at once (starving, bored, four piles on the floor, a full box and frail) that adds up to a heart (25) an hour.

Each new sickness also takes a whole heart at once (not the starter bug).

| Trust lost | What happens |
| --- | --- |
| Over 75% (less than 1 heart left) | A sad sound; the attention icon says `UPSET`; they may poop on the floor |
| 85% | Another sad sound; they always poop on the floor |
| 100% | The life ends: **Lost trust** |

Trust is out of 100, and each heart on the TRUST page is 25 of it, shown to the nearest quarter heart. A new Lil Blob
starts at half (two hearts): they don't know you yet, and petting and play build it up. It comes back
at about 5 points an hour while they're well kept. Each pet gives back half a point, up to 25 pets in half an hour (see
[Caring for Your Fella](Caring-for-Your-Fella.md#fun-and-happiness)). Playing and medicine (5 points a dose) give some back
straight away too. Feeding gives none back, whatever the food. Lost trust also shortens their life (it is used up to 80% faster at the worst).

---

## Locked

<img src="img/lock_ask-lcd.png" width="168" alt="LOCK?"> <img src="img/lock_shut-lcd.png" width="168" alt="The padlock shuts"> <img src="img/locked.png" width="184" alt="Locked: the padlock stays lit">

**Cause:** you tapped the padlock and answered YES.

**What it does:** they don't age, don't grow into the next stage and can't die, of anything. Everything else carries
on: they still get hungry, messy, sick and sleepy, and still call for you. The padlock stays lit.

**How to clear it:** tap the padlock again (`UNLOCK?`). Life goes on from where it stopped: health, trust,
weight and sadness are exactly as they were. A badly neglected fella is still in trouble when you unlock, so look after
them first.

## Exploring, and gifts

<img src="img/exploring-lcd.png" width="168" alt="EXPLORING"> <img src="img/gift-lcd.png" width="168" alt="GIFT!">

From Lil Blunkus on, a content fella (happiness 30 or more, a quarter full or more, health 30 or more) slips out
every 1½ to 4 hours. Never in their sleep hours: no trip starts in the last 5 minutes before bedtime, and one that is
still going at bedtime ends there (they come home and go to sleep).

- **While they're out** (2 to 4 minutes): the LCD shows them on their walk, through a neighbourhood, a forest or a
  city (see [Exploring and Gifts](Exploring-and-Gifts.md#where-they-go)). Feed, Play and Medicine answer `EXPLORING`
  (Clean still works: the mess can be cleaned up while they are away). The attention icon stays off.
- **When they're back:** often with a wrapped gift, bottom left. Inside: a flower, a shell, a pebble, a berry or, rarely, a gem.
  The healthier they are, the more often they find something (55% of trips at health 0, 95% at full health).
- **Tap the gift** to open it: the lid pops off and the treasure rises out (the screen says what it was, `A SHELL` say, and they like that). It waits until you do.

## Overfed (hidden)

There's nothing to see. Weight is tracked out of sight; food given to a fella whose hunger hearts are all full adds to
it quickly. Far too much for far too long drains health, shortens their life, and in the end is one of the endings:
**Overfed**. Games work a little of it off.

---

## How a life ends

Each ending starts with a caption, then they melt into a puddle and the dropper comes down for it.

<img src="img/ending_caption-lcd.png" width="168" alt="OH NO"> <img src="img/ending_melt-lcd.png" width="168" alt="TOO SICK"> <img src="img/ending_dropper-lcd.png" width="168" alt="PUSH">

| Caption | Cause | The status effect behind it |
| --- | --- | --- |
| `TOO SICK` | Health reached zero | [Sick](#sick), [Weak](#weak-the-skull) |
| `TOO SAD` | 12 awake hours in a row at zero happiness | [Bored, and sad](#bored-and-sad) |
| `NO TRUST` | Trust ran out | [Upset](#upset-trust) |
| `OVERFED` | Weight reached its limit | [Overfed](#overfed-hidden) |
| `THANK YOU` | Old age, about a month (sooner with poor care) | None: a good life |

None of these can happen while they're [locked](#locked) or while they're asleep (health and sadness only build
awake). They can happen while the device is off: time passes for them at the same rate, and the ending plays when the
device is next switched on.
