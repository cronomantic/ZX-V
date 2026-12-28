[Español](../../es/tools/basic-debugger.md) · **English**

# The BASIC debugger

The desktop emulator, `zxv`, comes with a debugger for **BASIC programs**:
it stops the program at the line you say, or when it raises an error, and
shows the listing with the statement about to run, the variables, the calls
in progress (`GO SUB` and `PROC`) and the expressions you want to watch. It
opens with **Alt+B** (*Debug > BASIC…*).

It debugs the ROM BASIC, the one the machine starts in. Nothing has to be
prepared: the program is the one in memory, typed in or loaded. There are
other ways to debug, depending on what you are after:

| For | Use |
|---|---|
| A native program (in C or assembly) | [The debugger of `zxv`](debugger.md) (Alt+D) |
| Debugging BASIC from your editor, on the listing you are writing | The VS Code extension ([further down](#from-vs-code-and-on-the-board)) |
| Debugging BASIC on the board | The VS Code extension, with `zxv-link` ([further down](#from-vs-code-and-on-the-board)) |
| Seeing which lines a program goes through, without stopping it | [`TRACE`](../basic/reference.md#trace) |

## Your first stop, step by step

With this program, which adds up the squares of 1 to 5 with a subroutine:

```
10 LET total=0: DIM n(5)
20 FOR i=1 TO 5
30 LET n(i)=i*i
40 GO SUB 100
50 NEXT i
60 PRINT "Total: ";total
70 STOP
100 LET total=total+n(i): RETURN
```

1. **Open `zxv`** and type the program into BASIC. Or save it in a file
   `squares.bas` and open it with *File > Open…*, which loads it.
2. **Open the BASIC debugger** (Alt+B): the listing appears.
3. **Set a breakpoint on line 100:** click in the margin, to the left of
   the number. A dot (●) appears and the line turns pink.
4. **Run the program:** in the emulator window, `RUN`. The program **stops
   at line 100**: the debugger highlights in yellow the statement about to
   run, and at the bottom it says *Stopped at line 100:1, by a breakpoint*.
   On the right are the variables (`total` is 0; `i`, 1) and the stack: *GO
   SUB, from line 40:1*.
5. **Open the array:** in *Variables*, click the arrow of `n` to see its
   five elements.
6. **Watch an expression:** in *Watch*, type `total+n(i)` and press Enter.
   It is 1, and it is worked out again at every stop.
7. **Go on:** F11 runs the statement and stops at the next one, the
   `RETURN` on the same line (*100:2*); F11 again, and it is back at line
   50. F5 continues to the next breakpoint: line 100 again, now with `i` at
   2.
8. **Clear the breakpoint** (another click in the margin) and press F5: the
   program ends, and at the bottom it says *The program has ended: 9 STOP
   statement*.

## The window

![The BASIC debugger stopped at line 100 of the example program, and the numbers of the table](../../images/tools-basic-window-en.png)

| No. | What it is |
|---|---|
| 1 | **The Panels menu:** shows or hides each panel and the bar |
| 2 | **The execution bar:** continue, stop and the three steps |
| 3 | **Stop on errors**, and only on those `ON ERROR` does not catch |
| 4 | **Clear breakpoints:** removes all the breakpoints |
| 5 | **The margin:** a click sets or clears a breakpoint on that line |
| 6 | **The listing**, with the statement about to run in yellow |
| 7 | **Variables:** the program's, with their values |
| 8 | **Stack:** the `GO SUB`s and `PROC`s in progress |
| 9 | **Watch:** the expressions worked out at every stop |
| 10 | **The state:** running, stopped (where and why) or ended (with which report) |

The panels can be moved, detached from the window and closed; the debugger
remembers how you leave them.

## Running step by step

| Button | Key | What it does |
|---|---|---|
| Continue | F5 | The program goes on to the next breakpoint (or to an error, if it stops on them) |
| Stop | Shift+F5 | Stops it at the next statement |
| Step into | F11 | Runs one statement and stops at the next one, even inside a `GO SUB` or a `PROC` |
| Step over | F10 | The same, but without going in: the `GO SUB` or the `PROC` runs whole |
| Step out | Shift+F11 | Goes on until leaving the current `GO SUB` or `PROC` |

- The steps are **per statement**, not per line. Statements are counted as
  in `GO TO line, statement`: `:`, `THEN` and `ELSE` separate them. That is
  why the state says where with both: *100:2* is the second statement of
  line 100.
- **Step over** and **Step out** stop earlier if there is a breakpoint on
  the way: in the example, *Step over* on line 40 stops at 100 while the
  breakpoint is still set.
- Continue and the steps only work with the program stopped; Stop, with the
  program running.

## Breakpoints

- **On a line:** click in the margin (what is to the left of the text, with
  the number). It triggers on reaching the line, also with a jump, like
  that of a `NEXT` that comes back to it. It shows as a dot (●) with the
  line in pink.
- **On a statement:** Ctrl+click on it. It triggers only on that statement.
  It shows as a diamond (◆) with the statement in pink.
- **Clearing it:** the same again. **Clear breakpoints**, on the bar,
  removes them all.

There is room for **48**. They go by line number: if you delete the line,
the breakpoint has no effect, and if you write another one with that
number, it works again. They can be set and cleared at any time: before
`RUN`, with the program running or stopped. They are not saved when `zxv`
closes.

## Stopping on errors

With **Stop on errors** ticked (it is at first), the program stops when a
statement raises an error, **before** the report comes out or `ON ERROR`
catches it: you see the variables just as they were, and the state says
which one it was (*Stopped at line 20:1, by an error: 6 Number too big*).
On continuing, the error takes its course: the report comes out, or the
program jumps to where `ON ERROR` says.

With **Only those ON ERROR does not catch**, in addition, it does not stop
on the errors the program traps: only on those that are going to end it.

`STOP` does not count as an error (the program ends as it wanted to), and
neither do the errors of a direct command, the one you type without a line
number.

## The variables, the stack and what you watch

**Variables.** All the program's, with the locals of the `PROC`s in
progress. They are read again at every stop.

| What it is | How it shows |
|---|---|
| A number | `total` · `0` |
| A string | `a$` · `"hello"` |
| The variable of a `FOR` | `i` · `1 (FOR to 5, step 1; the FOR at 20:1)`: its value, how far it goes and in what steps, and where its `FOR` is |
| An array | `n` · `array (5)`, with its dimensions. A click on the arrow opens it: one element per row, with its indices (`(2,3)`). In string arrays, each row is a text, and the last dimension is its length |

Up to 1,000 elements of an array are shown, and about 200 characters of a
string. In strings, whatever is not a letter, a digit or an ordinary sign
(graphics, colours) shows as `\x90`, with its code in hexadecimal, and a
`\`, doubled.

**Stack.** The `GO SUB`s and `PROC`s the program is in, from the last to
the first, with where each call was made: *GO SUB, from line 40:1*, or
*from a direct command*. A click takes the listing to that line.

**Watch.** Type an expression at the top and press Enter. Whatever is valid
after a `PRINT` is valid here: `total+n(i)`, `a$(1 TO 3)`, `PEEK 23672`, an
`FN`, `SCREEN$ (0,0)`… If it cannot be worked out, the report shows in its
place (*2 Variable not found*). To remove one, select it and press Delete
(or right click, *Remove*). They are kept from one session to the next.

BASIC itself works them out, at every stop. One that changes something
changes it here too: with `RND` watched, the program gets other random
numbers.

## The listing

It is that of the program in memory, as `LIST` shows it, with the
indentation of the blocks. It updates by itself: while you type in BASIC,
about once a second, and at every stop. Whatever is not a letter, a digit
or an ordinary sign shows as a middle dot (`·`), and of a very long line,
the first 300 characters.

It is not edited here: the program is changed in BASIC, in the emulator
window.

## The state

| It says | What is going on |
|---|---|
| No program running | BASIC is waiting for a command. You can set breakpoints |
| Running | The program is running |
| Stopped at line *L*:*S*, by… | It is stopped at statement *S* of line *L*, by a breakpoint, a step, the pause (*Stop*) or an error (and it says which) |
| The program has ended: … | With which report it ended |
| The BASIC debugger is in use by a client on port … (VS Code) | The VS Code extension is driving it: this window steps aside until it finishes |
| Waiting for the ROM | The machine is starting, or it has a ROM without the BASIC debugger |

## While it is stopped

The program waits inside BASIC, and the machine stays alive: the screen
stays as it is, and the music is paused, with both AYs silent. On
continuing, the sound comes back as it was.

**On closing the window, the program goes on**, no longer stopping at
anything. The breakpoints stay set for when you open it again, also if you
reset the machine.

A [protected program](../basic/reference.md#protected-programs) cannot be
debugged: it does not show its listing and it does not stop.

## From VS Code and on the board

The [ZX-V extension for VS Code](https://github.com/cronomantic/zxv-vscode)
debugs the same thing from the editor, with the breakpoints on the listing
you are writing. It uses the same debugger of the ROM, in three ways:

- in **its own panel**, with the emulator inside VS Code;
- in a **separate emulator**, which offers it the debugger on a port:
  `--basic-debug PORT` in `zxv`, `zxv-sdl` and `zxv-cli`, or, with `zxv`
  already open, *Debug > BASIC debugger server (VS Code)…*, which asks for
  the port;
- on **the board**, over the J5 header or over Wi-Fi, with `zxv-link serve
  --basic-debug PORT` (see [Loading programs from the
  PC](../hardware/firmware.md#loading-programs-from-the-pc-j5)).

While the extension is connected to `zxv`, this window steps aside: the two
cannot drive it at once.

## The Panels menu and what it remembers

*Panels* shows or hides **Variables**, **Stack**, **Watch** and the
**Execution** bar.

| Kept from one session to the next | Not kept |
|---|---|
| The size of the window and where each panel is | The breakpoints |
| *Stop on errors* and *Only those ON ERROR does not catch* | The open arrays |
| The watched expressions | |

## All the keys

| Key | What it does |
|---|---|
| Alt+B | Opens the BASIC debugger (in the emulator window) |
| F5 | Continue |
| Shift+F5 | Stop |
| F11 | Step into |
| F10 | Step over |
| Shift+F11 | Step out |
| Click in the margin | Sets or clears a breakpoint on the line |
| Ctrl+click on a statement | Sets or clears a breakpoint on that statement |
| Enter, in *Watch* | Adds the expression |
| Delete, in *Watch* | Removes the selected expression |

The keys are those of the debugger window. To type in BASIC (`RUN`, a new
line), switch to the emulator window first.

## From the command line

`zxv` has no option to open this window: it opens with Alt+B. What can be
asked for on starting:

| Option | Effect |
|---|---|
| `--basic-debug PORT` | The BASIC debugger server on `127.0.0.1:PORT`, for the VS Code extension. Also in `zxv-sdl` and `zxv-cli` |

The rest, in [Command-line options](../emulator.md#command-line-options).
In `zxv-sdl` and in the web version there is no BASIC debugger window:
there, Alt+B changes the border.
