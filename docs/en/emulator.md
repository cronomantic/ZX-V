**English** · [Español](../es/emulator.md)

# The emulator

The emulator is ZX-V in software. It runs the same ROM (the BASIC) as the real
machine, so a program that works in the emulator works on the hardware, and the
other way round. It comes in several forms:

| Program | What it is |
|---|---|
| **`zxv`** | The desktop application, with menus, a debugger and settings that are remembered. The one most people want |
| **`zxv-sdl`** | A plain window with no menus, controlled with keyboard shortcuts |
| **`zxv-cli`** | No window at all: runs as fast as it can, for scripts, tests and screenshots |
| **The web version** | The same machine in a web browser |
| **`sdimg`** | A small tool to create and fill SD card images |
| **`zxv-gfx`** | The graphics editor: sprites, tiles, maps, textures and screens in `.gfx` files (see [its manual](tools/gfx.md)) |
| **`zxv-check`** | Checks BASIC listings without the machine (see [below](#zxv-check-checking-listings)) and converts Spectrum programs (see [Converting Spectrum programs](#converting-spectrum-programs)) |
| **`zxv-tracker`** | The tracker: music for the two AY chips and the sample channels (`.zxm` songs and PT3 modules) and AYFX effects, the ones the SDK music library plays (see [its manual](tools/tracker.md)) |
| **`zxv-music`** | Converts PT3, TurboSound, MOD, S3M, XM and MIDI to the own music format, `.zxm`, and to PT3 what only uses the AY chips (see the [SDK guide](sdk/README.md#the-own-format-zxm-and-zxv-music)) |
| **`zxv-link`** | Sends programs from the PC to the real machine and runs them, through the board's J5 header with a USB-serial adapter (or over Wi-Fi, with a Pico 2 W), and serves a folder as its `EXT:` drive (see [The firmware](hardware/firmware.md#loading-programs-from-the-pc-j5)) |
| **`zxv-link-gui`** | The same as `zxv-link`, with a window: the machine (by cable or Wi-Fi, and pairing it), running a file from the PC straight into memory, and the card, the ROM and `EXT:` like an explorer (run, send, fetch, folders, rename, delete); with the machine's report (see [its manual](tools/link.md)) |

The Windows and Linux packages contain `zxv`, `zxv-sdl`, `zxv-cli`, `sdimg`, `zxv-check`, `zxv-gfx`, `zxv-tracker`, `zxv-music`, `zxv-link` and `zxv-link-gui`,
plus the examples (the `examples` folder) and the `ROM:` drive
(`romdisk.bin`). How to download them is explained in
[Getting started](getting-started.md#download). There is no package for
macOS: on a Mac, use [the web version](#the-web-version).

## The desktop application (`zxv`)

`zxv` opens a window with the machine's screen, menus and a status bar. The
picture is scaled without distortion when you resize the window. What you
choose (window size, SD card, recent files, options) is remembered for the next
time.

### The menus

**File**

| Item | What it does |
|---|---|
| Open... (Alt+O) | Open a program, a listing, a snapshot or a card image ([see below](#opening-files)) |
| Reopen (Alt+L) | Open the last file again (handy after recompiling your program) |
| Recent | The files opened recently |
| Save program... (Alt+G) | Save the BASIC program to the card: you pick the name and the emulator types the `SAVE` for you (BASIC must be in its editor, not running a program) |
| Save a snapshot... (Alt+I) | Save the whole state of the machine in a `.zxvs` file |
| Load a snapshot... | Continue from a snapshot |
| Back to the snapshot (Alt+U) | Go back to the last snapshot saved or loaded |
| SD card | Choose the card: a folder, a card image, the usual one (Documents/ZX-V) or no card; and open the card folder on your PC |
| EXT: drive | The folder that serves the `EXT:` drive: a folder or none (no server); and open that folder on your PC ([see below](#the-ext-drive)) |
| Save screenshot (Alt+S) | Save the screen as a PNG in your *Pictures/ZX-V* folder |
| Record sound... | Record everything the machine plays to a `.wav` file, until you choose the item again to stop |
| Record video... (Alt+W) | Record the screen with its border and the sound to a `.webm` video, until you choose the item again to stop ([see below](#screenshots-sound-and-video)) |
| Quit (Alt+Q) | Close the emulator |

**Machine**

| Item | What it does |
|---|---|
| Paused (Alt+P) | Pause or continue the machine |
| Reset (Alt+R) | A full reset, like switching it off and on: the program in memory is lost |
| Ctrl+Alt+Del (restarts the machine) (Ctrl+Alt+End) | The emergency reset: stops whatever is running and restarts the machine, like Ctrl+Alt+Del on the board; the BASIC program in memory is lost |
| Paste text (Alt+V) | Type the text on the clipboard into the machine, as if you typed it |

**View**: the window size (x1 is 640 × 480, up to x4), the border, the scaling, full screen
(Alt+Enter, without menus) and the status bar. The border is what surrounds
the 512 × 384 drawing area: **Full** shows what the real machine sends to
the screen (640 × 480), **Small** (576 × 432) crops it, and **No border**
leaves just the drawing area. It is remembered for next time. The sizes at
which the window does not fit on the screen are greyed out, marked «does not
fit on this screen»: with the full border, x2 needs a screen of about
1920 × 1080 (taller if the status bar is shown), and x3 and x4 a bigger one.
If the saved size does not fit (on another screen, or with another border),
the window takes the largest size that fits and the status bar says so.
With two screens, the one the window is on counts: if you move it to one
where it does not fit, it shrinks the same way; if you move it to a bigger
one, it does not grow by itself, so choose the size in the menu. To see it
bigger, use full screen. **Scaling**
says how the picture fills the window when you make it bigger: **Keep the
aspect ratio** (the usual: as big as fits without distortion), **Integer
scale** (only x1, x2, x3..., with every pixel the same size) or **Fill the
window**, even if the picture gets stretched. When the scale is not a whole
number, the picture is enlarged with the pixel edges smoothed, without some
rows thicker than others.

**Draw with** says what does that work: the graphics card, with
**Direct3D 11** (on Windows) or **OpenGL**, or **the CPU**. With the
graphics card the emulator uses much less CPU, above all in full screen (at
1900 × 1000, about three and a half times less), and the picture is the
same. **Automatic**, the usual, uses Direct3D 11 on Windows and OpenGL on
Linux, and says which one it is using. It changes at once (the window
flickers when it switches) and is remembered; if the one chosen does not
work on your PC, the CPU draws and the status bar says so.

**Options**

| Item | What it does |
|---|---|
| Language | English, Spanish or automatic (the language of your system). It changes the menus and the machine ([see below](#language)) |
| Mute | No sound |
| Unlimited CPU speed | Run the machine as fast as your PC allows ([see below](#speed)) |
| Strict mode | Warn about anything a program does that the real machine would not allow (for programmers) |
| Hide the PC pointer over the picture | For programs that draw their own mouse pointer |
| Programs outside the card | What to do when you open a program that is not on the SD card: ask, copy it to the card, or use its folder as the card |

**Debug**: the debugger window (Alt+D), loading a program's symbols, one
instruction (Alt+N), to the end of the frame (Alt+F), the GDB server, the
BASIC debugger (Alt+B) and its server for VS Code, and the strict mode
warnings. See [Debugging](#debugging).

**Help**: the keyboard and shortcuts, this documentation (the copy in the
package, which works offline, or else the one on the web), and the version.

### The keyboard

You type as on any PC, with your own keyboard layout: what is printed on the
key is what you get. BASIC and its editor use the PC keys directly:

| Key | On ZX-V |
|---|---|
| Enter | Store the line, or run a command |
| Esc | **BREAK**: stop a running program. In the editor, undo the changes to the line |
| Tab | **EDIT**: the editor's options menu |
| Arrow keys, Home, End, Page Up, Page Down, Ctrl+Left/Right | Move around the listing |
| Backspace, Delete | Delete to the left or under the cursor |
| Ctrl+Alt+Del, Ctrl+Alt+End | Emergency reset: restarts the machine; the program in memory is lost |

Windows keeps Ctrl+Alt+Del for itself, and some Linux desktops do too: that
is why the emulator also restarts with **Ctrl+Alt+End** (like Windows Remote
Desktop), and there is **Machine > Ctrl+Alt+Del (restarts the machine)**.
Ctrl+Alt+End only restarts in the emulator: on the board, which does not
have that problem, it reaches the program like any other key.

The editor is explained in [The editor](basic/editor.md).

Because Ctrl belongs to the machine, all the emulator's shortcuts use **Alt**.
Alt on its own does not open the menu bar.

| Shortcut | What it does |
|---|---|
| Alt+O, Alt+L | Open; reopen the last file |
| Alt+G | Save the BASIC program to the card |
| Alt+I, Alt+U | Save a snapshot; go back to it |
| Alt+V | Paste text |
| Alt+R | Full reset |
| Alt+P | Pause or continue |
| Alt+S | Save a screenshot |
| Alt+W | Record video, or stop |
| Alt+Enter | Full screen |
| Alt+D | The debugger |
| Alt+B | [The BASIC debugger](tools/basic-debugger.md) (in `zxv-sdl` and the web version, Alt+B changes the border) |
| Alt+N, Alt+F | One instruction; to the end of the frame |
| Alt+Q | Quit |

**The Spectrum keys.** Some programs, especially those that come from the
ZX Spectrum, read the keyboard as the Spectrum's grid of keys (with `IN` or
`INKEY$`). For them, your PC keyboard also presses the Spectrum keys: letters
and digits are themselves, Shift is CAPS SHIFT, Ctrl is SYMBOL SHIFT,
Backspace is DELETE (CAPS SHIFT + 0), Esc is BREAK (CAPS SHIFT + SPACE) and the
arrow keys are CAPS SHIFT + 5, 6, 7 and 8. Punctuation follows the symbol your
key produces: the key that types `"` presses SYMBOL SHIFT + P, whatever your
layout. You do not need to think about this in normal use.

### Mouse and gamepads

**The mouse** does not need to be captured: while the PC pointer is over the
picture, the machine's pointer goes to the same place, and the buttons and the
wheel are the machine's. When it leaves the picture, it is your PC's pointer
again. If a program draws its own pointer, **Options > Hide the PC pointer over
the picture** removes the duplicate.

**The mouse coordinates**: with the pointer over the drawing area, the status
bar says which point you are pointing at, with the numbers to type in your
program. It helps you decide where a text or a graphic goes while you try a
game:

```
AT 10,5 · x,y 43,85 · PLOT 43,90
```

It is **a single point, given in three ways**: the first one in characters, and
the other two in pixels:

| What you see | Unit | Order | Counted from | For |
|---|---|---|---|---|
| `AT 10,5` | **Characters** of 8 × 8 pixels | Row, column | Top left | `PRINT AT`, `SCREEN$`, `ATTR` |
| `x,y 43,85` | **Pixels** | x, y | Top left | `SPRITE`, `TILE`, `BOX`..., and C programs |
| `PLOT 43,90` | **Pixels** | x, y | **Bottom** left | `PLOT`, `CIRCLE`, `POINT` |

So, with those numbers:

```
10 PRINT AT 10,5; "A"
20 BOX 2, 43,85, 20,10
30 PLOT 43,90
```

writes the letter in the character you are pointing at (pixel 43,85 is in
column 5, which goes from x 40 to 47, and in row 10, from y 80 to 87), puts the
corner of a rectangle there and draws that same pixel.

- **Mind the order:** `AT` gives the **row** first (vertical) and then the
  column, as in `PRINT AT`; pixels give the **x** first (horizontal).
- **Mind the `y`:** the one of `x,y` grows downwards, and the one of `PLOT`,
  upwards, as on the Spectrum. You cannot use one for the other. `PLOT` does
  not reach the bottom 16 lines of pixels: there, only the other two are shown.
- **The pixels are those of ZX-V**, not those of your monitor: they do not
  change with the size of the window. They depend on the mode on the screen:

  | Mode | Characters (rows, columns) | Pixels (x, y) |
  |---|---|---|
  | 0 | 0 to 23, 0 to 31 | 0 to 255, 0 to 191 |
  | 1 | 0 to 47, 0 to 63 | 0 to 511, 0 to 383 |

  The BASIC editor is in mode 1: read the numbers with your program running,
  not in the editor.
- **With `SCROLL`, `RASTER SCROLL` or a page bigger than the screen**, they are
  those of the point **of the page** seen there, which is where all those
  commands draw, and they can be higher than the ones in the table. `MOUSE 0`
  and `MOUSE 1`, on the other hand, are pixels counted from the corner of the
  screen.
- Over the border there are none. If a message of the bar does not fit next to
  them, they go away while the message is shown.

Since 1.1.0.

**Gamepads** work as soon as you connect them, up to four; the first is player
1, the second, player 2, and so on. The d-pad or the left stick are the directions, and the
buttons are:

| Gamepad (Xbox names) | ZX-V |
|---|---|
| A | Fire 1 |
| B | Fire 2 |
| X | Fire 3 |
| Y | Fire 4 |
| LB | L |
| RB | R |
| Start (Menu) | Start |
| Back (View) | Select |

On a PlayStation pad that is ✕, ○, □, △, L1 and R1. The PC keyboard is not turned into
a gamepad; most games, like *Estela*, accept both the keyboard and a gamepad.

### The SD card

The machine keeps your files on its SD card. In `zxv` you can choose, in
**File > SD card**:

- **The usual one (Documents/ZX-V):** the default. The first time, `zxv`
  creates this folder and copies the examples into it.
- **A folder...:** any folder of your PC acts as the card. Everything the
  machine saves goes into it, and anything you copy there with your file
  manager is on the card. **Open the folder** shows it in your file manager.
- **A card image...:** a `.img` file containing a whole card, formatted as
  FAT, FAT32 or exFAT. It can be a copy of a real ZX-V card, which you can make
  with `dd` on Linux or a tool such as Win32 Disk Imager on Windows, and you
  can write an image back to a card.
- **No card:** as if the card had been taken out. BASIC then reports
  `U No SD card`.

A folder card behaves like a real card: names are not case sensitive
(`GAME.ZVB` and `game.zvb` are the same file) and programs cannot see anything
outside the folder. File names can use only unaccented letters, digits and
some symbols, up to 63 characters; files with other names do not show up.
And, as on the card, a file the machine has open cannot be opened for
writing, removed or renamed (`ZXV_E_ACCESS`). The `EXT:` drive does allow it,
as the `zxv-link` server does. On Windows, a folder also refuses the names
Windows keeps for its devices: `CON`, `PRN`, `AUX`, `NUL`, `COM1` to `COM9`
and `LPT1` to `LPT9`, with any extension (`F Invalid file name` in BASIC,
`ZXV_E_NAME` in C); on the real card and in an image they are ordinary names.

**`sdimg`** creates and fills card images from the command line:

```sh
sdimg new card.img 64 fat32          # a new 64 MB image (fat, fat32 or exfat)
sdimg put card.img game.zvb /game.zvb   # copy a file into the image
sdimg get card.img /game.zvb game.zvb   # copy a file out of it
sdimg mkdir card.img /games          # create a folder
sdimg ls card.img /                  # list a folder, with dates
```

| Command | What it does |
|---|---|
| `new IMAGE MEGABYTES [fat\|fat32\|exfat]` | Creates an empty image of that size. Without the format, it picks the one that suits the size |
| `put IMAGE FILE PATH` | Copies a file from the PC into the image. It creates the folders of the path that are missing |
| `get IMAGE PATH FILE` | Copies a file from the image to the PC |
| `mkdir IMAGE PATH` | Creates a folder, and those before it if they are missing |
| `ls IMAGE [PATH]` | Lists a folder (without the path, the root): the name, the size and the date |

`sdimg` speaks your system's language; `--lang en` or `--lang es` before the
command changes it.

**The `ROM:` drive**, with the built-in examples, is the `romdisk.bin` file that
sits next to the emulator. If it is missing, `ROM:` is empty.

### The EXT: drive

**The `EXT:` drive** is the folder that, on the real machine, another device
serves through the J5 header or over Wi-Fi (see [The EXT:
drive](hardware/firmware.md#the-ext-drive)). In the emulator the emulator
itself serves it; in `zxv`, from **File > EXT: drive**:

- **A folder...:** that folder is `EXT:`. The machine can read and write in
  it, with the same name rules as the card. **Open the folder** shows it in
  your file manager.
- **No server:** like the board with nothing connected: everything on `EXT:`
  gives `V Disk error (no server for EXT:)`.

It can be changed while the machine is running, without restarting it, and
it is remembered. In `zxv-sdl` and `zxv-cli`, with `--ext FOLDER`; without
it, `EXT:` has no server. In the web version, from its File menu, in Chrome
and Edge (see [The web version](#the-web-version)).

### Opening files

**File > Open...** (Alt+O), dragging a file onto the window, or naming it on
the command line (`zxv game.zvb`) all do the same:

| File | What happens |
|---|---|
| `.zvb`, `.zxv`, `.tap`, `.tzx` | The machine is reset and the program is loaded with `LOAD`, exactly as you would on the machine. If it is in a subfolder of the card, the emulator first changes to that folder with `CD`, in case the program loads more files from it |
| `.bas` | A BASIC listing in plain text: like a program, it is loaded with `LOAD` (the BASIC turns it into a program, checking each line) |
| `.txt` | A text, typed into the editor for you, line by line: a listing, or commands such as `RUN` |
| `.zxvs` | A snapshot: the machine continues from where it was saved |
| `.img`, or a folder | It becomes the SD card |

**Programs from outside the card.** A program has to be on the card to be
loaded, so if it is somewhere else the emulator asks you to choose:

- **Copy it to the card**, to its main folder, together with the files next to
  it that have the same name (such as a game's `.gfx` graphics).
- **Use its folder** as the card until you choose another one. Anything the
  program saves goes into that folder.

**Options > Programs outside the card** can make the choice for you every time.

A `.bas` listing is the easiest way to write programs in your favourite text
editor: a text file with numbered lines, keywords spelt out (`PRINT`, `GO TO`),
in capitals or not. It loads on the real machine too, from the card
([Listings in text](basic/reference.md#listings-in-text)). Type `RUN` once it
is loaded.

### Snapshots

A **snapshot** (`.zxvs`) stores the complete state of the machine: memory, the
screen, the sound chips, the clock, the language and the current folder.
Loading it continues exactly from that moment, as if the machine had never
stopped. It is a quick way to save a game in the middle, or to go back to a
known point while you experiment:

- **Alt+I** saves a snapshot: it asks for a file name, suggesting the last
  one. **Alt+U** goes back to the last snapshot saved or loaded.
- **File > Load a snapshot...**, Open, or dragging the file onto the window
  load any snapshot.

A snapshot does **not** contain the SD card: when you load one, the card is the
one in use now. It does record which files and folders the machine had open
(on `SD:`, `ROM:` and `EXT:`) and how far it had got in each, and loading it
opens them again, with whatever they hold by then: that way a program with
[banks](sdk/README.md) keeps loading them. If one is no longer there, you get a
warning and the program finds it closed; if you rebuilt the program in between,
its banks give `ZXV_E_CHANGED` (it has to be loaded again). The emulator's
settings are not saved in it either, nor is the key click: it stays as you have
it now.

### Screenshots, sound and video

- **Alt+S** (File > Save screenshot) saves the screen as you see it, with the
  border from **View > Border**, as `zxv-DATE-TIME.png` in *Pictures/ZX-V*.
- **File > Record sound...** records everything the machine plays to a WAV file
  (48 kHz, stereo, 16 bits) until you stop it.

- **Alt+W** (File > Record video...) records the screen with its border
  (640 × 480, at 60 frames per second) and the sound to a WebM video (VP9 and
  Opus) until you stop it: for a game's videos, on a website, on itch.io or
  on YouTube. The picture comes out sharp, without the window's filter or
  size. A minute of play takes about 5 MB. Since 1.0; `zxv-sdl` does it with
  Alt+W and `zxv-cli` with `--video` (below), the best for a video made with
  a script: it always comes out the same.

### Speed

The emulator runs the machine at its real speed: 60 frames per second, with a
144 MHz processor. **Options > Unlimited CPU speed** lets the processor run as
fast as your PC can (up to twenty times more work per frame), while the
screen and the sound stay at their normal 60 frames per second. Programs that
synchronise with the screen (most games) look the same; long BASIC
calculations finish much sooner.

The emulator carries the same ROM as the machine, byte for byte, and counts
the cycles of each instruction as the board's processor does (a division, for example, takes 19), also what running the ROM from
flash costs and the memory waits (when a load or store meets the code
fetch in the same RAM bank), so a native program runs almost as fast on
both. Almost:
on the real machine some ROM drawing calls take a little longer when the
flash cache misses (up to 10 % more). See the [SDK guide](sdk/README.md)
for measuring.

### Language

**Options > Language** chooses English or Spanish (or *Automatic*, your
system's language, or English if it is neither). It changes:

- the emulator's menus and windows, the next time you open `zxv`;
- the machine's language (BASIC's messages and editor), when you reset it
  (Alt+R).

A program can also change the machine's language with `LANGUAGE "en"` or
`LANGUAGE "es"`; `zxv` remembers that choice, just as the real machine does.

New translations of the menus can be added without recompiling: a `zxv_XX.qm`
file in a folder called `idiomas` next to the program.

## The simple window (`zxv-sdl`)

`zxv-sdl` shows the machine in a window without menus. You type and use the
mouse as in `zxv`, and you control the emulator with these keys:

| Key | What it does |
|---|---|
| Alt+Enter | Full screen |
| Alt+S | Save a screenshot (`zxv-NNNN.bmp`, in the current folder) |
| Alt+W | Start recording video (`zxv-NNNN.webm`, in the current folder) or stop it |
| Alt+R | Full reset |
| Alt+I, Alt+U | Save a snapshot (in `zxv.zxvs`, or the last one opened); go back to it |
| Alt+P, Alt+N, Alt+F | Pause or continue; one instruction; to the end of the frame |
| Alt+D | Debug panel over the picture: CPU, VRAM, sound, line table, none |
| Alt+B | The border: full (640 × 480), small, none (with the debug panel it is always shown whole) |
| Ctrl+Alt+Del | Emergency reset: restarts the whole machine, as in `zxv` and the web version |
| Ctrl+Alt+End | The same, for when the system keeps Ctrl+Alt+Del (as in `zxv`) |
| Alt+Q | Quit |

`zxv-sdl` has **no SD card** unless you give it one with `--sd FOLDER` or
`--sd-image FILE`. If you open a program from outside, its folder becomes the
card. You can drop files on the window, as in `zxv`. By default its machine and
messages use your system's language.

## Command-line options

`zxv`, `zxv-sdl` and `zxv-cli` accept the same options (`--help` lists them
all; the window ones, such as `--scale`, `--border` and `--no-sound`, only
`zxv` and `zxv-sdl`). These are the ones you are most likely to use:

| Option | What it does |
|---|---|
| `FILE` | Open a file at start-up, as with File > Open (`zxv`, `zxv-sdl`) |
| `--sd FOLDER` | Use FOLDER as the SD card |
| `--sd-image FILE` | Use a card image as the SD card |
| `--ext FOLDER` | Serve FOLDER as the `EXT:` drive (otherwise `EXT:` has no server) |
| `--romdisk FILE` | The `ROM:` drive (by default, `romdisk.bin` next to the program) |
| `--lang XX` | The machine's language, `en` or `es`, for this session only. In `zxv-sdl` and `zxv-cli` it is also the language of the emulator's messages |
| `--no-click` | No click on the editor's keys (it can also be turned off in its EDIT menu) |
| `--boot-menu` | Starts in the [start-up menu](basic/editor.md#the-start-up-menu) (it can also be turned on in its EDIT menu) |
| `--no-keyboard` | The machine sees no keyboard, like a board without one: with a gamepad, the [start-up menu](basic/editor.md#the-start-up-menu) comes up by itself. Keys still get through (since 1.3.0) |
| `--scale N` | Window size, 1 to 4 (`zxv`, `zxv-sdl`) |
| `--border SIZE` | The border: `full` (`completo`, 640 × 480), `small` (`pequeño`) or `none` (`ninguno`) (`zxv`, `zxv-sdl`) |
| `--no-sound` | No sound (`zxv`, `zxv-sdl`) |
| `--turbo` | Unlimited CPU speed |
| `--cpu-hz N` | Emulated processor speed in Hz (default 144000000) |
| `--clock DATE` | The clock: `host` (your PC's time, the default), `"2026-01-31 12:00:00"` (that time at start-up, then running), or `off` (no time until a program sets it) |
| `--type TEXT` | Type TEXT at start-up. `\n` or `{ENTER}` is Enter; also `{ESC}`, `{TAB}`, `{BS}`, `{DEL}`, `{UP}`, `{DOWN}`, `{LEFT}`, `{RIGHT}`, `{HOME}`, `{END}`, `{PGUP}`, `{PGDN}`, `{F1}`...`{F12}`, `{CTRL+END}`, `{SHIFT+UP}`, `{CTRL+S}` (Ctrl or Shift with one of those keys, or with a letter or a digit); `{WAIT n}` waits n frames, `{RESET}` presses Ctrl+Alt+Del, `{MOUSE dx,dy,buttons,wheel}` moves the mouse dx and dy pixels, leaves its buttons like that (those of [`MOUSE 2`](basic/reference.md#mouse): 1 left, 2 right, 4 middle; without them, released) and turns the wheel that many steps (up is positive; without them, none) and `{JOY bits}` holds gamepad 1 with those buttons (those of [`JOY`](basic/reference.md#joy)) until the next `{JOY}`: `{JOY 1}{WAIT 60}{JOY 0}` pushes it right for one second; `{JOYn bits}` does the same with the gamepad of `JOY n` (0 to 3): `{JOY2 16}` |
| `--paste FILE` | Type the contents of a text file (a BASIC listing, for example) after `--type`, much faster than key by key |
| `--load-snapshot F.zxvs` | Start from a snapshot |
| `--save-snapshot F.zxvs` | Save a snapshot at the end (`zxv-cli`) |
| `--frames N` | Stop after N frames (60 per second) |
| `--screenshot F.bmp` | Save the screen at the end: the one of the last frame of `--frames`, even if what `--type` types (and its `{WAIT}`) ends earlier. For another moment, `--shots` with `--shots-from` |
| `--shots PREFIX` | Save the screen of every frame, `PREFIX00001.bmp`, `PREFIX00002.bmp`... (`zxv-cli`): the frames of an animation. With `--shots-every N`, only one of every N frames; with `--shots-from N`, from frame N on |
| `--wav F.wav` | Record the sound to a WAV file |
| `--video F.webm` | Record the screen with its border and the sound to a WebM video, from the start (in `zxv-cli`, until `--frames`). Since 1.0 |
| `--strict` | Strict mode: warn about anything the real machine would not allow |
| `--version` | Print the ZX-V version (`ZX-V 1.4.0`) and exit. On Windows `zxv` has no console: its version is in **Help > About ZX-V** |

The rest are for programmers (the [SDK guide](sdk/README.md#debugging)
tells how to debug):

| Option | What it does |
|---|---|
| `--gdb PORT` | GDB server on `127.0.0.1:PORT`: the machine waits stopped for GDB to connect |
| `--basic-debug PORT` | The BASIC debugger on `127.0.0.1:PORT`, for the VS Code extension |
| `--debug` | Starts stopped at the [console debugger](tools/debugger.md#without-a-window-zxv-cli---debug) (`zxv-cli`) |
| `--panel VIEW` | A debug panel over the picture: `cpu`, `vram`, `sound` (`sonido`) or `lines` (`lineas`). In `zxv-cli` it shows in the screenshot |
| `--profile F.txt` | A sampling profile: on each line, an address, its samples and, after `<`, the call stack |
| `--symbols F.elf` | The program's ELF: with `--profile`, the code bank of each sample |
| `--fail-on-warning` | Exits with code 4 if strict mode warned about something |
| `--test` | Test mode: a program can end the emulator with an exit code and write to the console |
| `--rom FILE` | Another ROM, raw (loaded at `10040000`); without it, the one built into the emulator |
| `--elf FILE` | Loads an ELF program and starts at its entry point |
| `--load FILE@ADDR` | Loads a raw binary at address `ADDR` (in hexadecimal) |

### `zxv-cli`: the machine without a window

`zxv-cli` has no window, no sound output and no keyboard: it runs as fast as it
can, typing what you tell it to, and saves what you ask for. It is useful for
scripts, automatic tests and making screenshots for documentation. Like
`zxv-sdl`, it has no SD card unless you give it one, and its machine is in
English unless you use `--lang`.

Run a BASIC listing and take a screenshot after six seconds. `--paste` types
the file after anything given with `--type`, so make `RUN` the last line of
`program.bas`:

```sh
zxv-cli --paste program.bas --frames 360 --screenshot result.bmp
```

Load a game from the card, wait, and record ten seconds of its music:

```sh
zxv-cli --sd mycard --type 'LOAD "game"\n' --frames 600 --wav music.wav
```

### `zxv-check`: checking listings

`zxv-check` checks a BASIC listing (`.bas`) without the machine: it reads
each line as `LOAD` does (the same tokenizer and the same syntax check as
the editor when you press Enter) and tells which ones have errors, without
stopping at the first one. It also warns about repeated line numbers. It
comes with the emulator; the ZX-V extension for VS Code
uses the same to mark errors as you type.

```sh
zxv-check game.bas
```

```
game.bas:12:7: error: C Nonsense in BASIC
game.bas:30:1: warning: repeated line number: LOAD keeps the last one
```

Each problem gives the file line and the column (in characters), like
compilers do, so editors understand it. `--lang en` or `--lang es` picks
the language of the reports (otherwise, the system's), and `--json` gives
it as JSON. It exits with 0 if there are no errors, with 1 if there are,
and with 2 if it could not read the file or the options are wrong.
`--version` prints the version and exits.

It only looks at the syntax of each line: the errors that come up when the
program runs (a variable that does not exist, a `NEXT` without `FOR`...)
come from `RUN`.

`zxv-check --keywords` gives the BASIC's keywords as JSON, taken from the
tokenizer itself: their codes, which ones are functions and where they are
recognised (at the start of a statement, anywhere, or only in `SAVE`,
`LOAD`, `VERIFY` and `MERGE`). It is for editors, such as the VS Code
extension; `zxv-check.js` gives it with `check_keywords()`.

#### Converting Spectrum programs

ZX-V loads Spectrum BASIC programs directly (see [Tape
files](basic/reference.md#tape-files)), and nearly all their tricks work. What
does not work is Z80 machine code, including the Spectrum ROM's, which many
programs called with `RANDOMIZE USR`. `zxv-check --spectrum` reads a tape,
converts its programs into ZX-V programs and says what will not work (the
tricks that work as they are and the ones that have another way, in [Coming
from the Spectrum](basic/spectrum.md)):

```sh
zxv-check --spectrum game.tap
zxv-check --spectrum game.tzx -o conversion/game
```

The output goes next to the tape, with its name, or where `-o` says (the
path without an extension; the folder must exist):

- Each BASIC program on the tape, as **`game.bas`** (to read and edit it)
  and **`game.zvb`** (to load it, with its start line and its variables). If
  the tape has several, the second one is `game2`, the third `game3`...
- The blocks the programs load with `LOAD "" CODE` or `LOAD "" SCREEN$`, each
  in its own file, named after its header: a screen as `.scr`, anything else
  as `.bin`.

What changes in the program:

| On the Spectrum | On ZX-V |
|---|---|
| `RANDOMIZE USR 3582`, `3280`, `3282` and `3190` (scroll the screen up one line) | `SCROLL LINE 0,23` |
| `RANDOMIZE USR 3584` (scroll rows 9 to 23) | `SCROLL LINE 9,23` |
| `RANDOMIZE USR 3435` and `3503` (clear the screen) | `CLS` |
| `RANDOMIZE USR 0` and `4535` (reset, erase the program) | `NEW` |
| `RANDOMIZE USR 3756` (copy to the printer) | `COPY` |
| `RANDOMIZE USR 4867` (stop) | `STOP` |
| `RANDOMIZE USR 7997` and `LET z=7997-USR 7997` (wait for a key and time how long it took) | `PAUSE 7997`, and with `TIME` |
| `65536-USR 7962` (free memory) | `FREE` |
| `PEEK 2899`, `PEEK 2815` and `PEEK 2816` (checking which machine it is) | what they give on a 48K: 165, 34 and 128 |
| `LOAD ""` and `LOAD "name"` from the tape | the file that came out: `LOAD "game2"`, `LOAD "screen.scr" SCREEN$`, `LOAD "data.bin" CODE 40000` |

`RANDOMIZE USR` also leaves a seed for `RND`; if the program uses `RND`, the
conversion sets the same one with `RANDOMIZE`, so the random numbers come out
as on the Spectrum. The address may also be written as `VAL "3582"`.

The report gives each change (`note`) and each thing that cannot be converted
(`warning`), with the line of the `.bas` that came out:

```
game.bas:2:1: note: RANDOMIZE USR 3582 (scrolled all 24 screen rows up one row): now SCROLL LINE 0,23
game.bas:7:1: warning: USR 32768: Z80 machine code, which does not work on ZX-V
game.bas:8:1: warning: POKE 23613: a system variable ZX-V does not imitate (it does not do what it did on the Spectrum)
game.bas:9:1: warning: an empty FOR used as a pause: on ZX-V it runs about 200 times faster (use PAUSE, WAIT or SPEED 0)
```

It warns about:

- **machine code** (`USR` below 65536 that is not in the table above) and
  the ROM routines that have no translation (clearing only the lower part,
  3438; clearing rows 10 to 23, 3652; the tape and beeper ones);
- `PEEK` and `POKE` into the **ROM** (it reads 0) and into the **system
  variables** ZX-V does not imitate (see [The virtual Spectrum
  memory](basic/reference.md#the-virtual-spectrum-memory)), and the ports
  it does not imitate;
- **empty `FOR` loops** used as pauses;
- numbers whose **hidden form** is not the one shown (a trick to hide
  values): the `.zvb` uses the hidden one, like the Spectrum, and the `.bas`
  the one shown;
- `MERGE ""`, `VERIFY ""` and `LOAD "" DATA`, which are not converted.

It ends with 0 if it could convert, even with warnings, and with 1 if there
was any error: a tape without programs, a damaged program, a file that cannot
be written or a changed line that fails the syntax check (it is left as it
was).

`--spectrum` is from 0.13.0.

## The web version

The web version is the same machine running in your browser, with the same
ROM, BASIC and `ROM:` drive. Unzip `zxv-web.zip` and open `index.html`: it
works straight from the disk, or from any web server. It takes about 2 MB, with
the examples and the ROM disk. The `play/` folder is another page, the one for
[publishing a game](sdk/web.md) on its own.

Click on the picture so that it receives the keyboard. Browsers do not allow
any sound until you press a key or click, so the machine starts silent.

**The menus** are like those of `zxv`, and so are the Alt shortcuts (with the
left Alt key):

| Menu | Items |
|---|---|
| File | Open... (Alt+O), The SD card..., EXT: drive: a folder on the PC..., EXT: drive: no server, Save the program... (Alt+G), Save a snapshot (Alt+I), Back to the snapshot (Alt+U), Download the snapshot, Save the image (Alt+S), Record the sound |
| Machine | Reset (Alt+R), Ctrl+Alt+Del (restarts the machine), Paste text (Alt+V), Stop/Continue (Alt+P), One instruction (Alt+N), Debug panel (Alt+D) |
| View | Sound on or off, Change the border (Alt+B), Full screen (Alt+Enter), Options..., Open in a separate tab (only when the page is inside another one) |
| Help | The keyboard and shortcuts (with the ZX-V version in its title), the documentation (on the web), the project (GitHub), the terms of use and the third-party notices |

Ctrl+Alt+Del is in the Machine menu because your operating system keeps those
keys for itself.

**The SD card** is stored in the browser, so it is still there the next time
you open the page. The first time, it contains the examples. **File > The SD
card...** shows it: you can browse folders, **upload files** from your PC,
**download** files to your PC, create folders, delete files and open them.
With the **Programs only** box ticked, the list keeps just the folders and what
can be run (the `.zxv`, `.zvb`, `.tap` and `.tzx` programs and the `.bas`
listings), without their graphics or music; the box is remembered.
Files you drag onto the page are copied to the card (to the folder shown in the
card window) and the first one is opened. What programs save is written to the
browser's storage every three seconds and when you leave the page.

The card lives in that browser only: another browser, or another computer, has
its own card. If you clear the site's data in your browser, the card is
erased. Download the files you want to keep.

**Open** (Alt+O) copies the file to the main folder of the card and opens it
as `zxv` does:

- A program (`.zvb`, `.zxv`, `.tap`, `.tzx`) or a `.bas` listing: the
  machine restarts and loads it with `CD` to its folder and `LOAD`. The
  BASIC turns the `.bas` into a program and checks each line.
- A `.txt` is typed into the editor; a `.zxvs` snapshot is loaded.
- A music file (`.zxm`, `.pt3`, `.mod`, `.s3m`, `.xm`, `.vgm`, `.vgz`) or a
  `.wav` sound stays on the card, and the page tells you how to use it:
  `LOAD "/x.pt3" MUSIC: MUSIC PLAY` to hear the music, or
  `LOAD "/x.wav" SAMPLE 0` for the sound.

**Paste text** (Machine, Alt+V) types the text on the clipboard into the
machine, as in `zxv`. The browser may ask for permission to read it.

**Record the sound** (File) records everything that plays until you choose
the same item again, which is then called **Stop recording the sound**:
`zxv.wav` is downloaded (48 kHz, stereo).

**The `EXT:` drive** can be a folder on your PC, in **Chrome and Edge**
only (Firefox and Safari cannot). **File > EXT: drive: a folder on the
PC...** chooses it, and **EXT: drive: no server** lets it go:

- The folder is copied to the page's memory (256 MB at most) and kept in
  sync every second and a half, both ways: what the machine saves or deletes
  on `EXT:` goes to the folder, and what you change in the folder (a listing
  you edit in your editor) reaches the machine. If both change at the same
  time, the machine wins.
- Files whose names start with a dot are left alone.
- The browser remembers the folder. If Chrome asks and you choose to allow
  it on every visit, when you open the page again it uses the folder again
  without asking.
- Without a folder, `EXT:` has no server, like the board with nothing
  connected.

**The mouse coordinates** are at the bottom, next to the frame number: `AT`, the
row and the column in characters; `x,y`, the pixels from the top, and `PLOT`,
the pixels from the bottom. They are the same as in `zxv`: see [Mouse and
gamepads](#mouse-and-gamepads).

**Snapshots**: Alt+I keeps a snapshot inside the page and Alt+U goes back to
it; **File > Download the snapshot** saves it as a `.zxvs` file, which you can
open later in the web version or in `zxv`.

**Options** (View > Options...): the language (of the page and of the machine;
by default, your browser's; the address can also carry it:
`index.html?lang=en` or `?lang=es`), the border and the scaling (the same as in `zxv`:
the picture takes all the room of the page, keeping the aspect ratio, in whole
multiples or filling it), strict mode, unlimited CPU speed and hiding the
pointer over the picture. The machine's language changes when you reset it.
The border and the scaling are remembered, and Save the image (Alt+S) saves
what you see, with that border.

**What it does not have:** card images (`.img`), video recording, the GDB
server and the debugger windows; in Firefox and Safari, the `EXT:` drive with a folder on
the PC. The debug panel (Alt+D) is there.

### Putting it on your website

The contents of `zxv-web.zip` can be uploaded as they are to any web server, or
to sites like **itch.io**: create a project of type *HTML*, upload the zip and
mark it as *This file will be played in the browser*. The page adapts to the
size it is given (960 × 720, for example), and View > Full screen works if you
enable itch.io's full-screen button. To publish **a game of yours**, a page of
its own is better, one that starts it without going through the BASIC:
[Publishing your game on the web](sdk/web.md).

On sites like itch.io the page runs inside a frame from another domain, and
some browsers (Safari, and possibly Firefox) do not let such frames store
anything. Then the card only lasts while the page is open, and the page tells
you so. **View > Open in a separate tab** opens the emulator on its own, where
the card is stored normally. Inside a frame you cannot choose the folder for
the `EXT:` drive either: for that, open it in a separate tab too. Downloads
from inside a frame depend on what the site allows.

## Debugging

The emulator is also a complete development environment for native programs:

- in `zxv`, the **debugger** window (Alt+D): disassembly, breakpoints, watches,
  registers, memory, stack, the video and sound chips, and the symbols of your
  program ([its manual](tools/debugger.md));
- in `zxv-sdl` and the web version, a **debug panel** drawn over the picture;
- in `zxv-cli`, a console debugger (`--debug`);
- a **GDB server** (`--gdb PORT`, or Debug > GDB server... in `zxv`) to debug C
  programs with GDB, line by line;
- the ROM's **BASIC debugger**: in `zxv`, its window (Debug > BASIC...,
  Alt+B), and for the VS Code extension, its server (`--basic-debug PORT` in
  `zxv`, `zxv-sdl` and `zxv-cli`, or Debug > BASIC debugger server... in
  `zxv`);
- **strict mode**, which warns about anything that would fail on the real
  machine.

All of this is explained in the [SDK guide](sdk/README.md), except the BASIC
debugger, which has [its own manual](tools/basic-debugger.md).

### The BASIC debugger

With its window open (Debug > BASIC..., Alt+B), a ROM BASIC program stops at
the line or the statement you say, or when it raises an error, and shows the
listing, the variables, the stack of `GO SUB` and `PROC` and the expressions
you watch. You go on statement by statement (F11, F10, Shift+F11) and
continue with F5. It has its own manual, with a first use step by step:
**[The BASIC debugger](tools/basic-debugger.md)**.

The VS Code extension debugs the same thing from the editor, in its panel, in
an emulator with `--basic-debug` or on the board, through the J5 header or
over Wi-Fi (see [Loading programs from the
PC](hardware/firmware.md#loading-programs-from-the-pc-j5)).

