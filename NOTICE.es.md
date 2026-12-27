# Aviso

*(English: [NOTICE.md](NOTICE.md))*

## Sin afiliación

Proyecto de aficionados, no oficial y sin ánimo de lucro. **No está afiliado, respaldado ni relacionado con** Capcom, Marvel, SNK, Sega,
Microsoft ni los autores de los proyectos en los que se apoya. *Marvel vs. Capcom 2*, *Capcom vs. SNK 2*, *Dreamcast*, *Xbox* y los demás
nombres, personajes y marcas son de sus respectivos dueños. Aquí no se vende nada.

## Lo que este repositorio no distribuye

Ni imágenes de disco. Ni nada sacado de una: ni dibujos, ni sonido, ni música. Ni programa ni paquete compilados. Ni partidas guardadas.
Ni imágenes para el paquete: las que se usan en las consolas llevan arte que no es nuestro. Ni certificado de firma, ni la huella de
ninguno. El `.gitignore` lo bloquea todo por extensión.

Los guiones descargan los demás proyectos de donde los publican sus autores, en tu PC, cuando los ejecutas. Los dos discos son tuyos, y
nunca pasan por aquí: van directos de tu PC a tu consola.

## Lo que sí contiene del trabajo de otras personas

| | Líneas | Qué es | Licencia |
|---|---|---|---|
| `patches/umvc2.patch` | 36 quitadas, y 409 alrededor de las nuestras, en 18 archivos | De [djultra64/UMVC2](https://github.com/djultra64/UMVC2) y de [gibletto/mvc2-naomi-dc](https://github.com/gibletto/mvc2-naomi-dc), del que parte. Las 359 que añade son nuestras | AGPL-3.0 |
| `patches/sdl3-uwp.patch` | 19 quitadas, y 271 alrededor de las nuestras, en 10 archivos | De [SDL3](https://github.com/libsdl-org/SDL) y de [XboxEmulationHub/SDL3-UWP](https://github.com/XboxEmulationHub/SDL3-UWP). Las 337 que añade son nuestras, y se pueden usar con esa misma licencia | zlib |
| `x64/coro_x32.c` y `x64/glue_mem.c` | 22 y 14 | De `coro_win32.c` y `divzero_win32.c`, de UMVC2, cuyo lugar ocupan | AGPL-3.0 |
| `tools/construir.py` | — | La lista de lo que se compila, y con qué opciones, sigue el `CMakeLists.txt` de UMVC2 | AGPL-3.0 |
| `patches/LICENSE-SDL3.txt` y `LICENSE` | 18 y 661 | La licencia de SDL3, y la GNU AGPL-3.0, que es la de UMVC2 y la de este repositorio | — |

Lo demás es nuestro: el resto de `x64/`, los guiones, el manifiesto y la documentación.

## El paquete que compilas

Lleva dentro UMVC2, y nada de tus discos. UMVC2 tiene la AGPL-3.0: quien entregue un programa hecho con él tiene que entregar también su
código, y eso incluye lo que cambia este repositorio. Y sus autores solo dan lo que es suyo: [su propio
aviso](https://github.com/djultra64/UMVC2/blob/0.3.3/NOTICE.md) dice que no concede derechos sobre el juego.

Lo que el juego saca de tus discos, la carpeta `data`, no es para dárselo a nadie.

## Retirada

Escribe a **jajdpmail@gmail.com** y se retira. Sin discusión y sin demora.
