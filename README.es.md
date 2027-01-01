# Ultimate Marvel vs. Capcom 2 en Xbox — el port UWP

Cómo coger [Ultimate Marvel vs. Capcom 2](https://github.com/djultra64/UMVC2) (UMVC2), la versión para PC que djultra64 ha hecho de
*Marvel vs. Capcom 2* (Dreamcast, 2000), con 60 luchadores, y ejecutarla **en una Xbox Series X o Series S en modo desarrollador**, a
partir de tus propios discos.

*(English: [README.md](README.md))*

No es un emulador. UMVC2 es el programa del juego devuelto a C, y ese mismo C es lo que se compila aquí para la consola. Va en 16:9 y a
59,94 FPS, la velocidad de la Dreamcast, y con los mismos botones pulsados da la misma imagen, el mismo sonido y la misma partida que en
un PC. Lo único que no tiene es el juego en línea.

**Para compilarlo e instalarlo: [docs/INSTALL.es.md](docs/INSTALL.es.md)**, de una carpeta vacía al juego en la consola.

## En qué consola se probó

**En una Xbox Series S y en una Xbox Series X**, las dos en modo desarrollador. El 2026-12-27 se jugó con mando en las dos, y va bien:

- **Series S** — dos peleas de unos dos minutos cada una.
- **Series X** — una pelea de unos dos minutos, y el comienzo de otra.

En las dos, manejado desde un ordenador, ha pasado además por sus menús, los cuatro luchadores nuevos y los 28 escenarios, y lo que
salió se comparó con lo del programa de PC: las imágenes, el sonido y la partida. Lo que falta por probar está
[en esta incidencia](https://github.com/jajdp/umvc2-xbox/issues/2): si pruebas algo de eso, dilo ahí.

## Qué hay aquí

| | |
|---|---|
| `tools/` | Tres guiones que van de una carpeta vacía a un paquete firmado: descargan, compilan y empaquetan, con todo en la versión exacta con la que esto se probó. Y los que usan ellos |
| `x64/` | Lo que se pone entre el juego, que es un programa de 32 bits, y la consola, que solo acepta los de 64 |
| `patches/` | Lo que cambia en UMVC2 y en SDL3, la biblioteca con la que dibuja y suena |
| `package/` | El manifiesto. No hay nada que editar en él |
| `docs/` | [El paso a paso](docs/INSTALL.es.md), [cómo funciona](docs/HOW-IT-WORKS.es.md), [las versiones exactas](docs/DEPENDENCIES.es.md) y [las imágenes del paquete](docs/ASSETS.es.md), en inglés y en español |

## Qué **no** hay aquí

Ni disco, ni nada sacado de uno, ni programa compilado, ni paquete, ni arte, ni certificado de firma. El paquete que compilas tampoco
lleva nada de tus discos: van directos de tu PC a tu consola. Mira [`NOTICE.es.md`](NOTICE.es.md).

## Lo que hace falta antes

| | |
|---|---|
| Un PC | Con Windows 10 u 11, Git, Python 3 y Visual Studio 2022. [INSTALL.es.md](docs/INSTALL.es.md) dice qué partes de él |
| Tus dos discos | De Dreamcast: *Marvel vs. Capcom 2*, el de Estados Unidos, y *Capcom vs. SNK 2*, el de Japón, que es de donde salen los luchadores y los escenarios nuevos |
| Una Xbox | Series X o Series S, en modo desarrollador |

## Lo que hubo que resolver

Esto es lo que costó tiempo. La receta ya se ocupa de todo:

| | Síntoma | Arreglo |
|---|---|---|
| 1 | El juego solo se compila para 32 bits, porque guarda direcciones en huecos de 32 bits, y la consola solo acepta programas de 64 | El mismo C, compilado con instrucciones de 64 bits y punteros de 32, un modo que GCC tiene para Linux. Lo que le pide al sistema pasa por una capa nuestra, en `x64/` |
| 2 | Todo sale negro, y nada dice por qué | El controlador de la consola compila mal el sombreador grande, el de los píxeles, si le llega en el formato antiguo, DXBC. Ahora le llega en el nuevo, DXIL |
| 3 | Falta lo translúcido: el brillo del menú, los números del reloj | La consola solo lee el primer elemento de un `StructuredBuffer` tal como se lo da SDL3. Ahora se leen byte a byte |
| 4 | Las peleas van a tirones: 9 ms para preparar cada imagen | Cada textura con filas que no fueran múltiplo de 256 bytes hacía que SDL3 creara un búfer. Ahora lo son, y tarda 1,9 ms |
| 5 | En una Series S, un triple hipercombo llega tarde: 32 ms, y hay 16,7 | El juego cuenta antes de dibujar cuánto hay, y lo que se pasa del presupuesto de esa consola se dibuja más pequeño durante un segundo |
| 6 | De vez en cuando, recién abierto, la imagen se congela para siempre | Tres imágenes en la cola en vez de dos, y cuatro segundos de espera si se acaba de cerrar el anterior. Y si la consola le quita la gráfica, el juego se abre otra vez solo |
| 7 | La SDL3 para la consola puede quedarse esperando para siempre al abrir el sonido, y el juego con ella | Esperaba a un hilo que la esperaba a ella. Nuestra copia los distingue |
| 8 | En una Series S, a veces todo se ve 17 ms más tarde, o 33: desde el principio, o al volver de la pantalla de inicio | Si la consola tardaba en avisar de que había tomado una imagen, la siguiente se entregaba sin esperar, y se quedaba en la cola para siempre. Ahora no se dibuja hasta que llega el aviso |

[HOW-IT-WORKS.es.md](docs/HOW-IT-WORKS.es.md) lo cuenta con detalle, y también [cómo se comprobó](docs/HOW-IT-WORKS.es.md#cómo-se-comprobó).

## Créditos y licencia

**Casi nada de lo que hace que esto funcione es nuestro.** Este repositorio es una receta que junta el trabajo de otras personas; sin
cualquiera de estas piezas no habría port.

| Qué hace | Quién lo hizo | Licencia |
|---|---|---|
| **[Ultimate Marvel vs. Capcom 2](https://github.com/djultra64/UMVC2)** — el juego: su port a PC, los luchadores nuevos, los escenarios, el dibujo | **djultra64** | AGPL-3.0 |
| **[mvc2-naomi-dc](https://github.com/gibletto/mvc2-naomi-dc)** — la descompilación y el port a PC de los que parte todo | **gibletto** y colaboradores, entre ellos Paul Connolly, Giblet, catallo, HASJ y matijaerceg | AGPL-3.0 |
| **[SDL3](https://github.com/libsdl-org/SDL)** — la ventana, la imagen, el sonido y los mandos | **Sam Lantinga** y colaboradores | zlib |
| **[SDL3-UWP](https://github.com/XboxEmulationHub/SDL3-UWP)** — SDL3 en la Xbox | **SternXD** y **worleydl**, de Xbox Emulation Hub | zlib |
| **[libchdr](https://github.com/rtissera/libchdr)** — lee los discos, con el [SDK de LZMA](https://www.7-zip.org/sdk.html), [miniz](https://github.com/richgel999/miniz) y [Zstandard](https://github.com/facebook/zstd) | **Romain Tisserand**; Igor Pavlov; Rich Geldreich, RAD Game Tools, Valve y Tenacious Software; Meta Platforms | BSD-3-Clause; dominio público; MIT; BSD-3-Clause |
| **[dr_libs](https://github.com/mackron/dr_libs)** — FLAC, WAV y MP3 | **David Reid** | dominio público, o MIT-0 |
| **[dlmalloc](https://gee.cs.oswego.edu/dl/html/malloc.html)** — reparte la memoria | **Doug Lea** | dominio público |
| **[GCC](https://gcc.gnu.org/)**, en [la compilación de Brecht Sanders](https://winlibs.com/), y **[LLVM](https://llvm.org/)**, en [la de Martin Storsjö](https://github.com/mstorsjo/llvm-mingw) — los compiladores. No van en el paquete | los colaboradores de GCC y de LLVM | GPL-3.0; Apache-2.0 con la excepción de LLVM |

**La capa de `x64/`, nuestros cambios en los parches, los guiones y esta documentación** son de **Recompilaciones**, con la misma
licencia que UMVC2, la [GNU AGPL-3.0](LICENSE). Lo que `patches/sdl3-uwp.patch` le añade a SDL3 se puede usar también con la de SDL3.

Ninguna de estas personas hizo esta versión para la Xbox. Si algo falla en la consola,
[dilo aquí](https://github.com/jajdp/umvc2-xbox/issues), y no a ellas.

*Marvel vs. Capcom 2* y *Capcom vs. SNK 2* son de Capcom, Marvel y SNK. Este proyecto no está afiliado con ellos, ni con Sega, ni con
Microsoft, ni con los autores de los proyectos de arriba, y no distribuye nada sacado de los juegos; lo que sí lleva del trabajo de otras
personas está medido en [`NOTICE.es.md`](NOTICE.es.md). Los titulares de derechos pueden escribir a **jajdpmail@gmail.com**.
