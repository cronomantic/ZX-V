[English](README.md) · **Español**

# Alicia a través del espejo

Una aventura de texto con dibujos de **José Luis Cebrián Pagüe** (2025),
escrita en Sinclair BASIC para el Spectrum 128K y presentada al concurso de
BASIC 2025 de Bytemaniacos. Está basada en el libro de Lewis Carroll *A
través del espejo y lo que Alicia encontró allí* (1871) y es una «secuela
espiritual» de *Alicia* (Luis Enrique de Juan, *Microhobby Cassette*, 1985).
El autor la publicó con licencia MIT ([LICENSE](LICENSE)) y dio permiso para
traerla a ZX-V. Este es su port al BASIC de ZX-V: los mismos textos, puzles,
dibujos, fuente y sonidos.

| Fichero | Contenido |
|---|---|
| `alicia.bas` | El juego, en texto con números de línea |
| `alicia.gfx` | La pantalla de carga |
| `alicia01.gfx` a `alicia19.gfx` | Los dibujos de las localidades, uno por fichero |
| `mkalicia.py` | Saca los dibujos, la fuente y un listado legible del TAP original |
| `original/alicia.tap`, `original/instrucciones.pdf` | El juego original y su manual, tal como los publicó el autor: la referencia del port. No van en los paquetes ni en el disco ROM |
| `LICENSE` | La licencia MIT, con el aviso de copyright del autor |

## Probarlo

Copia `alicia.bas` y los `.gfx` en la misma carpeta de la tarjeta y escribe:

```
LOAD "alicia"
RUN
```

También está en el disco ROM de la máquina: `LOAD "ROM:alicia"` y `RUN`.

El juego está solo en español, como el original y su manual, aunque la
máquina esté en inglés.

## Cómo se juega

Es una aventura de texto: el juego describe dónde estás y lo que ves, y tú
escribes lo que quieres hacer. Las órdenes van en **infinitivo**: `COGER
OVILLO`, `EXAMINAR ESPEJO`, `DAR OVILLO A GATITO NEGRO`. Cualquier palabra se
puede acortar mientras no haya dudas (`EX` por `EXAMINAR`, `CAJ` por `CAJA
DE MUSICA`).

| Orden | Qué hace |
|---|---|
| `NORTE`, `SUR`, `ESTE`, `OESTE` (`N`, `S`, `E`, `O`), `SUBIR`, `BAJAR`, `ENTRAR`, `SALIR` | Moverse. A veces hay salidas que no se ven |
| `MIRAR` (`M`) | Describe otra vez el sitio, con su dibujo |
| `SALIDAS` (`X`) | Las salidas que se ven |
| `INVENTARIO` (`I`) | Lo que llevas |
| `EXAMINAR` (`EX`) | La orden más importante: examínalo todo, también lo que no se puede coger |
| `COGER`, `DEJAR` (también `TODO`) | Los objetos que tienen un dibujito al lado |
| `DAR objeto A personaje` | Dar algo a alguien |
| `AYUDA` | Lo mismo, resumido, dentro del juego |
| `PISTAS` | El libro de pistas: cada pista dice un poco más |

Las flechas editan la línea de órdenes, y la flecha arriba recupera la orden
de antes. Hay más órdenes que el juego no dice: si algo parece lógico,
pruébalo. Esc para el programa (BREAK).

## Lo que cambia respecto al original

El juego es el mismo. Lo que cambia es lo que en ZX-V no hace falta o no
existe:

- **La comprobación del modo 128K**, fuera.
- **Los dibujos**: el original los guardaba en el disco RAM del 128K y
  copiaba sus colores con un truco (una función `DEF FN` falsa con `DEFADD`).
  Aquí cada dibujo es un `.gfx` que se carga al entrar en la localidad (`LOAD
  ... GRAPHICS` y `MAP`). Se ven idénticos: salen píxel a píxel del TAP.
- **Los trucos para ir más deprisa y ocupar menos**: el original movía `PROG`
  para que `GO TO` y `RESTORE` buscaran menos, y escribía sus números como
  `0` con el valor de verdad escondido. Aquí los números son números, y el
  tres en raya usa `RESTORE 9480`.
- **La fuente y los iconos**: van en líneas `DATA` del programa. En la fuente
  del juego, las letras con tilde ocupan el sitio de otros signos: `[` es la
  á, `]` la í, `^` la ó, `~` la ú, `|` la é, `&` la ñ, `*` la Ñ, `#` la ¡ y
  `$` la ¿. Por eso los textos del listado se leen así.
- **La caída por el aire**, que lee las teclas con `PEEK 23560` (`LAST K`),
  va a la velocidad del Spectrum (`SPEED 0`).
- **Al terminar sin jugar otra vez**, el original reiniciaba el Spectrum
  (`RANDOMIZE USR 0`); aquí hace `NEW`.
- **`STATUS`** dice la versión, sin la memoria del Spectrum.

`mkalicia.py` hace los `.gfx` y saca un listado legible del original (con
los números de verdad) para comparar. Se lanza a mano, no al compilar.

## Créditos

Programa, dibujos y textos: José Luis Cebrián Pagüe, 2025, con licencia MIT
([su página del juego](https://www.ancientbytes.com/alicia/)).
Basado en Lewis Carroll (1871). Port al BASIC de ZX-V: Cronomantic, 2026.
