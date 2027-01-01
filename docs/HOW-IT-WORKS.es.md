# Cómo funciona

*(English: [HOW-IT-WORKS.md](HOW-IT-WORKS.md))*

## El camino, guion a guion

| Guion | Qué hace |
|---|---|
| `preparar.ps1` | Trae UMVC2 y la SDL3 para la Xbox, cada una en un commit fijo, pone nuestro parche en las dos y la capa de `x64/` en UMVC2, y trae los dos compiladores |
| `compilar.ps1` | Compila la SDL3 con Visual C++, y hace que `construir.py` compile el juego: sus 907 archivos de C con GCC, la capa con clang, y los dos en un programa con el enlazador de LLVM |
| `empaquetar.ps1` | Junta el programa, la SDL3 y las licencias, con el nombre de tu certificado y la versión en el manifiesto; dibuja las imágenes que falten (`imagenes.ps1`), y empaqueta y firma |

Lo que comparten está en `comun.ps1`: dónde va cada cosa, cómo se encuentran Visual Studio y Python, y cómo deja cada paso su registro.

## Un programa de 32 bits en una consola que solo acepta los de 64

UMVC2 solo se compila para 32 bits, y [su propia guía](https://github.com/djultra64/UMVC2/blob/0.3.3/ports/README.md) dice por qué: el
juego guarda direcciones en huecos de 32 bits, dentro de estructuras que no pueden cambiar de tamaño, porque todo el código de alrededor
cuenta con él. Además pone la memoria de la Dreamcast en una dirección fija, `0x0C000000`. La Xbox solo acepta programas de 64 bits.

GCC tiene un modo, `-mx32`, cuyo código usa el procesador de 64 bits con punteros de 32. Está pensado para Linux, pero lo que escribe
también puede ser un objeto de los que aceptan los enlazadores de Windows. Así que el C del juego es el mismo, y lo que hubo que escribir
es la frontera con el sistema, que es de 64 bits:

```text
el juego y su port de PC ──gcc -mx32 -mabi=sysv──▶ un solo objeto, que pide x32_fopen, x32_SDL_...
la capa, x64/ ─────────────clang─────────────────▶ lo que le da todo eso, y la entrada en la consola
los dos ───────────────────lld───────────────────▶ umvc2.exe ──▶ SDL3.dll ──▶ Direct3D 12
```

| Regla | Por qué |
|---|---|
| El C del juego no ve Windows ni Linux, solo la pequeña biblioteca de C de `x64/include` | Así todo lo que le pide al sistema queda a la vista. Son 323 funciones |
| Esas funciones llevan otro nombre, con `x32_` delante, y la capa las da con la convención de llamada de System V | Es la única que admite GCC en este modo |
| Ningún puntero pasa al juego sin comprobar que cabe en 32 bits: eso es `LOW()` | Uno recortado fallaría sin decir nada. Así el programa se para, y dice dónde |
| Toda la memoria sale de una zona propia, de 1 GB en `0x20000000`: la del juego, la del port y la de la SDL3. Es lo primero que pide el programa, junto con la de la Dreamcast | La consola lo reparte casi todo por encima de los 4 GB, pero a quien le pide una dirección baja se la da |
| El código del juego solo corre en pilas de esa zona. Lo que Windows o la SDL3 llaman desde sus propios hilos cambia antes de pila | Así también caben en 32 bits las direcciones de sus variables locales |
| El programa se enlaza abajo, en `0x10000000`, y las variables con dirección fija en la memoria de la Dreamcast se compilan con esa dirección entera. Cada compilación comprueba que no quede ninguna relativa al programa | Una aplicación se carga en otro sitio, aunque pida que no |

Y lo que este modo de GCC hace mal en Windows, para quien lo pruebe en otra cosa:

| Qué se ve | Por qué | Qué se hace |
|---|---|---|
| El compilador se cae en seis archivos | Es su vectorizador | `-fno-tree-vectorize`, en el código propio del port |
| Al juntar dos objetos, una dirección lleva a otro sitio | Tienen tablas `.refptr` con el mismo nombre | `-mcmodel=small -fno-pic`, que no hace ninguna |
| `printf` escribe basura | El objeto del juego y la capa tenían uno cada uno | Del objeto del juego solo queda a la vista su entrada (`objcopy -G port_main`) |
| El enlazador no conoce una reubicación | GNU usa el número `0x11` para las direcciones con signo | Se cambia por `ADDR32`, que por debajo de los 2 GB vale lo mismo |

**Cuando se cae.** Este GCC no escribe, en este modo, las tablas con las que Windows recorre hacia atrás las llamadas de un programa. Por
eso, en la parte del juego, el informe busca en la pila direcciones que vengan justo después de una llamada, y les pone delante
`maybe from`, porque puede equivocarse.

## Qué cambia en UMVC2

`patches/umvc2.patch`, en 18 archivos. Casi todo cuenta solo en esta compilación o en la consola:

| Dónde | Qué |
|---|---|
| `naomi_board.c`, `naomi_state.c`, `state_watch.c`, `diag.c`, `stage_audio_vfs.c`, `dc_image.c` | Lo que hablaba con Windows o con Linux, por la capa |
| `rd_gpu.c`, `rd_gpu_count.hlsl` | Los cuatro cambios en cómo dibuja, y el presupuesto. Están más abajo |
| `main_sdl.c` | **R3** pone y quita el contador de fotogramas, y se recuerda. En la consola empieza puesto |
| `dm0c_menu.c`, `dm0c_host.c`, `dm0c_host_draw.c`, `port_menu.h`, `options_host.c` | Sin juego en línea: **Online Mode** sale atenuado, y dice por qué. Y la salida habla de la pantalla de inicio, y no de Windows |
| `setup_screen.c`, `setup_view.c` | La pantalla que pide los discos dice dónde dejarlos, y no ofrece el selector de archivos del sistema, que mostraría archivos que el juego no puede abrir |
| `input_sdl.c`, `input_sdl.h` | Dos mandos simulados, para las pruebas |

**No hay juego en línea** porque va por conexiones de red que esta compilación no tiene.

## Qué cambia en la SDL3

`patches/sdl3-uwp.patch`, en 10 archivos. La SDL3 para la Xbox viene sin la parte con la que dibuja UMVC2, SDL_GPU:

| Qué | Por qué |
|---|---|
| SDL_GPU sobre Direct3D 12, en la ventana de una aplicación | Una aplicación no tiene ventana de escritorio |
| `d3d12.lib` y `dxgi.lib`, enlazadas | Una aplicación solo puede cargar por su nombre las bibliotecas que vienen en su paquete |
| Tres imágenes en la cola en vez de dos | Con dos, la imagen se congelaba ([más abajo](#cuando-la-consola-le-quita-la-gráfica)) |
| Un fotograma esperando, y nunca más | Cada uno de más se ve 17 ms más tarde ([más abajo](#un-fotograma-esperando-y-ninguno-más)) |
| Le dice al juego si la gráfica se pierde, o si pasa 5 segundos sin avanzar | Para que el juego pueda abrirse otra vez |
| Los cerrojos, con la memoria de la propia SDL3 | Salían de por encima de los 4 GB |
| Cuántas veces por segundo cambia la pantalla | Decía 0, y el juego no sabía qué ritmo llevar |
| Las teclas, al derecho | Venían al revés: al pulsar una decía que se había soltado |
| Abrir el sonido sin esperarse a sí misma | El hilo de WASAPI se pedía algo a sí mismo y esperaba la respuesta. Aquí nunca se vio: el cambio está desde el principio |

## Lo que se dibuja mal, y nada lo dice

Ninguno de estos da un error, y ninguno pasa en el PC donde esto se hizo, con una gráfica de NVIDIA:

| Qué se ve | Por qué | Qué se hace |
|---|---|---|
| Todo negro | El controlador de la consola compila mal el sombreador de píxeles grande cuando le llega en DXBC, el formato antiguo, y descarta todos los píxeles | El mismo sombreador en DXIL, con el `dxc` que trae el SDK de Windows |
| Faltan el brillo del menú, los números del reloj y la línea de la barra de poder | SDL_GPU entrega los búferes sin el tamaño de sus elementos, y entonces la consola solo lee el primero de un `StructuredBuffer` | `ByteAddressBuffer`, que no necesita tamaño |
| 9 ms para preparar cada fotograma, y a ratos 28 | Una textura cuyas filas no son múltiplo de 256 bytes hace que la SDL3 cree un búfer, y hay unas 50 por fotograma | Filas a 256 bytes: de 9,1 a 1,9 ms |
| Una espera larga al abrirlo | De las 155 tuberías, cinco tardan más de un segundo cada una. Hacerlas todas a la vez es peor, 19,5 s: el controlador las pone en fila | Solo van esas cinco a la vez: 5,3 s |

## Los combos más grandes, y el presupuesto de cada consola

Cuando se cruzan dibujos translúcidos, UMVC2 los ordena píxel a píxel, con una pasada por capa, hasta doce. Lo que cuesta crece con el
cuadrado de las capas, y un triple hipercombo que llena la pantalla tiene muchas: en una Series S, 32,1 ms, cuando hay 16,7.

UMVC2 ya sabía, antes de dibujar, cuántas piezas caen en cada parte de la pantalla. De esa cuenta sale cuánto trabajo hay, y lo que tarda
la gráfica sube con él casi en línea recta: 5,7 ms más 0,19 por cada unidad en una Series S; 2,1 más 0,11 en una Series X. Así que cada
consola tiene un presupuesto, de 25 unidades y de 75. El fotograma que lo pasa, y los del segundo siguiente, se dibujan a 1708×960 en vez
de a 2562×1440, y el último filtro los lleva al tamaño de la pantalla en los dos casos.

| En una Series S, diez minutos de Versus | Sin presupuesto | Con él |
|---|---|---|
| Fotogramas de más de 16,7 ms | 39 | Ninguno |
| El más largo | 22,0 ms | 13,2 ms |
| Tiempo a 960 líneas | — | 12 % |

En una Series X, menos del 1 % del tiempo. Se decide por lo que hay que dibujar, y no por el reloj: la misma pelea cambia de tamaño
siempre en los mismos fotogramas, y eso es lo que permite comparar una consola con un PC. Solo funciona con **Resolution** en **auto**.

## Cuando la consola le quita la gráfica

De vez en cuando el juego se abría, ponía la animación del título y se quedaba quieto para siempre, sin ningún error: la cola de la
gráfica se había parado. Solo pasaba al abrirlo encima de otro ejemplar suyo que aún estaba terminando, que es lo que hace la consola al
actualizarlo, y al volver de la pantalla de inicio. Con dos imágenes en la cola, al acabar la animación de apertura el sistema retiene
una y la pantalla la otra, y a la gráfica no le queda dónde dibujar.

Hay tres defensas:

| | |
|---|---|
| **Esperar al anterior.** Cada segundo el juego apunta la hora en `umvc2-alive.bin`. Si el de antes seguía vivo hace menos de 4 segundos, espera lo que falte antes de tocar la gráfica | Nada en un arranque normal |
| **Tres imágenes** en la cola | Con dos se congeló en 5 de 14 actualizaciones con el juego abierto. Con tres, en ninguna de 26 |
| **Abrirse otra vez.** Si la gráfica se pierde, o pasa 5 segundos sin avanzar, el juego le pide a la consola que lo vuelva a abrir. Después de tres veces seguidas, a la cuarta se cierra | Probado a propósito, en las dos consolas |

## Un fotograma esperando, y ninguno más

Las tres imágenes de la cola están para tener dónde dibujar, no para hacer fila. La consola avisa cada vez que toma un fotograma, y el
siguiente espera ese aviso, para que nunca haya más de uno esperando: desde que se lee el mando hasta que se ve en la pantalla pasan 33
milisegundos, dos cambios de la pantalla.

**Hasta la 1.0.1, si el aviso tardaba más de 100 milisegundos, el fotograma se entregaba sin él.** El aviso llegaba después, y sobraba:
desde entonces esperaban dos fotogramas en vez de uno, o tres, y todo se veía 17 o 33 milisegundos más tarde. Pasaba en una Series S, a
veces al abrir el juego y casi siempre al volver de la pantalla de inicio.

**Ahora un fotograma no se dibuja sin su aviso.** Si en un segundo entero no llega ninguno, se entrega uno de todos modos, por si el aviso
se ha perdido. Y si durante veinte fotogramas seguidos sigue habiendo uno de más, se gasta el aviso que sobra, y la cola vuelve a ser de
uno.

Medido el 2027-01-01. Lo que añaden el mando y el televisor no está contado:

| Desde que se lee el mando hasta que se ve | Series S | Series X |
|---|---|---|
| La 1.0.1, recién abierta | 33 ms; en 4 aperturas de 8, 49 | De 20 a 33 ms |
| La 1.0.1, cada vez que volvía de la pantalla de inicio, seis seguidas | 49, 66, 49, 49, 66 y 49 ms | 33 ms |
| La 1.0.2, recién abierta, y después de lo mismo | 33 ms | 33 ms |

## Los discos

El paquete no lleva nada del juego. En su primer arranque crea `LocalState\disc`, y cuando encuentra ahí los dos discos saca de cada uno
lo que necesita, con el código que UMVC2 tiene para eso, y lo deja en `LocalState\data`: 831 archivos, 284 MB. Desde entonces no los
busca. Los luchadores y los escenarios nuevos salen de *Capcom vs. SNK 2*; todo lo demás, de *Marvel vs. Capcom 2*.

## Cómo va

Medido el 2026-12-27, en una pantalla de 1920×1080:

| | Xbox Series S | Xbox Series X |
|---|---|---|
| 100 segundos: menús y una pelea | 59,9 FPS, con 3 fotogramas tarde, aparte del medio segundo de abajo | 59,9 FPS, con 2 fotogramas tarde |
| Preparar cada fotograma | 2,0 ms | 1,8 ms |
| Lo que más tardó la gráfica con uno, en Versus | 13,2 ms | 11,7 ms |
| Sonido que no llegó | Nada. 9 huecos, todos en el primer segundo | Nada. 2 huecos |
| Sacar de los discos lo que necesita | 11 s | Sin medir |

**En una Series S la imagen se para medio segundo**, uno o dos segundos después de la primera, en cada arranque: es cuando está el logo de
Capcom. También la primera vez que la guía de la consola, o un aviso, sale encima del juego. No se ha encontrado cómo evitarlo.

**Move List**, en la pausa, es lo que más trabajo le da a UMVC2: unos 15 ms de procesador por fotograma, cuando una pelea son 2. En un PC,
con el programa de UMVC2, pasa lo mismo. Aun así, en una Series S va a 59,9 FPS.

## Lo que deja en la consola

En `LocalState`, que se ve en el **File explorer** del portal:

| | |
|---|---|
| `savegame.bin`, `umvc2.cfg` y `umvc2_colors.json` | Lo tuyo: la partida, los ajustes y los colores que hayas hecho |
| `mods\` | Para tu propia música, tus escenarios y tus luchadores |
| `disc\` | Donde van los dos discos |
| `data\` | Lo que el juego sacó de ellos |
| `umvc2.log`, y `umvc2.old.log` | Lo que dice el juego, en el último arranque y en el anterior |
| `umvc2-64.log` | Lo que dice la capa: cuánto sitio queda, qué consola es, y si se perdió la gráfica |
| `umvc2-frames.log` | Los fotogramas que llegaron tarde |
| `umvc2-crash.txt` | Si se cayó, dónde. Las direcciones se buscan en `build\umvc2.map` |
| `umvc2-alive.bin`, `umvc2-gpu.txt`, `umvc2-stdout.txt` y `umvc2-stderr.txt` | Lo que necesita para saber cómo acabó el anterior, y lo que dicen las bibliotecas |

## Interruptores para probar cosas

Son variables de entorno, y en la consola van en un archivo de texto, `LocalState\umvc2-env.txt`, una por línea, como `NOMBRE=valor`. Sin
él, todo está como debe. También valen los de UMVC2: `MVC2_FRAMES`, `MVC2_PRESS`, `MVC2_SHOT`, `MVC2_WAV` y muchos más son como se comparó
con un PC. Estos son los nuestros:

| | |
|---|---|
| `MVC2_GPUBUDGET=25` | Otro presupuesto; `0`, ninguno |
| `MVC2_GPUTIME=gpu.log` | Espera a la gráfica en cada fotograma, y apunta cuánto tardó y cuánto había que dibujar |
| `MVC2_GPUBREAK=lost:900` o `stopped:900` | En el fotograma 900 hace que la gráfica se pierda, o se pare, para ver que el juego se abre otra vez |
| `MVC2_GPUDEBUG=1` | La validación de Direct3D 12. En la consola funciona |
| `MVC2_PIPETHREADS=0` | Hace las cinco tuberías lentas una tras otra, y no a la vez |

⚠ Con `MVC2_SHOT`, en la consola, también `MVC2_SHOTVIEW=1`. Y para medir a qué ritmo va, sin capturas: cada una retrasa fotogramas.

## Cómo se comprobó

**La receta.** El 2026-12-27 se siguió la guía entera desde una carpeta vacía, copiando sus órdenes una a una, hasta una pelea en una
Series S: descargar, compilar, empaquetar, instalarlo, darle los dos discos, y actualizarlo con una partida hecha en un PC. Solo el
certificado tenía otro nombre. Lo que se hace en el portal se hizo con las mismas peticiones que manda su página, no desde un navegador. Eso
fue con la 1.0.0. El 2027-01-01, con la 1.0.2, se siguió otra vez desde una carpeta vacía, hasta el paquete firmado, y también desde una que
tenía la 1.0.1.

**Lo que cambia en la 1.0.2** es [cómo espera un fotograma](#un-fotograma-esperando-y-ninguno-más), en la SDL3, y eso es lo que se ha vuelto a
probar, en las dos consolas: abrir el juego ocho veces, salir a la pantalla de inicio y volver seis, y un aviso perdido y un fotograma de más,
hechos a propósito. También actualizarlo sobre la versión anterior: la partida y los ajustes, iguales byte a byte. Con un mando, todavía no la
ha jugado nadie. Todo lo que sigue es de la 1.0.0.

**Su programa, contra el de UMVC2.** En el PC, el que sale de la receta y la 0.3.3 oficial recibieron los mismos botones en los mismos
fotogramas, durante 35 minutos de juego: una pelea, los cuatro luchadores nuevos, los 28 escenarios y dos pasadas de Arcade. Las 81
capturas son iguales punto por punto, salvo la del menú, donde **Online Mode** sale atenuado. También lo son la partida y, en las dos
primeras, el sonido.

**El paquete que se jugó no es el de la receta.** Lleva el mismo código, hecho con otra compilación de GCC 16.2, la de MSYS2, que pone
algunas instrucciones en otro orden. Por eso el de la receta pasó otra vez las pruebas, en una Series S. En la Series X no se ha
instalado: a esa consola no le quedaba sitio.

| Qué se comprobó | El de la receta, en una Series S | El que se jugó, en una Series S | El que se jugó, en una Series X |
|---|---|---|---|
| Jugado con mando por una persona | No | Dos peleas | Una pelea, y el comienzo de otra |
| Los mismos botones que en un PC: una pelea y los cuatro luchadores nuevos. 20 capturas, el sonido y la partida | Igual | Igual | Igual |
| Los 28 escenarios: 29 capturas y el sonido | Igual | Igual, salvo 8 segundos de música, que en un PC también cambian de una vez a otra | Igual |
| Diez minutos de Versus, con los dos jugadores pulsando al azar | Igual, y ningún fotograma de más de 16,7 ms en las peleas | Igual, y ningún fotograma de más de 16,7 ms | Sin probar |
| 100 segundos a su ritmo | 59,9 FPS | 59,9 FPS | 59,9 FPS |
| Salir a la pantalla de inicio y volver | 14 de 14 | 17 de 17 | 36 de 36 |
| Cerrarlo y abrirlo enseguida | 10 de 10 | 10 de 10 | 71 de 71 |
| Actualizarlo con el juego abierto | 5 de 5 | Sin probar | 26 de 26 |
| La gráfica perdida, y parada, a propósito | Se abre otra vez, tres veces | Lo mismo | Lo mismo |
| Sacar de los dos discos lo que necesita | Sí | Sí | Sin probar |

**Igual** es, en el sonido y en la partida, byte a byte. En las capturas, que como mucho 1 punto de cada 10 000 se va más de 2 niveles de
255, contra un PC con el presupuesto de esa consola y sin contar **Online Mode**.

**Sin probar en ninguna:** dos personas jugando, Arcade hasta su final, tu propia música, tus escenarios o tus luchadores, los discos en
algo que no sea `.chd`, un teclado USB o un mando de arcade, el botón del mando que hace capturas, y dejar la consola en reposo con el
juego abierto.
