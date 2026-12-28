**Español** · [English](../../en/tools/gfx.md)

# El editor de gráficos: `zxv-gfx`

`zxv-gfx` es el programa del PC para dibujar los gráficos de un juego de
ZX-V: sprites, tiles, mapas hechos con esos tiles, texturas para el modo 7 y
pantallas completas. Lo guarda todo en un fichero `.gfx`, que el BASIC carga
con `LOAD "nombre" GRAPHICS` y un programa en C lee con `zxv_gfxfile.h`.

Viene con el emulador, para Windows y Linux (en la AppImage,
`./ZX-V-*.AppImage zxv-gfx`). Habla español o inglés, el del sistema, y tiene
dos temas, oscuro y claro (desde la 1.3.0). Es software libre con la licencia
MIT: su código está en [`sdk/tools/gfx`](../../../sdk/tools/gfx) y se compila
solo con Qt 6 (`cmake -S sdk/tools/gfx -B build-gfx`).

Si prefieres no salir de la máquina, hay otro editor más sencillo dentro de
ella: [`gfxedit`](../sdk/graphics.md#el-editor-de-gráficos-de-la-máquina-gfxedit).
Y si ya tienes los dibujos en PNG, puedes convertirlos sin abrir el editor,
con [`png2gfx.py`](../sdk/graphics.md#imágenes-desde-ficheros-png-png2gfxpy).

## Tu primer sprite, paso a paso

De abrir el programa a ver tu dibujo en la máquina:

1. **Abre `zxv-gfx`.** Empieza con un fichero vacío, en la pestaña
   **Sprites**.
2. **Crea el sprite 0:** doble clic en el primer hueco del panel *Objetos*
   (o el botón **Crear** de *Propiedades*). Sale de 16 × 16, vacío. En
   *Propiedades* puedes cambiarle el ancho y el alto.
3. **Elige dos colores** en el panel *Paleta*: con el botón izquierdo del
   ratón, el color con el que pinta ese botón; con el derecho, el del otro.
   El color 8, el de los cuadros grises, es el **transparente**: por él se ve
   lo que haya debajo del sprite.
4. **Dibuja** en el lienzo con el lápiz (tecla P). Con la rueda del ratón y
   Ctrl acercas y alejas; la tecla G pone y quita la rejilla. Si te
   equivocas, Ctrl+Z.
5. **Guárdalo** (Ctrl+S) como `nave.gfx` en la carpeta que hace de tarjeta
   del emulador: `Documentos/ZX-V`, si no la has cambiado.
6. **Cárgalo en la máquina.** Abre el emulador y teclea este programa:

   ```
   10 LOAD "nave" GRAPHICS
   20 BORDER 0: PAPER 0: INK 7: CLS
   30 SPRITE 0,40,88
   40 SPRITE 0,120,64,0,"",64,64
   ```

   `LOAD … GRAPHICS` trae todos los gráficos del fichero. La línea 30 pinta
   el sprite 0 a su tamaño y la 40, ampliado a 64 × 64.

![La nave del ejemplo en la máquina: a su tamaño y ampliada](../../images/tools-gfx-first-es.png)

En un programa en C el camino es el mismo: metes el `.gfx` en el programa (o
lo lees de la tarjeta) y sacas de él cada sprite con `zxv_gfxfile_sprite`. Lo
cuenta [Leer un fichero `.gfx` en C](../sdk/graphics.md#leer-un-fichero-gfx-en-c).

A partir de aquí, lo mismo vale para las otras clases de gráficos: cada
pestaña tiene sus objetos, que se crean con un doble clic en su hueco, y
[`SPRITE`](../basic/reference.md#sprite), [`TILE`](../basic/reference.md#tile),
[`MAP`](../basic/reference.md#map) y [`TEXTURE`](../basic/reference.md#texture)
los usan por su número.

## La ventana

![La ventana de zxv-gfx con los sprites del ejemplo Estela, y los números de la tabla](../../images/tools-gfx-window-es.png)

| Nº | Qué es |
|---|---|
| 1 | **Los menús.** Todo lo que hace el programa está en ellos, con su tecla ([Los menús](#los-menús)) |
| 2 | **Las herramientas de dibujo:** lápiz, línea, caja, caja llena, elipse, elipse llena, rellenar, coger un color y seleccionar |
| 3 | **El pincel y la simetría**, y, a su derecha, deshacer y rehacer |
| 4 | **Objetos:** las miniaturas de los objetos de la pestaña, con su número. Un hueco de trazos es un objeto que no existe: doble clic lo crea |
| 5 | **Las pestañas:** una por clase de objeto ([Las clases de objetos](#las-clases-de-objetos)) |
| 6 | **El lienzo:** el objeto elegido, ampliado. Aquí se dibuja |
| 7 | **Paleta:** los 16 colores y los dos elegidos, el del botón izquierdo y el del derecho |
| 8 | **Propiedades:** el tamaño del objeto y lo que es propio de su clase, y los botones de crearlo y borrarlo |
| 9 | **Vista previa:** el objeto a su tamaño, animado o repetido |
| 10 | **La tira de animación** (solo en los sprites): los fotogramas de la animación y sus botones |
| 11 | **La barra de estado:** el aumento del lienzo y lo que ocuparían todos los gráficos en la máquina |

Los paneles (4, 7, 8 y 9) se pueden mover, soltar de la ventana y cerrar; en
el menú **Ver** se vuelven a abrir. Con el botón central del ratón se
arrastra la vista del lienzo.

## Las clases de objetos

| Pestaña | Cuántos | Tamaño | Para qué |
|---|---|---|---|
| **Sprites** | 256 (del 0 al 255) | De 1 × 1 a 1024 × 1024 | Todo lo que se mueve. El color 8 es transparente |
| **Tiles de 8** | Hasta 4096 | 8 × 8 | Las piezas con las que se hacen los mapas |
| **Tiles de 16** | Hasta 4096 | 16 × 16 | Lo mismo, con piezas más grandes |
| **Mapas** | 16 | En celdas, las que quieras | Un escenario: en cada celda, un tile y sus atributos |
| **Texturas** | 4 | Cuadradas, de 2 a 256 de lado (2, 4, 8…) | El suelo del modo 7 |
| **Pantallas** | 256 | La pantalla del modo 0 o la del 1 | Una imagen completa: una portada, una pantalla de carga |

- Los **sprites, mapas, texturas y pantallas** tienen número fijo: borrar uno
  deja su hueco vacío y los demás siguen con el suyo.
- Los **tiles** van seguidos. **Añadir un tile** pone uno al final. **Quitar
  este tile** baja un número a todos los de detrás; los mapas siguen
  enseñando los mismos tiles, y las celdas que tenían el que se quita pasan
  al tile 0.
- Un **mapa** usa los tiles de 8 o los de 16; se elige en *Propiedades*.

## Dibujar

Las herramientas están en la barra y en el menú **Herramientas**. El botón
izquierdo del ratón pinta con un color y el derecho con el otro; **X** los
cambia entre sí.

| Herramienta | Tecla | Qué hace |
|---|---|---|
| Lápiz | P | Pinta al arrastrar. Con Mayús y un clic, una recta desde donde acabó el trazo anterior |
| Línea | L | Una recta. Con Mayús, horizontal, vertical o a 45 grados |
| Caja y caja llena | R, Mayús+R | Un rectángulo. Con Mayús, un cuadrado |
| Elipse y elipse llena | E, Mayús+E | Una elipse. Con Mayús, un círculo |
| Rellenar | F | Cambia el color de la zona del mismo color que tocas |
| Coger un color | K | Coge el color del píxel que tocas, para el botón con el que lo tocas |
| Seleccionar y mover | S | Marca un rectángulo; arrastrándolo se mueve |

- **El pincel** (desde la 1.3.0), en la barra: de 1 a 8 píxeles de lado, para
  el lápiz, la línea y las figuras vacías. Con más de uno se ve bajo el
  puntero lo que va a pintar.
- **La simetría** (desde la 1.3.0; M, de izquierda a derecha, y Mayús+M, de
  arriba abajo; las dos a la vez, en cuatro): lo que pintas a un lado del
  eje, que pasa por el centro de la imagen, se pinta espejado al otro. Vale
  para el lápiz, las figuras y el relleno: para una nave, una cara o un tile
  que tiene que casar consigo mismo.
- **Lo seleccionado** se mueve arrastrándolo, se copia, se corta, se vacía,
  se espeja (H y V) y se gira (`[` y `]`). **Enter** lo deja donde está y
  **Esc** lo devuelve a su sitio. Sin nada seleccionado, espejar, girar y
  mover valen para la imagen entera.
- **Mover** (Ctrl y los cursores) desplaza la imagen un píxel: lo que sale
  por un lado entra por el otro. Para ver cómo casa un tile con sus vecinos.
- **Cambiar un color por otro** (Ctrl+H, desde la 1.3.0): todos los píxeles
  del color del botón izquierdo pasan al del derecho, en la imagen o, si hay
  algo seleccionado, solo en ello.
- **Una imagen de referencia** (*Ver > Imagen de referencia*, desde la
  1.3.0): una imagen cualquiera, un PNG por ejemplo, que se ve encima del
  objeto, tenue y ajustada a su tamaño, para calcarla. **T** la enseña y la
  esconde. Cada objeto puede tener la suya.
- **Copiar y pegar** usan el portapapeles del sistema: lo copiado se pega en
  otros programas como imagen, y una imagen de otro programa se pega con los
  colores de ZX-V, el más cercano a cada píxel.
- **Deshacer y rehacer** no tienen límite.

## Los mapas

Un mapa se pinta con tiles. Con un mapa abierto sale otro panel, **Tiles
para pintar**, con el juego de tiles del mapa: un clic elige el tile, y
debajo están sus atributos (espejado en horizontal, en vertical, con el
color 8 transparente, y delante de los sprites). El botón izquierdo pone el
tile elegido y el derecho, el tile 0. Doble clic en un tile del panel lo
abre para dibujarlo.

Desde la 1.3.0:

- **El sello.** Con **Coger** (K), un clic coge el tile de una celda y,
  arrastrando, un trozo del mapa: una puerta de 2 × 3, una sala entera. El
  lápiz, la caja y el relleno pintan con él, repitiéndolo, y antes de pintar
  se ve bajo el puntero lo que se va a poner. El botón derecho sigue
  borrando una sola celda. Esc, o elegir un tile en el panel, quita el
  sello.
- **Seleccionar un trozo** (S) para moverlo arrastrando, copiarlo, cortarlo,
  pegarlo (también en otro mapa con tiles del mismo tamaño), vaciarlo o
  espejarlo: las celdas cambian de sitio y cada una pasa a pintarse
  espejada. Con *Seleccionar todo* y arrastrando se mueve el mapa entero,
  por ejemplo para hacer sitio por la izquierda o por arriba después de
  agrandarlo.
- **La guía de pantallas** (Mayús+G): una línea cada tantas celdas, para ver
  dónde acaba cada pantalla. De salida es la pantalla de la máquina (32 × 24
  celdas con tiles de 8 y 16 × 12 con tiles de 16); cada mapa puede tener la
  suya, en *Propiedades*: 16 × 11 para un juego por salas con una fila de
  marcador, por ejemplo.
- **Los tiles que no usa ningún mapa** salen tachados en el panel, y
  *Editar > Cambiar un tile por otro* lo cambia en el mapa, o en todos los
  que tienen tiles de ese tamaño, sin tocar los atributos de cada celda.
- *Ver > Marcar las celdas de delante* señala en el lienzo las que se pintan
  por encima de los sprites.

## Las animaciones

Una animación es un grupo de sprites seguidos (desde la 1.3.0). Se marca con
**Animación desde aquí**, en la tira de debajo del lienzo, y la tira enseña
entonces sus fotogramas.

- Con un clic en la tira, o con `,` y `.`, se pasa de un fotograma a otro.
- **Ver** (Espacio) la pone en marcha en el lienzo; un clic la para.
- **El papel cebolla** (O) calca en azul, debajo del fotograma que dibujas,
  el anterior; y el siguiente, en rojo, si lo pides en el menú *Animación*.
- **Duplicar** (Ctrl+D) copia el fotograma en el sprite siguiente, para
  retocarlo. Si ese sprite ya existe, pregunta antes de abrir hueco, porque
  los sprites de detrás cambian de número y un programa que los use tendría
  que cambiar.
- Cuántas imágenes tiene y lo que dura cada una se ponen en *Vista previa*.

Las animaciones son del editor: las recuerda para cada fichero, pero no van
en el `.gfx` ni la máquina sabe nada de ellas. Tu programa sigue enseñando
en cada momento el sprite que quiere.

## Las texturas y las pantallas

- **Una textura** es el suelo del [modo 7](../sdk/graphics.md#modo-7). En
  *Propiedades* están su lado, si se repite, el color de fuera (el que se ve
  más allá de su borde si no se repite) y si el color 8 es transparente.
  *Ver > La textura en el modo 7* (Ctrl+7) la enseña como suelo: los
  cursores, o el ratón arrastrando, mueven y giran la vista, y RePág, AvPág
  o la rueda suben y bajan la cámara.
- **Una pantalla** es una imagen completa del modo 0 (256 × 192) o del modo 1
  (512 × 384), con su borde. El modo se elige al crearla y ya no cambia.
  Puede tener **sus propios colores**: doble clic en un color de la paleta
  lo cambia por cualquier otro, y la pantalla pasa a llevar su paleta. El
  botón **Colores de siempre** se la quita. El BASIC la pone en pantalla con
  [`LOAD "nombre" SCREEN$`](../basic/reference.md#load), y un programa en C
  puede llevarla como [pantalla de carga](../sdk/reference.md#la-pantalla-de-carga).

## Importar y exportar

**Archivo > Importar una imagen** (Ctrl+I, o arrastrando la imagen a la
ventana) convierte un PNG, con los colores de ZX-V más cercanos a los suyos.
(Arrastrar un `.gfx` a la ventana lo abre.) El cuadro pregunta qué es:

| Lo que es | Qué hace |
|---|---|
| Un sprite | La imagen entera, en el sprite que digas |
| Una hoja de sprites | La corta en sprites del tamaño que digas, desde el número que digas |
| Tiles | La corta en tiles de 8 o de 16 |
| Un nivel: tiles y el mapa | La corta en tiles, aprovecha los repetidos (y, si lo marcas, los espejados) y hace el mapa que la dibuja |
| Una textura | La imagen, como textura; puede repetirse |
| Una pantalla | La imagen, como pantalla: de 256 × 192 es del modo 0 y de 512 × 384, del 1; de 320 × 240 o 640 × 480, la pantalla con su borde. El borde, el de la imagen o el color que digas. Guarda sus colores, 16 como mucho, con su paleta |

Con **El color del píxel de arriba a la izquierda también es transparente**,
ese color pasa a ser el 8: para dibujos hechos sobre un fondo liso. Sale lo
mismo que con [`png2gfx.py`](../sdk/graphics.md#imágenes-desde-ficheros-png-png2gfxpy)
y las mismas órdenes.

**Archivo > Exportar como PNG** (Ctrl+E) guarda el objeto, el juego de tiles
o el mapa dibujado.

## Los menús

**Archivo**

| Opción | Tecla | Qué hace |
|---|---|---|
| Nuevo | Ctrl+N | Empieza un fichero vacío |
| Abrir... | Ctrl+O | Abre un `.gfx` |
| Abrir reciente | | Los últimos que has abierto |
| Guardar, Guardar como... | Ctrl+S, Ctrl+Mayús+S | Guarda el `.gfx` |
| Importar una imagen... | Ctrl+I | [Importar y exportar](#importar-y-exportar) |
| Exportar como PNG... | Ctrl+E | Guarda lo que ves como imagen |
| Salir | Ctrl+Q (en Linux) | Cierra el programa; si hay cambios sin guardar, pregunta |

**Editar**

| Opción | Tecla | Qué hace |
|---|---|---|
| Deshacer, Rehacer | Ctrl+Z, Ctrl+Y (o Ctrl+Mayús+Z) | Sin límite |
| Cortar, Copiar, Pegar | Ctrl+X, Ctrl+C, Ctrl+V | Con el portapapeles del sistema; en un mapa, celdas |
| Vaciar | Supr | Borra lo seleccionado, o la imagen entera |
| Seleccionar todo | Ctrl+A | |
| Dejarlo aquí | Enter | Fija lo que se estaba moviendo o pegando |
| Quitar la selección | Esc | Lo devuelve a su sitio; en un mapa, quita también el sello |
| Espejo horizontal, Espejo vertical | H, V | De lo seleccionado o de la imagen |
| Girar a la derecha, Girar a la izquierda | `]`, `[` | Un cuarto de vuelta (no en los mapas) |
| Mover | Ctrl+cursores | Desplaza la imagen un píxel, dando la vuelta |
| Cambiar los dos colores | X | El del botón izquierdo por el del derecho |
| Cambiar el color izquierdo por el derecho | Ctrl+H | En la imagen o en lo seleccionado |
| Cambiar un tile por otro... | | En un mapa, o en todos los de ese tamaño de tile |

**Herramientas:** las de [Dibujar](#dibujar), y las dos simetrías.

**Ver**

| Opción | Tecla | Qué hace |
|---|---|---|
| Acercar, Alejar | Ctrl++, Ctrl+- | También con Ctrl y la rueda: de 1 a 64 aumentos |
| Verlo entero | Ctrl+0 | El aumento con el que cabe en el lienzo |
| Rejilla | G | Las líneas entre píxeles (o entre celdas) |
| Tema | | Oscuro o claro; lo recuerda |
| Imagen de referencia..., Ver la imagen de referencia, Quitar la imagen de referencia | T (verla) | [Dibujar](#dibujar) |
| Objetos, Paleta, Propiedades, Vista previa, Tiles para pintar | | Abre o cierra cada panel |
| Guía de pantallas | Mayús+G | En los mapas |
| Marcar las celdas de delante | | En los mapas |
| La textura en el modo 7... | Ctrl+7 | En las texturas |

**Animación**

| Opción | Tecla | Qué hace |
|---|---|---|
| Fotograma anterior, Fotograma siguiente | `,`, `.` | |
| Verla en marcha | Espacio | |
| Papel cebolla | O | Calca el fotograma anterior |
| Calcar también el siguiente | | |
| Duplicar el fotograma | Ctrl+D | En el sprite siguiente |
| Animación desde este sprite | | Empieza una animación en el sprite elegido |
| Quitar la animación | | Los sprites se quedan |

**Ayuda > Acerca de zxv-gfx** dice la versión.

## Los paneles

**Paleta.** Los 16 colores. Clic con el botón izquierdo: el color de ese
botón; con el derecho, el del otro. Debajo se ven los dos elegidos. En una
pantalla, doble clic en un color lo cambia.

**Propiedades**, según la pestaña:

| Pestaña | Lo que tiene |
|---|---|
| Sprites | Ancho y alto, de 1 a 1024 |
| Tiles | Cuántos hay; **Añadir un tile** y **Quitar este tile** |
| Mapas | Ancho y alto en celdas, si usa tiles de 8 o de 16, **Se repite** y la guía de pantallas |
| Texturas | El lado, **Se repite**, **Color de fuera** y **El 8 es transparente** |
| Pantallas | El modo y el borde; **Colores de siempre** |

En todas, **Crear** hace el objeto del hueco elegido y **Borrar** lo quita.

**Vista previa.** El objeto a su tamaño, con el **Aumento** que le pongas
(de 1 a 8). Los sprites se pueden **animar**: el elegido y los siguientes, o
la animación entera, con cuántas **imágenes** (de 1 a 64) y lo que dura
**cada una**, en sesentavos de segundo (de 1 a 60). Los tiles salen
repetidos 3 × 3, para ver si casan, y las texturas, 2 × 2. Las texturas
tienen además el botón **Ver como suelo del modo 7**.

**Tiles para pintar** sale con los mapas: [Los mapas](#los-mapas).

## Todas las teclas

| Tecla | Qué hace |
|---|---|
| P, L, R, E, F, K, S | Lápiz, línea, caja, elipse, rellenar, coger un color (en un mapa, el sello) y seleccionar |
| Mayús+R, Mayús+E | Caja llena y elipse llena |
| Mayús, al dibujar | Rectas a 45 grados, cuadrados y círculos; con el lápiz, une con el trazo anterior |
| M, Mayús+M | Simetría de izquierda a derecha y de arriba abajo |
| X | Cambia entre sí los dos colores |
| H, V | Espejo horizontal y vertical |
| `[`, `]` | Girar a la izquierda y a la derecha |
| Ctrl+cursores | Mover la imagen |
| Ctrl+H | Cambiar el color izquierdo por el derecho |
| Enter, Esc | Dejar lo seleccionado donde está, o devolverlo a su sitio |
| Supr | Vaciar |
| Ctrl+A | Seleccionar todo |
| Ctrl+X, Ctrl+C, Ctrl+V | Cortar, copiar y pegar |
| Ctrl+Z, Ctrl+Y (o Ctrl+Mayús+Z) | Deshacer y rehacer |
| G, Mayús+G | La rejilla y la guía de pantallas |
| T | Ver o esconder la imagen de referencia |
| Ctrl++, Ctrl+-, Ctrl+0 | Acercar, alejar y verlo entero |
| Ctrl+7 | La textura en el modo 7 |
| `,`, `.` | Fotograma anterior y siguiente |
| Espacio | Ver la animación en marcha |
| O | Papel cebolla |
| Ctrl+D | Duplicar el fotograma |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Mayús+S | Nuevo, abrir, guardar y guardar como |
| Ctrl+I, Ctrl+E | Importar una imagen y exportar como PNG |

Con el ratón: la rueda con Ctrl acerca y aleja, y el botón central arrastra
la vista.

## Lo que va en el fichero y lo que no

En el `.gfx` van los gráficos, y nada más: es lo que carga la máquina. Lo
que es del editor lo recuerda él en este PC, para cada fichero: las
animaciones, la guía de pantallas de cada mapa y la imagen de referencia de
cada objeto. Si llevas el `.gfx` a otro PC, los gráficos van enteros, pero
eso otro hay que ponerlo de nuevo.

La barra de estado dice lo que ocuparían todos los gráficos del fichero en
la memoria de la máquina, para saber si caben.

## Desde la línea de órdenes

```
zxv-gfx [FICHERO.gfx]
```

Abre ese fichero. Con `--lang es` o `--lang en` habla ese idioma (si no, el
del sistema); `--help` y `--version`, lo de siempre.

Para guiones y pruebas, `--screenshot CAPTURA.png [--section N] [--object N]`
abre el fichero, guarda la ventana (con la pestaña N, de 0 a 5, y el objeto
N de esa pestaña elegido) y acaba. Así están hechas las capturas de esta
página.
