**English** · [Español](README.es.md)

# Alicia a través del espejo

A text adventure with pictures by **José Luis Cebrián Pagüe** (2025),
written in Sinclair BASIC for the Spectrum 128K and entered in the
Bytemaniacos BASIC 2025 contest. It is based on Lewis Carroll's *Through the
Looking-Glass, and What Alice Found There* (1871) and is a "spiritual
sequel" to *Alicia* (Luis Enrique de Juan, *Microhobby Cassette*, 1985). The
author released it under the MIT licence ([LICENSE](LICENSE)) and gave
permission to bring it to ZX-V. This is its port to ZX-V BASIC: the same
texts, puzzles, pictures, font and sounds.

| File | Contents |
|---|---|
| `alicia.bas` | The game, as a text listing with line numbers |
| `alicia.gfx` | The loading screen |
| `alicia01.gfx` to `alicia19.gfx` | The location pictures, one per file |
| `mkalicia.py` | Extracts the pictures, the font and a readable listing from the original TAP |
| `original/alicia.tap`, `original/instrucciones.pdf` | The original game and its manual, as the author released them: the reference for the port. They are not in the packages or on the ROM disk |
| `LICENSE` | The MIT licence, with the author's copyright notice |

## Trying it

Copy `alicia.bas` and the `.gfx` files into the same folder on the card and
type:

```
LOAD "alicia"
RUN
```

It is also on the machine's ROM disk: `LOAD "ROM:alicia"` and `RUN`.

The game is in Spanish only, like the original and its manual, even when
the machine is set to English.

## How to play

It is a text adventure: the game describes where you are and what you see,
and you type what you want to do. Orders are verbs in the Spanish
**infinitive**: `COGER OVILLO` (take the ball of wool), `EXAMINAR ESPEJO`
(examine the mirror), `DAR OVILLO A GATITO NEGRO` (give the wool to the black
kitten). Any word can be shortened as long as it is not ambiguous (`EX` for
`EXAMINAR`, `CAJ` for `CAJA DE MUSICA`).

| Order | What it does |
|---|---|
| `NORTE`, `SUR`, `ESTE`, `OESTE` (`N`, `S`, `E`, `O`), `SUBIR`, `BAJAR`, `ENTRAR`, `SALIR` | Move (north, south, east, west, up, down, in, out). Some exits are hidden |
| `MIRAR` (`M`) | Describes the place again, with its picture |
| `SALIDAS` (`X`) | The visible exits |
| `INVENTARIO` (`I`) | What you carry |
| `EXAMINAR` (`EX`) | The most important order: examine everything, also what cannot be taken |
| `COGER`, `DEJAR` (also `TODO`, all) | Take and drop the objects that have a small picture next to them |
| `DAR objeto A personaje` | Give something to someone |
| `AYUDA` | The same, in short, inside the game |
| `PISTAS` | The hint book: each hint says a bit more |

The arrow keys edit the order line, and the up arrow brings back the
previous order. There are more orders the game does not tell: if something
seems logical, try it. Esc stops the program (BREAK).

## What changes from the original

The game is the same. What changes is what ZX-V does not need or does not
have:

- **The 128K mode check** is gone.
- **The pictures**: the original kept them in the 128K RAM disk and copied
  their colours with a trick (a fake `DEF FN` with `DEFADD`). Here each
  picture is a `.gfx` loaded when you enter the location (`LOAD ...
  GRAPHICS` and `MAP`). They look the same: they come pixel by pixel from the
  TAP.
- **The tricks for speed and size**: the original moved `PROG` so that `GO
  TO` and `RESTORE` searched less, and wrote its numbers as `0` with the real
  value hidden. Here numbers are numbers, and the tic-tac-toe uses `RESTORE
  9480`.
- **The font and the icons** are in `DATA` lines in the program. In the
  game's font the accented letters take the place of other signs: `[` is á,
  `]` í, `^` ó, `~` ú, `|` é, `&` ñ, `*` Ñ, `#` ¡ and `$` ¿. That is why the
  texts in the listing read like that.
- **The fall through the air**, which reads the keys with `PEEK 23560`
  (`LAST K`), runs at the Spectrum's speed (`SPEED 0`).
- **When you finish and do not play again**, the original reset the Spectrum
  (`RANDOMIZE USR 0`); here it does `NEW`.
- **`STATUS`** shows the version, without the Spectrum's memory.

`mkalicia.py` makes the `.gfx` files and a readable listing of the original
(with the real numbers) to compare. It is run by hand, not when building.

## Credits

Program, pictures and texts: José Luis Cebrián Pagüe, 2025, under the MIT
licence ([his page for the game](https://www.ancientbytes.com/alicia/)). Based on Lewis Carroll (1871). Port to ZX-V BASIC: Cronomantic,
2026.
