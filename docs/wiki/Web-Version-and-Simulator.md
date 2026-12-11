# Web Version and Simulator

Lil Fella can also run without a board.

## Web version

Play it in your browser at **https://squishypixelstudios.github.io/lilfella/**. Nothing to install and no board needed: your fella is saved in that browser.

The web version starts with Auto off set to Never, so the screen stays on while you watch. Its clock is your computer's clock, so there is no clock to set.

The page is built from the project's source each time the game changes (the web build script in the `web` folder, which needs the WASI SDK).

The web version runs the same game logic as the device, so the mechanics on this wiki apply to it too.

## Simulator

The project has a PC simulator for testing. It is built with `make` in the `sim` folder. It can take screenshots of the screens, run through the endings, and run long life-cycle tests at speed. It is aimed at the people who make the game, not at players.

If you are a player who just wants to play, you do not need it. Use a real board or the web version.
