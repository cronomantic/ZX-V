[English](../en/emulator.md) · **Español**

# El emulador

El emulador es ZX-V hecho software. Ejecuta la misma ROM (el BASIC) que la
máquina real, así que un programa que funciona en el emulador funciona en el
hardware, y al revés. Viene en varias formas:

| Programa | Qué es |
|---|---|
| **`zxv`** | La aplicación de escritorio, con menús, depurador y ajustes que se recuerdan. La que casi todo el mundo quiere |
| **`zxv-sdl`** | Una ventana sencilla sin menús, que se maneja con atajos de teclado |
| **`zxv-cli`** | Sin ventana: va tan rápido como puede, para guiones, pruebas y capturas |
| **La versión web** | La misma máquina en el navegador |
| **`sdimg`** | Una pequeña herramienta para crear y llenar imágenes de tarjeta SD |
| **`zxv-gfx`** | El editor de gráficos: sprites, tiles, mapas, texturas y pantallas en ficheros `.gfx` (ver [su manual](tools/gfx.md)) |
| **`zxv-check`** | Comprueba listados BASIC sin la máquina (ver [abajo](#zxv-check-comprobar-listados)) y convierte programas del Spectrum (ver [Convertir programas del Spectrum](#convertir-programas-del-spectrum)) |
| **`zxv-tracker`** | El tracker: música para los dos AY y los canales de muestras (canciones `.zxm` y módulos PT3) y efectos AYFX, los que toca la biblioteca de música del SDK (ver [su manual](tools/tracker.md)) |
| **`zxv-music`** | Convierte PT3, TurboSound, MOD, S3M, XM y MIDI al formato de música propio, `.zxm`, y a PT3 lo que solo usa los AY (ver la [guía del SDK](sdk/README.md#el-formato-propio-zxm-y-zxv-music)) |
| **`zxv-link`** | Manda programas a la máquina de verdad desde el PC y los ejecuta, por la tira J5 de la placa con un adaptador USB-serie (o por Wi-Fi, con una Pico 2 W), y sirve una carpeta como su unidad `EXT:` (ver [El firmware](hardware/firmware.md#cargar-programas-desde-el-pc-j5)) |
| **`zxv-link-gui`** | Lo mismo que `zxv-link`, con ventana: la máquina (por cable o por Wi-Fi, y emparejarla), ejecutar un fichero del PC directo a la memoria, y la tarjeta, la ROM y `EXT:` como un explorador (ejecutar, mandar, traer, carpetas, renombrar, borrar); con el informe de la máquina (ver [su manual](tools/link.md)) |

Los paquetes de Windows y Linux traen `zxv`, `zxv-sdl`, `zxv-cli`, `sdimg`, `zxv-check`, `zxv-gfx`, `zxv-tracker`, `zxv-music`, `zxv-link` y `zxv-link-gui`,
además de los ejemplos (la carpeta `examples`) y la unidad `ROM:`
(`romdisk.bin`). Cómo descargarlos se explica en
[Primeros pasos](getting-started.md#descarga). No hay paquete para macOS: en un
Mac, usa [la versión web](#la-versión-web).

## La aplicación de escritorio (`zxv`)

`zxv` abre una ventana con la pantalla de la máquina, menús y una barra de
estado. La imagen se escala sin deformarse al cambiar el tamaño de la ventana.
Lo que eliges (tamaño, tarjeta SD, ficheros recientes, opciones) se recuerda
para la próxima vez.

### Los menús

**Archivo**

| Opción | Qué hace |
|---|---|
| Abrir... (Alt+O) | Abre un programa, un listado, una instantánea o una imagen de tarjeta ([ver abajo](#abrir-ficheros)) |
| Volver a abrir (Alt+L) | Abre otra vez el último fichero (útil después de recompilar tu programa) |
| Recientes | Los ficheros abiertos últimamente |
| Grabar el programa... (Alt+G) | Graba el programa BASIC en la tarjeta: eliges el nombre y el emulador teclea el `SAVE` por ti (el BASIC tiene que estar en su editor, no ejecutando un programa) |
| Guardar una instantánea... (Alt+I) | Guarda todo el estado de la máquina en un fichero `.zxvs` |
| Cargar una instantánea... | Sigue desde una instantánea |
| Volver a la instantánea (Alt+U) | Vuelve a la última instantánea guardada o cargada |
| Tarjeta SD | Elige la tarjeta: una carpeta, una imagen de tarjeta, la de siempre (Documentos/ZX-V) o ninguna; y abre la carpeta de la tarjeta en el PC |
| Unidad EXT: | La carpeta que sirve la unidad `EXT:`: una carpeta o ninguna (sin servidor); y abre esa carpeta en el PC ([ver abajo](#la-unidad-ext)) |
| Guardar la imagen (Alt+S) | Guarda la pantalla en PNG, en tu carpeta *Imágenes/ZX-V* |
| Grabar el sonido... | Graba todo lo que suena en un fichero `.wav`, hasta que vuelves a elegir la opción para parar |
| Grabar vídeo... (Alt+W) | Graba la pantalla con su borde y el sonido en un vídeo `.webm`, hasta que vuelves a elegir la opción para parar ([ver abajo](#capturas-sonido-y-vídeo)) |
| Salir (Alt+Q) | Cierra el emulador |

**Máquina**

| Opción | Qué hace |
|---|---|
| Parada (Alt+P) | Para la máquina o la deja seguir |
| Reiniciar (Alt+R) | Un reinicio completo, como apagar y encender: el programa que haya en memoria se pierde |
| Ctrl+Alt+Supr (reinicia la máquina) (Ctrl+Alt+Fin) | El reset de emergencia: para lo que esté en marcha y reinicia la máquina, como el Ctrl+Alt+Supr de la placa; el programa BASIC que haya en memoria se pierde |
| Pegar texto (Alt+V) | Teclea en la máquina el texto del portapapeles, como si lo escribieras tú |

**Ver**: el tamaño de la ventana (x1 es 640 × 480, hasta x4), el borde, el
escalado, la pantalla completa (Alt+Enter, sin menús) y la barra de estado. El borde es
lo que rodea el área de 512 × 384 en la que se dibuja: **Completo** enseña lo
que la máquina de verdad manda a la pantalla (640 × 480), **Pequeño**
(576 × 432) lo recorta y **Sin borde** deja solo el área de dibujo. Se recuerda para la próxima vez. Los
tamaños con los que la ventana no cabe en la pantalla salen en gris, con el
aviso «no cabe en esta pantalla»: con el borde completo, x2 necesita una
pantalla de unos 1920 × 1080 (más alta si se ve la barra de estado), y x3 y x4,
una más grande. Si el tamaño guardado no cabe (en otra pantalla, o con otro
borde), la ventana se queda en el mayor que cabe y la barra de estado lo dice.
Con dos pantallas, cuenta aquella en la que está la ventana: si la llevas a
una en la que no cabe, se achica igual; si la llevas a una más grande, no
crece sola, elige el tamaño en el menú. Para verla más grande, la pantalla
completa. **Escalado** dice cómo llena la
imagen la ventana cuando la agrandas: **Mantener la proporción** (lo normal:
tan grande como quepa sin deformarse), **Escala entera** (solo a x1, x2,
x3..., con todos los píxeles iguales) o **Llenar la ventana**, aunque la
imagen se deforme. Cuando no es una escala entera, la imagen se amplía con
los bordes de los píxeles suavizados, sin filas más gruesas que otras.

**Dibujar con** dice quién hace ese trabajo: la tarjeta gráfica, con
**Direct3D 11** (en Windows) u **OpenGL**, o **la CPU**. Con la tarjeta
gráfica el emulador gasta mucha menos CPU, sobre todo en pantalla completa
(a 1900 × 1000, unas tres veces y media menos), y la imagen sale igual.
**Automático**, lo normal, usa Direct3D 11 en Windows y OpenGL en Linux, y
dice con cuál va. Se cambia en el momento (la ventana parpadea al pasar de
una a otra) y se recuerda; si la elegida no funciona en tu PC, se dibuja con
la CPU y lo dice la barra de estado.

**Opciones**

| Opción | Qué hace |
|---|---|
| Idioma | Español, inglés o automático (el de tu sistema). Cambia los menús y la máquina ([ver abajo](#el-idioma)) |
| Sin sonido | Quita el sonido |
| CPU sin límite de velocidad | La máquina va todo lo deprisa que permita tu PC ([ver abajo](#la-velocidad)) |
| Modo estricto | Avisa de lo que haga un programa que la máquina real no permitiría (para programadores) |
| Ocultar el puntero del PC sobre la imagen | Para los programas que dibujan su propio puntero del ratón |
| Programas de fuera de la tarjeta | Qué hacer al abrir un programa que no está en la tarjeta SD: preguntar, copiarlo a la tarjeta o usar su carpeta como tarjeta |

**Depurar**: la ventana del depurador (Alt+D), cargar los símbolos de un
programa, una instrucción (Alt+N), hasta el final del frame (Alt+F), el
servidor GDB, el depurador del BASIC (Alt+B) y su servidor para VS Code, y los
avisos del modo estricto. Ver [Depuración](#depuración).

**Ayuda**: el teclado y los atajos, esta documentación (la que trae el
paquete, que se lee sin conexión, o si no la de la web) y la versión.

### El teclado

Se teclea como en cualquier PC, con tu propia distribución de teclado: lo que
pone en la tecla es lo que sale. El BASIC y su editor usan directamente las
teclas del PC:

| Tecla | En ZX-V |
|---|---|
| Enter | Guarda la línea o ejecuta una orden |
| Esc | **BREAK**: para el programa en marcha. En el editor, deshace los cambios de la línea |
| Tab | **EDIT**: el menú de opciones del editor |
| Flechas, Inicio, Fin, RePág, AvPág, Ctrl+←/→ | Se mueven por el listado |
| Retroceso, Supr | Borran a la izquierda o bajo el cursor |
| Ctrl+Alt+Supr, Ctrl+Alt+Fin | Reset de emergencia: reinicia la máquina; el programa en memoria se pierde |

Windows se queda Ctrl+Alt+Supr para sí, y algunos escritorios de Linux
también: por eso el emulador también reinicia con **Ctrl+Alt+Fin** (como el
Escritorio remoto de Windows), y está **Máquina > Ctrl+Alt+Supr (reinicia la
máquina)**. Ctrl+Alt+Fin solo reinicia en el emulador: en la placa, que no
tiene ese problema, llega al programa como cualquier otra tecla.

El editor se explica en [El editor](basic/editor.md).

Como Ctrl es de la máquina, todos los atajos del emulador van con **Alt**. La
tecla Alt sola no abre la barra de menús.

| Atajo | Qué hace |
|---|---|
| Alt+O, Alt+L | Abrir; volver a abrir el último fichero |
| Alt+G | Grabar el programa BASIC en la tarjeta |
| Alt+I, Alt+U | Guardar una instantánea; volver a ella |
| Alt+V | Pegar texto |
| Alt+R | Reinicio completo |
| Alt+P | Parar o seguir |
| Alt+S | Guardar la imagen |
| Alt+W | Grabar vídeo, o parar |
| Alt+Enter | Pantalla completa |
| Alt+D | El depurador |
| Alt+B | [El depurador del BASIC](tools/basic-debugger.md) (en `zxv-sdl` y en la versión web, Alt+B cambia el borde) |
| Alt+N, Alt+F | Una instrucción; hasta el final del frame |
| Alt+Q | Salir |

**Las teclas del Spectrum.** Algunos programas, sobre todo los que vienen del
ZX Spectrum, leen el teclado como la rejilla de teclas del Spectrum (con `IN` o
`INKEY$`). Para ellos, el teclado del PC también pulsa las teclas del Spectrum:
las letras y las cifras son ellas mismas, Mayús es CAPS SHIFT, Ctrl es
SYMBOL SHIFT, Retroceso es DELETE (CAPS SHIFT + 0), Esc es BREAK
(CAPS SHIFT + SPACE) y las flechas son CAPS SHIFT + 5, 6, 7 y 8. Los signos
siguen al carácter que da tu tecla: la que escribe `"` pulsa SYMBOL SHIFT + P,
sea cual sea tu distribución. Normalmente no tienes que pensar en esto.

### El ratón y los mandos

**El ratón** no hay que capturarlo: mientras el puntero del PC está sobre la
imagen, el de la máquina va al mismo sitio, y los botones y la rueda son de la
máquina. Al salir de la imagen vuelve a ser el puntero de tu PC. Si un programa
dibuja su propio puntero, **Opciones > Ocultar el puntero del PC sobre la
imagen** quita el que sobra.

**Las coordenadas del ratón**: con el puntero sobre el área de dibujo, la
barra de estado dice a qué punto señalas, con los números que hay que teclear
en el programa. Sirve para decidir dónde va un texto o un gráfico mientras
pruebas un juego:

```
AT 10,5 · x,y 43,85 · PLOT 43,90
```

Es **un solo punto, dicho de tres maneras**: la primera, en caracteres, y las
otras dos, en píxeles:

| Lo que sale | Unidad | Orden | Se cuenta desde | Para |
|---|---|---|---|---|
| `AT 10,5` | **Caracteres** de 8 × 8 píxeles | Fila, columna | Arriba a la izquierda | `PRINT AT`, `SCREEN$`, `ATTR` |
| `x,y 43,85` | **Píxeles** | x, y | Arriba a la izquierda | `SPRITE`, `TILE`, `BOX`..., y los programas en C |
| `PLOT 43,90` | **Píxeles** | x, y | **Abajo** a la izquierda | `PLOT`, `CIRCLE`, `POINT` |

Así, con esos números:

```
10 PRINT AT 10,5; "A"
20 BOX 2, 43,85, 20,10
30 PLOT 43,90
```

escribe la letra en el carácter que señalas (el píxel 43,85 está en la
columna 5, que va de la x 40 a la 47, y en la fila 10, de la y 80 a la 87),
pone ahí la esquina de un rectángulo y pinta ese mismo píxel.

- **Cuidado con el orden:** en `AT` va primero la **fila** (lo vertical) y
  luego la columna, como en `PRINT AT`; en los píxeles, primero la **x** (lo
  horizontal).
- **Cuidado con la `y`:** la de `x,y` crece hacia abajo, y la de `PLOT`, hacia
  arriba, como en el Spectrum. No se pueden cambiar una por otra. `PLOT` no
  llega a las 16 líneas de píxeles de abajo: ahí solo salen las otras dos.
- **Los píxeles son los de ZX-V**, no los de tu monitor: no cambian con el
  tamaño de la ventana. Dependen del modo que se ve:

  | Modo | Caracteres (filas, columnas) | Píxeles (x, y) |
  |---|---|---|
  | 0 | 0 a 23, 0 a 31 | 0 a 255, 0 a 191 |
  | 1 | 0 a 47, 0 a 63 | 0 a 511, 0 a 383 |

  El editor del BASIC va en el modo 1: mira los números con tu programa en
  marcha, no en el editor.
- **Con `SCROLL`, `RASTER SCROLL` o una página más grande que la pantalla**, son
  los del punto **de la página** que se ve ahí, que es donde dibujan todas esas
  órdenes, y pueden pasar de los de la tabla. `MOUSE 0` y `MOUSE 1`, en cambio,
  son píxeles contados desde la esquina de la pantalla.
- En el borde no sale nada. Si un mensaje de la barra no cabe con ellas, se
  quitan mientras se ve el mensaje.

Desde la 1.1.0.

**Los mandos** funcionan en cuanto los conectas, hasta cuatro; el primero es el
jugador 1, el segundo, el jugador 2, y así. La cruceta o el stick izquierdo son las direcciones,
y los botones son:

| Mando (nombres de Xbox) | ZX-V |
|---|---|
| A | Fuego 1 |
| B | Fuego 2 |
| X | Fuego 3 |
| Y | Fuego 4 |
| LB | L |
| RB | R |
| Start (Menú) | Start |
| Back (Vista) | Select |

En un mando de PlayStation son ✕, ○, □, △, L1 y R1. El teclado del PC no se convierte en
un mando; la mayoría de los juegos, como *Estela*, admiten las dos cosas.

### La tarjeta SD

La máquina guarda tus ficheros en su tarjeta SD. En `zxv` se elige en
**Archivo > Tarjeta SD**:

- **La de siempre (Documentos/ZX-V):** la de partida. La primera vez, `zxv`
  crea esta carpeta y copia en ella los ejemplos.
- **Una carpeta...:** cualquier carpeta de tu PC hace de tarjeta. Todo lo que
  grabe la máquina va ahí, y lo que copies ahí con el explorador de archivos
  está en la tarjeta. **Abrir la carpeta** la abre en el explorador.
- **Una imagen de tarjeta...:** un fichero `.img` con una tarjeta entera,
  formateada en FAT, FAT32 o exFAT. Puede ser una copia de una tarjeta de
  ZX-V de verdad, hecha con `dd` en Linux o con un programa como Win32 Disk
  Imager en Windows, y una imagen también se puede grabar en una tarjeta.
- **Sin tarjeta:** como si se hubiera sacado la tarjeta. El BASIC dice entonces
  `U No hay tarjeta SD`.

Una carpeta se comporta como una tarjeta de verdad: no se distinguen las
mayúsculas de las minúsculas (`JUEGO.ZVB` y `juego.zvb` son el mismo fichero) y
los programas no ven nada fuera de la carpeta. Los nombres solo pueden llevar
letras sin tildes, cifras y algunos signos, hasta 63 caracteres; los ficheros
con otros nombres no aparecen. Y, como en la tarjeta, un fichero que la
máquina tiene abierto no se puede abrir para escribir, borrar ni renombrar
(`ZXV_E_ACCESS`). La unidad `EXT:` sí lo deja, como el servidor de `zxv-link`.
En Windows, además, una carpeta no admite los nombres que Windows reserva
para sus dispositivos: `CON`, `PRN`, `AUX`, `NUL`, de `COM1` a `COM9` y de
`LPT1` a `LPT9`, con cualquier extensión (`F Nombre de fichero no válido` en el
BASIC, `ZXV_E_NAME` en C); en la tarjeta de verdad y en una imagen son
nombres normales.

**`sdimg`** crea y llena imágenes de tarjeta desde la línea de órdenes:

```sh
sdimg new tarjeta.img 64 fat32            # una imagen nueva de 64 MB (fat, fat32 o exfat)
sdimg put tarjeta.img juego.zvb /juego.zvb   # copia un fichero a la imagen
sdimg get tarjeta.img /juego.zvb juego.zvb   # copia un fichero de la imagen
sdimg mkdir tarjeta.img /juegos           # crea una carpeta
sdimg ls tarjeta.img /                    # lista una carpeta, con las fechas
```

| Orden | Qué hace |
|---|---|
| `new IMAGEN MEGAS [fat\|fat32\|exfat]` | Crea una imagen vacía de ese tamaño. Sin el formato, elige el que corresponde al tamaño |
| `put IMAGEN FICHERO RUTA` | Copia un fichero del PC a la imagen. Crea las carpetas de la ruta que falten |
| `get IMAGEN RUTA FICHERO` | Copia un fichero de la imagen al PC |
| `mkdir IMAGEN RUTA` | Crea una carpeta, y las de antes si faltan |
| `ls IMAGEN [RUTA]` | Lista una carpeta (sin la ruta, la raíz): el nombre, el tamaño y la fecha |

`sdimg` habla el idioma de tu sistema; `--lang en` o `--lang es` delante de la
orden lo cambia.

**La unidad `ROM:`**, con los ejemplos de serie, es el fichero `romdisk.bin` que
está junto al emulador. Si falta, `ROM:` está vacía.

### La unidad EXT:

**La unidad `EXT:`** es la carpeta que en la máquina real sirve otro equipo
por la tira J5 o por Wi-Fi (ver [La unidad EXT:](hardware/firmware.md#la-unidad-ext)).
En el emulador la sirve el propio emulador; en `zxv`, desde **Archivo >
Unidad EXT:**:

- **Una carpeta...:** esa carpeta es `EXT:`. La máquina puede leer y escribir
  en ella, con las mismas reglas de nombres que la tarjeta. **Abrir la
  carpeta** la abre en el explorador.
- **Sin servidor:** como la placa sin nada conectado: todo lo de `EXT:` da
  `V Error de disco (EXT: sin servidor)`.

Se puede cambiar con la máquina en marcha, sin reiniciarla, y se recuerda.
En `zxv-sdl` y `zxv-cli`, con `--ext CARPETA`; sin ella, `EXT:` no tiene
servidor. En la versión web, desde su menú Archivo, en Chrome y Edge (ver
[La versión web](#la-versión-web)).

### Abrir ficheros

**Archivo > Abrir...** (Alt+O), arrastrar un fichero a la ventana o darlo en la
línea de órdenes (`zxv juego.zvb`) hacen lo mismo:

| Fichero | Qué pasa |
|---|---|
| `.zvb`, `.zxv`, `.tap`, `.tzx` | La máquina se reinicia y el programa se carga con `LOAD`, igual que lo harías en la máquina. Si está en una subcarpeta de la tarjeta, el emulador entra antes en ella con `CD`, por si el programa carga más ficheros de ahí |
| `.bas` | Un listado BASIC en texto: como un programa, se carga con `LOAD` (el BASIC lo convierte en programa y comprueba cada línea) |
| `.txt` | Un texto, que se teclea solo en el editor, línea a línea: un listado, u órdenes como `RUN` |
| `.zxvs` | Una instantánea: la máquina sigue desde donde se guardó |
| `.img`, o una carpeta | Pasa a ser la tarjeta SD |

**Programas de fuera de la tarjeta.** Para cargar un programa, tiene que estar
en la tarjeta; si está en otro sitio, el emulador te pide que elijas:

- **Copiarlo a la tarjeta**, a su carpeta principal, junto con los ficheros de
  al lado que se llaman igual (como los gráficos `.gfx` de un juego).
- **Usar su carpeta** como tarjeta hasta que elijas otra. Lo que grabe el
  programa irá a esa carpeta.

**Opciones > Programas de fuera de la tarjeta** puede dejar hecha la elección
para siempre.

Un listado `.bas` es la forma más cómoda de escribir programas en tu editor de
textos favorito: un fichero de texto con líneas numeradas y las palabras clave
escritas con letras (`PRINT`, `GO TO`), en mayúsculas o no. También se carga
en la máquina de verdad, desde la tarjeta
([Listados en texto](basic/reference.md#listados-en-texto)). Cuando esté
cargado, escribe `RUN`.

### Instantáneas

Una **instantánea** (`.zxvs`) guarda el estado completo de la máquina: la
memoria, la pantalla, los chips de sonido, el reloj, el idioma y la carpeta
actual. Al cargarla, la máquina sigue exactamente desde ese momento, como si
nunca se hubiera parado. Sirve para guardar una partida a medias, o para volver
a un punto conocido mientras experimentas:

- **Alt+I** guarda una instantánea: pide el nombre del fichero y propone el
  último. **Alt+U** vuelve a la última instantánea guardada o cargada.
- **Archivo > Cargar una instantánea...**, Abrir o arrastrar el fichero a la
  ventana cargan cualquier instantánea.

Una instantánea **no** guarda la tarjeta SD: al cargarla, la tarjeta es la que
esté puesta. Sí guarda qué ficheros y carpetas tenía abiertos la máquina (en
`SD:`, `ROM:` y `EXT:`) y por dónde iba en cada uno, y al cargarla los vuelve a
abrir, con lo que tengan entonces: así un programa con
[bancos](sdk/README.md) sigue cargándolos. Si alguno ya no está, se avisa y el
programa lo encuentra cerrado; si lo has recompilado entre medias, sus bancos
dan `ZXV_E_CHANGED` (hay que volver a cargarlo). Tampoco guarda los ajustes del
emulador, ni el clic de las teclas: se queda como lo tengas ahora.

### Capturas, sonido y vídeo

- **Alt+S** (Archivo > Guardar la imagen) guarda la pantalla tal como se ve,
  con el borde de **Ver > Borde**, en `zxv-FECHA-HORA.png` dentro de
  *Imágenes/ZX-V*.
- **Archivo > Grabar el sonido...** graba todo lo que suena en un fichero WAV
  (48 kHz, estéreo, 16 bits) hasta que lo paras.

- **Alt+W** (Archivo > Grabar vídeo...) graba la pantalla con su borde
  (640 × 480, a 60 imágenes por segundo) y el sonido en un vídeo WebM (VP9 y
  Opus), hasta que lo paras: para los vídeos de un juego, en una web, en
  itch.io o en YouTube. El dibujo sale nítido, sin el filtro ni el tamaño de
  la ventana. Un minuto de juego ocupa unos 5 MB. Desde la 1.0; `zxv-sdl` lo
  hace con Alt+W y `zxv-cli` con `--video` (abajo), que es lo mejor para un
  vídeo hecho con un guion: sale siempre igual.

### La velocidad

El emulador lleva la máquina a su velocidad real: 60 imágenes por segundo, con
un procesador de 144 MHz. **Opciones > CPU sin límite de velocidad** deja que
el procesador vaya todo lo rápido que pueda tu PC (hasta veinte veces más
trabajo en cada imagen), mientras la pantalla y el sonido siguen a sus 60
imágenes por segundo. Los programas que se sincronizan con la pantalla (casi
todos los juegos) se ven igual; los cálculos largos en BASIC terminan mucho
antes.

El emulador lleva la misma ROM que la máquina, byte a byte, y cuenta los
ciclos de cada instrucción como el procesador de la placa (una división, por ejemplo, son 19), también lo que cuesta ejecutar
la ROM desde la flash y las esperas de la memoria (cuando una lectura o
escritura coincide con la lectura del código en el mismo banco de la RAM),
así que un programa nativo va casi igual de rápido en los dos. Casi: en la máquina real, alguna llamada de dibujo de la ROM tarda
algo más cuando falla la caché de la flash (hasta un 10 % más). Cómo
medirlo, en la [guía del SDK](sdk/README.md).

### El idioma

**Opciones > Idioma** elige español o inglés (o *Automático*, el de tu
sistema, o el inglés si no es ninguno de los dos). Cambia:

- los menús y las ventanas del emulador, la próxima vez que abras `zxv`;
- el idioma de la máquina (los mensajes y el editor del BASIC), al reiniciarla
  (Alt+R).

Un programa también puede cambiar el idioma de la máquina con `LANGUAGE "es"` o
`LANGUAGE "en"`; `zxv` recuerda esa elección, como hace la máquina real.

Se pueden añadir traducciones de los menús sin recompilar: un fichero
`zxv_XX.qm` en una carpeta llamada `idiomas`, junto al programa.

## La ventana sencilla (`zxv-sdl`)

`zxv-sdl` enseña la máquina en una ventana sin menús. Se teclea y se usa el
ratón como en `zxv`, y el emulador se maneja con estas teclas:

| Tecla | Qué hace |
|---|---|
| Alt+Enter | Pantalla completa |
| Alt+S | Guarda la imagen (`zxv-NNNN.bmp`, en la carpeta actual) |
| Alt+W | Empieza a grabar vídeo (`zxv-NNNN.webm`, en la carpeta actual) o lo para |
| Alt+R | Reinicio completo |
| Alt+I, Alt+U | Guarda una instantánea (en `zxv.zxvs`, o en la última que se abrió); vuelve a ella |
| Alt+P, Alt+N, Alt+F | Parar o seguir; una instrucción; hasta el final del frame |
| Alt+D | Panel de depuración sobre la imagen: CPU, VRAM, sonido, tabla por línea, ninguno |
| Alt+B | El borde: completo (640 × 480), pequeño, ninguno (con el panel de depuración se ve siempre entero) |
| Ctrl+Alt+Supr | Reset de emergencia: reinicia la máquina entera, como en `zxv` y en la versión web |
| Ctrl+Alt+Fin | Lo mismo, para cuando el sistema se queda Ctrl+Alt+Supr (como en `zxv`) |
| Alt+Q | Salir |

`zxv-sdl` **no tiene tarjeta SD** salvo que le des una con `--sd CARPETA` o
`--sd-image FICHERO`. Si abres un programa de fuera, su carpeta pasa a ser la
tarjeta. Se pueden soltar ficheros en la ventana, como en `zxv`. Si no se le
dice otra cosa, la máquina y los mensajes van en el idioma del sistema.

## Opciones de la línea de órdenes

`zxv`, `zxv-sdl` y `zxv-cli` admiten las mismas opciones (`--help` las
lista todas; las de la ventana, como `--scale`, `--border` y `--no-sound`, solo
`zxv` y `zxv-sdl`). Estas son las que más vas a usar:

| Opción | Qué hace |
|---|---|
| `FICHERO` | Abre un fichero al arrancar, como Archivo > Abrir (`zxv`, `zxv-sdl`) |
| `--sd CARPETA` | Usa CARPETA como tarjeta SD |
| `--sd-image FICHERO` | Usa una imagen de tarjeta como tarjeta SD |
| `--ext CARPETA` | Sirve CARPETA como la unidad `EXT:` (si no, `EXT:` no tiene servidor) |
| `--romdisk FICHERO` | La unidad `ROM:` (si no, `romdisk.bin` junto al programa) |
| `--lang XX` | El idioma de la máquina, `es` o `en`, solo para esa vez. En `zxv-sdl` y `zxv-cli` es también el de los mensajes del emulador |
| `--no-click` | Las teclas del editor, sin clic (también se quita en su menú EDIT) |
| `--boot-menu` | Arranca en el [menú de arranque](basic/editor.md#el-menú-de-arranque) (también se pone en su menú EDIT) |
| `--no-keyboard` | La máquina cree que no hay ningún teclado, como una placa sin él: con un mando, sale solo el [menú de arranque](basic/editor.md#el-menú-de-arranque). Las teclas siguen llegando (desde la 1.3.0) |
| `--scale N` | Tamaño de la ventana, de 1 a 4 (`zxv`, `zxv-sdl`) |
| `--border TAMAÑO` | El borde: `completo` (`full`, 640 × 480), `pequeño` (`small`) o `ninguno` (`none`) (`zxv`, `zxv-sdl`) |
| `--no-sound` | Sin sonido (`zxv`, `zxv-sdl`) |
| `--turbo` | CPU sin límite de velocidad |
| `--cpu-hz N` | La velocidad del procesador emulado, en Hz (144000000 si no se dice) |
| `--clock FECHA` | El reloj: `host` (la hora de tu PC, la de partida), `"2026-01-31 12:00:00"` (esa hora al arrancar, y luego avanza) u `off` (sin hora hasta que un programa la ponga) |
| `--type TEXTO` | Teclea TEXTO al arrancar. `\n` o `{ENTER}` es Enter; también `{ESC}`, `{TAB}`, `{BS}`, `{DEL}`, `{UP}`, `{DOWN}`, `{LEFT}`, `{RIGHT}`, `{HOME}`, `{END}`, `{PGUP}`, `{PGDN}`, `{F1}`...`{F12}`, `{CTRL+END}`, `{SHIFT+UP}`, `{CTRL+S}` (Ctrl o Mayúsculas con una de esas teclas, o con una letra o una cifra); `{WAIT n}` espera n imágenes, `{RESET}` pulsa Ctrl+Alt+Supr, `{MOUSE dx,dy,botones,rueda}` mueve el ratón dx y dy píxeles, deja sus botones así (los de [`MOUSE 2`](basic/reference.md#mouse): 1 izquierdo, 2 derecho, 4 central; sin ellos, sueltos) y gira la rueda esos pasos (hacia arriba positivo; sin ellos, ninguno) y `{JOY bits}` deja el mando 1 con esos botones (los de [`JOY`](basic/reference.md#joy)) hasta el siguiente `{JOY}`: `{JOY 1}{WAIT 60}{JOY 0}` lo lleva a la derecha un segundo; `{JOYn bits}` hace lo mismo con el mando de `JOY n` (de 0 a 3): `{JOY2 16}` |
| `--paste FICHERO` | Teclea el contenido de un fichero de texto (un listado BASIC, por ejemplo) después de `--type`, mucho más deprisa que tecla a tecla |
| `--load-snapshot F.zxvs` | Empieza desde una instantánea |
| `--save-snapshot F.zxvs` | Guarda una instantánea al terminar (`zxv-cli`) |
| `--frames N` | Termina tras N imágenes (60 por segundo) |
| `--screenshot F.bmp` | Guarda la pantalla al terminar: la del último frame de `--frames`, aunque lo tecleado con `--type` (y sus `{WAIT}`) acabe antes. Para la de otro momento, `--shots` con `--shots-from` |
| `--shots PREFIJO` | Guarda la pantalla de cada frame, `PREFIJO00001.bmp`, `PREFIJO00002.bmp`... (`zxv-cli`): los fotogramas de una animación. Con `--shots-every N`, solo uno de cada N frames; con `--shots-from N`, a partir del frame N |
| `--wav F.wav` | Graba el sonido en un fichero WAV |
| `--video F.webm` | Graba la pantalla con su borde y el sonido en un vídeo WebM, desde el principio (en `zxv-cli`, hasta `--frames`). Desde la 1.0 |
| `--strict` | Modo estricto: avisa de lo que la máquina real no permitiría |
| `--version` | Escribe la versión de ZX-V (`ZX-V 1.4.0`) y termina. En Windows, `zxv` no tiene consola: su versión está en **Ayuda > Acerca de ZX-V** |

Las demás son para programadores (la [guía del SDK](sdk/README.md#depurar)
cuenta cómo depurar):

| Opción | Qué hace |
|---|---|
| `--gdb PUERTO` | Servidor GDB en `127.0.0.1:PUERTO`: la máquina espera parada a que GDB se conecte |
| `--basic-debug PUERTO` | El depurador del BASIC en `127.0.0.1:PUERTO`, para la extensión de VS Code |
| `--debug` | Empieza parado en el [depurador de consola](tools/debugger.md#sin-ventana-zxv-cli---debug) (`zxv-cli`) |
| `--panel VISTA` | Un panel de depuración sobre la imagen: `cpu`, `vram`, `sonido` (`sound`) o `lineas` (`lines`). En `zxv-cli` sale en la captura |
| `--profile F.txt` | Un perfil por muestreo: en cada línea, una dirección, sus muestras y, tras `<`, la pila de llamadas |
| `--symbols F.elf` | El ELF del programa: con `--profile`, el banco de código de cada muestra |
| `--fail-on-warning` | Termina con el código 4 si el modo estricto ha avisado de algo |
| `--test` | El modo de pruebas: un programa puede terminar el emulador con un código de salida y escribir en la consola |
| `--rom FICHERO` | Otra ROM, en bruto (se carga en `10040000`); sin ella, la que lleva el emulador |
| `--elf FICHERO` | Carga un programa ELF y empieza en su punto de entrada |
| `--load FICHERO@DIR` | Carga un binario en bruto en la dirección `DIR` (en hexadecimal) |

### `zxv-cli`: la máquina sin ventana

`zxv-cli` no tiene ventana, ni salida de sonido, ni teclado: va tan rápido como
puede, teclea lo que le digas y guarda lo que le pidas. Sirve para guiones,
pruebas automáticas y hacer capturas para la documentación. Como `zxv-sdl`, no
tiene tarjeta salvo que le des una, y su máquina va en inglés salvo que uses
`--lang`.

Ejecutar un listado BASIC y hacer una captura a los seis segundos. `--paste`
teclea el fichero después de lo que se dé con `--type`, así que la última línea
de `programa.bas` debe ser `RUN`:

```sh
zxv-cli --lang es --paste programa.bas --frames 360 --screenshot resultado.bmp
```

Cargar un juego de la tarjeta, esperar y grabar diez segundos de su música:

```sh
zxv-cli --sd mitarjeta --type 'LOAD "juego"\n' --frames 600 --wav musica.wav
```

### `zxv-check`: comprobar listados

`zxv-check` comprueba un listado BASIC (`.bas`) sin la máquina: lee cada
línea como `LOAD` (el mismo tokenizador y la misma comprobación de la
sintaxis que el editor al pulsar Enter) y dice cuáles tienen errores, sin
pararse en el primero. Avisa también de los números de línea repetidos.
Viene con el emulador; la extensión de ZX-V para VS Code
usa lo mismo para marcar los errores mientras escribes.

```sh
zxv-check juego.bas
```

```
juego.bas:12:7: error: C Sintaxis incorrecta
juego.bas:30:1: warning: número de línea repetido: LOAD se queda con la última
```

Cada problema dice la línea del fichero y la columna (en caracteres), como
los compiladores, para que los editores lo entiendan. `--lang es` o
`--lang en` elige el idioma de los informes (si no, el del sistema), y
`--json` lo da como JSON. Termina con 0 si no hay errores, con 1 si los hay
y con 2 si no pudo leer el fichero o las opciones están mal. `--version`
escribe la versión y termina.

Solo mira la sintaxis de cada línea: los errores que salen al ejecutar (una
variable que no existe, un `NEXT` sin `FOR`...) los da `RUN`.

`zxv-check --keywords` da las palabras clave del BASIC como JSON, sacadas
del propio tokenizador: sus códigos, cuáles son funciones y dónde se
reconocen (al principio de una sentencia, en cualquier sitio, o solo en
`SAVE`, `LOAD`, `VERIFY` y `MERGE`). Es para los editores, como la extensión
de VS Code; `zxv-check.js` lo da con `check_keywords()`.

#### Convertir programas del Spectrum

ZX-V carga directamente los programas en BASIC del Spectrum (ver [Ficheros
de cinta](basic/reference.md#ficheros-de-cinta)), y casi todos sus trucos
funcionan. Lo que no funciona es el código máquina Z80, también el de la ROM
del Spectrum, al que muchos programas llamaban con `RANDOMIZE USR`.
`zxv-check --spectrum` lee una cinta, convierte sus programas en programas de
ZX-V y dice lo que no va a funcionar (los trucos que funcionan tal cual y los
que tienen otra forma, en [Si vienes del Spectrum](basic/spectrum.md)):

```sh
zxv-check --spectrum juego.tap
zxv-check --spectrum juego.tzx -o conversion/juego
```

Lo que sale va junto a la cinta, con su nombre, o donde diga `-o` (la ruta
sin extensión; la carpeta tiene que existir):

- Cada programa en BASIC de la cinta, como **`juego.bas`** (para leerlo y
  editarlo) y **`juego.zvb`** (para cargarlo, con su línea de arranque y sus
  variables). Si la cinta trae varios, el segundo es `juego2`, el tercero
  `juego3`...
- Los bloques que los programas cargan con `LOAD "" CODE` o `LOAD ""
  SCREEN$`, cada uno en su fichero, con el nombre de su cabecera: una
  pantalla como `.scr`, lo demás como `.bin`.

Lo que cambia en el programa:

| En el Spectrum | En ZX-V |
|---|---|
| `RANDOMIZE USR 3582`, `3280`, `3282` y `3190` (subir la pantalla una línea) | `SCROLL LINE 0,23` |
| `RANDOMIZE USR 3584` (subir las filas 9 a 23) | `SCROLL LINE 9,23` |
| `RANDOMIZE USR 3435` y `3503` (borrar la pantalla) | `CLS` |
| `RANDOMIZE USR 0` y `4535` (reiniciar, borrar el programa) | `NEW` |
| `RANDOMIZE USR 3756` (copiar a la impresora) | `COPY` |
| `RANDOMIZE USR 4867` (parar) | `STOP` |
| `RANDOMIZE USR 7997` y `LET z=7997-USR 7997` (esperar una tecla y medir cuánto se ha tardado) | `PAUSE 7997`, y con `TIME` |
| `65536-USR 7962` (la memoria libre) | `FREE` |
| `PEEK 2899`, `PEEK 2815` y `PEEK 2816` (mirar qué máquina es) | lo que dan en un 48K: 165, 34 y 128 |
| `LOAD ""` y `LOAD "nombre"` de la cinta | el fichero que ha salido: `LOAD "juego2"`, `LOAD "pantalla.scr" SCREEN$`, `LOAD "datos.bin" CODE 40000` |

`RANDOMIZE USR` deja además una semilla para `RND`; si el programa usa
`RND`, la conversión pone la misma con `RANDOMIZE`, así que los números al
azar salen como en el Spectrum. La dirección también vale escrita como
`VAL "3582"`.

El informe dice cada cambio (`note`) y cada cosa que no se puede convertir
(`warning`), con la línea del `.bas` que ha salido:

```
juego.bas:2:1: note: RANDOMIZE USR 3582 (subía una fila las 24 filas de la pantalla): ahora SCROLL LINE 0,23
juego.bas:7:1: warning: USR 32768: código máquina Z80, que no funciona en ZX-V
juego.bas:8:1: warning: POKE 23613: una variable del sistema que ZX-V no imita (no hace lo del Spectrum)
juego.bas:9:1: warning: un FOR vacío como pausa: en ZX-V va unas 200 veces más deprisa (usa PAUSE, WAIT o SPEED 0)
```

Avisa de:

- el **código máquina** (`USR` por debajo de 65536 que no está en la tabla de
  arriba) y las rutinas de la ROM que no tienen traducción (borrar solo la
  parte inferior, 3438; borrar las filas 10 a 23, 3652; las de la cinta y el
  beeper);
- los `PEEK` y `POKE` en la **ROM** (lee 0) y en las **variables del
  sistema** que ZX-V no imita (ver [La memoria del Spectrum
  virtual](basic/reference.md#la-memoria-del-spectrum-virtual)), y los
  puertos que no imita;
- los **bucles `FOR` vacíos** que hacían de pausa;
- los números cuya **forma oculta** no es la que se ve (un truco para
  esconder valores): el `.zvb` usa la oculta, como el Spectrum, y el `.bas`
  la que se ve;
- `MERGE ""`, `VERIFY ""` y `LOAD "" DATA`, que no se convierten.

Termina con 0 si ha podido convertir, aunque haya avisos, y con 1 si ha
habido algún error: una cinta sin programas, un programa dañado, un fichero
que no se puede grabar o una línea cambiada que no pasa la comprobación de la
sintaxis (se deja como estaba).

`--spectrum` es de la 0.13.0.

## La versión web

La versión web es la misma máquina funcionando en el navegador, con la misma
ROM, el mismo BASIC y la misma unidad `ROM:`. Descomprime `zxv-web.zip` y abre
`index.html`: funciona directamente desde el disco o desde cualquier servidor
web. Ocupa unos 2 MB, con los ejemplos y el disco ROM. La carpeta `play/` es
otra página, la de [publicar un juego](sdk/web.md) solo.

Haz clic en la imagen para que reciba el teclado. Los navegadores no dejan
sonar nada hasta que se pulsa una tecla o se hace clic, así que la máquina
arranca en silencio.

**Los menús** son como los de `zxv`, y los atajos con Alt también (con la
tecla Alt de la izquierda):

| Menú | Opciones |
|---|---|
| Archivo | Abrir... (Alt+O), La tarjeta SD..., Unidad EXT: una carpeta del PC..., Unidad EXT: sin servidor, Grabar el programa... (Alt+G), Guardar una instantánea (Alt+I), Volver a la instantánea (Alt+U), Descargar la instantánea, Guardar la imagen (Alt+S), Grabar el sonido |
| Máquina | Reiniciar (Alt+R), Ctrl+Alt+Supr (reinicia la máquina), Pegar texto (Alt+V), Parar/Seguir (Alt+P), Una instrucción (Alt+N), Panel de depuración (Alt+D) |
| Ver | Sonido sí o no, Cambiar el borde (Alt+B), Pantalla completa (Alt+Enter), Opciones..., Abrir en una pestaña aparte (solo cuando la página está dentro de otra) |
| Ayuda | El teclado y los atajos (con la versión de ZX-V en el título), la documentación (en la web), el proyecto (GitHub), los términos de uso y los avisos de terceros |

Ctrl+Alt+Supr está en el menú Máquina porque el sistema operativo se queda esas
teclas.

**La tarjeta SD** se guarda en el navegador, así que sigue ahí la próxima vez
que abras la página. La primera vez trae los ejemplos. **Archivo > La tarjeta
SD...** la enseña: puedes recorrer las carpetas, **subir ficheros** desde tu
PC, **descargar** ficheros a tu PC, crear carpetas, borrar ficheros y
abrirlos. Con la casilla **Solo programas** la lista se queda en las carpetas
y lo que se ejecuta (los programas `.zxv`, `.zvb`, `.tap` y `.tzx`, y los
listados `.bas`), sin sus gráficos ni su música; la casilla se recuerda. Los
ficheros que arrastras a la página se copian a la tarjeta (a la
carpeta que se ve en la ventana de la tarjeta) y se abre el primero. Lo que
graban los programas se guarda en el almacenamiento del navegador cada tres
segundos y al salir de la página.

La tarjeta vive solo en ese navegador: otro navegador, u otro ordenador, tiene
la suya. Si borras los datos del sitio en el navegador, la tarjeta se borra.
Descarga los ficheros que quieras conservar.

**Abrir** (Alt+O) copia el fichero a la carpeta principal de la tarjeta y lo
abre como `zxv`:

- Un programa (`.zvb`, `.zxv`, `.tap`, `.tzx`) o un listado `.bas`: la
  máquina se reinicia y lo carga con `CD` a su carpeta y `LOAD`. El BASIC
  convierte el `.bas` en programa y comprueba cada línea.
- Un `.txt` se teclea en el editor; una instantánea `.zxvs`, se carga.
- Un fichero de música (`.zxm`, `.pt3`, `.mod`, `.s3m`, `.xm`, `.vgm`,
  `.vgz`) o un sonido `.wav` se queda en la tarjeta, y la página dice cómo
  usarlo: `LOAD "/x.pt3" MUSIC: MUSIC PLAY` para oír la música, o
  `LOAD "/x.wav" SAMPLE 0` para el sonido.

**Pegar texto** (Máquina, Alt+V) teclea en la máquina el texto del
portapapeles, como en `zxv`. El navegador puede pedir permiso para leerlo.

**Grabar el sonido** (Archivo) graba todo lo que suena hasta que eliges la
misma opción, que entonces se llama **Parar la grabación del sonido**: se
descarga `zxv.wav` (48 kHz, estéreo).

**La unidad `EXT:`** puede ser una carpeta de tu PC, solo en **Chrome y
Edge** (Firefox y Safari no dejan). **Archivo > Unidad EXT: una carpeta del
PC...** la elige, y **Unidad EXT: sin servidor** la suelta:

- La carpeta se copia a la memoria de la página (como mucho, 256 MB) y se
  mantiene al día cada segundo y medio, en los dos sentidos: lo que la
  máquina guarda o borra en `EXT:` va a la carpeta, y lo que cambias en la
  carpeta (un listado que editas en tu editor) llega a la máquina. Si cambian
  los dos a la vez, gana la máquina.
- Los ficheros que empiezan por punto no se tocan.
- El navegador recuerda la carpeta. Si Chrome te pregunta y eliges
  permitirlo en cada visita, al volver a abrir la página la usa otra vez sin
  preguntar.
- Sin carpeta, `EXT:` no tiene servidor, como la placa sin nada conectado.

**Las coordenadas del ratón** salen abajo, junto al número de frame: `AT`, la
fila y la columna en caracteres; `x,y`, los píxeles desde arriba, y `PLOT`, los
píxeles desde abajo. Son las mismas que en `zxv`: están explicadas en [El ratón
y los mandos](#el-ratón-y-los-mandos).

**Instantáneas**: Alt+I guarda una instantánea dentro de la página y Alt+U
vuelve a ella; **Archivo > Descargar la instantánea** la guarda en un fichero
`.zxvs`, que luego puedes abrir en la versión web o en `zxv`.

**Opciones** (Ver > Opciones...): el idioma (de la página y de la máquina; si
no se elige, el del navegador; la dirección también lo puede llevar:
`index.html?lang=es` o `?lang=en`), el borde y el escalado (los mismos que en
`zxv`: la imagen ocupa todo el sitio de la página, manteniendo la proporción,
en múltiplos enteros o llenándolo), el modo estricto, la CPU sin límite de
velocidad y ocultar el puntero sobre la imagen. El idioma de la máquina cambia
al reiniciarla. El borde y el escalado se recuerdan, y Guardar la imagen
(Alt+S) guarda lo que se ve, con ese borde.

**Lo que no tiene:** las imágenes de tarjeta (`.img`), grabar vídeo, el
servidor GDB y las ventanas del depurador; en Firefox y Safari, la unidad `EXT:` con una carpeta
del PC. El panel de depuración (Alt+D) sí está.

### Ponerla en tu web

El contenido de `zxv-web.zip` se puede subir tal cual a cualquier servidor web
o a sitios como **itch.io**: crea un proyecto de tipo *HTML*, sube el zip y
márcalo como *This file will be played in the browser*. La página se adapta al
tamaño que se le dé (960 × 720, por ejemplo), y Ver > Pantalla completa
funciona si activas el botón de pantalla completa de itch.io. Para publicar
**un juego tuyo**, mejor una página solo para él, que lo empieza sin pasar
por el BASIC: [Publicar tu juego en la web](sdk/web.md).

En sitios como itch.io la página va dentro de un marco de otro dominio, y
algunos navegadores (Safari, y puede que Firefox) no dejan guardar nada a esos
marcos. Entonces la tarjeta dura lo que la página abierta, y la página lo
avisa. **Ver > Abrir en una pestaña aparte** abre el emulador solo, donde la
tarjeta se guarda normalmente. Dentro de un marco tampoco se puede elegir la
carpeta de la unidad `EXT:`: para eso, ábrelo también en una pestaña aparte.
Las descargas desde dentro de un marco dependen de lo que permita el sitio.

## Depuración

El emulador es también un entorno de desarrollo completo para programas
nativos:

- en `zxv`, la ventana del **depurador** (Alt+D): desensamblado, puntos de
  ruptura, vigilancias, registros, memoria, pila, los chips de vídeo y de
  sonido, y los símbolos de tu programa ([su manual](tools/debugger.md));
- en `zxv-sdl` y en la versión web, un **panel de depuración** dibujado sobre
  la imagen;
- en `zxv-cli`, un depurador de consola (`--debug`);
- un **servidor GDB** (`--gdb PUERTO`, o Depurar > Servidor GDB... en `zxv`)
  para depurar programas en C con GDB, línea a línea;
- el **depurador del BASIC** de la ROM: en `zxv`, su ventana (Depurar > El
  BASIC..., Alt+B), y para la extensión de VS Code, su servidor
  (`--basic-debug PUERTO` en `zxv`, `zxv-sdl` y `zxv-cli`, o Depurar >
  Servidor del depurador del BASIC... en `zxv`);
- el **modo estricto**, que avisa de lo que fallaría en la máquina real.

Todo esto se explica en la [guía del SDK](sdk/README.md), salvo el depurador
del BASIC, que tiene [su manual](tools/basic-debugger.md).

### El depurador del BASIC

Con su ventana abierta (Depurar > El BASIC..., Alt+B), un programa del BASIC
de la ROM se para en la línea o en la sentencia que le digas, o cuando da un
error, y enseña el listado, las variables, la pila de `GO SUB` y `PROC` y las
expresiones que vigilas. Se avanza sentencia a sentencia (F11, F10,
Mayús+F11) y se sigue con F5. Tiene su manual, con un primer uso paso a paso:
**[El depurador del BASIC](tools/basic-debugger.md)**.

La extensión de VS Code depura lo mismo desde el editor, en su panel, en un
emulador con `--basic-debug` o en la placa, por la tira J5 o por Wi-Fi (ver
[Cargar programas desde el
PC](hardware/firmware.md#cargar-programas-desde-el-pc-j5)).

