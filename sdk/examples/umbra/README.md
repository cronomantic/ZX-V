**English** · [Español](README.es.md)

# Umbra

A 3D maze game in C for ZX-V, played in the dark. The only light is your
lamp, and it is slowly going out. Gather each level's runes to open the
exit gate before the oil runs out, and run from the shadows that roam the
corridors. The walls are drawn by raycasting, and the floor and ceiling with
the graphics engine's mode 7. The lamp's light lives in ZX-V's palettes:
each level has its own colours, and the dark fades through real dark shades
instead of black dots.

```sh
make -C sdk                       # build/umbra.zxv
make -C sdk run SD=my_card        # then in BASIC: LOAD "umbra"
```

It is also on the machine's ROM disk: `LOAD "ROM:umbra"`.

## The game

- **Five mazes**, each one bigger than the last and with more shadows: the
  stone crypts, the brick cellars, the moss caves, the crystal grotto and
  the temple. Each one hides some runes. With all of them, the exit gate
  opens and leads to the next maze.
- **The lamp:** a full one lasts 80 seconds. The less oil it has, the less
  you can see. The fog comes closer, below half the light grows dim, below
  a quarter the flame flickers, and in the end you only see what is next to
  you. Oil flasks refill it. When it runs low, you hear a heartbeat.
- **The shadows** roam the maze and smell you eight steps away. Then they
  chase you, and you hear their whisper, louder the closer they are. They
  are faster when your light is dim and in the later levels. A touch drinks
  part of your oil (a red flash, and the border blinks). The shadow then vanishes and comes back
  somewhere far away. If the lamp goes out completely, it goes dark and you
  light one of your spares; with none left, the game is over. Their red eyes show
  even in the dark.
- **The map:** what you have seen is mapped. At the bottom left you see
  your surroundings; M shows the whole maze (the game stops while you look).
- **Points** for each rune (more in later levels), for flasks and for each
  level cleared, plus the oil you have left. The **high score** is saved in
  `SD:umbra.sav`, with the `zxv_save.h` library (if the power goes off halfway, the previous one stays; without a `.sav`, it reads the `SD:umbra.txt` of earlier versions), on the card even when the game is loaded from `ROM:`.
- **Demo:** leave the title alone for 12 seconds and an autopilot plays. It
  goes for the nearest rune, for oil when it runs low, and for the gate once
  it is open.
- **Texts in English or Spanish**, following the machine's language.

| Key | Gamepad | |
|---|---|---|
| Cursor up or Q | Up | Walk |
| Cursor down or A | Down | Back |
| Cursor left and right, or O and P | Left and right | Turn |
| Z and X | L and R | Sidestep left and right |
| M | Button 2 | The map |
| Space | Button 1 | Start |
| Enter | Start | Pause |
| S | | Music on or off |
| Esc | Select | To the title; on the title, to BASIC |

## Its levels, graphics and sound, your way

