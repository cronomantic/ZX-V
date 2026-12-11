**English** · [Español](README.es.md)

# Cuatro en raya

The classic board game (*four in a row*) in ZX-V BASIC, by **Tranqui69
(MindStorm Games)**, 2026. Its author publishes it with its listing at
[casioriginal.com/zxv](https://casioriginal.com/zxv/), under the MIT licence
([LICENSE](LICENSE)), and let us bring it to ZX-V as it is. A way to see mode
1 (512 x 384), the ROM's drawing (`BOX`, `DISC`, `POLY`), procedures with
local variables and a machine opponent that thinks its moves in BASIC. Its
texts are in Spanish.

| File | Contents |
|---|---|
| `cuatro-en-raya.bas` | The program, as text with line numbers |
| `LICENSE` | The MIT licence, with the author's copyright notice |

## Trying it

`cuatro-en-raya.bas` is a text listing: there is no need to convert it. Copy
it to the card and type:

```
LOAD "cuatro-en-raya"
RUN
```

It is also on the machine's ROM disk: `LOAD "ROM:cuatro-en-raya"` and `RUN`.

| Key | Joystick | What it does |
|---|---|---|
| 1, 2, 3 | | On the menu: against the machine, two players or back to BASIC; then, the machine's level |
| Up and down arrows | Up and down | On the menu: move the marker |
| Enter or Space | Button 1 | On the menu: choose the marked option |
| O and P, or the left and right arrow keys | Left and right | Move the arrow to another column |
| Enter, Space or the down arrow | Button 1 or down | Drop the piece |
| Q | Button 2 | Back to the menu on your turn |

Either joystick works; with two players, each can use their own. The
joystick and the menu marker were added when it was brought to ZX-V.

## How to play

The board has seven columns and six rows. In turn, each player drops a piece
into a column and it falls to the lowest free space. The first to line up
four pieces horizontally, vertically or diagonally wins; if the 42 spaces
fill up and nobody has, it is a draw. If the column is full, the arrow
changes colour and the game warns you.

The machine has three levels:

- **Fácil** (easy): it plays at random.
- **Normal:** it takes any winning move, blocks yours and avoids the moves
  that would let you win on the next one.
- **Difícil** (hard): it also sets up double threats that cannot both be
  blocked, and sees yours coming.

Who starts alternates from one game to the next. At the end, the four
pieces of the winning line are highlighted.
