[English](README.md) · **Español**

# Alicia a través del espejo

Una aventura de texto con dibujos de **José Luis Cebrián Pagüe** (2025),
escrita en Sinclair BASIC para el Spectrum 128K y presentada al concurso de
BASIC 2025 de Bytemaniacos. Está basada en el libro de Lewis Carroll *A
través del espejo y lo que Alicia encontró allí* (1871) y es una «secuela
espiritual» de *Alicia* (Luis Enrique de Juan, *Microhobby Cassette*, 1985).
El autor la publicó con licencia MIT ([LICENSE](LICENSE)) y dio permiso para
traerla a ZX-V. Este es su port al BASIC de ZX-V: los mismos textos, puzles,
dibujos, fuente y sonidos. Y también en inglés, *Alice Through the
Looking-Glass* (`alice.bas`), con la traducción del propio autor.

| Fichero | Contenido |
|---|---|
| `alicia.bas` | El juego, en texto con números de línea |
| `alice.bas` | La versión inglesa |
| `alicia.gfx` | La pantalla de carga (la de las dos versiones) |
| `alicia01.gfx` a `alicia19.gfx` | Los dibujos de las localidades, uno por fichero (los de las dos versiones) |
| `mkalicia.py` | Saca los dibujos, la fuente y un listado legible del TAP original |
| `original/alicia.tap`, `original/instrucciones.pdf` | El juego original y su manual, tal como los publicó el autor: la referencia del port. No van en los paquetes ni en el disco ROM |
| `original/alicia-en.tap`, `original/en.lang` | La versión inglesa del autor (hecha con su propio motor de aventuras, no en BASIC) y su traducción, cada texto en español con el suyo en inglés: de ahí salen los textos de `alice.bas`. Tampoco van en los paquetes |
| `LICENSE` | La licencia MIT, con el aviso de copyright del autor |

## Probarlo

Copia `alicia.bas` y los `.gfx` en la misma carpeta de la tarjeta y escribe:

```
LOAD "alicia"
RUN
```

En inglés, `LOAD "alice"`, con los mismos `.gfx`. Los dos están en el disco ROM de la máquina: `LOAD
"ROM:alicia"` (o `"ROM:alice"`) y `RUN`. La página para jugar en la web
arranca la del idioma de la página.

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

En la versión inglesa, las órdenes van en inglés (`TAKE BALL`, `EXAMINE
MIRROR`, `GIVE BALL TO BLACK CAT`, `HELP`, `HINTS`; `W` es el oeste): las
explica su [README en inglés](README.md).

## Lo que cambia respecto al original

El juego es el mismo. Lo que cambia es lo que en ZX-V no hace falta o no
existe:

- **La comprobación del modo 128K**, fuera.
- **La pantalla de carga** es la de la versión inglesa del autor, Alicia ante
  el espejo, a petición suya (la del título queda en `original/alicia.tap`).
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

## La versión inglesa

La versión inglesa del autor no está en BASIC: es su motor de aventuras
compilado (`original/alicia-en.tap`), con textos y pantalla de carga propios.
`alice.bas` es este mismo port con sus textos (`original/en.lang`): el mismo
programa, los mismos puzles y los mismos dibujos. Cambia:

- **Los textos**, los de la traducción del autor, repartidos en las 32
  columnas para que ninguna palabra se parta. Lo poco que no estaba en
  `en.lang` (la descripción del sonajero y del cascabel, la pregunta «What
  will you do, Alice?», «Sorry, I did not understand that part.» y alguna
  frase suelta) es del port.
- **Las órdenes**: el original reconoce los verbos españoles con un árbol de
  `GO TO` por letras; aquí, una lista de verbos ingleses en `DATA` (el
  primero que empiece por lo tecleado: `N` es `NORTH`, `W` `WEST`, `EX`
  `EXAMINE`; `X` son las salidas, como en español). Los objetos se nombran
  por cualquiera de sus palabras (`PIECE`, `BOX`), y algunas tienen
  sinónimo (`CAT` y `KITTEN` por `KITTY`, `GLASS` por `MIRROR`...).

## Créditos

Programa, dibujos y textos, también los ingleses: José Luis Cebrián Pagüe,
2025, con licencia MIT ([su página del juego](https://www.ancientbytes.com/alicia/)),
que nos dio también su versión inglesa para usarla.
Basado en Lewis Carroll (1871). Port al BASIC de ZX-V: Cronomantic, 2026.
