# Changelog

All notable changes to this recipe. Dates are `YYYY-MM-DD`.

## 1.0.2 — 2027-01-01

Only SDL3 changes. To have it, pull the recipe and build again, as in
[docs/INSTALL.md](docs/INSTALL.md#9-update-it-or-remove-it): the save, the settings and what it took from the discs stay.

### Fixed

- **On a Series S, everything was seen later at times: from the start, or after coming back from Home.** If the console took more than a
  tenth of a second to say that it had taken a picture, the next one went ahead without waiting, and stayed in the queue for good. It took 49
  milliseconds from reading the controller to the screen in 4 openings out of 8, and 49 or 66 after each time it came back from Home. Now a
  picture is not drawn until the console says so, and it takes 33: [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md#one-picture-waiting-and-no-more).

### Changed

- The documentation said that going out to Home always closes the game. It does not, if you come back to it through the console's guide:
  the match goes on where it was.

### Verified before release

- The guide, from an empty folder, up to the signed package; and updating a folder that had 1.0.1.
- On both consoles, with a package of our own, from the same SDL3 sources: opening it eight times, going out to Home and coming back six, and a
  notice lost and a picture too many, made on purpose. It is always back at 33 milliseconds.
- Updating over the version before, on both: the save and the settings, the same byte for byte.
- **Not verified:** playing it with a controller in someone's hands, and a screen at 120 Hz.

## 1.0.1 — 2026-12-27

Only the documentation changes: coming from 1.0.0, there is nothing to do.

### Changed

- It has now been played with a controller on a Series X too, and it runs well: a match of about two minutes, and the start of another.
  The game's own log of that match says 59.9 FPS, with one picture late out of 7,428. What was played is not the package that comes out
  of the recipe, but one with the same code: [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md#how-this-was-verified) says how they differ.

## 1.0.0 — 2026-12-27

First release, for Ultimate Marvel vs. Capcom 2 0.3.3.

### Included

- `x64/`: what lets the game's C, which only builds for 32 bits, run on a console that only takes 64-bit programs. A small C library, the
  memory below 4 GB, the threads, the files, SDL3's functions, and the way in as an app.
- `patches/umvc2.patch`: the shaders and the textures as the console needs them, a budget for the biggest combos, the frame counter on
  **R3**, the screen that asks for the discs, and no online play.
- `patches/sdl3-uwp.patch`: SDL_GPU over Direct3D 12 on an app's window, three images in the queue, and a warning when the console takes
  the GPU away, so that the game opens again by itself.
- `tools/`: from an empty folder to a signed package, with no path to edit.
- `package/Package.appxmanifest`, and documentation in English and Spanish.

### Verified before release

- The whole guide, from an empty folder, copying its commands one by one: from the download to a match on a Series S, with a save made on
  a PC and an update on the way. What is done in the console's portal was done with the same requests its page sends, not from a browser.
- The program that comes out of it, against UMVC2's own on a PC: 35 minutes of game with the same buttons, and the same pictures and save.
- On that Series S, the same again: a match, the four new fighters, the 28 stages and ten minutes of Versus. And its pace, going out to
  Home and coming back, closing it and opening it right after, updating it with the game open, and losing the GPU on purpose.
- **Not verified:** see the list in [docs/HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md#how-this-was-verified).
