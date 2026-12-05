**English** · [Español](../../es/basic/spectrum.md)

# Coming from the Spectrum

ZX-V's BASIC is the ZX Spectrum's, so Spectrum 48K programs load as they are,
also from their tapes (`.tap` and `.tzx`, see [Tape
files](reference.md#tape-files)). This page goes over the tricks of the time:
which ones work the same, which ones now have a better way and what to do
with the ones that do not work. The details of each statement are in [the
reference](reference.md).

For a program that uses tricks with the Spectrum's ROM (`RANDOMIZE USR 3582`,
`PRINT 65536-USR 7962`...), `zxv-check --spectrum` converts it and says what
will not work (see [Converting Spectrum
programs](../emulator.md#converting-spectrum-programs)).

## What works the same

Below address 65536, `PEEK` and `POKE` go to a memory that imitates the
Spectrum's (see [The virtual Spectrum
memory](reference.md#the-virtual-spectrum-memory)), so the tricks that write to
the screen or to the system variables ZX-V imitates work.

| Trick | On ZX-V |
|---|---|
| Drawing with `POKE 16384+...` and setting colours with `POKE 22528+...` | The same, in the first 256 × 192 pixels and 32 × 24 cells |
| Your own graphics with `POKE USR "a"+i, BIN ...` | The same, from A to U ([UDG](reference.md#user-defined-graphics-udg)) |
| Your own font by changing `CHARS` (23606) | The same |
| Caps lock with `POKE 23658,8` | The same |
| Removing `scroll?` with `POKE 23692,255` | The same |
| Changing the lines of the lower part with `POKE 23659,n` | From 0 to 2 |
| The last key with `PEEK 23560`, without waiting | The same |
| A timer with `FRAMES` (23672) | The same, at 50 per second |
| The keyboard with `IN 254`, the Kempston with `IN 31`, the border and the beeper with `OUT 254` | The same ([IN, OUT](reference.md#in-out)) |
| Control codes inside strings (`CHR$ 22` is `AT`, 16 is `INK`...) | The same ([Character set](reference.md#character-set)) |
| Computed jumps: `GO TO n*100`, `GO SUB 1000+k*10` | The same |
| Sums with comparisons: `LET x=x+(a$="p")-(a$="o")` | The same: a comparison gives 1 or 0 |
| `PAUSE 0` to wait for a key | The same |
| Drawing and erasing with `OVER 1` | The same |
| `SCREEN$`, `ATTR`, `POINT`, `DEF FN`, slicing strings with `a$(2 TO 5)` | The same |
| Starting on its own with `SAVE "x" LINE 10` | The same; with `LINE 10 SCREEN$` it also has a loading screen ([SAVE](reference.md#save)) |
| Music with the Spectrum 128's `PLAY` | The same ([PLAY](reference.md#play)) |
| The remainder of a division, with `x-INT (x/n)*n` | The same: there is no `MOD` |

## What now has a better way

These tricks work, but ZX-V has statements that make it easier, faster or
flicker-free:

| Trick | Better on ZX-V |
|---|---|
| Empty `FOR` loops to wait | [`WAIT`](reference.md#wait), at a steady 60 frames per second. ZX-V runs about 200 times faster than a Spectrum: for an old program that waits like that, [`SPEED 0`](reference.md#speed) |
| Working out the time with three `PEEK`s of `FRAMES` | [`TIME`](reference.md#time), the frames since the machine was switched on |
| `INKEY$` or `IN 254` to move in a game | [`KEY`](reference.md#key), which sees several keys at once, and [`JOY`](reference.md#joy) for the gamepad |
| Characters made of UDGs and erased with `OVER 1` | [`GRAB`](reference.md#grab) and [`SPRITE`](reference.md#sprite), and [`HIT`](reference.md#hit) for collisions. With [`PAGE` and `SCREEN`](reference.md#page-screen) you draw on one page while the other is shown |
| Blocks of colour with the attributes | Each pixel has its own colour: [`BOX`](reference.md#box), [`DISC`](reference.md#disc), [`POLY`](reference.md#poly), [`PIXEL`](reference.md#pixel) |
| Sounds with loops of `BEEP` or `OUT 254` | [`SOUND`](reference.md#sound), [`SFX`](reference.md#sfx) and [`SAMPLE`](reference.md#sample); background music with [`MUSIC`](reference.md#music) |
| Scrolling the screen up with `RANDOMIZE USR 3582` or `3280` | [`SCROLL LINE`](reference.md#scroll) |
| Free memory with `PRINT 65536-USR 7962` | [`FREE`](reference.md#free) |
| Numbers as `VAL "123"`, `NOT PI` or `SGN PI` to save memory | Not needed: there are about 94 KB for the program ([Limits](reference.md#limits)) |
| One-letter names | Numeric variables can have long names ([Variables](reference.md#variables)); string variables, arrays and `FOR` variables are still one letter |
| Lots of `GO SUB`s and computed jumps | Procedures with [`DEF PROC`](reference.md#def-proc-proc-end-proc) and [`LOCAL`](reference.md#local), [labels](reference.md#label), [`SELECT CASE`](reference.md#select-case), [`WHILE`](reference.md#while-wend) and [`REPEAT`](reference.md#repeat-until) |

## What does not work

| Trick | What to do on ZX-V |
|---|---|
| Z80 machine code: in a `REM`, put in with `POKE` from `DATA`, loaded with `LOAD "" CODE` and called with `RANDOMIZE USR` | It gives `S Z80 code not supported`. There is nearly always a statement that does the same (`SCROLL LINE`, `SPRITE`, `MAP`, `BOX`...). [`USR`](reference.md#usr) only calls ZX-V native code, from 65536 up |
| Calls to Spectrum ROM routines with `RANDOMIZE USR` | `zxv-check --spectrum` changes the known ones for their statement (see [Converting Spectrum programs](../emulator.md#converting-spectrum-programs)) |
| Reading the ROM with `PEEK` (its tables, or as random numbers) | Below 15616 it reads 0. For randomness, [`RND`](reference.md#rnd-randomize) |
| Trapping errors or disabling BREAK by changing `ERR SP` with `POKE` | [`ON ERROR GO TO`](reference.md#on-error), which traps BREAK too |
| Protecting a program with `POKE` on its line numbers, invisible ink and tricks like that | `SAVE "x" LINE 10 PROTECT` ([Protected programs](reference.md#protected-programs)) |
| `POKE` into the ROM or into system variables ZX-V does not imitate (`PIP`, 23609, the key click; `ERR SP`...) | They do nothing. The ones that work are in [The virtual Spectrum memory](reference.md#the-virtual-spectrum-memory) |
| Reading with `IN 254` a gamepad that presents itself as keys | It works, but [`KEY`](reference.md#key) does not see it: for the gamepad, [`JOY`](reference.md#joy) |
