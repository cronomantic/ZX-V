[English](../../en/sdk/assembly.md) · **Español**

# Las llamadas del sistema en ensamblador

Las 59 rutinas que la ROM de ZX-V ofrece a los programas, con el registro en
el que va cada dato. La [referencia](reference.md) las cuenta a fondo, con sus
funciones de C; aquí está lo que necesitas para llamarlas desde un `.S`, y las
preguntas que salen al empezar: dónde está el cursor, cómo se sube la pantalla,
cómo se escribe un número.

Para compilar y ejecutar tu primer programa, empieza por
[Programar en ensamblador](README.md#programar-en-ensamblador).

**Contenido**

- [Cómo se llama a una rutina](#cómo-se-llama-a-una-rutina)
- [Sin las cabeceras del SDK](#sin-las-cabeceras-del-sdk)
- [Las llamadas](#las-llamadas): [sistema y tiempo](#sistema-y-tiempo),
  [pantalla y texto](#pantalla-y-texto), [teclado y mandos](#teclado-y-mandos),
  [sonido](#sonido), [ficheros](#ficheros), [carpetas](#carpetas),
  [reloj e idioma](#reloj-e-idioma),
  [terminar y ejecutar otros](#terminar-y-ejecutar-otros), [dibujo](#dibujo),
  [sprites y mapas](#sprites-y-mapas), [modo 7](#modo-7)
- [Lo que se hace sin llamada](#lo-que-se-hace-sin-llamada)
- [Recetas](#recetas): [escribir en una posición](#escribir-en-una-posición),
  [un número](#escribir-un-número),
  [un cursor y un terminal](#un-cursor-y-un-terminal),
  [subir la pantalla](#subir-la-pantalla),
  [si una tecla está pulsada](#si-una-tecla-está-pulsada),
  [guardar y cargar un fichero](#guardar-y-cargar-un-fichero),
  [dibujar un sprite](#dibujar-un-sprite)

## Cómo se llama a una rutina

Pon los datos en `a0`, `a1`, `a2`... y usa `ZXV_CALL` con el número de la
rutina. El resultado, si lo hay, vuelve en `a0`:

```asm
    li a0, 10                       # columna
    li a1, 5                        # fila
    ZXV_CALL(ZXV_API_TEXT_AT)
```

`ZXV_CALL` y las constantes están en `zxv.h` (`zxv_gfx.h`, que la incluye, trae
además las del motor gráfico). La macro lee la dirección de la rutina en la
tabla de `0x2000_0000` y salta a ella.

**Qué registros se pierden.** Una rutina puede cambiar los de la izquierda
aunque no los use para nada que te interese:

| Se pierden en cada llamada | Se conservan |
|---|---|
| `a0`–`a7`, `t0`–`t6`, `ra` | `s0`–`s11`, `sp`, `gp`, `tp` |

De ahí salen tres reglas:

- Lo que tengas que recordar de una llamada a la siguiente (la columna, un
  contador), en un registro `s` o en la memoria.
- Los datos se ponen otra vez en cada llamada: `a0` y `a1` no siguen valiendo lo
  mismo después.
- Una rutina tuya que llama a otra guarda `ra` en la pila al entrar y lo
  recupera antes de `ret`. Si usa registros `s`, también. La pila se mueve de 16
  en 16 bytes.

**Los errores.** Las llamadas que pueden fallar devuelven en `a0` un número
negativo: basta un `bltz a0, ...`. Cuáles son, en
[Códigos de error](reference.md#códigos-de-error).

**Los textos** van en UTF-8 y acaban en un byte a cero: escríbelos con `.asciz`
y ponlos en `.section .rodata`, no entre el código: un texto de longitud impar
descoloca las instrucciones de detrás, y algunos enlazadores dan un error
(`can't relax section`).

**Las direcciones** de datos de 32 bits tienen que ser múltiplos de 4, y las de
16, de 2. Con un `lw` desalineado, el programa se para: pon `.balign 4` antes de
tus tablas.

## Sin las cabeceras del SDK

Si prefieres no usar `zxv.h`, solo te hace falta la macro. Los números son los
de las tablas de abajo:

```asm
    .macro ZXV_CALL n
    lui  t0, 0x20000                # la tabla, en 0x20000000
    lw   t0, 4*(\n)(t0)             # la dirección de la rutina n
    jalr t0
    .endm

    .text
    .globl _start
_start:
    addi sp, sp, -16
    sw   ra, 12(sp)

    li   a0, 7                      # borra la pantalla en blanco
    ZXV_CALL 6
    li   a0, 12                     # columna 12, fila 10
    li   a1, 10
    ZXV_CALL 54
    la   a0, hola
    ZXV_CALL 9                      # escribe el texto
espera:
    ZXV_CALL 1                      # espera al frame siguiente
    ZXV_CALL 10                     # a0 = tecla, o -1
    bltz a0, espera

    li   a0, 0                      # vuelve al BASIC: todo bien
    lw   ra, 12(sp)
    addi sp, sp, 16
    ret

    .section .rodata
hola:
    .asciz "¡Hola!"
```

**Enlaza con `zxv.ld`** también en este caso. Tu programa empieza en
`0x2003_4000`, y toda la memoria desde ahí es tuya. Si das tú la dirección, con
`-Ttext`, el enlazador puede poner delante hasta 4 KB de cabecera y relleno, y
parece que esa zona no se pueda usar: no está reservada, la ocupa tu propio
fichero. Las órdenes, en
[Programar en ensamblador](README.md#programar-en-ensamblador).

## Las llamadas

En la columna **Entra**, cada registro lleva el nombre que tiene ese dato en la
referencia, a la que lleva el enlace de cada llamada. Una raya en **Devuelve**
quiere decir que `a0` no trae nada útil.

Están en todas las máquinas, menos las marcadas con (0.2), que llegaron con esa
versión de la especificación, y la 55, que llegó con la ROM 0.6.0. Llamar a una
que tu ROM no tenga no hace nada, y devuelve un número negativo.

### Sistema y tiempo

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 0 | [`ZXV_API_VERSION`](reference.md#zxv_api_version) | La versión de la máquina | – | `mayor << 16 \| menor`: `0x10000` es la 1.0 |
| 1 | [`ZXV_API_WAIT_VBLANK`](reference.md#zxv_wait_vblank) | Espera al frame siguiente (60 por segundo) | – | – |
| 2 | [`ZXV_API_SET_FRAME_HOOK`](reference.md#zxv_set_frame_hook) | Pone una rutina tuya que se llama en cada frame | `a0` = `fn`: su dirección; 0 la quita | – |
| 3 | [`ZXV_API_TIME_US`](reference.md#zxv_time_us) | El tiempo en microsegundos | – | El contador, de 32 bits sin signo |

La rutina de la llamada 2 acaba en `ret` y conserva los registros `s`, como
cualquier otra; los demás puede usarlos. Va en una interrupción: que sea breve
y que no use la llamada 1.

### Pantalla y texto

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 4 | [`ZXV_API_SET_MODE`](reference.md#zxv_set_mode) | Cambia de modo y borra la pantalla | `a0` = `mode`: 0 (256 × 192) o 1 (512 × 384) | – |
| 5 | [`ZXV_API_SET_PAGE`](reference.md#zxv_set_page) | Elige la página que se ve | `a0` = `page`: 0 o 1 | – |
| 6 | [`ZXV_API_CLS`](reference.md#zxv_cls) | Borra la página de dibujo y lleva el cursor arriba a la izquierda | `a0` = `color`: 0–15 | – |
| 7 | [`ZXV_API_PLOT`](reference.md#zxv_plot) | Pinta un píxel | `a0` = `x`<br>`a1` = `y`<br>`a2` = `color` | – |
| 8 | [`ZXV_API_PRINT_CHAR`](reference.md#zxv_print_char-zxv_print_str) | Escribe un carácter y avanza el cursor | `a0` = `c`: su código. 10 o 13, fila siguiente; 8, borra el anterior | – |
| 9 | [`ZXV_API_PRINT_STR`](reference.md#zxv_print_char-zxv_print_str) | Escribe un texto | `a0` = `s`: su dirección | – |
| 53 | [`ZXV_API_TEXT_COLORS`](reference.md#zxv_text_colors-zxv_text_at) | Los colores del texto | `a0` = `ink`: la tinta<br>`a1` = `paper`: el papel | – |
| 54 | [`ZXV_API_TEXT_AT`](reference.md#zxv_text_colors-zxv_text_at) | Lleva el cursor a una casilla | `a0` = `col`: 0–31 (0–63 en el modo 1)<br>`a1` = `row`: 0–23 (0–47) | – |

**No hay una llamada que diga dónde está el cursor**, solo la que lo pone: ver
[Un cursor y un terminal](#un-cursor-y-un-terminal).

### Teclado y mandos

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 10 | [`ZXV_API_KEY_GET`](reference.md#zxv_key_get) | La siguiente tecla pulsada; no espera | – | Su código, o −1 si no hay ninguna |
| 11 | [`ZXV_API_JOY_READ`](reference.md#zxv_joy_read) | Los botones de un mando | `a0` = `n`: 0–3 | Un bit por botón, a 1 los pulsados |

Los códigos de las teclas que más se usan:

| Código | Tecla | Código | Tecla |
|---|---|---|---|
| 13 | Enter | `0xF04F` | → |
| 8 | Retroceso | `0xF050` | ← |
| 9 | Tab | `0xF051` | ↓ |
| 27 | Esc | `0xF052` | ↑ |

Las que escriben dan el código de su carácter (`'a'`, `'A'`, `0xF1` la `ñ`). Los
botones del mando: derecha 1, izquierda 2, abajo 4, arriba 8 y fuego 1, 16; los
demás, en [su ficha](reference.md#zxv_joy_read).

### Sonido

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 12 | [`ZXV_API_AY_WRITE`](reference.md#zxv_ay_write) | Escribe en un registro del chip de sonido | `a0` = `reg`: 0–15 el primer AY, 16–31 el segundo<br>`a1` = `val`: 0–255 | – |
| 13 | [`ZXV_API_BEEPER_EVENT`](reference.md#zxv_beeper_event) | Mueve el altavoz | `a0` = `level`: 0 abajo, otro valor arriba | – |
| 51 | [`ZXV_API_AY_EVENT`](reference.md#zxv_ay_event) | Como la 12, a una hora | `a0` = `t_us`: la hora, con el reloj de la llamada 3<br>`a1` = `reg`<br>`a2` = `val` | – |
| 55 | [`ZXV_API_BEEPER_EVENT_AT`](reference.md#zxv_beeper_event_at) | Como la 13, a una hora | `a0` = `t_us`<br>`a1` = `level` | – |

### Ficheros

Los nombres son textos acabados en cero, como `"SD:datos.bin"` o `"datos.bin"`
(en la unidad y la carpeta actuales; ver [Rutas](reference.md#rutas)).

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 14 | [`ZXV_API_FILE_OPEN`](reference.md#zxv_file_open) | Abre un fichero | `a0` = `name`<br>`a1` = `flags`: la suma de leer 1, escribir 2, crear 4, vaciar 8 y añadir 16 | El número del fichero, o un error |
| 15 | [`ZXV_API_FILE_READ`](reference.md#zxv_file_read-zxv_file_write) | Lee | `a0` = `f`: su número<br>`a1` = `buf`: adónde<br>`a2` = `n`: cuántos bytes | Los bytes leídos (0 al final), o un error |
| 16 | [`ZXV_API_FILE_WRITE`](reference.md#zxv_file_read-zxv_file_write) | Escribe | `a0` = `f`<br>`a1` = `buf`: desde dónde<br>`a2` = `n` | Los bytes escritos, o un error |
| 17 | [`ZXV_API_FILE_CLOSE`](reference.md#zxv_file_close) | Cierra | `a0` = `f` | 0, o un error |
| 18 | [`ZXV_API_FILE_LOAD`](reference.md#zxv_file_load) | Carga un fichero entero, sin abrirlo | `a0` = `name`<br>`a1` = `addr`: adónde<br>`a2` = `max`: el sitio que hay | Su tamaño, o un error |
| 21 | [`ZXV_API_FILE_SEEK`](reference.md#zxv_file_seek) | Cambia la posición | `a0` = `f`<br>`a1` = `off`: cuánto, con signo<br>`a2` = `whence`: 0 desde el principio, 1 desde donde está, 2 desde el final | La posición nueva, o un error |
| 22 | [`ZXV_API_FILE_STAT`](reference.md#zxv_file_stat) | Los datos de un fichero o una carpeta | `a0` = `name`<br>`a1` = `e`: 72 bytes tuyos | 0, o un error |
| 23 | [`ZXV_API_FILE_REMOVE`](reference.md#zxv_file_remove-zxv_file_rename) | Borra un fichero o una carpeta vacía | `a0` = `name` | 0, o un error |
| 24 | [`ZXV_API_FILE_RENAME`](reference.md#zxv_file_remove-zxv_file_rename) | Cambia el nombre o mueve | `a0` = `from`<br>`a1` = `to` | 0, o un error |

Los 72 bytes de las llamadas 22 y 29: el nombre, acabado en cero, al principio;
el tamaño, 32 bits en el 64 (`ZXV_DE_SIZE`); y los atributos, 32 bits en el 68
(`ZXV_DE_ATTR`), con el bit 0 a 1 si es una carpeta.

### Carpetas

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 25 | [`ZXV_API_DIR_MAKE`](reference.md#zxv_dir_make) | Crea una carpeta | `a0` = `name` | 0, o un error |
| 26 | [`ZXV_API_DIR_CHANGE`](reference.md#zxv_dir_change) | Cambia la carpeta actual | `a0` = `name` | 0, o un error |
| 27 | [`ZXV_API_DIR_CURRENT`](reference.md#zxv_dir_current) | Dice cuál es la actual | `a0` = `buf`: adónde<br>`a1` = `len`: el sitio que hay; con 256 cabe siempre | La longitud, o un error |
| 28 | [`ZXV_API_DIR_OPEN`](reference.md#zxv_dir_open) | Abre una carpeta para ver lo que tiene | `a0` = `name`: 0, la actual | El número de la carpeta, o un error |
| 29 | [`ZXV_API_DIR_READ`](reference.md#zxv_dir_read) | Lo siguiente que hay en ella | `a0` = `d`: su número<br>`a1` = `e`: 72 bytes tuyos | 1, 0 si no queda nada, o un error |
| 30 | [`ZXV_API_DIR_CLOSE`](reference.md#zxv_dir_close) | Cierra la carpeta | `a0` = `d` | 0, o un error |

### Reloj e idioma

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 48 | [`ZXV_API_CLOCK_GET`](reference.md#zxv_clock_get-zxv_clock_set) | La fecha y la hora | `a0` = `c`: 8 bytes tuyos | 0, o un error si el reloj no está en hora |
| 49 | [`ZXV_API_CLOCK_SET`](reference.md#zxv_clock_get-zxv_clock_set) | Pone el reloj en hora | `a0` = `c`: los 8 bytes | 0, o un error |
| 50 | [`ZXV_API_LANG_SET`](reference.md#zxv_lang_get-zxv_lang_set) | Cambia el idioma de la máquina | `a0` = `lang`: dos letras; `0x7365` es «es» y `0x6E65`, «en» | 0, o un error |

Los 8 bytes: el año (16 bits), el mes, el día, la hora, los minutos, los
segundos y el día de la semana (1, lunes). El idioma se lee sin llamada, en
`0x2000_0720` (32 bits).

### Terminar y ejecutar otros

Lo normal es terminar con `ret`, con 0 en `a0` y los registros `s` y la pila como
al empezar. Estas dos primeras valen desde cualquier sitio, también desde dentro
de una rutina.

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 19 | [`ZXV_API_EXIT_TO_BASIC`](reference.md#zxv_exit_to_basic) | Termina el programa | `a0` = `code`: 0 si todo ha ido bien | No vuelve |
| 20 | [`ZXV_API_REPORT_ERROR`](reference.md#zxv_report_error) | Termina con un mensaje tuyo | `a0` = `code`<br>`a1` = `msg`: el texto | No vuelve |
| 31 | [`ZXV_API_ZXV_EXEC`](reference.md#zxv_exec) | Ejecuta otro programa | `a0` = `name`<br>`a1` = `result`: 4 bytes tuyos, para lo que devuelva | 0, o un error si no se ha podido |

### Dibujo

Las coordenadas son números con signo: lo que cae fuera se recorta.

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 32 | [`ZXV_API_GFX_TARGET`](reference.md#zxv_gfx_target) | Dibuja en un bitmap en vez de en la pantalla | `a0` = `b`: 0, la página de dibujo | – |
| 33 | [`ZXV_API_GFX_DRAW_PAGE`](reference.md#zxv_gfx_draw_page) | Elige la página en la que se dibuja y se escribe | `a0` = `page`: 0 o 1 | – |
| 34 | [`ZXV_API_GFX_CLIP`](reference.md#zxv_gfx_clip) | No pinta fuera de un rectángulo | `a0` = `x0`<br>`a1` = `y0`<br>`a2` = `x1`<br>`a3` = `y1`: la esquina de abajo a la derecha, sin incluirla | – |
| 43 | [`ZXV_API_GFX_LINE`](reference.md#zxv_gfx_line) | Una línea | `a0` = `x0`<br>`a1` = `y0`<br>`a2` = `x1`<br>`a3` = `y1`<br>`a4` = `c`: el color | – |
| 44 | [`ZXV_API_GFX_RECT`](reference.md#zxv_gfx_rect) | Un rectángulo relleno | `a0` = `x`<br>`a1` = `y`<br>`a2` = `w`: el ancho<br>`a3` = `h`: el alto<br>`a4` = `c` | – |
| 45 | [`ZXV_API_GFX_TRI`](reference.md#zxv_gfx_tri) | Un triángulo relleno | `a0` = `p`: 6 números de 16 bits, x e y de cada vértice<br>`a1` = `c` | – |
| 46 | [`ZXV_API_GFX_POLY`](reference.md#zxv_gfx_poly) | Un polígono relleno | `a0` = `p`: los vértices, igual<br>`a1` = `n`: cuántos, 3–64<br>`a2` = `c` | – |
| 47 | [`ZXV_API_GFX_CIRCLE`](reference.md#zxv_gfx_circle) | Un círculo | `a0` = `x`<br>`a1` = `y`<br>`a2` = `r`: el radio<br>`a3` = `c`<br>`a4` = `fill`: 0, solo el borde | – |
| 56 | [`ZXV_API_GFX_PATTERN`](reference.md#zxv_gfx_pattern) (0.2) | Rellena las figuras con una trama | `a0` = `pat`: 8 bytes, uno por fila; 0, color liso<br>`a1` = `paper`: el otro color, o −1 para no pintarlo | – |

### Sprites y mapas

Las estructuras (`zxv_bitmap`, `zxv_tilemap`) van por su dirección; dónde está
cada campo, en [Las estructuras en
ensamblador](reference.md#las-estructuras-en-ensamblador).

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 35 | [`ZXV_API_GFX_BLIT`](reference.md#zxv_gfx_blit) | Copia un trozo de un bitmap: de (`sx`, `sy`), con ancho `w` y alto `h`, a (`x`, `y`) | `a0` = `src`<br>`a1` = `sx`<br>`a2` = `sy`<br>`a3` = `w`<br>`a4` = `h`<br>`a5` = `x`<br>`a6` = `y`<br>`a7` = `flags`: 1 y 2, espejos; 4, sin el color 8 | – |
| 36 | [`ZXV_API_SPR_PREPARE`](reference.md#zxv_spr_prepare) | Prepara un sprite con un trozo de un bitmap: desde (`sx`, `sy`), con ancho `w` y alto `h` | `a0` = `src`<br>`a1` = `sx`<br>`a2` = `sy`<br>`a3` = `w`<br>`a4` = `h`<br>`a5` = `buf`: dónde lo deja; 0, solo dice lo que ocupa | Los bytes que ocupa, o 0 si no se puede |
| 37 | [`ZXV_API_SPR_DRAW`](reference.md#zxv_spr_draw) | Dibuja un sprite | `a0` = `spr`<br>`a1` = `x`<br>`a2` = `y`<br>`a3` = `flags`: espejos<br>`a4` = `colors`: 16 bytes para cambiar los colores, o 0 | – |
| 52 | [`ZXV_API_SPR_DRAW_SCALED`](reference.md#zxv_spr_draw_scaled) | Lo dibuja con otro tamaño | `a0` = `spr`<br>`a1` = `x`<br>`a2` = `y`<br>`a3` = `w`<br>`a4` = `h`<br>`a5` = `flags`<br>`a6` = `colors` | – |
| 38 | [`ZXV_API_SPR_COLLIDE`](reference.md#zxv_spr_collide) | Dice si dos sprites se tocan | `a0` = `a`: uno<br>`a1` = `ax`<br>`a2` = `ay`<br>`a3` = `b`: el otro<br>`a4` = `bx`<br>`a5` = `by` | 1 si se tocan, 0 si no |
| 39 | [`ZXV_API_MAP_DRAW`](reference.md#zxv_map_draw) | Dibuja un trozo de un mapa de tiles: lo que hay desde (`mx`, `my`), en un rectángulo de la pantalla | `a0` = `m`<br>`a1` = `mx`<br>`a2` = `my`<br>`a3` = `x`<br>`a4` = `y`<br>`a5` = `w`<br>`a6` = `h`<br>`a7` = `filter`: 0, todas las celdas | – |
| 40 | [`ZXV_API_MAP_CELL`](reference.md#zxv_map_cell) | Qué celda hay en un punto del mapa | `a0` = `m`<br>`a1` = `px`<br>`a2` = `py` | La celda |

### Modo 7

| N.º | Constante | Qué hace | Entra | Devuelve en `a0` |
|---|---|---|---|---|
| 41 | [`ZXV_API_M7_DRAW`](reference.md#zxv_m7_draw) | Dibuja un plano con una textura | `a0` = `t`: la textura<br>`a1` = `l`: las líneas<br>`a2` = `y`: la primera<br>`a3` = `n`: cuántas | – |
| 42 | [`ZXV_API_M7_CAMERA`](reference.md#zxv_m7_camera) | Calcula las líneas para una cámara | `a0` = `l`: dónde las deja<br>`a1` = `n`<br>`a2` = `c`: la cámara | – |
| 57 | [`ZXV_API_M7_DRAW_MAP`](reference.md#zxv_m7_draw_map) (0.2) | Dibuja un plano con un mapa de tiles | `a0` = `m`<br>`a1` = `l`<br>`a2` = `y`<br>`a3` = `n`<br>`a4` = `out`: el color de fuera, o −1 | – |
| 58 | [`ZXV_API_M7_AFFINE`](reference.md#zxv_m7_affine) (0.2) | Calcula las líneas para girar y ampliar | `a0` = `l`: dónde las deja<br>`a1` = `n`<br>`a2` = `a`: el giro | – |

## Lo que se hace sin llamada

Muchas cosas no tienen rutina porque basta con leer o escribir en una
dirección. Las más útiles:

| Dirección | Constante | Con | Qué es |
|---|---|---|---|
| `0x2000_0402` | `ZXV_V_BORDER` | `sb` | El color del borde |
| `0x2000_0404` | `ZXV_V_SCROLL_X` | `sh` | Qué columna de la página sale a la izquierda |
| `0x2000_0406` | `ZXV_V_SCROLL_Y` | `sh` | Qué línea de la página sale arriba |
| `0x2000_0480` | `ZXV_PALETTES` | `sh` | Los 16 colores, de 16 bits cada uno |
| `0x2000_0510` | `ZXV_I_KEYMAP` | `lbu` | Las teclas que están pulsadas ahora, un bit cada una |
| `0x2000_0540` | `ZXV_I_JOY0` | `lhu` | El mando 1, con los bits de la llamada 11 |
| `0x2000_0548` | `ZXV_I_MOUSE_X` | `lh` | Cuánto se ha movido el ratón; el eje y, en el 54A |
| `0x2000_0700` | `ZXV_SV_FRAMES` | `lw` | Cuántos frames han pasado |
| `0x2000_0720` | `ZXV_SV_LANG` | `lw` | El idioma de la máquina |
| `0x2000_4000` | `ZXV_VRAM0_BASE` | `sw`, `sb` | La página de vídeo 0 |
| `0x2001_C000` | `ZXV_VRAM1_BASE` | `sw`, `sb` | La página de vídeo 1 |

**La memoria de vídeo.** Cada byte son dos píxeles: el de la izquierda, en los 4
bits bajos. No hay atributos: cada píxel tiene su color.

| | Modo 0 | Modo 1 |
|---|---|---|
| Casillas de texto | 32 × 24 | 64 × 48 |
| Bytes por línea de píxeles | 128 | 256 |
| Bytes por fila de texto | 1.024 | 2.048 |
| Final de la página 0 | `0x2000_A000` | `0x2001_C000` |

El píxel (x, y) está en `página + y × bytes por línea + x / 2`. Todos los
registros, en la referencia: [vídeo](reference.md#registros-de-vídeo),
[entrada](reference.md#registros-de-entrada),
[sonido](reference.md#registros-de-sonido) y
[variables del sistema](reference.md#variables-del-sistema).

## Recetas

Son rutinas para copiar en tu programa y llamar con `call`. Usan los nombres de
`zxv.h`; sin las cabeceras, pon los números de las tablas.

### Escribir en una posición

```asm
# Escribe un texto en una casilla: a0 = columna, a1 = fila, a2 = texto.
print_at:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    mv s0, a2                       # a2 se pierde en la llamada
    ZXV_CALL(ZXV_API_TEXT_AT)
    mv a0, s0
    ZXV_CALL(ZXV_API_PRINT_STR)
    lw s0, 8(sp)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

### Escribir un número

No hay una llamada para esto: se sacan las cifras dividiendo entre 10, de la
última a la primera.

```asm
# Escribe en decimal el número de a0, sin signo.
print_num:
    addi sp, sp, -32
    sw ra, 28(sp)
    addi t1, sp, 16                 # las cifras, de atrás adelante
    sb zero, 0(t1)
    li t2, 10
.Lcifra:
    remu t3, a0, t2
    divu a0, a0, t2
    addi t3, t3, '0'
    addi t1, t1, -1
    sb t3, 0(t1)
    bnez a0, .Lcifra
    mv a0, t1
    ZXV_CALL(ZXV_API_PRINT_STR)
    lw ra, 28(sp)
    addi sp, sp, 32
    ret
```

### Un cursor y un terminal

La máquina no dice dónde va a salir el carácter siguiente. Lleva tú la columna y
la fila, y coloca el texto con la llamada 54 antes de cada carácter. Así, además,
puedes dibujar un cursor en esa casilla: un espacio con los colores cambiados.

Este programa entero es un terminal: escribe lo que tecleas en el modo 1, con
cursor, Enter y Retroceso, y sube la pantalla al llegar abajo. Esc vuelve al
BASIC.

```asm
#include "zxv.h"

#define MODE    1
#define COLS    64                  /* en el modo 0: 32 y 24 */
#define ROWS    48

    .text
    .globl _start
_start:
    li a0, MODE
    ZXV_CALL(ZXV_API_SET_MODE)
    li s0, 0                        # s0 = columna
    li s1, 0                        # s1 = fila

.Lotra:
    li a0, 7                        # el cursor: tinta blanca, papel negro
    li a1, 0
    call casilla
.Lespera:
    ZXV_CALL(ZXV_API_WAIT_VBLANK)
    ZXV_CALL(ZXV_API_KEY_GET)
    bltz a0, .Lespera
    mv s2, a0                       # s2 = la tecla
    li a0, 0                        # quita el cursor: negra sobre blanco
    li a1, 7
    call casilla

    li t0, 27
    beq s2, t0, .Lsalir
    li t0, 13
    beq s2, t0, .Lbaja
    li t0, 8
    beq s2, t0, .Lborra
    li t0, ' '
    bltu s2, t0, .Lotra             # otras teclas que no escriben
    li t0, 0xF000
    bgeu s2, t0, .Lotra             # los cursores, F1...

    mv a0, s0
    mv a1, s1
    ZXV_CALL(ZXV_API_TEXT_AT)
    mv a0, s2
    ZXV_CALL(ZXV_API_PRINT_CHAR)
    addi s0, s0, 1
    li t0, COLS
    bne s0, t0, .Lotra              # si la fila está llena, a la siguiente
.Lbaja:
    li s0, 0
    addi s1, s1, 1
    li t0, ROWS
    bne s1, t0, .Lotra
    addi s1, s1, -1                 # era la última: sube la pantalla
    li a0, 0
    mv a1, s1
    ZXV_CALL(ZXV_API_TEXT_AT)
    li a0, 10
    ZXV_CALL(ZXV_API_PRINT_CHAR)
    j .Lotra
.Lborra:
    beqz s0, .Lotra                 # al principio de la fila, nada
    addi s0, s0, -1                 # el cursor tapa la letra
    j .Lotra
.Lsalir:
    li a0, 0
    ZXV_CALL(ZXV_API_EXIT_TO_BASIC)

# Llena la casilla (s0, s1): a0 = tinta, a1 = papel.
casilla:
    addi sp, sp, -16
    sw ra, 12(sp)
    ZXV_CALL(ZXV_API_TEXT_COLORS)
    mv a0, s0
    mv a1, s1
    ZXV_CALL(ZXV_API_TEXT_AT)
    li a0, ' '
    ZXV_CALL(ZXV_API_PRINT_CHAR)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

**La última columna.** Al escribir en ella, el texto no baja todavía: espera al
carácter siguiente, como en el Spectrum. Por eso puedes llenar la pantalla
entera, hasta la última casilla, sin que suba.

> Hasta la 1.3.0, escribir en la última casilla de la pantalla sí la subía. En
> una máquina sin actualizar, este terminal la subiría al llegar ahí el cursor:
> si quieres que valga también en ellas, pon `COLS` a 63.

### Subir la pantalla

Hay tres formas, de la más fácil a la más rápida:

**1. Que lo haga la ROM.** Un salto de línea (el código 10, con la llamada 8) con
el cursor en la última fila sube toda la pantalla y deja la de abajo en blanco,
con el color del papel. Es lo que hace el terminal de arriba.

**2. Moviendo la memoria de vídeo.** Sirve para dejar filas quietas, como una
barra de estado. Los números son los del modo 0; los del modo 1, en la tabla.

```asm
# Sube una fila de texto la pantalla del modo 0 (página 0).
scroll_up:
    li t0, 0x20004000               # la fila 0
    li t1, 0x20004400               # la fila 1
    li t2, 0x2000A000               # el final de la pantalla
.Lcopia:
    lw t3, 0(t1)
    lw t4, 4(t1)
    lw t5, 8(t1)
    lw t6, 12(t1)
    sw t3, 0(t0)
    sw t4, 4(t0)
    sw t5, 8(t0)
    sw t6, 12(t0)
    addi t1, t1, 16
    addi t0, t0, 16
    bltu t1, t2, .Lcopia
    li t3, 0x77777777               # borra la última, en blanco (7)
.Llimpia:
    sw t3, 0(t0)
    addi t0, t0, 4
    bltu t0, t2, .Llimpia
    ret
```

| | Modo 0 | Modo 1 |
|---|---|---|
| La fila 0 | `0x2000_4000` | `0x2000_4000` |
| La fila 1 | `0x2000_4400` | `0x2000_4800` |
| El final | `0x2000_A000` | `0x2001_C000` |
| La fila *n* | `0x2000_4000 + n × 1024` | `0x2000_4000 + n × 2048` |

Para mover solo unas filas, cambia las tres direcciones: la primera, la
siguiente y el final de la última.

**3. Sin copiar nada.** El registro `ZXV_V_SCROLL_Y` dice qué línea de la página
sale arriba. Súmale 8 y la imagen sube una fila. Da la vuelta: la fila que sale
por arriba aparece abajo, así que hay que borrarla.

```asm
# Sube una fila la imagen del modo 0 (página 0) sin mover la memoria.
scroll_hw:
    li t0, ZXV_V_SCROLL_Y
    lhu t1, 0(t0)
    slli t2, t1, 7                  # la fila que sale por arriba:
    li t3, ZXV_VRAM0_BASE           # línea x 128 bytes
    add t2, t2, t3
    addi t1, t1, 8
    li t3, 192
    bltu t1, t3, .Lvale
    li t1, 0                        # detrás de la línea 191, la 0
.Lvale:
    sh t1, 0(t0)
    li t4, 1024                     # bórrala: ahora es la de abajo
    add t4, t4, t2
    li t3, 0x77777777
.Lfila:
    sw t3, 0(t2)
    addi t2, t2, 4
    bltu t2, t4, .Lfila
    ret
```

En el modo 1, 384 en vez de 192, 2048 en vez de 1024 y `slli` de 8. Desde
entonces, la fila *f* de la pantalla es la `(f + scroll / 8) mod 24` para la
llamada 54 (`mod 48` en el modo 1). No la mezcles con la primera forma, que
mueve la página entera.

**Cuándo hacerlo.** Justo después de la llamada 1, el sistema aún está leyendo la
pantalla (hasta 1,5 ms en el modo 0 y 6 ms en el modo 1). Si la mueves entonces,
puede verse un frame a medio mover; al siguiente ya sale bien. Para un juego, usa
[dos páginas](graphics.md#las-páginas-y-el-doble-buffer).

### Si una tecla está pulsada

La llamada 10 da las teclas según se pulsan, que es lo que quieres para escribir.
Para mover algo mientras se mantiene una, mira si está pulsada ahora. Aquí las
teclas van por su código HID, que es la parte de abajo de los códigos de los
cursores: `0x4F` →, `0x50` ←, `0x51` ↓, `0x52` ↑, `0x2C` espacio, de `0x04` (A) a
`0x1D` (Z).

```asm
# a0 = código HID de una tecla. Devuelve en a0 1 si está pulsada, 0 si no.
key_down:
    li t0, ZXV_I_KEYMAP             # 32 bytes, un bit por tecla
    srli t1, a0, 3
    add t0, t0, t1
    lbu t0, 0(t0)
    andi a0, a0, 7
    srl a0, t0, a0
    andi a0, a0, 1
    ret
```

### Guardar y cargar un fichero

Para cargar uno entero basta la llamada 18. Para escribir hay que abrirlo,
escribir y cerrarlo, y mirar si algo ha fallado: puede no haber tarjeta.

```asm
# Guarda a2 bytes desde a1 en el fichero a0 (lo crea, o lo cambia entero).
# Devuelve en a0 los bytes escritos, o un error negativo.
save_file:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    sw s1, 4(sp)
    sw s2, 0(sp)
    mv s0, a1                       # s0 = desde dónde
    mv s1, a2                       # s1 = cuántos
    li a1, ZXV_O_WRITE | ZXV_O_CREATE | ZXV_O_TRUNC
    ZXV_CALL(ZXV_API_FILE_OPEN)
    bltz a0, .Lfin                  # no se ha podido abrir
    mv s2, a0                       # s2 = el número del fichero
    mv a1, s0
    mv a2, s1
    ZXV_CALL(ZXV_API_FILE_WRITE)
    mv s1, a0                       # lo escrito, o el error
    mv a0, s2
    ZXV_CALL(ZXV_API_FILE_CLOSE)
    bltz a0, .Lfin                  # también puede fallar al cerrar
    mv a0, s1
.Lfin:
    lw s2, 0(sp)
    lw s1, 4(sp)
    lw s0, 8(sp)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret

# Carga el fichero a0 en a1, donde caben a2 bytes.
# Devuelve en a0 su tamaño, o un error negativo.
load_file:
    addi sp, sp, -16
    sw ra, 12(sp)
    ZXV_CALL(ZXV_API_FILE_LOAD)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

Si devuelve menos bytes de los que pediste guardar, la tarjeta está llena. Un
fichero abierto sigue abierto hasta que lo cierras: hay sitio para 8.

### Dibujar un sprite

Un sprite se prepara una vez, al empezar, y se dibuja cuantas veces haga falta. En
el dibujo, el color 8 es el transparente. Hay que incluir `zxv_gfx.h`, que en un
`.S` vale desde la 1.4.0.

```asm
    .section .rodata
    .balign 4
bola:                               # 8 x 8: 4 bytes por fila, el píxel
    .word 0x88AAAA88                # de la izquierda en la cifra de la
    .word 0x8AAAAAA8                # derecha; A = rojo vivo, 8 = nada
    .word 0xAAAAFFAA
    .word 0xAAAAFFAA
    .word 0xAAAAAAAA
    .word 0xAAAAAAAA
    .word 0x8AAAAAA8
    .word 0x88AAAA88
bitmap:                             # un zxv_bitmap
    .word bola
    .half 4, 8, 8, 0                # bytes por fila, ancho, alto y un 0

    .bss
    .balign 4
sprite:
    .skip ZXV_SPR_SIZE(8, 8)

    .text
# Prepara el sprite. Una vez, al empezar.
ball_init:
    addi sp, sp, -16
    sw ra, 12(sp)
    la a0, bitmap
    li a1, 0                        # desde la esquina del dibujo
    li a2, 0
    li a3, 8                        # ancho y alto
    li a4, 8
    la a5, sprite
    ZXV_CALL(ZXV_API_SPR_PREPARE)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret

# Lo dibuja en a0 = x, a1 = y.
ball_draw:
    addi sp, sp, -16
    sw ra, 12(sp)
    mv a2, a1
    mv a1, a0
    la a0, sprite
    li a3, 0                        # sin espejos
    li a4, 0                        # con sus colores
    ZXV_CALL(ZXV_API_SPR_DRAW)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

Para moverlo hay que volver a dibujar el fondo en cada frame: el ejemplo
[`asmsprite`](../../../sdk/examples/asmsprite/asmsprite.S) lo hace con un mapa y
doble buffer, y
[Sprites y mapas en ensamblador](README.md#sprites-y-mapas-en-ensamblador)
explica cómo rellenar sus estructuras.
