# Lil Fella (v1.2.1)

A classic, 2-bit virtual pet for the **Waveshare ESP32-S3-Touch-AMOLED-1.8 (V2)** and
**ESP32-S3-Touch-LCD-1.83**: a 40x28 dot-matrix "LCD" in four shades of
grey, eight icons around it, and a blob drawn from hand-made graph-paper sprites.

![Lil Fella: all eleven Lil Fellas on three shelves](docs/title.png)

All eleven Lil Fellas. The game's own title screen (new in v0.09) is shown once the clock is set on a brand new device: ten of them parade past to a
looping tune; tap to start.

![screens](docs/screens.png)

![a Lil Fella out exploring the forest](docs/exploring-forest.png)

Out exploring (new in v1.1.1): a Lil Fella (Loaf) on a walk through the forest. The LCD goes with them, past trees,
mushrooms and flowers, and they come back with a treasure.

**[squishypixelstudios.com](https://squishypixelstudios.com)** has everything you need to play:

- **[Play in your browser](https://squishypixelstudios.com)**: the same game, no board needed.
- **[How to play](https://squishypixelstudios.com/instructions/)**: the buttons, care, growing up, games, settings and endings.
- **[Update your device](https://squishypixelstudios.com/#update)**: the easy way to get the latest version, straight from Chrome or Edge, and your
  pet's save is kept.
- **[Evolution tree](https://squishypixelstudios.com/tree/)**

More detail is in the [wiki](docs/wiki/Home.md), including [every status effect](docs/wiki/Status-Effects.md) with
pictures and [POP](docs/wiki/POP.md), the bubble shooter.

## Boards
| | AMOLED-1.8 | LCD-1.83 |
| --- | --- | --- |
| PlatformIO environment | `amoled18` | `lcd183` |
| ready-built image (in `firmware/`) | `lil-fella-v1.2.1-amoled18-merged.bin` | `lil-fella-v1.2.1-lcd183-merged.bin` |
| panel | 368x448 AMOLED | 240x284 IPS LCD (ST7789) |
| the game's picture | the whole panel | scaled to 230x280 (5 panel pixels for every 4 of the frame's, smoothed), a thin border around it |
| touch | CST816 (V2) / FT3168 | CST816 |
| brightness | panel command | backlight PWM (GPIO40) |
| buttons that wake the screen | PWR, BOOT | PWR, BOOT |

The game is the same on both, and comes out about the same physical size (about 29 x 35 mm); only `src/hal/` and the
build settings know which board it is (`src/hal/board.h` has the pin maps).

## Updating
Use **[Update device](https://squishypixelstudios.com/#update)** on the website. It installs the latest version from your browser and keeps
your pet's save. What's new in each version: [docs/CHANGES.md](docs/CHANGES.md).

## Build & flash (for developers)
VS Code + PlatformIO: open this folder, pick `amoled18` or `lcd183` in the status bar and click **Upload** (hold BOOT,
tap RESET if the port isn't found). Command line: `pio run -e lcd183 -t upload && pio device monitor` (or `-e amoled18`).
The builds are for ESP32-S3, 16 MB QIO flash, OPI PSRAM, USB CDC on boot, partitions `default_16MB`, with
Arduino-ESP32 3.3.8 and GFX Library for Arduino 1.6.9.

The ready-built images in `firmware/` are whole-flash images for a clean install, at address `0x0`
(`esptool --chip esp32s3 write-flash 0x0 <the file>`). **This erases the pet's save**: to update a device you are
already playing on, use the website.

## Touch: controller defaults
- AMOLED-1.8: no CST816 register writes, no release debounce. LCD-1.83: the CST816 is reset and read by polling at its
  defaults. On the LCD-1.83 a finger counts
  as lifted once nothing has been read for 70 ms (`TOUCH_HOLD_MS`), and a touch on the border around the picture counts
  as its nearest edge. An icon is chosen by where the finger rested over the whole press, not the first spot it touched (a fingertip lands on its edge and rolls flat, which could turn Meter into Medicine). A tap = press and release within 24 px (or 40 px for a quick tap under
  0.3 s); a long press = 1.2 s. Things on the LCD can be hit from up to 5 dots (~3 mm) away and the nearest one wins.
  All of these are at the top of `src/game/game.h` (`TOUCH_TAP_SLOP`, `TOUCH_QUICK_*`, `TOUCH_REACH`, `TOUCH_LONG_MS`).
- Touch is also polled between frames, so very quick taps aren't missed. When two things overlap, the one whose middle
  is nearer the finger wins. `./sim touchmap` checks every icon pixel, page row and home-screen object.
- The boot log says which address answered (0x15 CST816 or 0x38 FT3168); while you touch, `[touch] x,y` is printed
  (max 4 lines a second). Settings → **Touch: DEBUG** draws a ring where the controller says your finger is.
- Optional tweaks at the top of `src/hal/board.cpp`, for the 1.8: `TOUCH_KEEP_AWAKE` (disable CST816 auto-sleep +
  continuous reporting) and `TOUCH_RELEASE_DEBOUNCE` (ignore up to 2 dropped samples).
- Sound is on (`-DLF_AUDIO=1` in `platformio.ini`; with `0` the audio code isn't even compiled in): over 400 synthesised
  sounds (wet bloops, squelches and bubbles, no beeps; defined in `src/game/synth.cpp` and `src/game/scene_sounds.inc`,
  shared with the web page) for every tap, menu, refusal, scrub, game and their voice; every look has its own for
  petting, meals and trips to the box. Up to four play at once. They go through the ES8311 codec and the speaker header, on both boards. Settings → **Sound** sets the volume
  (0 = off up to 5 = max, default 2; it is quiet on purpose). The boot log says `[audio] ok`, or what failed.

## Motion sensor
Not used. The QMI8658 is put into its power-down state at boot (`[hal] imu off`) and never read; all the motion
code is gone from the game. Auto off goes by time untouched alone and lets an animation finish first; the ending
has no shakes; moving the device no longer wakes a napping Lil Blob (so no more grumpy YAWN).

## WiFi and Bluetooth
Both are off, always. Nothing in the firmware uses either radio, neither is ever started, and so nothing scans,
advertises or connects. `hal::begin()` makes sure of it at every boot and the boot log says so:
`[hal] radios: wifi off (never started), bluetooth off (never started)`.

## Project layout
| path | what |
| --- | --- |
| `src/game/` | portable game: `pet.cpp` (needs, sleep, poops, sickness), `game.cpp` (loop, care rules, lessons, save), `view.cpp` (LCD scenes, icons, animations, mini-games), `yeet.cpp` (the scrub and YEET), `pop.cpp` (POP, the bubble shooter), `eatfx.cpp` (every look's eating routine), `pages.cpp` (setup, settings, journal), `lcd.cpp` (4-shade frame + dot matrix) |
| `src/game/sprites_data.cpp` | generated from `art/sprites.js` (one character per dot) |
| `src/hal/` | board support for both boards: display, touch, IMU, RTC, NVS, audio (`board.h`: the two pin maps) |
| `sim/` | PC simulator: `make`, then `./sim shots <dir>`, `flows`, `endings`, `lessons`, `life`, `fuzz [seeds]`, `touch`, `touchmap`, `pop`, `v010` (the v0.10 fixes), `blub` (how soon a Lil Blob grows up), `wikishots <dir>` and `popshots <dir>` (the wiki's pictures), `growth`, `eat`, `tree`, `blorbus`, `journal`, `new` (sickness, medicine, scrub, YEET), `sessions <dir>` and `games <dir>` (balance playthroughs; `make simfast` builds a quicker binary for these) |
| `web/` | browser build (needs wasi-sdk): `./build.sh` makes `lil-fella.html`, the game in one file (download it and open it in a browser), and a local `lil-fella-dev.html` with developer controls. The game on https://squishypixelstudios.com is this build |
| `docs/wiki/` | the player's guide (17 pages), with pictures made by the simulator |

Rendering: a 184x224 frame of shades (1 byte each), expanded 2x to RGB565 through a small DMA strip; the palette
(classic LCD or night) is applied at that point. On the AMOLED-1.8 that 368x448 picture fills the
panel. On the LCD-1.83, whose pixels are bigger, the frame is scaled by 5/4 instead: every 4x4 block of
frame pixels becomes 5x5 panel pixels, blended by area, so each dot of the matrix is the same shape (the matrix is
lined up with the blocks) and text stays even.

## Editing the art
Change the ASCII grids in `art/sprites.js` (`X` dot, `E` eye, `M` mouth, `G` grey, `.` empty), then
`node art/sprites.js` and rebuild. `node art/sheet.js` makes a contact sheet of them all (`art/sprite-sheet.html`).
The places they walk through when they're out exploring are in the same file: each is put together from small
pieces (houses, trees, shops) standing along a strip, where `-` is a blank dot that still covers what is behind it.
