**English** · [Español](../../es/basic/editor.md)

# The editor

When you switch on ZX-V you are in the **editor** (or, if you chose it, in
the [start-up menu](#the-start-up-menu)), where you type and change BASIC
programs and give commands. This page explains how it works and what
every key does. For the BASIC language itself, see the
[BASIC course](README.md) and the [reference](reference.md).

![The editor with a short program and a typing mistake](../../images/editor-error-en.png)

## The two screens

ZX-V shows two different screens:

- The **editor screen**, the one above: your program listed in 64 columns
  (or 32, in [mode 0](#the-editor-in-mode-0)), with an empty line at the end
  for typing new lines and commands. At the bottom there is a **status line**
  for messages and a black **bar** with `ZX-V BASIC`, the free memory in
  bytes and the coloured stripes.
- The **program screen**, where programs run and commands show their results
  (with `PRINT`, `PLOT` and so on), in the program's own mode and colours.

When you run a command or a program, ZX-V switches to the program screen.
When it ends, the report (for example `0 OK, 0:1`) stays at the bottom of the
program screen until you press a key; then you are back in the editor. The
key you press is not lost: it counts as typed in the editor, so you can
start typing the next line straight away.

## Typing a line

The cursor is a block that blinks cyan and blue. Type as on any computer:
letters, digits, symbols (with Shift, as your keyboard shows them) and spaces.

**Keywords are typed letter by letter**, in upper or lower case: `print`,
`Print` and `PRINT` are the same. When the line is stored, ZX-V shows it
again with the keywords in capitals and its own spacing: typing
`10 goto 20` gives `10 GO TO 20`. Variable names keep the case you typed.

A keyword must not run into the letters or digits that follow it:
`GO TO 20` and `PRINT"hi"` are fine, but `GOTO20` is not read as `GO TO 20`.
When in doubt, leave a space.

You can type the characters with codes 32 to 127 (including `£` and `©`, if
your keyboard has them). Letters with an accent, a diaeresis, a tilde or a
cedilla are typed without it (`é` becomes `e`, `ñ` becomes `n`, `ç` becomes
`c`), and `¿` and `¡` become `?` and `!`; other characters do nothing. Block
graphics and user-defined graphics are written with `CHR$` (see the
[character set](reference.md#character-set)). A line can be up to 1024
characters long; long lines continue on the next rows of the screen.

> **If you know the Spectrum:** the editor works like the one of the
> +2/128K: you edit the listing in place, there are no K, L and E modes, and
> the EDIT key opens the options menu. The one difference: Enter on a line
> you have not changed opens a [new line](#inserting-lines) below it, instead
> of moving to the next one. The keys are those of a PC keyboard, without
> CAPS SHIFT and SYMBOL SHIFT.

## Program lines and direct commands

What happens when you press **Enter** depends on how the line starts:

- **With a number** (from 1 to 9999), it is a **program line**: it is
  stored in the program, in its place by number, and nothing runs yet. If a
  line with that number already existed, it is replaced.
- **Without a number**, it is a **direct command**: it runs at once, on the
  program screen. For example `PRINT 2+2`, `RUN`, `SAVE "game"` or `CLS`.

Before storing or running anything, ZX-V checks the line. If there is a
mistake, you hear a short buzz, the cursor jumps to where the problem is and
the status line shows what is wrong in red (usually `C Nonsense in BASIC`).
Nothing is stored or run until you fix it, as in the picture at the top of
this page.

After storing a line, the cursor goes to the start of the next line of the
listing, or to the empty line at the end.

## Moving around and changing lines

The whole listing can be edited in place: move the cursor to a line, change
it, and press Enter.

| Key | What it does |
|---|---|
| ← → | Move one character. At the start or end of a line, go to the line before or after |
| ↑ ↓ | Move up or down one row, through the listing |
| Home, End | Go to the start or the end of the line |
| Ctrl+Home | Go to the first line of the program |
| Ctrl+End | Go to the empty line at the end |
| Page Up, Page Down | Go ten lines up or down |
| Ctrl+← , Ctrl+→ | Go to the previous or next word |
| Backspace | Delete the character to the left of the cursor |
| Delete | Delete the character under the cursor; with the cursor in a [block](#blocks-of-lines), delete the block |
| Enter | Store the line (or run the command); on a line you have not changed, open a [new line](#inserting-lines) below it |
| Esc | Undo the changes made to this line (if there are none, unmark the block or close the empty new line); while a program runs, it is BREAK |
| Tab | EDIT: open the options menu |
| Shift+↑ ↓ | Mark a [block of lines](#blocks-of-lines) |
| F3 | [Find](#find-and-replace-find-and-replace) the last thing you searched for again |

Some useful things:

- **Leaving a changed line stores it.** If you change a line and move to
  another one with the cursor keys, the line is stored as if you had pressed
  Enter. If it has a mistake, the cursor stays on it until you fix it or
  press Esc.
- **To undo** the changes to the line you are on, press Esc: the line goes
  back to how it was.
- **To delete a line**, type its number alone on the empty line and press
  Enter (`30` deletes line 30). To delete several, use
  [`DELETE`](reference.md#delete).
- **To copy a line**, change its number: the line is stored with the new
  number and the old one stays where it was.
- **To run a line as a command**, delete its number and press Enter: the text
  runs as a direct command, and the program line stays as it was.

The empty line at the end keeps what you type even if you move up to look at
the listing and come back.

**The listing indents itself:** whatever is inside a `FOR`, `WHILE`,
`REPEAT`, `DEF PROC`, `SELECT CASE` or a [block IF](reference.md#if-then-else)
shows two spaces further right for each level (up to twelve), and `ELSE` and
`CASE` one level less. The spaces are not stored (they take no memory), so there is no need to
type them: when the line is stored, the editor indents it. `LIST` and the
`.bas` files written by `SAVE` look the same.

### Inserting lines

You do not need to go down to the empty line at the end to add a line or
type a command. Press **Enter on a line you have not changed** and an empty
line opens just below it, with the cursor on it:

- If you type a line with its number (`15 PRINT "hello"`, between 10 and 20)
  and press Enter, it is stored in its place and another empty line opens
  below it, so you can keep adding.
- If you type a command, such as `RUN`, it runs. When you come back, the new
  line is still there, empty.
- **Enter** on the empty new line closes it and takes the cursor to the start
  of the next line; **Esc** closes it and takes the cursor back to the end of
  the line above.
- Leaving it with the cursor keys makes it disappear: a numbered line on it
  is stored; a command you have not run is lost.

To go through the listing line by line, use ↑ and ↓.

## Running a program

- `RUN` runs the program from the start (it first deletes the variables);
  `RUN 100` runs it from line 100. `GO TO 100` also runs it from line 100,
  keeping the variables.
- Press **BREAK (the Esc key)** to stop a program. The report is
  `L BREAK into program`, and [`CONTINUE`](reference.md#continue) carries on
  from where it stopped.
- When a program fills the screen, it stops and asks `scroll?`: any key goes
  on, and N, Space or Esc stop it.
- The report at the bottom says how the program ended and where (see
  [Reports](reference.md#reports)): `0 OK, 70:1` means it ended normally,
  at statement 1 of line 70.

## Finding a line: LIST and EDIT

In a long program, Page Up and Page Down go ten lines at a time, and
Ctrl+Home and Ctrl+End take you to the start and the end. To go straight to a
line, type one of these as a command:

- `LIST 200` puts the cursor on line 200 (or the next one that exists), ready
  to edit it. `LIST` alone goes to the start.
- `EDIT 200` does the same; `EDIT` alone goes to the last line you stored.

To see the listing on the program screen instead, as on the Spectrum, use
`LIST #2`. `LLIST` sends it to the printer file.

## Numbering lines: AUTO, RENUM, DELETE

- [`AUTO`](reference.md#auto) gives you line numbers automatically: after
  `AUTO`, the empty line already starts with the next number (the last line
  plus 10), and each time you press Enter the next number appears. `AUTO
  100, 5` starts at 100 and goes up in fives. It ends when you press Enter on
  a line with only the number, press Esc, or move to another line.
- [`RENUM`](reference.md#renum) renumbers the whole program in tens (or
  `RENUM 1000, 5`, from 1000 in fives), and corrects the numbers after
  `GO TO`, `GO SUB`, `RESTORE`, `RUN`, `LIST`, `LLIST` and `LINE`. Line numbers
  worked out by the program, as in `GO TO n*10`, are not corrected; labels
  ([`@name`](reference.md#label)) never need it.
- [`DELETE 100, 190`](reference.md#delete) deletes lines 100 to 190.

These three work only as direct commands.

## Blocks of lines

To copy, move or delete several lines at once, mark them first:

1. Put the cursor on the first line and press **Shift+↓** (or Shift+↑ to go
   upwards). That line and the next are marked, and each time you press it
   again one more line is marked. Marked lines show in yellow.
2. Move the cursor to where you want the block and press **EDIT (Tab)**. With
   a block marked, the menu has three more options:

![The menu with a block marked](../../images/editor-block-en.png)

| Option | What it does |
|---|---|
| Copy here | Copies the lines of the block after the cursor line (on the empty line at the end, to the end of the program) |
| Move here | The same, but removes them from where they were. A `GO TO`, `GO SUB`, `RESTORE`... that pointed to a moved line now points to its new number |
| Delete lines | Deletes the block, like Delete |

The copied or moved lines get numbers between the cursor line and the next
one, in tens if they fit (closer together if not). If there are not enough
free numbers for all of them, the program is first renumbered in tens, as with
`RENUM`. When copying, the line numbers inside the copied lines do not change:
they still point to the same lines as before.

To **delete** the block, put the cursor on one of its lines and press Delete:
the status line asks `Delete 3 lines? (Y/N)`, and only Y (or S) deletes them.
**Esc** unmarks the block without doing anything.

## Find and replace: FIND and REPLACE

- [`FIND "text"`](reference.md#find) moves the cursor to the next program line
  where the text appears, starting with the line after the cursor and going
  round to the start at the end. The cursor lands right on the text. Upper and
  lower case are the same: `FIND "print"` finds the `PRINT`s. The text can
  have up to 32 characters.
- **F3** finds the same text again, from the cursor. So does `FIND` on its
  own.
- [`REPLACE "old", "new"`](reference.md#replace) changes the text in the whole
  program. Each changed line is checked as if you had typed it: if it would
  have a mistake, it is left alone. The status line says how many changes were
  made (`5 changes`), and in red how many lines were left unchanged.

Both search the listing as you see it, keywords, quoted text and `REM`s
included, but not the line numbers.

## Undo

The **Undo** option in the EDIT menu undoes the last change to the program: a
line stored or deleted, a block copied, moved or deleted, and also `REPLACE`,
`RENUM`, `DELETE`, `NEW`, `LOAD` and `MERGE`. Used again, it redoes what it
undid. If the cursor line is half changed, it first just puts it back as it
was, like Esc.

To be able to undo, the editor keeps a copy of the program in free memory,
without taking it from anyone. If a program later needs that memory (with a
large `DIM`, for example), the copy is lost and the status line says
`Nothing to undo`. With a very large program, which leaves no room for the
copy, undo is not possible either.

## The options menu (EDIT)

Press **EDIT (the Tab key)** to open the options menu in the middle of the
screen:

![The options menu](../../images/editor-menu-en.png)

Choose with ↑ and ↓ and press Enter. Esc or Tab close the menu without doing
anything.

| Option | What it does |
|---|---|
| ZX-V BASIC | Closes the menu and goes back to the editor |
| Renumber | Renumbers the program in tens from 10, like `RENUM`. The status line says `Program renumbered`, or `Cannot renumber` if the numbers would go past 9999 or there is not enough memory |
| Screen | Shows the program screen (what the last program or command left there) until you press a key |
| Print | Sends the listing to the printer, the file `printer.txt` on the SD card, like `LLIST`. The status line says `Listing sent to the printer` |
| Undo | Undoes the last change to the program: see [Undo](#undo) |
| Mode 0 / Mode 1 | Switches the editor to the other mode: see [The editor in mode 0](#the-editor-in-mode-0) |
| Key click off / Key click on | Every key in the editor clicks, as on the 128K. This option turns the click off or back on; the machine remembers it when switched off |
| Date and time | Sets the machine's clock: see [The date and time](#the-date-and-time) |
| Update firmware | On the real machine, updates its firmware from the `zxv-update.bin` file on the SD card: see [The firmware](../hardware/firmware.md#updating). In the emulator, the box says that it only works on the real machine |
| Wi-Fi | With a Pico 2 W as the CPU, joins the machine to a Wi-Fi network and pairs the PCs that send it programs: see [Loading programs over Wi-Fi](../hardware/firmware.md#loading-programs-over-wi-fi-pico-2-w). Without a radio (with a Pico 2) or in the emulator, the box says why not |
| Go to start-up menu | Opens the [start-up menu](#the-start-up-menu). The program stays in memory |
| Start with the menu / Start in the editor | Chooses what you get when you switch the machine on: the start-up menu or the editor. The machine remembers it when switched off |
| Copy here, Move here, Delete lines | Only with a block marked: see [Blocks of lines](#blocks-of-lines) |

Renumber and Print work with the stored program: if the line you are on has
been changed, it is stored first (and if it has a mistake, the menu closes so
that you can fix it).

## The start-up menu

Like the one on the Spectrum 128: a box in the middle of the screen, to use
the machine without typing commands, even with just a gamepad.

![The start-up menu](../../images/editor-bootmenu-en.png)

It comes up when you switch the machine on (or after RESET or
Ctrl+Alt+Del) if you choose **Start with the menu** in the EDIT menu; the
machine remembers it when switched off, like the key click. You can also
open it at any time with **Go to start-up menu**, in the same EDIT menu; your
program stays in memory.

**With only a gamepad**, and no keyboard, it comes up by itself even if you
have not chosen it: the real machine starts in the editor and, after 3
seconds of seeing a gamepad and no keyboard, opens the menu (since 1.3.0). It
does so once per start-up, and never if something has already been typed, also
from a PC. Some mice and wireless receivers also present themselves as a
keyboard: with one of them plugged in, the machine stays in the editor. To
always start in the menu, choose **Start with the menu** in its
[Options](#the-options), with the same gamepad.

| Gamepad | Keyboard | What it does |
|---|---|---|
| D-pad up and down | ↑ and ↓ | Chooses; held down, it repeats |
| Button 1 | Enter | Does what the chosen line says |
| Button 2 | Esc | Goes back |
| | A letter, a digit or a sign | Closes the menu and starts that line in the editor |

Any connected gamepad will do. This way, what a PC sends (`zxv-link`, the VS
Code extension) reaches the editor as always.

| Option | What it does |
|---|---|
| Loader | A browser for the programs on the SD card, the ROM disk and the `EXT:` drive, which runs them (below) |
| ZX-V BASIC | Closes the menu and leaves you in the editor. If there is a program in memory (the last one the Loader ran, or the one you had when you opened the menu from EDIT), it is still there |
| Options | The machine's settings, in another box (below) |
| Diagnostics | The board test: runs `boardtest.zxv` from the ROM disk, which checks the keyboard, gamepads, sound, SD card and clock. Leave it with Esc (or RESET, without a keyboard) and you are back in the menu |
| About | A box with the ROM version, the firmware version (on the real machine), the free memory and the copyright. Any key closes it |

### The Loader

![The Loader](../../images/editor-loader-en.png)

It shows the folders and the programs that can be loaded: `.zxv`, `.zvb`,
`.bas`, `.tap` and `.tzx` files, with their extension. Folders come first,
with `/` at the end, then the programs, in alphabetical order (ignoring
case). Other files, and those whose name starts with a dot, are not shown.
The top bar shows the folder, and the bottom line which part of the list is
in view (`▼ 1 TO 28 OF 31`).

- **The first time you open it** after switching the machine on, it starts
  at the root of the SD card, or of the ROM disk (`ROM:`) if there is no
  card. After that, it remembers the folder and the file where you left it.
- **Enter (button 1)** goes into the highlighted folder or runs the program.
- **Esc (button 2)**, or Enter on the first line, `../`, goes up a folder.
  From the root of a drive you get the list of drives: `SD:` (if there is a
  card), `ROM:` and `EXT:` (if a PC is serving it). From there, Esc goes
  back to the menu.
- **Running a program** is like typing `CD` to its folder, `LOAD` and `RUN`:
  it always starts. A `.zxv`, a `.zvb` saved with `LINE` or a tape (`.tap`,
  `.tzx`) whose program starts by itself start with `LOAD`; the rest, with
  `RUN`. From a tape, the first program is loaded.
- **When the program ends** (it finishes, stops with an error or Esc, or
  returns to BASIC), you are back in the Loader, on the same file, with the
  report on the bottom line (`0 OK, 10:1`, or the error in red). So you can
  go from one game to the next without a keyboard. **ZX-V BASIC** shows you
  the program that has just ended, which is still in memory.
- **If something fails** (a file that does not load, the card taken out),
  the error appears on the bottom line. If the folder cannot be read, you go
  back to the list of drives.
- **A very large folder** (thousands of files) is read in stretches: the
  list is always complete and in order, but there is a pause when you move
  from one stretch to the next while the folder is read again. If there is
  not enough memory even for the lines in view (a huge program in memory),
  it says `4 Out of memory`.

Only the programs the Loader runs come back to it. If you choose ZX-V BASIC
and load a program with `LOAD`, it returns to BASIC when it ends, as always.

### The Options

| Option | What it does |
|---|---|
| Date and time | Sets the clock: see [The date and time](#the-date-and-time). With a gamepad, ← and → are the d-pad sideways |
| Language: English | Switches the machine to Spanish, like [`LANGUAGE`](reference.md#language) (in Spanish, the other way round) |
| Key click off / Key click on | As in the EDIT menu |
| Start in the editor / Start with the menu | As in the EDIT menu: it applies the next time the machine is switched on |
| Update firmware | As in the EDIT menu: see [The firmware](../hardware/firmware.md#updating) |
| Wi-Fi | As in the EDIT menu. The network password is typed |

## The date and time

The machine has a clock, with a battery on the board, that stamps the files
saved on the card and that programs read with `CLOCK`. If it is not set when
the machine is switched on (a new board, or without its battery), the status
line says so instead of the copyright. The **Date and time** option in the
EDIT menu sets it without typing any command:

![The date and time](../../images/editor-clock-en.png)

- **↑ and ↓** choose the day, the month, the year, the hour or the minutes.
- **← and →** change it, one at a time; past the last value it goes back to
  the first (after 59 minutes, 0).
- Or **type the number**: `18` for the day, `11` for November, `2026` for
  the year.
- Below the minutes is the day of the week, to check the date.
- **Enter** sets the clock (the seconds start at 0) and the status line says
  `Clock set`; **Esc** or **Tab** close it without changing anything.

The day never goes past the days of its month: February 30 cannot be set. If
the clock has never been set, the box starts on the date of the ROM. The same
can be done from a program with the [`CLOCK`](reference.md#clock) statement.
In the emulator, the clock follows the computer's own unless you set it.

## The editor in mode 0

The editor starts in screen mode 1: 64 columns and 46 rows for the listing,
in small letters. The **Mode 0** option in the EDIT menu switches it to mode
0, like the 128K's: **32 columns and 22 rows**, with letters twice as big,
easier to read on a TV or from a distance. Long lines carry on in the rows
below, as in mode 1, and the bar at the bottom only shows the free memory
(without "bytes free"). In mode 0 the same option is called **Mode 1** and
puts it back as it was.

![The editor in mode 0](../../images/editor-mode0-en.png)

The editor's mode has nothing to do with your programs' (`MODE`): each one
uses its own screen. It stays after `NEW`, and when the machine is reset the
editor goes back to mode 1.

## The status line

The line just above the bar shows:

| Message | When |
|---|---|
| `© 2026 Cronomantic  ZX-V` and the ROM version (for example, `ZX-V 1.4.0`) | When ZX-V starts, and after `NEW` |
| `The clock is not set: EDIT > Date and time` | Instead of the copyright when ZX-V starts, if the clock has no time: see [The date and time](#the-date-and-time) |
| An error in red, such as `C Nonsense in BASIC` | When a line you tried to store or run has a mistake |
| `Program renumbered`, `Cannot renumber` | After the Renumber option |
| `Listing sent to the printer` | After the Print option |
| `3 lines copied`, `3 lines moved`, `3 lines deleted` | After copying, moving or deleting a block |
| `The cursor is in the block`, `No room for the lines` | When the block cannot be copied or moved there |
| `Not found` | After `FIND` or F3, if the text is not in the program |
| `5 changes`, `, 2 lines not changed (error)` | After `REPLACE` |
| `Change undone`, `Nothing to undo` | After the Undo option |

The message disappears with the next key you press. The bar under it always
shows the free memory: the program and its variables share about 94 KB.

## Saving and loading

Programs are kept on the SD card. From the editor:

- `SAVE "game"` saves the program as `game.zvb`. `SAVE "game" LINE 10` saves
  it so that it runs by itself from line 10 when loaded.
- `LOAD "game"` loads it, replacing the program in memory.
- `CAT` lists the files of the current folder, and `CAT "ROM:"` the examples
  that come with ZX-V; `LOAD "ROM:hello"` runs one of them.
- `MERGE "game"` adds the lines (and the variables) of a saved program to the
  one you have.
- `OPEN #4, "game.txt" OUT: LIST #4: CLOSE #4` writes the listing as a text
  file, to read it on a computer.

`NEW` deletes the program, and loading a native program (`.zxv`) also clears
BASIC when it ends: save your work first. All the details are in the
reference, under [Files and the SD card](reference.md#files-and-the-sd-card).

## The language of the editor

The bar, the menu, the messages and the error reports are in English or
Spanish, the language of the machine. Change it with `LANGUAGE "es"` or
`LANGUAGE "en"` (see [LANGUAGE](reference.md#language)); the emulator also
has an option for it (see [the emulator](../emulator.md)).
