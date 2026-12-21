**English** · [Español](../../es/sdk/README.md)

# Native programs (SDK)

A **native program** (`.zxv`) is a program written in C or in RISC-V
assembly and compiled for the machine's own processor. It runs at full
speed, has the whole machine to itself and can do everything BASIC does and
more: games with dozens of sprites, digitised sound, your own file formats.

This guide takes you from installing the tools to distributing a finished
program. The complete list of functions, constants and formats is in the
[API reference](reference.md), the graphics engine has its own page,
[Graphics](graphics.md), and the optional libraries for games (maths,
input, saving, fonts, 3D...) another: [The SDK libraries](libraries.md).

**Contents**

- [Native programs or BASIC?](#native-programs-or-basic)
- [Installing the tools](#installing-the-tools)
- [Building and running the examples](#building-and-running-the-examples)
- [Your first program](#your-first-program)
- [How a program works](#how-a-program-works)
- [The screen, colours and text](#the-screen-colours-and-text)
- [Graphics: drawing, sprites and tile maps](#graphics-drawing-sprites-and-tile-maps)
- [Sound](#sound)
- [Keyboard, joystick and mouse](#keyboard-joystick-and-mouse)
- [Files on the SD card](#files-on-the-sd-card)
- [Timing and the frame loop](#timing-and-the-frame-loop)
- [Writing in assembly](#writing-in-assembly)
- [Debugging](#debugging)
- [Making it fast](#making-it-fast)
- [Distributing your program](#distributing-your-program)
- [What the 1.x versions promise](#what-the-1x-versions-promise)

## Native programs or BASIC?

Use **BASIC** when you want to try ideas quickly, learn, or write programs
that are mostly text, menus or simple games. BASIC on ZX-V already has
sprites, tile maps, sound and files, and you change a line and run it
again in a second.

Use a **native program** when you need:

- **Speed.** C runs many times faster than BASIC: the CPU does about 2.4
  million cycles per frame (60 frames per second).
- **Control.** Your own data structures, fixed-point maths, your own sound
  engine, your own file formats.
- **Size.** Up to almost 240 KB for code and data, with all the memory of the
  machine at your disposal while the program runs.

The price is that you write in C on your computer, compile, and then load
the result into the machine or the emulator. Many people do both: they try
an idea in BASIC and then write the finished game in C.

There is a third way: **compiling BASIC** with [ZX Basic](../zxbasic.md),
which turns a BASIC program into a `.zxv` about 90 times faster than in the
machine's BASIC.

**If you know the Spectrum:** a `.zxv` is like a machine code program
loaded with `LOAD "" CODE` and started with `RANDOMIZE USR`, but in C, with a
32-bit processor and a library of system routines you call like normal C
functions.

## Installing the tools

You need three things:

1. **A GCC cross-compiler for RISC-V** (`riscv64-unknown-elf-gcc`). Despite
   the "64" in its name, it also builds the 32-bit code ZX-V uses.
2. **Python 3**, for the tools that turn the compiled program into a `.zxv`
   and convert images.
3. **The SDK itself**: the `sdk` folder of the
   [ZX-V repository](../../../sdk). Clone or download the repository; the
   commands in this guide are run from its top folder.

Optionally:

- **picolibc**, the standard C library for small machines, if you want
  `printf`, `fopen`, `malloc` and friends (see
  [Two ways to write C](#two-ways-to-write-c)).
- **GDB** for RISC-V, to debug with breakpoints (see [Debugging](#debugging)).
- **The emulator** to run your programs on your computer (see
  [The emulator](../emulator.md)). The `zxv-cli` version without a window is
  handy for quick, automatic tests.

### Linux (Debian, Ubuntu)

```sh
sudo apt install gcc-riscv64-unknown-elf picolibc-riscv64-unknown-elf python3 make
# optional, for debugging:
sudo apt install gdb-multiarch
```

These are the packages the project's own automatic builds use on Ubuntu
24.04.

### Windows

The easiest way is the **SDK tools kit for Windows**, a zip with everything
you need. There is nothing else to install:
- the RISC-V compiler, with picolibc;
- `make` and a shell;
- Python with Pillow, for the SDK tools.

1. Download `zxv-toolchain-windows-x64.zip` from its
   [download page](https://github.com/cronomantic/ZX-V/releases/tag/toolchain-1)
   and unzip it anywhere, for example in `C:\zxv-toolchain`.
2. Add its `bin` folder to the `PATH`. You can do it for good, in
   *System settings > Environment variables*, or just for the open terminal:

   ```powershell
   $env:PATH = "C:\zxv-toolchain\bin;$env:PATH"
   ```

The commands in this guide work the same in PowerShell, in `cmd` or in the
VS Code terminal. With the kit every example builds, `files` included. The
kit changes rarely and is separate from the ZX-V versions: its download page
says which version of each tool it carries.

**With MSYS2.** If you already use [MSYS2](https://www.msys2.org/), in its
**UCRT64** terminal:

```sh
pacman -S mingw-w64-ucrt-x86_64-riscv64-unknown-elf-toolchain \
          mingw-w64-ucrt-x86_64-python make
# optional, for debugging (the kit has no GDB):
pacman -S mingw-w64-ucrt-x86_64-gdb-multiarch
```

Run the commands of this guide in that same terminal. MSYS2 has no picolibc
package. So with it you can build every example except `files`, and your
programs have to do without the standard C library. That is the usual case:
all the other examples work like that, the Estela game included.

### macOS

There is no tested recipe for macOS yet. Homebrew's `riscv64-elf-gcc`
package should work if it includes the 32-bit `ilp32` libraries; its
commands start with `riscv64-elf-` instead of `riscv64-unknown-elf-`, so
build with `make -C sdk CROSS=riscv64-elf-`.

### Checking the installation

```sh
riscv64-unknown-elf-gcc --version
python3 --version
```

## Building and running the examples

From the top folder of the repository:

```sh
make -C sdk
```

This compiles every example in `sdk/examples/` and leaves the programs in
`sdk/build/`: `hello.zxv`, `graphics.zxv`, `estela.zxv`, and so on (and next to
each one, the `.elf` file with the debugging information). Without
picolibc (MSYS2 does not have it; the Windows kit does), `make` says so and
builds the others, leaving out `files`.

| Example | What it shows |
|---|---|
| [`hello`](../../../sdk/examples/hello/hello.c) | The first steps: text through the system routines, drawing straight into video memory and a note on the sound chip |
| [`asmhello`](../../../sdk/examples/asmhello/asmhello.S) | A program in assembly, with no C: the system routines through `ZXV_CALL`, the gamepad register and a system variable ([Writing in assembly](#writing-in-assembly)) |
| [`graphics`](../../../sdk/examples/graphics/graphics.c) | The graphics engine: a scrolling tile map, bouncing sprites that collide, a spinning polygon, and a rotating "mode 7" floor with scaled sprites, all double-buffered |
| [`scroll`](../../../sdk/examples/scroll/scroll.c) | Hardware scrolling over a 1024-pixel-wide field, drawing only the column that comes in, and parallax with the line table |
| [`digital`](../../../sdk/examples/digital/digital.c) | Digitised sound: 8 kHz samples played through the volume of a sound chip channel |
| [`files`](../../../sdk/examples/files/files.c) | The standard C library with the SD card: `fopen`, `fprintf`, `fgets`, `opendir`, `malloc`... (needs picolibc) |
| [`boardtest`](../../../sdk/examples/boardtest/boardtest.c) | The board test: `OUT_INFO` (output and screen), the clock, a file written and read back, the keyboard, gamepads and mouse live, the sound chip's two stereo channels and, with P, the palettes with the per-line table |
| [`estela`](../../../sdk/examples/estela) | **Estela**, a complete shoot'em up: three stages, bosses, music and effects on both sound chips, keyboard and joystick, a high score on the card; its graphics (`.gfx`) and music (`.pt3`) can be changed without compiling ([its README](../../../sdk/examples/estela/README.md)) |
| [`route128`](../../../sdk/examples/route128) | **Route 128**, a racing game: a pseudo-3D road with bends and blind crests, painted line by line, and the scenery and traffic as scaled sprites; three stages against the clock; its graphics (`.gfx`) and music (`.pt3`) can be changed without compiling ([its README](../../../sdk/examples/route128/README.md)) |
| [`mine`](../../../sdk/examples/mine) | **The Mine**, a digging game: boulders and diamonds that fall and roll, creatures that follow the walls, growing moss and twelve caves bigger than the screen, with smooth scrolling; the rules, kept apart, are also tested on the PC ([its README](../../../sdk/examples/mine/README.md)) |
| [`street`](../../../sdk/examples/street) | **Street Justice**, a street brawler: fighters drawn with the engine from a skeleton in poses, depth, grabs, thugs that take turns to attack and a boss in each of the three stages ([its README](../../../sdk/examples/street/README.md)) |
| [`umbra`](../../../sdk/examples/umbra) | **Umbra**, a 3D maze in the dark: raycast walls, mode 7 floor and ceiling, lamp fog and shadows that chase you; its levels are maps in `umbra.gfx` ([its README](../../../sdk/examples/umbra/README.md)) |
| [`keep`](../../../sdk/examples/keep) | **The Keep**, a top-down dungeon adventure: four floors of rooms, enemies, keys, treasures and a sorcerer; its floors are maps in `keep.gfx`, and the music and effects are editable files ([its README](../../../sdk/examples/keep/README.md)) |
| [`chess`](../../../sdk/examples/chess) | **ZXV Chess**, chess against the machine, with four levels, or for two players: all the FIDE rules except threefold repetition, the mouse, and the engine kept apart, which is also tested on the PC; the pieces are PNG images you can edit ([its README](../../../sdk/examples/chess/README.md)) |
| [`gonesilent`](../../../sdk/examples/gonesilent) | **Gone Silent**, a 3D adventure: solid polygons with dithered shading drawn back to front, pixel-art sprites for the creatures and items (made by scripts and compressed at build time), two palettes through the line table, a motion tracker, a map and a saved game ([its README](../../../sdk/examples/gonesilent/README.md)) |
| [`fases`](../../../sdk/examples/fases) | Banks: two stages, each with its code bank (what moves) and its data bank (the background, in hidden VRAM), loaded from the `.zxv` itself when the stage starts; built with `zxvbanks.py` |
| [`player`](../../../sdk/examples/player/player.c) | Music and effects with the `zxv_music.h` library: a player for `.zxm`, PT3, TurboSound, PT2, STC, ASC, PSG and VGM modules and AYFX effect banks, with the registers of both AY chips on screen |
| [`samples`](../../../sdk/examples/samples/samples.c) | The twelve sample channels: a looped sine that moves from one side to the other, a string in 8 bits and in ADPCM (with an IMA encoder you can copy), a chord with all 12 at once, direct mode (the DAC) and interpolation |
| [`gfxedit`](../../../sdk/examples/gfxedit) | **The graphics editor**: sprites, tiles, maps and textures in `.gfx` files, with the mouse ([in the graphics guide](graphics.md#the-graphics-editor-on-the-machine-gfxedit)) |

To run one, the machine loads it from its SD card or from the `EXT:`
drive:

- **In the desktop emulator (`zxv`)**, open the file with File > Open
  (Alt+O) or drag it onto the window. The emulator offers to copy it to the
  card and loads it.
- **In any emulator or on the real machine**, copy the `.zxv` to the SD
  card (in the desktop emulator, the card is the folder `ZX-V` in your
  Documents) and type in BASIC:

  ```
  LOAD "graphics"
  ```

  The `.zxv` extension is optional. In the web version, upload the file with
  File > The SD card first.
- **On the board, from the PC**, without taking the card out: with a
  USB-serial adapter on the J5 header, `zxv-link-gui` (or `zxv-link` on the
  command line, or **ZX-V: Run on the board** in VS Code) sends the program
  and runs it, from the card or from the `EXT:` drive, a folder on the PC
  that the machine reads like a disk. See [Loading programs from the PC
  (J5)](../hardware/firmware.md#loading-programs-from-the-pc-j5) and [The
  EXT: drive](../hardware/firmware.md#the-ext-drive).

The examples are also built into the machine, on the `ROM:` drive:
`LOAD "ROM:graphics"` works on a new machine without copying anything.

## Your first program

Create a folder for your program, next to the repository or anywhere you
like, and save this as `hello.c`:

```c
#include "zxv_api.h"

int main(void)
{
    zxv_cls(7);                                 /* clear the screen to white */
    zxv_print_str("Hello from C!\n");
    zxv_print_str("Press a key to go back to BASIC.");

    for (int x = 0; x < 256; x++)               /* a red line across the screen */
        zxv_plot(x, 100, 2);

    while (zxv_key_get() < 0)                   /* wait for a key... */
        zxv_wait_vblank();                      /* ...one frame at a time */
    return 0;
}
```

Compile it (change `SDK` to where the `sdk` folder is):

```sh
SDK=../ZX-V/sdk
riscv64-unknown-elf-gcc -march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb -mabi=ilp32 \
    -Os -g -Wall -Wextra -std=gnu11 -ffreestanding -fno-builtin \
    -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -I$SDK/include \
    -nostdlib -nostartfiles -static -T $SDK/zxv.ld -Wl,--gc-sections \
    -Wl,--no-warn-rwx-segments \
    $SDK/crt0.S $SDK/zxvlib.c hello.c -lgcc -o hello.elf
python3 $SDK/tools/elf2zxv.py hello.elf hello.zxv
```

The first command compiles and links your program for ZX-V's processor
into `hello.elf`. The second turns it into `hello.zxv`, the file the
machine loads. Copy `hello.zxv` to the SD card and type `LOAD "hello"`:

- `zxv_cls(7)` clears the screen with colour 7 (white).
- `zxv_print_str` writes text at the text cursor, which starts at the top
  left; `\n` moves to the next line.
- `zxv_plot(x, y, colour)` sets one pixel. The screen is 256 × 192 pixels,
  with (0, 0) at the top left.
- `zxv_key_get()` returns the next key typed, or −1 if there is none.
  `zxv_wait_vblank()` waits for the next frame (1/60 of a second) so the
  loop does not spin for nothing.
- When `main` returns 0, you are back in BASIC with the report `0 OK`.

### A Makefile for your project

Typing those commands every time is tedious. This `Makefile` does it for
you (`make` builds, `make clean` deletes what was built):

```make
# Where the ZX-V SDK is (the sdk folder of the repository).
SDK     ?= ../ZX-V/sdk
CROSS   ?= riscv64-unknown-elf-
PYTHON  ?= python3
NAME    := hello
SOURCES := hello.c
STACK_MIN := 6144

CFLAGS  := -march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb -mabi=ilp32 \
           -Os -g -Wall -Wextra -std=gnu11 -ffreestanding -fno-builtin \
           -fno-tree-loop-distribute-patterns -ffunction-sections -fdata-sections -I$(SDK)/include
LDFLAGS := -nostdlib -nostartfiles -static -T $(SDK)/zxv.ld -Wl,--gc-sections \
           -Wl,--no-warn-rwx-segments -Wl,--defsym=__zxv_stack_min=$(STACK_MIN)

$(NAME).zxv: $(NAME).elf
	$(PYTHON) $(SDK)/tools/elf2zxv.py $< $@

$(NAME).elf: $(SOURCES) $(SDK)/crt0.S $(SDK)/zxvlib.c
	$(CROSS)gcc $(CFLAGS) $(LDFLAGS) $(SDK)/crt0.S $(SDK)/zxvlib.c $(SOURCES) -lgcc -o $@

clean:
	rm -f $(NAME).elf $(NAME).zxv
```

Add your other `.c` files to `SOURCES`. The command lines must start with
a tab, not spaces. `STACK_MIN` is the stack your program needs, in bytes
(6 KB if not given, since SDK 0.13.0): if the program grows so much that it
does not leave it, it does not link and says so, instead of a variable
getting corrupted while playing. `elf2zxv.py` says how much is left when
it finishes.

## How a program works

### From `LOAD` to `main`

When you type `LOAD "hello"`, the machine:

1. reads the `.zxv` and checks it (a signature and a checksum, so a damaged
   file is never run);
2. copies the program to the start of the **user RAM** (address
   `0x2003_4000`) and fills its uninitialised variables with zeros;
3. sets the video mode written in the file (0 unless you choose another, see
   [Distributing](#distributing-your-program)) and clears the screen (or
   keeps the loading screen, if the program has one in its mode);
4. jumps to `crt0.S`, the tiny piece of start-up code the SDK adds, which
   calls your `main`.

Your program uses the stack the system was already using, at the top of
the user RAM, and grows down from there.

### Going back to BASIC

There are two ways to finish:

- **Return from `main`.**
- **Call `zxv_exit_to_basic(code)`** from anywhere, however deep.

The number you return (or pass as `code`) tells BASIC how it went. **0 means
success**: BASIC shows `0 OK, 0:1`. Any other number means an error, and
BASIC shows it in a `W` report: `W Native code error (3), 0:1`. To explain
the error in words, end with **`zxv_report_error(code, message)`**: BASIC
shows your message instead of its own, followed by the code if it is not 0.

```c
if (zxv_file_load("level1.dat", level, sizeof(level)) < 0)
    zxv_report_error(1, "Cannot load level1.dat");   /* W Cannot load level1.dat (1), 0:1 */
```

In every case the program's memory now belongs to BASIC again, so any BASIC
program that was in memory is gone. BASIC also puts the screen back to
normal (page 0, mode 0, no scroll) and silences the sound chips, but it is
good manners to leave things tidy yourself.

If your program crashes (for example, it reads from a forbidden address),
the machine also goes back to BASIC, with the report
`W Native code error, 0:1`. **Ctrl+Alt+Delete** stops a program that hangs:
it restarts the whole machine, as if switched off and on, and goes back to
BASIC without a report.

A native program cannot start another one: every program is loaded at the
same address, so `zxv_exec` returns `ZXV_E_ACCESS` when a `.zxv` calls it.
Only BASIC launches programs.

### Memory

| Area | Address | Size | Use |
|---|---|---|---|
| User RAM | `0x2003_4000` – `0x2006_FFFF` | 240 KB | Your code, data and stack |
| Video page 0 | `0x2000_4000` | 96 KB | The screen (see [graphics](graphics.md)) |
| Video page 1 | `0x2001_C000` | 96 KB | A second screen, for double buffering |
| System area | `0x2000_0000` | 16 KB | Registers of the screen, sound and input; system variables |
| ROM | `0x1004_0000` | 512 KB | BASIC and the system routines (read only) |

- The program and its variables go at the bottom of the user RAM, the stack
  at the top. Leave room for the stack: the system only checks there are
  4 KB free when it loads the program. 32 KB, what picolibc leaves, is a
  comfortable amount (another one with `-Wl,--defsym=__zxv_stack=BYTES` when
  linking, since 1.0: see [how the SDK lays out a program](reference.md#how-the-sdk-lays-out-a-program)). With `STACK_MIN` in the Makefile (above), the program
  does not link if it does not leave that stack; and
  [`zxv_stack_unused`](reference.md#zxv_stack_unused) tells you, while
  playing, how much has never been used: what your `STACK_MIN` has to
  spare.
- In mode 0 each video page only shows its first 24 KB; the other 72 KB of
  each page are free RAM if you need more space (unless you use the large
  scrolling fields of [graphics](graphics.md#hardware-scrolling)). That is
  144 KB on top of the user RAM, and the SDK gives it to you with one word:

  ```c
  ZXV_VRAM0_DATA static int32_t heights[4601];    /* behind page 0 */
  ZXV_VRAM1_DATA static uint8_t music[48 * 1024]; /* behind page 1 */
  ```

  They start at zero, like any variable without an initial value, and cannot
  have another one (they are not in the file: the compiler rejects it). They
  suit large tables, sprite banks and whatever you load from the card: The
  Keep keeps its sprites, tiles and music there. Two conditions: the program
  runs in mode 0 and leaves `VSIZE` at 0 (set it yourself at the start: it
  may come from another program), because mode 1 and the large scrolling
  field use the whole page. And don't mix it with hand-made pointers to the
  same area: they would overwrite each other. Route 128 and Umbra did so
  (`SPARE0`, `SPARE1`) until they moved to the macros; Route 128, with both
  its areas full.

  If your program switches to mode 1 now and then (some high-resolution
  menus, say) and back to 0, whatever was behind the pages is lost: note it
  when you change mode and make or load it again before using it. Things
  used at different times can share the space with a `union`. For example,
  a buffer where a game synthesises its sounds at the start and the levels
  it unpacks afterwards, at the start of each stage:

  ```c
  ZXV_VRAM1_DATA union {
      int8_t sounds[24000];                   /* only at the start */
      uint8_t levels[4][12288];               /* afterwards */
  } page1;
  ```
- The 72 KB above the user RAM belong to the system: touching them stops
  your program.

### The rules of the machine

The same program has to work on the emulator and on the real machine. For
that:

1. Use only the system routines (the API), the ZX-V registers and memory.
   The chip ZX-V is built on has other devices (timers, DMA, ...); they are
   not part of the machine and your program must not touch them.
2. Synchronise with the frame (`zxv_wait_vblank`), never by counting
   instructions: the real processor and the emulator do not run at exactly
   the same speed.
3. Do not write to the **visible** video page just after a frame starts,
   while the system is still sending it to the screen (see
   [double buffering](graphics.md#pages-and-double-buffering)).
4. To return to BASIC, `main` must keep the registers `s0`–`s11`, as any C
   function does. In assembly, take care of it yourself.

Run your program in the emulator with `--strict` (or Options > Strict mode
in `zxv`): it warns about almost every broken rule.

### Two ways to write C

**Without the standard C library** (the usual way, and the one the
examples use): you link `zxvlib.c`, which only provides `memcpy`, `memset`,
`memmove` and `memcmp` (the compiler may call them by itself to copy
structures). You have the headers that come with the compiler
(`<stdint.h>`, `<stddef.h>`, `<stdbool.h>`, `<stdarg.h>`...) and the ZX-V
headers:

| Header | Contents |
|---|---|
| `zxv_api.h` | The system routines as C functions: screen, text, keys, joystick, sound, files, clock, mouse |
| `zxv_gfx.h` | The graphics engine: bitmaps, sprites, tile maps, mode 7 and shapes (includes `zxv_api.h`) |
| `zxv_gfxfile.h` | Reading `.gfx` graphics files (with `gfxfile.c`; see [Graphics](graphics.md#reading-a-gfx-file-in-c)) |
| `zxv_music.h` | Tracker music and sound effects (with `sdk/music`; see [Sound](#tracker-music-and-sound-effects)) |
| `zxv_math.h`, `zxv_input.h`, `zxv_save.h`, `zxv_font.h`, `zxv_texts.h`, `zxv_3d.h`... | The optional libraries in `sdk/lib`: fixed-point maths, keyboard and gamepad, saving, fonts, the texts of an adventure, 3D and more (see [The SDK libraries](libraries.md)) |
| `zxv.h` | Addresses, registers and constants (included by `zxv_api.h` and `zxv_gfx.h`) |

There is no `printf` or `malloc`: you print with `zxv_print_str` and keep
your data in global or static arrays. `float`, `double` and 64-bit
integers work (the compiler adds the routines from `libgcc`), but the
processor has no floating-point unit, so they are slow; games use integers
and fixed point.

**With the standard C library** (picolibc): you can use `printf`,
`fopen`, `fgets`, `opendir`, `malloc`, `time` and most of the C library.
`zxvc.c` connects it to the machine. You compile with `--specs=picolibc.specs`
instead of `-nostdlib`, and with `zxvc.c` instead of `zxvlib.c`:

```sh
riscv64-unknown-elf-gcc -march=rv32imac_zicsr_zifencei_zba_zbb_zbs_zbkb_zcb -mabi=ilp32 -Os \
    --specs=picolibc.specs -nostartfiles -static -T $SDK/zxv.ld -I$SDK/include \
    -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--no-warn-rwx-segments \
    $SDK/crt0.S $SDK/zxvc.c my_program.c -o my_program.elf
```

The program grows (the `files` example takes 14 KB; 6.7 KB with
`-DPICOLIBC_INTEGER_PRINTF_SCANF`, a `printf` without decimals). Details in
[the reference](reference.md#the-standard-c-library-picolibc).

## The screen, colours and text

The screen has two modes:

| Mode | Pixels | Text (8 × 8 characters) |
|---|---|---|
| 0 | 256 × 192 | 32 columns × 24 rows |
| 1 | 512 × 384 | 64 columns × 48 rows |

Programs start in mode 0 unless the `.zxv` says otherwise.
`zxv_set_mode(1)` changes the mode and clears the screen.

Each pixel is one of **16 colour numbers**: eight colours, and the same
eight brighter (add 8):

| Colour | Normal | Bright |
|---|---|---|
| Black | 0 | 8 |
| Blue | 1 | 9 |
| Red | 2 | 10 |
| Magenta | 3 | 11 |
| Green | 4 | 12 |
| Cyan | 5 | 13 |
| Yellow | 6 | 14 |
| White | 7 | 15 |

Colour 8 is the same black as 0, but the graphics engine uses it as
**transparent** in sprites and tiles.

These are the colours at start. Each number can be any other colour: each
remapping table has a palette of 16 RGB565 colours you can change
(`ZXV_PALETTE(t)`, `ZXV_RGB(r, g, b)`). That gives 16 colours per line and
up to 64 on screen; see [Graphics](graphics.md#colour-remapping).

This program draws all 16 and changes the colour of the **border**, the
frame around the picture:

```c
#include "zxv_gfx.h"

#define REG8(a) (*(volatile uint8_t *)(uintptr_t)(a))

int main(void)
{
    zxv_cls(0);                                 /* black screen */
    REG8(ZXV_V_BORDER) = 1;                     /* blue border */
    for (int c = 0; c < 16; c++)                /* one bar per color */
        zxv_gfx_rect(c * 16, 32, 16, 128, c);
    zxv_print_str("The 16 colors (8 is black too)");

    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    REG8(ZXV_V_BORDER) = 7;                     /* leave it as BASIC likes it */
    return 0;
}
```

The border is a **register**: a byte in the system area that you write
like any variable. Registers are applied at the start of the next frame.
The `zxv.h` header names them all (`ZXV_V_BORDER`, `ZXV_V_SCROLL_X`...);
see the [reference](reference.md#video-registers).

### Text

`zxv_print_str(s)` and `zxv_print_char(c)` write at the text cursor, in
cells of 8 × 8 pixels. When the text reaches the bottom, the screen scrolls
up.

- `zxv_text_at(col, row)` moves the cursor. Columns and rows count from 0
  at the top left: 32 × 24 in mode 0, 64 × 48 in mode 1. `zxv_cls` and
  `zxv_set_mode` also put it back at the top left.
- `zxv_text_colors(ink, paper)` chooses the colours: each character is drawn
  in `ink` on a cell filled with `paper`. Every program starts with black on
  white, and the machine puts them back that way when it ends.
- Strings are UTF-8, as your C source is. Besides ASCII, the font has `©`
  and the Spanish letters `á é í ó ú ü ñ`, their capitals, `¿` and `¡`;
  any other character comes out as `?`. `\n` or `\r` starts a new line
  and `\b` deletes the previous character.

```c
#include "zxv_api.h"

int main(void)
{
    zxv_cls(1);                                 /* blue screen */
    zxv_text_colors(14, 1);                     /* bright yellow on blue */
    zxv_text_at(8, 10);                         /* column 8, row 10 */
    zxv_print_str("¡Hola, señor Núñez!");       /* UTF-8, accents included */

    zxv_text_colors(0, 7);                      /* black on white */
    zxv_text_at(0, 23);                         /* the bottom row */
    zxv_print_str("Press a key");
    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

That is enough for messages and tests. Games usually draw their own text:
Estela has a 5 × 7 font, with accents, in
[`draw.c`](../../../sdk/examples/estela/draw.c).

### Drawing

`zxv_plot` sets one pixel. For anything else use the graphics engine
(`zxv_gfx.h`): lines, rectangles, circles, triangles, polygons, sprites and
tile maps, all clipped to the screen so you can draw partly outside it.

```c
#include "zxv_gfx.h"

int main(void)
{
    zxv_gfx_rect(0, 0, 256, 192, 1);                    /* blue background */
    zxv_gfx_rect(16, 16, 64, 40, 6);                    /* yellow box */
    zxv_gfx_line(0, 191, 255, 100, 15);                 /* white line */
    zxv_gfx_circle(160, 48, 30, 10, 1);                 /* bright red disc */
    zxv_gfx_circle(160, 48, 36, 14, 0);                 /* yellow ring */

    static const int16_t tri[6] = { 40, 170, 90, 90, 140, 170 };
    zxv_gfx_tri(tri, 4);                                /* green triangle */

    static const int16_t star[10] = { 200, 100, 215, 160, 170, 122, 230, 122, 185, 160 };
    zxv_gfx_poly(star, 5, 13);                          /* cyan star (even-odd rule) */

    zxv_gfx_clip(0, 0, 128, 192);                       /* only the left half... */
    zxv_gfx_circle(128, 96, 20, 3, 1);                  /* ...so this is half a disc */
    zxv_gfx_target(0);                                  /* resets the clip */

    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

The video memory is also an ordinary array you can write to: 4 bits per
pixel, two pixels per byte, with the left pixel in the low half. The
[`hello`](../../../sdk/examples/hello/hello.c) example does it, and
[Graphics](graphics.md#the-video-memory) explains the format. For points
and lines, [`zxv_page.h`](reference.md#drawing-on-the-page-zxv_pageh) does
it for you, with its clip.

## Graphics: drawing, sprites and tile maps

The graphics engine in the ROM does the heavy work of a game:

- **Sprites** with transparency, mirrored, recoloured or scaled, and
  pixel-perfect collisions.
- **Tile maps** of 8 × 8 or 16 × 16 tiles, with priority, that scroll in
  any direction and repeat if you want.
- **Double buffering** with the two video pages, so nothing flickers.
- **Hardware scrolling** over fields up to four screens wide or tall,
  **raster effects** per line (parallax, split screens) and **colour
  remapping** (fades, colour cycling).
- **Mode 7**: a textured floor in perspective, like on the SNES.

All of it, with complete examples, is in [Graphics](graphics.md),
including how to convert your PNG images with
[`png2gfx.py`](graphics.md#images-from-png-files-png2gfxpy) and how to
make your game's logo from a TrueType font with
[`ttf2gfx.py`](graphics.md#titles-and-logos-from-truetype-fonts-ttf2gfxpy)
(since 1.0).

## Sound

ZX-V has a **beeper** (one bit, like the Spectrum's), **two AY-3-8912
sound chips**, the chip of the Spectrum 128, each with three square-wave
channels (A, B and C), a noise generator and volume envelopes, and **twelve
sample channels**, which play recorded sounds at any pitch, like the Paula
of an Amiga. The sound comes out in stereo: by default, on the AY chips,
channel A on the left, C on the right and B in the middle; each sample
channel has its own panning.

### The AY chip

You control an AY by writing its 16 registers with `zxv_ay_write(reg,
value)`. For the second chip, add `ZXV_AY2` (16) to the register number.
The main registers (all of them, with their values, in
[`zxv_ay_write`](reference.md#zxv_ay_write)):

| Register | Meaning |
|---|---|
| 0–1, 2–3, 4–5 | Tone period of channels A, B and C (12 bits: low byte, high 4 bits) |
| 6 | Noise period (0–31) |
| 7 | Mixer: bits 0–2 turn **off** the tone of A, B, C; bits 3–5 turn off the noise |
| 8, 9, 10 | Volume of A, B, C (0–15), or 16 to follow the envelope |
| 11–12 | Envelope period |
| 13 | Envelope shape (writing it restarts the envelope) |

The note's frequency is 1,773,447.5 / (16 × period) Hz. This program plays
an A on the first AY, an E on the second and a quarter of a second of
beeper:

```c
#include "zxv_api.h"

/* Tone period for a frequency: the AY's clock is 1,773,447.5 Hz,
 * divided by 16 and by the period. */
#define AY_PERIOD(hz) ((1773448 + 8 * (hz)) / (16 * (hz)))

static void wait_frames(int n)
{
    while (n--)
        zxv_wait_vblank();
}

/* A note on channel A of one AY (0 or ZXV_AY2 for the second one). */
static void note_a(int ay, int hz, int volume)
{
    int p = AY_PERIOD(hz);
    zxv_ay_write(ay + 0, p & 0xFF);             /* R0, R1: tone period of channel A */
    zxv_ay_write(ay + 1, p >> 8);
    zxv_ay_write(ay + 7, 0x3E);                 /* R7 mixer: tone A on, the rest off */
    zxv_ay_write(ay + 8, volume);               /* R8: volume of A, 0-15 */
}

int main(void)
{
    zxv_cls(7);
    zxv_print_str("A 440 Hz, then E 659 Hz on the\nsecond AY, then the beeper.");

    note_a(0, 440, 15);                         /* first AY: A4 */
    wait_frames(ZXV_FRAME_HZ / 2);              /* half a second */
    zxv_ay_write(8, 0);                         /* silence it */

    note_a(ZXV_AY2, 659, 15);                   /* second AY: E5 */
    wait_frames(ZXV_FRAME_HZ / 2);              /* half a second */
    zxv_ay_write(ZXV_AY2 + 8, 0);

    /* The beeper, with exact timing: 1 kHz for a quarter of a second.
     * Each event is played 2 ms after the time it is stamped with. */
    uint32_t start = zxv_time_us();
    for (int i = 0; i < 500; i++) {
        while (zxv_time_us() - start < (uint32_t)i * 500)
            ;
        zxv_beeper_event(i & 1);
    }
    zxv_beeper_event(0);
    wait_frames(5);
    return 0;
}
```

- `zxv_ay_write` puts each write in a queue that the sound system plays a
  few milliseconds later, in order. You never wait for the chip.
- The [`hello`](../../../sdk/examples/hello/hello.c) example uses an envelope
  (registers 11–13) for a note that fades away by itself.
- Estela's [`sound.c`](../../../sdk/examples/estela/sound.c) is a
  complete music and effects engine: music on the first AY, effects on the
  second.

### The beeper

There are two ways to move the speaker:

- **Directly:** write 0 or 1 to the `ZXV_S_BEEPER` register. Good enough
  for clicks and simple effects.
- **With a timestamp:** `zxv_beeper_event(level)` records the change with
  the current time, and the system plays it exactly 2 ms later
  (`ZXV_BEEP_LATENCY_US`). Your timing then does not depend on when the
  sound system gets round to it, which is what multi-channel beeper music
  needs.

### The sample channels

For recorded sounds (a voice, an explosion, an instrument) there are the
**twelve sample channels**. They play samples from the **sound memory**,
96 KB apart from your program's RAM, without keeping the CPU busy: you only
say which sample, at what pitch, how loud and on which side. They are mixed
with the AY chips and the beeper. There are three steps:

1. **Upload it:** `zxv_smp_upload(dest, src, bytes)` copies the sample
   from your RAM to the sound memory, from byte `dest` (the bytes, a
   multiple of 4).
2. **Describe it:** `zxv_smp_define(slot, address, format, samples, loop)`
   writes it into the **sample table** (256 slots): where it starts in the
   sound memory, its format (`ZXV_SMP_PCM8`, signed 8 bits, or
   `ZXV_SMP_ADPCM`, which takes a little over half), how many samples it has
   and from which one it starts again (the number of samples or more: no
   loop, it stops at the end).
3. **Play it:** `zxv_smp_play(channel, slot, step, volume, pan)` plays it
   on a channel (0–11) from the start. `zxv_smp_step(hz)` gives the step
   that makes a sample recorded at `hz` samples per second sound at its own
   pitch; twice that, an octave higher. The volume goes from 0 to 64 and the
   panning from 0 (left) to 255 (right), with 128 in the middle.

This program loads a sound recorded at 22,050 Hz, in signed 8 bits and
without a header (a sound editor such as Audacity exports it like that),
and plays it every time you press space:

```c
#include "zxv_api.h"

static int8_t thud[32768];

int main(void)
{
    int n = zxv_file_load("thud.raw", thud, sizeof thud);
    if (n < 0)
        zxv_report_error(n, "Cannot load thud.raw");
    zxv_smp_upload(0, thud, (n + 3) & ~3);          /* to the sound memory */
    zxv_smp_define(0, 0, ZXV_SMP_PCM8, n, n);       /* slot 0, no loop */
    for (int k = 0; k != 0x1B; k = zxv_key_get()) { /* until Esc */
        if (k == ' ')
            zxv_smp_play(0, 0, zxv_smp_step(22050), 64, 128);
        zxv_wait_vblank();
    }
    zxv_smp_stop(0);
    return 0;
}
```

- **Several at once:** each channel plays its own. To make several start on
  the same sample (a chord), get them ready with `zxv_smp_prepare` and start
  them together with `zxv_smp_start`.
- **While it plays**, `zxv_smp_write(channel, register, value)` changes its
  volume, panning or step, and `zxv_smp_stop` stops it.
- **In ADPCM**, a channel goes no higher than step 2 (an octave above how it
  was recorded); in 8 bits, any step.
- **With a `.zxm` song** playing, the song uploads its samples to the start
  of the sound memory and uses the first channels: `zxv_music_samples`
  chooses where its samples go, and `zxv_music_smp_fx` plays a sample of
  yours alongside the song (see [Music and
  effects](reference.md#music-and-effects)).

All the functions and the registers of a channel are in the
[reference](reference.md#sample-channels). The
[`samples`](../../../sdk/examples/samples/samples.c) example uses it all: a
chord with the twelve channels, ADPCM (with an encoder you can copy), direct
mode (an 8-bit DAC) and interpolation.

### Digitised sound

This is the old technique, the one Spectrum 128 games used, with the AY.
For recorded sounds, the [sample channels](#the-sample-channels) are
simpler and do not keep the CPU busy.

With the tone and noise of a channel turned off, its volume register *is*
the output: writing volumes fast enough plays a sampled sound.
`zxv_ay_event(time, reg, value)` queues a register write to sound at an
exact time (in the `zxv_time_us` clock, plus the same 2 ms), so you can
prepare samples ahead. The [`digital`](../../../sdk/examples/digital/digital.c)
example plays a sine wave at 8 kHz; Estela uses it for its explosions. The
queue holds 256 writes: 32 ms of sound at 8 kHz.

### Volume and stereo

The master volume (`ZXV_S_VOLUME`), the AY stereo (`ZXV_S_AY_STEREO`: mono,
ABC or ACB), the volume of the sample channels (`ZXV_S_SMP_VOLUME`) and
muting everything (`ZXV_S_AFLAGS`) are registers: their values are in
[Sound registers](reference.md#sound-registers).

Many channels at full volume at once can distort: lower `ZXV_S_VOLUME` or
the channel volumes.

### Tracker music and sound effects

The SDK music library ([`zxv_music.h`](../../../sdk/include/zxv_music.h),
in `sdk/music`) plays the own format of ZX-V, the modules of the Spectrum
trackers and the effects of the AY Sound FX Editor:

| Format | What it is |
|---|---|
| **ZXM** (`.zxm`) | The own format: a song for the two AY chips and up to 12 tracks on the sample channels ([below](#the-own-format-zxm-and-zxv-music)). MOD, S3M and XM modules are converted to it, and MIDI files with `zxv-music` |
| **PT3** | Pro Tracker 3.x and Vortex Tracker II, the most used format for AY music |
| **TurboSound** | Two PT3 in one file, one per AY: six voices |
| **PT2** | Pro Tracker 2 |
| **STC** | Sound Tracker 1.x (compiled modules) |
| **ASC** | ASC Sound Master 0.x and 1.x |
| **PSG** | A dump of the AY registers, step by step (the one many emulators record) |
| **VGM** (`.vgm`, `.vgz`) | What is written to the AY chips, with its timing (see below) |
| **AYFX** (`.afb`, `.afx`) | The effects of Shiru's [AY Sound FX Editor](https://shiru.untergrund.net/software.shtml): a bank or a single effect |

Spectrum modules play at their tempo of 50 steps per second, as they did
there, even though the machine runs at 60 frames: each step reaches the AY
at its own time through the timestamped queue, so the music neither speeds
up nor stutters. The registers it gives are the same as
[ZXTune](https://zxtune.bitbucket.io/)'s, step by step.

```c
#include "zxv_api.h"
#include "zxv_music.h"

static uint8_t song[0x10000], sfx[0x4000];

int main(void)
{
    int n = zxv_file_load("tune.pt3", song, sizeof song);
    zxv_music_play(song, n, ZXV_MUSIC_LOOP);
    n = zxv_file_load("effects.afb", sfx, sizeof sfx);
    zxv_music_sfx_bank(sfx, n);
    for (int k = 0; k != 0x1B; k = zxv_key_get()) {     /* until Esc */
        if (k == ' ')
            zxv_music_sfx_play(0, ZXV_MUSIC_SFX_AUTO);      /* effect 0 of the bank */
        zxv_music_update();
        zxv_wait_vblank();
    }
    zxv_music_stop();
    return 0;
}
```

- **`zxv_music_update()`** prepares the steps of the next 35 ms
  (`ZXV_MUSIC_AHEAD_US`): call it every frame, or at least that often.
  From the frame hook it also plays while the program is busy (loading a
  file, for example).
- **With other `zxv_ay_event`s** (digitised sound, for example), everything
  goes through the same queue, which must be in time order: a change with
  a time earlier than what is already in the queue waits for it to play.
  To mix them, `zxv_music_update_until(t)` prepares only the steps before
  `t`: call it before each of your changes, with its time, and start yours
  after what the music already has (`ZXV_MUSIC_AHEAD_US` ahead). While
  yours play, the music must not go past the last one:
  `zxv_music_update_until` instead of `zxv_music_update`. That is what
  [Estela](../../../sdk/examples/estela/sound.c) does with its explosions.
- **The AY chips:** a one-AY module plays on the first one (with
  `ZXV_MUSIC_AY2`, on the second); a TurboSound one, on both. By default
  effects go to the AY the music does not use, so they do not cut it.
  `zxv_music_sfx_channels` picks other channels, and an effect on a music channel
  covers it while it plays. The library only writes to the AY chips it
  uses: you can play on the other one yourself.
- **Memory:** the module and the bank have to stay where they are while
  they play (they are not copied); if the program moves them, it says so
  with `zxv_music_moved(module, bank)` and they keep playing. A PT3 fits in 64 KB; a TurboSound one,
  in 128.
- `zxv_music_get_info` gives the format, title and author of a module without
  playing it; `zxv_music_pause`, `zxv_music_playing` and `zxv_music_steps`
  (the 1/50 s steps played) complete the API.
- For the effects, `zxv_music_sfx_play_data(effect, size, channel)` plays a single
  effect (`.afx`) without a bank, `zxv_music_sfx_stop(channel)` stops one (all of
  them with `ZXV_MUSIC_SFX_AUTO`) and `zxv_music_sfx_playing(channel)` says whether one
  is playing. The details are in the [reference](reference.md#music-and-effects).

To use it, build your program with the files in `sdk/music`: in the
Makefile above, `SOURCES := hello.c $(wildcard $(SDK)/music/*.c)`. The
whole library takes about 37 KB; if you only use some formats (PT3 and
TurboSound, for example, about 14 KB),
[`ZXV_MUSIC_FORMATS`](reference.md#zxv_music_formats) leaves out the
players of the others. The
[`player`](../../../sdk/examples/player/player.c) example is a full player:
it walks the card, plays modules and effect banks and shows the registers
of both AY chips.

#### The tracker for the PC: `zxv-tracker`

To make the music, the emulator packages come with **`zxv-tracker`**, a
tracker for Windows and Linux (in the AppImage,
`./ZX-V-*.AppImage zxv-tracker`). It saves **`.zxm`** songs, with the
two AY chips and up to 12 sample tracks (the [own format](#the-own-format-zxm-and-zxv-music));
**PT3** modules, the ones Vortex Tracker and the Spectrum players use, when
they only use the AY chips; and **AYFX** effect banks. That is everything
this library plays. It sounds with the same code as the machine (the ULA's
synthesizer, with its AY chips and its sample channels), so what you hear
is what will play. It is free software under the MIT licence: its code is
in [`sdk/tools/tracker`](../../../sdk/tools/tracker), and that of the
machine's sound in [`sdk/sound`](../../../sdk/sound) (the same the Pico ULA
and the emulator build). It builds on its own with Qt 6 and SDL2 (`cmake -S sdk/tools/tracker -B build-tracker`). It
speaks Spanish or English, the system's language (or the one you ask for:
`zxv-tracker --lang es`).

![zxv-tracker with a demo song: one AY and four sample tracks](../../images/sdk-tracker-en.png)

- **Patterns:** on the left, the AY tracks, as in Vortex Tracker; on the
  right, the sample tracks. Each AY has, per row, the envelope period, the
  noise and, in each channel, the note, instrument, envelope shape,
  ornament, volume and an effect (1 and 2 the tone slides down and up,
  3 portamento, 4 and 5 the position in the instrument and in the ornament,
  6 vibrato, 9 and A the envelope, B the tempo). Each sample track has the
  note, the instrument (01-80), the volume (00-40) and two effects, with the
  MOD, S3M and XM letter and parameter. Notes are typed with the keyboard as
  a piano (Z S X D C... and Q 2 W 3 E...) and play as you type them; the
  rest, in hexadecimal. Select with Shift, copy, paste and transpose; undo
  has no practical limit. Clicking a track's name mutes it.
- **The song and positions:** the title, author, speed and tempo; how many
  AY chips it uses (none, one or two, a TurboSound: six voices) and how many
  sample tracks. Each position says how many rows it has and which pattern
  each AY and each sample track plays.
- **AY instruments** (tone, noise and envelope at each step, their offsets
  and the volume, with a graph of how a note sounds and templates to start
  from: flat note, kick, snare...) and **ornaments**, with a piano to hear
  them.
- **Samples:** imported from a WAV (8 or 16 bits, mono or stereo, with its
  loop if it has one), tuned so that a C-4 plays at the recording's pitch.
  You see the waveform and set the loop with the mouse; each one goes in
  8 bits or in ADPCM (a little over half the size), and a bar shows how much
  of the 96 KB of sound memory they take. If they don't fit, importing turns
  them into ADPCM and, if needed, halves their samples.
- **Sample instruments**, as in FastTracker 2: which sample each note plays
  (painted with the mouse), the volume and panning envelopes (up to 12
  points you drag, with their sustain point and their loop), the fadeout
  when the note is released and the auto-vibrato.
- **AYFX effects**, in their own tab: a bank with names, the frames of each
  effect (tone, noise, their periods and the volume), importing and
  exporting `.afx`.
- **Play** the song (F5), the position (F6) or from the cursor (F7), with
  the cursor following what plays and any tracks muted; and **export** the
  song to WAV.

![Sample instruments: the note map and the envelopes](../../images/sdk-tracker-ins-en.png)

It also opens Vortex Tracker and Pro Tracker 3 PT3 files (read and saved
again they sound the same) and, converted, MOD, S3M and XM files (like
[`zxv-music`](#the-own-format-zxm-and-zxv-music)); for one with more than
12 channels with notes, it asks which ones to keep, with the busiest ones
already ticked. And **MIDI** files (`.mid`), with a dialog: one row per channel, with
its notes and how many it plays at once, where you choose what it sounds
with (the AY voices, or the sample tracks with a WAV, a wave: sine, saw or
triangle, or its program's sound in a SoundFont), how many voices it gets
(or none), its AY instrument (by its
program's family, or a template), whether it goes an octave up or down and
whether it is the drums; plus the drum kit (a WAV for the kick, toms, snare,
hi-hats and cymbals, or whatever is missing, from the SoundFont), the
SoundFont, the grid, whether it goes at a PT3 tempo and how much
sound memory is left for `SAMPLE`. It shows what comes out (the voices and
tracks it uses, how much the samples take, the notes that don't fit, the
speed and the tempo)
and **Listen** plays it before converting it. What you choose is saved next
to the MIDI file, in `song.mid.json`: next time it starts from that, and
[`zxv-music`](#the-own-format-zxm-and-zxv-music) uses it too. If something could not
be carried over (two effects in the same row of a PT3, for example), it
warns when opening it. Saving keeps the song in its format: a PT3 stays a
PT3 while it only uses the AY chips, and if it no longer fits, it offers to
save it as `.zxm`. The songs and effects are played by C programs, with
this library, and by BASIC, with [`MUSIC` and `SFX`](../basic/reference.md#music).

The pattern keys (in the program, Help > Keys):

| Keys | What they do |
|---|---|
| Z S X D C V G B H N J M · Q 2 W 3 E R 5 T 6 Y 7 U | Notes, in the note column: two octaves from the chosen one |
| 1 or A | A note off (`R--` on the AY chips; `===`, release the note, on the sample tracks) |
| 0-9 and A-F | The rest, in hexadecimal (the AY instrument, 1 to 9 and A to V); a sample track's effect, with its letter |
| \* and / on the numeric keypad | One octave higher or lower |
| Arrows, Page Up, Page Down, Home and End · Tab | Move · to the next track |
| Shift and the arrows · Ctrl+C, Ctrl+X, Ctrl+V | Select · copy, cut and paste |
| Ctrl+↑ and Ctrl+↓ (with Shift, an octave) | Transpose the selection, or the track |
| Delete · Insert · Backspace | Clear · insert a row · remove it |
| F5 · F6 · F7 · F8 or Esc | Play the song · the position · from the cursor · stop |
| Scroll Lock | Follow what plays |
| Ctrl+Z · Ctrl+Y | Undo · redo |

In AY instruments, ornaments and effects, space or a click flips the
switches (T, N, E), Insert and Delete add and remove lines, and the volume
is painted by dragging the mouse along its bar; Enter plays the effect. In
the sample instruments' envelopes, a click adds a point, dragging moves it
and the right button removes it.

#### The own format (`.zxm`) and `zxv-music`

**`.zxm`** is ZX-V's music format: a song with up to six tracks of the two
AY chips and twelve of the sample channels, with a single tempo, which the
BASIC (`LOAD … MUSIC`) and `zxv_music_play` play. The AY tracks are those of
PT3 (its instruments and ornaments, byte for byte); the sample tracks have
their own instruments (with envelopes) and the effects of the sample
trackers (MOD, S3M, XM). `sdk/music/zxm_format.h` describes it. Since
1.0 it is version `ZXVMUS02`, which can grow and still play on earlier
machines.

You make one with [`zxv-tracker`](#the-tracker-for-the-pc-zxv-tracker), or
by converting a PT3, a TurboSound, a MOD, an S3M, an XM or a MIDI file with
**`zxv-music`**, which comes with the emulator:

```
zxv-music song.pt3 song.zxm
zxv-music song.xm song.zxm
```

A PT3 sounds the same, register by register. A TurboSound is converted if
its two modules move in step (as Vortex Tracker makes them): a `.zxm` has a
single tempo. A MOD (4 to 32 channels) carries over almost entirely: the
Amiga filter (`E0x`), inverting the loop (`EFx`) and stopping the song with
`F00` are lost. Samples that no pattern plays are left out; and if the
rest do not fit in the 96 KB of sound memory, the biggest go in ADPCM until
they fit, and if they still do not, also at half the rate (with less
treble); one that plays above 96 kHz (the ADPCM ceiling) does not go in
ADPCM without going at half the rate. An S3M or an XM carries over with its
samples (8 or 16 bits, signed or not; the XM's ping-pong loops, unrolled),
the XM's instruments (note map, envelopes, fade-out and auto-vibrato), the
volume column and almost every effect. Lost are the S3M's FM (AdLib), `S1x`, `SAx` and
`SFx`, and the XM's `E3x`, the vibrato speed in the volume column and the
ModPlug effects. Repeated track patterns are stored once. It says what it
could not carry over. The BASIC also plays a MOD, an S3M or an XM as it is
(`LOAD "song.xm" MUSIC`): it converts it when loading. And
[`zxv-tracker`](#the-tracker-for-the-pc-zxv-tracker) opens them to keep
editing them and save them as `.zxm`.

**More than 12 channels:** ZX-V has 12 sample channels. Of a module with
more channels that have notes, the converter keeps the 12 that play the most
notes in the song (each note counts as many times as its pattern plays; on a
tie, the one further left), in their order, and says so. Channels that only
play a few long notes (a bass, a pad) can lose to a busy drum channel: with
**`--channels`** you choose them yourself, with the numbers the tracker
shows (from 1), up to 12:

```
zxv-music --channels 1-8,11,13 song.xm song.zxm
```

`zxv-tracker` asks for them when opening it. The BASIC always chooses them
this way; to choose them yourself, convert it with `zxv-music` or
`zxv-tracker` and load the `.zxm`.

**Room for `SAMPLE`:** the song's samples and the
[`SAMPLE`](../basic/reference.md#sample) sounds share the 96 KB of sound
memory. With **`--free KB`**, `zxv-music` leaves that many KB free: the
samples that don't fit go in ADPCM, at half the samples or, if even that
fails, out; and it says how much they take and how much is left.

```
zxv-music --free 32 song.xm song.zxm
```

BASIC does this by itself when it loads a MOD, an S3M or an XM as it is,
but a `.zxm` is already converted: if it doesn't fit with the `SAMPLE`
sounds already loaded, it gives `4 Out of memory`. In `zxv-tracker`, the
bar in the samples tab shows how much they take.

**From MIDI:** `zxv-music` also converts a MIDI file (`.mid`, type 0 or 1)
into a song for the two AY chips and, if you ask for it, the sample tracks.
The machine doesn't read MIDI: you convert it on the PC and load the `.zxm`
(or the `.pt3`).

```
zxv-music song.mid song.zxm
zxv-music --grid 4 song.mid song.pt3
```

- **The grid:** the rows per quarter note are the fewest (2, 3, 4, 6, 8, 12
  or 16; with 3, 6 and 12, triplets) that catch almost every note start;
  with `--grid N`, the ones you say. Each note starts and ends on the
  nearest row, and it says how many it had to move.
- **The tempo:** the speed and the tempo so that each row lasts what it
  does in the MIDI file, with the step close to 1/50 s, which is what the AY
  instruments are made for. Tempo changes go through the speed (steps per
  row): they may come out approximate, and it says so.
- **The voices:** six, those of the two AY chips. The drums (channel 10) get
  two: the kick and the toms with tone, and the snare, the hi-hats and the
  cymbals with noise. The other channels get one each (first the bass and
  the melody, then the ones that play the most notes), and the spare ones go
  to the channels that play chords. The notes of a chord that don't fit are
  not played (the middle ones are lost), nor is a channel left without a
  voice; it says so.
- **The instruments:** the `zxv-tracker` templates, by General MIDI family:
  pluck for pianos and guitars; attack and decay for strings, brass, basses
  and pads; vibrato for flutes; flat note for organs and synth leads. The
  drums, with kick, snare, hi-hat and a longer noise for the cymbals.
- **The rest:** each note's velocity, the volume (CC7) and the expression
  (CC11) give the volume column, with the loudest note at 15; the sustain
  pedal (CC64) lengthens the notes; notes outside the range move up or down
  an octave.
- **Pitch bend:** notes bend, with their range (RPN 0; if it isn't given,
  two semitones): in each row, the pitch moves towards the one at the end of
  the row. On the AY, with the PT3 slide; on the samples, with the pitch
  effects. It goes row by row: a very fast curve comes out in steps.
- **How long it lasts:** whole bars, up to the end of the last note or the
  end of the MIDI file if it comes later (one made to loop ends on its bar),
  and then it starts again.
- **With samples** (if the settings ask for it): a channel plays on the
  sample tracks with a WAV of your own, tuned so that its key (the one the
  WAV says, or the one you give, or middle C) plays at its rate, or with a
  one-cycle wave the converter makes (sine, saw or triangle). It gets up to
  12 tracks, like the AY's: each note's volume goes from 0 to 64, the
  panning (CC10) is followed too and a note that comes a little late gets
  its delay (`EDx`). The drums, with a kit of five WAVs (kick, toms, snare,
  hi-hats and cymbals): each key goes to its own, the toms tuned by key, and
  whatever has no WAV, with the AY's noise. If the samples don't fit in the
  96 KB of sound memory (or in what `--free` leaves), the biggest go in ADPCM
  and, if even that fails, at half the rate; it says so.
- **With a SoundFont** (`.sf2`, your own: ZX-V doesn't ship one): a channel
  takes the sound of its General MIDI program from it, in the zone of the
  middle key of its notes (one sample per channel: no layers, envelopes or
  filters), and the kit takes whatever has no WAV from its drums (bank
  128).

What comes out is a song like any other: open it in `zxv-tracker` to change
the instruments or whatever it needs. **To choose what each channel plays**,
open it in `zxv-tracker`: what you choose in its dialog is saved in
`song.mid.json`, next to the MIDI file, and `zxv-music` uses it if it is
there (or the one you give with `--map`):

```
zxv-music --map settings.json song.mid song.zxm
```

You can write the file by hand: `grid` (rows per quarter note, or
`"auto"`), `pt3` (`true` for a PT3 tempo), `free` (the KB left for
`SAMPLE`), `sf2` (the SoundFont), `kit` (`kick`, `toms`, `snare`, `hihat`
and `cymbals`, with their WAVs), `kit_sf2` (`true`: whatever is missing,
from the SoundFont) and, in `channels`, one per channel with `channel` (from
1), `sound` (`"ay"`, `"wav"`, `"sine"`, `"saw"`, `"triangle"` or `"sf2"`), `wav` and `root` (its
WAV and its key), `voices` (1 to 6 on the AY and up to 12 on the samples,
`"auto"` or `"none"`), `instrument` (on the AY: `"auto"`, `"flat"`, `"fade"`,
`"pluck"` or `"vibrato"`: flat note, attack and decay, pluck and vibrato),
`octave` and `drums` (`true`, `false` or `"auto"`, which is channel 10). WAV
and SoundFont paths, unless absolute, start from the `.json`'s folder. What isn't given
goes as the converter chooses.

```
{ "grid": 4, "kit": { "kick": "kit/kick.wav", "snare": "kit/snare.wav" },
  "channels": [ { "channel": 3, "voices": "none" },
                { "channel": 1, "voices": 2, "instrument": "pluck" },
                { "channel": 4, "sound": "wav", "wav": "piano.wav", "root": 60 } ] }
```

**To PT3:** with a `.pt3` output, `zxv-music` writes a PT3 (or a TurboSound,
if it uses both AY chips) from a MIDI file, a PT3 or a `.zxm` that only uses
the AY chips, for Vortex Tracker or a Spectrum. A PT3 always runs at 50
steps per second: from a MIDI file, the tempo comes as close as the speed
allows (and it says how far off it is); a `.zxm` with another tempo can't be
converted.


### VGM: the AY chips

A **VGM** (`.vgm`, or gzip-compressed, `.vgz`, as [vgmrips](https://vgmrips.net)
hands them out) is what an emulator writes to the sound chips, with its
timing. ZX-V plays what goes to **the AY chips** (AY-3-8910 and family, and
the YM2149), one or two: the periods are converted from the file's clock to
ours, so music from an MSX (1.79 MHz), an Amstrad CPC (1 MHz), an Atari ST
(2 MHz) or a Spectrum plays at its pitch.

Writes to other chips are skipped, Konami's SCC in MSX cartridges included
(a game with the AY and the SCC plays its AY part). A VGM with no AY is not
recognised.

A `.vgz` is decompressed while it plays, with 32 KB of work memory: the
BASIC fits a `.vgz` of about 50 KB; in C, you give them with
`zxv_music_work`.

## Keyboard, joystick and mouse

### Typed keys

`zxv_key_get()` takes the next key from the **key queue**, or returns −1
if it is empty. It is what you want for typing text or menus: keys are
never lost, and a key held down repeats.

- A character is its **Unicode** code: `'a'` is 0x61, `ñ` is 0xF1.
- Enter is 13 (0x0D), Backspace 8, Tab 9 and Esc 27 (0x1B).
- Other keys (F1–F12, the cursor keys, Home...) are
  `ZXV_KEY_SPECIAL | HID code` (0xF000 plus the code of the key, see the
  table below).

```c
#include "zxv_api.h"

static void print_hex(unsigned v)
{
    for (int i = 12; i >= 0; i -= 4)
        zxv_print_char("0123456789ABCDEF"[(v >> i) & 15]);
}

int main(void)
{
    zxv_cls(7);
    zxv_print_str("Type something (Esc ends)\n");
    for (;;) {
        int k = zxv_key_get();
        if (k < 0) {                            /* nothing typed: wait a frame */
            zxv_wait_vblank();
            continue;
        }
        if (k == 0x1B)                          /* Esc */
            break;
        print_hex((unsigned)k);
        if (k >= 0x20 && k < 0x7F) {            /* a printable ASCII character */
            zxv_print_str(" '");
            zxv_print_char(k);
            zxv_print_char('\'');
        } else if ((k & 0xF000) == ZXV_KEY_SPECIAL) {
            zxv_print_str(" special, HID ");
            print_hex((unsigned)k & 0xFFF);
        }
        zxv_print_char('\n');
    }
    return 0;
}
```

### Keys held down

For games you want to know which keys are **pressed right now**, several
at once. The `ZXV_I_KEYMAP` register is a map of 256 bits, one per key,
numbered with the standard USB (HID) key codes; a bit is 1 while its key is
down:

```c
static int held(unsigned hid)                   /* is this key down now? */
{
    const volatile uint8_t *map = (const volatile uint8_t *)(uintptr_t)ZXV_I_KEYMAP;
    return (map[hid >> 3] >> (hid & 7)) & 1;
}
```

The [`zxv_input.h`](libraries.md#keyboard-and-gamepads-at-once-zxv_inputh)
library already does this (`zxv_input_key_down`), with the keyboard and
joysticks together. The most common codes (the rest are in
[Input registers](reference.md#input-registers)):

| Keys | HID codes |
|---|---|
| A to Z | 0x04 to 0x1D |
| 1 to 9, 0 | 0x1E to 0x26, 0x27 |
| Enter, Esc, Backspace, Tab, Space | 0x28, 0x29, 0x2A, 0x2B, 0x2C |
| F1 to F12 | 0x3A to 0x45 |
| Right, Left, Down, Up | 0x4F, 0x50, 0x51, 0x52 |
| Left Ctrl, Shift, Alt | 0xE0, 0xE1, 0xE2 |
| Right Ctrl, Shift, Alt | 0xE4, 0xE5, 0xE6 |

The codes are those of the key's **position** on a US keyboard, whatever
the keyboard layout. If you read the map, also empty the key queue every
frame (`while (zxv_key_get() >= 0);`): otherwise what was typed during the
game is still there when BASIC comes back.

**If you know the Spectrum:** `ZXV_I_KEYROWS` holds the classic keyboard
matrix, eight half-rows with 0 meaning pressed, for programs that read it
like the Spectrum's port `0xFE`.

### Joysticks

`zxv_joy_read(0)` to `zxv_joy_read(3)` return the state of the first to the
fourth gamepad (the first one connected is number 0). Each bit is a button:

| Bit | `ZXV_JOY_...` |
|---|---|
| 0, 1, 2, 3 | `RIGHT`, `LEFT`, `DOWN`, `UP` (the d-pad or the left stick) |
| 4, 5, 6 | `FIRE1`, `FIRE2`, `FIRE3` |
| 7, 8 | `START`, `SELECT` |
| 9, 10, 11 | `FIRE4`, `L`, `R` (the upper shoulder buttons) |
| 15 | `CONNECTED`: there is a gamepad |

The five low bits are those of a Kempston joystick.

This program moves a sprite with the cursor keys or the d-pad, and ends
with Esc. It also shows the frame loop of every game, explained in
[Graphics](graphics.md#pages-and-double-buffering):

```c
#include <stddef.h>
#include "zxv_gfx.h"

/* HID usage codes of a few keys (USB HID "Keyboard/Keypad" page). */
#define KEY_RIGHT 0x4F
#define KEY_LEFT  0x50
#define KEY_DOWN  0x51
#define KEY_UP    0x52
#define KEY_ESC   0x29

static int held(unsigned hid)                   /* is this key down now? */
{
    const volatile uint8_t *map = (const volatile uint8_t *)(uintptr_t)ZXV_I_KEYMAP;
    return (map[hid >> 3] >> (hid & 7)) & 1;
}

static uint32_t ship_pix[16 * 16 / 8];          /* a 16x16 bitmap: 8 bytes per line */
static uint32_t ship[ZXV_SPR_SIZE(16, 16) / 4]; /* the prepared sprite */

static void make_ship(void)
{
    zxv_bitmap b = { (uint8_t *)ship_pix, 8, 16, 16, 0 };
    zxv_gfx_target(&b);                         /* draw into the bitmap */
    zxv_gfx_rect(0, 0, 16, 16, ZXV_TRANSPARENT);
    static const int16_t body[6] = { 0, 15, 8, 0, 16, 15 };
    zxv_gfx_tri(body, 14);
    zxv_gfx_rect(6, 8, 4, 4, 2);
    zxv_gfx_target(0);                          /* back to the screen */
    zxv_spr_prepare(&b, 0, 0, 16, 16, ship);
}

int main(void)
{
    make_ship();
    int x = 120, y = 88, visible = 0;
    for (;;) {
        uint32_t joy = zxv_joy_read(0);
        if (held(KEY_ESC))
            break;
        if (held(KEY_LEFT) || (joy & ZXV_JOY_LEFT))   x -= 2;
        if (held(KEY_RIGHT) || (joy & ZXV_JOY_RIGHT)) x += 2;
        if (held(KEY_UP) || (joy & ZXV_JOY_UP))       y -= 2;
        if (held(KEY_DOWN) || (joy & ZXV_JOY_DOWN))   y += 2;
        while (zxv_key_get() >= 0)              /* empty the typed-key queue */
            ;

        int hidden = 1 - visible;
        zxv_gfx_draw_page(hidden);              /* draw the next frame out of sight */
        zxv_gfx_rect(0, 0, 256, 192, 0);
        zxv_spr_draw(ship, x, y, 0, NULL);
        zxv_set_page(hidden);                   /* show it from the next VBLANK... */
        zxv_wait_vblank();                      /* ...which we wait for */
        visible = hidden;
    }
    zxv_set_page(0);                            /* leave page 0 visible and drawn on */
    zxv_gfx_draw_page(0);
    return 0;
}
```

### The mouse

The machine only knows how far the mouse has moved. `zxv_mouse` turns
that into a pointer: `zxv_mouse_init` places it, and `zxv_mouse_update`,
called once per frame, moves it and keeps it inside the area you give.
This little paint program draws with the left button and rubs out with the
right one:

```c
#include "zxv_gfx.h"

int main(void)
{
    zxv_mouse m;
    zxv_mouse_init(&m, 128, 96);                /* the pointer starts in the middle */
    zxv_gfx_rect(0, 0, 256, 192, 7);
    while (zxv_key_get() < 0) {
        zxv_wait_vblank();
        zxv_mouse_update(&m, 256, 192);         /* follow the mouse, inside 256x192 */
        if (m.buttons & 1)                      /* left button: paint */
            zxv_gfx_circle(m.x, m.y, 3, 2, 1);
        else if (m.buttons & 2)                 /* right button: rub out */
            zxv_gfx_circle(m.x, m.y, 6, 7, 1);
    }
    return 0;
}
```

`m.wheel` accumulates the mouse wheel (positive upwards), and `m.buttons`
has the left, right and middle buttons in bits 0, 1 and 2.

### Esc and Ctrl+Alt+Delete

Your program is not interrupted by Esc (BREAK): it is just another key,
so give the player a way out. **Ctrl+Alt+Delete** always restarts the
machine and returns to BASIC, even if the program has hung, and never
reaches your program.

## Files on the SD card

The machine has three drives: `SD:`, the **SD card**, where you read and
write; `ROM:`, the read-only drive with the built-in examples; and `EXT:`,
the **external drive**, a folder served by another device. A path without a
drive refers to the current folder, which is where your program
was loaded from (BASIC's `CD` changes it).

- The separator is `/`; `.` and `..` work. Upper and lower case are the
  same (`HIGH.TXT` is `high.txt`).
- Names of up to 63 ASCII characters, without `\ : * ? " < > |`; paths of
  up to 255.
- Up to 8 files and 4 folders open at once.
- Functions return 0 or more when they succeed and a negative error code
  when they fail: `ZXV_E_NOENT` (−1, it does not exist), `ZXV_E_NOCARD`
  (−12, no card), and so on (see [the reference](reference.md#error-codes)).
- **`EXT:`** is read and written like the card, but only while another
  device serves it: on the board, a PC through the J5 header with
  `zxv-link` or `zxv-link-gui` (see [The EXT:
  drive](../hardware/firmware.md#the-ext-drive)); in the emulator, a folder
  you choose in File > EXT: drive or with `--ext FOLDER` (see [The
  emulator](../emulator.md#the-ext-drive)). With no server, everything on
  `EXT:` gives `ZXV_E_OFFLINE` (−18, "no server for EXT:"); if the server
  goes away, the first call waits 1.5 seconds and fails. The details are in
  [the reference](reference.md#files-and-folders).

```c
#include "zxv_api.h"

static void print_num(int v)
{
    char buf[12];
    int n = 0;
    if (v < 0) {
        zxv_print_char('-');
        v = -v;
    }
    do
        buf[n++] = (char)('0' + v % 10);
    while (v /= 10);
    while (n)
        zxv_print_char(buf[--n]);
}

int main(void)
{
    zxv_cls(7);

    /* Write a small file (created if missing, emptied if it was there). */
    static const char msg[] = "Saved by a native program\n";
    int f = zxv_file_open("SD:notes.txt", ZXV_O_WRITE | ZXV_O_CREATE | ZXV_O_TRUNC);
    if (f < 0) {
        zxv_print_str("Cannot write: error ");
        print_num(f);                           /* -12 = no SD card, and so on */
    } else {
        zxv_file_write(f, msg, sizeof(msg) - 1);
        zxv_file_close(f);
    }

    /* Read it back. */
    char buf[64];
    f = zxv_file_open("SD:notes.txt", ZXV_O_READ);
    if (f >= 0) {
        int n = zxv_file_read(f, buf, sizeof(buf) - 1);
        zxv_file_close(f);
        buf[n > 0 ? n : 0] = 0;
        zxv_print_str(buf);
    }

    /* List the root folder of the card: name and size. */
    zxv_dirent e;
    int d = zxv_dir_open("SD:/");
    while (d >= 0 && zxv_dir_read(d, &e) == 1) {
        zxv_print_str(e.name);
        if (e.attr & ZXV_ATTR_DIR) {
            zxv_print_str(" <folder>");
        } else {
            zxv_print_char(' ');
            print_num((int)e.size);
        }
        zxv_print_char('\n');
    }
    if (d >= 0)
        zxv_dir_close(d);

    zxv_print_str("Missing file: ");
    print_num(zxv_file_open("nothere.txt", ZXV_O_READ));   /* -1, ZXV_E_NOENT */

    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

- **Saving:** write to `SD:` explicitly, as above. Your program may have
  been loaded from `ROM:`, and writing there fails with `ZXV_E_ACCESS`.
  Estela keeps its high score in `SD:estela.sav` (with [`zxv_save.h`](libraries.md#saving-data-zxv_saveh)) for that reason.
- **Loading a whole file:** `zxv_file_load(name, address, max)` reads it
  into memory in one go and returns its size. `max` is the size of your
  buffer: if the file is bigger, nothing is loaded and you get
  `ZXV_E_RANGE` (the
  [graphics example](graphics.md#images-from-png-files-png2gfxpy) uses it).
- The folder listing comes in alphabetical order.

### Banks: more data than fits at once

A big game doesn't need everything at once: the graphics and the track of
stage 2 can wait for stage 2. **Banks** go at the end of the `.zxv` itself
and are loaded when needed, so the game is still a single file (on the card,
on the ROM disk, on `EXT:` and on the web).

```c
#include "zxv_bank.h"

ZXV_VRAM1_DATA static uint8_t stage[64 * 1024];

int n = zxv_bank_load("stage2", stage, sizeof stage);
if (n < 0)
    zxv_report_error(n, "Cannot load stage 2");
```

You add them when converting the ELF, and link `zxvbank.c`:

```make
build/racer.zxv: build/racer.elf
	$(PYTHON) $(SDK)/tools/elf2zxv.py $< $@ --pack \
	    --bank stage1=stage1.gfx --bank stage2=stage2.gfx --bank track=track.bin
```

- **A bank is any file:** a `.gfx`, a table, a `.pt3`... With `--pack` each
  one is compressed when that makes it smaller; `zxv_bank_load` unpacks it
  straight into the destination and checks its CRC. `zxv_bank_size` tells
  you its size, to make room for it.
- **They are read from the program's own file**, which the system keeps open
  while it runs: changing folder or drive doesn't matter. It takes one of
  the 8 files that can be open at once.
- **How long it takes:** 100 KB, a few milliseconds from the card or the ROM
  disk, plus about 30 ms if compressed. From `EXT:` over J5 (about 80 KB/s),
  more than a second: load at a moment where it doesn't show, like the
  "Stage 2" banner.
- **If something goes wrong**, `zxv_bank_load` returns an error, and
  whatever is left in the destination is not valid: `ZXV_E_CHANGED` if the file is no longer the running
  program's (another version copied to the card, or rebuilt on the PC while
  it runs from `EXT:`: load it again), `ZXV_E_FORMAT` if a bank is damaged,
  and the file errors (`ZXV_E_NOCARD`, `ZXV_E_OFFLINE`...).
- It needs a ROM with specification 0.2 or later; with an older one it
  returns `ZXV_E_ACCESS`. The details are in [the reference](reference.md#banks).

### Code banks: more code than fits at once

With **code banks**, the functions of each stage (its enemies, its boss, its
way of drawing) are not in memory at the same time. Each bank is loaded from
the `.zxv` itself the first time you call one of its functions, into a
**region** of RAM that it shares with other banks. You call them as usual:

```c
/* valley.c: the "valley" bank */
void valle_draw(int frame) { ... }

/* main.c: the resident part, always there */
valle_draw(f);                  /* if the bank isn't there, it loads now */
```

**It is one program, not several chained programs.** The resident part and
all the banks are compiled and linked together, and every function and
variable has its fixed address: a bank is just a piece of the code that is
brought into memory when needed. So:

- **The global variables of the resident part belong to everyone:** any bank
  reads and writes them directly, and they keep their values when the bank
  changes. That is how lives, points or the inventory go from one stage to
  the next.
- **A bank calls directly** the functions of the resident part and of the
  libraries, and those of another bank through that bank's bridge. Data
  goes and comes back as in any call: in the parameters and the result.
- **The only thing not shared is a bank's own variables** (the ones defined
  in its files): they start again every time it loads and can't be exported,
  except those marked `ZXV_BANK_RESIDENT` (below).
- **Data banks** are bytes that `zxv_bank_load` puts wherever you say: in a
  resident variable, every bank uses them.

```c
/* game.h: what they all share */
extern int lives, points;
void add_points(int n);

/* main.c, resident: they are defined here */
int lives = 3, points;
void add_points(int n) { points += n; }

/* valle.c, bank "valle": uses them like any file */
if (crash)
    lives--;
add_points(100);                /* a resident function: no bridge */
```

You build it with `tools/zxvbanks.py`, which does the whole job: it compiles
each bank on its own, generates the **bridges** (a small function in the
resident part for each public function of a bank, which loads the bank if
needed and jumps to it), links and calls `elf2zxv.py`. Bank functions that
nothing calls are left out of the program, and so are their bridges, as
well as the bridge of a function that is only called from its own bank. The loose files are
the resident part. The rule makes the `.zxv` and the `.elf` together (`&:`,
GNU make 4.3 or later), so `make build/fases.elf`, which the VS Code
extension runs to debug, doesn't link it without the banks:

```make
build/fases.zxv build/fases.elf &: main.c valle.c espacio.c fondo1.bin fondo2.bin
	$(PYTHON) $(SDK)/tools/zxvbanks.py -o build/fases.zxv --pack \
	    --code valle=valle.c --code espacio=espacio.c \
	    --bank fondo1=fondo1.bin --bank fondo2=fondo2.bin main.c
```

| Option | Effect |
|---|---|
| `-o OUT.zxv` | The program. It leaves `OUT.elf` next to it, with every bank and its symbols (for debugging), and the intermediate files in `OUT.bancos/`; in `OUT.bancos/gdb/`, the symbols for GDB (see [With code banks](#with-code-banks)) |
| `--code NAME[@REGION]=a.c,b.c` | A code bank with those files, in region 0 to 7 (0 if not given); can be repeated. The name, 1 to 15 letters, digits or `_`. A file can go in more than one bank: each gets its own copy (since 1.0) |
| `--bank NAME=FILE`, `--pack` | The data banks, as in `elf2zxv.py` |
| `--cc`, `--cflags`, `--sdk` | The compiler, its options (the SDK's by default) and the SDK folder |
| `--stack-min BYTES` | The least stack, like `STACK_MIN` in the [Makefile](#a-makefile-for-your-project) (6 KB if not given) |
| `--name`, `--mode`, `--screen` | Passed on to `elf2zxv.py` |
| `@FILE` | The arguments in `FILE`, separated by blanks (between double quotes those with spaces): for hundreds of banks, which on Windows do not fit in a command (32,767 characters). Since 1.0 |

- **Regions:** a region is as big as its biggest bank and goes after the
  program's variables. The banks of one region take turns; banks in
  different regions can be loaded at the same time.
- **A bank in use is not replaced:** if a function in bank `a` calls
  (directly or not) one in bank `b` of the same region, `b` would have to
  load over the code that is running. Instead of hanging, the program stops
  with "Bank a in use: cannot load b in its region". Put banks that call
  each other in different regions.
- **When it shows:** the first call loads the bank: a few milliseconds from
  the card or `ROM:`, more from `EXT:`. `zxv_bank_preload("valle")` loads it
  now, for example with the stage banner, and returns an error instead of
  stopping the program. The [`fases`](../../../sdk/examples/fases) example
  does that: on the board, each stage's code and background load in 9 ms
  from `ROM:`, 16 ms from `SD:` and 35 ms from `EXT:`.
- **If loading fails inside a call** (the program has changed, there is no
  card...), the function can't return an error: the program stops with the
  message. Call `zxv_bank_preload` first to handle the error yourself.
- **A bank's variables start again** every time it loads: initialised ones
  get their value back and the rest are zeroed. What must last or be shared
  goes in the resident part (above), or in the bank's own file marked with
  `ZXV_BANK_RESIDENT` (from `zxv_bank.h`, since 1.0), which takes it to the
  resident part:

  ```c
  #include "zxv_bank.h"

  ZXV_BANK_RESIDENT static int visits;         /* not reset to 0 when the bank reloads */
  ```

  It takes its full size in the file, since it goes with the initialised
  data: a large buffer that must last is better in the resident part.
  Marked ones can be exported. For unmarked `static` variables with an
  initial value, `zxvbanks.py` warns when building (if they never change,
  make them `const` and it does not warn). A bank can't export variables (`zxvbanks.py` gives an
  error: make them `static`), nor have them in the
  [hidden VRAM](#memory) (`ZXV_VRAM0_DATA`, `ZXV_VRAM1_DATA`): they
  would not start again. `zxvbanks.py` gives an error: declare them in the
  resident part, where they take no user RAM either.
- **Pointers:** one to a public function of a bank, taken outside it, points
  to its bridge and is always valid. One to anything else in the bank (a
  `static` function, its data) stops being valid when another bank loads
  into its region. The region is filled with `ebreak` before loading, so a
  stray call stops at once instead of running garbage (the emulator says
  where), and `zxvbanks.py` warns about functions whose address is taken
  inside their own bank.
- **What you can't do:** load a bank with interrupts disabled (it reads a
  file) or with the frame hook pointing into its region (keep the hook in
  the resident part), or nest more than 32 bank calls. The program stops
  with a message saying so.
- **Libraries** (`zxvlib.c`, libgcc...) always go in the resident part, even
  if only one bank uses them.
- **A file in more than one bank** (since 1.0): what two banks of the
  same region need (music on the title screen and in the game, for
  example) goes in both `--code`. Each bank gets its own copy, only for
  itself: its functions, with no bridge (calls go straight to them), and
  its variables. The resident part and other banks cannot call them
  (`zxvbanks.py` stops with an error saying so): what is needed everywhere
  goes in the resident part. Each copy costs its size, in the `.zxv` and in
  its bank.
- **What a call costs:** going through the bridge costs more than a normal
  call. Whatever runs many times per frame is better inside the bank: one
  call per frame, like `valle_draw`.
- **Debugging:** GDB, the `zxv` debugger and the profile know which bank is
  loaded (see [With code banks](#with-code-banks)).
- It needs a ROM with specification 0.2 or later.

### With the standard C library

With picolibc (see [Two ways to write C](#two-ways-to-write-c)) you use
the usual functions; errors arrive in `errno`. This is part of the
[`files`](../../../sdk/examples/files/files.c) example (its
comments are in Spanish: "a few lines with fprintf, read with fgets"):

```c
    /* Unas líneas con fprintf, leídas con fgets. */
    FILE *f = fopen("puntos.txt", "w");
    for (int i = 1; i <= 3; i++)
        fprintf(f, "jugador%d %d\n", i, i * 100);
    fclose(f);
    f = fopen("puntos.txt", "r");
    char line[32];
    long total = 0;
    while (fgets(line, sizeof(line), f)) {
        char *sp = strchr(line, ' ');
        total += sp ? atol(sp + 1) : 0;
    }
    fclose(f);
```

`printf` writes on the screen and `getchar` reads the keyboard, with echo.
The list of what works is in [the reference](reference.md#the-standard-c-library-picolibc).

## Timing and the frame loop

ZX-V draws **60 frames per second**. The moment between two frames is the
**VBLANK**, and everything in a game revolves around it:

```c
for (;;) {
    read_input();
    move_everything();
    draw_the_frame();           /* on the hidden page */
    show_it();                  /* zxv_set_page */
    zxv_wait_vblank();          /* wait for the next frame */
}
```

At the reference speed the processor has **2.4 million cycles per
frame** (an instruction, 1 or 2 nearly always: see [Making it
fast](#making-it-fast)). If one turn of your loop takes longer than a
frame, `zxv_wait_vblank` waits for the following one and the game runs at
30 frames per second instead of 60. `ZXV_FRAME_HZ` (60) is the number of
frames per second: write times as `2 * ZXV_FRAME_HZ` rather than as a
number of frames.

There are three clocks:

| Clock | What it is | Use it for |
|---|---|---|
| `ZXV_SV_FRAMES` | A 32-bit counter of frames, +1 every VBLANK | Game timing; spotting lost frames |
| `zxv_time_us()` | Microseconds, 32 bits (wraps every 71 minutes) | Measuring time; timing sound |
| `zxv_clock_get()` | Date and time | Showing the time; dates |

Compare times by subtracting them as unsigned numbers
(`zxv_time_us() - start`): the result is right even when the counter
wraps.

### The frame hook

`zxv_set_frame_hook(function)` makes the system call your function at
every VBLANK, whatever your program is doing: useful for music that must
not stop while the game loads a level. The hook must be short, cannot call
`zxv_wait_vblank`, and any variable it shares with the rest of the
program must be `volatile`:

```c
#include "zxv_api.h"

static volatile uint32_t ticks;                 /* changed by the hook: volatile */

static void on_frame(void)                      /* runs at every VBLANK, 60 times a second */
{
    ticks++;
}

static void print_num(uint32_t v)
{
    char buf[12];
    int n = 0;
    do
        buf[n++] = (char)('0' + v % 10);
    while (v /= 10);
    while (n)
        zxv_print_char(buf[--n]);
}

int main(void)
{
    volatile uint32_t *frames = (volatile uint32_t *)(uintptr_t)ZXV_SV_FRAMES;
    zxv_cls(7);
    zxv_set_frame_hook(on_frame);

    uint32_t f0 = *frames, t0 = zxv_time_us();
    while (ticks < 2 * ZXV_FRAME_HZ)            /* two seconds, without wait_vblank */
        ;
    uint32_t us = zxv_time_us() - t0;           /* unsigned: right even if it wraps */
    zxv_set_frame_hook(0);                      /* remove the hook before leaving */

    zxv_print_str("frames: ");
    print_num(*frames - f0);
    zxv_print_str("\nmicroseconds: ");
    print_num(us);
    while (zxv_key_get() < 0)
        zxv_wait_vblank();
    return 0;
}
```

It prints 120 frames and about 2,000,000 microseconds. Remove the hook
before your program ends.

### Interrupts

The VBLANK is an interrupt. You can turn interrupts off (`csrci mstatus, 8`)
and on (`csrsi mstatus, 8`) for as long as you like: the screen, the sound
and the input keep working, because another processor core handles them.
While they are off, `ZXV_SV_FRAMES` does not advance and the hook is not
called. To measure how long a piece of code takes, you may read the
`mcycle` counter; do not use it to keep time.

## Writing in assembly

The system routines are reached through a **table of addresses** at
`0x2000_0000`: entry *n* (4 bytes each) is the address of function *n*,
which follows the standard RISC-V calling convention (arguments in
`a0`–`a7`, result in `a0`). The numbers are the `ZXV_API_...` constants of
`zxv.h`, a header you can include in `.S` files. For assembly it has
`ZXV_CALL(n)`, which calls function *n* through the table (it uses `t0`
and, like any call, overwrites `ra` and the temporary registers):

```asm
#include "zxv.h"

    .section .rodata
msg:
    .asciz "Hello from assembly!\nPress a key."

    .text
    .globl main
main:
    addi sp, sp, -16
    sw ra, 12(sp)                   # we call other functions: keep ra

    li a0, 7
    ZXV_CALL(ZXV_API_CLS)           # cls(7)
    la a0, msg
    ZXV_CALL(ZXV_API_PRINT_STR)     # print_str(msg)

wait:
    ZXV_CALL(ZXV_API_WAIT_VBLANK)
    ZXV_CALL(ZXV_API_KEY_GET)       # a0 = key, or -1
    bltz a0, wait

    li a0, 0                        # main returns 0
    lw ra, 12(sp)
    addi sp, sp, 16
    ret
```

Save it as `hello.S` (capital S, so it goes through the C preprocessor) and
build it with the same commands as a C file, putting `hello.S` in place of
`hello.c`. As in C, keep `s0`–`s11` and the stack aligned to 16 bytes if
you want to return to BASIC. You can of course mix C and assembly files in
one program.

In assembly, the addresses, numbers and bits of `zxv.h` work, but not the
macros with C type casts (`ZXV_LANG`, `ZXV_RGB`...): write the value
instead. The [`asmhello`](../../../sdk/examples/asmhello/asmhello.S)
example is a whole program in assembly: it greets you in the machine's
language (the `LANGUAGE` variable) and moves a star with the gamepad (its
register, `JOY0`) or the cursor keys.

Because the table is in RAM, a program can replace an entry with its own
function to intercept a system routine, as people did with the Spectrum's
hooks.

## Debugging

### The strict mode

Run with `--strict` (or Options > Strict mode in `zxv`). The emulator
warns, with the address of the instruction, when your program touches
memory it must not, reads unaligned data, uses instructions the real
processor lacks or writes to the video page being sent to the screen:

```
[strict] write in the system reserved area (20071000, PC=20034010)
```

(The emulator's messages come out in the language of `--lang`.) To find which line of your code that address is:

```sh
riscv64-unknown-elf-addr2line -e hello.elf 20034010
```

### Seeing the value `main` returns

BASIC shows the value `main` returns when it is not 0, in the report
`W Native code error (N), 0:1`. The `MONITOR` command of BASIC opens the
system's test console, which shows it every time: typing `LOAD hello` there
runs the program and then shows `Program finished: 0`. It is handy for
quick tests.

### The debugger of the emulator

The desktop emulator `zxv` has a full debugger (Alt+D): disassembly,
breakpoints, registers, memory, the video pages and the sound chips. When
you open a `.zxv` file, it also loads the symbols of the `.elf` file next
to it, so you see your functions by name. See
[The emulator](../emulator.md).

Without a window, `zxv-cli --debug` starts stopped at a console debugger:
`b ADDRESS` sets a breakpoint, `c` continues, `s` executes one instruction,
`r` shows the registers, `d` disassembles, `x` dumps memory. Every program
starts at `20034000`, so `b 20034000` and `c` stop at its first
instruction after you `LOAD` it.

### GDB

The emulator can be a GDB server. Start it with `--gdb 1234` (or from the
Debug menu in `zxv`); the machine waits, stopped, until GDB connects:

```sh
zxv-cli --sd my_card --gdb 1234 --type 'LOAD "hello"\n'
```

In another terminal, open GDB with your program's `.elf`:

```sh
riscv64-unknown-elf-gdb hello.elf -ex "target remote :1234"     # or gdb-multiarch
(gdb) break main
(gdb) continue
(gdb) next
(gdb) print x
```

- Breakpoints can be set before the program is loaded.
- To see your variables while stepping, compile with `-Og` instead of
  `-Os`: with `-Os` many of them are "optimized out".
- `next` over a call to a system routine enters the ROM, which has no
  symbols; use `finish` to come back, or put a breakpoint on the next
  line.- An `ebreak` instruction in your code (`__asm__("ebreak")`) stops in the
  debugger. Without a debugger, it stops the program like a crash.

### Where the time goes

`--profile profile.txt` records where the processor spends its time: one
line per address, with how many samples fell on it and, after `<`, the call
stack of those samples. `riscv64-unknown-elf-addr2line -f -e hello.elf
ADDRESS` tells which function and line it is. The emulator counts the cycles of each
instruction as the board's processor does (a 32-bit division takes 19
cycles; a taken jump, 2), what running the ROM from flash costs and the
waits of the RAM banks; on the
real machine some ROM drawing calls take a little longer when the flash
cache misses (up to 10 % more). Leave some spare time in each frame.

.

### With code banks

The functions of the [code banks](#code-banks-more-code-than-fits-at-once)
in one region share the same addresses. The program notes which one is
loaded (in the `_ovly_table` table, GDB's), and the tools read it:

- **GDB**, with the `sdk/tools/zxvbanks-gdb.py` script:

  ```sh
  riscv64-unknown-elf-gdb fases.elf -x sdk/tools/zxvbanks-gdb.py -ex "target remote :1234"
  ```

  `break valle_draw` stays pending until the `valle` bank loads, and stops
  only in it; `bt`, `list`, `print` and `next` follow the bank that is
  loaded, and `bt` goes through the bridge (`__zxvbank_call`) up to the
  calling function. `zxvbanks` shows what is in each region. For that,
  `zxvbanks.py` leaves the symbols of the resident part and of each bank in
  `fases.bancos/gdb/`, and the script adds and removes them as banks load
  (GDB can't hold two functions at the same address, and its `overlay auto`
  can't read the table on RISC-V).
  - `step` doesn't enter a bank function (the bridge has no line
    information): put a `break` in it. `finish` from it returns to its
    caller.
  - The bridges are called `FUNCTION.puente` (`valle_draw.puente`).
  - The VS Code extension loads the script by itself when the program has
    code banks.
- **The `zxv` debugger**, with the `.elf` next to the `.zxv`: each address in
  a region gets the name of the function of the bank that is loaded. A
  breakpoint in a bank function (by its name, or in the code while it is
  loaded) stops only in that bank.
- **The profile:** `zxv-cli --profile profile.txt --symbols fases.elf` notes
  which bank each bank sample was in. `zxv` does it by itself, with the
  `.elf` it loads next to the `.zxv`.

## Making it fast

A frame is **2.4 million cycles** (144 MHz over 60). The emulator counts
the cycles of each instruction as the board's processor (a Hazard3) does,
and also what running the ROM from flash costs and the RAM waits (below),
so what you measure in it holds for the machine, with one exception: flash
cache misses. Because of
them some ROM drawing calls take up to 10 % longer on the board (most, 2 to
4 %). **Leave 15 or 20 % of the frame free**, and test on the machine if
you can.

### What things cost

In cycles, measured on the board and in the emulator with `-Os` (the SDK's
option), with the operands in variables: fetching them already takes about
3 cycles, which are included.

| Operation | Cycles |
|---|---|
| 32-bit addition, subtraction, shift, `&`, `\|` | 4 (1 the operation) |
| 32-bit product | 4–5 |
| 32-bit division or remainder | 23 (19 the division) |
| `(int64_t)a * b`, with 32-bit `a` and `b` | 11 (6 with `-O2`) |
| `int64_t` by `int64_t` product | 11–12 |
| 64-bit division (`int64_t / int32_t` or `int64_t / int64_t`) | about 145 |
| `float`: addition, product, division, `int` to `float` | 70, 110, 175, 70 |
| `zxv_sin` / the sine from a 1,024-entry table | 31 / 3 |
| `zxv_isqrt` / `zxv_atan2` | 44 / 250 (200 with `-O2`) |
| `zxv_plot`, one pixel through the ROM | 75 (on the board, about 76) |
| `zxv_gfx_rect` of 1×1 / `zxv_gfx_line` of 8 pixels | 190 / 310 (on the board, about 210 / 320) |
| One pixel written by hand in the page | 1–2 |
| `memset` / `memcpy` of 1 KB (those of `zxvlib.c`) | 520 / 1,300 (if source and destination are not equally aligned, `memcpy` goes byte by byte: about 6,900) |
| [`zxv_3d_add`](libraries.md#simple-3d-zxv_3dh), with the whole model in view (measured in the emulator) | About 440 per vertex and 880 per face (also those facing away; since 1.0: before, 620 and 1,100) |
| `zxv_3d_add`, with the model cut by an edge of the view | About 810 per vertex and 3,850 per face (before 1.0, 1,000 and 4,400) |
| `zxv_3d_add` with the tree of faces (`obj2c.py --bsp`) | About 340 more per face, and then they need no sorting |
| `zxv_3d_draw`, per face | About 900, plus about 270 per screen row it covers (one of 128 rows, about 36,000) |

And per instruction: a taken jump costs 2 cycles (the one that closes a
loop, 1); using in the next instruction what was just read from memory,
2; memory (all the RAM, the [hidden VRAM](#memory) too) runs at the same
speed, with no cache. The RAM is split into banks (each 4-byte word in one
of four): a load or store that falls in the bank the processor is fetching
the program from at that moment waits a cycle (in a run, one in two);
a 16-bit instruction followed by another 16-bit one hardly ever does,
because the processor has already fetched what comes next. In normal code it is barely noticeable; in a loop that reads or writes the
same word again and again, 25 to 50 % more. The emulator counts it
too.

### What matters most

- **No `float`.** The processor has no floating-point unit: each operation
  is a `libgcc` function of 70 to 175 cycles. Use fixed point (`zxv_fix`
  and [`zxv_math.h`](libraries.md#maths-zxv_mathh)).
- **Divide little, and in 32 bits.** A 32-bit division is 19 cycles, and a
  64-bit one about 145. In a loop, work out the inverse once and multiply
  (in fixed point), or divide by a power of 2 with a shift. If a 64-bit
  value is to be divided, see whether it fits in 32 bits by shifting it
  first.
- **64-bit products from 32-bit values:** `(int64_t)a * b`, with 32-bit `a`
  and `b`, not `(int64_t)a * (int64_t)b` with either not being so.
- **Tables instead of per-pixel maths:** the sine from a table costs 3
  cycles, and `zxv_sin` 31.
- **In 3D, the vertices and faces of the model:** `zxv_3d_add` looks at
  all of them, also those facing away, and a model that crosses an edge of
  the view costs up to three times as much (it has to be clipped). Far away,
  a model with fewer faces; and when drawing, what counts is how tall each
  face is on the screen, not its area. A model of 64 vertices and 34 faces,
  whole in view: about 59,000 cycles (2.5 % of the frame) before drawing it.
- **Many small shapes:** each call to the graphics engine costs about 150
  cycles on top of its work. For many
  points or lines on a video page, write them into it with
  [`zxv_page.h`](reference.md#drawing-on-the-page-zxv_pageh), without
  calling the ROM: a point, about 20 cycles instead of 100; an 8-pixel line,
  about 235 instead of 380.
- **`-Os` or `-O2`.** The SDK compiles with `-Os` (the smallest code). What
  runs every frame can be quite a bit faster with `-O2` (in the table,
  `(int64_t)a * b`, nearly twice as fast; `zxv_atan2`, 20 %), at the cost
  of more space. For one file, put `#pragma GCC optimize("O2")` at its top;
  for the whole program, `CFLAGS += -O2` in its Makefile rule. The other
  way round, `#pragma GCC optimize("Os")` in what does not run every frame
  (menus, loading) leaves more RAM free without losing anything
  noticeable.

### Measuring

- **`zxv_time_us()`** before and after each part of the frame, shown on
  screen with a key (a line of timings that a key turns on): it is what best tells
  which part eats the frame, in the emulator and on the machine.
- **`ZXV_SV_FRAMES`** (the frames since start-up) against the turns of your
  loop: if it moves on more than one per turn, frames are being lost.
- **The emulator's profile**, to know which functions: see [Where the time
  goes](#where-the-time-goes).

## Distributing your program

A program is its `.zxv` file, plus any data files it loads. To give it
to someone:

- **Put it on the SD card** (any folder) and load it with `LOAD "name"`.
  If the program loads more files without a drive in their names, keep
  them in the same folder and `CD` into it first, or open the program in
  `zxv`, which does that for you.
- If a `name.zvb` or `name.tap` file is in the same folder, `LOAD "name"` loads that one:
  write `LOAD "name.zxv"` to be sure.
- In the web version, upload the files to its card (File > The SD card).
- **On a web page of its own**, which starts the game without going through
  the BASIC, for itch.io or your website: `sdk/tools/mkweb.py` (see
  [Publishing your game on the web](web.md)).

`elf2zxv.py` has options for the header of the `.zxv`:

| Option | Effect |
|---|---|
| `--name NAME` | The program's name, up to 27 characters (by default, the file name) |
| `--mode 1` | Start in mode 1 (512 × 384) instead of mode 0 |
| `--stack ADDRESS` | Use your own stack, starting at that address (aligned to 16, above your program). Not the same as `__zxv_stack`, the stack the heap leaves |
| `--screen SCREEN` | A loading screen: a PNG or a `.gfx` with a screen (from `zxv-gfx` or `png2gfx.py --screen`). It shows while the program loads, and on the game's web page while it starts |
| `--bank NAME=FILE` | A bank (see [Banks](#banks-more-data-than-fits-at-once)); repeatable. Names of 1 to 15 ASCII characters, no spaces |
| `--pack` | Compress each bank (deflate) when that makes it smaller |
| `@FILE` | The arguments in `FILE`, separated by blanks (in double quotes those with spaces), for commands that do not fit on a line; an argument that starts with `@` is always a file. Since 1.0 |

Some advice:

- Test on the emulator with `--strict`: if it gives no warnings, the
  program should work the same on the real machine.
- Choose the texts by the machine's language: `zxv_lang_get()` returns
  `ZXV_LANG_EN`, `ZXV_LANG_ES` or another two-letter code. Estela does it
  this way.
- Keep the `.elf` file: it is what lets you debug a crash report later. It
  is not needed to run the program.

**The licence is yours.** The SDK has the MIT licence
([sdk/LICENSE](../../../sdk/LICENSE)): what goes inside your program (the
start-up code, the C library and the headers) does not impose anything on
it, and you can distribute it under any licence you like, closed ones too.
The notice of the SDK's MIT licence just has to go with it, for example in
its documentation.

## What the 1.x versions promise

Since 1.0, **a program made for 1.0 works the same in every 1.x, and the
files it saves can still be read**. The details are in the specification
(§11); for programmers, this:

- **What does not change:** the memory map (the user RAM, from
  `0x2003_4000` to `0x2006_FFFF`), the registers and the system variables,
  the numbers of the API functions and what each one does, with its errors,
  and the 60 Hz with their VBLANK.
- **The SDK:** the names of the headers, their types, the layout of their
  structures and the meaning of their values. A 1.0 program compiles with
  the SDK of any 1.x, and a `.zxv` already compiled does not need compiling
  again. A library of `sdk/lib` does not take more memory in a 1.x with the
  same `-D` values.
- **The files:** the `.zxv`, BASIC's `.zvb` and `.zvd`, the `.gfx`, the
  `.zxm`, those of `zxv_save.h` and the models of `zxv_3d.h` of 1.0 can still
  be read.
- **How a 1.x grows:** new functions take new numbers and raise the minor
  version. Before using one, compare `zxv_api_version()` with the version
  that brings it (`1 << 16 | minor`) using `>=`, never with an equal one:
  called on a machine with an earlier ROM, it gives `ZXV_E_NOSYS`. New bits of
  the registers read as 0 on an earlier machine, which means "as before".
- **What is not promised:** time (how long each thing takes: a 1.x may be
  faster, so sync with the VBLANK), the ROM's internals and whatever the
  specification does not describe.