Everything you see and hear is in files that you edit with the ZX-V tools,
and the program carries them inside. If the folder it is loaded from has a
file with the same name, the game uses that one instead. To change a maze, a
drawing or a tune you don't need to compile anything. A file that isn't
valid (or doesn't fit) gives a report and returns to BASIC.

| File | What it holds | Edit it with |
|---|---|---|
| [`umbra.gfx`](umbra.gfx) | The levels, the textures and the sprites | `zxv-gfx` on the PC or `gfxedit` on the machine |
| [`umbra-title.pt3`](umbra-title.pt3) | The title music | `zxv-tracker` |
| [`umbra-maze.pt3`](umbra-maze.pt3) | The maze music | `zxv-tracker` |
| [`umbra-clear.pt3`](umbra-clear.pt3) | Level clear | `zxv-tracker` |
| [`umbra-over.pt3`](umbra-over.pt3) | Game over | `zxv-tracker` |
| [`umbra.afb`](umbra.afb) | The sound effects, an AYFX bank | `zxv-tracker` |

### The levels

Each level is a **map** in `umbra.gfx`. Map 0 is the first level, map 1 the
second, and so on for as many maps as there are in a row (up to 16, each up
to 32 × 32 cells). Each maze cell is a map cell, and the number of its tile
says what is in it. The file's 8 × 8 tiles have a picture of each thing, so
you can see the maze in the editor and paint with them:

| Tile | In the cell |
|---|---|
| 0 | Floor |
| 1 | Stone wall |
| 2 | Brick wall |
| 3 | Moss wall |
| 4 | Crystal wall |
| 5 | Temple wall |
| 6 | Wall with a carved rune |
| 7 | The exit gate (in a wall, reachable from one side) |
| 8 | A rune |
| 9 | An oil flask |
| 10 | A shadow, where it starts |
| 11–14 | The start: where the player begins, facing east, south, west or north |

Outside the map is wall, and so is any number not on this list. Every level
needs one start and one gate. Without runes, the gate is open from the
beginning. The floor and ceiling take the colours of the most common wall in
the level. A level holds up to 24 runes and flasks and 8 shadows.

### Textures and sprites

| Texture | |
|---|---|
| 0 | Walls, 128 × 128, holding four 64 × 64 walls: stone, brick, moss and crystal |
| 1 | Walls, 128 × 128, holding the temple wall, the closed gate, the open gate and the rune wall |
| 2 | The floor, 128 × 128: each 64 × 64 is one cell |
| 3 | The ceiling, 64 × 64 |

The floor and ceiling are drawn with colours 1 (dark), 7 (mid) and 15
(light), which each level replaces with its own; 0 stays black.

On screen, each level has its own palettes, chosen from the colours its
drawings use (see below). Repaint a texture or a sprite and the palettes
follow.

| Sprite | |
|---|---|
| 0 | The rune |
| 1 | The oil flask |
| 2–4 | The shadow, animated through all three; colour 10 (bright red) is its eyes, which show in the dark |
| 5 | The lamp in the status bar (also the smaller spare lamps) |
| 6 | The small rune in the status bar |

In the maze, a cell is 64 pixels of a shadow or 96 pixels of an object.

### The effects

By their number in `umbra.afb`:

| Effect | |
|---|---|
| 0 | Taking a rune |
| 1 | Taking a flask |
| 2 | A shadow touches you |
| 3 | The gate opens |
| 4 | The lamp goes out |
| 5 | A step |
| 6 | A beep |
| 7 | The heartbeat |
| 8–10 | A shadow's whisper, from far to near |

The effects play on the second AY; the music plays on the first.

## How it is made

| File | |
|---|---|
| `umbra.h` | What the parts share: sizes, cells, objects and shadows, sound |
| `logo.c`, `logo.h` | The title logo, with its palette for table 3, made with [`ttf2gfx.py`](../../../docs/en/sdk/graphics.md#titles-and-logos-from-truetype-fonts-ttf2gfxpy) and the Eater font in [`logo/`](logo) (OFL licence); to remake it, `make logos` in `sdk/` |
| `video.c` | The screen: double buffer, the colour tables, the 5 × 7 font and sprites |
| `art.c` | The graphics and levels from `umbra.gfx` (with `zxv_gfxfile.h`) |
| `view.c` | The 3D view: walls, floor and ceiling, each level's palettes, fog and objects |
| `maze.c` | The mazes (the maps), the paths and the shadows |
| `sound.c` | Music and effects, with `zxv_music.h` |
| `game.c` | The player, the lamp, the status bar, the map, the title and the demo |

- **Walls by raycasting:** the view is the top 144 lines. Each 2-pixel
  column (128 in all) casts a ray that steps through the maze grid, from one
  cell edge to the next, until it hits a wall. The distance gives the
  column's height, and where the ray hits gives the texture column. The
  column goes straight into video memory, one byte per line: both pixels of
  the byte in the same colour.
- **Floor and ceiling with mode 7:** the same camera as the rays gives the
  floor's lines (`zxv_m7_camera`, with the sine of `zxv_math.h`, which is the engine's). The
  ceiling uses the lines on the other side of the horizon. Only lines that
  some wall leaves visible are drawn.
- **The colours, with palettes (D90):** with the per-line table, each line
  of the screen takes the palette of one of the four colour tables.
  - Table 0 keeps the usual colours: the status bar, the banners and the
    maps (their lines switch to it for that frame).
  - The view uses table 1 on the ceiling's lines and table 2 on the floor's.
    The walls and objects cross both halves, so the first 12 colours are the
    same in both: black, the shadows' red eyes and ten more. The last 4 are
    for the ceiling, or for the floor, alone. That makes up to 36 colours on
    screen at once: 16 in the status bar and 20 in the view.
  - On the title, the top strip (lines 0 to 51) uses table 3, with the
    logo's palette (`logo.c`): the green gradient and its outline.
  - When a level starts, its palettes are chosen from the colours its
    drawings use (counted when `umbra.gfx` is loaded) at every distance from
    the lamp, weighted by how much each one shows. The near colours that
    show most stay exactly as they are; the rest go, by weighted k-means, to
    the dark shades.
  - Every frame the view's two palettes are set again with the lamp's light
    (dimmer with less oil, the flicker, coming up from black at the start of
    a level or with a new lamp) and the red flash of a hit. That is 32
    colours, and nothing is redrawn. The eyes' colour doesn't dim.
  - Why not 64 colours, with a palette per band of floor? The walls go by
    columns and cross every line: they would change colour at each band's
    edge.
- **The fog:** six levels by distance, relative to the lamp's reach, then
  black. Level 0 has the drawings' own colours and level 1 drops the
  brightness (as do the near side faces). From level 2 on, each one is
  darker and slightly redder, the light of a flame. Each level is a colour
  table: for each colour of a drawing, the nearest one in the palette or a
  mix of two with a 4 × 4 Bayer dither.
  - The walls get their fog column by column.
  - The floor and ceiling get it line by line, with a 256-entry table for
    each byte (its two pixels). The same table also gives them the level's
    colours.
  - The sprites get it through `zxv_spr_draw_scaled`'s colour table.

  The remaining oil sets how far the light reaches.
- **Objects and shadows** are scaled sprites, drawn from far to near. The
  walls in front of them cut them off: knowing each column's distance, a
  sprite is drawn only over the runs of columns where the wall is farther
  away than the sprite (`zxv_gfx_clip`).
- **Paths:** a breadth-first search from the player gives each cell its step
  count to the player. The shadows use it to chase you, and the demo runs
  its own search from what it is looking for.
- **Spare video memory:** in mode 0 the screen only uses 24 KB of each 96 KB
  video page.
  - Page 0's spare memory holds the textures, ready for the engine.
  - Page 1's holds the prepared sprites and whatever is loaded from the card.
  - The SDK macros place them (`ZXV_VRAM0_DATA`, `ZXV_VRAM1_DATA`): if
    something did not fit or overlapped, the program would not link. And if
    the built-in graphics did not fit, the game would say so at start-up
    instead of leaving something undrawn.
- **No floating point:** positions are 16.16 fixed point, in cells; angles
  are in 1/1024 of a turn.
- **At 60 frames per second:** speeds are per second (`ZXV_FRAME_HZ`), and
  whatever is left over in each frame carries to the next.

## Performance

Built with `make -C sdk -B build/umbra.zxv EXTRA_CFLAGS=-DUMBRA_STATS`, the
status bar shows the lost frames and the slowest frame of the last second,
in microseconds. In this build the demo plays every level without using oil. With
`EXTRA_CFLAGS=-DUMBRA_SCORE=9876543` a game starts with that score, to see
the status bar with its largest numbers. With `EXTRA_CFLAGS=-DUMBRA_OIL=2000`
each level starts with that much oil (out of 10000), to see the fog and the
flame up close.
In the emulator (at 144 MHz) a maze frame takes under 7 ms of the 16.7 ms
frame at 60 frames per second; the palettes cost nothing per frame. The
slowest frame, the one that starts a level (it chooses the palettes and
builds the colour tables), takes about 14 ms. No frame is lost. It hasn't been
measured on the Pico 2.

