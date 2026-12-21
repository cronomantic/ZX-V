[English](../../en/sdk/README.md) · **Español**

# Programas nativos (SDK)

Un **programa nativo** (`.zxv`) es un programa escrito en C o en
ensamblador RISC-V y compilado para el procesador de la propia máquina.
Funciona a toda velocidad, tiene la máquina entera para él y puede hacer
todo lo que hace el BASIC y más: juegos con decenas de sprites, sonido
digitalizado, tus propios formatos de fichero.

Esta guía te lleva desde instalar las herramientas hasta distribuir un
programa terminado. La lista completa de funciones, constantes y formatos
está en la [referencia de la API](reference.md), el motor gráfico tiene
su propia página, [Gráficos](graphics.md), y las bibliotecas opcionales
para juegos (cuentas, entrada, guardar, fuentes, 3D...), otra: [Las
bibliotecas del SDK](libraries.md).

**Contenido**

- [¿Programa nativo o BASIC?](#programa-nativo-o-basic)
- [Instalar las herramientas](#instalar-las-herramientas)
- [Compilar y ejecutar los ejemplos](#compilar-y-ejecutar-los-ejemplos)
- [Tu primer programa](#tu-primer-programa)
- [Cómo funciona un programa](#cómo-funciona-un-programa)
- [La pantalla, los colores y el texto](#la-pantalla-los-colores-y-el-texto)
- [Gráficos: dibujo, sprites y mapas de tiles](#gráficos-dibujo-sprites-y-mapas-de-tiles)
- [Sonido](#sonido)
- [Teclado, mando y ratón](#teclado-mando-y-ratón)
- [Ficheros en la tarjeta SD](#ficheros-en-la-tarjeta-sd)
- [El tiempo y el bucle de frames](#el-tiempo-y-el-bucle-de-frames)
- [Programar en ensamblador](#programar-en-ensamblador)
- [Depurar](#depurar)
- [Que vaya rápido](#que-vaya-rápido)
- [Distribuir tu programa](#distribuir-tu-programa)
- [Lo que se promete en las 1.x](#lo-que-se-promete-en-las-1x)

## ¿Programa nativo o BASIC?

Usa el **BASIC** cuando quieras probar ideas deprisa, aprender o escribir
programas que sean sobre todo texto, menús o juegos sencillos. El BASIC de
ZX-V ya tiene sprites, mapas de tiles, sonido y ficheros, y cambias una
línea y lo vuelves a ejecutar en un segundo.

Usa un **programa nativo** cuando necesites:

- **Velocidad.** El C va muchas veces más rápido que el BASIC: la CPU hace
  unos 2,4 millones de ciclos por frame (60 frames por segundo).
- **Control.** Tus propias estructuras de datos, aritmética de coma fija,
  tu propio motor de sonido, tus propios formatos de fichero.
- **Espacio.** Casi 240 KB para código y datos, con toda la memoria de la
  máquina a tu disposición mientras el programa funciona.

A cambio, escribes en C en tu ordenador, compilas y luego cargas el
resultado en la máquina o en el emulador. Mucha gente combina las dos
cosas: prueba una idea en BASIC y luego escribe el juego terminado en C.

Hay una tercera vía: **compilar BASIC** con [ZX Basic](../zxbasic.md), que
convierte un programa en BASIC en un `.zxv` unas 90 veces más rápido que en
el BASIC de la máquina.

**Si conoces el Spectrum:** un `.zxv` es como un programa en código
máquina cargado con `LOAD "" CODE` y arrancado con `RANDOMIZE USR`, pero en
C, con un procesador de 32 bits y una biblioteca de rutinas del sistema a
las que llamas como a funciones normales de C.

## Instalar las herramientas

Necesitas tres cosas:

1. **Un compilador cruzado GCC para RISC-V** (`riscv64-unknown-elf-gcc`).
   Aunque lleve «64» en el nombre, también genera el código de 32 bits que
   usa ZX-V.
2. **Python 3**, para las herramientas que convierten el programa
   compilado en un `.zxv` y las imágenes en gráficos.
3. **El SDK**: la carpeta `sdk` del
   [repositorio de ZX-V](../../../sdk). Clona o descarga el repositorio; las
   órdenes de esta guía se ejecutan desde su carpeta principal.

Opcionalmente:

- **picolibc**, la biblioteca estándar de C para máquinas pequeñas, si
  quieres `printf`, `fopen`, `malloc` y compañía (ver
  [Dos formas de escribir en C](#dos-formas-de-escribir-en-c)).
- **GDB** para RISC-V, para depurar con puntos de ruptura (ver
  [Depurar](#depurar)).
- **El emulador**, para ejecutar tus programas en tu ordenador (ver
  [El emulador](../emulator.md)). La versión sin ventana, `zxv-cli`, viene
  muy bien para pruebas rápidas y automáticas.

### Linux (Debian, Ubuntu)

```sh
sudo apt install gcc-riscv64-unknown-elf picolibc-riscv64-unknown-elf python3 make
# opcional, para depurar:
sudo apt install gdb-multiarch
```

Son los paquetes que usan las compilaciones automáticas del proyecto en
Ubuntu 24.04.

### Windows

Lo más sencillo es el **kit de herramientas para Windows**, un zip con todo
lo necesario. No hay que instalar nada más:
- el compilador de RISC-V, con picolibc;
- `make` y un shell;
- Python con Pillow, para las herramientas del SDK.

1. Descarga `zxv-toolchain-windows-x64.zip` de su
   [página de descarga](https://github.com/cronomantic/ZX-V/releases/tag/toolchain-1)
   y descomprímelo donde quieras, por ejemplo en `C:\zxv-toolchain`.
2. Pon su carpeta `bin` en el `PATH`. Puedes hacerlo para siempre, en
   *Configuración del sistema > Variables de entorno*, o solo para la
   terminal abierta:

   ```powershell
   $env:PATH = "C:\zxv-toolchain\bin;$env:PATH"
   ```

Las órdenes de esta guía funcionan igual en PowerShell, en `cmd` o en la
terminal de VS Code. Con el kit se compilan todos los ejemplos, `files`
también. El kit cambia poco y va aparte de las versiones de ZX-V: la misma
página dice qué versión de cada herramienta trae.

**Con MSYS2.** Si ya usas [MSYS2](https://www.msys2.org/), en su terminal
**UCRT64**:

```sh
pacman -S mingw-w64-ucrt-x86_64-riscv64-unknown-elf-toolchain \
          mingw-w64-ucrt-x86_64-python make
# opcional, para depurar (el kit no trae GDB):
pacman -S mingw-w64-ucrt-x86_64-gdb-multiarch
```

Ejecuta las órdenes de esta guía en esa misma terminal. MSYS2 no tiene
paquete de picolibc. Por eso con él puedes compilar todos los ejemplos menos
`files`, y tus programas tendrán que ir sin la biblioteca estándar de C. Es
lo normal: todos los demás ejemplos van así, también el juego Estela.

### macOS

Todavía no hay una receta probada para macOS. El paquete `riscv64-elf-gcc`
de Homebrew debería servir si trae las bibliotecas de 32 bits `ilp32`; sus
órdenes empiezan por `riscv64-elf-` en vez de `riscv64-unknown-elf-`, así
que compila con `make -C sdk CROSS=riscv64-elf-`.

### Comprobar la instalación

```sh
riscv64-unknown-elf-gcc --version
python3 --version
```

## Compilar y ejecutar los ejemplos

Desde la carpeta principal del repositorio:

```sh
make -C sdk
```

Compila todos los ejemplos de `sdk/examples/` y deja los programas en
`sdk/build/`: `hello.zxv`, `graphics.zxv`, `estela.zxv`, etc. (y junto a cada
uno, el `.elf` con la información para depurar). Sin picolibc (MSYS2 no la
tiene; el kit para Windows sí), `make` lo dice y compila los demás, sin
`files`.

| Ejemplo | Qué enseña |
|---|---|
| [`hello`](../../../sdk/examples/hello/hello.c) | Los primeros pasos: texto con las rutinas del sistema, dibujo directo en la memoria de vídeo y una nota en el chip de sonido |
| [`asmhello`](../../../sdk/examples/asmhello/asmhello.S) | Un programa en ensamblador, sin C: las rutinas del sistema con `ZXV_CALL`, el registro del mando y una variable del sistema ([Programar en ensamblador](#programar-en-ensamblador)) |
| [`graphics`](../../../sdk/examples/graphics/graphics.c) | El motor gráfico: un mapa de tiles que se desplaza, sprites que rebotan y chocan, un polígono que gira y un suelo en «modo 7» con sprites escalados, todo con doble buffer |
| [`scroll`](../../../sdk/examples/scroll/scroll.c) | Scroll por hardware sobre un campo de 1024 píxeles de ancho, dibujando solo la columna que entra, y parallax con la tabla por línea |
| [`digital`](../../../sdk/examples/digital/digital.c) | Sonido digitalizado: muestras a 8 kHz por el volumen de un canal del chip de sonido |
| [`files`](../../../sdk/examples/files/files.c) | La biblioteca estándar de C con la tarjeta SD: `fopen`, `fprintf`, `fgets`, `opendir`, `malloc`... (necesita picolibc) |
| [`boardtest`](../../../sdk/examples/boardtest/boardtest.c) | La prueba de la placa: `OUT_INFO` (la salida y el monitor), el reloj, un fichero escrito y leído, el teclado, los mandos y el ratón en vivo, los canales del AY en estéreo y, con P, las paletas con la tabla por línea |
| [`estela`](../../../sdk/examples/estela) | **Estela**, un matamarcianos completo: tres fases, jefes, música y efectos con los dos chips de sonido, teclado y mando, récord en la tarjeta; sus gráficos (`.gfx`) y sus músicas (`.pt3`) se cambian sin compilar ([su README](../../../sdk/examples/estela/README.es.md)) |
| [`route128`](../../../sdk/examples/route128) | **Route 128**, un juego de carreras: una carretera en pseudo-3D con curvas y cambios de rasante, pintada línea a línea, y el paisaje y el tráfico con sprites escalados; tres etapas contra el reloj; sus gráficos (`.gfx`) y sus músicas (`.pt3`) se cambian sin compilar ([su README](../../../sdk/examples/route128/README.es.md)) |
| [`mine`](../../../sdk/examples/mine) | **The Mine**, un juego de cavar: piedras y diamantes que caen y ruedan, bichos que siguen las paredes, musgo que crece y doce cuevas más grandes que la pantalla, con scroll suave; las reglas, aparte, se prueban también en el PC ([su README](../../../sdk/examples/mine/README.es.md)) |
| [`street`](../../../sdk/examples/street) | **Street Justice**, un juego de peleas por las calles: luchadores dibujados con el motor a partir de un esqueleto en poses, profundidad, agarres, matones que se turnan para atacar y un jefe en cada una de las tres fases ([su README](../../../sdk/examples/street/README.es.md)) |
| [`umbra`](../../../sdk/examples/umbra) | **Umbra**, un laberinto en 3D a oscuras: paredes por raycasting, suelo y techo con el modo 7, la niebla de la lámpara y sombras que te persiguen; sus niveles son mapas de `umbra.gfx` ([su README](../../../sdk/examples/umbra/README.es.md)) |
| [`keep`](../../../sdk/examples/keep) | **The Keep**, una aventura de mazmorras vista desde arriba: cuatro plantas de salas, enemigos, llaves, tesoros y un hechicero; sus plantas son mapas de `keep.gfx`, y la música y los efectos, ficheros que se editan ([su README](../../../sdk/examples/keep/README.es.md)) |
| [`chess`](../../../sdk/examples/chess) | **ZXV Chess**, ajedrez contra la máquina, con cuatro niveles, o entre dos: todas las reglas de la FIDE salvo la triple repetición, ratón, y el motor aparte, que se prueba también en el PC; las piezas son imágenes PNG que se editan ([su README](../../../sdk/examples/chess/README.es.md)) |
| [`gonesilent`](../../../sdk/examples/gonesilent) | **Gone Silent**, una aventura en 3D: polígonos sólidos sombreados con tramas y dibujados de atrás adelante, sprites de pixel art para las criaturas y los objetos (hechos con scripts y comprimidos al compilar), dos paletas por la tabla por línea, un sensor de movimiento, un mapa y la partida guardada ([su README](../../../sdk/examples/gonesilent/README.es.md)) |
| [`fases`](../../../sdk/examples/fases) | Los bancos: dos fases, cada una con su banco de código (lo que se mueve) y su banco de datos (el fondo, en la VRAM oculta), que se cargan del propio `.zxv` al empezarla; se compila con `zxvbanks.py` |
| [`player`](../../../sdk/examples/player/player.c) | Música y efectos con la biblioteca `zxv_music.h`: un reproductor de módulos `.zxm`, PT3, TurboSound, PT2, STC, ASC, PSG y VGM y de bancos de efectos AYFX, con los registros de los dos AY a la vista |
| [`samples`](../../../sdk/examples/samples/samples.c) | Los doce canales de muestras: un seno en bucle que va de un lado al otro, una cuerda en 8 bits y en ADPCM (con un codificador IMA que se puede copiar), un acorde con los 12 a la vez, el modo directo (el DAC) y la interpolación |
| [`gfxedit`](../../../sdk/examples/gfxedit) | **El editor de gráficos**: sprites, tiles, mapas y texturas en ficheros `.gfx`, con el ratón ([en la guía de gráficos](graphics.md#el-editor-de-gráficos-de-la-máquina-gfxedit)) |

Para ejecutar uno, la máquina lo carga de su tarjeta SD o de la unidad
`EXT:`:

- **En el emulador de escritorio (`zxv`)**, abre el fichero con Archivo >
  Abrir (Alt+O) o arrástralo a la ventana. El emulador ofrece copiarlo a la
  tarjeta y lo carga.
- **En cualquier emulador o en la máquina real**, copia el `.zxv` a la
  tarjeta SD (en el emulador de escritorio, la tarjeta es la carpeta `ZX-V`
  de tus Documentos) y escribe en el BASIC:

  ```
  LOAD "graphics"
  ```

  La extensión `.zxv` es opcional. En la versión web, sube antes el fichero
  con Archivo > La tarjeta SD.
- **En la placa, desde el PC**, sin sacar la tarjeta: con un adaptador
  USB-serie en la tira J5, `zxv-link-gui` (o `zxv-link` en la consola, o
  **ZX-V: Ejecutar en la placa** en VS Code) manda el programa y lo ejecuta,
  desde la tarjeta o desde la unidad `EXT:`, una carpeta del PC que la
  máquina lee como un disco. Ver [Cargar programas desde el PC
  (J5)](../hardware/firmware.md#cargar-programas-desde-el-pc-j5) y [La unidad
  EXT:](../hardware/firmware.md#la-unidad-ext).

Los ejemplos vienen también dentro de la máquina, en la unidad `ROM:`:
`LOAD "ROM:graphics"` funciona en una máquina recién encendida sin copiar
nada.

## Tu primer programa

Crea una carpeta para tu programa, junto al repositorio o donde quieras, y
guarda esto como `hello.c`:

```c
#include "zxv_api.h"

int main(void)
{
    zxv_cls(7);                                 /* borra la pantalla en blanco */
    zxv_print_str("Hola desde C!\n");
    zxv_print_str("Pulsa una tecla para volver al BASIC.");

    for (int x = 0; x < 256; x++)               /* una línea roja de lado a lado */
        zxv_plot(x, 100, 2);

    while (zxv_key_get() < 0)                   /* espera una tecla... */
        zxv_wait_vblank();                      /* ...frame a frame */
    return 0;
}
```

Compílalo (cambia `SDK` por donde esté la carpeta `sdk`):

```sh
SDK=../ZX-V/sdk
riscv64-unknown-elf-gcc -march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb -mabi=ilp32 \
    -Os -g -Wall -Wextra -std=gnu11 -ffreestanding -fno-builtin \
    -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -I$SDK/include \
    -nostdlib -nostartfiles -static -T $SDK/zxv.ld -Wl,--gc-sections \
    -Wl,--no-warn-rwx-segments \
    $SDK/crt0.S $SDK/zxvlib.c hello.c -lgcc -o hello.elf
python3 $SDK/tools/elf2zxv.py hello.elf hello.zxv
```

La primera orden compila y enlaza tu programa para el procesador de ZX-V
en `hello.elf`. La segunda lo convierte en `hello.zxv`, el fichero que
carga la máquina. Copia `hello.zxv` a la tarjeta SD y escribe
`LOAD "hello"`:

- `zxv_cls(7)` borra la pantalla con el color 7 (blanco).
- `zxv_print_str` escribe texto en el cursor de texto, que empieza arriba a
  la izquierda; `\n` pasa a la línea siguiente.
- `zxv_plot(x, y, color)` pinta un píxel. La pantalla mide 256 × 192
  píxeles, con el (0, 0) arriba a la izquierda.
- `zxv_key_get()` devuelve la siguiente tecla pulsada, o −1 si no hay
  ninguna. `zxv_wait_vblank()` espera al siguiente frame (1/60 de segundo)
  para que el bucle no dé vueltas en vano.
- Cuando `main` devuelve 0, estás otra vez en el BASIC con el informe
  `0 OK`.

### Un Makefile para tu proyecto

Escribir esas órdenes cada vez cansa. Este `Makefile` lo hace por ti
(`make` compila, `make clean` borra lo compilado):

```make
# Dónde está el SDK de ZX-V (la carpeta sdk del repositorio).
SDK     ?= ../ZX-V/sdk
CROSS   ?= riscv64-unknown-elf-
PYTHON  ?= python3
NAME    := hello
SOURCES := hello.c
STACK_MIN := 6144

CFLAGS  := -march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb -mabi=ilp32 \
           -Os -g -Wall -Wextra -std=gnu11 -ffreestanding -fno-builtin \
           -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -I$(SDK)/include
LDFLAGS := -nostdlib -nostartfiles -static -T $(SDK)/zxv.ld -Wl,--gc-sections \
           -Wl,--no-warn-rwx-segments -Wl,--defsym=__zxv_stack_min=$(STACK_MIN)

$(NAME).zxv: $(NAME).elf
	$(PYTHON) $(SDK)/tools/elf2zxv.py $< $@

$(NAME).elf: $(SOURCES) $(SDK)/crt0.S $(SDK)/zxvlib.c
	$(CROSS)gcc $(CFLAGS) $(LDFLAGS) $(SDK)/crt0.S $(SDK)/zxvlib.c $(SOURCES) -lgcc -o $@

clean:
	rm -f $(NAME).elf $(NAME).zxv
```

Añade tus otros ficheros `.c` a `SOURCES`. Las líneas de las órdenes
tienen que empezar con un tabulador, no con espacios. `STACK_MIN` es la pila
que necesita tu programa, en bytes (6 KB si no se dice, desde el SDK
0.13.0): si el programa crece tanto que no la deja, no enlaza y lo dice, en
vez de corromperse una variable al jugar. `elf2zxv.py` dice al terminar
cuánta queda.

## Cómo funciona un programa

### De `LOAD` a `main`

Cuando escribes `LOAD "hello"`, la máquina:

1. lee el `.zxv` y lo comprueba (una firma y una suma de control, así que
   nunca ejecuta un fichero dañado);
2. copia el programa al principio de la **RAM de usuario** (la dirección
   `0x2003_4000`) y pone a cero sus variables sin valor inicial;
3. pone el modo de vídeo que diga el fichero (el 0, salvo que elijas otro:
   ver [Distribuir](#distribuir-tu-programa)) y borra la pantalla (o deja la
   pantalla de carga, si el programa trae una de su modo);
4. salta a `crt0.S`, el trocito de código de arranque que añade el SDK, que
   llama a tu `main`.

Tu programa usa la pila que ya usaba el sistema, en lo alto de la RAM de
usuario, y crece hacia abajo desde ahí.

### Volver al BASIC

Hay dos formas de terminar:

- **Volver de `main`.**
- **Llamar a `zxv_exit_to_basic(código)`** desde cualquier sitio, por muy
  dentro que estés.

El número que devuelves (o que pasas como `código`) le dice al BASIC cómo ha
ido. **El 0 significa que todo ha ido bien**: el BASIC enseña `0 OK, 0:1`.
Cualquier otro número es un error, y el BASIC lo enseña en un informe `W`:
`W Error en el código nativo (3), 0:1`. Para explicar el error con palabras,
termina con **`zxv_report_error(código, mensaje)`**: el BASIC enseña tu
mensaje en vez del suyo, seguido del código si no es 0.

```c
if (zxv_file_load("nivel1.dat", nivel, sizeof(nivel)) < 0)
    zxv_report_error(1, "No puedo cargar nivel1.dat");   /* W No puedo cargar nivel1.dat (1), 0:1 */
```

En todos los casos la memoria del programa vuelve a ser del BASIC, así que
el programa BASIC que hubiera en memoria se pierde. El BASIC también deja
la pantalla como siempre (página 0, modo 0, sin scroll) y calla los chips
de sonido, pero es de buena educación dejarlo todo recogido tú mismo.

Si tu programa falla (por ejemplo, lee de una dirección prohibida), la
máquina también vuelve al BASIC, con el informe
`W Error en el código nativo, 0:1`. **Ctrl+Alt+Supr** para un programa que
se ha colgado: reinicia la máquina entera, como al encenderla, y vuelve al
BASIC sin informe.

Un programa nativo no puede lanzar otro: todos los programas se cargan en
la misma dirección, así que `zxv_exec` devuelve `ZXV_E_ACCESS` cuando la
llama un `.zxv`. Solo el BASIC lanza programas.

### La memoria

| Zona | Dirección | Tamaño | Uso |
|---|---|---|---|
| RAM de usuario | `0x2003_4000` – `0x2006_FFFF` | 240 KB | Tu código, tus datos y la pila |
| Página de vídeo 0 | `0x2000_4000` | 96 KB | La pantalla (ver [gráficos](graphics.md)) |
| Página de vídeo 1 | `0x2001_C000` | 96 KB | Una segunda pantalla, para el doble buffer |
| Área de sistema | `0x2000_0000` | 16 KB | Registros de pantalla, sonido y entrada; variables del sistema |
| ROM | `0x1004_0000` | 512 KB | El BASIC y las rutinas del sistema (solo lectura) |

- El programa y sus variables van abajo en la RAM de usuario, y la pila
  arriba. Deja sitio a la pila: el sistema solo comprueba que quedan 4 KB
  libres al cargar el programa. 32 KB, lo que deja picolibc, es una
  cantidad cómoda (otra, con `-Wl,--defsym=__zxv_stack=BYTES` al enlazar,
  desde la 1.0: ver [cómo coloca el SDK un programa](reference.md#cómo-coloca-el-sdk-un-programa)). Con `STACK_MIN` en el Makefile (arriba), el programa no
  enlaza si no deja esa pila; y
  [`zxv_stack_unused`](reference.md#zxv_stack_unused) dice, mientras
  juegas, cuánta no se ha usado nunca: lo que le sobra a tu `STACK_MIN`.
- En el modo 0 cada página de vídeo solo enseña sus primeros 24 KB; los
  otros 72 KB de cada página son RAM libre si te falta sitio (salvo que uses
  los campos de scroll grandes de [gráficos](graphics.md#scroll-por-hardware)).
  Son 144 KB más que la RAM de usuario, y el SDK los da con dos palabras:

  ```c
  ZXV_VRAM0_DATA static int32_t alturas[4601];    /* detrás de la página 0 */
  ZXV_VRAM1_DATA static uint8_t musica[48 * 1024]; /* detrás de la página 1 */
  ```

  Empiezan a cero, como cualquier variable sin valor inicial, y no pueden
  tener otro (no van en el fichero: el compilador lo rechaza). Van bien para
  tablas grandes, bancos de sprites y lo que se carga de la tarjeta: así lo
  hace The Keep, con los sprites, los tiles y la música. Dos condiciones: el
  programa va en el modo 0 y deja `VSIZE` a 0 (ponlo tú al empezar: puede
  venir de otro programa), porque el modo 1 y el campo de scroll grande usan
  la página entera. Y no lo mezcles con punteros a mano a la misma zona: se
  pisarían. Route 128 y Umbra lo hacían así (`SPARE0`, `SPARE1`) hasta pasar
  a las macros; Route 128, con sus dos zonas llenas.

  Si tu programa pasa al modo 1 a ratos (unos menús en alta resolución,
  por ejemplo) y vuelve al 0, lo que hubiera detrás se ha perdido: apúntalo
  al cambiar de modo y vuelve a hacerlo o a cargarlo antes de usarlo. Lo
  que solo se usa en momentos distintos puede compartir sitio con una
  `union`. Por ejemplo, el búfer donde un juego sintetiza sus sonidos al
  empezar y los niveles que descomprime después, al empezar cada fase:

  ```c
  ZXV_VRAM1_DATA union {
      int8_t sonidos[24000];                  /* solo al empezar */
      uint8_t niveles[4][12288];              /* después */
  } pagina1;
  ```
- Los 72 KB que hay encima de la RAM de usuario son del sistema: tocarlos
  detiene tu programa.

### Las reglas de la máquina

El mismo programa tiene que funcionar en el emulador y en la máquina real.
Para eso:

1. Usa solo las rutinas del sistema (la API), los registros de ZX-V y la
   memoria. El chip con el que está hecho ZX-V tiene otros periféricos
   (temporizadores, DMA...); no forman parte de la máquina y tu programa no
   debe tocarlos.
2. Sincronízate con el frame (`zxv_wait_vblank`), nunca contando
   instrucciones: el procesador real y el emulador no van exactamente a la
   misma velocidad.
3. No escribas en la página de vídeo **visible** justo al empezar un frame,
   mientras el sistema todavía la está enviando a la pantalla (ver el
   [doble buffer](graphics.md#las-páginas-y-el-doble-buffer)).
4. Para volver al BASIC, `main` tiene que conservar los registros
   `s0`–`s11`, como cualquier función de C. En ensamblador, ocúpate tú.

Ejecuta tu programa en el emulador con `--strict` (u Opciones > Modo
estricto en `zxv`): avisa de casi todas las reglas incumplidas.

### Dos formas de escribir en C

**Sin la biblioteca estándar de C** (lo normal, y lo que hacen los
ejemplos): enlazas `zxvlib.c`, que solo trae `memcpy`, `memset`, `memmove`
y `memcmp` (el compilador puede llamarlas por su cuenta para copiar
estructuras). Tienes las cabeceras que vienen con el compilador
(`<stdint.h>`, `<stddef.h>`, `<stdbool.h>`, `<stdarg.h>`...) y las de ZX-V:

| Cabecera | Contenido |
|---|---|
| `zxv_api.h` | Las rutinas del sistema como funciones de C: pantalla, texto, teclas, mando, sonido, ficheros, reloj, ratón |
| `zxv_gfx.h` | El motor gráfico: bitmaps, sprites, mapas de tiles, modo 7 y figuras (incluye `zxv_api.h`) |
| `zxv_gfxfile.h` | Leer los ficheros de gráficos `.gfx` (con `gfxfile.c`; ver [Gráficos](graphics.md#leer-un-fichero-gfx-en-c)) |
| `zxv_music.h` | La música y los efectos de los trackers (con `sdk/music`; ver [Sonido](#música-y-efectos-de-los-trackers)) |
| `zxv_math.h`, `zxv_input.h`, `zxv_save.h`, `zxv_font.h`, `zxv_texts.h`, `zxv_3d.h`... | Las bibliotecas opcionales de `sdk/lib`: cuentas en coma fija, teclado y mando, guardar, fuentes, los textos de una aventura, 3D y más (ver [Las bibliotecas del SDK](libraries.md)) |
| `zxv.h` | Direcciones, registros y constantes (la incluyen `zxv_api.h` y `zxv_gfx.h`) |

No hay `printf` ni `malloc`: escribes con `zxv_print_str` y guardas tus
datos en vectores globales o estáticos. `float`, `double` y los enteros de
64 bits funcionan (el compilador añade las rutinas de `libgcc`), pero el
procesador no tiene unidad de coma flotante y son lentos; los juegos usan
enteros y coma fija.

**Con la biblioteca estándar de C** (picolibc): puedes usar `printf`,
`fopen`, `fgets`, `opendir`, `malloc`, `time` y casi toda la biblioteca de
C. `zxvc.c` la conecta con la máquina. Se compila con
`--specs=picolibc.specs` en vez de `-nostdlib`, y con `zxvc.c` en vez de
`zxvlib.c`:

```sh
riscv64-unknown-elf-gcc -march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb -mabi=ilp32 -Os \
    --specs=picolibc.specs -nostartfiles -static -T $SDK/zxv.ld -I$SDK/include \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--no-warn-rwx-segments \
    $SDK/crt0.S $SDK/zxvc.c mi_programa.c -o mi_programa.elf
```

El programa crece (el ejemplo `files` ocupa 14 KB; 6,7 KB con
`-DPICOLIBC_INTEGER_PRINTF_SCANF`, un `printf` sin decimales). Los detalles,
en [la referencia](reference.md#la-biblioteca-estándar-de-c-picolibc).

## La pantalla, los colores y el texto

La pantalla tiene dos modos:

| Modo | Píxeles | Texto (caracteres de 8 × 8) |
|---|---|---|
| 0 | 256 × 192 | 32 columnas × 24 filas |
| 1 | 512 × 384 | 64 columnas × 48 filas |

Los programas empiezan en el modo 0, salvo que el `.zxv` diga otra cosa.
`zxv_set_mode(1)` cambia de modo y borra la pantalla.

Cada píxel es uno de **16 números de color**: ocho colores, y los mismos
ocho más brillantes (suma 8):

| Color | Normal | Brillante |
|---|---|---|
| Negro | 0 | 8 |
| Azul | 1 | 9 |
| Rojo | 2 | 10 |
| Magenta | 3 | 11 |
| Verde | 4 | 12 |
| Cian | 5 | 13 |
| Amarillo | 6 | 14 |
| Blanco | 7 | 15 |

El color 8 es el mismo negro que el 0, pero el motor gráfico lo usa como
**transparente** en los sprites y los tiles.

Estos son los colores al empezar. Cada número puede ser cualquier otro
color: cada tabla de remapeo tiene una paleta de 16 colores RGB565 que se
puede cambiar (`ZXV_PALETTE(t)`, `ZXV_RGB(r, g, b)`). Así hay 16 colores por
línea y hasta 64 en la pantalla; ver [Gráficos](graphics.md#el-remapeo-de-colores).

Este programa dibuja los 16 y cambia el color del **borde**, el marco que
rodea la imagen:

```c
#include "zxv_gfx.h"

#define REG8(a) (*(volatile uint8_t *)(uintptr_t)(a))

int main(void)
{
    zxv_cls(0);                                 /* pantalla negra */
    REG8(ZXV_V_BORDER) = 1;                     /* borde azul */
    for (int c = 0; c < 16; c++)                /* una barra por color */
        zxv_gfx_rect(c * 16, 32, 16, 128, c);
    zxv_print_str("Los 16 colores (el 8 tambien es negro)");

    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    REG8(ZXV_V_BORDER) = 7;                     /* como le gusta al BASIC */
    return 0;
}
```

El borde es un **registro**: un byte del área de sistema que escribes como
cualquier variable. Los registros se aplican al empezar el frame
siguiente. La cabecera `zxv.h` les da nombre a todos (`ZXV_V_BORDER`,
`ZXV_V_SCROLL_X`...); ver la [referencia](reference.md#registros-de-vídeo).

### El texto

`zxv_print_str(s)` y `zxv_print_char(c)` escriben en el cursor de texto, en
celdas de 8 × 8 píxeles. Cuando el texto llega abajo, la pantalla sube.

- `zxv_text_at(col, fila)` mueve el cursor. Las columnas y las filas se
  cuentan desde 0 arriba a la izquierda: 32 × 24 en el modo 0 y 64 × 48 en
  el modo 1. `zxv_cls` y `zxv_set_mode` también lo devuelven arriba a la
  izquierda.
- `zxv_text_colors(tinta, papel)` elige los colores: cada carácter se
  dibuja con la `tinta` en una celda llena del `papel`. Cada programa
  empieza con negro sobre blanco, y al acabar la máquina vuelve a ponerlos
  así.
- Las cadenas van en UTF-8, como tu código en C. Además de los ASCII, la
  fuente tiene `©` y las letras del español `á é í ó ú ü ñ`, sus
  mayúsculas, `¿` y `¡`; cualquier otro carácter sale como `?`. `\n` o
  `\r` empiezan una línea nueva y `\b` borra el carácter anterior.

```c
#include "zxv_api.h"

int main(void)
{
    zxv_cls(1);                                 /* pantalla azul */
    zxv_text_colors(14, 1);                     /* amarillo brillante sobre azul */
    zxv_text_at(8, 10);                         /* columna 8, fila 10 */
    zxv_print_str("¡Hola, señor Núñez!");       /* en UTF-8, con sus tildes */

    zxv_text_colors(0, 7);                      /* negro sobre blanco */
    zxv_text_at(0, 23);                         /* la última fila */
    zxv_print_str("Pulsa una tecla");
    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

Basta para mensajes y pruebas. Los juegos suelen dibujar su propio texto:
Estela tiene una fuente de 5 × 7, con tildes, en
[`draw.c`](../../../sdk/examples/estela/draw.c).

### Dibujar

`zxv_plot` pinta un píxel. Para todo lo demás está el motor gráfico
(`zxv_gfx.h`): líneas, rectángulos, círculos, triángulos, polígonos,
sprites y mapas de tiles, todo recortado contra la pantalla, así que
puedes dibujar en parte fuera de ella.

```c
#include "zxv_gfx.h"

int main(void)
{
    zxv_gfx_rect(0, 0, 256, 192, 1);                    /* fondo azul */
    zxv_gfx_rect(16, 16, 64, 40, 6);                    /* caja amarilla */
    zxv_gfx_line(0, 191, 255, 100, 15);                 /* línea blanca */
    zxv_gfx_circle(160, 48, 30, 10, 1);                 /* disco rojo brillante */
    zxv_gfx_circle(160, 48, 36, 14, 0);                 /* aro amarillo */

    static const int16_t tri[6] = { 40, 170, 90, 90, 140, 170 };
    zxv_gfx_tri(tri, 4);                                /* triángulo verde */

    static const int16_t star[10] = { 200, 100, 215, 160, 170, 122, 230, 122, 185, 160 };
    zxv_gfx_poly(star, 5, 13);                          /* estrella cian (regla par-impar) */

    zxv_gfx_clip(0, 0, 128, 192);                       /* solo la mitad izquierda... */
    zxv_gfx_circle(128, 96, 20, 3, 1);                  /* ...así que esto es medio disco */
    zxv_gfx_target(0);                                  /* quita el recorte */

    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

La memoria de vídeo es también un vector normal en el que puedes escribir:
4 bits por píxel, dos píxeles por byte, con el de la izquierda en la mitad
baja. Lo hace el ejemplo [`hello`](../../../sdk/examples/hello/hello.c), y
[Gráficos](graphics.md#la-memoria-de-vídeo) explica el formato. Para
puntos y líneas, [`zxv_page.h`](reference.md#dibujar-en-la-página-zxv_pageh)
lo hace por ti, con su recorte.

## Gráficos: dibujo, sprites y mapas de tiles

El motor gráfico de la ROM hace el trabajo pesado de un juego:

- **Sprites** con transparencia, con espejo, recoloreados o escalados, y
  colisiones píxel a píxel.
- **Mapas de tiles** de 8 × 8 o 16 × 16, con prioridad, que se desplazan en
  cualquier dirección y se repiten si quieres.
- **Doble buffer** con las dos páginas de vídeo, para que nada parpadee.
- **Scroll por hardware** sobre campos de hasta cuatro pantallas de ancho o
  de alto, **efectos por línea** (parallax, pantallas partidas) y
  **remapeo de colores** (fundidos, ciclos de color).
- **Modo 7**: un suelo con textura en perspectiva, como en la SNES.

Todo eso, con ejemplos completos, está en [Gráficos](graphics.md),
incluido cómo convertir tus imágenes PNG con
[`png2gfx.py`](graphics.md#imágenes-desde-ficheros-png-png2gfxpy) y cómo
hacer el logotipo de tu juego con una fuente TrueType con
[`ttf2gfx.py`](graphics.md#rótulos-y-logotipos-con-fuentes-truetype-ttf2gfxpy)
(desde la 1.0).

## Sonido

ZX-V tiene un **beeper** (de un bit, como el del Spectrum), **dos chips
de sonido AY-3-8912**, el del Spectrum 128, cada uno con tres canales de
onda cuadrada (A, B y C), un generador de ruido y envolventes de volumen, y
**doce canales de muestras**, que tocan sonidos grabados a cualquier
altura, como el Paula de un Amiga. El sonido sale en estéreo: por defecto,
en los AY, el canal A a la izquierda, el C a la derecha y el B en el
centro; cada canal de muestras tiene su panorama.

### El chip AY

Un AY se controla escribiendo en sus 16 registros con
`zxv_ay_write(reg, valor)`. Para el segundo chip, suma `ZXV_AY2` (16) al
número de registro. Los principales (todos, con sus valores, en
[`zxv_ay_write`](reference.md#zxv_ay_write)):

| Registro | Significado |
|---|---|
| 0–1, 2–3, 4–5 | Periodo del tono de los canales A, B y C (12 bits: byte bajo y 4 bits altos) |
| 6 | Periodo del ruido (0–31) |
| 7 | Mezclador: los bits 0–2 **apagan** el tono de A, B, C; los bits 3–5 apagan el ruido |
| 8, 9, 10 | Volumen de A, B, C (0–15), o 16 para seguir la envolvente |
| 11–12 | Periodo de la envolvente |
| 13 | Forma de la envolvente (escribirlo la reinicia) |

La frecuencia de la nota es 1.773.447,5 / (16 × periodo) Hz. Este programa
toca un La en el primer AY, un Mi en el segundo y un cuarto de segundo de
beeper:

```c
#include "zxv_api.h"

/* Periodo del tono para una frecuencia: el reloj del AY es de
 * 1.773.447,5 Hz, dividido entre 16 y entre el periodo. */
#define AY_PERIOD(hz) ((1773448 + 8 * (hz)) / (16 * (hz)))

static void wait_frames(int n)
{
    while (n--)
        zxv_wait_vblank();
}

/* Una nota en el canal A de un AY (0, o ZXV_AY2 para el segundo). */
static void note_a(int ay, int hz, int volume)
{
    int p = AY_PERIOD(hz);
    zxv_ay_write(ay + 0, p & 0xFF);             /* R0, R1: periodo del tono del canal A */
    zxv_ay_write(ay + 1, p >> 8);
    zxv_ay_write(ay + 7, 0x3E);                 /* R7, mezclador: tono A sí, lo demás no */
    zxv_ay_write(ay + 8, volume);               /* R8: volumen de A, 0-15 */
}

int main(void)
{
    zxv_cls(7);
    zxv_print_str("La de 440 Hz, Mi de 659 Hz en el\nsegundo AY y luego el beeper.");

    note_a(0, 440, 15);                         /* primer AY: La4 */
    wait_frames(ZXV_FRAME_HZ / 2);              /* medio segundo */
    zxv_ay_write(8, 0);                         /* silencio */

    note_a(ZXV_AY2, 659, 15);                   /* segundo AY: Mi5 */
    wait_frames(ZXV_FRAME_HZ / 2);              /* medio segundo */
    zxv_ay_write(ZXV_AY2 + 8, 0);

    /* El beeper, con la hora exacta: 1 kHz durante un cuarto de segundo.
     * Cada cambio suena 2 ms después de la hora que lleva. */
    uint32_t start = zxv_time_us();
    for (int i = 0; i < 500; i++) {
        while (zxv_time_us() - start < (uint32_t)i * 500)
            ;
        zxv_beeper_event(i & 1);
    }
    zxv_beeper_event(0);
    wait_frames(5);
    return 0;
}
```

- `zxv_ay_write` deja cada escritura en una cola que el sistema de sonido
  aplica unos milisegundos después, en orden. Nunca esperas al chip.
- El ejemplo [`hello`](../../../sdk/examples/hello/hello.c) usa una
  envolvente (registros 11–13) para una nota que se apaga sola.
- El [`sound.c`](../../../sdk/examples/estela/sound.c) de Estela es un motor
  completo de música y efectos: la música en el primer AY y los efectos en
  el segundo.

### El beeper

Hay dos formas de mover el altavoz:

- **Directa:** escribe 0 o 1 en el registro `ZXV_S_BEEPER`. Basta para
  chasquidos y efectos sencillos.
- **Con hora:** `zxv_beeper_event(nivel)` apunta el cambio con la hora
  actual, y el sistema lo reproduce exactamente 2 ms después
  (`ZXV_BEEP_LATENCY_US`). Así tu ritmo no depende de cuándo atienda el
  sistema de sonido, que es lo que necesita la música de beeper a varias
  voces.

### Los canales de muestras

Para sonidos grabados (una voz, una explosión, un instrumento) están los
**doce canales de muestras**. Tocan las muestras de la **memoria de
sonido**, 96 KB aparte de la RAM de tu programa, sin ocupar a la CPU: tú
solo dices qué muestra, a qué altura, con qué volumen y en qué lado. Se
mezclan con los AY y el beeper. Hay tres pasos:

1. **Subirla:** `zxv_smp_upload(destino, origen, bytes)` copia la muestra
   de tu RAM a la memoria de sonido, desde el byte `destino` (los bytes, un
   múltiplo de 4).
2. **Describirla:** `zxv_smp_define(entrada, dirección, formato, muestras,
   bucle)` la apunta en la **tabla de muestras** (256 entradas): dónde
   empieza en la memoria de sonido, su formato (`ZXV_SMP_PCM8`, 8 bits con
   signo, o `ZXV_SMP_ADPCM`, que ocupa algo más de la mitad), cuántas
   muestras tiene y desde cuál vuelve a empezar (con el número de muestras o
   más, no repite: se para al final).
3. **Tocarla:** `zxv_smp_play(canal, entrada, paso, volumen, panorama)` la
   toca en un canal (0–11) desde el principio. `zxv_smp_step(hz)` da el
   paso para que una muestra grabada a `hz` muestras por segundo suene a su
   altura; el doble, una octava más aguda. El volumen va de 0 a 64 y el
   panorama de 0 (izquierda) a 255 (derecha), con 128 en el centro.

Este programa carga un sonido grabado a 22.050 Hz, en 8 bits con signo y
sin cabecera (un editor de sonido como Audacity lo exporta así), y lo toca
cada vez que pulsas el espacio:

```c
#include "zxv_api.h"

static int8_t golpe[32768];

int main(void)
{
    int n = zxv_file_load("golpe.raw", golpe, sizeof golpe);
    if (n < 0)
        zxv_report_error(n, "No puedo cargar golpe.raw");
    zxv_smp_upload(0, golpe, (n + 3) & ~3);         /* a la memoria de sonido */
    zxv_smp_define(0, 0, ZXV_SMP_PCM8, n, n);       /* la entrada 0, sin bucle */
    for (int k = 0; k != 0x1B; k = zxv_key_get()) { /* hasta Esc */
        if (k == ' ')
            zxv_smp_play(0, 0, zxv_smp_step(22050), 64, 128);
        zxv_wait_vblank();
    }
    zxv_smp_stop(0);
    return 0;
}
```

- **Varios a la vez:** cada canal toca lo suyo. Para que varios empiecen
  en la misma muestra (un acorde), prepáralos con `zxv_smp_prepare` y
  arráncalos juntos con `zxv_smp_start`.
- **Mientras suena**, `zxv_smp_write(canal, registro, valor)` cambia su
  volumen, su panorama o su paso, y `zxv_smp_stop` lo para.
- **En ADPCM**, un canal no pasa del paso 2 (una octava más aguda que como
  se grabó); en 8 bits, cualquier paso.
- **Con una canción `.zxm`** sonando, la canción sube sus muestras al
  principio de la memoria de sonido y usa los primeros canales:
  `zxv_music_samples` elige dónde van sus muestras, y `zxv_music_smp_fx`
  toca una muestra tuya a la vez que la canción (ver [Música y
  efectos](reference.md#música-y-efectos)).

Todas las funciones y los registros de un canal están en la
[referencia](reference.md#canales-de-muestras). El ejemplo
[`samples`](../../../sdk/examples/samples/samples.c) lo usa todo: un acorde
con los doce canales, el ADPCM (con un codificador que se puede copiar), el
modo directo (un DAC de 8 bits) y la interpolación.

### Sonido digitalizado

Es la técnica antigua, la de los juegos del Spectrum 128, con el AY. Para
sonidos grabados, los [canales de muestras](#los-canales-de-muestras) son
más sencillos y no ocupan a la CPU.

Con el tono y el ruido de un canal apagados, su registro de volumen *es*
la salida: escribir volúmenes lo bastante deprisa reproduce un sonido
muestreado. `zxv_ay_event(hora, reg, valor)` pone en cola una escritura en
un registro para que suene a una hora exacta (en el reloj de
`zxv_time_us`, más los mismos 2 ms), así que puedes preparar las muestras
por adelantado. El ejemplo [`digital`](../../../sdk/examples/digital/digital.c)
toca una onda senoidal a 8 kHz; Estela lo usa para sus explosiones. La
cola guarda 256 escrituras: 32 ms de sonido a 8 kHz.

### Volumen y estéreo

El volumen general (`ZXV_S_VOLUME`), el estéreo de los AY
(`ZXV_S_AY_STEREO`: mono, ABC o ACB), el volumen de los canales de muestras
(`ZXV_S_SMP_VOLUME`) y el silencio total (`ZXV_S_AFLAGS`) son registros:
sus valores, en [Registros de sonido](reference.md#registros-de-sonido).

Muchos canales a todo volumen a la vez pueden saturar: baja `ZXV_S_VOLUME`
o el volumen de los canales.

### Música y efectos de los trackers

La biblioteca de música del SDK ([`zxv_music.h`](../../../sdk/include/zxv_music.h),
en `sdk/music`) toca el formato propio de ZX-V, los módulos de los trackers
del Spectrum y los efectos del AY Sound FX Editor:

| Formato | Qué es |
|---|---|
| **ZXM** (`.zxm`) | El formato propio: una canción para los dos AY y hasta 12 pistas de los canales de muestras ([abajo](#el-formato-propio-zxm-y-zxv-music)). Los MOD, S3M y XM se convierten a él, y los MIDI con `zxv-music` |
| **PT3** | Pro Tracker 3.x y Vortex Tracker II, el formato más usado de la música del AY |
| **TurboSound** | Dos PT3 en un fichero, uno por AY: seis voces |
| **PT2** | Pro Tracker 2 |
| **STC** | Sound Tracker 1.x (los módulos compilados) |
| **ASC** | ASC Sound Master 0.x y 1.x |
| **PSG** | Un volcado de los registros del AY, paso a paso (el que graban muchos emuladores) |
| **VGM** (`.vgm`, `.vgz`) | Lo que se escribe en los AY, con su hora (ver abajo) |
| **AYFX** (`.afb`, `.afx`) | Los efectos del [AY Sound FX Editor](https://shiru.untergrund.net/software.shtml) de Shiru: un banco o un efecto suelto |

Los módulos del Spectrum van a su tempo de 50 pasos por segundo, como allí,
aunque la máquina vaya a 60 imágenes: cada paso sale al AY a su hora con la
cola con marca de tiempo, así que la música no se acelera ni da tirones.
Los registros que da son los mismos que los de
[ZXTune](https://zxtune.bitbucket.io/), paso a paso.

```c
#include "zxv_api.h"
#include "zxv_music.h"

static uint8_t song[0x10000], sfx[0x4000];

int main(void)
{
    int n = zxv_file_load("tema.pt3", song, sizeof song);
    zxv_music_play(song, n, ZXV_MUSIC_LOOP);
    n = zxv_file_load("efectos.afb", sfx, sizeof sfx);
    zxv_music_sfx_bank(sfx, n);
    for (int k = 0; k != 0x1B; k = zxv_key_get()) {     /* hasta Esc */
        if (k == ' ')
            zxv_music_sfx_play(0, ZXV_MUSIC_SFX_AUTO);      /* el efecto 0 del banco */
        zxv_music_update();
        zxv_wait_vblank();
    }
    zxv_music_stop();
    return 0;
}
```

- **`zxv_music_update()`** prepara los pasos de los próximos 35 ms
  (`ZXV_MUSIC_AHEAD_US`): llámala en cada imagen, o al menos con esa
  frecuencia. Desde el gancho de frame suena también mientras el programa
  está ocupado (cargando un fichero, por ejemplo).
- **Con otros `zxv_ay_event`** (sonido digitalizado, por ejemplo), todo va
  por la misma cola, que tiene que ir en orden de hora: un cambio con una
  hora anterior a lo que ya hay en la cola espera a que salga. Para
  mezclarlos, `zxv_music_update_until(t)` prepara solo los pasos de antes
  de `t`: llámala antes de cada uno de tus cambios, con su hora, y empieza
  los tuyos detrás de lo que ya tiene la música (a `ZXV_MUSIC_AHEAD_US` por
  delante). Mientras suenan los tuyos, la música no debe ir más allá del
  último: `zxv_music_update_until` en vez de `zxv_music_update`. Así lo
  hace [Estela](../../../sdk/examples/estela/sound.c) con sus explosiones.
- **Los AY:** un módulo de un AY suena en el primero (con
  `ZXV_MUSIC_AY2`, en el segundo); un TurboSound, en los dos. Los efectos
  van, por defecto, al AY que no usa la música: así no la interrumpen.
  `zxv_music_sfx_channels` elige otros canales, y un efecto en un canal de la
  música lo tapa mientras suena. La biblioteca solo escribe en los AY que
  usa: en el otro puedes tocar tú.
- **La memoria:** el módulo y el banco tienen que seguir donde están
  mientras suenan (no se copian); si el programa los mueve, se lo dice con
  `zxv_music_moved(módulo, banco)` y siguen sonando. Un PT3 cabe en 64 KB; un TurboSound, en
  128.
- `zxv_music_get_info` da el formato, el título y el autor de un módulo sin
  tocarlo; `zxv_music_pause`, `zxv_music_playing` y `zxv_music_steps`
  (los pasos de 1/50 s que lleva) completan la API.
- Para los efectos, `zxv_music_sfx_play_data(efecto, tamaño, canal)` toca un
  efecto suelto (`.afx`) sin banco, `zxv_music_sfx_stop(canal)` para uno (todos,
  con `ZXV_MUSIC_SFX_AUTO`) y `zxv_music_sfx_playing(canal)` dice si suena alguno. Los
  detalles, en la [referencia](reference.md#música-y-efectos).

Para usarla, compila tu programa con los ficheros de `sdk/music`: en el
Makefile de arriba, `SOURCES := hello.c $(wildcard $(SDK)/music/*.c)`.
Entera ocupa unos 37 KB; si solo usas algunos formatos (por ejemplo, PT3 y
TurboSound, unos 14 KB), [`ZXV_MUSIC_FORMATS`](reference.md#zxv_music_formats)
deja fuera los reproductores de los demás. El
ejemplo [`player`](../../../sdk/examples/player/player.c) es un reproductor
completo: recorre la tarjeta, toca los módulos y los bancos de efectos y
enseña los registros de los dos AY.

#### El tracker para el PC: `zxv-tracker`

Para hacer la música, los paquetes del emulador traen **`zxv-tracker`**, un
tracker para Windows y Linux (en la AppImage,
`./ZX-V-*.AppImage zxv-tracker`). Guarda canciones **`.zxm`**, con los
dos AY y hasta 12 pistas de muestras (el [formato propio](#el-formato-propio-zxm-y-zxv-music));
módulos **PT3**, los de Vortex Tracker y los reproductores del Spectrum, si
solo usan los AY; y bancos de efectos **AYFX**. Es todo lo que toca esta
biblioteca. Suena con el mismo código que la máquina (el sintetizador de la
ULA, con sus AY y sus canales de muestras), así que lo que se oye es lo que
sonará. Es software libre con la licencia MIT: su código está en
[`sdk/tools/tracker`](../../../sdk/tools/tracker), y el del sonido de la
máquina, en [`sdk/sound`](../../../sdk/sound) (el mismo que compilan la Pico
ULA y el emulador). Se compila solo con
Qt 6 y SDL2 (`cmake -S sdk/tools/tracker -B build-tracker`). Habla español o
inglés, el del sistema (o el que se le pida: `zxv-tracker --lang en`).

![zxv-tracker con una canción de demostración: un AY y cuatro pistas de muestras](../../images/sdk-tracker-es.png)

- **Los patrones:** a la izquierda, las pistas de los AY, como en Vortex
  Tracker; a la derecha, las de muestras. Cada AY tiene, por fila, el
  periodo de la envolvente, el ruido y, en cada canal, la nota, el
  instrumento, la forma de la envolvente, el ornamento, el volumen y un
  efecto (1 y 2 el tono baja y sube, 3 portamento, 4 y 5 la posición en el
  instrumento y en el ornamento, 6 vibrato, 9 y A la envolvente, B el
  tempo). Cada pista de muestras tiene la nota, el instrumento (01-80), el
  volumen (00-40) y dos efectos, con la letra y el parámetro del MOD, el S3M
  y el XM. Las notas se escriben con el teclado como un piano (Z S X D C... y
  Q 2 W 3 E...) y suenan al escribirlas; lo demás, en hexadecimal. Se
  selecciona con las mayúsculas, se copia, se pega y se transpone; deshacer
  no tiene límite práctico. Un clic en el nombre de una pista la silencia.
- **La canción y las posiciones:** el título, el autor, la velocidad y el
  tempo; cuántos AY usa (ninguno, uno o dos, un TurboSound: seis voces) y
  cuántas pistas de muestras. Cada posición dice cuántas filas tiene y qué
  patrón toca cada AY y cada pista de muestras.
- **Los instrumentos AY** (tono, ruido y envolvente de cada paso, sus
  desplazamientos y el volumen, con una gráfica de cómo suena una nota y
  plantillas para empezar: nota plana, bombo, caja...) y **los ornamentos**,
  con un piano para oírlos.
- **Las muestras:** se importan de un WAV (de 8 o 16 bits, mono o estéreo,
  con su bucle si lo trae), afinadas para que un C-4 suene a la altura de la
  grabación. Se ve la onda y se pone el bucle con el ratón; cada una va en 8
  bits o en ADPCM (algo más de la mitad), y una barra dice lo que ocupan de
  los 96 KB de la memoria de sonido. Si no caben, al importar se pasan a
  ADPCM y, si hace falta, a la mitad de muestras.
- **Los instrumentos de muestras**, como en FastTracker 2: qué muestra
  suena con cada nota (se pinta con el ratón), las envolventes de volumen y
  de panorama (hasta 12 puntos que se arrastran, con su punto de sostener y
  su bucle), el desvanecer al soltar la nota y el vibrato automático.
- **Los efectos AYFX**, en su pestaña: un banco con sus nombres, los frames
  de cada efecto (tono, ruido, sus periodos y el volumen), importar y
  exportar `.afx`.
- **Tocar** la canción (F5), la posición (F6) o desde el cursor (F7), con el
  cursor siguiendo lo que suena y las pistas que se quieran en silencio; y
  **exportar** la canción a WAV.

![Los instrumentos de muestras: el mapa de notas y las envolventes](../../images/sdk-tracker-ins-es.png)

Abre también los PT3 de Vortex Tracker y de Pro Tracker 3 (leídos y
guardados otra vez suenan igual) y, convertidos, los MOD, S3M y XM (como
[`zxv-music`](#el-formato-propio-zxm-y-zxv-music)); de uno con más de 12
canales con notas, pregunta cuáles van, con los que más notas tocan ya
marcados. Y los **MIDI** (`.mid`), con un diálogo: una fila por canal, con
sus notas y cuántas toca a la vez, en la que se elige con qué suena (las
voces de los AY, o las pistas de muestras con un WAV, con una onda: seno,
sierra o triangular, o con el sonido de su programa en una SoundFont),
cuántas voces tiene (o ninguna), su instrumento del AY
(por la familia de su programa, o una plantilla), si va una octava arriba o
abajo y si es la batería; el kit de la batería (un WAV para el bombo, los
toms, la caja, los charles y los platos, o lo que falte, de la SoundFont),
la SoundFont, la rejilla, si va al tempo de un
PT3 y cuánta memoria de sonido se deja para `SAMPLE`. Dice lo que sale (las
voces y las pistas que usa, lo que ocupan las muestras, las notas que no
caben, la velocidad y el tempo) y
**Escuchar** lo toca antes de convertirlo. Lo elegido se guarda junto al
MIDI, en `cancion.mid.json`: la próxima vez empieza con eso, y
[`zxv-music`](#el-formato-propio-zxm-y-zxv-music) también lo usa. Si algo no se ha podido
pasar (dos efectos en la misma fila de un PT3, por ejemplo), lo avisa al
abrirlo. Guardar deja la canción en su formato: un PT3 sigue siendo PT3
mientras solo use los AY, y si ya no cabe, ofrece guardarlo como `.zxm`.
Las canciones y los efectos los tocan los programas en C, con esta
biblioteca, y el BASIC, con [`MUSIC` y `SFX`](../basic/reference.md#music).

Las teclas del patrón (en el programa, Ayuda > Teclas):

| Teclas | Qué hacen |
|---|---|
| Z S X D C V G B H N J M · Q 2 W 3 E R 5 T 6 Y 7 U | Las notas, en la columna de la nota: dos octavas desde la elegida |
| 1 o A | El silencio (`R--` en los AY; `===`, soltar la nota, en las pistas de muestras) |
| 0-9 y A-F | Lo demás, en hexadecimal (el instrumento AY, de 1 a 9 y de A a V); el efecto de una pista de muestras, con su letra |
| \* y / del teclado numérico | Una octava más alta o más baja |
| Flechas, Re Pág, Av Pág, Inicio y Fin · Tab | Moverse · a la pista siguiente |
| Mayúsculas y las flechas · Ctrl+C, Ctrl+X, Ctrl+V | Seleccionar · copiar, cortar y pegar |
| Ctrl+↑ y Ctrl+↓ (con Mayúsculas, una octava) | Transponer lo seleccionado, o la pista |
| Supr · Insert · Retroceso | Borrar · meter una fila · quitarla |
| F5 · F6 · F7 · F8 o Esc | Tocar la canción · la posición · desde el cursor · parar |
| Bloq Despl | Seguir lo que suena |
| Ctrl+Z · Ctrl+Y | Deshacer · rehacer |

En los instrumentos AY, los ornamentos y los efectos, el espacio o un clic
cambia los interruptores (T, N, E), Insert y Supr meten y quitan líneas, y
el volumen se pinta arrastrando el ratón por su barra; Enter toca el efecto.
En las envolventes de los instrumentos de muestras, un clic añade un punto,
arrastrarlo lo mueve y el botón derecho lo quita.

#### El formato propio (`.zxm`) y `zxv-music`

El **`.zxm`** es el formato de música de ZX-V: una canción con hasta seis
pistas de los dos chips AY y doce de los canales de muestras, con un solo
tempo, que tocan el BASIC (`LOAD … MUSIC`) y `zxv_music_play`. Las pistas
del AY son las del PT3 (sus instrumentos y ornamentos, byte a byte); las de
muestras tienen sus instrumentos (con envolventes) y los efectos de los
trackers de muestras (MOD, S3M, XM). Lo describe `sdk/music/zxm_format.h`.
Desde la 1.0 es la versión `ZXVMUS02`, que puede crecer sin dejar de
tocarse en las máquinas de antes.

Se hace con [`zxv-tracker`](#el-tracker-para-el-pc-zxv-tracker), o
convirtiendo un PT3, un TurboSound, un MOD, un S3M, un XM o un MIDI con
**`zxv-music`**, que va con el emulador:

```
zxv-music cancion.pt3 cancion.zxm
zxv-music cancion.xm cancion.zxm
```

Un PT3 suena igual, registro a registro. Un TurboSound se convierte si sus
dos módulos van al mismo paso (como los hace Vortex Tracker): el `.zxm`
tiene un solo tempo. Un MOD (de 4 a 32 canales) pasa casi entero: se
pierden el filtro del Amiga (`E0x`), invertir el bucle (`EFx`) y parar la
canción con `F00`. Las muestras que no suenan en ningún patrón no van; y
si las demás no caben en los 96 KB de la memoria de sonido, las más grandes
van en ADPCM hasta que caben, y si ni así, además, a la mitad de muestras
(con menos agudos); una que suena por encima de 96 kHz (el techo del
ADPCM) no va en ADPCM sin ir a la mitad. Un S3M o un XM pasan con sus
muestras (de 8 o 16 bits, con signo o sin él; los bucles de ida y vuelta
del XM, desenrollados), los instrumentos del XM (el mapa de notas, las
envolventes, el desvanecer y el vibrato automático), la columna de volumen
y casi todos los efectos. Se pierden el FM (AdLib) del S3M, `S1x`, `SAx` y `SFx`, y del XM, `E3x`, la
velocidad del vibrato en la columna de volumen y los efectos de ModPlug.
Los patrones de pista que se repiten se guardan una vez. Dice lo que no ha
podido pasar. El BASIC también toca un MOD, un S3M o un XM tal cual
(`LOAD "cancion.xm" MUSIC`): lo convierte al cargarlo. Y
[`zxv-tracker`](#el-tracker-para-el-pc-zxv-tracker) los abre para
seguir editándolos y guardarlos como `.zxm`.

**De más de 12 canales:** ZX-V tiene 12 canales de muestras. De un módulo
con más canales con notas, el conversor se queda con los 12 que más notas
tocan en la canción (cada nota cuenta tantas veces como suena su patrón; a
igualdad, el de más a la izquierda), en su orden, y lo dice. Los que tocan
pocas notas largas (un bajo, un fondo) pueden perder frente a una batería
que toca muchas: con **`--channels`** los eliges tú, con los números que
enseña el tracker (desde 1), hasta 12:

```
zxv-music --channels 1-8,11,13 cancion.xm cancion.zxm
```

`zxv-tracker` los pregunta al abrirlo. El BASIC los elige siempre así;
para elegirlos tú, conviértelo con `zxv-music` o `zxv-tracker` y carga el
`.zxm`.

**Sitio para `SAMPLE`:** las muestras de la canción y los sonidos de
[`SAMPLE`](../basic/reference.md#sample) comparten los 96 KB de la memoria
de sonido. Con **`--free KB`**, `zxv-music` deja esos KB libres: las
muestras que no caben van en ADPCM, a la mitad de muestras o, si ni así,
fuera; y dice lo que ocupan y lo que queda.

```
zxv-music --free 32 cancion.xm cancion.zxm
```

El BASIC lo hace solo al cargar un MOD, un S3M o un XM tal cual, pero un
`.zxm` ya está convertido: si no cabe con los sonidos de `SAMPLE` ya
cargados, da `4 Sin memoria`. En `zxv-tracker`, la barra de la pestaña de
las muestras dice lo que ocupan.

**De MIDI:** `zxv-music` convierte también un MIDI (`.mid`, de tipo 0 o 1)
en una canción para los dos AY y, si se pide, las pistas de muestras. La
máquina no lee MIDI: se convierte en el PC y se carga el `.zxm` (o el
`.pt3`).

```
zxv-music cancion.mid cancion.zxm
zxv-music --grid 4 cancion.mid cancion.pt3
```

- **La rejilla:** las filas por negra son las menos (2, 3, 4, 6, 8, 12 o 16;
  con 3, 6 y 12, los tresillos) que recogen casi todos los inicios de nota;
  con `--grid N`, las que digas. Cada nota empieza y acaba en la fila más
  cercana, y dice cuántas ha tenido que mover.
- **El tempo:** la velocidad y el tempo para que cada fila dure lo que en el
  MIDI, con el paso cerca de 1/50 s, que es a lo que van los instrumentos
  del AY. Los cambios de tempo van con la velocidad (pasos por fila): pueden
  quedar aproximados, y lo dice.
- **Las voces:** seis, las de los dos AY. La batería (el canal 10) va en dos:
  el bombo y los toms con tono, y la caja, los charles y los platos con
  ruido. Los demás canales tienen una cada uno (primero el bajo y la
  melodía, luego los que más notas tocan), y las que sobran van a los que
  tocan acordes. Las notas de un acorde que no caben no suenan (se pierden
  las de en medio), ni un canal que se queda sin voz; lo dice.
- **Los instrumentos:** las plantillas de `zxv-tracker`, por familias de
  General MIDI: pulsación los pianos y las guitarras; ataque y caída las
  cuerdas, los metales, los bajos y los fondos; vibrato las flautas; nota
  plana los órganos y los solistas. La batería, con bombo, caja, charles y
  un ruido más largo para los platos.
- **Lo demás:** la velocidad de cada nota, el volumen (CC7) y la expresión
  (CC11) dan la columna de volumen, con la nota más fuerte a 15; el pedal
  (CC64) alarga las notas; las que se salen del registro suben o bajan de
  octava.
- **El pitch bend:** las notas se doblan, con su rango (el RPN 0; si no lo
  dice, dos semitonos): en cada fila, el tono va hacia el del final de la
  fila. En el AY, con el deslizamiento del PT3; en las muestras, con los
  efectos de tono. Va por filas: una curva muy rápida queda escalonada.
- **Lo que dura:** compases enteros, hasta el final de la última nota o el
  del MIDI si acaba después (uno hecho para repetirse acaba en su compás), y
  luego vuelve a empezar.
- **Con muestras** (si se pide en los ajustes): un canal suena en las
  pistas de muestras con un WAV tuyo, afinado para que su tecla (la que diga
  el WAV, o la que digas, o el C central) suene a su frecuencia, o con una
  onda de un ciclo que hace el conversor (seno, sierra o triangular). Tiene
  hasta 12 pistas, como las del AY: el volumen de cada nota va de 0 a 64,
  el panorama (CC10) también se sigue y una nota que llega un poco tarde
  lleva su retardo (`EDx`). La batería, con un kit de cinco WAV (bombo,
  toms, caja, charles y platos): cada tecla va al suyo, los toms afinados
  por tecla, y lo que no tenga WAV, con el ruido del AY. Si las muestras no
  caben en los 96 KB de la memoria de sonido (o en lo que deje `--free`), las
  más grandes van en ADPCM y, si ni así, a la mitad; lo dice.
- **Con una SoundFont** (`.sf2`, la tuya: ZX-V no trae ninguna): un canal
  coge de ella el sonido de su programa de General MIDI, en la zona de la
  tecla de en medio de sus notas (una muestra por canal: sin capas, ni
  envolventes, ni filtros), y el kit, lo que no tenga WAV, de su batería (el
  banco 128).

Lo que sale es una canción como las demás: se abre en `zxv-tracker` para
cambiar los instrumentos o lo que haga falta. **Para elegir qué toca cada
canal**, ábrelo en `zxv-tracker`: lo que elijas en su diálogo se guarda en
`cancion.mid.json`, junto al MIDI, y `zxv-music` lo usa si está (o el que
digas con `--map`):

```
zxv-music --map ajustes.json cancion.mid cancion.zxm
```

El fichero se puede escribir a mano: `grid` (las filas por negra, o
`"auto"`), `pt3` (`true` para el tempo de un PT3), `free` (los KB que se
dejan para `SAMPLE`), `sf2` (la SoundFont), `kit` (`kick`, `toms`, `snare`,
`hihat` y `cymbals`, con sus WAV), `kit_sf2` (`true`: lo que falte, de la
SoundFont) y, en `channels`, uno por canal con `channel` (desde 1),
`sound` (`"ay"`, `"wav"`, `"sine"`, `"saw"`, `"triangle"` o `"sf2"`), `wav` y `root`
(su WAV y su tecla), `voices` (de 1 a 6 en el AY y a 12 en las muestras,
`"auto"` o `"none"`), `instrument` (en el AY: `"auto"`, `"flat"`, `"fade"`,
`"pluck"` o `"vibrato"`: nota plana, ataque y caída, pulsación y vibrato),
`octave` y `drums` (`true`, `false` o `"auto"`, que es el canal 10). Las
rutas de los WAV y de la SoundFont, si no son absolutas, van desde la carpeta del `.json`. Lo
que no se dice va como lo elige el conversor.

```
{ "grid": 4, "kit": { "kick": "kit/bombo.wav", "snare": "kit/caja.wav" },
  "channels": [ { "channel": 3, "voices": "none" },
                { "channel": 1, "voices": 2, "instrument": "pluck" },
                { "channel": 4, "sound": "wav", "wav": "piano.wav", "root": 60 } ] }
```

**A PT3:** con una salida `.pt3`, `zxv-music` escribe un PT3 (o un
TurboSound, si usa los dos AY) de un MIDI, de un PT3 o de un `.zxm` que solo
use los AY, para Vortex Tracker o un Spectrum. Un PT3 va siempre a 50 pasos
por segundo: de un MIDI, el tempo queda tan cerca como da la velocidad (y
dice cuánto se aparta); un `.zxm` con otro tempo no se puede pasar.


### VGM: los AY

Un **VGM** (`.vgm`, o comprimido con gzip, `.vgz`, como se reparten en
[vgmrips](https://vgmrips.net)) es lo que un emulador escribe en los chips
de sonido, con su hora. ZX-V toca lo de **los AY** (AY-3-8910 y familia, y
el YM2149), uno o dos: los periodos se pasan del reloj del fichero al
nuestro, así que suena a su altura la música de un MSX (1,79 MHz), de un
Amstrad CPC (1 MHz), de un Atari ST (2 MHz) o de un Spectrum.

Lo de otros chips se salta, también el SCC de Konami de los cartuchos de
MSX (de un juego con el AY y el SCC suena el AY). Un VGM sin AY no se
reconoce.

Un `.vgz` se descomprime mientras suena, con 32 KB de trabajo: en el BASIC
cabe un `.vgz` de unos 50 KB; en C, se dan con `zxv_music_work`.

## Teclado, mando y ratón

### Las teclas pulsadas

`zxv_key_get()` saca la siguiente tecla de la **cola de teclas**, o
devuelve −1 si está vacía. Es lo que quieres para escribir texto o
manejar menús: no se pierde ninguna tecla, y una tecla mantenida se repite.

- Un carácter es su código **Unicode**: `'a'` es 0x61 y `ñ`, 0xF1.
- Enter es 13 (0x0D), Retroceso 8, Tab 9 y Esc 27 (0x1B).
- Las demás teclas (F1–F12, los cursores, Inicio...) son
  `ZXV_KEY_SPECIAL | código HID` (0xF000 más el código de la tecla, ver la
  tabla de abajo).

```c
#include "zxv_api.h"

static void print_hex(unsigned v)
{
    for (int i = 12; i >= 0; i -= 4)
        zxv_print_char("0123456789ABCDEF"[(v >> i) & 15]);
}

int main(void)
{
    zxv_cls(7);
    zxv_print_str("Teclea algo (Esc termina)\n");
    for (;;) {
        int k = zxv_key_get();
        if (k < 0) {                            /* nada: espera un frame */
            zxv_wait_vblank();
            continue;
        }
        if (k == 0x1B)                          /* Esc */
            break;
        print_hex((unsigned)k);
        if (k >= 0x20 && k < 0x7F) {            /* un carácter ASCII imprimible */
            zxv_print_str(" '");
            zxv_print_char(k);
            zxv_print_char('\'');
        } else if ((k & 0xF000) == ZXV_KEY_SPECIAL) {
            zxv_print_str(" especial, HID ");
            print_hex((unsigned)k & 0xFFF);
        }
        zxv_print_char('\n');
    }
    return 0;
}
```

### Las teclas mantenidas

En un juego quieres saber qué teclas están **pulsadas ahora mismo**, varias
a la vez. El registro `ZXV_I_KEYMAP` es un mapa de 256 bits, uno por
tecla, numeradas con los códigos estándar de USB (HID); un bit vale 1
mientras su tecla está pulsada:

```c
static int held(unsigned hid)                   /* ¿está pulsada ahora? */
{
    const volatile uint8_t *map = (const volatile uint8_t *)(uintptr_t)ZXV_I_KEYMAP;
    return (map[hid >> 3] >> (hid & 7)) & 1;
}
```

La biblioteca [`zxv_input.h`](libraries.md#teclado-y-mandos-a-la-vez-zxv_inputh)
ya trae esto hecho (`zxv_input_key_down`), con el teclado y los mandos a la
vez. Los códigos más usados (los demás, en
[Registros de entrada](reference.md#registros-de-entrada)):

| Teclas | Códigos HID |
|---|---|
| A a Z | 0x04 a 0x1D |
| 1 a 9, 0 | 0x1E a 0x26, 0x27 |
| Enter, Esc, Retroceso, Tab, Espacio | 0x28, 0x29, 0x2A, 0x2B, 0x2C |
| F1 a F12 | 0x3A a 0x45 |
| Derecha, izquierda, abajo, arriba | 0x4F, 0x50, 0x51, 0x52 |
| Ctrl, Mayús y Alt izquierdas | 0xE0, 0xE1, 0xE2 |
| Ctrl, Mayús y Alt derechas | 0xE4, 0xE5, 0xE6 |

Los códigos son los de la **posición** de la tecla en un teclado de EE. UU.,
sea cual sea la distribución del teclado (la Ñ de un teclado español es
0x33). Si lees el mapa, vacía también la cola de teclas en cada frame
(`while (zxv_key_get() >= 0);`): si no, lo que se tecleó durante la
partida sigue ahí cuando vuelve el BASIC.

**Si conoces el Spectrum:** `ZXV_I_KEYROWS` tiene la matriz del teclado de
siempre, ocho semifilas con 0 para pulsada, para los programas que la leen
como el puerto `0xFE` del Spectrum.

### Los mandos

`zxv_joy_read(0)` a `zxv_joy_read(3)` devuelven el estado de los mandos del
primero al cuarto (el primero que se conecta es el 0). Cada bit es un botón:

| Bit | `ZXV_JOY_...` |
|---|---|
| 0, 1, 2, 3 | `RIGHT`, `LEFT`, `DOWN`, `UP` (la cruceta o el stick izquierdo) |
| 4, 5, 6 | `FIRE1`, `FIRE2`, `FIRE3` |
| 7, 8 | `START`, `SELECT` |
| 9, 10, 11 | `FIRE4`, `L`, `R` (los gatillos de arriba) |
| 15 | `CONNECTED`: hay un mando |

Los cinco bits bajos son los de un joystick Kempston.

Este programa mueve un sprite con los cursores o la cruceta y termina con
Esc. Enseña además el bucle de frames de cualquier juego, explicado en
[Gráficos](graphics.md#las-páginas-y-el-doble-buffer):

```c
#include <stddef.h>
#include "zxv_gfx.h"

/* Códigos HID de algunas teclas (página "Keyboard/Keypad" de USB HID). */
#define KEY_RIGHT 0x4F
#define KEY_LEFT  0x50
#define KEY_DOWN  0x51
#define KEY_UP    0x52
#define KEY_ESC   0x29

static int held(unsigned hid)                   /* ¿está pulsada ahora? */
{
    const volatile uint8_t *map = (const volatile uint8_t *)(uintptr_t)ZXV_I_KEYMAP;
    return (map[hid >> 3] >> (hid & 7)) & 1;
}

static uint32_t ship_pix[16 * 16 / 8];          /* un bitmap de 16x16: 8 bytes por línea */
static uint32_t ship[ZXV_SPR_SIZE(16, 16) / 4]; /* el sprite preparado */

static void make_ship(void)
{
    zxv_bitmap b = { (uint8_t *)ship_pix, 8, 16, 16, 0 };
    zxv_gfx_target(&b);                         /* dibuja en el bitmap */
    zxv_gfx_rect(0, 0, 16, 16, ZXV_TRANSPARENT);
    static const int16_t body[6] = { 0, 15, 8, 0, 16, 15 };
    zxv_gfx_tri(body, 14);
    zxv_gfx_rect(6, 8, 4, 4, 2);
    zxv_gfx_target(0);                          /* vuelve a la pantalla */
    zxv_spr_prepare(&b, 0, 0, 16, 16, ship);
}

int main(void)
{
    make_ship();
    int x = 120, y = 88, visible = 0;
    for (;;) {
        uint32_t joy = zxv_joy_read(0);
        if (held(KEY_ESC))
            break;
        if (held(KEY_LEFT) || (joy & ZXV_JOY_LEFT))   x -= 2;
        if (held(KEY_RIGHT) || (joy & ZXV_JOY_RIGHT)) x += 2;
        if (held(KEY_UP) || (joy & ZXV_JOY_UP))       y -= 2;
        if (held(KEY_DOWN) || (joy & ZXV_JOY_DOWN))   y += 2;
        while (zxv_key_get() >= 0)              /* vacía la cola de teclas */
            ;

        int hidden = 1 - visible;
        zxv_gfx_draw_page(hidden);              /* dibuja el frame siguiente sin que se vea */
        zxv_gfx_rect(0, 0, 256, 192, 0);
        zxv_spr_draw(ship, x, y, 0, NULL);
        zxv_set_page(hidden);                   /* se verá desde el próximo VBLANK... */
        zxv_wait_vblank();                      /* ...que se espera aquí */
        visible = hidden;
    }
    zxv_set_page(0);                            /* deja la página 0 visible y de dibujo */
    zxv_gfx_draw_page(0);
    return 0;
}
```

### El ratón

La máquina solo sabe cuánto se ha movido el ratón. `zxv_mouse` lo
convierte en un puntero: `zxv_mouse_init` lo coloca, y `zxv_mouse_update`,
llamada una vez por frame, lo mueve y lo mantiene dentro de la zona que le
digas. Este pequeño programa de dibujo pinta con el botón izquierdo y
borra con el derecho:

```c
#include "zxv_gfx.h"

int main(void)
{
    zxv_mouse m;
    zxv_mouse_init(&m, 128, 96);                /* el puntero empieza en el centro */
    zxv_gfx_rect(0, 0, 256, 192, 7);
    while (zxv_key_get() < 0) {
        zxv_wait_vblank();
        zxv_mouse_update(&m, 256, 192);         /* sigue al ratón, dentro de 256x192 */
        if (m.buttons & 1)                      /* botón izquierdo: pinta */
            zxv_gfx_circle(m.x, m.y, 3, 2, 1);
        else if (m.buttons & 2)                 /* botón derecho: borra */
            zxv_gfx_circle(m.x, m.y, 6, 7, 1);
    }
    return 0;
}
```

`m.wheel` acumula la rueda (positiva hacia arriba), y `m.buttons` tiene los
botones izquierdo, derecho y central en los bits 0, 1 y 2.

### Esc y Ctrl+Alt+Supr

Esc (BREAK) no interrumpe tu programa: es una tecla más, así que dale al
jugador una forma de salir. **Ctrl+Alt+Supr** reinicia siempre la máquina y
vuelve al BASIC, aunque el programa se haya colgado, y nunca llega a tu
programa.

## Ficheros en la tarjeta SD

La máquina tiene tres unidades: `SD:`, la **tarjeta SD**, donde se lee y se
escribe; `ROM:`, la unidad de solo lectura con los ejemplos de serie; y
`EXT:`, la **unidad externa**, una carpeta que sirve otro equipo. Una ruta
sin unidad es de la carpeta actual, que es aquella desde la que se
cargó tu programa (el `CD` del BASIC la cambia).

- El separador es `/`; `.` y `..` funcionan. Mayúsculas y minúsculas dan
  igual (`RECORD.TXT` es `record.txt`).
- Nombres de hasta 63 caracteres ASCII, sin `\ : * ? " < > |`; rutas de
  hasta 255.
- Hasta 8 ficheros y 4 carpetas abiertos a la vez.
- Las funciones devuelven 0 o más si van bien y un código de error
  negativo si fallan: `ZXV_E_NOENT` (−1, no existe), `ZXV_E_NOCARD` (−12,
  no hay tarjeta), etc. (ver [la referencia](reference.md#códigos-de-error)).
- **`EXT:`** se lee y se escribe como la tarjeta, pero solo mientras otro
  equipo la sirve: en la placa, un PC por la tira J5 con `zxv-link` o
  `zxv-link-gui` (ver [La unidad EXT:](../hardware/firmware.md#la-unidad-ext));
  en el emulador, una carpeta que eliges en Archivo > Unidad EXT: o con
  `--ext CARPETA` (ver [El emulador](../emulator.md#la-unidad-ext)). Sin
  servidor, todo lo de `EXT:` da `ZXV_E_OFFLINE` (−18, «EXT: sin
  servidor»); si el servidor se va, la primera llamada espera 1,5 segundos y
  falla. Los detalles, en [la referencia](reference.md#ficheros-y-carpetas).

```c
#include "zxv_api.h"

static void print_num(int v)
{
    char buf[12];
    int n = 0;
    if (v < 0) {
        zxv_print_char('-');
        v = -v;
    }
    do
        buf[n++] = (char)('0' + v % 10);
    while (v /= 10);
    while (n)
        zxv_print_char(buf[--n]);
}

int main(void)
{
    zxv_cls(7);

    /* Escribe un fichero pequeño (se crea si no existe y se vacía si existe). */
    static const char msg[] = "Grabado por un programa nativo\n";
    int f = zxv_file_open("SD:notes.txt", ZXV_O_WRITE | ZXV_O_CREATE | ZXV_O_TRUNC);
    if (f < 0) {
        zxv_print_str("No se puede escribir: error ");
        print_num(f);                           /* -12 = no hay tarjeta, etc. */
    } else {
        zxv_file_write(f, msg, sizeof(msg) - 1);
        zxv_file_close(f);
    }

    /* Lo vuelve a leer. */
    char buf[64];
    f = zxv_file_open("SD:notes.txt", ZXV_O_READ);
    if (f >= 0) {
        int n = zxv_file_read(f, buf, sizeof(buf) - 1);
        zxv_file_close(f);
        buf[n > 0 ? n : 0] = 0;
        zxv_print_str(buf);
    }

    /* La carpeta raíz de la tarjeta: nombre y tamaño. */
    zxv_dirent e;
    int d = zxv_dir_open("SD:/");
    while (d >= 0 && zxv_dir_read(d, &e) == 1) {
        zxv_print_str(e.name);
        if (e.attr & ZXV_ATTR_DIR) {
            zxv_print_str(" <carpeta>");
        } else {
            zxv_print_char(' ');
            print_num((int)e.size);
        }
        zxv_print_char('\n');
    }
    if (d >= 0)
        zxv_dir_close(d);

    zxv_print_str("Fichero que no existe: ");
    print_num(zxv_file_open("nothere.txt", ZXV_O_READ));   /* -1, ZXV_E_NOENT */

    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

- **Guardar:** escribe en `SD:` expresamente, como arriba. Tu programa
  puede haberse cargado desde `ROM:`, y escribir allí falla con
  `ZXV_E_ACCESS`. Por eso Estela guarda su récord en `SD:estela.sav` (con [`zxv_save.h`](libraries.md#guardar-datos-zxv_saveh)).
- **Cargar un fichero entero:** `zxv_file_load(nombre, dirección, máx)` lo
  lee de una vez en memoria y devuelve su tamaño. `máx` es el tamaño de tu
  buffer: si el fichero es más grande, no se carga nada y te da
  `ZXV_E_RANGE` (lo usa el
  [ejemplo de gráficos](graphics.md#imágenes-desde-ficheros-png-png2gfxpy)).
- El listado de una carpeta sale en orden alfabético.

### Bancos: más datos de los que caben a la vez

Un juego grande no necesita todo a la vez: los gráficos y el circuito de la
fase 2 pueden esperar a la fase 2. Los **bancos** van al final del propio
`.zxv` y se cargan cuando hacen falta, así que el juego sigue siendo un solo
fichero (en la tarjeta, en el disco ROM, en `EXT:` y en la web).

```c
#include "zxv_bank.h"

ZXV_VRAM1_DATA static uint8_t fase[64 * 1024];

int n = zxv_bank_load("fase2", fase, sizeof fase);
if (n < 0)
    zxv_report_error(n, "No se puede cargar la fase 2");
```

Los pones al convertir el ELF, y enlazas `zxvbank.c`:

```make
build/carreras.zxv: build/carreras.elf
	$(PYTHON) $(SDK)/tools/elf2zxv.py $< $@ --pack \
	    --bank fase1=fase1.gfx --bank fase2=fase2.gfx --bank circuito=circuito.bin
```

- **Un banco es cualquier fichero:** un `.gfx`, una tabla, un `.pt3`... Con
  `--pack` cada uno va comprimido si así ocupa menos; `zxv_bank_load` lo
  descomprime directamente en el destino y comprueba su CRC.
  `zxv_bank_size` dice cuánto ocupa, para reservarle sitio.
- **Se leen del propio fichero del programa**, que el sistema deja abierto
  mientras va: da igual que cambies de carpeta o de unidad. Cuesta uno de
  los 8 ficheros que se pueden tener abiertos.
- **Cuánto tarda:** 100 KB, unos milisegundos desde la tarjeta o el disco
  ROM, más unos 30 ms si van comprimidos. Desde `EXT:` por J5 (unos
  80 KB/s), más de un segundo: carga en un momento que no se note, como el
  cartel de «Fase 2».
- **Si algo sale mal**, `zxv_bank_load` devuelve un error, y lo que haya
  quedado en el destino no vale: `ZXV_E_CHANGED` si el fichero ya no es el del programa en marcha
  (otra versión copiada en la tarjeta, o recompilado en el PC mientras va
  desde `EXT:`: vuelve a cargarlo), `ZXV_E_FORMAT` si un banco está dañado,
  y los de leer ficheros (`ZXV_E_NOCARD`, `ZXV_E_OFFLINE`...).
- Necesita una ROM con la especificación 0.2 o posterior; con una anterior
  da `ZXV_E_ACCESS`. Los detalles, en [la referencia](reference.md#bancos).

### Bancos de código: más código del que cabe a la vez

Con los **bancos de código**, las funciones de cada fase (sus enemigos, su
jefe, su forma de pintar) no están en la memoria a la vez. Cada banco se
carga del propio `.zxv` la primera vez que llamas a una de sus funciones, en
una **zona** de la RAM que comparte con otros bancos. Las llamas como
siempre:

```c
/* valle.c: el banco "valle" */
void valle_draw(int frame) { ... }

/* main.c: lo residente, lo que está siempre */
valle_draw(f);                  /* si el banco no está, se carga ahora */
```

**Es un solo programa, no varios programas encadenados.** La parte residente
y todos los bancos se compilan y se enlazan juntos, y cada función y cada
variable tiene su dirección fija: un banco es solo un trozo del código que
se trae a la memoria cuando hace falta. Por eso:

- **Las variables globales de la parte residente son de todos:** cualquier
  banco las lee y las escribe directamente, y no pierden su valor al cambiar
  de banco. Así pasan de una fase a otra las vidas, los puntos o el
  inventario.
- **Un banco llama directamente** a las funciones de la parte residente y de
  las bibliotecas, y a las de otro banco a través del puente de ese banco.
  Los datos van y vuelven como en cualquier llamada: en los parámetros y el
  resultado.
- **Lo único que no se comparte son las variables de un banco** (las que se
  definen en sus ficheros): vuelven a empezar cada vez que se carga y no se
  pueden exportar, salvo las marcadas `ZXV_BANK_RESIDENT` (abajo).
- **Los bancos de datos** son bytes que `zxv_bank_load` deja donde le digas:
  en una variable residente, los usan todos los bancos.

```c
/* juego.h: lo que comparten todos */
extern int vidas, puntos;
void sumar_puntos(int n);

/* main.c, residente: aquí se definen */
int vidas = 3, puntos;
void sumar_puntos(int n) { puntos += n; }

/* valle.c, banco "valle": las usa como cualquier fichero */
if (choque)
    vidas--;
sumar_puntos(100);              /* una función residente: sin puente */
```

Se compila con `tools/zxvbanks.py`, que hace todo el camino: compila cada
banco aparte, genera los **puentes** (una función pequeña en la parte
residente por cada función pública de un banco, que lo carga si hace falta
y salta a ella), enlaza y llama a `elf2zxv.py`. Las funciones de un banco
que no llama nadie no van en el programa, ni sus puentes; ni tampoco el
puente de una función que solo se llama desde su propio banco. Los ficheros sueltos son la
parte residente. La regla hace el `.zxv` y el `.elf` a la vez (`&:`, GNU
make 4.3 o posterior): así `make build/fases.elf`, que hace la extensión de
VS Code al depurar, no lo enlaza sin los bancos:

```make
build/fases.zxv build/fases.elf &: main.c valle.c espacio.c fondo1.bin fondo2.bin
	$(PYTHON) $(SDK)/tools/zxvbanks.py -o build/fases.zxv --pack \
	    --code valle=valle.c --code espacio=espacio.c \
	    --bank fondo1=fondo1.bin --bank fondo2=fondo2.bin main.c
```

| Opción | Efecto |
|---|---|
| `-o SALIDA.zxv` | El programa. Deja al lado `SALIDA.elf`, con todos los bancos y sus símbolos (para depurar), y lo de en medio en `SALIDA.bancos/`; en `SALIDA.bancos/gdb/`, los símbolos para GDB (ver [Con bancos de código](#con-bancos-de-código)) |
| `--code NOMBRE[@ZONA]=a.c,b.c` | Un banco de código con esos ficheros, en la zona 0 a 7 (la 0 si no se dice); se puede repetir. El nombre, de 1 a 15 letras, cifras o `_`. Un fichero puede ir en más de un banco: cada uno, su copia (desde la 1.0) |
| `--bank NOMBRE=FICHERO`, `--pack` | Los bancos de datos, como en `elf2zxv.py` |
| `--cc`, `--cflags`, `--sdk` | El compilador, sus opciones (por defecto, las del SDK) y la carpeta del SDK |
| `--stack-min BYTES` | La pila mínima, como `STACK_MIN` en el [Makefile](#un-makefile-para-tu-proyecto) (6 KB si no se dice) |
| `--name`, `--mode`, `--screen` | Pasan a `elf2zxv.py` |
| `@FICHERO` | Los argumentos que lleva `FICHERO`, separados por blancos (entre comillas dobles los que llevan espacios): para cientos de bancos, que en Windows no caben en una orden (32.767 caracteres). Desde la 1.0 |

- **Las zonas:** una zona mide lo que su banco más grande y va detrás de
  las variables del programa. Los bancos de una zona se turnan; los de
  zonas distintas pueden estar a la vez.
- **Un banco en uso no se quita:** si una función del banco `a` llama
  (directamente o no) a una del banco `b` de su misma zona, `b` tendría que
  cargarse encima del código que se está ejecutando. En vez de colgarse, el
  programa para con «Banco a en uso: no se puede cargar b en su zona». Pon
  en zonas distintas los bancos que se llaman entre sí.
- **Cuándo se nota:** la primera llamada carga el banco: unos milisegundos
  desde la tarjeta o `ROM:`, más desde `EXT:`. `zxv_bank_preload("valle")`
  lo carga ya, por ejemplo con el cartel de la fase, y devuelve un error en
  vez de parar el programa. Así lo hace el ejemplo
  [`fases`](../../../sdk/examples/fases): en la placa, el código y el fondo
  de cada fase cargan en 9 ms desde `ROM:`, 16 ms desde `SD:` y 35 ms
  desde `EXT:`.
- **Si la carga falla dentro de una llamada** (el programa ha cambiado, no
  hay tarjeta...), la función no puede devolver un error: el programa para
  con el mensaje. Con `zxv_bank_preload` antes, el error lo tratas tú.
- **Las variables de un banco vuelven a empezar** cada vez que se carga:
  las inicializadas recuperan su valor y las demás se ponen a cero. Lo que
  tiene que durar o compartirse, en la parte residente (arriba), o en el
  propio fichero del banco marcado con `ZXV_BANK_RESIDENT` (de `zxv_bank.h`, desde
  la 1.0), que lo lleva a la parte residente:

  ```c
  #include "zxv_bank.h"

  ZXV_BANK_RESIDENT static int visitas;        /* no vuelve a 0 al recargar el banco */
  ```

  Ocupa en el fichero lo que mide, porque va con los datos con valor
  inicial: un búfer grande que deba durar, mejor en la parte residente. Las
  marcadas sí se pueden exportar. De las `static` con valor inicial sin
  marcar, `zxvbanks.py` avisa al compilar (si no cambian nunca, hazlas
  `const` y no avisa). Un banco no puede exportar
  variables (`zxvbanks.py` da un error: hazlas `static`), ni tenerlas en la
  [VRAM oculta](#la-memoria) (`ZXV_VRAM0_DATA`, `ZXV_VRAM1_DATA`):
  no volverían a empezar. `zxvbanks.py` da un error: decláralas en la parte
  residente, donde tampoco ocupan RAM de usuario.
- **Los punteros:** uno a una función pública de un banco, tomado fuera de
  él, apunta a su puente y vale siempre. Uno a cualquier otra cosa del
  banco (una función `static`, sus datos) deja de valer cuando se carga otro
  banco en su zona. La zona se rellena con `ebreak` antes de cargar, así que
  una llamada perdida para enseguida en vez de ejecutar basura (el emulador
  dice dónde), y `zxvbanks.py` avisa de las funciones cuya dirección se
  toma dentro de su banco.
- **Lo que no se puede:** cargar un banco con las interrupciones quitadas
  (lee un fichero) o con el gancho de frame apuntando a su zona (el gancho,
  en la parte residente), ni anidar más de 32 llamadas a bancos. El
  programa para con un mensaje que lo dice.
- **Las bibliotecas** (`zxvlib.c`, libgcc...) van siempre en la parte
  residente, aunque solo las use un banco.
- **Un fichero en más de un banco** (desde la 1.0): lo que hace falta en
  dos bancos de la misma zona (la música en la pantalla de título y en el
  juego, por ejemplo) se pone en los dos `--code`. Cada banco tiene su
  copia, solo para él: sus funciones, sin puente (las llamadas van
  directas), y sus variables. La parte residente y los demás bancos no
  pueden llamarlas (`zxvbanks.py` da un error que lo dice): lo que haga
  falta en todas partes, en la parte residente. Cuesta lo que mide cada
  copia, en el `.zxv` y en su banco.
- **Lo que cuesta una llamada:** pasar por el puente es más caro que una
  llamada normal. Lo que se hace muchas veces por frame, mejor dentro del
  banco: una llamada por frame, como `valle_draw`.
- **Depurar:** GDB, el depurador de `zxv` y el perfil saben qué banco está
  cargado (ver [Con bancos de código](#con-bancos-de-código)).
- Necesita una ROM con la especificación 0.2 o posterior.

### Con la biblioteca estándar de C

Con picolibc (ver [Dos formas de escribir en C](#dos-formas-de-escribir-en-c))
usas las funciones de siempre; los errores llegan en `errno`. Esto es un
trozo del ejemplo [`files`](../../../sdk/examples/files/files.c):

```c
    /* Unas líneas con fprintf, leídas con fgets. */
    FILE *f = fopen("puntos.txt", "w");
    for (int i = 1; i <= 3; i++)
        fprintf(f, "jugador%d %d\n", i, i * 100);
    fclose(f);
    f = fopen("puntos.txt", "r");
    char line[32];
    long total = 0;
    while (fgets(line, sizeof(line), f)) {
        char *sp = strchr(line, ' ');
        total += sp ? atol(sp + 1) : 0;
    }
    fclose(f);
```

`printf` escribe en la pantalla y `getchar` lee del teclado, con eco. La
lista de lo que funciona está en
[la referencia](reference.md#la-biblioteca-estándar-de-c-picolibc).

## El tiempo y el bucle de frames

ZX-V dibuja **60 frames por segundo**. El momento entre dos frames es el
**VBLANK**, y todo en un juego gira a su alrededor:

```c
for (;;) {
    read_input();
    move_everything();
    draw_the_frame();           /* en la página oculta */
    show_it();                  /* zxv_set_page */
    zxv_wait_vblank();          /* espera al siguiente frame */
}
```

A la velocidad de referencia el procesador tiene **2,4 millones de ciclos
por frame** (una instrucción, 1 o 2 casi siempre: ver [Que vaya
rápido](#que-vaya-rápido)). Si una vuelta de tu bucle tarda más de un
frame, `zxv_wait_vblank` espera al siguiente y el juego va a 30 frames por
segundo en vez de a 60. `ZXV_FRAME_HZ` (60) es el número de frames por
segundo: escribe los tiempos como `2 * ZXV_FRAME_HZ` y no como un número de
frames.

Hay tres relojes:

| Reloj | Qué es | Para qué |
|---|---|---|
| `ZXV_SV_FRAMES` | Un contador de frames de 32 bits, +1 en cada VBLANK | El ritmo del juego; detectar frames perdidos |
| `zxv_time_us()` | Microsegundos, 32 bits (da la vuelta cada 71 minutos) | Medir tiempos; el sonido a su hora |
| `zxv_clock_get()` | La fecha y la hora | Enseñar la hora; fechas |

Compara tiempos restándolos como números sin signo
(`zxv_time_us() - inicio`): el resultado es correcto aunque el contador dé
la vuelta.

### El gancho de frame

`zxv_set_frame_hook(función)` hace que el sistema llame a tu función en
cada VBLANK, haga lo que haga tu programa: útil para una música que no
debe pararse mientras el juego carga un nivel. El gancho tiene que ser
breve, no puede llamar a `zxv_wait_vblank`, y las variables que comparta
con el resto del programa deben ser `volatile`:

```c
#include "zxv_api.h"

static volatile uint32_t ticks;                 /* la cambia el gancho: volatile */

static void on_frame(void)                      /* en cada VBLANK, 60 veces por segundo */
{
    ticks++;
}

static void print_num(uint32_t v)
{
    char buf[12];
    int n = 0;
    do
        buf[n++] = (char)('0' + v % 10);
    while (v /= 10);
    while (n)
        zxv_print_char(buf[--n]);
}

int main(void)
{
    volatile uint32_t *frames = (volatile uint32_t *)(uintptr_t)ZXV_SV_FRAMES;
    zxv_cls(7);
    zxv_set_frame_hook(on_frame);

    uint32_t f0 = *frames, t0 = zxv_time_us();
    while (ticks < 2 * ZXV_FRAME_HZ)            /* dos segundos, sin wait_vblank */
        ;
    uint32_t us = zxv_time_us() - t0;           /* sin signo: bien aunque dé la vuelta */
    zxv_set_frame_hook(0);                      /* quita el gancho antes de salir */

    zxv_print_str("frames: ");
    print_num(*frames - f0);
    zxv_print_str("\nmicrosegundos: ");
    print_num(us);
    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

Escribe 120 frames y unos 2.000.000 de microsegundos. Quita el gancho antes
de que termine tu programa.

### Las interrupciones

El VBLANK es una interrupción. Puedes desactivar las interrupciones
(`csrci mstatus, 8`) y activarlas (`csrsi mstatus, 8`) el tiempo que
quieras: la pantalla, el sonido y la entrada siguen funcionando, porque los
atiende otro núcleo del procesador. Mientras están desactivadas,
`ZXV_SV_FRAMES` no avanza y el gancho no se llama. Para medir cuánto tarda
un trozo de código puedes leer el contador `mcycle`; no lo uses para llevar
el tiempo.

## Programar en ensamblador

Las rutinas del sistema se alcanzan a través de una **tabla de
direcciones** en `0x2000_0000`: la entrada *n* (de 4 bytes cada una) es la
dirección de la función *n*, que sigue la convención de llamada estándar de
RISC-V (argumentos en `a0`–`a7`, resultado en `a0`). Los números son las
constantes `ZXV_API_...` de `zxv.h`, una cabecera que puedes incluir en los
ficheros `.S`. Para ensamblador trae `ZXV_CALL(n)`, que llama a la función
*n* por la tabla (usa `t0` y, como cualquier llamada, pisa `ra` y los
registros temporales):

```asm
#include "zxv.h"

    .section .rodata
msg:
    .asciz "Hola desde ensamblador!\nPulsa una tecla."

    .text
    .globl main
main:
    addi sp, sp, -16
    sw ra, 12(sp)                   # llamamos a otras funciones: guarda ra

    li a0, 7
    ZXV_CALL(ZXV_API_CLS)           # cls(7)
    la a0, msg
    ZXV_CALL(ZXV_API_PRINT_STR)     # print_str(msg)

wait:
    ZXV_CALL(ZXV_API_WAIT_VBLANK)
    ZXV_CALL(ZXV_API_KEY_GET)       # a0 = tecla, o -1
    bltz a0, wait

    li a0, 0                        # main devuelve 0
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

Guárdalo como `hello.S` (con la S mayúscula, para que pase por el
preprocesador de C) y compílalo con las mismas órdenes que un fichero de C,
poniendo `hello.S` en lugar de `hello.c`. Como en C, conserva `s0`–`s11` y
la pila alineada a 16 bytes si quieres volver al BASIC. Por supuesto,
puedes mezclar ficheros de C y de ensamblador en un mismo programa.

En ensamblador, de `zxv.h` valen las direcciones, los números y los bits,
pero no las macros que llevan conversiones de tipo de C (`ZXV_LANG`,
`ZXV_RGB`...): ahí se pone el valor. El ejemplo
[`asmhello`](../../../sdk/examples/asmhello/asmhello.S) es un programa
entero en ensamblador: saluda en el idioma de la máquina (la variable
`LANGUAGE`) y mueve una estrella con el mando (su registro, `JOY0`) o con
los cursores.

Como la tabla está en la RAM, un programa puede cambiar una entrada por una
función suya para interceptar una rutina del sistema, como se hacía con los
ganchos del Spectrum.

## Depurar

### El modo estricto

Ejecuta con `--strict` (u Opciones > Modo estricto en `zxv`). El emulador
avisa, con la dirección de la instrucción, cuando tu programa toca memoria
que no debe, lee datos desalineados, usa instrucciones que el procesador
real no tiene o escribe en la página de vídeo que se está enviando a la
pantalla:

```
[estricto] escritura en la zona reservada del sistema (20071000, PC=20034010)
```

(Los mensajes del emulador salen en el idioma de `--lang`.) Para saber a
qué línea de tu código corresponde esa dirección:

```sh
riscv64-unknown-elf-addr2line -e hello.elf 20034010
```

### Ver lo que devuelve `main`

El BASIC enseña el valor que devuelve `main` cuando no es 0, en el informe
`W Error en el código nativo (N), 0:1`. La orden `MONITOR` del BASIC abre
la consola de pruebas del sistema, que lo enseña siempre: escribir allí
`LOAD hello` ejecuta el programa y después enseña `Programa terminado: 0`.
Es práctico para pruebas rápidas.

### El depurador del emulador

El emulador de escritorio `zxv` tiene un depurador completo (Alt+D):
desensamblado, puntos de ruptura, registros, memoria, las páginas de vídeo
y los chips de sonido. Al abrir un `.zxv`, carga también los símbolos del
`.elf` que haya a su lado, así que ves tus funciones por su nombre. Ver
[El emulador](../emulator.md).

Sin ventana, `zxv-cli --debug` empieza parado en un depurador de consola:
`b DIRECCIÓN` pone un punto de ruptura, `c` sigue, `s` ejecuta una
instrucción, `r` enseña los registros, `d` desensambla y `x` vuelca la
memoria. Todos los programas empiezan en `20034000`, así que `b 20034000` y
`c` paran en su primera instrucción cuando lo cargas con `LOAD`.

### GDB

El emulador puede hacer de servidor GDB. Arráncalo con `--gdb 1234` (o
desde el menú Depurar de `zxv`); la máquina espera parada a que GDB se
conecte:

```sh
zxv-cli --sd mi_tarjeta --gdb 1234 --type 'LOAD "hello"\n'
```

En otra terminal, abre GDB con el `.elf` de tu programa:

```sh
riscv64-unknown-elf-gdb hello.elf -ex "target remote :1234"     # o gdb-multiarch
(gdb) break main
(gdb) continue
(gdb) next
(gdb) print x
```

- Los puntos de ruptura se pueden poner antes de cargar el programa.
- Para ver tus variables paso a paso, compila con `-Og` en vez de `-Os`:
  con `-Os` muchas salen como «optimized out».
- `next` sobre una llamada a una rutina del sistema entra en la ROM, que no
  tiene símbolos; usa `finish` para volver, o pon un punto de ruptura en la
  línea siguiente.- Una instrucción `ebreak` en tu código (`__asm__("ebreak")`) para en el
  depurador. Sin depurador, para el programa como un fallo.

### Dónde se va el tiempo

`--profile perfil.txt` apunta dónde pasa el tiempo el procesador: una línea
por dirección, con cuántas muestras cayeron en ella y, detrás de `<`, la pila
de llamadas de esas muestras. `riscv64-unknown-elf-addr2line -f -e hello.elf
DIRECCIÓN` dice de qué función y de qué línea es. El emulador cuenta los ciclos de
cada instrucción como el procesador de la placa (una división de 32 bits son
19 ciclos; un salto que se toma, 2), lo que cuesta ejecutar la ROM desde
la flash y las esperas de los bancos de la RAM; en la máquina real, alguna llamada de dibujo de la ROM tarda algo
más cuando falla la caché de la flash (hasta un 10 % más). Deja algo de
tiempo libre en cada frame.

.

### Con bancos de código

Las funciones de los [bancos de código](#bancos-de-código-más-código-del-que-cabe-a-la-vez)
de una zona están en las mismas direcciones. El programa apunta cuál está
cargado (en la tabla `_ovly_table`, la de GDB), y las herramientas la leen:

- **GDB**, con el script `sdk/tools/zxvbanks-gdb.py`:

  ```sh
  riscv64-unknown-elf-gdb fases.elf -x sdk/tools/zxvbanks-gdb.py -ex "target remote :1234"
  ```

  `break valle_draw` queda pendiente hasta que se carga el banco `valle`, y
  para solo en él; `bt`, `list`, `print` y `next` van con el banco que está
  cargado, y `bt` pasa por el puente (`__zxvbank_call`) hasta la función que
  llamó. `zxvbanks` dice qué hay en cada zona. Para eso, `zxvbanks.py` deja
  en `fases.bancos/gdb/` los símbolos de la parte residente y los de cada
  banco, y el script los añade y los quita según se cargan (GDB no sabe
  tener dos funciones en la misma dirección, y su `overlay auto` no sabe
  leer la tabla en RISC-V).
  - `step` no entra en una función de un banco (el puente no tiene
    líneas): pon un `break` en ella. `finish` desde ella vuelve a la que la
    llamó.
  - Los puentes se llaman `FUNCIÓN.puente` (`valle_draw.puente`).
  - La extensión de VS Code carga el script sola cuando el programa tiene
    bancos de código.
- **El depurador de `zxv`**, con el `.elf` al lado del `.zxv`: cada
  dirección de una zona lleva el nombre de la función del banco que está
  cargado. Un punto de ruptura en una función de un banco (por su nombre, o
  en el código mientras está cargado) para solo en ese banco.
- **El perfil:** `zxv-cli --profile perfil.txt --symbols fases.elf` apunta en
  cada muestra de un banco cuál era. `zxv` lo hace solo, con el `.elf` que carga al lado
  del `.zxv`.

## Que vaya rápido

Un frame son **2,4 millones de ciclos** (144 MHz entre 60). El emulador
cuenta los ciclos de cada instrucción como el procesador de la placa (un
Hazard3), también lo que cuesta ejecutar la ROM desde la flash y las
esperas de la RAM (abajo), así que lo que mides en él vale para la máquina,
con una excepción: lo que falla la caché de la flash. Por eso algunas llamadas de dibujo de la ROM tardan en la
placa hasta un 10 % más (la mayoría, de un 2 a un 4 %). **Deja un 15 o 20 %
del frame libre**, y si puedes, prueba en la máquina.

### Lo que cuesta cada cosa

En ciclos, medido en la placa y en el emulador con `-Os` (la opción del
SDK), con los operandos en variables: traerlos ya cuesta unos 3 ciclos, que
están incluidos.

| Operación | Ciclos |
|---|---|
| Suma, resta, desplazamiento, `&`, `\|` de 32 bits | 4 (1 la operación) |
| Producto de 32 bits | 4–5 |
| División o resto de 32 bits | 23 (19 la división) |
| `(int64_t)a * b`, con `a` y `b` de 32 bits | 11 (6 con `-O2`) |
| Producto `int64_t` por `int64_t` | 11–12 |
| División de 64 bits (`int64_t / int32_t` o `int64_t / int64_t`) | unos 145 |
| `float`: suma, producto, división, de `int` a `float` | 70, 110, 175, 70 |
| `zxv_sin` / el seno en una tabla de 1.024 | 31 / 3 |
| `zxv_isqrt` / `zxv_atan2` | 44 / 250 (200 con `-O2`) |
| `zxv_plot`, un píxel por la ROM | 75 (en la placa, unos 76) |
| `zxv_gfx_rect` de 1×1 / `zxv_gfx_line` de 8 píxeles | 190 / 310 (en la placa, unos 210 / 320) |
| Un píxel escrito a mano en la página | 1–2 |
| `memset` / `memcpy` de 1 KB (los de `zxvlib.c`) | 520 / 1.300 (si el origen y el destino no van igual de alineados, `memcpy` va de byte en byte: unos 6.900) |
| [`zxv_3d_add`](libraries.md#3d-sencillo-zxv_3dh), con el modelo entero en la vista (medido en el emulador) | Unos 440 por vértice y 880 por cara (también las que dan la espalda; desde la 1.0: antes, 620 y 1.100) |
| `zxv_3d_add`, con el modelo cortado por un borde de la vista | Unos 810 por vértice y 3.850 por cara (antes de la 1.0, 1.000 y 4.400) |
| `zxv_3d_add` con el árbol de caras (`obj2c.py --bsp`) | Unos 340 más por cara, y luego no hay que ordenarlas |
| `zxv_3d_draw`, por cara | Unos 900, más unos 270 por cada fila de la pantalla que ocupa (una de 128 filas, unos 36.000) |

Y por instrucción: un salto que se toma cuesta 2 ciclos (el que cierra un
bucle, 1); usar en la instrucción siguiente lo que se acaba de leer de la
memoria, 2; la memoria (toda la RAM, también la [VRAM
oculta](#la-memoria)) va a la misma velocidad, sin caché. La RAM está
repartida en bancos (cada palabra de 4 bytes, en uno de cuatro): una
lectura o escritura que cae en el banco del que el procesador está leyendo
a la vez el programa espera un ciclo (en una racha, uno de cada dos); si
es una instrucción de 16 bits seguida de otra de 16, casi nunca, porque el
procesador ya tiene leído lo que viene. En código normal se nota poco; en un bucle que lee o escribe una y otra vez
la misma palabra, de un 25 a un 50 % más. El emulador también lo cuenta.

### Lo que más se nota

- **Nada de `float`.** El procesador no tiene unidad de coma flotante: cada
  operación es una función de `libgcc` de 70 a 175 ciclos. Usa coma fija
  (`zxv_fix` y [`zxv_math.h`](libraries.md#cuentas-zxv_mathh)).
- **Divide poco, y en 32 bits.** Una división de 32 bits son 19 ciclos, y
  una de 64, unos 145. En un bucle, calcula el inverso una vez y
  multiplica (en coma fija), o divide por una potencia de 2 con un
  desplazamiento. Si un valor de 64 bits se va a dividir, mira si cabe en
  32 bits desplazándolo antes.
- **Productos de 64 bits a partir de 32:** `(int64_t)a * b`, con `a` y `b`
  de 32 bits, no `(int64_t)a * (int64_t)b` con alguno que no lo sea.
- **Tablas en vez de cálculos por píxel:** el seno de una tabla cuesta 3
  ciclos, y `zxv_sin` 31.
- **En 3D, los vértices y las caras del modelo:** `zxv_3d_add` las mira
  todas, también las que dan la espalda, y un modelo que cruza un borde de
  la vista cuesta hasta tres veces más (hay que recortarlo). A lo lejos,
  un modelo con menos caras; y al dibujar, lo que cuenta es lo alta que sale
  cada cara en la pantalla, no su superficie. Un modelo de 64 vértices y 34
  caras, entero en la vista: unos 59.000 ciclos (un 2,5 % del frame) antes de
  dibujarlo.
- **Muchas figuras pequeñas:** cada llamada al motor gráfico cuesta unos
  150 ciclos además de su trabajo. Para muchos
  puntos o líneas en una página de vídeo, escríbelos en ella con
  [`zxv_page.h`](reference.md#dibujar-en-la-página-zxv_pageh), sin llamar
  a la ROM: un punto, unos 20 ciclos en vez de 100; una línea de 8 píxeles,
  unos 235 en vez de 380.
- **`-Os` o `-O2`.** El SDK compila con `-Os` (el código más pequeño). Lo
  que va en cada frame puede ir bastante más rápido con `-O2` (en la tabla,
  `(int64_t)a * b`, casi el doble; `zxv_atan2`, un 20 %), a cambio de
  ocupar más. Para un fichero, ponle al principio `#pragma GCC optimize("O2")`;
  para todo el programa, `CFLAGS += -O2` en su regla del Makefile. Al
  revés, `#pragma GCC optimize("Os")` en lo que no va en cada frame (los
  menús, la carga) deja más RAM sin perder nada que se note.

### Medir

- **`zxv_time_us()`** antes y después de cada parte del frame, y en
  pantalla con una tecla (una línea de tiempos que se enciende con ella): es lo que
  mejor dice qué parte se come el frame, en el emulador y en la máquina.
- **`ZXV_SV_FRAMES`** (los frames desde que arrancó) frente a las vueltas de
  tu bucle: si avanza más de uno por vuelta, se pierden frames.
- **El perfil del emulador**, para saber qué funciones: ver [Dónde se va
  el tiempo](#dónde-se-va-el-tiempo).

## Distribuir tu programa

Un programa es su fichero `.zxv`, más los ficheros de datos que cargue.
Para dárselo a alguien:

- **Ponlo en la tarjeta SD** (en cualquier carpeta) y cárgalo con
  `LOAD "nombre"`. Si el programa carga más ficheros sin unidad en el
  nombre, déjalos en la misma carpeta y entra antes en ella con `CD`, o
  abre el programa en `zxv`, que lo hace por ti.
- Si en la misma carpeta hay un `nombre.zvb` o un `nombre.tap`, `LOAD "nombre"` carga ese:
  escribe `LOAD "nombre.zxv"` para ir sobre seguro.
- En la versión web, sube los ficheros a su tarjeta (Archivo > La tarjeta
  SD).
- **En una página web solo para él**, que empieza el juego sin pasar por el
  BASIC, para itch.io o tu web: `sdk/tools/mkweb.py` (ver [Publicar tu juego
  en la web](web.md)).

`elf2zxv.py` tiene opciones para la cabecera del `.zxv`:

| Opción | Efecto |
|---|---|
| `--name NOMBRE` | El nombre del programa, hasta 27 caracteres (por defecto, el del fichero) |
| `--mode 1` | Empezar en el modo 1 (512 × 384) en vez del 0 |
| `--stack DIRECCIÓN` | Usar una pila propia que empieza en esa dirección (alineada a 16, por encima del programa). No es lo mismo que `__zxv_stack`, la pila que deja el montón |
| `--screen PANTALLA` | Una pantalla de carga: un PNG o un `.gfx` con una pantalla (de `zxv-gfx` o `png2gfx.py --screen`). Se ve mientras se carga el programa, y en la página web del juego mientras arranca |
| `--bank NOMBRE=FICHERO` | Un banco (ver [Bancos](#bancos-más-datos-de-los-que-caben-a-la-vez)); se puede repetir. Nombres de 1 a 15 caracteres ASCII, sin espacios |
| `--pack` | Comprime cada banco (deflate) si así ocupa menos |
| `@FICHERO` | Los argumentos que lleva `FICHERO`, separados por blancos (entre comillas dobles los que llevan espacios), para órdenes que no caben en una línea; un argumento que empieza por `@` es siempre un fichero. Desde la 1.0 |

Algunos consejos:

- Prueba en el emulador con `--strict`: si no da avisos, el programa
  debería funcionar igual en la máquina real.
- Elige los textos según el idioma de la máquina: `zxv_lang_get()`
  devuelve `ZXV_LANG_EN`, `ZXV_LANG_ES` u otro código de dos letras. Así lo
  hace Estela.
- Guarda el `.elf`: es lo que te permite depurar más tarde un fallo. No hace
  falta para ejecutar el programa.

**La licencia es tuya.** El SDK tiene la licencia MIT
([sdk/LICENSE](../../../sdk/LICENSE)): lo que va dentro de tu programa
(el arranque, la biblioteca de C y las cabeceras) no le impone nada, y lo
puedes distribuir con la licencia que quieras, también cerrada. Basta con
que el aviso de la licencia MIT del SDK vaya con él, por ejemplo en su
documentación.

## Lo que se promete en las 1.x

Desde la 1.0, **un programa hecho para la 1.0 funciona igual en todas las
1.x, y los ficheros que guarda se siguen leyendo**. El detalle está en la
especificación (§11); para quien programa, esto:

- **Lo que no cambia:** el mapa de memoria (la RAM de usuario, de
  `0x2003_4000` a `0x2006_FFFF`), los registros y las variables del sistema,
  los números y lo que hace cada función de la API, con sus errores, y los
  60 Hz con su VBLANK.
- **El SDK:** los nombres de las cabeceras, sus tipos, la forma de sus
  estructuras y lo que significan sus valores. Un programa de la 1.0 se
  compila con el SDK de cualquier 1.x, y un `.zxv` ya compilado no hace
  falta compilarlo otra vez. Una biblioteca de `sdk/lib` no ocupa más
  memoria en una 1.x con los mismos `-D`.
- **Los ficheros:** el `.zxv`, los `.zvb` y `.zvd` del BASIC, los `.gfx`,
  los `.zxm`, los de `zxv_save.h` y los modelos de `zxv_3d.h` de la 1.0 se
  siguen leyendo.
- **Cómo crece una 1.x:** las funciones nuevas toman números nuevos y suben
  la versión menor. Antes de usar una, compara `zxv_api_version()` con la
  versión que la trae (`1 << 16 | menor`) con `>=`, nunca con una igual:
  llamada en una máquina con una ROM anterior, da `ZXV_E_NOSYS`. Lo nuevo de los registros se lee como 0 en una máquina
  anterior, que quiere decir «como antes».
- **Lo que no se promete:** el tiempo (lo que tarda cada cosa: una 1.x puede
  ir más deprisa, así que sincroniza con el VBLANK), lo interno de la ROM y
  lo que la especificación no describe.

