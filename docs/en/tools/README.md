[Español](../../es/tools/README.md) · **English**

# The PC tools

The emulator comes with the programs for what a game needs: drawing its
graphics, composing its music, checking a listing, sending it to the
machine. They are in the Windows and Linux packages, next to `zxv`; the
Python scripts are in the SDK, in `sdk/tools`.

![The tools: what you start from, what converts it, what comes out and where it goes](../../images/sdk-tools-en.svg)

## With a window

| Program | What for | Where it is explained |
|---|---|---|
| `zxv` | The emulator: the machine on your PC, with its two debuggers | [The emulator](../emulator.md), **[The debugger](debugger.md)** (native programs) and **[The BASIC debugger](basic-debugger.md)** |
| `zxv-gfx` | Drawing sprites, tiles, maps, textures and screens | **[The graphics editor](gfx.md)** |
| `zxv-tracker` | Composing music for the two AY chips and the sample channels, and sound effects | **[The tracker](tracker.md)** |
| `zxv-link-gui` | Sending programs to the board, browsing its card and serving it a folder | **[Remote loading](link.md)** |

## From the console

| Program | What for | Where it is explained |
|---|---|---|
| `zxv-cli`, `zxv-sdl` | The emulator without a window (for tests and scripts) and with a plain window | [The emulator](../emulator.md#command-line-options) |
| `zxv-check` | Checking a BASIC listing without the machine, and converting a Spectrum one | [zxv-check](../emulator.md#zxv-check-checking-listings) |
| `sdimg` | Creating and filling SD card images for the emulator | [The SD card](../emulator.md#the-sd-card) |
| `zxv-music` | Converting music (PT3, MOD, S3M, XM, MIDI) to the ZX-V format | [The `.zxm` format](../sdk/README.md#the-own-format-zxm-and-zxv-music) |
| `zxv-link` | The same as `zxv-link-gui`, for scripts | [Loading programs from the PC](../hardware/firmware.md#loading-programs-from-the-pc-j5) |

## The SDK scripts

They are needed for C programs; the SDK `Makefile` calls the ones it needs
by itself. Each has its entry in the
[SDK reference](../sdk/reference.md#tools).

| Script | What for |
|---|---|
| `elf2zxv.py` | Making the `.zxv` program out of what the compiler produces |
| `zxvbanks.py`, `zxvbanks-gdb.py` | Building and debugging a program with code banks |
| `zxv-gdb.py` | Debugging with GDB, stepping over the system routines |
| `png2gfx.py` | Converting PNG images into `.gfx` graphics, without opening the editor |
| `ttf2gfx.py` | Drawing a title with a TrueType font |
| `fontconv.py` | Converting bitmap fonts |
| `obj2c.py` | Converting a 3D model |
| `textpack.py` | Compressing a game's texts, by language |
| `mkweb.py` | Making a web page with your game |
