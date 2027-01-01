# Ultimate Marvel vs. Capcom 2 on Xbox — the UWP port

How to take [Ultimate Marvel vs. Capcom 2](https://github.com/djultra64/UMVC2) (UMVC2), djultra64's PC port of *Marvel vs. Capcom 2*
(Dreamcast, 2000) with 60 fighters, and run it **on an Xbox Series X or Series S in Developer Mode**, from your own discs.

*(Español: [README.es.md](README.es.md))*

It is not an emulator. UMVC2 is the game's program turned back into C, and that same C is what is built here for the console. It runs in
16:9 and at 59.94 FPS, the Dreamcast's speed, and with the same buttons pressed it gives the same picture, the same sound and the same
save as on a PC. The one thing it does not have is online play.

**To build it and install it: [docs/INSTALL.md](docs/INSTALL.md)**, from an empty folder to the game on the console.

## Which console this was tested on

**An Xbox Series S and an Xbox Series X**, both in Developer Mode. On 2026-12-27 it was played with a controller on both, and it runs
well:

- **Series S** — two matches of about two minutes each.
- **Series X** — a match of about two minutes, and the start of another.

On both, driven from a computer, it has also gone through its menus, the four new fighters and the 28 stages, and what came out was
compared with the PC program's: the pictures, the sound and the save. What is still to be tried is
[in this issue](https://github.com/jajdp/umvc2-xbox/issues/2): if you try any of it, say so there.

## What is here

| | |
|---|---|
| `tools/` | Three scripts that go from an empty folder to a signed package: they download, build and package, with everything in the exact version this was tested with. And the ones they lean on |
| `x64/` | What stands between the game, which is a 32-bit program, and the console, which only takes 64-bit ones |
| `patches/` | What changes in UMVC2 and in SDL3, the library it draws and sounds through |
| `package/` | The manifest. There is nothing to edit in it |
| `docs/` | [The step-by-step](docs/INSTALL.md), [how it works](docs/HOW-IT-WORKS.md), [the exact versions](docs/DEPENDENCIES.md) and [the package's images](docs/ASSETS.md), in English and Spanish |

## What is **not** here

No disc, nothing taken out of one, no built program, no package, no artwork and no signing certificate. The package you build does not
carry anything from your discs either: they go straight from your PC to your console. See [`NOTICE.md`](NOTICE.md).

## What you need first

| | |
|---|---|
| A PC | With Windows 10 or 11, Git, Python 3 and Visual Studio 2022. [INSTALL.md](docs/INSTALL.md) says which parts of it |
| Your own two discs | For the Dreamcast: *Marvel vs. Capcom 2*, from the United States, and *Capcom vs. SNK 2*, from Japan, which is where the new fighters and stages come from |
| An Xbox | Series X or Series S, in Developer Mode |

## What it had to solve

These are the things that cost time. The recipe already deals with all of them:

| | Symptom | Fix |
|---|---|---|
| 1 | The game only builds for 32 bits, because it keeps addresses in 32-bit slots, and the console only takes 64-bit programs | The same C, built with 64-bit instructions and 32-bit pointers, a mode GCC has for Linux. What it asks of the system goes through a layer of our own, in `x64/` |
| 2 | Everything is black, and nothing says why | The console's driver compiles the big pixel shader wrong when it gets it in the old format, DXBC. It now gets it in the new one, DXIL |
| 3 | What is translucent is missing: the menu's glow, the clock's numbers | The console only reads the first element of a `StructuredBuffer` as SDL3 hands it over. They are now read byte by byte |
| 4 | Fights stutter: 9 ms to prepare each picture | Every texture whose rows were not a multiple of 256 bytes made SDL3 create a buffer. They are now, and it takes 1.9 ms |
| 5 | On a Series S, a triple hyper combo arrives late: 32 ms, and there are 16.7 | The game counts beforehand how much there is to draw, and what goes past that console's budget is drawn smaller for a second |
| 6 | Now and then, just after opening it, the picture freezes for good | Three images in the queue instead of two, and four seconds of waiting if the one before has just been closed. And if the console takes the GPU away, the game opens again by itself |
| 7 | SDL3 for the console can wait forever as it opens the sound, and the game with it | It was waiting for a thread that was waiting for it. Our copy tells them apart |
| 8 | On a Series S, everything is seen 17 ms later at times, or 33: from the start, or after coming back from Home | If the console took long to say that it had taken a picture, the next one went ahead without waiting, and stayed in the queue for good. Now it is not drawn until the console says so |

[HOW-IT-WORKS.md](docs/HOW-IT-WORKS.md) has the detail, and [how it was checked](docs/HOW-IT-WORKS.md#how-this-was-verified).

## Credits and license

**Almost none of what makes this work is ours.** This repository is a recipe that glues together other people's work; without any one
of these pieces there would be no port at all.

| What it does | Who made it | License |
|---|---|---|
| **[Ultimate Marvel vs. Capcom 2](https://github.com/djultra64/UMVC2)** — the game: its PC port, the new fighters, the stages, the renderer | **djultra64** | AGPL-3.0 |
| **[mvc2-naomi-dc](https://github.com/gibletto/mvc2-naomi-dc)** — the decompilation and the PC port all of it starts from | **gibletto** and contributors, among them Paul Connolly, Giblet, catallo, HASJ and matijaerceg | AGPL-3.0 |
| **[SDL3](https://github.com/libsdl-org/SDL)** — the window, the picture, the sound and the controllers | **Sam Lantinga** and contributors | zlib |
| **[SDL3-UWP](https://github.com/XboxEmulationHub/SDL3-UWP)** — SDL3 on the Xbox | **SternXD** and **worleydl**, of Xbox Emulation Hub | zlib |
| **[libchdr](https://github.com/rtissera/libchdr)** — reads the discs, with the [LZMA SDK](https://www.7-zip.org/sdk.html), [miniz](https://github.com/richgel999/miniz) and [Zstandard](https://github.com/facebook/zstd) | **Romain Tisserand**; Igor Pavlov; Rich Geldreich, RAD Game Tools, Valve and Tenacious Software; Meta Platforms | BSD-3-Clause; public domain; MIT; BSD-3-Clause |
| **[dr_libs](https://github.com/mackron/dr_libs)** — FLAC, WAV and MP3 | **David Reid** | public domain, or MIT-0 |
| **[dlmalloc](https://gee.cs.oswego.edu/dl/html/malloc.html)** — hands out the memory | **Doug Lea** | public domain |
| **[GCC](https://gcc.gnu.org/)**, in [the build by Brecht Sanders](https://winlibs.com/), and **[LLVM](https://llvm.org/)**, in [the one by Martin Storsjö](https://github.com/mstorsjo/llvm-mingw) — the compilers. They are not in the package | the GCC and LLVM contributors | GPL-3.0; Apache-2.0 with the LLVM exception |

**The layer in `x64/`, our changes in the patches, the scripts and this documentation** are by **Recompilaciones**, under the same
license as UMVC2, the [GNU AGPL-3.0](LICENSE). What `patches/sdl3-uwp.patch` adds to SDL3 can also be used under SDL3's own.

None of these people made this version for the Xbox. If something fails on the console,
[say so here](https://github.com/jajdp/umvc2-xbox/issues), and not to them.

*Marvel vs. Capcom 2* and *Capcom vs. SNK 2* belong to Capcom, Marvel and SNK. This project is not affiliated with them, with Sega, with
Microsoft or with the authors of the projects above, and it distributes nothing taken from the games; what it does carry of other
people's work is measured in [`NOTICE.md`](NOTICE.md). Rights holders can write to **jajdpmail@gmail.com**.
