# Compilarlo e instalarlo

*(English: [INSTALL.md](INSTALL.md))*

De una carpeta vacía al juego en la consola. Se siguió así, con las órdenes de esta página, antes de publicarla. Los pasos 2, 3 y 5
tardan unos 4 minutos en un PC de 24 hilos con buena conexión, y no hace falta estar delante.

## 1. Lo que necesita el PC

| | |
|---|---|
| **Windows** | 10 u 11, de 64 bits, y unos 3 GB libres en la unidad donde se compila |
| **[Git](https://git-scm.com/downloads/win)** | Cualquier versión reciente |
| **[Python](https://www.python.org/downloads/windows/)** | 3.10 o más nuevo |
| **[Visual Studio 2022](https://visualstudio.microsoft.com/vs/older-downloads/)** | Basta el Community, que es gratis. En su instalador: la carga de trabajo **Desarrollo para el escritorio con C++** (*Desktop development with C++*) y, en **Componentes individuales**, **Universal Windows Platform tools** (`Microsoft.VisualStudio.ComponentGroup.UWP.Support`), que su buscador encuentra por el nombre |
| **Tus dos discos** | De Dreamcast: *Marvel vs. Capcom 2*, el de **Estados Unidos**, y *Capcom vs. SNK 2*, el de **Japón**. Cada uno como `.chd`, que es un solo archivo; [los demás formatos](DEPENDENCIES.es.md#lo-que-pones-tú) ocupan más |

Si falta algo, los guiones se paran enseguida y dicen qué.

**Todas las órdenes de esta página van en el mismo sitio:**

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde la carpeta que se crea para esto, `C:\umvc2`.

## 2. Bajarlo todo

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Estas líneas crean la carpeta, `C:\umvc2`, y entran en ella.

```powershell
mkdir C:\umvc2
cd C:\umvc2
git clone https://github.com/jajdp/umvc2-xbox
powershell -ExecutionPolicy Bypass -File umvc2-xbox\tools\preparar.ps1
```

La carpeta puede ser otra, siempre que su ruta sea corta y **no lleve espacios, eñes ni acentos**.

`preparar.ps1` trae UMVC2 y la SDL3 para la Xbox, les pone nuestros cambios, y baja los dos compiladores con los que se hace el juego.
Tarda unos 2 minutos con buena conexión: son unos 520 MB. No instala nada en el PC; todo se queda en esa carpeta.

**Ha ido bien si** termina con una línea verde, `todo listo en C:\umvc2`. Si se corta a medias, vuelve a ejecutarlo: lo que ya
está se queda como está.

## 3. Compilar el juego

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\umvc2` (escribe antes `cd C:\umvc2`).

```powershell
powershell -ExecutionPolicy Bypass -File umvc2-xbox\tools\compilar.ps1
```

Tarda unos 2 minutos en un PC de 24 hilos, y más cuantos menos tenga. Va con prioridad baja, así que el PC se puede seguir usando. Si
se corta, vuelve a ejecutarlo: sigue por donde iba.

**Ha ido bien si** la última línea es `listo: C:\umvc2\build\umvc2.exe`, de unos 6 MB.

## 4. El certificado

Una consola solo instala paquetes firmados, y la firma es tuya. **Una vez y nunca más**, crea un certificado:

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde cualquier carpeta.

```powershell
New-SelfSignedCertificate -Type Custom -Subject 'CN=My Xbox packages' -FriendlyName 'My Xbox packages' `
    -KeyUsage DigitalSignature -CertStoreLocation 'Cert:\CurrentUser\My' -NotAfter (Get-Date).AddYears(5) `
    -TextExtension @('2.5.29.37={text}1.3.6.1.5.5.7.3.3', '2.5.29.19={text}')
```

Se queda en tu usuario de Windows, y la consola no necesita una copia.

## 5. El paquete

> **Dónde se escribe:** en **PowerShell** —pulsa la tecla **Windows**, escribe `powershell` y pulsa **Enter**—, en una
> ventana **normal**, no «como administrador». Desde `C:\umvc2` (escribe antes `cd C:\umvc2`).

```powershell
powershell -ExecutionPolicy Bypass -File umvc2-xbox\tools\empaquetar.ps1 -Version 1.0.0.0
```

**Ha ido bien si** termina con `listo: C:\umvc2\paquetes\UltimateMarvelVsCapcom2_1.0.0.0_x64.msix`, de unos 3,5 MB. Al lado deja
`Microsoft.VCLibs.x64.14.00.appx`, las bibliotecas de C++ de Microsoft, que la consola pide. Si ya tenías otros certificados tuyos,
se para y los enumera: elige uno con `-Certificado 'CN=My Xbox packages'`.

El paquete sale con unas imágenes sencillas: un 2 sobre un fondo oscuro. Para poner las tuyas, mira [ASSETS.es.md](ASSETS.es.md).

## 6. Instalarlo

La consola tiene que estar en **modo desarrollador** ([cómo se activa](https://learn.microsoft.com/es-es/windows/uwp/xbox-apps/devkit-activation)),
**con un perfil iniciado** y con su portal encendido: en **Dev Home**, pestaña **Home**, **Remote Access Settings**, marca
**Enable Xbox Device Portal** y pon un usuario y una contraseña. La dirección la enseña ahí el propio Dev Home.

1. En el PC, abre esa dirección en un navegador: `https://`, los números de la consola y `:11443` al final. El navegador avisa de
   que el sitio no es de confianza, porque el certificado es de la propia consola: sigue adelante y escribe ese usuario y esa
   contraseña.
2. En **Home**, dentro de **My games & apps**, pulsa **Add**.
3. Elige `C:\umvc2\paquetes\UltimateMarvelVsCapcom2_1.0.0.0_x64.msix` y pulsa **Next**.
4. Como dependencia, elige `C:\umvc2\paquetes\Microsoft.VCLibs.x64.14.00.appx`, y pulsa **Start**.

**Ha ido bien si** **Ultimate Marvel vs. Capcom 2** aparece en esa lista.

## 7. Darle los discos

Mientras lo hace, la consola necesita unos 630 MB libres; desde ahí, 290 MB.

1. En la consola, abre **Ultimate Marvel vs. Capcom 2**. Pide sus dos discos. Sal con **B**: abrirlo es lo que crea sus carpetas.
2. En el portal, **File explorer** → **LocalAppData** → la carpeta que empieza por `UltimateMarvelVsCapcom2` → `LocalState` → `disc`.
3. Elige ahí el archivo del primer disco y pulsa **Upload**. Cuando termine, lo mismo con el segundo.
4. Abre el juego otra vez. Encuentra los dos, saca de cada uno lo que necesita en unos 11 segundos, y sigue él solo.

**Ha ido bien si** sale el título. Los discos ya no hacen falta: puedes borrar los dos desde esa misma página del portal, y la consola
recupera sus 340 MB. Lo que el juego sacó de ellos se queda, y al actualizarlo no los vuelve a pedir.

## 8. Jugar

| Qué | Mando de Xbox |
|---|---|
| Moverse | La cruceta o la palanca izquierda |
| Puños, flojo y fuerte | **X** e **Y** |
| Patadas, floja y fuerte | **A** y **B** |
| Llamar al primer compañero, y al segundo | **LB** o **RB**, y **LT** o **RT** |
| Start y pausa | **Menú** |
| Burla | **Ver** |
| En los menús: confirmar, y volver | **A** y **B** |
| (propio del port) Contador de fotogramas | Pulsar la palanca derecha, **R3**. Empieza encendido, arriba a la izquierda |

- **Los luchadores nuevos**, Maki, Kyosuke, Yun y Vega, están en **Ultimate**, una de las dos reglas entre las que se elige en cada
  modo. Se compran con los puntos que ganas, en **Single Player** → **Secret Factor** → **Shop**, o salen todos de golpe con
  **Option Mode** → **Game Option** → **Unlock All**. Cómo pelea cada uno está en
  [la guía de UMVC2](https://github.com/djultra64/UMVC2/blob/0.3.3/ports/port/dist/PLAYING.md), en inglés.
- **Otros botones:** **Option Mode** → **Controls**.
- **Deja Resolution en auto**, en **Option Mode** → **Video**, sobre todo en una Series S: así el juego baja la nitidez durante un
  segundo en los combos más grandes, y no pierde velocidad.
- **Tu propia música:** en `LocalState\mods\music`, con los nombres que dice **Option Mode** → **Music** → **Customize Music**.
- **Salir con el botón Xbox:** el juego espera, y si vuelves a él por la guía —otra vez el botón **Xbox**, bajar hasta el juego y **A**—
  la pelea sigue donde estaba. Si lo abres otra vez desde Dev Home, o abres otro juego entre medias, la consola lo cierra: se pierde la
  pelea en la que estabas; lo que ya se había guardado, no. El juego guarda él solo, al terminar cada pelea.
- **Tu partida** es `LocalState\savegame.bin`, y es el mismo archivo que en un PC: se puede llevar de uno a otro, con el juego cerrado.

## 9. Actualizarlo o quitarlo

**Un paquete nuevo**, con otras imágenes o porque esta receta ha cambiado: `git -C umvc2-xbox pull`, y después otra vez los pasos 2
(solo su última línea), 3 y 5, subiendo la versión cada vez: la consola no admite un paquete distinto con el mismo número, ni uno más
bajo. Cierra el juego e instálalo encima, como en el paso 6: la partida, los ajustes y lo que sacó de los discos se quedan.

**Quitarlo de la consola**: en Dev Home, sobre el juego, el botón **Ver** y **Uninstall**. ⚠ Se lleva **tu partida**,
`LocalState\savegame.bin`: el **File explorer** del portal deja bajarla antes. Los ajustes son `umvc2.cfg`, al lado, y los colores que
les hayas puesto a los luchadores, `umvc2_colors.json`.

**Del PC**: borra `C:\umvc2`. Y el certificado, si no lo quieres para nada más: en `certmgr.msc`, dentro de **Personal**, y la copia
que Windows deja en **Entidades de certificación intermedias**.

## Cuando algo sale mal

| Lo que ves | Lo que es |
|---|---|
| `A Visual Studio 2022 le falta: …` | Ese componente no está instalado: añádelo con el instalador de Visual Studio |
| `Falta Python 3.10 o más nuevo` | No hay Python, o es viejo. Un Windows nuevo trae un `python` que solo abre la Tienda: ese no vale |
| `La carpeta … lleva espacios, eñes o acentos` | El juego no se puede compilar desde una ruta así: usa otra carpeta, como `C:\umvc2` |
| Falla un paso que empieza por `preparar-`, o `No se ha podido bajar …` | No hay conexión, o se ha cortado. Vuelve a ejecutarlo |
| `… no es el archivo que se esperaba` | Esa descarga llegó dañada: borra el archivo que nombra y vuelve a ejecutarlo |
| Falla `compilar-2-juego`, y su registro habla de memoria | El PC se ha quedado sin ella: repite el paso 3 con `-Hilos 4` al final |
| La consola rechaza el paquete, o lo instala y sigue siendo el de antes | La versión no ha subido: el paso 5 con un `-Version` más alto |
| La consola dice que no hay sitio, `There is not enough space on the disk` (`0x80070070`), y sí lo hay | Todo lo que se instala o se sube pasa por una zona de la consola de solo 5 GB, que comparten todas tus aplicaciones del modo desarrollador. Sube los discos de uno en uno. Lo que la ocupa está en el **File explorer** del portal, en `DevelopmentFiles` |
| El juego está instalado, y al abrirlo no hace nada | No hay ningún perfil iniciado en la consola: pasa después de cada reinicio |
| No hay ninguna carpeta `disc` | El juego no se ha abierto todavía (paso 7) |
| Sigue pidiendo un disco | Ese no está en `LocalState\disc`, o es el de PlayStation 2: tiene que ser el de Dreamcast |
| **CHECK DISC REGION** | Es el juego que toca, pero de otro país: *Marvel vs. Capcom 2* tiene que ser el de Estados Unidos, y *Capcom vs. SNK 2*, el de Japón |
| En una Series S, la imagen se para medio segundo al principio, con el logo de Capcom | Lo hace la consola, y no se repite |
| La imagen se congela a los pocos segundos de abrirlo, o el juego se abre dos veces | La consola le ha quitado la gráfica. Espera sin tocar nada: se da cuenta en unos 5 segundos y se abre otra vez solo ([por qué](HOW-IT-WORKS.es.md#cuando-la-consola-le-quita-la-gráfica)) |
| Después de una captura, **Screenshot upload to the XBOX network failed** | Es un aviso de la consola, y solo habla de subirla: la captura está en su galería. Visto con el botón **Xbox** y luego **Y**; el botón del mando que las hace no se ha mirado |

Lo que el juego cuenta de sí mismo está en `LocalState\umvc2.log` y en `LocalState\umvc2-64.log`; y si se cae, dónde estaba, en
`umvc2-crash.txt`. Si [lo cuentas aquí](https://github.com/jajdp/umvc2-xbox/issues), esos son los archivos que hay que adjuntar.
