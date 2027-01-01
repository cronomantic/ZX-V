**English** · [Español](../../es/sdk/assembly.md)

# System calls in assembly

The 59 routines the ZX-V ROM offers to programs, with the register each piece
of data goes in. The [reference](reference.md) covers them in depth, with their C
functions; here is what you need to call them from a `.S`, and the questions that
come up at the start: where the cursor is, how to move the screen up, how to
print a number.

To build and run your first program, start with
[Writing in assembly](README.md#writing-in-assembly).

**Contents**

- [How to call a routine](#how-to-call-a-routine)
- [Without the SDK headers](#without-the-sdk-headers)
- [The calls](#the-calls): [system and time](#system-and-time),
  [screen and text](#screen-and-text),
  [keyboard and gamepads](#keyboard-and-gamepads), [sound](#sound),
  [files](#files), [folders](#folders),
  [clock and language](#clock-and-language),
  [ending and running others](#ending-and-running-others), [drawing](#drawing),
  [sprites and maps](#sprites-and-maps), [mode 7](#mode-7)
- [What needs no call](#what-needs-no-call)
- [Recipes](#recipes): [printing at a position](#printing-at-a-position),
  [a number](#printing-a-number),
  [a cursor and a terminal](#a-cursor-and-a-terminal),
  [moving the screen up](#moving-the-screen-up),
  [whether a key is down](#whether-a-key-is-down),
  [saving and loading a file](#saving-and-loading-a-file),
  [drawing a sprite](#drawing-a-sprite)

## How to call a routine

Put the data in `a0`, `a1`, `a2`... and use `ZXV_CALL` with the number of the
routine. The result, if there is one, comes back in `a0`:

```asm
    li a0, 10                       # column
    li a1, 5                        # row
    ZXV_CALL(ZXV_API_TEXT_AT)
```

`ZXV_CALL` and the constants are in `zxv.h` (`zxv_gfx.h`, which includes it, also
brings those of the graphics engine). The macro reads the address of the routine
from the table at `0x2000_0000` and jumps to it.

**Which registers are lost.** A routine may change the ones on the left, whatever
it does:

| Lost in every call | Kept |
|---|---|
| `a0`–`a7`, `t0`–`t6`, `ra` | `s0`–`s11`, `sp`, `gp`, `tp` |

Three rules follow from that:

- Whatever you have to remember from one call to the next (the column, a counter)
  goes in an `s` register or in memory.
- The data is set again for every call: `a0` and `a1` do not have the same value
  afterwards.
- A routine of yours that calls another one keeps `ra` on the stack when it starts
  and gets it back before `ret`. If it uses `s` registers, those too. The stack
  moves in steps of 16 bytes.

**Errors.** The calls that can fail return a negative number in `a0`: a
`bltz a0, ...` is enough. The list is in
[Error codes](reference.md#error-codes).

**Texts** are in UTF-8 and end in a zero byte: write them with `.asciz`
and put them in `.section .rodata`, not among the code: a text with an odd length
misaligns the instructions after it, and some linkers give an error
(`can't relax section`).

**The addresses** of 32-bit data must be multiples of 4, and those of 16-bit data,
of 2. A misaligned `lw` stops the program: put `.balign 4` before your tables.

## Without the SDK headers

If you would rather not use `zxv.h`, the macro is all you need. The numbers are
the ones in the tables below:

```asm
    .macro ZXV_CALL n
    lui  t0, 0x20000                # the table, at 0x20000000
    lw   t0, 4*(\n)(t0)             # the address of routine n
    jalr t0
    .endm

    .text
    .globl _start
_start:
    addi sp, sp, -16
    sw   ra, 12(sp)

    li   a0, 7                      # clear the screen to white
    ZXV_CALL 6
    li   a0, 12                     # column 12, row 10
    li   a1, 10
    ZXV_CALL 54
    la   a0, hello
    ZXV_CALL 9                      # print the text
wait:
    ZXV_CALL 1                      # wait for the next frame
    ZXV_CALL 10                     # a0 = key, or -1
    bltz a0, wait

    li   a0, 0                      # back to BASIC: all went well
    lw   ra, 12(sp)
    addi sp, sp, 16
    ret

    .section .rodata
hello:
    .asciz "Hello!"
```

**Link with `zxv.ld`** here too. Your program starts at `0x2003_4000`, and all the
memory from there on is yours. If you give the address yourself, with `-Ttext`,
the linker may put up to 4 KB of header and padding in front, and that area looks
as if it could not be used: it is not reserved, your own file takes it up. The
commands are in [Writing in assembly](README.md#writing-in-assembly).

## The calls

In the **Takes** column, each register has the name that piece of data has in the
reference, which is where the link of each call goes. A dash in **Returns** means
that `a0` brings nothing useful.

They are in every machine, except the ones marked (0.2), which came with that
version of the specification, and 55, which came with ROM 0.6.0. Calling one that
your ROM does not have does nothing, and returns a negative number.

### System and time

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 0 | [`ZXV_API_VERSION`](reference.md#zxv_api_version) | The version of the machine | – | `major << 16 \| minor`: `0x10000` is 1.0 |
| 1 | [`ZXV_API_WAIT_VBLANK`](reference.md#zxv_wait_vblank) | Waits for the next frame (60 per second) | – | – |
| 2 | [`ZXV_API_SET_FRAME_HOOK`](reference.md#zxv_set_frame_hook) | Sets a routine of yours that is called in every frame | `a0` = `fn`: its address; 0 removes it | – |
| 3 | [`ZXV_API_TIME_US`](reference.md#zxv_time_us) | The time in microseconds | – | The counter, 32 bits, unsigned |

The routine of call 2 ends in `ret` and keeps the `s` registers, like any other;
it may use the rest. It runs in an interrupt: keep it short, and do not use call 1
in it.

### Screen and text

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 4 | [`ZXV_API_SET_MODE`](reference.md#zxv_set_mode) | Changes the mode and clears the screen | `a0` = `mode`: 0 (256 × 192) or 1 (512 × 384) | – |
| 5 | [`ZXV_API_SET_PAGE`](reference.md#zxv_set_page) | Chooses the page that is shown | `a0` = `page`: 0 or 1 | – |
| 6 | [`ZXV_API_CLS`](reference.md#zxv_cls) | Clears the drawing page and takes the cursor to the top left | `a0` = `color`: 0–15 | – |
| 7 | [`ZXV_API_PLOT`](reference.md#zxv_plot) | Draws a pixel | `a0` = `x`<br>`a1` = `y`<br>`a2` = `color` | – |
| 8 | [`ZXV_API_PRINT_CHAR`](reference.md#zxv_print_char-zxv_print_str) | Prints a character and moves the cursor on | `a0` = `c`: its code. 10 or 13, next row; 8 deletes the previous one | – |
| 9 | [`ZXV_API_PRINT_STR`](reference.md#zxv_print_char-zxv_print_str) | Prints a text | `a0` = `s`: its address | – |
| 53 | [`ZXV_API_TEXT_COLORS`](reference.md#zxv_text_colors-zxv_text_at) | The colours of the text | `a0` = `ink`<br>`a1` = `paper` | – |
| 54 | [`ZXV_API_TEXT_AT`](reference.md#zxv_text_colors-zxv_text_at) | Takes the cursor to a cell | `a0` = `col`: 0–31 (0–63 in mode 1)<br>`a1` = `row`: 0–23 (0–47) | – |

**There is no call that tells you where the cursor is**, only the one that sets
it: see [A cursor and a terminal](#a-cursor-and-a-terminal).

### Keyboard and gamepads

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 10 | [`ZXV_API_KEY_GET`](reference.md#zxv_key_get) | The next key pressed; it does not wait | – | Its code, or −1 if there is none |
| 11 | [`ZXV_API_JOY_READ`](reference.md#zxv_joy_read) | The buttons of a gamepad | `a0` = `n`: 0–3 | One bit per button, 1 if pressed |

The codes of the most used keys:

| Code | Key | Code | Key |
|---|---|---|---|
| 13 | Enter | `0xF04F` | → |
| 8 | Backspace | `0xF050` | ← |
| 9 | Tab | `0xF051` | ↓ |
| 27 | Esc | `0xF052` | ↑ |

The ones that type give the code of their character (`'a'`, `'A'`, `0xF1` for
`ñ`). The buttons of the gamepad: right 1, left 2, down 4, up 8 and fire 1, 16;
the others are in [its entry](reference.md#zxv_joy_read).

### Sound

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 12 | [`ZXV_API_AY_WRITE`](reference.md#zxv_ay_write) | Writes to a register of the sound chip | `a0` = `reg`: 0–15 the first AY, 16–31 the second<br>`a1` = `val`: 0–255 | – |
| 13 | [`ZXV_API_BEEPER_EVENT`](reference.md#zxv_beeper_event) | Moves the speaker | `a0` = `level`: 0 low, anything else high | – |
| 51 | [`ZXV_API_AY_EVENT`](reference.md#zxv_ay_event) | Like 12, at a given time | `a0` = `t_us`: the time, on the clock of call 3<br>`a1` = `reg`<br>`a2` = `val` | – |
| 55 | [`ZXV_API_BEEPER_EVENT_AT`](reference.md#zxv_beeper_event_at) | Like 13, at a given time | `a0` = `t_us`<br>`a1` = `level` | – |

### Files

Names are texts that end in zero, such as `"SD:data.bin"` or `"data.bin"` (on the
current drive and folder; see [Paths](reference.md#paths)).

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 14 | [`ZXV_API_FILE_OPEN`](reference.md#zxv_file_open) | Opens a file | `a0` = `name`<br>`a1` = `flags`: the sum of read 1, write 2, create 4, empty it 8 and append 16 | The number of the file, or an error |
| 15 | [`ZXV_API_FILE_READ`](reference.md#zxv_file_read-zxv_file_write) | Reads | `a0` = `f`: its number<br>`a1` = `buf`: where to<br>`a2` = `n`: how many bytes | The bytes read (0 at the end), or an error |
| 16 | [`ZXV_API_FILE_WRITE`](reference.md#zxv_file_read-zxv_file_write) | Writes | `a0` = `f`<br>`a1` = `buf`: where from<br>`a2` = `n` | The bytes written, or an error |
| 17 | [`ZXV_API_FILE_CLOSE`](reference.md#zxv_file_close) | Closes | `a0` = `f` | 0, or an error |
| 18 | [`ZXV_API_FILE_LOAD`](reference.md#zxv_file_load) | Loads a whole file, without opening it | `a0` = `name`<br>`a1` = `addr`: where to<br>`a2` = `max`: the room there is | Its size, or an error |
| 21 | [`ZXV_API_FILE_SEEK`](reference.md#zxv_file_seek) | Changes the position | `a0` = `f`<br>`a1` = `off`: how much, signed<br>`a2` = `whence`: 0 from the start, 1 from where it is, 2 from the end | The new position, or an error |
| 22 | [`ZXV_API_FILE_STAT`](reference.md#zxv_file_stat) | The details of a file or folder | `a0` = `name`<br>`a1` = `e`: 72 bytes of yours | 0, or an error |
| 23 | [`ZXV_API_FILE_REMOVE`](reference.md#zxv_file_remove-zxv_file_rename) | Deletes a file or an empty folder | `a0` = `name` | 0, or an error |
| 24 | [`ZXV_API_FILE_RENAME`](reference.md#zxv_file_remove-zxv_file_rename) | Renames or moves | `a0` = `from`<br>`a1` = `to` | 0, or an error |

The 72 bytes of calls 22 and 29: the name, ending in zero, at the start; the size,
32 bits at 64 (`ZXV_DE_SIZE`); and the attributes, 32 bits at 68 (`ZXV_DE_ATTR`),
with bit 0 set if it is a folder.

### Folders

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 25 | [`ZXV_API_DIR_MAKE`](reference.md#zxv_dir_make) | Creates a folder | `a0` = `name` | 0, or an error |
| 26 | [`ZXV_API_DIR_CHANGE`](reference.md#zxv_dir_change) | Changes the current folder | `a0` = `name` | 0, or an error |
| 27 | [`ZXV_API_DIR_CURRENT`](reference.md#zxv_dir_current) | Tells which one is the current one | `a0` = `buf`: where to<br>`a1` = `len`: the room there is; 256 is always enough | The length, or an error |
| 28 | [`ZXV_API_DIR_OPEN`](reference.md#zxv_dir_open) | Opens a folder to see what is in it | `a0` = `name`: 0, the current one | The number of the folder, or an error |
| 29 | [`ZXV_API_DIR_READ`](reference.md#zxv_dir_read) | The next thing in it | `a0` = `d`: its number<br>`a1` = `e`: 72 bytes of yours | 1, 0 if nothing is left, or an error |
| 30 | [`ZXV_API_DIR_CLOSE`](reference.md#zxv_dir_close) | Closes the folder | `a0` = `d` | 0, or an error |

### Clock and language

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 48 | [`ZXV_API_CLOCK_GET`](reference.md#zxv_clock_get-zxv_clock_set) | The date and the time | `a0` = `c`: 8 bytes of yours | 0, or an error if the clock is not set |
| 49 | [`ZXV_API_CLOCK_SET`](reference.md#zxv_clock_get-zxv_clock_set) | Sets the clock | `a0` = `c`: the 8 bytes | 0, or an error |
| 50 | [`ZXV_API_LANG_SET`](reference.md#zxv_lang_get-zxv_lang_set) | Changes the language of the machine | `a0` = `lang`: two letters; `0x7365` is "es" and `0x6E65`, "en" | 0, or an error |

The 8 bytes: the year (16 bits), the month, the day, the hour, the minutes, the
seconds and the day of the week (1 is Monday). The language is read without a call,
at `0x2000_0720` (32 bits).

### Ending and running others

The usual way to end is `ret`, with 0 in `a0` and the `s` registers and the stack
as they were at the start. These first two work from anywhere, also from inside a
routine.

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 19 | [`ZXV_API_EXIT_TO_BASIC`](reference.md#zxv_exit_to_basic) | Ends the program | `a0` = `code`: 0 if all went well | Does not return |
| 20 | [`ZXV_API_REPORT_ERROR`](reference.md#zxv_report_error) | Ends with a message of yours | `a0` = `code`<br>`a1` = `msg`: the text | Does not return |
| 31 | [`ZXV_API_ZXV_EXEC`](reference.md#zxv_exec) | Runs another program | `a0` = `name`<br>`a1` = `result`: 4 bytes of yours, for what it returns | 0, or an error if it could not run |

### Drawing

Coordinates are signed numbers: what falls outside is clipped.

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 32 | [`ZXV_API_GFX_TARGET`](reference.md#zxv_gfx_target) | Draws in a bitmap instead of on the screen | `a0` = `b`: 0, the drawing page | – |
| 33 | [`ZXV_API_GFX_DRAW_PAGE`](reference.md#zxv_gfx_draw_page) | Chooses the page for drawing and printing | `a0` = `page`: 0 or 1 | – |
| 34 | [`ZXV_API_GFX_CLIP`](reference.md#zxv_gfx_clip) | Draws nothing outside a rectangle | `a0` = `x0`<br>`a1` = `y0`<br>`a2` = `x1`<br>`a3` = `y1`: the bottom right corner, not included | – |
| 43 | [`ZXV_API_GFX_LINE`](reference.md#zxv_gfx_line) | A line | `a0` = `x0`<br>`a1` = `y0`<br>`a2` = `x1`<br>`a3` = `y1`<br>`a4` = `c`: the colour | – |
| 44 | [`ZXV_API_GFX_RECT`](reference.md#zxv_gfx_rect) | A filled rectangle | `a0` = `x`<br>`a1` = `y`<br>`a2` = `w`: the width<br>`a3` = `h`: the height<br>`a4` = `c` | – |
| 45 | [`ZXV_API_GFX_TRI`](reference.md#zxv_gfx_tri) | A filled triangle | `a0` = `p`: 6 numbers of 16 bits, x and y of each vertex<br>`a1` = `c` | – |
| 46 | [`ZXV_API_GFX_POLY`](reference.md#zxv_gfx_poly) | A filled polygon | `a0` = `p`: the vertices, likewise<br>`a1` = `n`: how many, 3–64<br>`a2` = `c` | – |
| 47 | [`ZXV_API_GFX_CIRCLE`](reference.md#zxv_gfx_circle) | A circle | `a0` = `x`<br>`a1` = `y`<br>`a2` = `r`: the radius<br>`a3` = `c`<br>`a4` = `fill`: 0, just the outline | – |
| 56 | [`ZXV_API_GFX_PATTERN`](reference.md#zxv_gfx_pattern) (0.2) | Fills the shapes with a pattern | `a0` = `pat`: 8 bytes, one per row; 0, plain colour<br>`a1` = `paper`: the other colour, or −1 to leave it out | – |

### Sprites and maps

The structures (`zxv_bitmap`, `zxv_tilemap`) go by their address; where each field
is, in [The structures in assembly](reference.md#the-structures-in-assembly).

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 35 | [`ZXV_API_GFX_BLIT`](reference.md#zxv_gfx_blit) | Copies a piece of a bitmap: from (`sx`, `sy`), `w` wide and `h` high, to (`x`, `y`) | `a0` = `src`<br>`a1` = `sx`<br>`a2` = `sy`<br>`a3` = `w`<br>`a4` = `h`<br>`a5` = `x`<br>`a6` = `y`<br>`a7` = `flags`: 1 and 2, mirrors; 4, without colour 8 | – |
| 36 | [`ZXV_API_SPR_PREPARE`](reference.md#zxv_spr_prepare) | Prepares a sprite from a piece of a bitmap: from (`sx`, `sy`), `w` wide and `h` high | `a0` = `src`<br>`a1` = `sx`<br>`a2` = `sy`<br>`a3` = `w`<br>`a4` = `h`<br>`a5` = `buf`: where it goes; 0, just tells its size | The bytes it takes, or 0 if it cannot |
| 37 | [`ZXV_API_SPR_DRAW`](reference.md#zxv_spr_draw) | Draws a sprite | `a0` = `spr`<br>`a1` = `x`<br>`a2` = `y`<br>`a3` = `flags`: mirrors<br>`a4` = `colors`: 16 bytes to change the colours, or 0 | – |
| 52 | [`ZXV_API_SPR_DRAW_SCALED`](reference.md#zxv_spr_draw_scaled) | Draws it in another size | `a0` = `spr`<br>`a1` = `x`<br>`a2` = `y`<br>`a3` = `w`<br>`a4` = `h`<br>`a5` = `flags`<br>`a6` = `colors` | – |
| 38 | [`ZXV_API_SPR_COLLIDE`](reference.md#zxv_spr_collide) | Tells whether two sprites touch | `a0` = `a`: one<br>`a1` = `ax`<br>`a2` = `ay`<br>`a3` = `b`: the other<br>`a4` = `bx`<br>`a5` = `by` | 1 if they touch, 0 if not |
| 39 | [`ZXV_API_MAP_DRAW`](reference.md#zxv_map_draw) | Draws a piece of a tile map: what there is from (`mx`, `my`), in a rectangle of the screen | `a0` = `m`<br>`a1` = `mx`<br>`a2` = `my`<br>`a3` = `x`<br>`a4` = `y`<br>`a5` = `w`<br>`a6` = `h`<br>`a7` = `filter`: 0, all the cells | – |
| 40 | [`ZXV_API_MAP_CELL`](reference.md#zxv_map_cell) | Which cell is at a point of the map | `a0` = `m`<br>`a1` = `px`<br>`a2` = `py` | The cell |

### Mode 7

| No. | Constant | What it does | Takes | Returns in `a0` |
|---|---|---|---|---|
| 41 | [`ZXV_API_M7_DRAW`](reference.md#zxv_m7_draw) | Draws a plane with a texture | `a0` = `t`: the texture<br>`a1` = `l`: the lines<br>`a2` = `y`: the first one<br>`a3` = `n`: how many | – |
| 42 | [`ZXV_API_M7_CAMERA`](reference.md#zxv_m7_camera) | Works out the lines for a camera | `a0` = `l`: where they go<br>`a1` = `n`<br>`a2` = `c`: the camera | – |
| 57 | [`ZXV_API_M7_DRAW_MAP`](reference.md#zxv_m7_draw_map) (0.2) | Draws a plane with a tile map | `a0` = `m`<br>`a1` = `l`<br>`a2` = `y`<br>`a3` = `n`<br>`a4` = `out`: the colour outside, or −1 | – |
| 58 | [`ZXV_API_M7_AFFINE`](reference.md#zxv_m7_affine) (0.2) | Works out the lines to rotate and zoom | `a0` = `l`: where they go<br>`a1` = `n`<br>`a2` = `a`: the rotation | – |

## What needs no call

Many things have no routine because reading or writing an address is enough. The
most useful ones:

| Address | Constant | With | What it is |
|---|---|---|---|
| `0x2000_0402` | `ZXV_V_BORDER` | `sb` | The colour of the border |
| `0x2000_0404` | `ZXV_V_SCROLL_X` | `sh` | Which column of the page is shown on the left |
| `0x2000_0406` | `ZXV_V_SCROLL_Y` | `sh` | Which line of the page is shown at the top |
| `0x2000_0480` | `ZXV_PALETTES` | `sh` | The 16 colours, 16 bits each |
| `0x2000_0510` | `ZXV_I_KEYMAP` | `lbu` | The keys that are down now, one bit each |
| `0x2000_0540` | `ZXV_I_JOY0` | `lhu` | Gamepad 1, with the bits of call 11 |
| `0x2000_0548` | `ZXV_I_MOUSE_X` | `lh` | How far the mouse has moved; the y axis, at 54A |
| `0x2000_0700` | `ZXV_SV_FRAMES` | `lw` | How many frames have gone by |
| `0x2000_0720` | `ZXV_SV_LANG` | `lw` | The language of the machine |
| `0x2000_4000` | `ZXV_VRAM0_BASE` | `sw`, `sb` | Video page 0 |
| `0x2001_C000` | `ZXV_VRAM1_BASE` | `sw`, `sb` | Video page 1 |

**Video memory.** Each byte is two pixels: the left one, in the 4 low bits. There
are no attributes: every pixel has its own colour.

| | Mode 0 | Mode 1 |
|---|---|---|
| Text cells | 32 × 24 | 64 × 48 |
| Bytes per line of pixels | 128 | 256 |
| Bytes per row of text | 1,024 | 2,048 |
| End of page 0 | `0x2000_A000` | `0x2001_C000` |

Pixel (x, y) is at `page + y × bytes per line + x / 2`. All the registers are in
the reference: [video](reference.md#video-registers),
[input](reference.md#input-registers), [sound](reference.md#sound-registers) and
[system variables](reference.md#system-variables).

## Recipes

These are routines to copy into your program and call with `call`. They use the
names of `zxv.h`; without the headers, put the numbers of the tables.

### Printing at a position

```asm
# Prints a text at a cell: a0 = column, a1 = row, a2 = text.
print_at:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    mv s0, a2                       # a2 is lost in the call
    ZXV_CALL(ZXV_API_TEXT_AT)
    mv a0, s0
    ZXV_CALL(ZXV_API_PRINT_STR)
    lw s0, 8(sp)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

### Printing a number

There is no call for this: the digits come from dividing by 10, from the last one
to the first.

```asm
# Prints the number in a0 in decimal, unsigned.
print_num:
    addi sp, sp, -32
    sw ra, 28(sp)
    addi t1, sp, 16                 # the digits, backwards
    sb zero, 0(t1)
    li t2, 10
.Ldigit:
    remu t3, a0, t2
    divu a0, a0, t2
    addi t3, t3, '0'
    addi t1, t1, -1
    sb t3, 0(t1)
    bnez a0, .Ldigit
    mv a0, t1
    ZXV_CALL(ZXV_API_PRINT_STR)
    lw ra, 28(sp)
    addi sp, sp, 32
    ret
```

### A cursor and a terminal

The machine does not tell you where the next character will go. Keep the column
and the row yourself, and place the text with call 54 before each character. That
way you can also draw a cursor in that cell: a space with the colours swapped.

This whole program is a terminal: it prints what you type in mode 1, with a
cursor, Enter and Backspace, and moves the screen up when it gets to the bottom.
Esc returns to BASIC.

```asm
#include "zxv.h"

#define MODE    1
#define COLS    64                  /* in mode 0: 32 and 24 */
#define ROWS    48

    .text
    .globl _start
_start:
    li a0, MODE
    ZXV_CALL(ZXV_API_SET_MODE)
    li s0, 0                        # s0 = column
    li s1, 0                        # s1 = row

.Lnext:
    li a0, 7                        # the cursor: white ink, black paper
    li a1, 0
    call cell
.Lwait:
    ZXV_CALL(ZXV_API_WAIT_VBLANK)
    ZXV_CALL(ZXV_API_KEY_GET)
    bltz a0, .Lwait
    mv s2, a0                       # s2 = the key
    li a0, 0                        # remove the cursor: black on white
    li a1, 7
    call cell

    li t0, 27
    beq s2, t0, .Lexit
    li t0, 13
    beq s2, t0, .Ldown
    li t0, 8
    beq s2, t0, .Lback
    li t0, ' '
    bltu s2, t0, .Lnext             # other keys that do not type
    li t0, 0xF000
    bgeu s2, t0, .Lnext             # the cursor keys, F1...

    mv a0, s0
    mv a1, s1
    ZXV_CALL(ZXV_API_TEXT_AT)
    mv a0, s2
    ZXV_CALL(ZXV_API_PRINT_CHAR)
    addi s0, s0, 1
    li t0, COLS
    bne s0, t0, .Lnext              # if the row is full, on to the next
.Ldown:
    li s0, 0
    addi s1, s1, 1
    li t0, ROWS
    bne s1, t0, .Lnext
    addi s1, s1, -1                 # it was the last: move the screen up
    li a0, 0
    mv a1, s1
    ZXV_CALL(ZXV_API_TEXT_AT)
    li a0, 10
    ZXV_CALL(ZXV_API_PRINT_CHAR)
    j .Lnext
.Lback:
    beqz s0, .Lnext                 # at the start of the row, nothing
    addi s0, s0, -1                 # the cursor covers the letter
    j .Lnext
.Lexit:
    li a0, 0
    ZXV_CALL(ZXV_API_EXIT_TO_BASIC)

# Fills the cell (s0, s1): a0 = ink, a1 = paper.
cell:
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

**The last column.** When you print in it, the text does not go down yet: it waits
for the next character, as on the Spectrum. That is why you can fill the whole
screen, down to the last cell, without moving it up.

> Up to 1.3.0, printing in the last cell of the screen did move it up. On a machine
> that has not been updated, this terminal would move it up when the cursor gets
> there: if you want it to work on those too, set `COLS` to 63.

### Moving the screen up

There are three ways, from the easiest to the fastest:

**1. Let the ROM do it.** A line feed (code 10, with call 8) with the cursor on the
last row moves the whole screen up and leaves the bottom row blank, in the paper
colour. It is what the terminal above does.

**2. Moving the video memory.** It lets you keep some rows still, such as a status
bar. The numbers are those of mode 0; the ones for mode 1 are in the table.

```asm
# Moves the mode 0 screen (page 0) up one row of text.
scroll_up:
    li t0, 0x20004000               # row 0
    li t1, 0x20004400               # row 1
    li t2, 0x2000A000               # the end of the screen
.Lcopy:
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
    bltu t1, t2, .Lcopy
    li t3, 0x77777777               # clear the last one, to white (7)
.Lclear:
    sw t3, 0(t0)
    addi t0, t0, 4
    bltu t0, t2, .Lclear
    ret
```

| | Mode 0 | Mode 1 |
|---|---|---|
| Row 0 | `0x2000_4000` | `0x2000_4000` |
| Row 1 | `0x2000_4400` | `0x2000_4800` |
| The end | `0x2000_A000` | `0x2001_C000` |
| Row *n* | `0x2000_4000 + n × 1024` | `0x2000_4000 + n × 2048` |

To move just some rows, change the three addresses: the first one, the next one and
the end of the last.

**3. Without copying anything.** The `ZXV_V_SCROLL_Y` register says which line of
the page is shown at the top. Add 8 to it and the picture moves up one row. It wraps
around: the row that leaves at the top appears at the bottom, so it has to be
cleared.

```asm
# Moves the mode 0 picture (page 0) up one row without moving memory.
scroll_hw:
    li t0, ZXV_V_SCROLL_Y
    lhu t1, 0(t0)
    slli t2, t1, 7                  # the row that leaves at the top:
    li t3, ZXV_VRAM0_BASE           # line x 128 bytes
    add t2, t2, t3
    addi t1, t1, 8
    li t3, 192
    bltu t1, t3, .Lok
    li t1, 0                        # after line 191, line 0
.Lok:
    sh t1, 0(t0)
    li t4, 1024                     # clear it: now it is the bottom one
    add t4, t4, t2
    li t3, 0x77777777
.Lrow:
    sw t3, 0(t2)
    addi t2, t2, 4
    bltu t2, t4, .Lrow
    ret
```

In mode 1, 384 instead of 192, 2048 instead of 1024 and an `slli` of 8. From then
on, row *f* of the screen is row `(f + scroll / 8) mod 24` for call 54 (`mod 48` in
mode 1). Do not mix it with the first way, which moves the whole page.

**When to do it.** Right after call 1, the system is still reading the screen (up to
1.5 ms in mode 0 and 6 ms in mode 1). If you move it then, a half-moved frame may be
seen; the next one is right. For a game, use
[two pages](graphics.md#pages-and-double-buffering).

### Whether a key is down

Call 10 gives the keys as they are pressed, which is what you want for typing. To
move something while a key is held, look at whether it is down now. Here keys go by
their HID code, which is the low part of the codes of the cursor keys: `0x4F` →,
`0x50` ←, `0x51` ↓, `0x52` ↑, `0x2C` space, from `0x04` (A) to `0x1D` (Z).

```asm
# a0 = HID code of a key. Returns 1 in a0 if it is down, 0 if not.
key_down:
    li t0, ZXV_I_KEYMAP             # 32 bytes, one bit per key
    srli t1, a0, 3
    add t0, t0, t1
    lbu t0, 0(t0)
    andi a0, a0, 7
    srl a0, t0, a0
    andi a0, a0, 1
    ret
```

### Saving and loading a file

To load a whole file, call 18 is enough. To write one you have to open it, write
and close it, and check whether anything failed: there may be no card.

```asm
# Saves a2 bytes from a1 in the file a0 (creates it, or replaces it all).
# Returns in a0 the bytes written, or a negative error.
save_file:
    addi sp, sp, -16
    sw ra, 12(sp)
    sw s0, 8(sp)
    sw s1, 4(sp)
    sw s2, 0(sp)
    mv s0, a1                       # s0 = where from
    mv s1, a2                       # s1 = how many
    li a1, ZXV_O_WRITE | ZXV_O_CREATE | ZXV_O_TRUNC
    ZXV_CALL(ZXV_API_FILE_OPEN)
    bltz a0, .Lend                  # it could not be opened
    mv s2, a0                       # s2 = the number of the file
    mv a1, s0
    mv a2, s1
    ZXV_CALL(ZXV_API_FILE_WRITE)
    mv s1, a0                       # what was written, or the error
    mv a0, s2
    ZXV_CALL(ZXV_API_FILE_CLOSE)
    bltz a0, .Lend                  # closing can fail too
    mv a0, s1
.Lend:
    lw s2, 0(sp)
    lw s1, 4(sp)
    lw s0, 8(sp)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret

# Loads the file a0 at a1, where a2 bytes fit.
# Returns in a0 its size, or a negative error.
load_file:
    addi sp, sp, -16
    sw ra, 12(sp)
    ZXV_CALL(ZXV_API_FILE_LOAD)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

If it returns fewer bytes than you asked to save, the card is full. An open file
stays open until you close it: there is room for 8.

### Drawing a sprite

A sprite is prepared once, at the start, and drawn as many times as needed. In the
picture, colour 8 is the transparent one. You have to include `zxv_gfx.h`, which
works in a `.S` since 1.4.0.

```asm
    .section .rodata
    .balign 4
ball:                               # 8 x 8: 4 bytes per row, the left
    .word 0x88AAAA88                # pixel in the digit on the right;
    .word 0x8AAAAAA8                # A = bright red, 8 = nothing
    .word 0xAAAAFFAA
    .word 0xAAAAFFAA
    .word 0xAAAAAAAA
    .word 0xAAAAAAAA
    .word 0x8AAAAAA8
    .word 0x88AAAA88
bitmap:                             # a zxv_bitmap
    .word ball
    .half 4, 8, 8, 0                # bytes per row, width, height and a 0

    .bss
    .balign 4
sprite:
    .skip ZXV_SPR_SIZE(8, 8)

    .text
# Prepares the sprite. Once, at the start.
ball_init:
    addi sp, sp, -16
    sw ra, 12(sp)
    la a0, bitmap
    li a1, 0                        # from the corner of the picture
    li a2, 0
    li a3, 8                        # width and height
    li a4, 8
    la a5, sprite
    ZXV_CALL(ZXV_API_SPR_PREPARE)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret

# Draws it at a0 = x, a1 = y.
ball_draw:
    addi sp, sp, -16
    sw ra, 12(sp)
    mv a2, a1
    mv a1, a0
    la a0, sprite
    li a3, 0                        # no mirrors
    li a4, 0                        # with its own colours
    ZXV_CALL(ZXV_API_SPR_DRAW)
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

To move it you have to draw the background again in every frame: the
[`asmsprite`](../../../sdk/examples/asmsprite/asmsprite.S) example does it with a map
and double buffering, and
[Sprites and maps in assembly](README.md#sprites-and-maps-in-assembly) explains how
to fill in its structures.
