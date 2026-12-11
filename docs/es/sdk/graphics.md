[English](../../en/sdk/graphics.md) · **Español**

# Gráficos

ZX-V no tiene hardware de sprites ni de tiles. En su lugar, la ROM trae un
**motor gráfico**: rutinas que funcionan en el procesador principal y
dibujan sprites, mapas de tiles, figuras (lisas o con trama) y planos con
textura (suelos y fondos que giran) en la memoria de vídeo, muy deprisa. El hardware de vídeo pone lo que el software no
puede hacer bien: dos páginas de pantalla, scroll por hardware, efectos por
línea y remapeo de colores.

Esta página lo explica todo con programas completos. Cada función se
describe en detalle en la [referencia de la API](reference.md#motor-gráfico).
Para empezar con C en ZX-V, lee antes la [guía del SDK](README.md).

**Contenido**

- [Cómo dibuja el motor](#cómo-dibuja-el-motor)
- [La memoria de vídeo](#la-memoria-de-vídeo)
- [Las páginas y el doble buffer](#las-páginas-y-el-doble-buffer)
- [Dibujar en memoria](#dibujar-en-memoria)
- [Sprites](#sprites)
- [Mapas de tiles](#mapas-de-tiles)
- [Scroll por hardware](#scroll-por-hardware)
- [Efectos por línea y remapeo de colores](#efectos-por-línea-y-remapeo-de-colores)
- [Figuras con trama](#figuras-con-trama)
- [Modo 7](#modo-7)
- [Imágenes desde ficheros PNG: `png2gfx.py`](#imágenes-desde-ficheros-png-png2gfxpy)
- [Rótulos y logotipos con fuentes TrueType: `ttf2gfx.py`](#rótulos-y-logotipos-con-fuentes-truetype-ttf2gfxpy)
- [El editor de gráficos para el PC: `zxv-gfx`](#el-editor-de-gráficos-para-el-pc-zxv-gfx)
- [El editor de gráficos de la máquina: `gfxedit`](#el-editor-de-gráficos-de-la-máquina-gfxedit)
- [¿Cuánto cuesta?](#cuánto-cuesta)

## Cómo dibuja el motor

Incluye `zxv_gfx.h`. Todas las funciones de dibujo dibujan en el **destino
actual**:

- Por defecto, la **página de dibujo**: una de las dos páginas de vídeo,
  que se elige con `zxv_gfx_draw_page(página)`. Al empezar un programa es
  la página 0, la visible.
- O un **bitmap** en memoria, que se elige con `zxv_gfx_target(&bitmap)`.
  `zxv_gfx_target(0)` vuelve a la página de dibujo.

Hay unas reglas que valen para todo:

- Los **colores** van del 0 al 15. En los sprites, los tiles y las copias
  con transparencia, el color 8 (`ZXV_TRANSPARENT`) es **transparente**:
  deja ver lo que había debajo.
- Las **coordenadas** llevan signo y empiezan arriba a la izquierda. Todo
  se **recorta** contra el destino, así que puedes dibujar en parte (o del
  todo) fuera de él sin problema.
- `zxv_gfx_clip(x0, y0, x1, y1)` limita el dibujo a un rectángulo más
  pequeño (sin incluir `x1` ni `y1`). Cambiar el destino con
  `zxv_gfx_target` quita el rectángulo de recorte; cambiar la página de
  dibujo con `zxv_gfx_draw_page` lo conserva.
- **El orden de dibujo es el orden de profundidad**: lo último que dibujas
  queda delante.
- El motor da los mismos píxeles en el emulador y en la máquina real,
  porque es el mismo código.

Las rutinas sencillas `zxv_cls`, `zxv_plot` y las de texto también dibujan
en la página de dibujo, pero no en bitmaps.

## La memoria de vídeo

Cada página es un bloque de memoria normal: la página 0 empieza en
`ZXV_VRAM0_BASE` (`0x2000_4000`) y la 1 en `ZXV_VRAM1_BASE`
(`0x2001_C000`). Los píxeles ocupan **4 bits**, dos por byte, línea tras
línea:

| Modo | Píxeles | Bytes por línea |
|---|---|---|
| 0 | 256 × 192 | 128 |
| 1 | 512 × 384 | 256 |

El píxel (x, y) está en el byte `y × bytes_por_línea + x / 2`: en los 4
bits **bajos** si x es par y en los altos si es impar. Vista en palabras
de 32 bits, cada palabra tiene 8 píxeles seguidos, el píxel x en los bits
4·(x mod 8) a 4·(x mod 8)+3.

```c
#include "zxv_api.h"

/* Pinta el píxel (x, y) de la página 0 en el modo 0: 128 bytes por línea,
 * dos píxeles por byte, el de la izquierda (x par) en los 4 bits bajos. */
static void pset(int x, int y, int c)
{
    volatile uint8_t *p = (volatile uint8_t *)(uintptr_t)ZXV_VRAM0_BASE + y * 128 + x / 2;
    if (x & 1)
        *p = (uint8_t)((*p & 0x0F) | c << 4);
    else
        *p = (uint8_t)((*p & 0xF0) | c);
}

int main(void)
{
    zxv_wait_vblank();                          /* acaba de empezar un frame... */
    while (*(volatile uint32_t *)(uintptr_t)ZXV_SV_SYSFLAGS & ZXV_SYSF_LINK_BUSY)
        ;                                       /* ...espera a que se haya enviado */
    for (int y = 0; y < 192; y++)
        for (int x = 0; x < 256; x++)
            pset(x, y, (x ^ y) & 15);           /* un dibujo con todos los colores */
    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

En el modo 0 solo se ven los primeros 24 KB de cada página de 96 KB; el
resto es memoria libre para tu programa (salvo con los campos de scroll
grandes de [Scroll por hardware](#scroll-por-hardware)).

**Si conoces el Spectrum:** no hay atributos ni tercios: cada píxel tiene
su propio color y las líneas van en orden.

## Las páginas y el doble buffer

Al empezar cada frame (el VBLANK), el sistema toma la **página visible** y
la envía a la pantalla, junto con los registros de vídeo. Esa copia se ve
durante el frame siguiente. Dos consecuencias:

- Escribir en la página que **no** es la visible siempre es seguro.
- Justo después de un VBLANK, mientras el bit `ZXV_SYSF_LINK_BUSY` de
  `ZXV_SV_SYSFLAGS` vale 1, el sistema todavía está leyendo la página
  visible (hasta 1,5 ms en el modo 0 y 6 ms en el modo 1). Si escribes en
  ella entonces, una parte del cambio puede salir en este frame y otra en
  el siguiente. El ejemplo de arriba espera a que el bit se ponga a 0 antes
  de dibujar.

Para animar, lo limpio es el **doble buffer**: dibuja el frame siguiente
en la página oculta, hazla visible y espera al VBLANK.

```c
int visible = 0;
for (;;) {
    int hidden = 1 - visible;
    zxv_gfx_draw_page(hidden);          /* 1. dibuja en la página que nadie ve */
    draw_everything();
    zxv_set_page(hidden);               /* 2. será la visible desde el frame siguiente */
    zxv_wait_vblank();                  /* 3. espera a ese frame */
    visible = hidden;
}
```

El [programa que mueve un sprite](README.md#los-mandos) de la guía es un
ejemplo completo. Antes de volver al BASIC, deja la página 0 visible y como
página de dibujo (`zxv_set_page(0); zxv_gfx_draw_page(0);`).

`zxv_set_page` cambia el registro `ZXV_V_PAGE`. Todos los registros de
vídeo funcionan igual: los escribes cuando quieras y se aplican en el
siguiente VBLANK.

## Dibujar en memoria

Un **bitmap** (`zxv_bitmap`) describe una imagen en memoria, con el mismo
formato que la memoria de vídeo:

```c
typedef struct {
    uint8_t *pix;           /* primer píxel, alineado a 4 bytes */
    uint16_t stride;        /* bytes por línea, múltiplo de 4 */
    uint16_t w, h;          /* tamaño en píxeles */
    uint16_t reserved;
} zxv_bitmap;
```

Puedes hacerlo destino y dibujar en él con todas las funciones del motor, y
luego copiar trozos a la pantalla con `zxv_gfx_blit` o convertirlos en
sprites. Es la forma fácil de hacer gráficos sin ficheros de imagen:
Estela dibuja así sus rocas, minas, explosiones y jefes al arrancar.
Declara los píxeles como un vector de `uint32_t` para que queden
alineados:

```c
static uint32_t pix[32 * 16 / 8];                   /* 32x16 píxeles: 16 bytes por línea */
zxv_bitmap b = { (uint8_t *)pix, 16, 32, 16, 0 };
```

`zxv_gfx_blit(&b, sx, sy, w, h, x, y, opciones)` copia el rectángulo
(sx, sy, w, h) de un bitmap en (x, y) del destino. Las opciones pueden
ponerle espejo (`ZXV_FLIP_H`, `ZXV_FLIP_V`) y saltarse el color 8
(`ZXV_BLIT_TRANSPARENT`).

## Sprites

Un **sprite** es un trozo de un bitmap convertido con `zxv_spr_prepare` en
un formato que se dibuja deprisa, con su máscara de transparencia ya
calculada. Preparas cada sprite una vez y lo dibujas tantas veces como
quieras:

- **Tamaño del buffer:** 8 + h × ⌈w / 8⌉ × 8 bytes, lo que da
  `ZXV_SPR_SIZE(w, h)` (desde la 1.0). `zxv_spr_prepare` con el buffer a
  `NULL` devuelve ese número. Hasta 1024 × 1024 píxeles.
- `zxv_spr_draw(sprite, x, y, opciones, colores)` lo dibuja, con espejo si
  pones `ZXV_FLIP_H` o `ZXV_FLIP_V`. `colores`, si no es `NULL`, es una
  tabla de 16 bytes que lo **recolorea**: el color *c* se dibuja como
  `colores[c]`. Los píxeles transparentes siguen siéndolo.
- `zxv_spr_draw_scaled(sprite, x, y, w, h, opciones, colores)` lo dibuja
  estirado o encogido a w × h píxeles: para lo que se acerca o se aleja.
  Cuesta unas tres veces lo que un sprite normal del tamaño final.
- `zxv_spr_collide(a, ax, ay, b, bx, by)` devuelve 1 si algún píxel
  **opaco** del sprite *a* en (ax, ay) coincide con uno de *b* en (bx, by):
  colisiones píxel a píxel.

```c
#include "zxv_gfx.h"

static uint32_t sheet_pix[32 * 16 / 8];         /* una hoja de 32x16: dos dibujos de 16x16 */
static uint32_t face[ZXV_SPR_SIZE(16, 16) / 4]; /* 8 + h * ceil(w/8) * 8 bytes */
static uint32_t ball[ZXV_SPR_SIZE(16, 16) / 4];

static void make_sheet(void)
{
    zxv_bitmap b = { (uint8_t *)sheet_pix, 16, 32, 16, 0 };    /* 16 bytes por línea = 32 px */
    zxv_gfx_target(&b);
    zxv_gfx_rect(0, 0, 32, 16, ZXV_TRANSPARENT);
    zxv_gfx_circle(7, 7, 7, 6, 1);              /* dibujo 0: una cara mirando a la derecha */
    zxv_gfx_rect(9, 4, 2, 3, 0);
    zxv_gfx_line(8, 11, 12, 10, 2);
    zxv_gfx_circle(23, 7, 6, 10, 1);            /* dibujo 1: una pelota */
    zxv_gfx_target(0);
    zxv_spr_prepare(&b, 0, 0, 16, 16, face);
    zxv_spr_prepare(&b, 16, 0, 16, 16, ball);
}

int main(void)
{
    make_sheet();
    zxv_gfx_rect(0, 0, 256, 192, 1);
    zxv_spr_draw(face, 16, 16, 0, 0);                           /* tal cual */
    zxv_spr_draw(face, 40, 16, ZXV_FLIP_H, 0);                  /* con espejo */
    zxv_spr_draw(face, 64, 16, ZXV_FLIP_V, 0);                  /* boca abajo */

    static const uint8_t green[16] = { 0, 1, 2, 3, 4, 5, 12, 7, 8, 9, 10, 11, 12, 13, 14, 15 };
    zxv_spr_draw(face, 88, 16, 0, green);                       /* el color 6 sale como 12 */

    zxv_spr_draw_scaled(face, 16, 48, 64, 64, 0, 0);            /* cuatro veces mayor */
    zxv_spr_draw_scaled(face, 96, 48, 8, 8, 0, 0);              /* a la mitad */

    /* Colisión píxel a píxel: los rectángulos se solapan en los dos casos,
     * pero solo en el primero se tocan píxeles opacos. */
    int a = zxv_spr_collide(face, 150, 60, ball, 158, 66);
    int b = zxv_spr_collide(face, 150, 100, ball, 163, 113);
    zxv_spr_draw(face, 150, 60, 0, 0);
    zxv_spr_draw(ball, 158, 66, 0, 0);
    zxv_spr_draw(face, 150, 100, 0, 0);
    zxv_spr_draw(ball, 163, 113, 0, 0);
    zxv_gfx_rect(190, 64, 8, 8, a ? 12 : 2);    /* verde = se tocan, rojo = no */
    zxv_gfx_rect(190, 108, 8, 8, b ? 12 : 2);

    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

- Un sprite preparado no depende de su bitmap: puedes reutilizar el bitmap
  para dibujar el siguiente sprite.
- Lleva las posiciones en coma fija (por ejemplo, en 1/16 de píxel) para
  que el movimiento lento sea suave, y desplaza a la derecha al dibujar: lo
  hacen Estela y `graphics`.
- Las colisiones con el escenario se miran mejor con
  [`zxv_map_cell`](#mapas-de-tiles).

## Mapas de tiles

Un **mapa de tiles** (mosaico) construye una escena grande con piezas
cuadradas pequeñas, los **tiles**, de 8 × 8 o 16 × 16 píxeles. El mapa es
una cuadrícula de celdas; cada celda (16 bits) dice qué tile va ahí y
cómo:

| Bits | Significado |
|---|---|
| 0–11 (`ZXV_CELL_TILE`) | Número de tile, de 0 a 4095 |
| 12 (`ZXV_CELL_FLIP_H`) | Espejo horizontal |
| 13 (`ZXV_CELL_FLIP_V`) | Espejo vertical |
| 14 (`ZXV_CELL_TRANSP`) | El color 8 es transparente (si no, el tile es opaco y se dibuja más deprisa) |
| 15 (`ZXV_CELL_PRIO`) | Prioridad: el tile va delante de los sprites |

```c
typedef struct {
    const uint16_t *cells;  /* las celdas, fila a fila */
    uint16_t w, h;          /* tamaño en celdas */
    const uint8_t *tiles;   /* los gráficos de los tiles, seguidos (32 o 128 bytes cada uno) */
    uint8_t size;           /* 8 o 16 */
    uint8_t flags;          /* ZXV_MAP_WRAP: el mapa se repite en las dos direcciones */
} zxv_tilemap;
```

Un tile son simplemente sus píxeles en el formato de la memoria de vídeo,
línea a línea: un tile de 8 × 8 ocupa 32 bytes (4 por línea) y uno de
16 × 16, 128 bytes. Por eso una columna de tiles de 8 × 8 dibujada en un
bitmap de 8 píxeles de ancho (4 bytes por línea) son justo los datos de
tiles que necesita el mapa.

- `zxv_map_draw(mapa, mx, my, x, y, w, h, filtro)` llena el rectángulo
  (x, y, w, h) del destino con el mapa, empezando por el **píxel** (mx, my)
  del mapa. Moviendo mx y my se desplaza la escena, píxel a píxel. Las
  celdas de fuera de un mapa que no se repite no se dibujan.
- `filtro` elige las celdas: `ZXV_MAP_ALL`, `ZXV_MAP_BACK` (sin prioridad)
  o `ZXV_MAP_FRONT` (con prioridad). Un frame con escenario por delante de
  los sprites es: el mapa con `ZXV_MAP_BACK`, los sprites y el mapa con
  `ZXV_MAP_FRONT`.
- `zxv_map_cell(mapa, px, py)` devuelve la celda que hay en el píxel
  (px, py) del mapa: la forma de saber si hay una pared donde quiere ir tu
  personaje.

```c
#include "zxv_gfx.h"

#define MAP_W 64                                /* celdas: 64 x 24 de 8x8 píxeles */
#define MAP_H 24

static uint32_t tile_pix[3 * 8];                /* 3 tiles de 8x8: 32 bytes cada uno */
static uint16_t cells[MAP_W * MAP_H];
static const zxv_tilemap level = { cells, MAP_W, MAP_H, (const uint8_t *)tile_pix, 8, ZXV_MAP_WRAP };

enum { SKY, BRICK, GRASS };

static void make_level(void)
{
    zxv_bitmap b = { (uint8_t *)tile_pix, 4, 8, 3 * 8, 0 };     /* los tiles, uno debajo de otro */
    zxv_gfx_target(&b);
    zxv_gfx_rect(0, 0, 8, 8, 5);                                /* SKY: cian */
    zxv_gfx_rect(0, 8, 8, 8, 2);                                /* BRICK: rojo con argamasa */
    zxv_gfx_line(0, 11, 7, 11, 7);
    zxv_gfx_line(3, 8, 3, 11, 7);
    zxv_gfx_line(7, 12, 7, 15, 7);
    zxv_gfx_rect(0, 16, 8, 8, 4);                               /* GRASS: verde */
    zxv_gfx_line(0, 16, 7, 16, 12);
    zxv_gfx_target(0);

    for (int y = 0; y < MAP_H; y++)
        for (int x = 0; x < MAP_W; x++) {
            uint16_t t = SKY;
            if (y >= 20)
                t = BRICK;
            else if (y == 19)
                t = GRASS;
            else if (y == 12 && (x / 6) % 3 == 0)
                t = BRICK;                                      /* plataformas en el aire */
            cells[y * MAP_W + x] = t;
        }
}

int main(void)
{
    make_level();
    int scroll = 0, visible = 0;
    while (zxv_key_get() < 0) {
        int hidden = 1 - visible;
        zxv_gfx_draw_page(hidden);
        /* La ventana de 256x192 del mapa que empieza en el píxel (scroll, 0). */
        zxv_map_draw(&level, scroll, 0, 0, 0, 256, 192, ZXV_MAP_ALL);
        /* ¿Hay un ladrillo en el centro de la pantalla, en la fila de las plataformas? */
        uint16_t c = zxv_map_cell(&level, scroll + 128, 12 * 8 + 4);
        zxv_gfx_rect(124, 80, 8, 8, (c & ZXV_CELL_TILE) == BRICK ? 15 : 0);
        zxv_set_page(hidden);
        zxv_wait_vblank();
        visible = hidden;
        scroll++;                               /* el mapa se repite: no se acaba nunca */
    }
    zxv_set_page(0);
    zxv_gfx_draw_page(0);
    return 0;
}
```

Redibujar la pantalla entera de tiles en cada frame está bien en el modo 0
(un 13 % del frame si el mapa no cae en tiles enteros). Para
escenas grandes, y en el modo 1, es mejor dejar el scroll al hardware.

## Scroll por hardware

Los registros `ZXV_V_SCROLL_X` y `ZXV_V_SCROLL_Y` (de 16 bits) mueven la
imagen dentro de la página **de forma circular**: lo que sale por un lado
entra por el otro. No cuestan nada: lo hace el hardware de vídeo.

En el modo 0, la página puede ser además **más grande que la pantalla**, y
la pantalla pasa a ser una ventana que mueves sobre ella. El registro
`ZXV_V_VSIZE` elige el tamaño de las dos páginas:

| `ZXV_V_VSIZE` | Página | Bytes por línea | Para |
|---|---|---|---|
| `ZXV_VSIZE_SCREEN` (0) | 256 × 192 | 128 | Lo normal |
| `ZXV_VSIZE_2X2` (1) | 512 × 384 | 256 | Scroll en las dos direcciones |
| `ZXV_VSIZE_WIDE` (2) | 1024 × 192 | 512 | Scroll horizontal |
| `ZXV_VSIZE_TALL` (3) | 256 × 768 | 128 | Scroll vertical |

Con una página grande se usan los 96 KB enteros, y el sistema tarda en
enviarla lo mismo que en el modo 1 (`ZXV_SYSF_LINK_BUSY` dura hasta 6 ms).
Las funciones de dibujo siguen al nuevo tamaño: tras cambiar
`ZXV_V_VSIZE`, la página de dibujo mide 512 × 384, 1024 × 192, etc.

```c
#include "zxv_gfx.h"

#define REG8(a)  (*(volatile uint8_t *)(uintptr_t)(a))
#define REG16(a) (*(volatile uint16_t *)(uintptr_t)(a))

int main(void)
{
    REG8(ZXV_V_VSIZE) = ZXV_VSIZE_2X2;          /* página de 512 x 384 en el modo 0 */
    zxv_gfx_draw_page(0);                       /* el motor sigue al nuevo tamaño */
    zxv_gfx_rect(0, 0, 512, 384, 1);
    for (int i = 0; i < 40; i++)                /* dibuja el campo entero una vez */
        zxv_gfx_circle((i * 97) % 512, (i * 61) % 384, 10 + i % 20, 2 + i % 13, 1);

    int x = 0, y = 0;
    while (zxv_key_get() < 0) {
        zxv_wait_vblank();
        x = (x + 1) % 512;                      /* la ventana da la vuelta al campo */
        y = (y + 1) % 384;
        REG16(ZXV_V_SCROLL_X) = (uint16_t)x;    /* sin redibujar: lo hace el vídeo */
        REG16(ZXV_V_SCROLL_Y) = (uint16_t)y;
    }
    REG16(ZXV_V_SCROLL_X) = 0;
    REG16(ZXV_V_SCROLL_Y) = 0;
    REG8(ZXV_V_VSIZE) = ZXV_VSIZE_SCREEN;
    return 0;
}
```

Para un nivel más largo que la página, usa el truco de las consolas: como
el scroll es circular, dibuja solo la columna de tiles que va a aparecer,
justo fuera de la ventana, y sigue avanzando. El ejemplo
[`scroll`](../../../sdk/examples/scroll/scroll.c) hace exactamente eso en
una página de 1024 × 192: cada columna nueva de 8 × 144 píxeles cuesta
menos del 1 % de un frame.

## Efectos por línea y remapeo de colores

### La tabla por línea

La **tabla por línea** (`ZXV_LINE_TABLE`) deja que cada línea de la imagen
tenga su propio color de borde, su tabla de colores, su scroll horizontal
e incluso que elija qué línea de la página enseña. Con ella se hacen el
parallax (cada franja del escenario se desplaza a su velocidad), las
pantallas partidas, el agua, las carreteras y las rayas del borde, sin
cambiar registros a mitad de frame.

Tiene una entrada de 8 bytes por cada línea del cuadro entero, **borde
incluido**: 240 líneas en el modo 0 (las 24 primeras son el borde de
arriba, así que la línea *y* de la pantalla es la entrada 24 + *y*) y 480
en el modo 1 (48 de borde arriba). En `zxv.h`, `ZXV_FRAME_LINES(modo)` y
`ZXV_BORDER_LINES(modo)`.

| Desplazamiento | Tamaño | Campo | Valor «como siempre» |
|---|---|---|---|
| `ZXV_LT_BORDER` (0) | 8 bits | Color del borde de esta línea | `0xFF` |
| `ZXV_LT_REMAP` (1) | 8 bits | Tabla de colores de esta línea (0–3) | `0xFF` |
| `ZXV_LT_SCROLL_X` (2) | 16 bits | Scroll horizontal de esta línea | `0xFFFF` |
| `ZXV_LT_SRC_LINE` (4) | 16 bits | Línea de la página que se ve aquí | `0xFFFF` |
| 6 | 16 bits | Reservado: escribe 0 | |

La tabla se usa mientras esté a 1 el bit `ZXV_VFLAG_LINETAB` de
`ZXV_V_FLAGS`. Como la página visible, se lee justo después de cada
VBLANK: cámbiala cuando `ZXV_SYSF_LINK_BUSY` se ponga a 0.

### El remapeo de colores

Hay cuatro **tablas de remapeo** de 16 bytes en `ZXV_REMAP_TABLES`. El
registro `ZXV_V_REMAP` elige por cuál pasa la pantalla: un píxel de color
*v* se ve del color `tabla[v]`. La tabla 0 se suele dejar como está (cada
color como él mismo). Cambiar una tabla cambia los colores de toda la
pantalla de golpe, sin tocar la memoria de vídeo: fundidos, destellos,
ciclos de color.

Cada tabla tiene además su **paleta**: los 16 colores RGB565 que se ven para
cada índice, en `ZXV_PALETTE(t)`. Al empezar son los de siempre; cambiar uno
da cualquier color (`ZXV_RGB(r, g, b)`, de 0 a 255 por componente) a todo lo
que está dibujado con él. Con la tabla por línea, cada franja de la pantalla
puede tener sus 16 colores:

```c
volatile uint16_t *pal1 = (volatile uint16_t *)(uintptr_t)ZXV_PALETTE(1);
pal1[2] = ZXV_RGB(255, 128, 0);                 /* el rojo de la tabla 1, naranja */
```

El índice 8 sigue siendo transparente para los sprites y los tiles aunque la
paleta le dé otro color.

Este programa enseña las dos cosas: rayas en el borde con la tabla por
línea, y seis franjas cuyos colores giran a través de la tabla 1:

```c
#include "zxv_gfx.h"

#define REG8(a)  (*(volatile uint8_t *)(uintptr_t)(a))
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))

/* Tras un VBLANK el sistema todavía lee un momento la página visible, la
 * tabla por línea y las de remapeo: espera a que termine. */
static void wait_frame(void)
{
    zxv_wait_vblank();
    while (REG32(ZXV_SV_SYSFLAGS) & ZXV_SYSF_LINK_BUSY)
        ;
}

int main(void)
{
    volatile uint8_t *remap1 = (volatile uint8_t *)(uintptr_t)(ZXV_REMAP_TABLES + 16);
    volatile uint8_t *lines = (volatile uint8_t *)(uintptr_t)ZXV_LINE_TABLE;

    zxv_gfx_rect(0, 0, 256, 192, 0);
    for (int i = 0; i < 6; i++)                 /* seis franjas de los colores 1 a 6 */
        zxv_gfx_rect(0, 40 + i * 16, 256, 16, 1 + i);

    /* Tabla por línea: cada línea del cuadro de 240 (primero 24 de borde)
     * tiene su color de borde; el resto de la entrada es «como siempre». */
    for (int l = 0; l < ZXV_FRAME_LINES(0); l++) {
        volatile uint8_t *e = lines + l * ZXV_LINE_ENTRY_SIZE;
        e[ZXV_LT_BORDER] = (uint8_t)(9 + (l / 8) % 7);     /* rayas brillantes */
        e[ZXV_LT_REMAP] = 0xFF;
        e[ZXV_LT_SCROLL_X] = e[ZXV_LT_SCROLL_X + 1] = 0xFF;
        e[ZXV_LT_SRC_LINE] = e[ZXV_LT_SRC_LINE + 1] = 0xFF;
    }
    REG8(ZXV_V_FLAGS) = ZXV_VFLAG_LINETAB;
    REG8(ZXV_V_REMAP) = 1;                      /* la pantalla pasa por la tabla 1 */

    int frame = 0;
    while (zxv_key_get() < 0) {
        wait_frame();
        if (frame % 8 == 0)                     /* gira los colores 1..6: las franjas se mueven */
            for (int v = 1; v <= 6; v++)
                remap1[v] = (uint8_t)(1 + (v - 1 + frame / 8) % 6);
        frame++;
    }

    wait_frame();                               /* recoge antes de volver */
    REG8(ZXV_V_FLAGS) = 0;
    REG8(ZXV_V_REMAP) = 0;
    for (int v = 0; v < 16; v++)
        remap1[v] = (uint8_t)v;
    return 0;
}
```

El ejemplo [`scroll`](../../../sdk/examples/scroll/scroll.c) usa el campo
de scroll de la tabla por línea para el parallax: las montañas de arriba
van a la mitad de velocidad que el suelo.

## Figuras con trama

Las líneas, los rectángulos, los triángulos, los polígonos y los círculos
pueden dibujarse con una **trama** de dos colores en vez de un color liso,
como en los ordenadores de 8 y 16 bits: un patrón de 8 × 8 píxeles, un
byte por fila, con el bit 7 para el píxel de la izquierda. Después de
`zxv_gfx_pattern(trama, papel)`, las figuras pintan su color donde la trama
tiene un 1 y el `papel` donde tiene un 0. Con `ZXV_CLEAR` como papel, lo
que hay debajo se queda donde la trama tiene un 0: así salen sombras y
cristales «a medias» con solo 16 colores. `zxv_gfx_pattern(0, 0)` vuelve
al color liso.

La trama va **anclada al destino**, no a la figura: dos figuras que se
tocan casan, y una figura que se mueve deja la trama quieta (como una
ventana sobre ella). Rellenar con trama va igual de rápido que con un
color, porque una fila de la trama es justo una palabra de 8 píxeles.

```c
#include "zxv_gfx.h"

static const uint8_t bricks[8] = { 0xFF, 0x80, 0x80, 0x80, 0xFF, 0x08, 0x08, 0x08 };
static const uint8_t half[8] = { 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55, 0xAA, 0x55 };

int main(void)
{
    zxv_gfx_rect(0, 0, 256, 192, 5);            /* el cielo */
    zxv_gfx_pattern(bricks, 2);                 /* argamasa blanca, ladrillos rojos */
    zxv_gfx_rect(32, 96, 192, 96, 15);
    zxv_gfx_pattern(half, ZXV_CLEAR);           /* la sombra: medio negro, medio lo de debajo */
    int16_t shadow[8] = { 32, 96, 224, 96, 224, 112, 64, 140 };
    zxv_gfx_poly(shadow, 4, 0);
    zxv_gfx_pattern(0, 0);                      /* otra vez liso */
    zxv_gfx_circle(200, 40, 16, 14, 1);         /* el sol */
    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

En las líneas y los contornos de los círculos la trama también vale, pero
se ve según dónde cae cada píxel: con el ajedrez, una línea horizontal
sale punteada y una diagonal a 45° de un solo color. El BASIC tiene 11
tramas ya hechas ([`PATTERN`](../basic/reference.md#pattern)); por ejemplo,
la de ladrillos es la `bricks` de arriba y el ajedrez, la `half`.

## Modo 7

El **modo 7** (se llama así por el modo de la SNES que lo hizo famoso)
dibuja un **plano**, una textura o un mapa de tiles, en cada línea con su
propia posición y su paso: girado, ampliado o en perspectiva, como un suelo
visto desde arriba.

- La textura (`zxv_m7tex`) es un cuadrado de 2^`log2size` texels de lado,
  de 2 × 2 (`log2size` 1) a 1024 × 1024 (10), con **un byte por texel**
  (0–15). Como un programa tiene 240 KB de RAM de usuario, en la práctica
  una textura en la RAM llega hasta 256 × 256 (`log2size` 8, 64 KB). Con
  `wrap` = 1 se repite sin fin; con 0, fuera de ella se ve el color `out`.
  Con `ZXV_M7_TRANSPARENT` en `flags`, el color 8 no se dibuja (ni lo de
  fuera si `out` es el 8): se ve lo que había debajo.
- Un **mapa de tiles** también sirve de plano, con `zxv_m7_draw_map`: es
  lo que hacía la SNES (un mapa de 128 × 128 tiles de 8 × 8). Un circuito
  de 1024 × 1024 píxeles es un mapa de 128 × 128 celdas (32 KB) con sus
  tiles, en vez del megabyte que sería como textura. Cada celda lleva sus
  espejos y su 8 transparente, como en `zxv_map_draw`; un mapa que se
  repite se repite también aquí, y lo de fuera de uno que no se repite es
  del color que se dé, o no se dibuja con `ZXV_CLEAR`.
- Cada línea (`zxv_m7line`) lleva la posición en la textura (u, v) de su
  primer píxel y el paso (du, dv) por píxel, en **coma fija** 16.16
  (65536 = un texel).
- `zxv_m7_camera(líneas, n, &cámara)` calcula las líneas de un suelo visto
  desde una cámara: posición, altura, ángulo (0x10000 es una vuelta
  entera), distancia focal y la línea de la pantalla donde está el
  horizonte. Las líneas por encima del horizonte quedan vacías.
- `zxv_m7_affine(líneas, n, &plano)` calcula las líneas de un plano
  **girado y ampliado**, como la matriz de la SNES: el punto (x, y) del
  plano se ve en (cx, cy) de la pantalla, girado en el sentido del reloj y
  ampliado (0x10000 es su tamaño; 0x20000, el doble) en cada eje. Sirve
  para fondos que giran, jefes enormes o un mapa que se acerca.
- `zxv_m7_draw(&textura, líneas, y, n)` dibuja `n` líneas en el destino a
  partir de la línea `y`; `zxv_m7_draw_map(&mapa, líneas, y, n, fuera)`, lo
  mismo con un mapa.

```c
#include "zxv_gfx.h"

static uint8_t texels[64 * 64];                 /* una textura de 64x64, un byte por texel */
static zxv_m7line rows[192];                    /* una transformación por línea de pantalla */

int main(void)
{
    for (int y = 0; y < 64; y++)                /* un tablero de ajedrez */
        for (int x = 0; x < 64; x++)
            texels[y * 64 + x] = ((x / 8) ^ (y / 8)) & 1 ? 12 : 4;
    const zxv_m7tex tex = { texels, 6, 1, 0, 0 };   /* 2^6 = 64, se repite */

    int visible = 0;
    for (int frame = 0; zxv_key_get() < 0; frame++) {
        int hidden = 1 - visible;
        zxv_gfx_draw_page(hidden);
        zxv_gfx_rect(0, 0, 256, 72, 9);         /* el cielo */
        zxv_m7cam cam = {
            .x = frame << 15, .y = 0,           /* coma fija 16.16: avanza por x */
            .height = 16 << 16,
            .angle = frame * 64,                /* 0x10000 es una vuelta entera */
            .focal = 128 << 16,
            .horizon = 64,                      /* línea de la pantalla del horizonte */
        };
        zxv_m7_camera(rows, 192, &cam);         /* las líneas 0..64 quedan vacías */
        zxv_m7_draw(&tex, rows + 72, 72, 120);  /* dibuja las líneas 72..191 */
        zxv_set_page(hidden);
        zxv_wait_vblank();
        visible = hidden;
    }
    zxv_set_page(0);
    zxv_gfx_draw_page(0);
    return 0;
}
```

Para el mismo suelo con un mapa, cambia la textura por el mapa y
`zxv_m7_draw` por `zxv_m7_draw_map(&mapa, rows + 72, 72, 120, ZXV_CLEAR)`.
Y para girar un fondo alrededor del centro de la pantalla:

```c
zxv_m7aff a = { .x = 32 << 16, .y = 32 << 16,  /* el centro de la textura de 64x64 */
                .angle = frame * 256, .zoom_x = 0x20000, .zoom_y = 0x20000,
                .cx = 128, .cy = 96 };
zxv_m7_affine(rows, 192, &a);
zxv_m7_draw(&tex, rows, 0, 192);
```

El modo 7 con una textura cuesta unas 15 instrucciones por píxel: la
pantalla entera en el modo 0 es casi un tercio del frame, y en el modo 1 no
cabe en un frame, así que dibuja solo el suelo. Con un mapa cuesta más,
unos 33 ciclos por píxel en la placa (algo menos con tiles de 16 × 16, que
cambian menos de celda): un suelo de 120 líneas en el modo 0 se lleva unos
dos quintos del frame, y la pantalla entera girando (algo más cara que el
suelo), unas tres cuartas partes: cabe a 60 frames por segundo si el resto
del juego es ligero. El ejemplo
[`graphics`](../../../sdk/examples/graphics/graphics.c) pone objetos sobre
el suelo con sprites escalados, proyectados con la misma cámara.

## Imágenes desde ficheros PNG: `png2gfx.py`

Dibujar todo con código va bien para las figuras, pero para el pixel art
de verdad querrás un programa de dibujo. `sdk/tools/png2gfx.py` convierte
imágenes PNG en un **fichero `.gfx`**: sprites, tiles, niveles enteros
(cortados en tiles, aprovechando los repetidos) y texturas del modo 7. Es
el formato que carga el BASIC con `LOAD "nombre" GRAPHICS`, y tu programa
en C también puede leerlo. Solo necesita Python 3.

```sh
python3 sdk/tools/png2gfx.py art.gfx --sprites 0 sheet.png 16,16 --level 0 8 level.png --wrap 0
python3 sdk/tools/png2gfx.py --list art.gfx
```

La primera línea corta `sheet.png` en sprites de 16 × 16 numerados desde
el 0, y convierte `level.png` en el mapa 0 de tiles de 8 × 8, que se
repite. La segunda enseña lo que hay en el fichero: `sprite 0: 16 x 16`,
`tiles de 8 x 8: 4`, `mapa 0: 8 x 4 celdas...`. Habla en español si tu
sistema está en español, y si no, en inglés.

| Orden | Efecto |
|---|---|
| `--sprite N IMAGEN [X,Y,AN,AL]` | El sprite N es la imagen, o ese rectángulo de ella |
| `--sprites N IMAGEN AN,AL` | Una hoja de sprites: los sprites N, N+1... de AN × AL, fila a fila |
| `--tiles S N IMAGEN [X,Y,AN,AL]` | La imagen (o el rectángulo) cortada en tiles de S × S (8 o 16), numerados desde N |
| `--level M S IMAGEN` | Un nivel entero: se corta en tiles de S × S aprovechando los repetidos (con `--flip`, también los espejados); el mapa M queda con su distribución. Las celdas de los tiles con píxeles transparentes llevan el bit de transparencia |
| `--map M S FICHERO.csv` | El mapa M a partir de un CSV con el valor de cada celda |
| `--texture N IMAGEN [C]` | La textura N (un cuadrado de lado potencia de 2, de 2 a 256); se repite o, con C, fuera es del color C |
| `--wrap M` | El mapa M se repite |
| `--transparent N` | Lo transparente del PNG de la textura N no se dibuja (el color 8; si su color de fuera es el 8, tampoco lo de fuera). Sin esto, lo transparente de una textura queda negro |
| `--screen N IMAGEN [B]` | La pantalla N (como las de `SAVE "x" SCREEN$` y las pantallas de carga): de 256 × 192 (modo 0) o 512 × 384 (modo 1), o el cuadro entero (320 × 240 o 640 × 480) con el borde del color de su esquina; B, el color del borde. Con colores que no son los de siempre (16 como mucho), lleva su paleta |
| `--flip` | `--level` aprovecha también los tiles espejados |
| `--key RRGGBB` | Ese color es transparente (además de los píxeles con alfa menor que 128) |

Cada píxel toma el color de ZX-V más cercano, con un aviso si no era
exacto. Dibuja con los 15 colores exactos: cada componente a 00, D7 o FF
(por ejemplo, `D70000` es el rojo y `FF0000` el rojo brillante). Las
pantallas conservan sus colores: con colores que no son los de siempre (16
como mucho), la pantalla lleva su paleta.

### Leer un fichero `.gfx` en C

Un fichero `.gfx` empieza con las 4 letras `ZXVG`, un byte de versión (1),
un byte a cero y el número de objetos (16 bits). Cada objeto tiene una
cabecera de 8 bytes (tipo, 0, número en 16 bits y longitud de sus datos en
32 bits) seguida de sus datos:

| Tipo | Objeto | Datos |
|---|---|---|
| 1 | Sprite | ancho y alto (16 bits cada uno), y sus píxeles: ⌈ancho / 2⌉ bytes por línea |
| 2 | Tiles de S × S (S es el número del objeto) | cuántos (16 bits), 0 (16 bits) y los tiles (32 o 128 bytes cada uno) |
| 3 | Mapa | ancho y alto (16 bits cada uno), lado del tile y repetición (bytes), 0 (16 bits) y las celdas (16 bits cada una) |
| 4 | Textura | log2 del lado, repetición, color de fuera, marcas (bit 0: el 8 es transparente) (bytes) y los texels (un byte cada uno) |
| 5 | Pantalla | modo (0 o 1), color del borde, marcas (bit 0: lleva paleta) y 0 (bytes); si lleva paleta, sus 16 colores RGB565 (32 bytes); y los píxeles de la página, como en la VRAM (24.576 bytes en modo 0, 98.304 en modo 1) |

Todos los números van con el byte bajo primero. Para leerlos, el SDK trae
una pequeña biblioteca, **`zxv_gfxfile.h`** (con `gfxfile.c`). El fichero
puede estar donde sea: leído de la tarjeta con `zxv_file_load` o dentro del
programa. Como los objetos de dentro del fichero no van alineados, cada
función copia el suyo en un buffer del programa, alineado como lo quiere el
motor, y devuelve los bytes que necesita ese buffer (0 si el objeto no está;
con el buffer a `NULL`, solo lo dice):

| Función | Lo que hace |
|---|---|
| `zxv_gfxfile_open(&f, datos, tamaño)` | 1 si es un `.gfx` bien formado (mira todos los objetos); deja `f` listo |
| `zxv_gfxfile_sprite(&f, n, &bitmap, buf, sitio)` | El sprite `n` como bitmap, para `zxv_spr_prepare`, `zxv_gfx_blit` o `zxv_gfx_target` |
| `zxv_gfxfile_tiles(&f, lado, buf, sitio, &cuántos)` | Los tiles de 8 o de 16 |
| `zxv_gfxfile_map(&f, n, &mapa, tiles, buf, sitio)` | El mapa `n`: sus celdas en `buf` y, en el `zxv_tilemap`, los tiles que se le den |
| `zxv_gfxfile_texture(&f, n, &textura, buf, sitio)` | La textura `n` de modo 7 |
| `zxv_gfxfile_screen(&f, n, &modo, &borde, buf, sitio)` | La pantalla `n`: sus píxeles en `buf`, como una página de la VRAM (por ejemplo, la que no se ve, para cambiar de página en el VBLANK) |
| `zxv_gfxfile_screen_palette(&f, n, pal)` | Los 16 colores RGB565 con que se veía la pantalla `n`, para ponerlos en una paleta (`ZXV_PALETTE(t)`): 1 si los lleva; si no, 0 y los de siempre |
| `zxv_gfxfile_find(&f, clase, n, &longitud)` | Los datos de un objeto tal cual están en el fichero (`clase`: `ZXV_GFXFILE_SPRITE` 1, `ZXV_GFXFILE_TILES` 2, `ZXV_GFXFILE_MAP` 3, `ZXV_GFXFILE_TEXTURE` 4, `ZXV_GFXFILE_SCREEN` 5) |

Este programa carga `art.gfx` de la carpeta actual, prepara los dos sprites
y el mapa (con tiles de 8), y los desplaza:

```c
#include "zxv_gfxfile.h"

static uint8_t file[16 * 1024];                 /* el fichero .gfx entero */
static uint32_t pix[4096];                      /* un sprite, alineado, para prepararlo */
static uint32_t face[1024], ball[1024];         /* los sprites preparados */
static uint32_t tiles[64 * 32 / 4];             /* hasta 64 tiles de 8x8 */
static uint16_t cells[1024];

/* El sprite num del fichero, preparado en out. */
static int load_sprite(const zxv_gfxfile *f, int num, void *out, uint32_t room)
{
    zxv_bitmap b;
    uint32_t n = zxv_gfxfile_sprite(f, num, &b, pix, sizeof(pix));
    if (!n || n > sizeof(pix) || zxv_spr_prepare(&b, 0, 0, b.w, b.h, NULL) > room)
        return 0;
    zxv_spr_prepare(&b, 0, 0, b.w, b.h, out);
    return 1;
}

int main(void)
{
    zxv_gfxfile f;
    zxv_tilemap level;
    int n = zxv_file_load("art.gfx", file, sizeof(file));     /* si cabe en 'file' */
    if (n < 0 || !zxv_gfxfile_open(&f, file, (uint32_t)n) ||
        !load_sprite(&f, 0, face, sizeof(face)) || !load_sprite(&f, 1, ball, sizeof(ball)))
        zxv_report_error(0, "No se puede cargar art.gfx");  /* vuelve al BASIC con este informe */
    uint32_t t = zxv_gfxfile_tiles(&f, 8, tiles, sizeof(tiles), NULL);
    uint32_t c = zxv_gfxfile_map(&f, 0, &level, tiles, cells, sizeof(cells));
    if (!t || t > sizeof(tiles) || !c || c > sizeof(cells))
        zxv_report_error(0, "El mapa de art.gfx no cabe");
    int visible = 0;
    for (int frame = 0; zxv_key_get() < 0; frame++) {
        int hidden = 1 - visible;
        zxv_gfx_draw_page(hidden);
        zxv_map_draw(&level, frame, 0, 0, 0, 256, 192, ZXV_MAP_ALL);
        zxv_spr_draw(face, 60, 120, 0, NULL);
        zxv_spr_draw(ball, 100 + frame % 100, 60, 0, NULL);
        zxv_set_page(hidden);
        zxv_wait_vblank();
        visible = hidden;
    }
    zxv_set_page(0);
    zxv_gfx_draw_page(0);
    return 0;
}
```

Para compilarlo, añade `$(SDK)/gfxfile.c` a los ficheros del programa (en
el Makefile de arriba, `SOURCES := hello.c $(SDK)/gfxfile.c`), y pon
`art.gfx` en la misma carpeta de la tarjeta SD que el programa. Los juegos
[Route 128](../../../sdk/examples/route128/art.c) y
[Estela](../../../sdk/examples/estela/draw.c) de los ejemplos leen así sus
gráficos: llevan su `.gfx` dentro del programa y, si en la tarjeta hay
otro, usan ese.

## Rótulos y logotipos con fuentes TrueType: `ttf2gfx.py`

Un título escrito con la letra de la ROM ampliada queda impersonal.
`sdk/tools/ttf2gfx.py` (desde la 1.0) dibuja un texto con una **fuente
TrueType u OpenType** (`.ttf`, `.otf`) en el PC, con relleno en degradado,
contorno, sombra y brillo, y lo guarda listo para ZX-V: **en C** (un
`zxv_bitmap` para [`zxv_gfx_blit`](reference.md#zxv_gfx_blit), sin cargar
nada), **como sprite de un `.gfx`** (para el BASIC y para
`zxv_gfxfile.h`) o **en PNG** (para verlo o retocarlo en `zxv-gfx`).
Necesita Python 3 con **Pillow** (`pip install pillow`, o `python3-pil`),
que trae la FreeType.

```sh
python3 sdk/tools/ttf2gfx.py "THE KEEP" CinzelDecorative-Black.ttf --height 32 --max-width 210 \
        --bands 15,14,14,6,6,2 --shadow 2,2,2 --c logo.c title_logo
```

Eso escribe `logo.c` y `logo.h` con el bitmap `title_logo` (y
`TITLE_LOGO_W`, `TITLE_LOGO_H`), y dice lo que mide y los colores que usa.
En el juego se dibuja así:

```c
#include "logo.h"

zxv_gfx_blit(&title_logo, 0, 0, TITLE_LOGO_W, TITLE_LOGO_H,
             (256 - TITLE_LOGO_W) / 2, 12, ZXV_BLIT_TRANSPARENT);
```

| Opción | Qué hace |
|---|---|
| `--c FICHERO.c NOMBRE` | Escribe `FICHERO.c` y `FICHERO.h`: el `zxv_bitmap` `NOMBRE` (y, con `--own`, su paleta `NOMBRE_pal`). La cabecera de los dos dice la orden que los hizo |
| `--gfx FICHERO.gfx N` | Un `.gfx` con el logotipo como sprite N (de 0 a 255) |
| `--png FICHERO.png` | El logotipo en PNG, con sus colores exactos y lo transparente transparente |
| `--height N` | La altura de las mayúsculas (la de la H), en píxeles (24) |
| `--max-width N`, `--max-height N` | Si no cabe, se hace más pequeño hasta que quepa |
| `--spacing N` | N píxeles más entre las letras (puede ser negativo) |
| `--weight N` | El grosor de una fuente variable (100 a 900...) |

Hace falta al menos una salida. Los colores van de una de estas dos
maneras, según la paleta que tenga la pantalla donde va el logotipo:

**Con los 15 colores de siempre** (sin `--own`): los colores son los
números del BASIC (el 8, el transparente, no vale). Los bordes son nítidos:
un píxel se pinta si la letra cubre al menos `--threshold` de 255 (110).

| Opción | Qué hace |
|---|---|
| `--bands C,C,...` | El relleno, en bandas iguales de arriba abajo (`15`) |
| `--outline C[,AN]` | Un contorno de AN píxeles (1) del color C |
| `--shadow C[,DX,DY]` | Una sombra del color C, desplazada DX, DY (1, 1) |
| `--highlight C` | Un brillo de 1 píxel del color C en el borde de arriba de cada trazo |
| `--threshold N` | De 1 a 255: lo que tiene que cubrir la letra un píxel para pintarlo. Más bajo, los trazos finos no se pierden |

**Con paleta propia** (`--own N`): hasta 15 colores de los 65.536, para
una [tabla de color](#la-tabla-por-línea) que usen solo las líneas del
logotipo. El degradado es suave y los bordes se funden con el fondo. La
paleta es el fondo (el 0), el contorno, la sombra y, con lo que queda, el
degradado en pasos iguales; el 8 queda transparente. En C va también
`NOMBRE_pal`, los 16 colores RGB565 para `ZXV_PALETTE(t)`.

| Opción | Qué hace |
|---|---|
| `--own N` | Una paleta de N colores (de 2 a 15) |
| `--gradient RRGGBB,RRGGBB,...` | El relleno, de arriba abajo (hace falta con `--own`) |
| `--outline RRGGBB[,AN]`, `--shadow RRGGBB[,DX,DY]` | Como arriba, con un color RGB |
| `--background RRGGBB` | El color sobre el que va el logotipo, con el que se funden los bordes (`000000`) |

Da un error claro con un color o un número que no vale, con opciones que no
van juntas (`--bands` con `--own`, `--gradient` sin él), sin salida, con un
nombre de C que no lo es o si el texto no cabe ni a 4 píxeles de alto.

**Los juegos de ejemplo.** Estela, The Keep, The Mine, Route 128, Street
Justice y Umbra dibujan así su título: la fuente de cada uno, con su
licencia, está en `sdk/examples/NOMBRE/logo/`, y el `logo.c` ya hecho, al
lado. Las órdenes están en el objetivo `logos` de `sdk/Makefile`: compilar
los ejemplos no necesita Pillow, y `make logos` los rehace. Umbra usa la
paleta propia: su franja de título va con la tabla 3, mientras la vista en
3D sigue con las suyas.

**La licencia de la fuente.** Las de [Google Fonts](https://fonts.google.com)
son casi todas OFL o Apache 2.0: se pueden usar en un juego, también en uno
que vendas. Guarda la licencia junto a la fuente si la repartes con tu
código. Que se pueda dibujar con una fuente no quiere decir que se pueda
repartir: mira la licencia de cada una.

## El editor de gráficos para el PC: `zxv-gfx`

Para dibujar en el PC, los paquetes del emulador traen **`zxv-gfx`**, un
editor de los mismos ficheros `.gfx` para Windows y Linux (en la AppImage,
`./ZX-V-*.AppImage zxv-gfx`). Es software libre con la licencia MIT: su
código está en [`sdk/tools/gfx`](../../../sdk/tools/gfx), y se compila solo
con Qt 6 (`cmake -S sdk/tools/gfx -B build-gfx`). Habla español o inglés,
el del sistema (o el que se le pida: `zxv-gfx --lang en`).

![zxv-gfx con el nivel del juego de plataformas de los ejemplos](../../images/sdk-gfx-editor-es.png)

- **Una pestaña por clase de objeto** (sprites, tiles de 8 y de 16, mapas,
  texturas y pantallas) y, a la izquierda, sus miniaturas; doble clic en un hueco vacío
  lo crea. A la derecha, la paleta, las propiedades (el tamaño, la
  repetición, el color de fuera, si el 8 de una textura es transparente…) y una vista previa: los sprites animados
  con los siguientes, los tiles repetidos 3 × 3 para ver si casan, y las
  texturas también como suelo del modo 7 (Ver > La textura en el modo 7).
- **Para dibujar:** lápiz, línea, caja, elipse (vacías o llenas), rellenar,
  coger un color y seleccionar. Lo seleccionado se mueve arrastrándolo, se
  espeja, se gira y se desplaza; Enter lo deja y Esc lo devuelve a su sitio.
  El botón izquierdo pinta con un color y el derecho con otro (X los cambia).
- **Los mapas** se pintan con el tile elegido en el panel *Tiles para pintar*
  y sus atributos (los dos espejos, transparente y delante); el botón
  derecho pone el 0. Doble clic en un tile del panel lo abre para editarlo.
- **Las pantallas** pueden tener sus propios colores: doble clic en un color
  de la paleta lo cambia por cualquier otro, y la pantalla pasa a llevar su
  paleta.
- **Copiar y pegar** con el portapapeles del sistema: lo copiado se pega en
  otros programas como imagen, y una imagen de otro programa se pega con los
  colores de ZX-V (el más cercano a cada píxel).
- **Importar una imagen** (Archivo > Importar, o arrastrándola a la ventana):
  un sprite, una hoja de sprites, tiles, un nivel entero (los tiles,
  aprovechando los repetidos y, si se quiere, los espejados, y el mapa), una
  textura o una pantalla. Da lo mismo que `png2gfx.py` con las mismas
  órdenes.
  **Exportar como PNG** guarda el objeto, el juego de tiles o el mapa
  dibujado.
- **Deshacer y rehacer** sin límite, zoom con Ctrl y la rueda, y el botón
  central para arrastrar la vista. La barra de estado dice lo que ocuparía
  todo en la máquina.

## El editor de gráficos de la máquina: `gfxedit`

Sin salir de la máquina: `LOAD "ROM:gfxedit"` (o el `gfxedit.zxv` de
`sdk/build`) abre un editor de los mismos ficheros `.gfx`, que se usa con
el ratón. Arriba hay una pestaña por cada clase de gráfico:

| Pestaña | Qué edita |
|---|---|
| Sprites | Los 256 sprites, de 1 × 1 a 1024 × 1024 píxeles (el color 8 es el transparente) |
| Tiles 8, Tiles 16 | Los dos juegos de tiles: el tile ampliado, el mismo repetido 3 × 3 para ver si casa con sus vecinos y debajo todo el juego, para elegir |
| Mapas | Los 16 mapas: se pintan con el tile elegido y sus atributos (los dos espejos, el 8 transparente y delante), como con `MAP POKE` |
| Texturas | Las 4 texturas del modo 7: su lado, si se repiten y el color de fuera (si el 8 es transparente se cambia en `zxv-gfx`; aquí se conserva) |

Las pantallas (las de `SAVE "x" SCREEN$` y las pantallas de carga) no se
editan aquí, sino en `zxv-gfx`: al cargar un fichero se las salta, y al
grabarlo no las lleva.

- **Para dibujar:** lápiz, línea, caja, caja llena, rellenar y coger un
  color de la imagen. El botón izquierdo pinta con un color de la paleta y
  el derecho, con otro.
- **Con la imagen entera:** los espejos, girarla, moverla (lo que sale por
  un lado entra por el otro), vaciarla, copiarla y pegarla.
- **Los sprites se animan:** el panel enseña el sprite y los siguientes,
  uno tras otro, para ver una animación hecha con sprites seguidos.
- **Deshacer** con U (o Ctrl+Z); el zoom, con la rueda o con + y -;
  RePág y AvPág, el objeto anterior y el siguiente; Tab, la pestaña
  siguiente.
- **Cargar** y **Grabar** usan la tarjeta. Si se arranca desde `ROM:`, graba
  en `SD:`.

Caben unos 112 KB de gráficos a la vez. Su código está en
[`sdk/examples/gfxedit`](../../../sdk/examples/gfxedit): `store.c` lee y
escribe los `.gfx` y tu programa puede usarlo tal cual.

## ¿Cuánto cuesta?

A 60 frames por segundo el procesador tiene unos **2,4 millones de ciclos
por frame**. Estas cifras se midieron en la máquina real (`pico/bench`):

| Operación | Modo 0 (256 × 192) | Modo 1 (512 × 384) |
|---|---|---|
| Borrar la página | 1,2 % de un frame | 2,7 % |
| Pantalla entera de tiles de 8 × 8, alineada | 3,9 % | 11,7 % |
| Pantalla entera de tiles de 8 × 8, desplazada cualquier número de píxeles | 13,1 % | 48 % |
| Pantalla entera de tiles de 16 × 16, alineada | 2,2 % | 6,4 % |
| 100 sprites de 16 × 16 | 6,1 % | 5,6 % |
| 100 sprites de 16 × 16 escalados a 32 × 32 | 63 % | 62 % |
| 100 sprites de 16 × 16 escalados a 12 × 12 | 28 % | 27 % |
| Modo 7, pantalla entera | 31 % | 121 % |
| Modo 7 con un mapa de tiles de 8 × 8, pantalla entera | 68 % | 256 % |
| 100 triángulos de unos 470 píxeles | 29 % | 28 % |
| 100 líneas al azar | 14 % | 25 % |

- Con el [scroll por hardware](#scroll-por-hardware) el escenario no se
  redibuja: una columna nueva de 8 × 144 píxeles cuesta el 0,8 % en el modo
  0. En el modo 1 es casi obligatorio.
- Los tiles opacos (sin el bit de transparencia) se dibujan más deprisa que
  los transparentes.
- Los sprites escalados son para unos pocos objetos que se acercan, no
  para todos.
