# tools/

*(Español: [README.es.md](README.es.md))*

Run them in this order, as [`../docs/INSTALL.md`](../docs/INSTALL.md) says:

| | |
|---|---|
| `preparar.ps1` | Downloads UMVC2, SDL3 for the Xbox and the two compilers, and puts our changes in the first two |
| `compilar.ps1` | Builds SDL3 and the game. If it is cut, or you change something, it goes on from where it was. `-Hilos 4`, if the PC runs out of memory |
| `empaquetar.ps1 -Version 1.0.0.0` | Packages it and signs it with your certificate |

These are the ones they use, and they are not run on their own:

| | |
|---|---|
| `comun.ps1` | What the other three share |
| `construir.py` | Builds the game: its C, the layer of `x64/`, and both in one program |
| `glue_sdl_gen.py` | Writes the part of the layer that hands SDL3's functions over, from SDL3's own headers |
| `imagenes.ps1` | Draws the images that are missing from the package |

There is no path to edit: everything goes in the folder that contains this repository. Each step leaves everything it says in
`registros\`, next to it.

`-Version` has to go up with every package. The console will not replace an installed package with another one carrying the same version,
and the failure looks like the new build is broken.
