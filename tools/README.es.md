# tools/

*(English: [README.md](README.md))*

Se ejecutan en este orden, como dice [`../docs/INSTALL.es.md`](../docs/INSTALL.es.md):

| | |
|---|---|
| `preparar.ps1` | Descarga UMVC2, la SDL3 para la Xbox y los dos compiladores, y pone nuestros cambios en los dos primeros |
| `compilar.ps1` | Compila la SDL3 y el juego. Si se corta, o cambias algo, sigue por donde iba. `-Hilos 4`, si el PC se queda sin memoria |
| `empaquetar.ps1 -Version 1.0.0.0` | Hace el paquete y lo firma con tu certificado |

Estos son los que usan ellos, y no se ejecutan solos:

| | |
|---|---|
| `comun.ps1` | Lo que comparten los otros tres |
| `construir.py` | Compila el juego: su C, la capa de `x64/`, y los dos en un programa |
| `glue_sdl_gen.py` | Escribe la parte de la capa que da las funciones de SDL3, a partir de las cabeceras de la propia SDL3 |
| `imagenes.ps1` | Dibuja las imágenes que falten en el paquete |

No hay ninguna ruta que editar: todo va en la carpeta que contiene a este repositorio. Cada paso deja todo lo que dice en `registros\`, al
lado.

`-Version` tiene que subir en cada paquete. La consola no cambia un paquete instalado por otro que lleve la misma versión, y el fallo
parece que la compilación nueva está rota.
