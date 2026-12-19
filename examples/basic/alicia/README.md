**English** · [Español](README.es.md)

# Alicia a través del espejo (Alice Through the Looking-Glass)

A text adventure with pictures by **José Luis Cebrián Pagüe** (2025),
written in Sinclair BASIC for the Spectrum 128K and entered in the
Bytemaniacos BASIC 2025 contest. It is based on Lewis Carroll's *Through the
Looking-Glass, and What Alice Found There* (1871) and is a "spiritual
sequel" to *Alicia* (Luis Enrique de Juan, *Microhobby Cassette*, 1985). The
author released it under the MIT licence ([LICENSE](LICENSE)) and gave
permission to bring it to ZX-V. This is its port to ZX-V BASIC: the same
texts, puzzles, pictures, font and sounds. It is also in English, *Alice
Through the Looking-Glass* (`alice.bas`), with the author's own translation.

| File | Contents |
|---|---|
| `alice.bas` | The game in English, as a text listing with line numbers |
| `alicia.bas` | The game in Spanish |
| `alicia.gfx` | The loading screen (both versions use it) |
| `alicia01.gfx` to `alicia19.gfx` | The location pictures, one per file (both versions use them) |
| `mkalicia.py` | Extracts the pictures, the font and a readable listing from the original TAP |
| `original/alicia.tap`, `original/instrucciones.pdf` | The original game and its manual, as the author released them: the reference for the port. They are not in the packages or on the ROM disk |
| `original/alicia-en.tap`, `original/en.lang` | The author's English version (made with his own adventure engine, not in BASIC) and its translation, each Spanish text with its English one: the texts of `alice.bas` come from there. They are not in the packages either |
| `LICENSE` | The MIT licence, with the author's copyright notice |

## Trying it

Copy `alice.bas` and the `.gfx` files into the same folder on the card and
type:

```
LOAD "alice"
RUN
```

In Spanish, `LOAD "alicia"`, with the same `.gfx` files. Both
are on the machine's ROM disk: `LOAD "ROM:alice"` (or `"ROM:alicia"`) and
`RUN`. The page to play it on the web starts the one in the page's language.

## How to play

It is a text adventure: the game describes where you are and what you see,
and you type what you want to do, in simple orders: `TAKE BALL`, `EXAMINE
MIRROR`, `GIVE BALL TO BLACK CAT`. Any order can be shortened as long as it
is not ambiguous (`EX` for `EXAMINE`), and an object can be named by any of
its words (`BOX` for the `MUSIC BOX`).

| Order | What it does |
|---|---|
| `NORTH`, `SOUTH`, `EAST`, `WEST` (`N`, `S`, `E`, `W`), `UP`, `DOWN`, `ENTER`, `EXIT` | Move. Some exits are hidden |
| `LOOK` (`L`) | Describes the place again, with its picture |
| `EXITS` (`X`) | The visible exits |
| `INVENTORY` (`I`) | What you carry |
| `EXAMINE` (`EX`) | The most important order: examine everything, also what cannot be taken |
| `TAKE`, `DROP` (also `ALL`) | Take and drop the objects that have a small picture next to them |
| `GIVE object TO person` | Give something to someone |
| `HELP` | The same, in short, inside the game |
| `HINTS` | The hint book: each hint says a bit more |

In the Spanish version the orders are Spanish verbs in the infinitive
(`COGER OVILLO`, `EXAMINAR ESPEJO`, `DAR OVILLO A GATITO NEGRO`, `AYUDA`,
`PISTAS`; `O` is west): its [README in Spanish](README.es.md) explains them.

The arrow keys edit the order line, and the up arrow brings back the
previous order. There are more orders the game does not tell: if something
seems logical, try it. Esc stops the program (BREAK).

## What changes from the original

The game is the same. What changes is what ZX-V does not need or does not
have:

- **The 128K mode check** is gone.
- **The loading screen** is the one of the author's English version, Alice
  before the mirror, at his request (the title one stays in
  `original/alicia.tap`).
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

## The English version

The author's English version is not in BASIC: it is his adventure engine,
compiled (`original/alicia-en.tap`), with its own texts and loading screen.
`alice.bas` is this same port with his texts (`original/en.lang`): the same
program, the same puzzles and the same pictures. What changes:

- **The texts**, those of the author's translation, laid out in the 32
  columns so that no word is split. The little that was not in `en.lang`
  (the description of the rattle and the bell, the question "What will you
  do, Alice?", "Sorry, I did not understand that part." and a few loose
  lines) is the port's.
- **The orders**: the original recognises the Spanish verbs with a tree of
  `GO TO`s by letter; here, a list of English verbs in `DATA` (the first one
  that starts with what was typed: `N` is `NORTH`, `W` `WEST`, `EX`
  `EXAMINE`; `X` shows the exits, as in Spanish). Objects can be named by any
  of their words (`PIECE`, `BOX`), and some words have a synonym (`CAT` and
  `KITTEN` for `KITTY`, `GLASS` for `MIRROR`...).

## Credits

Program, pictures and texts, the English ones too: José Luis Cebrián Pagüe,
2025, under the MIT licence ([his page for the game](https://www.ancientbytes.com/alicia/)),
who also gave us his English version to use. Based on Lewis Carroll (1871). Port to ZX-V BASIC: Cronomantic,
2026.
