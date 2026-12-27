# Dependencias

*(English: [DEPENDENCIES.md](DEPENDENCIES.md))*

## Lo que traen los guiones, y en qué versión

`preparar.ps1` trae los dos proyectos en ese commit exacto, y comprueba los compiladores por su SHA-256.

| | Versión |
|---|---|
| [djultra64/UMVC2](https://github.com/djultra64/UMVC2), el juego | 0.3.3, commit `0cdfe39c`, del 2026-12-26. AGPL-3.0. Trae consigo libchdr, el SDK de LZMA 26.02, miniz 3.1.2, Zstandard 1.5.7 y dr_libs |
| [XboxEmulationHub/SDL3-UWP](https://github.com/XboxEmulationHub/SDL3-UWP), la SDL3 para la Xbox | SDL 3.4.16, commit `ddd5d4f9`. zlib |
| [GCC](https://github.com/brechtsanders/winlibs_mingw/releases/tag/16.2.0posix-23.1.3-14.0.0-ucrt-r3), lo que compila el juego | 16.2.0, en la compilación de WinLibs de 2026, `16.2.0posix-23.1.3-14.0.0-ucrt-r3` |
| [LLVM](https://github.com/mstorsjo/llvm-mingw/releases/tag/20260616), lo que compila la capa y junta el programa | 22.1.8, en la compilación de llvm-mingw, `20260616` |

GCC y LLVM se quedan en la carpeta donde compilas, y nada suyo va en el paquete.

UMVC2 trae también su juego en línea, GekkoNet y Monocypher, que esta compilación deja fuera.

**Con otra versión de UMVC2**, cambia su commit en `preparar.ps1` y `VERSION` en `construir.py`. Si algún trozo del parche no entra,
[la tabla de lo que cambia](HOW-IT-WORKS.es.md#qué-cambia-en-umvc2) dice para qué era cada uno; y si el juego le pide al sistema algo
nuevo, la compilación se para y lo nombra: falta en la capa. Aquí nadie ha probado otra versión.

**Con otro GCC**, mira antes [lo que hace mal este modo](HOW-IT-WORKS.es.md#un-programa-de-32-bits-en-una-consola-que-solo-acepta-los-de-64):
lo que hay ahí es lo que necesita el 16.2.

## Lo que pones tú

| | |
|---|---|
| Visual Studio 2022 | Con **Desarrollo para el escritorio con C++** y **Universal Windows Platform tools**. De él salen el compilador de la SDL3, las bibliotecas de la consola, `dxc`, y `makeappx` y `signtool` |
| Git | Cualquier versión reciente |
| Python | 3.10 o más nuevo. No se le instala nada |
| PowerShell | La **5.1** que trae Windows. Las órdenes llevan `-ExecutionPolicy Bypass` porque un Windows tal como viene no ejecuta guiones |
| *Marvel vs. Capcom 2* | Tu disco de Dreamcast, el de **Estados Unidos**. Su programa, `1ST_READ.BIN`, mide 1 809 817 bytes, SHA-1 `b0c3604e3494b12f751793a74fc9b494ed67a30c` |
| *Capcom vs. SNK 2* | Tu disco de Dreamcast, el de **Japón** |
| Una Xbox | En **modo desarrollador**, con un perfil iniciado |

**El formato de los discos.** En la consola se probaron como `.chd`, de 153 y 187 MB. UMVC2 también admite un `.gdi` con sus pistas, un
`.cue` con sus `.bin`, y la pista 3 sola, como `.iso` o `.bin`; los archivos de cada disco, en una carpeta propia dentro de `disc`. Ocupan
varias veces más, y hace falta todo ese sitio de más en la consola. Un `.cdi` no sirve, ni tampoco la versión de PlayStation 2 de
ninguno de los dos juegos.
