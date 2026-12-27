# Dependencies

*(Español: [DEPENDENCIES.es.md](DEPENDENCIES.es.md))*

## What the scripts bring, and in which version

`preparar.ps1` fetches the two projects at that exact commit, and checks the compilers by their SHA-256.

| | Version |
|---|---|
| [djultra64/UMVC2](https://github.com/djultra64/UMVC2), the game | 0.3.3, commit `0cdfe39c`, of 2026-12-26. AGPL-3.0. It carries with it libchdr, the LZMA SDK 26.02, miniz 3.1.2, Zstandard 1.5.7 and dr_libs |
| [XboxEmulationHub/SDL3-UWP](https://github.com/XboxEmulationHub/SDL3-UWP), SDL3 for the Xbox | SDL 3.4.16, commit `ddd5d4f9`. zlib |
| [GCC](https://github.com/brechtsanders/winlibs_mingw/releases/tag/16.2.0posix-23.1.3-14.0.0-ucrt-r3), what builds the game | 16.2.0, in WinLibs' build of 2026, `16.2.0posix-23.1.3-14.0.0-ucrt-r3` |
| [LLVM](https://github.com/mstorsjo/llvm-mingw/releases/tag/20260616), what builds the layer and puts the program together | 22.1.8, in llvm-mingw's build, `20260616` |

GCC and LLVM stay in the folder you build in, and nothing of theirs goes in the package.

UMVC2 also carries its online play, GekkoNet and Monocypher, which this build leaves out.

**With another version of UMVC2**, change its commit in `preparar.ps1` and `VERSION` in `construir.py`. If a piece of the patch does not go
in, [the table of what it changes](HOW-IT-WORKS.md#what-changes-in-umvc2) says what each one was for; and if the game asks the system
for something new, the build stops and names it: it is missing in the layer. Nobody has tried another version here.

**With another GCC**, look first at [what this mode does wrong](HOW-IT-WORKS.md#a-32-bit-program-on-a-console-that-only-takes-64-bit-ones):
what is there is what 16.2 needs.

## What you put

| | |
|---|---|
| Visual Studio 2022 | With **Desktop development with C++** and **Universal Windows Platform tools**. From it come the compiler of SDL3, the console's libraries, `dxc`, and `makeappx` and `signtool` |
| Git | Any recent version |
| Python | 3.10 or newer. Nothing is installed in it |
| PowerShell | The **5.1** that Windows ships. The commands carry `-ExecutionPolicy Bypass` because a Windows as it comes does not run scripts |
| *Marvel vs. Capcom 2* | Your disc for the Dreamcast, from the **United States**. Its program, `1ST_READ.BIN`, is 1,809,817 bytes long, SHA-1 `b0c3604e3494b12f751793a74fc9b494ed67a30c` |
| *Capcom vs. SNK 2* | Your disc for the Dreamcast, from **Japan** |
| An Xbox | In **Developer Mode**, with a user signed in |

**The format of the discs.** On the console they were tried as `.chd`, 153 and 187 MB. UMVC2 also takes a `.gdi` with its tracks, a
`.cue` with its `.bin`, and track 3 on its own, as `.iso` or `.bin`; each disc's files in a folder of its own, inside `disc`. They take
up several times more, and that much more room is needed on the console. A `.cdi` does not work, and neither does the PlayStation 2
version of either game.
