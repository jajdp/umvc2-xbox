# How it works

*(Español: [HOW-IT-WORKS.es.md](HOW-IT-WORKS.es.md))*

## The path, script by script

| Script | What it does |
|---|---|
| `preparar.ps1` | Fetches UMVC2 and SDL3 for the Xbox, each at one commit, puts our patch in each and the layer of `x64/` in UMVC2, and brings the two compilers |
| `compilar.ps1` | Builds SDL3 with Visual C++, and has `construir.py` build the game: its 907 files of C with GCC, the layer with clang, and both in one program with LLVM's linker |
| `empaquetar.ps1` | Puts the program, SDL3 and the licenses together, with your certificate's name and the version in the manifest; draws the images that are missing (`imagenes.ps1`), and packs and signs |

What they share is in `comun.ps1`: where each thing goes, how Visual Studio and Python are found, and how each step leaves its log.

## A 32-bit program on a console that only takes 64-bit ones

UMVC2 is only built for 32 bits, and [its own guide](https://github.com/djultra64/UMVC2/blob/0.3.3/ports/README.md) says why: the game
keeps addresses in 32-bit slots, inside structures whose size cannot change, because the code all around counts on it. It also puts the
Dreamcast's memory at one fixed address, `0x0C000000`. The Xbox only takes 64-bit programs.

GCC has a mode, `-mx32`, whose code uses the 64-bit processor with 32-bit pointers. It is meant for Linux, but what it writes can also
be an object that Windows' linkers take. So the game's C is the same, and what had to be written is the border with the system, which is
a 64-bit one:

```text
the game and its PC port ──gcc -mx32 -mabi=sysv──▶ one object, which asks for x32_fopen, x32_SDL_...
the layer, x64/ ───────────clang─────────────────▶ what gives it all of that, and the way in on the console
the two ───────────────────lld───────────────────▶ umvc2.exe ──▶ SDL3.dll ──▶ Direct3D 12
```

| Rule | Why |
|---|---|
| The game's C sees neither Windows nor Linux, only the small C library of `x64/include` | That way everything it asks of the system is in sight. They are 323 functions |
| Those functions are renamed, with `x32_` in front, and the layer gives them with the System V calling convention | It is the only one GCC allows in this mode |
| No pointer goes over to the game without checking that it fits in 32 bits: that is what `LOW()` is | One cut short would fail in silence. This way the program stops, and says where |
| All the memory comes out of a zone of our own, 1 GB at `0x20000000`: the game's, the port's and SDL3's. It is the first thing the program asks for, along with the Dreamcast's | The console hands out nearly everything above 4 GB, but it does give a low address to whoever asks for it |
| The game's code only runs on stacks of that zone. What Windows or SDL3 call from their own threads changes stack first | It also keeps in 32 bits the addresses of its local variables |
| The program is linked low, at `0x10000000`, and the variables with a fixed address in the Dreamcast's memory are built with that address in full. Every build checks that none is left relative to the program | An app gets loaded somewhere else, even if it asks not to |

And what this mode of GCC does wrong on Windows, for whoever tries it somewhere else:

| What you see | Why | What is done |
|---|---|---|
| The compiler crashes in six files | It is its vectorizer | `-fno-tree-vectorize`, in the port's own code |
| After joining two objects, an address leads somewhere else | They have `.refptr` tables with the same name | `-mcmodel=small -fno-pic`, which makes none |
| `printf` writes garbage | The game's object and the layer both had one | Only the way into the game's object is left in sight (`objcopy -G port_main`) |
| The linker does not know a relocation | GNU uses number `0x11` for addresses with a sign | It becomes `ADDR32`, which is worth the same below 2 GB |

**When it crashes.** This GCC does not write, in this mode, the tables Windows goes back through a program's calls with. So for the
game's part the report looks on the stack for addresses that come right after a call, and it says `maybe from` in front of them, because
it may be wrong.

## What changes in UMVC2

`patches/umvc2.patch`, in 18 files. Nearly all of it only counts in this build or on the console:

| Where | What |
|---|---|
| `naomi_board.c`, `naomi_state.c`, `state_watch.c`, `diag.c`, `stage_audio_vfs.c`, `dc_image.c` | What spoke to Windows or to Linux, through the layer |
| `rd_gpu.c`, `rd_gpu_count.hlsl` | The four changes in how it draws, and the budget. They are below |
| `main_sdl.c` | **R3** shows and hides the frame counter, and it is remembered. On the console it starts shown |
| `dm0c_menu.c`, `dm0c_host.c`, `dm0c_host_draw.c`, `port_menu.h`, `options_host.c` | Without online play: **Online Mode** is dim, and says why. And the exit speaks of Home, and not of Windows |
| `setup_screen.c`, `setup_view.c` | The screen that asks for the discs says where to leave them, and does not offer the system's file picker, which would show files the game cannot open |
| `input_sdl.c`, `input_sdl.h` | Two simulated controllers, for the tests |

**There is no online play** because it goes through network sockets that this build does not have.

## What changes in SDL3

`patches/sdl3-uwp.patch`, in 10 files. SDL3 for the Xbox comes without the part UMVC2 draws with, SDL_GPU:

| What | Why |
|---|---|
| SDL_GPU over Direct3D 12, on an app's window | An app has no desktop window |
| `d3d12.lib` and `dxgi.lib`, linked | An app can only load by name the libraries that come in its package |
| Three images in the queue instead of two | With two, the picture froze ([below](#when-the-console-takes-the-gpu-away)) |
| One picture waiting, and never more | Each one more is seen 17 ms later ([below](#one-picture-waiting-and-no-more)) |
| It tells the game if the GPU is lost, or if it goes 5 seconds without moving on | So that the game can open again |
| Locks made with SDL3's own memory | They came from above 4 GB |
| How many times a second the screen changes | It said 0, and the game did not know what pace to keep |
| The keys, the right way round | They came reversed: pressing one said it had been let go |
| Opening the sound without waiting for itself | WASAPI's thread asked itself for something and waited for the answer. Here it was never seen: the change was in from the start |

## What is drawn wrong, and nothing says so

None of these gives an error, and none happens on the PC this was made on, with an NVIDIA card:

| What you see | Why | What is done |
|---|---|---|
| Everything black | The console's driver compiles the big pixel shader wrong when it comes in DXBC, the old format, and throws every pixel away | The same shader in DXIL, with the `dxc` that comes with Windows' SDK |
| The menu's glow, the clock's numbers and the line of the power bar are missing | SDL_GPU hands buffers over without the size of their elements, and the console then reads only the first one of a `StructuredBuffer` | `ByteAddressBuffer`, which needs no size |
| 9 ms to prepare each picture, and at times 28 | A texture whose rows are not a multiple of 256 bytes makes SDL3 create a buffer, and there are some 50 per picture | Rows at 256 bytes: from 9.1 to 1.9 ms |
| A long wait on opening it | Out of the 155 pipelines, five take over a second each. Making all of them at once is worse, 19.5 s: the driver puts them in line | Only those five go at once: 5.3 s |

## The biggest combos, and each console's budget

When translucent drawings cross, UMVC2 puts them in order pixel by pixel, one pass per layer, up to twelve. What it costs grows with
the square of the layers, and a triple hyper combo that fills the screen has many: on a Series S, 32.1 ms, when there are 16.7.

UMVC2 already knew, before drawing, how many pieces fall on each part of the screen. Out of that count comes how much work there is, and
the time the GPU takes goes up with it nearly in a straight line: 5.7 ms plus 0.19 for each unit on a Series S; 2.1 plus 0.11 on a
Series X. So each console has a budget, 25 units and 75. A picture that goes past it, and those of the second that follows, are drawn at
1708×960 instead of 2562×1440, and the last filter takes them to the screen's size either way.

| On a Series S, ten minutes of Versus | Without a budget | With it |
|---|---|---|
| Pictures of over 16.7 ms | 39 | None |
| The longest | 22.0 ms | 13.2 ms |
| Time at 960 lines | — | 12% |

On a Series X, less than 1% of the time. It is decided by what there is to draw, and not by the clock: the same match changes size at
the same pictures every time, and that is what lets a console be compared with a PC. It only works with **Resolution** on **auto**.

## When the console takes the GPU away

Now and then the game opened, showed the title's animation and stood still for good, without any error: the GPU's queue had stopped. It
only happened on opening it over another copy of itself that was still ending, which is what the console does on updating it, and on
coming back from Home. With two images in the queue, once the opening animation is over, the system holds one of them and the screen the
other, and the GPU has nowhere to draw.

There are three defenses:

| | |
|---|---|
| **Waiting for the one before.** Each second the game writes down the time in `umvc2-alive.bin`. If the one before was alive less than 4 seconds ago, it waits for what is left of them before touching the GPU | None on an ordinary start |
| **Three images** in the queue | With two, it froze in 5 out of 14 updates with the game open. With three, in none out of 26 |
| **Opening again.** If the GPU is lost, or goes 5 seconds without moving on, the game asks the console to open it again. After three times in a row, the fourth one closes it | Tried on purpose, on both consoles |

## One picture waiting, and no more

Three images in the queue are there to have somewhere to draw, not to wait in line. The console gives a notice each time it takes a
picture, and the next one waits for it, so that there is never more than one waiting: from reading the controller to the screen it takes
33 milliseconds, two changes of the screen.

**Up to 1.0.1, if the notice took more than 100 milliseconds, the picture went ahead without it.** The notice came later, and was one too
many: from then on two pictures waited instead of one, or three, and everything was seen 17 or 33 milliseconds later. It happened on a
Series S, at times on opening the game and nearly always on coming back from Home.

**Now a picture is not drawn without its notice.** If none comes in a whole second, one goes ahead all the same, in case the notice was
lost. And if there is still one too many for twenty pictures in a row, the notice that is left over is used up, and the queue goes back to
one.

Measured on 2027-01-01. What the controller and the television add is not counted:

| From reading the controller to the screen | Series S | Series X |
|---|---|---|
| 1.0.1, just opened | 33 ms; in 4 openings out of 8, 49 | 20 to 33 ms |
| 1.0.1, each time it came back from Home, six in a row | 49, 66, 49, 49, 66 and 49 ms | 33 ms |
| 1.0.2, just opened, and after the same | 33 ms | 33 ms |

## The discs

The package has nothing of the game's. On its first start it makes `LocalState\disc`, and when it finds the two discs there it takes
from each what it needs, with the code UMVC2 has for that, and leaves it in `LocalState\data`: 831 files, 284 MB. From then on it does
not look for them. The new fighters and stages come from *Capcom vs. SNK 2*; everything else, from *Marvel vs. Capcom 2*.

## How it runs

Measured on 2026-12-27, on a 1920×1080 screen:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| 100 seconds: menus and a match | 59.9 FPS, with 3 late pictures, apart from the half second below | 59.9 FPS, with 2 late pictures |
| Preparing each picture | 2.0 ms | 1.8 ms |
| The longest the GPU took with one, in Versus | 13.2 ms | 11.7 ms |
| Sound that did not get there | None. 9 gaps, all in the first second | None. 2 gaps |
| Taking what it needs from the discs | 11 s | Not measured |

**On a Series S the picture stops for half a second**, one or two seconds after the first one, on every start: it is when Capcom's logo
is up. It also does the first time the console's guide, or a notice, comes up over the game. No way has been found to avoid it.

**Move List**, in the pause, is what gives UMVC2 the most work: some 15 ms of processor for each picture, when a match takes 2. The same
happens on a PC with UMVC2's own program. Even so, on a Series S it runs at 59.9 FPS.

## What it leaves on the console

In `LocalState`, which the portal's **File explorer** shows:

| | |
|---|---|
| `savegame.bin`, `umvc2.cfg` and `umvc2_colors.json` | Yours: the save, the settings and the colors you have made |
| `mods\` | For your own music, stages and fighters |
| `disc\` | Where the two discs go |
| `data\` | What the game took from them |
| `umvc2.log`, and `umvc2.old.log` | What the game says, in the last start and in the one before |
| `umvc2-64.log` | What the layer says: how much room is left, which console it is, and if the GPU was lost |
| `umvc2-frames.log` | The pictures that came late |
| `umvc2-crash.txt` | If it crashed, where it was. The addresses are looked up in `build\umvc2.map` |
| `umvc2-alive.bin`, `umvc2-gpu.txt`, `umvc2-stdout.txt` and `umvc2-stderr.txt` | What it needs to know how the one before ended, and what the libraries say |

## Switches for trying things

They are environment variables, and on the console they go in a text file, `LocalState\umvc2-env.txt`, one per line, as `NAME=value`.
Without it, everything is as it should be. UMVC2's own work too: `MVC2_FRAMES`, `MVC2_PRESS`, `MVC2_SHOT`, `MVC2_WAV` and many more are
how it was compared with a PC. These are ours:

| | |
|---|---|
| `MVC2_GPUBUDGET=25` | Another budget; `0`, none |
| `MVC2_GPUTIME=gpu.log` | Waits for the GPU on every picture, and writes down how long it took and how much there was to draw |
| `MVC2_GPUBREAK=lost:900` or `stopped:900` | On picture 900, has the GPU be lost, or stop, to see that the game opens again |
| `MVC2_GPUDEBUG=1` | Direct3D 12's validation. On the console it works |
| `MVC2_PIPETHREADS=0` | Makes the five slow pipelines one after another, and not at once |

⚠ With `MVC2_SHOT`, on the console, `MVC2_SHOTVIEW=1` too. And to measure its pace, no screenshots: each one makes pictures late.

## How this was verified

**The recipe.** On 2026-12-27, the whole guide was followed from an empty folder, copying its commands one by one, up to a match on a
Series S: downloading, building, packaging, installing it, giving it the two discs, and updating it with a save made on a PC. Only the
certificate had another name. What is done in the portal was done with the same requests its page sends, not from a browser. That was with
1.0.0. On 2027-01-01, with 1.0.2, it was followed again from an empty folder, up to the signed package, and also from one that had 1.0.1.

**What changes in 1.0.2** is [how a picture waits](#one-picture-waiting-and-no-more), in SDL3, and that is what was tried again, on both
consoles: opening the game eight times, going out to Home and coming back six, and a notice lost and a picture too many, made on purpose. Also
updating it over the version before: the save and the settings, the same byte for byte. Nobody has played it with a controller yet. Everything
that follows is from 1.0.0.

**Its program, against UMVC2's own.** On the PC, the one that comes out of the recipe and the official 0.3.3 got the same buttons at the
same pictures, for 35 minutes of game: a match, the four new fighters, the 28 stages and two goes at Arcade. The 81 screenshots are the
same point for point, but for the menu's, where **Online Mode** is dim. So are the save and, in the first two, the sound.

**The package that was played is not the one from the recipe.** It has the same code, built with another build of GCC 16.2, MSYS2's,
which puts some instructions in another order. That is why the recipe's went through the tests again, on a Series S. On the Series X it
has not been installed: that console had no room left.

| What was checked | The recipe's, on a Series S | The one played, on a Series S | The one played, on a Series X |
|---|---|---|---|
| Played with a controller by a person | No | Two matches | A match, and the start of another |
| The same buttons as on a PC: a match and the four new fighters. 20 screenshots, the sound and the save | The same | The same | The same |
| The 28 stages: 29 screenshots and the sound | The same | The same, but for 8 seconds of music, which on a PC also change from one time to the next | The same |
| Ten minutes of Versus, with both players pressing at random | The same, and no picture over 16.7 ms while fighting | The same, and no picture over 16.7 ms | Not tried |
| 100 seconds at its own pace | 59.9 FPS | 59.9 FPS | 59.9 FPS |
| Going out to Home and coming back | 14 out of 14 | 17 out of 17 | 36 out of 36 |
| Closing it and opening it right after | 10 out of 10 | 10 out of 10 | 71 out of 71 |
| Updating it with the game open | 5 out of 5 | Not tried | 26 out of 26 |
| The GPU lost, and stopped, on purpose | It opens again, three times | The same | The same |
| Taking what it needs from the two discs | Yes | Yes | Not tried |

**The same** is, in the sound and the save, byte for byte. In the screenshots, that at most 1 point in 10,000 is off by more than 2
levels out of 255, against a PC with that console's budget and leaving aside **Online Mode**.

**Not tried on either:** two people playing, Arcade to its ending, your own music, stages or fighters, the discs in anything but `.chd`,
a USB keyboard or an arcade stick, the controller's own button for screenshots, and leaving the console asleep with the game open.
