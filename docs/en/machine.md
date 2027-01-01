**English** · [Español](../es/machine.md)

# The machine

This page describes what ZX-V is like: what you see on the screen, what you
hear, how you control it, and how much room your programs have. It is the same
machine in the emulator and in the real hardware.

## At a glance

| | ZX-V |
|---|---|
| Processor | 32-bit RISC-V at 144 MHz |
| Memory | 520 KB of RAM in total; about 94 KB free for a BASIC program, and up to 240 KB for a native program |
| Screen | 256 × 192 or 512 × 384 pixels, with a border |
| Colours | 15 as standard; with palettes, 16 per line out of 65,536 (up to 64 on screen), any colour on any pixel |
| Video pages | Two, to draw one while you show the other |
| Sound | Two AY-3-8912 music chips (6 voices), twelve sample channels for recorded sounds and a beeper, in stereo |
| Storage | SD card, plus the built-in `ROM:` drive with the examples; and `EXT:`, a folder served by another device |
| Input | USB keyboard, mouse and up to four gamepads |
| Clock | Date and time, kept while the machine is off |
| Languages | English and Spanish |
| Rhythm | 60 frames per second |
| Picture output | HDMI or DVI, 640 × 480 at 60 Hz |

It starts straight into BASIC, and it also runs **native programs** written in
C for its processor (see the [SDK](sdk/README.md)).

## The screen

### Two resolutions

The screen has two **modes**. Each shows a rectangle of pixels (the *paper*)
surrounded by a coloured **border**:

| Mode | Pixels | Text (8 × 8 characters) | Used for |
|---|---|---|---|
| 0 | 256 × 192 | 32 columns × 24 rows | Programs and games: the classic resolution, with big pixels |
| 1 | 512 × 384 | 64 columns × 48 rows | Detailed graphics and lots of text. The BASIC editor uses it (it can also use mode 0) |

Both fill the same area of your TV: a mode 1 pixel is half the width and half
the height of a mode 0 pixel. In BASIC, `MODE 0` and `MODE 1` switch between
them. Your programs start in mode 0.

The screen is 640 × 480: around the paper there is a border of 64 pixels at
each side and 48 lines above and below.

### Colours

ZX-V has **15 colours**: eight colours at normal brightness and the same ones
bright (black is the same in both).

![The 15 colours](../images/machine-palette.png)

| Number | Colour | Number | Colour |
|---|---|---|---|
| 0 | Black | 8 | Black (bright) |
| 1 | Blue | 9 | Bright blue |
| 2 | Red | 10 | Bright red |
| 3 | Magenta | 11 | Bright magenta |
| 4 | Green | 12 | Bright green |
| 5 | Cyan | 13 | Bright cyan |
| 6 | Yellow | 14 | Bright yellow |
| 7 | White | 15 | Bright white |

Every pixel can have any of these colours, independently of its neighbours.

In BASIC, `INK` (the colour of text and drawings) and `PAPER` (the
background) take the colours 0 to 7 (8 and 9 have special meanings, explained
in the [reference](basic/reference.md)), and `BRIGHT 1` makes them bright; the
graphics commands for games (`BOX`, `DISC`, `SPRITE`...) use the numbers 0 to
15 directly. In those graphics, colour 8 means **transparent**: the pixels of a
sprite drawn in colour 8 let the background show through.

**Colour tables.** The machine can also *change how colours look* without
redrawing anything: a table says, for each of the 16 numbers, which colour is
shown. Programs use this for fades, flashing and colour-cycling effects (in
BASIC, `REMAP`). There are four such tables, and different parts of the screen
can use different ones.

**Palettes.** The 15 colours are the usual ones, but not the only ones: each
table has its own **palette**, which says what colour each of the 16 numbers
is, out of 65,536 (in BASIC, `PALETTE`). So each line of the screen can have
16 colours of your choice, and the whole screen up to 64.

![From the pixel in the page to the screen: the window, the line table, the remap and the palette](../images/machine-video-en.svg)

### Two pages

The machine has **two video pages**, two complete screens in memory. One is
shown while the other can be drawn on, and switching between them is instant.
Games use this to draw each frame on the hidden page and then show it all at
once, without flicker (in BASIC, `SCREEN` chooses the page to draw on and
`PAGE` the one shown).

