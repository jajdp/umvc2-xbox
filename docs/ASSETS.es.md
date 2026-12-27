# Las imágenes del paquete

*(English: [ASSETS.md](ASSETS.md))*

**Aquí no hay nada que tengas que hacer.** Las imágenes que falten se dibujan al empaquetar: un fondo oscuro con un **2**, o con **UMVC2**
en las anchas. Las que llevan las consolas donde esto se probó tienen arte que no es nuestro, así que no están aquí
([`../NOTICE.es.md`](../NOTICE.es.md)).

## Poner las tuyas

1. Crea la carpeta `C:\umvc2\umvc2-xbox\package\Assets` y copia en ella tus archivos PNG, con los nombres de la tabla. Los que no pongas
   se dibujan.
2. Haz el paquete otra vez, el paso 5 de [INSTALL.es.md](INSTALL.es.md#5-el-paquete), con un `-Version` **más alto**: con el mismo, la
   consola se queda con las imágenes de antes.

| Archivo | Tamaño | Qué hace la consola con él |
|---|---|---|
| `Square150x150Logo.png` | 300×300 | **El mosaico que se ve** en Mis juegos y aplicaciones |
| `SplashScreen.png` | 1240×600 | **La pantalla de carga**, unos seis segundos |
| `Square44x44Logo.png` | 88×88 | El icono pequeño, en las listas |
| `StoreLogo.png` | 100×100 | El logo del paquete |
| `Square71x71Logo.png`, `Square310x310Logo.png` y `Wide310x150Logo.png` | 142×142, 620×620 y 620×300 | Los otros tamaños del mosaico |

Las dos primeras son las que importan. En lo que es fácil equivocarse:

- **El doble de lo que dice el nombre.** En un televisor de 4K la consola las enseña a ese tamaño, y una del tamaño del nombre habría que
  estirarla.
- **Lo que rodea la pantalla de carga** coge el color que más se repite en el borde de arriba de esa imagen, para que no se note su marco.
  Una con el fondo liso es la que mejor queda.
- **Nada de texto dentro del archivo.** Un PNG exportado por un programa de capturas puede llevar una ruta o el nombre de un equipo, que
  es algo raro que entregar junto con una imagen.

Para volver a las sencillas, borra esa carpeta. Git no hace caso de lo que pongas en ella, así que actualizar este repositorio no la toca.
