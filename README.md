**English** · [Español](README.es.md)

<h1 align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/logo-dark.svg">
    <img src="docs/images/logo-light.svg" alt="ZX-V" width="236">
  </picture>
</h1>

A 32-bit hobby computer inspired by the ZX Spectrum. It is not a Spectrum
clone or a Spectrum emulator: it is a new machine that keeps the spirit of the
original — switch it on and you are in BASIC, ready to type a program.

- **The Spectrum's colours, and any others, without colour clash:** every
  pixel has its own colour, 16 per line from 65,536 (up to 64 on screen).
- **A BASIC compatible with Sinclair BASIC** (as far as is reasonable), with a
  full-screen editor and many extensions: structured loops, procedures,
  sprites, tile maps, scrolling, music and files.
- **Sound** from two AY-3-8912 chips, twelve sample channels and the beeper.
- **An SD card** instead of the tape: it also loads the Spectrum's `.TAP` and
  `.TZX` files. Examples and games come built in, on the `ROM:` drive.
- **Native programs in C** for its RISC-V CPU — the equivalent of Z80 machine
  code games — with an SDK, and BASIC compiled with
  [ZX Basic](docs/en/zxbasic.md).
- **An emulator** for Windows, Linux and the web browser.
- **Real hardware** built with two Raspberry Pi Pico 2 boards: one is the CPU,
  the other the "ULA" (video and sound).

> **Status:** the emulator and the ROM with BASIC work, and so do the printed
> circuit boards, with the two Picos together: the picture, the sound, the USB
> ports, the microSD card, the clock with its coin cell and loading from the PC
> through J5. Revision 2 of the board adds Wi-Fi and a hub with four USB-A
> ports.

## Try it

**In your browser:** [zx-v.org/emulator](https://zx-v.org/emulator/),
nothing to install. The project's website, with its games to play right
there, is [zx-v.org](https://zx-v.org/).

**On your computer:** download the latest version from
[**Releases**](https://github.com/cronomantic/ZX-V/releases):

| Package | What it is |
|---|---|
| `zxv-windows-x64.zip` | The emulator for Windows, with the ROM and the examples |
| `zxv-linux-x86_64.tar.gz` and the `.AppImage` | The emulator for Linux |
| `zxv-web.zip` | The web version: unzip it and open `index.html` (no server needed) |
| `zxv-uf2.zip` | The firmware for the two Picos of the real machine |
| `zxv-rom.zip` | The ROM and the ROM disk on their own, with a manifest, for anyone making their own emulator or board (since 1.2.0) |

Open it and you are in BASIC. Type this, pressing Enter after each line:

```
10 FOR i=1 TO 8: CIRCLE INK i;128,88,i*10: NEXT i
RUN
```

Then try `CAT "ROM:"` to see the built-in examples and games... or start with
the [getting started guide](docs/en/getting-started.md).

## Documentation

| | |
|---|---|
| [Getting started](docs/en/getting-started.md) | From zero to your first program |
| [Learn BASIC](docs/en/basic/README.md) | A course from scratch, step by step |
| [BASIC reference](docs/en/basic/reference.md) · [The editor](docs/en/basic/editor.md) | Every statement and function |
| [Native programs (SDK)](docs/en/sdk/README.md) | Programming the machine in C |
| [Graphics](docs/en/sdk/graphics.md#the-graphics-editor-for-the-pc-zxv-gfx) · [Music](docs/en/sdk/README.md#the-tracker-for-the-pc-zxv-tracker) | The editors for the PC: `zxv-gfx` and `zxv-tracker` |
| [Compiling BASIC](docs/en/zxbasic.md) | ZX Basic, with a target for ZX-V |
| [The emulator](docs/en/emulator.md) | The desktop and web versions, options |
| [The machine](docs/en/machine.md) | Screen, colours, sound, memory and files |
| [Build the hardware](docs/en/hardware/README.md) | The board, assembly and firmware |

All of it is also in Spanish: [docs/es](docs/es/README.md). And on the
web, with an index to move around: [zx-v.org/docs](https://zx-v.org/docs/en/).

## Community

Questions, programs and news in the Telegram group:
[t.me/zxvcomputer](https://t.me/zxvcomputer).

## How it is made

```
┌────────── Pico 2 "CPU" ──────────┐   8-bit link + clock   ┌────────── Pico 2 "ULA" ──────────┐
│ the ROM: BASIC and the system    │───────────────────────►│ video: HDMI / DVI                │
│ your programs                    │   sound line           │ sound: two AY chips + beeper     │
│ USB keyboard, mouse and gamepads │───────────────────────►│        over HDMI and line out    │
│ SD card, clock                   │◄───────────────────────│                                  │
└──────────────────────────────────┘   frame sync, return   └──────────────────────────────────┘
```

For software there is a single machine; that it is made of two chips is a
detail of the hardware, and the emulator implements the same machine in one
program.

## What is here

| | |
|---|---|
| [`sdk/`](sdk) | The SDK for native programs in C, with its examples and eight complete games in C. MIT licence ([`sdk/LICENSE`](sdk/LICENSE)): your programs can have any licence |
| [`examples/`](examples) | Games in BASIC (`basic/`) and four examples in compiled BASIC with ZX Basic (`zxbasic/stardust`, `zxbasic/petitsoccer`, `zxbasic/fases` and `zxbasic/nave3d`). MIT licence ([`examples/LICENSE`](examples/LICENSE)) |
| [`docs/`](docs) | The documentation, in English and Spanish. CC BY 4.0 licence ([`docs/LICENSE`](docs/LICENSE)), the same as `dev/`; its code examples are public domain |
| [`pcb/`](pcb) | The printed circuit board, revisions 1, 2 and 1.1: the KiCad projects, the files to order them and the 3D-printed cases, and the scripts that made them. Open hardware, CERN-OHL-W v2 licence ([`pcb/LICENSE`](pcb/LICENSE), with the exceptions in [`pcb/NOTICE`](pcb/NOTICE)); the scripts, MIT |
| [`dev/`](dev) | The technical specification of the machine ([`spec.md`](dev/spec.md)) and of its BASIC ([`basic.md`](dev/basic.md)), in Spanish: memory map, registers, the ROM API, file formats |
| [Releases](https://github.com/cronomantic/ZX-V/releases) | The emulator, the ROM and the firmware, as binaries. Free, and you can pass them on unchanged and free of charge: the terms are in [`TERMS.txt`](TERMS.txt) |

The source code of the emulator, the ROM and the firmware is not public. The
packages say in their `THIRD_PARTY_NOTICES.txt` what they contain that belongs
to others, with the texts of those licences.
