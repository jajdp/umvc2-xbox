# Notice

*(Español: [NOTICE.es.md](NOTICE.es.md))*

## Not affiliated

Unofficial, noncommercial fan project. **Not affiliated with, endorsed by or connected to** Capcom, Marvel, SNK, Sega, Microsoft, or the
authors of the projects it builds on. *Marvel vs. Capcom 2*, *Capcom vs. SNK 2*, *Dreamcast*, *Xbox* and all related names, characters
and marks belong to their respective owners. Nothing here is for sale.

## What this repository does not distribute

No disc image. Nothing taken out of one: no pictures, no sound, no music. No built binary or package. No save data. No package images: the
ones used on the consoles show artwork that is not ours. No signing certificate, and no thumbprint of one. The `.gitignore` blocks all of
it by extension.

The scripts download the other projects from where their authors publish them, on your PC, when you run them. The two discs are yours, and
never travel through here: they go straight from your PC to your console.

## What it does contain of other people's work

| | Lines | What it is | License |
|---|---|---|---|
| `patches/umvc2.patch` | 36 taken away, and 409 around ours, in 18 files | Of [djultra64/UMVC2](https://github.com/djultra64/UMVC2) and of [gibletto/mvc2-naomi-dc](https://github.com/gibletto/mvc2-naomi-dc), which it starts from. The 359 it adds are ours | AGPL-3.0 |
| `patches/sdl3-uwp.patch` | 19 taken away, and 277 around ours, in 10 files | Of [SDL3](https://github.com/libsdl-org/SDL) and of [XboxEmulationHub/SDL3-UWP](https://github.com/XboxEmulationHub/SDL3-UWP). The 393 it adds are ours, and can be used under the same license | zlib |
| `x64/coro_x32.c` and `x64/glue_mem.c` | 22 and 14 | Of UMVC2's `coro_win32.c` and `divzero_win32.c`, whose place they take | AGPL-3.0 |
| `tools/construir.py` | — | The list of what is built, and with which options, follows UMVC2's `CMakeLists.txt` | AGPL-3.0 |
| `patches/LICENSE-SDL3.txt` and `LICENSE` | 18 and 661 | SDL3's license, and the GNU AGPL-3.0, which is UMVC2's and this repository's | — |

The rest is ours: the rest of `x64/`, the scripts, the manifest and the documentation.

## The package you build

It has UMVC2 inside, and nothing from your discs. UMVC2 is under the AGPL-3.0: whoever hands over a program made with it has to hand
over its source too, and that includes what this repository changes. And its authors only give what is theirs to give: their
[own notice](https://github.com/djultra64/UMVC2/blob/0.3.3/NOTICE.md) says it does not grant rights over the game.

What the game takes from your discs, the folder `data`, is not to be handed over to anyone.

## Takedown

Write to **jajdpmail@gmail.com** and it comes down. No argument, no delay.