BASIC uses the two pages in its own way: page 0, in mode 0, is your program's
screen, and page 1 is the editor (in mode 1, or in mode 0 if you choose it
in its menu). That is why a program's output and your listing do not mix:
when you run a program you see its screen, and when it ends a key takes you
back to the editor.

### Sprites, tile maps and layers

There are no hardware sprites: a **graphics engine** built into the ROM draws
everything into the page, very quickly. It can draw:

- **sprites** of any size, with transparent parts, mirrored, recoloured or
  scaled up and down;
- **tile maps**: screens or whole levels built from small square tiles (8 × 8
  or 16 × 16 pixels);
- **mode 7 floors**: a flat picture seen in perspective, for racing games or
  3D landscapes;
- lines, filled rectangles, circles, triangles and polygons, in one colour or
  with a two-colour pattern (with a see-through background, if you like).

Layers come from the order of drawing: a typical game draws the background of
the map, then the sprites, then the parts of the map marked as *in front*,
which can cover the sprites (a tree the player walks behind, for example).

![Layers: the map behind, the sprites and the map in front, and what is seen; and the 16 bits of a map cell](../images/sdk-layers-en.svg)

All this is available from BASIC ([the BASIC reference](basic/reference.md))
and from C ([the SDK](sdk/README.md)).

### The virtual playfield and scrolling

In mode 0 a page can be **larger than the screen**. The screen is then a
window that moves over a bigger picture:

| Page size | Screens | Good for |
|---|---|---|
| 256 × 192 | 1 | Normal use |
| 512 × 384 | 2 × 2 | Scrolling in all directions |
| 1024 × 192 | 4 wide | Side-scrolling games |
| 256 × 768 | 4 tall | Vertical scrolling games |

In BASIC, `MODE 0, 1024, 192` chooses the size, and `SCROLL x, y` moves the
window. **Scrolling is done by the video hardware**, without redrawing: the
picture moves for free, and a game only draws the column or row of scenery
that is about to come into view. The page wraps round at its edges, so a game
can scroll for ever.

The machine can also change some settings **line by line** down the screen:
the border colour, the colour table, and which part of the page each line
shows. This gives split screens (a scoreboard that stays still while the game
scrolls), parallax (distant scenery moving slower), border stripes like those
of old tape loaders, and water or road effects. In BASIC this is `RASTER`.

![The virtual field of mode 0: the four page shapes and the window that moves over them](../images/machine-playfield-en.svg)

## Text and characters

Text is written in characters of 8 × 8 pixels: 32 × 24 in mode 0 and 64 × 48 in
mode 1. In mode 0, BASIC keeps the bottom two rows for typing answers to
`INPUT` and for its messages, so a program has 22 rows for its text.

![The character set](../images/machine-charset.png)

The character set has the letters, digits and symbols of a computer keyboard
(including `£` and `©`), sixteen **block graphics** for simple drawings made of
quarter-squares (codes 128 to 143: an empty cell, then ▝ ▘ ▀ ▗ ▐ ▚ ▜ ▖ ▞ ▌ ▛ ▄ ▟ ▙ █, the same
as on the Spectrum; the [character set](basic/reference.md#character-set)
explains how they are numbered), and 21 **user-defined graphics** (UDGs),
characters whose shape your program can change. They start out as the letters
A to U.

The machine's own messages also have the Spanish letters (`á é í ó ú ü ñ ¿ ¡`
and their capitals), but they are not part of BASIC's character set. In your
programs you type the standard characters only: a letter with an accent, a
diaeresis, a tilde or a cedilla typed on the keyboard comes out without it
(`é` as `e`, `ñ` as `n`), `¿` and `¡` come out as `?` and `!`, and other
characters are ignored.

## Sound

ZX-V has these sound sources, mixed in **stereo**:

- **The beeper**: a simple speaker that is either on or off, like the one in
  the first home computers. With clever programming it can play surprisingly
  rich music. In BASIC, `BEEP`.
- **Two AY-3-8912 music chips**, the chip of the Spectrum 128 and many other
  computers and arcade machines of the 1980s. Each one has **three voices**
  (called A, B and C) that play notes, plus a **noise** generator for drums and
  explosions and an **envelope** that shapes the volume of a note. With two
  chips there are six voices at once: music on one chip and sound effects on
  the other, for example. The second chip starts silent, so music written for
  one chip plays exactly as on the original.
