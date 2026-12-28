[Español](../../es/tools/gfx.md) · **English**

# The graphics editor: `zxv-gfx`

`zxv-gfx` is the PC program for drawing the graphics of a ZX-V game:
sprites, tiles, maps made of those tiles, textures for mode 7 and whole
screens. It keeps them all in a `.gfx` file, which BASIC loads with
`LOAD "name" GRAPHICS` and a C program reads with `zxv_gfxfile.h`.

It comes with the emulator, for Windows and Linux (in the AppImage,
`./ZX-V-*.AppImage zxv-gfx`). It speaks Spanish or English, the system's
language, and has two themes, dark and light (since 1.3.0). It is free
software under the MIT licence: its code is in
[`sdk/tools/gfx`](../../../sdk/tools/gfx) and it builds with Qt 6 alone
(`cmake -S sdk/tools/gfx -B build-gfx`).

If you would rather stay on the machine, there is a simpler editor inside
it: [`gfxedit`](../sdk/graphics.md#the-graphics-editor-on-the-machine-gfxedit).
And if you already have the drawings as PNG files, you can convert them
without opening the editor, with
[`png2gfx.py`](../sdk/graphics.md#images-from-png-files-png2gfxpy).

## Your first sprite, step by step

From opening the program to seeing your drawing on the machine:

1. **Open `zxv-gfx`.** It starts with an empty file, on the **Sprites** tab.
2. **Create sprite 0:** double-click the first slot of the *Objects* panel
   (or the **Create** button in *Properties*). It comes out 16 × 16 and
   empty. In *Properties* you can change its width and height.
3. **Choose two colours** in the *Palette* panel: with the left mouse
   button, the colour that button paints with; with the right one, the
   other's. Colour 8, the one with the grey squares, is the **transparent**
   one: whatever is under the sprite shows through it.
4. **Draw** on the canvas with the pen (the P key). The mouse wheel with
   Ctrl zooms in and out; the G key shows and hides the grid. If you make a
   mistake, Ctrl+Z.
5. **Save it** (Ctrl+S) as `ship.gfx` in the folder that acts as the
   emulator's card: `Documents/ZX-V`, unless you have changed it.
6. **Load it on the machine.** Open the emulator and type this program:

   ```
   10 LOAD "ship" GRAPHICS
   20 BORDER 0: PAPER 0: INK 7: CLS
   30 SPRITE 0,40,88
   40 SPRITE 0,120,64,0,"",64,64
   ```

   `LOAD … GRAPHICS` brings in all the graphics of the file. Line 30 draws
   sprite 0 at its own size and line 40, scaled up to 64 × 64.

![The ship of the example on the machine: at its own size and scaled up](../../images/tools-gfx-first-en.png)

In a C program the route is the same: you put the `.gfx` in the program (or
read it from the card) and take each sprite out of it with
`zxv_gfxfile_sprite`. See
[Reading a `.gfx` file in C](../sdk/graphics.md#reading-a-gfx-file-in-c).

From here on, the same goes for the other kinds of graphics: each tab has
its objects, created with a double-click on their slot, and
[`SPRITE`](../basic/reference.md#sprite), [`TILE`](../basic/reference.md#tile),
[`MAP`](../basic/reference.md#map) and [`TEXTURE`](../basic/reference.md#texture)
use them by their number.

## The window

![The zxv-gfx window with the sprites of the Estela example, and the numbers of the table](../../images/tools-gfx-window-en.png)

| No. | What it is |
|---|---|
| 1 | **The menus.** Everything the program does is in them, with its key ([The menus](#the-menus)) |
| 2 | **The drawing tools:** pen, line, box, filled box, ellipse, filled ellipse, flood fill, pick a colour and select |
| 3 | **The brush and the symmetry**, and, to their right, undo and redo |
| 4 | **Objects:** the thumbnails of the tab's objects, with their number. A dashed slot is an object that does not exist: a double-click creates it |
| 5 | **The tabs:** one per kind of object ([The kinds of objects](#the-kinds-of-objects)) |
| 6 | **The canvas:** the chosen object, enlarged. This is where you draw |
| 7 | **Palette:** the 16 colours and the two chosen ones, the left button's and the right button's |
| 8 | **Properties:** the size of the object and what is particular to its kind, and the buttons to create and delete it |
| 9 | **Preview:** the object at its own size, animated or repeated |
| 10 | **The animation strip** (sprites only): the frames of the animation and its buttons |
| 11 | **The status bar:** the zoom of the canvas and how much all the graphics would take on the machine |

The panels (4, 7, 8 and 9) can be moved, floated out of the window and
closed; the **View** menu opens them again. The middle mouse button drags
the view of the canvas.

## The kinds of objects

| Tab | How many | Size | What for |
|---|---|---|---|
| **Sprites** | 256 (0 to 255) | 1 × 1 to 1024 × 1024 | Everything that moves. Colour 8 is transparent |
| **8 x 8 tiles** | Up to 4096 | 8 × 8 | The pieces maps are made of |
| **16 x 16 tiles** | Up to 4096 | 16 × 16 | The same, with larger pieces |
| **Maps** | 16 | In cells, as many as you want | A scene: in each cell, a tile and its attributes |
| **Textures** | 4 | Square, 2 to 256 a side (2, 4, 8…) | The floor of mode 7 |
| **Screens** | 256 | The screen of mode 0 or of mode 1 | A whole picture: a title screen, a loading screen |

- **Sprites, maps, textures and screens** have a fixed number: deleting one
  leaves its slot empty and the others keep theirs.
- **Tiles** are consecutive. **Add a tile** puts one at the end. **Remove
  this tile** moves all those after it down one number; the maps keep
  showing the same tiles, and the cells that had the removed one go to
  tile 0.
- A **map** uses the 8 × 8 tiles or the 16 × 16 ones; you choose in
  *Properties*.

## Drawing

The tools are on the bar and in the **Tools** menu. The left mouse button
paints with one colour and the right one with the other; **X** swaps them.

| Tool | Key | What it does |
|---|---|---|
| Pen | P | Paints as you drag. With Shift and a click, a straight line from where the previous stroke ended |
| Line | L | A straight line. With Shift, horizontal, vertical or at 45 degrees |
| Box and filled box | R, Shift+R | A rectangle. With Shift, a square |
| Ellipse and filled ellipse | E, Shift+E | An ellipse. With Shift, a circle |
| Flood fill | F | Changes the colour of the area of the same colour you touch |
| Pick a colour | K | Takes the colour of the pixel you touch, for the button you touch it with |
| Select and move | S | Marks a rectangle; dragging it moves it |

- **The brush** (since 1.3.0), on the bar: 1 to 8 pixels a side, for the
  pen, the line and the empty shapes. With more than one, what it is about
  to paint shows under the pointer.
- **Symmetry** (since 1.3.0; M, left to right, and Shift+M, top to bottom;
  both at once, in four): what you paint on one side of the axis, which
  runs through the centre of the picture, is painted mirrored on the other.
  It works with the pen, the shapes and the fill: for a ship, a face or a
  tile that has to match itself.
- **What is selected** can be moved by dragging, copied, cut, cleared,
  flipped (H and V) and turned (`[` and `]`). **Enter** drops it where it is
  and **Esc** puts it back. With nothing selected, flipping, turning and
  shifting apply to the whole picture.
- **Shift** (Ctrl and the cursor keys) moves the picture one pixel: what
  goes out on one side comes in on the other. To see how a tile matches its
  neighbours.
- **Replacing one colour with another** (Ctrl+H, since 1.3.0): every pixel
  of the left button's colour becomes the right button's, in the picture
  or, if something is selected, only in that.
- **A reference image** (*View > Reference image*, since 1.3.0): any
  picture, a PNG for example, shown over the object, faint and fitted to
  its size, to trace it. **T** shows and hides it. Each object can have its
  own.
- **Copy and paste** use the system clipboard: what you copy pastes into
  other programs as an image, and an image from another program is pasted
  with the ZX-V colours, the nearest one to each pixel.
- **Undo and redo** have no limit.

## Maps

A map is painted with tiles. With a map open there is another panel,
**Tiles to paint with**, with the map's tile set: a click chooses the tile,
and below are its attributes (flipped horizontally, vertically, with colour
8 transparent, and in front of the sprites). The left button puts the
chosen tile and the right one, tile 0. A double-click on a tile of the
panel opens it for drawing.

Since 1.3.0:

- **The stamp.** With **Pick** (K), a click takes the tile of a cell and,
  dragging, a piece of the map: a 2 × 3 door, a whole room. The pen, the
  box and the fill paint with it, repeating it, and before painting you see
  under the pointer what is about to be put. The right button still clears
  a single cell. Esc, or choosing a tile in the panel, drops the stamp.
- **Selecting a piece** (S) to move it by dragging, copy it, cut it, paste
  it (also into another map with tiles of the same size), clear it or flip
  it: the cells change places and each one is then painted flipped. With
  *Select all* and dragging you move the whole map, for example to make
  room on the left or at the top after enlarging it.
- **The screen guide** (Shift+G): a line every so many cells, to see where
  each screen ends. To start with it is the machine's screen (32 × 24 cells
  with 8 × 8 tiles and 16 × 12 with 16 × 16 ones); each map can have its
  own, in *Properties*: 16 × 11 for a room-by-room game with a one-row
  status bar, for example.
- **Tiles no map uses** are shown crossed out in the panel, and
  *Edit > Replace one tile with another* replaces it in the map, or in all
  those with tiles of that size, without touching each cell's attributes.
- *View > Mark the cells in front* marks on the canvas those painted over
  the sprites.

## Animations

An animation is a run of consecutive sprites (since 1.3.0). You mark it
with **Animation from here**, on the strip below the canvas, and the strip
then shows its frames.

- A click on the strip, or `,` and `.`, goes from one frame to another.
- **Play** (Space) runs it on the canvas; a click stops it.
- **Onion skin** (O) traces in blue, under the frame you are drawing, the
  previous one; and the next one, in red, if you ask for it in the
  *Animation* menu.
- **Duplicate** (Ctrl+D) copies the frame into the next sprite, to retouch
  it. If that sprite already exists, it asks before making room, because
  the sprites after it change number and a program that uses them would
  have to change.
- How many frames it has and how long each one lasts are set in *Preview*.

Animations belong to the editor: it remembers them for each file, but they
are not in the `.gfx` and the machine knows nothing of them. Your program
still shows whichever sprite it wants at each moment.

## Textures and screens

- **A texture** is the floor of [mode 7](../sdk/graphics.md#mode-7). In
  *Properties* are its side, whether it wraps, the colour outside (the one
  seen beyond its edge if it does not wrap) and whether colour 8 is
  transparent. *View > The texture in mode 7* (Ctrl+7) shows it as a floor:
  the cursor keys, or dragging with the mouse, move and turn the view, and
  PgUp, PgDn or the wheel raise and lower the camera.
- **A screen** is a whole picture of mode 0 (256 × 192) or of mode 1
  (512 × 384), with its border. The mode is chosen when you create it and
  does not change afterwards. It can have **its own colours**: a
  double-click on a colour of the palette changes it for any other, and the
  screen then carries its palette. The **Standard colours** button removes
  it. BASIC puts it on the screen with
  [`LOAD "name" SCREEN$`](../basic/reference.md#load), and a C program can
  carry it as its [loading screen](../sdk/reference.md#the-loading-screen).

## Importing and exporting

**File > Import an image** (Ctrl+I, or dragging the image onto the window)
converts a PNG, with the ZX-V colours nearest to its own. (Dragging a
`.gfx` onto the window opens it.) The dialog asks what it is:

| What it is | What it does |
|---|---|
| A sprite | The whole image, into the sprite you say |
| A sprite sheet | Cuts it into sprites of the size you say, from the number you say |
| Tiles | Cuts it into 8 × 8 or 16 × 16 tiles |
| A level: tiles and map | Cuts it into tiles, reuses the repeated ones (and, if you tick it, the mirrored ones) and makes the map that draws it |
| A texture | The image, as a texture; it can wrap |
| A screen | The image, as a screen: 256 × 192 is mode 0 and 512 × 384, mode 1; 320 × 240 or 640 × 480, the screen with its border. The border, the image's or the colour you say. It keeps its colours, 16 at most, with its palette |

With **The colour of the top left pixel is transparent too**, that colour
becomes 8: for drawings made on a plain background. The result is the same
as with [`png2gfx.py`](../sdk/graphics.md#images-from-png-files-png2gfxpy)
and the same commands.

**File > Export as PNG** (Ctrl+E) saves the object, the tile set or the
drawn map.

## The menus

**File**

| Option | Key | What it does |
|---|---|---|
| New | Ctrl+N | Starts an empty file |
| Open... | Ctrl+O | Opens a `.gfx` |
| Open recent | | The last ones you opened |
| Save, Save as... | Ctrl+S, Ctrl+Shift+S | Saves the `.gfx` |
| Import an image... | Ctrl+I | [Importing and exporting](#importing-and-exporting) |
| Export as PNG... | Ctrl+E | Saves what you see as an image |
| Quit | Ctrl+Q (on Linux) | Closes the program; if there are unsaved changes, it asks |

**Edit**

| Option | Key | What it does |
|---|---|---|
| Undo, Redo | Ctrl+Z, Ctrl+Y (or Ctrl+Shift+Z) | No limit |
| Cut, Copy, Paste | Ctrl+X, Ctrl+C, Ctrl+V | With the system clipboard; in a map, cells |
| Clear | Del | Clears what is selected, or the whole picture |
| Select all | Ctrl+A | |
| Drop it here | Enter | Fixes what was being moved or pasted |
| Deselect | Esc | Puts it back; in a map, it also drops the stamp |
| Flip horizontally, Flip vertically | H, V | What is selected, or the picture |
| Turn right, Turn left | `]`, `[` | A quarter turn (not in maps) |
| Shift | Ctrl+cursor keys | Moves the picture one pixel, wrapping round |
| Swap the two colours | X | The left button's with the right button's |
| Replace the left colour with the right one | Ctrl+H | In the picture or in what is selected |
| Replace one tile with another... | | In a map, or in all those of that tile size |

**Tools:** those of [Drawing](#drawing), and the two symmetries.

**View**

| Option | Key | What it does |
|---|---|---|
| Zoom in, Zoom out | Ctrl++, Ctrl+- | Also with Ctrl and the wheel: 1 to 64 times |
| Fit | Ctrl+0 | The zoom at which it fits the canvas |
| Grid | G | The lines between pixels (or between cells) |
| Theme | | Dark or light; it remembers it |
| Reference image..., Show the reference image, Remove the reference image | T (show it) | [Drawing](#drawing) |
| Objects, Palette, Properties, Preview, Tiles to paint with | | Opens or closes each panel |
| Screen guide | Shift+G | In maps |
| Mark the cells in front | | In maps |
| The texture in mode 7... | Ctrl+7 | In textures |

**Animation**

| Option | Key | What it does |
|---|---|---|
| Previous frame, Next frame | `,`, `.` | |
| Play it | Space | |
| Onion skin | O | Traces the previous frame |
| Trace the next frame too | | |
| Duplicate the frame | Ctrl+D | Into the next sprite |
| Animation from this sprite | | Starts an animation at the chosen sprite |
| Remove the animation | | The sprites stay |

**Help > About zxv-gfx** tells the version.

## The panels

**Palette.** The 16 colours. A click with the left button: that button's
colour; with the right one, the other's. Below are the two chosen ones. In
a screen, a double-click on a colour changes it.

**Properties**, depending on the tab:

| Tab | What it has |
|---|---|
| Sprites | Width and height, 1 to 1024 |
| Tiles | How many there are; **Add a tile** and **Remove this tile** |
| Maps | Width and height in cells, whether it uses 8 × 8 or 16 × 16 tiles, **Wraps** and the screen guide |
| Textures | The side, **Wraps**, **Colour outside** and **Colour 8 is transparent** |
| Screens | The mode and the border; **Standard colours** |

In all of them, **Create** makes the object of the chosen slot and
**Delete** removes it.

**Preview.** The object at its own size, with the **Scale** you give it (1
to 8). Sprites can be **animated**: the chosen one and those after it, or
the whole animation, with how many **frames** (1 to 64) and how long **each
one** lasts, in sixtieths of a second (1 to 60). Tiles are shown repeated
3 × 3, to see whether they match, and textures, 2 × 2. Textures also have
the **View as a mode 7 floor** button.

**Tiles to paint with** appears with maps: see [Maps](#maps).

## All the keys

| Key | What it does |
|---|---|
| P, L, R, E, F, K, S | Pen, line, box, ellipse, flood fill, pick a colour (in a map, the stamp) and select |
| Shift+R, Shift+E | Filled box and filled ellipse |
| Shift, while drawing | Lines at 45 degrees, squares and circles; with the pen, joins with the previous stroke |
| M, Shift+M | Left-right and top-bottom symmetry |
| X | Swaps the two colours |
| H, V | Flip horizontally and vertically |
| `[`, `]` | Turn left and right |
| Ctrl+cursor keys | Shift the picture |
| Ctrl+H | Replace the left colour with the right one |
| Enter, Esc | Drop what is selected where it is, or put it back |
| Del | Clear |
| Ctrl+A | Select all |
| Ctrl+X, Ctrl+C, Ctrl+V | Cut, copy and paste |
| Ctrl+Z, Ctrl+Y (or Ctrl+Shift+Z) | Undo and redo |
| G, Shift+G | The grid and the screen guide |
| T | Show or hide the reference image |
| Ctrl++, Ctrl+-, Ctrl+0 | Zoom in, zoom out and fit |
| Ctrl+7 | The texture in mode 7 |
| `,`, `.` | Previous and next frame |
| Space | Play the animation |
| O | Onion skin |
| Ctrl+D | Duplicate the frame |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | New, open, save and save as |
| Ctrl+I, Ctrl+E | Import an image and export as PNG |

With the mouse: the wheel with Ctrl zooms in and out, and the middle button
drags the view.

## What goes in the file and what does not

The `.gfx` holds the graphics, and nothing else: it is what the machine
loads. What belongs to the editor it remembers on this PC, for each file:
the animations, the screen guide of each map and the reference image of
each object. If you take the `.gfx` to another PC, the graphics go whole,
but those other things have to be set again.

The status bar tells how much all the graphics of the file would take in
the machine's memory, to know whether they fit.

## From the command line

```
zxv-gfx [FILE.gfx]
```

Opens that file. With `--lang es` or `--lang en` it speaks that language
(otherwise, the system's); `--help` and `--version`, the usual.

For scripts and tests, `--screenshot CAPTURE.png [--section N] [--object N]`
opens the file, saves the window (with tab N, 0 to 5, and object N of that
tab chosen) and exits. That is how the captures of this page were made.