- **Twelve sample channels**, like the Amiga's, which play **recorded
  sounds** (hits, voices, instruments) at any pitch, each with its own volume
  and pan. The samples are kept in a 96 KB **sound memory**, separate from
  the processor's RAM.

The voices of the AY chips are spread across the stereo picture (A on the
left, B in the centre, C on the right). In BASIC, `PLAY` plays music written
as notes, with up to six voices, and `SOUND` controls the chips directly.
`SAMPLE` plays recorded sounds, loaded from WAV files. `MUSIC` plays tracker
music in the background: ZX-V's own format, `.zxm` (with both AY chips and
the sample channels), `.pt3` and other AY formats, MOD, S3M and XM (which it
converts when loading) and VGM. The details are in
[Sound and music](basic/reference.md#sound-and-music), in the BASIC
reference.

Native programs play the sample channels with the functions in
[Sample channels](sdk/reference.md#sample-channels) (see the `samples`
example), and they can also play digitised sound through an AY chip (see the
`digital` example).

The sound comes out through HDMI with the picture and, on the real machine,
also through an analogue line output.

![Sound: the two AYs, the beeper and the sample channels, up to the output](../images/machine-sound-en.svg)

## Input devices

- **Keyboard.** Any USB keyboard. You type as on a PC, with the keys of its
  layout. On the real machine, **Ctrl+Alt+F1**, **F2** and **F3** choose the
  Spanish, UK and US layouts (the choice is remembered); the emulator uses the
  layout of your PC.
- **Mouse.** A USB mouse with three buttons and a wheel. BASIC and C programs
  get a pointer position in screen pixels (in BASIC, `MOUSE`).
- **Gamepads.** Up to four USB gamepads (with a hub): generic ones, PlayStation
  DualShock 4 and DualSense, and wired Xbox 360, Xbox One and Series
  controllers (and compatible ones), but not wireless ones with their
  receiver (in the emulator, any gamepad your PC recognises). Each has the
  directions, four fire buttons, L and R (the upper shoulder buttons), Start
  and Select. The first gamepad also works as a *Kempston joystick* for
  programs written for the Spectrum, and BASIC can present a gamepad as keys
  (`JOY`).

On the real machine, the keyboard, mouse and gamepads plug into the board's
USB-A ports: four on revision 2, which has the hub on board, and one on
revision 1, where you connect a USB hub. Up to six USB devices and up to
three hubs work at once (the board's own hub counts as one).

**USB devices can be plugged in and out with the machine on.** If the hub is
left without power for a moment, the machine finds it again by itself and USB
comes back within a few seconds. What can still happen on revision 1, with a
hub that has no power of its own, is that plugging or unplugging something
that draws a lot of current (an Xbox controller, or the whole hub with what is
on it) makes the board's voltage dip for an instant and the whole machine
restarts (whatever you have not saved is lost). If that happens to you,
connect it with the machine off: switching on with everything already plugged
in works fine. A capacitor on the USB-A port prevents it (see
[revision 1](hardware/board-rev1.md#a-capacitor-on-the-usb-a-port-recommended));
revision 2 already has it.

**Ctrl+Alt+Del** is the emergency reset: whatever is running, even a program
that has hung, the whole machine restarts, as if switched off and on, and
goes back to BASIC. Memory is cleared, so a BASIC program you have not saved
is lost; the language and the key click are kept.
In the emulator, also with Ctrl+Alt+End, because Windows keeps Ctrl+Alt+Del.

## Memory

The processor has 520 KB of RAM, shared like this:

| Area | Size | Contents |
|---|---|---|
| Video pages | 2 × 96 KB | The two screens |
| User memory | 240 KB | Your program and its data |
| System | 88 KB | The machine's own variables and buffers |

**From BASIC**, about 94 KB are free for your program, its variables and its
graphics (sprites, tiles and maps): the editor shows the exact number,
93,832 bytes when the machine starts. The rest of the user memory is BASIC's
own working space.

**A native program** takes over the user memory: it can use nearly all of the
240 KB. In mode 0 each video page only needs 24 KB for the screen, so a
program that does not use a large virtual playfield can also use the other
72 KB of each page.

The ROM, with the BASIC, takes 512 KB, and the `ROM:` drive up to 2.5 MB;
both are read-only and are not part of the RAM.

![The memory map: flash and RAM, with their addresses and sizes](../images/machine-memory-en.svg)

## Storage and files

### The SD card and the `ROM:` and `EXT:` drives

The machine has three **drives**:

- **`SD:`**, the **SD card**, where you load and save. It can be formatted as
  FAT, FAT32 or exFAT, so you can also use it in your PC. In the emulator, a
  folder of your PC plays the card.
- **`ROM:`**, a read-only disk built into the machine, with the examples. It
  cannot be written to: trying it gives `V Disk error (not allowed)`.
- **`EXT:`**, the **external drive**: the files of a folder served by
  another device (a PC, a Raspberry Pi, another ZX-V...), through the
  board's J5 header or, with a Pico 2 W as the CPU, over Wi-Fi. It is read
  and written like the card, but only while
  there is a server: otherwise you get `V Disk error (no server for EXT:)`.
  See [The EXT: drive](hardware/firmware.md#the-ext-drive); in the emulator,
  a folder of your PC, with the `--ext` option or **File > EXT: drive** (see
  [The EXT: drive](emulator.md#the-ext-drive) in the emulator).

You use them with the usual BASIC commands: `CAT` lists a folder, `CD` changes
folder, `MKDIR` and `RMDIR` create and remove folders, and `COPY`, `MOVE` and
`ERASE` copy, move and delete files (also with wildcards like `*.zvb`). A path
can start with the drive: `LOAD "ROM:graphics"`, `CAT "SD:/games"`. `CD "ROM:"`
enters the `ROM:` drive and `CD "SD:"` goes back to the card.

File names can be up to 63 characters long, with unaccented letters, digits
and symbols; capitals and small letters count as the same name. Folders are
separated with `/`.

![The three drives, SD:, ROM: and EXT:, and loading from the PC through J5 or over Wi-Fi](../images/machine-drives-en.svg)

### The file manager

To copy, move, rename and delete without typing commands, the machine
comes with a **file manager** (since 1.4.0), which holds a
[text editor and a viewer](#the-text-editor-and-the-viewer): `LOAD "ROM:fileman"`, or
choose it in the Loader, on the `ROM:` drive.

![The file manager: the list of a folder on the card, with two files marked and the menu open](../images/fileman-en.png)

It is a list like the Loader's: the path at the top, folders first, on the
right the size of each file and, at the foot, where you are ("1 TO 42 OF
61", with arrows if there is more) and what you have copied to paste. The bar
at the bottom counts what is marked. It starts in screen **mode 1**, like the
editor and the Loader (64 columns, with small letters: long names fit and
more files are in view); the **Mode 0** option of the menu switches it to 32
columns, with letters twice as large, for a TV or from far away, and in mode
0 the same option is called **Mode 1**. Above the root of a drive is the list of
the three (`SD:`, `ROM:` and `EXT:`); if one cannot be opened it says why
(there is no card, `EXT:` has no server) and the others can still be used.

| | Keyboard | Gamepad | Mouse |
|---|---|---|---|
| Moving (left and right, a page at a time) | The arrow keys | The D-pad | The wheel |
| Open a folder; mark or unmark a file | Enter | Button 1 | A click |
| The folder above | Esc | Button 2 | A click on `../` |
| The menu | Tab | Button 3 (or Start) | The right button |

The mouse has no pointer: what it points at is the highlighted line. With the
arrow keys or the D-pad, the first file comes after the last one, and the
other way round. Above the bottom bar, the help names the keys of whatever you
are using.

You work with a **clipboard**: mark the files (or leave a folder
highlighted), choose **Copy** or **Move** in the menu, go to the destination
folder and choose **Paste here**.

| In the menu | What it does |
|---|---|
| Copy, Move | Keep what is marked (or, if nothing is, what is highlighted) to paste it |
| Paste here | Copies or moves it to this folder, with a bar that shows the progress (Esc or button 2 cancel it). Folders, with everything in them. If a file already exists it asks: replace it, replace all, skip it or cancel. The one being replaced stays there until the copy is complete |
| Delete | Deletes what is marked or highlighted, after saying how many files and folders there are and asking. Esc or button 2 stop it; what is already deleted does not come back |
| Rename, New folder | Ask for the name: type it or, with the gamepad or the mouse, write it with the on-screen keyboard |
| New file | Asks for the name and opens the [text editor](#the-text-editor-and-the-viewer) with an empty file, which does not exist until you save it |
| Edit | Opens the highlighted file in the text editor |
| View | Shows the highlighted file byte by byte, without changing it |
| Mark all, Unmark all | Every file and folder in the list |
| Mode 0 (or Mode 1) | Changes the screen mode: large or small letters |
| Exit | Back to BASIC |

- **`ROM:` is read-only:** you can copy from it, but not paste, delete or
  rename on it.
- **Moving** within the same drive is instant; to another drive, it copies
  and then deletes the original (that last part cannot be cancelled).
- **If something fails halfway** (there is no room left, you pull the card
  out, `EXT:` is cut off) or you cancel it, the originals stay whole, and so
  does the file that was going to be replaced. To do that, the copy is written
  to a separate file (`fileman.tmp`, in the destination folder) and only takes
  its place at the end: replacing a file needs room for both at once.
- A folder cannot be pasted inside itself.
- **It does not run programs** (that is what the Loader is for), and it does
  not show the date of the files or the free space on the card.
- A folder shows its first 511 files; if there are more, it says so. Copying,
  moving or deleting the whole folder does take them all.
- The files the system does not list (with accents in the name, hidden) do not
  appear here either: a folder that holds one cannot be deleted ("the folder
  is not empty").

#### The text editor and the viewer

**Edit** opens the highlighted file in a text editor: some notes, the data
of a game, a BASIC program saved as text (`.bas`). **New file** starts one.

![The text editor of the file manager, with three rows selected and a long line that goes on in the row below](../images/fileman-edit-en.png)

It looks like the BASIC editor. The bar at the bottom has the name of the
file, with a `*` in front if it has unsaved changes; the line and column of
the cursor; and, in mode 1, the size of the text. **A line longer than the screen goes on in the row below**, as in
the BASIC editor, and up and down move through those rows. It works in both
screen modes: 64 letters per row in mode 1 and 32 in mode 0.

| | Keyboard | Gamepad | Mouse |
|---|---|---|---|
| Move the cursor | The arrows; Home and End, to the start and the end of the row (with Ctrl, of the text); Page Up and Page Down | The d-pad | A click takes it to that letter; the wheel, up and down |
| Write | The keys; Enter, Backspace and Del | Button 1 opens the on-screen keyboard, to write a piece; **New line** and **Delete back**, in the menu | **Write...**, in the menu |
| Select | Shift with the keys that move; Ctrl+A, everything | **Select from here**, in the menu, and move the cursor | The same |
| Copy, cut and paste | Ctrl+C, Ctrl+X and Ctrl+V | In the menu | In the menu |
| Undo | Ctrl+Z | In the menu | In the menu |
| Find; find again | Ctrl+F; F3 or Ctrl+N | In the menu | In the menu |
| Go to a line | Ctrl+L | In the menu | In the menu |
| Save | Ctrl+S | In the menu | In the menu |
| The menu | Tab | Button 3 (or Start) | The right button |
| Exit | Esc | Button 2 | **Exit**, in the menu |

The mouse has no pointer: the letter it points at is shown in another
colour. What you type with something selected replaces it. Find ignores
case, goes on from the start when it reaches the end and leaves what it
found selected. When you exit with unsaved changes it asks: save, do not
save or keep editing. What you copied is kept when you open another file:
that is how you take a piece from one to another.

- **Up to 96 KB** per file. A larger one, or one that is not text (with a
  zero byte), does not open in the editor: look at it with **View**.
- `ñ`, `ç`, `¿` and `¡` are written with their own keys. **Accented vowels
  cannot be typed** (on the machine, the accent and the letter give the
  plain letter), but those the text already has are shown and kept. The
  text is saved in UTF-8, like `.bas` files. A letter the machine does not
  have (an emoji, another alphabet) shows as a gap, but is kept when you
  save. Find only takes plain letters.
- Line endings are saved as they were: Windows ones stay Windows ones.
- A tab shows as a space and is kept, but cannot be typed: Tab opens the
  menu.
- **Undo** remembers the latest changes (16 KB): a larger piece deleted in
  one go cannot be recovered. And up to 16 KB are copied or cut at a time.
- When saving, it first writes a separate file (`fileman.tmp`, in the same
  folder) and, if that went well, puts it in the place of the original: if
  it fails halfway (the card is full, or you pull it out), the old one stays
  as it was and the text, on the screen.
- If you pulled the card out while it was saving or copying, a `fileman.tmp`
  may be left, whole or halfway: look at it before deleting it. The file
  manager does not touch it: if there is one already, its own is called
  `fileman2.tmp`, `fileman3.tmp`...
- On `ROM:` you can open a file to read it, but not save it.

**View** shows any file byte by byte, without changing it: on the left, the
position (in hexadecimal); in the middle, the bytes; on the right, the
letters. Twelve bytes per row in mode 1 and six in mode 0. Up and down move
one row; left and right (or Page Up and Page Down), one page; Home and End,
to the start and the end; Tab or button 3 change the mode; and Esc, Enter or
buttons 1 and 2 go back to the list.

Its code is in [`sdk/examples/fileman`](../../sdk/examples/fileman).

### File types

| Extension | What it holds | How to use it |
|---|---|---|
| `.zvb` | A ZX-V BASIC program with its variables, as they are in memory. It is the format of programs. It can carry a loading screen | `SAVE "name"`, `LOAD "name"`; with a loading screen, `SAVE "name" LINE n SCREEN$` |
| `.zvd` | A BASIC array (numbers or characters), as it is in memory | `SAVE "name" DATA a()`, `LOAD "name" DATA a()` |
| `.bin` | Bytes of memory, nothing else | `SAVE "name" CODE start, length`, `LOAD "name" CODE start` |
| `.tap` | Spectrum tape file: BASIC programs, blocks of memory (`CODE`), screens and arrays. For code made for the Spectrum, and to take things to its emulators | `LOAD "name"`, `SAVE "name.tap"` |
| `.tzx` | Spectrum tape file (another format); its BASIC programs, code, screens and arrays load | `LOAD "name.tzx"` |
| `.bas` | A BASIC listing as plain text, to write or share programs with a text editor | `LOAD "name.bas"`, `SAVE "name.bas"`, `MERGE`; the emulator opens it too |
| `.zxv` | A native program, compiled from C or assembler. It can carry a loading screen, shown while it loads | `LOAD "name"` |
| `.zxvs` | A snapshot: the whole state of the machine, to continue later (emulator only) | File > Open in the emulator |
| `.gfx` | Graphics: sprites, tiles, maps, textures and screens (those of `SCREEN$`) | `SAVE "name" GRAPHICS`, `LOAD "name" GRAPHICS`; screens, `SAVE "name" SCREEN$`, `LOAD "name" SCREEN$`. They can also be made from PNG images on your PC (see the [SDK](sdk/README.md)) |
| `.zxm` | Music in ZX-V's own format, with both AY chips and the sample channels (`zxv-tracker` saves it) | `LOAD "name" MUSIC` |
| `.pt3` | Music made with a tracker (also Pro Tracker 2, Sound Tracker, ASC, PSG and TurboSound) | `LOAD "name" MUSIC` |
| `.mod`, `.s3m`, `.xm` | Music from the sample trackers (ProTracker, Scream Tracker 3, FastTracker 2), converted when it is loaded | `LOAD "name" MUSIC` |
| `.vgm`, `.vgz` | What an emulator wrote to the AY chips, with its timing; `.vgz`, compressed | `LOAD "name" MUSIC` |
| `.wav` | A recorded sound | `LOAD "name" SAMPLE n` |
| `.afb`, `.afx` | AYFX sound effects: a bank or a single effect | `LOAD "name" SFX` |
| `.scr` | A Spectrum screen (6,912 bytes), shown as it was, colour limitations included | `LOAD "name.scr" SCREEN$`, `SAVE "name.scr" SCREEN$` |
| any | Raw data and text files | `LOAD "name.dat" CODE address`; text files with `OPEN #`, `PRINT #` and `INPUT #` |

`LPRINT`, `LLIST` and `COPY` (the printer commands) write to the text file
`printer.txt` at the root of the card.

**Spectrum tapes.** A `.tap` or `.tzx` that you load stays "in the tape recorder": later
`LOAD ""` commands read the next blocks from it, as on a real tape. That is how
programs in several parts (a loader, a title screen, the game) load as they
did on the Spectrum.

## The clock

ZX-V knows the **date and time**. On the real machine a clock chip with a
battery keeps it while the machine is off; the emulator uses your PC's clock.
Files are dated when they are saved, and programs can read the time (in BASIC,
`PRINT CLOCK 3;":";CLOCK 4` shows the hour and minutes). It is set from the
editor's menu, with [Date and time](basic/editor.md#the-date-and-time), or with
`CLOCK` and a date.

If the clock has never been set, the machine works normally and files are
dated 1 January 2026.

For measuring time inside a program, the machine counts **frames**: 60 per
second, the same as the screen (in BASIC, `TIME`). What imitates the
Spectrum keeps the Spectrum's time, fiftieths of a second: `PAUSE 50` is one
second, and the Spectrum's `FRAMES` variable (`PEEK 23672`) counts 50 per
second, so Spectrum programs time things as they always did.

## Languages

The machine speaks **English** and **Spanish**: BASIC's messages (`0 OK`,
`2 Variable not found` / `2 Variable no encontrada`), the editor's bar and
its menu. `LANGUAGE "en"` or `LANGUAGE "es"` changes it, and it is remembered
(on the real machine, in the clock chip). Keywords are the same in both
languages: `PRINT` is always `PRINT`.

Programs can read the language and choose their own texts; the *Estela* game
does.

## Compared with the ZX Spectrum

This section is optional reading, for those who know the Spectrum or are
curious about it.

| | ZX Spectrum 48K / 128K | ZX-V |
|---|---|---|
| Processor | Z80, 8 bits, 3.5 MHz | RISC-V, 32 bits, 144 MHz |
| RAM | 48 KB / 128 KB | 520 KB |
| Free for BASIC | About 41 KB | About 94 KB |
| Screen | 256 × 192 | 256 × 192 or 512 × 384 |
| Colour | 2 colours per 8 × 8 cell (*colour clash*) | Any of 16 colours on any pixel, from a palette of 65,536 |
| Video pages | 1 (2 on the 128K) | 2, plus hardware scrolling and a virtual playfield |
| Sound | Beeper / beeper and one AY | Beeper, two AY chips and twelve sample channels, stereo |
| Storage | Cassette tape | SD card and the `ROM:` drive; reads the Spectrum's `.tap` and `.tzx` |
| BASIC | Sinclair BASIC, keywords with one key | Compatible Sinclair BASIC, typed letter by letter, with a full-screen editor like the 128's and many extensions |
| Machine code | Z80 | RISC-V (native programs in C or assembler) |

What carries over from the Spectrum:

- **BASIC programs.** The BASIC follows Sinclair BASIC closely: the same
  numbers, random sequences, error messages and drawing algorithms. Spectrum
  BASIC programs in `.tap` or `.tzx` files load and run, and a program saved
  as a tape (`SAVE "name.tap"`) loads on a real Spectrum. `PEEK` and `POKE` on
  the Spectrum's screen, attributes and system variables work, and `SPEED 0`
  makes BASIC run at the
  speed of a 48K for programs that depend on it.
- **Screens** (`.scr` and `SCREEN$` blocks) load and look as they did, colour
  clash included.
- **Keyboard and joysticks.** Programs that read the keyboard with `IN` see the
  Spectrum's keys, and the gamepad works as a Kempston joystick or as the
  Sinclair and Cursor joysticks.
- **Sound.** `BEEP`, and `PLAY` with the 128's syntax, work as on the
  original; `OUT` to the AY ports works as on the 128.

What does not: **Z80 machine code** cannot run, so most commercial games, and
BASIC programs that rely on machine-code routines, will not work. ZX-V's own
native programs take that role, and they are much more powerful.

The full list of differences, statement by statement, is in the
[BASIC reference](basic/reference.md).
