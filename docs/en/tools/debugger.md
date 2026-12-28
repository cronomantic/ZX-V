[Español](../../es/tools/debugger.md) · **English**

# The debugger of `zxv`

The desktop emulator, `zxv`, has a debugger for **native programs** (in C or
in assembly): it stops the machine where you tell it and shows the code
being run, the registers, the stack, the memory and the video and sound
chips. It opens with **Alt+D** (*Debug > Debugger*).

It works with RISC-V addresses and instructions; with the program's
**symbols** (its `.elf`), functions and variables appear by name. There are
other ways to debug, depending on what you are after:

| For | Use |
|---|---|
| A BASIC program, line by line | [The BASIC debugger](basic-debugger.md) (Alt+B) |
| A C program, line by line, with its variables | [GDB](../sdk/README.md#gdb), with the emulator's server |
| Knowing what would fail on the real machine | [The strict mode](../sdk/README.md#the-strict-mode) |
| Debugging with no window, in a script | `zxv-cli --debug` ([further down](#without-a-window-zxv-cli---debug)) |

## Your first stop, step by step

With the `hello` example of the SDK, already built (`sdk/build/hello.zxv`
and, next to it, `hello.elf`):

1. **Open `zxv`** and leave it in BASIC.
2. **Load the symbols:** *Debug > Load a program's symbols…* and choose
   `hello.elf`.
3. **Open the debugger** (Alt+D).
4. **Set a breakpoint at `main`:** in the *Breakpoints* panel (at the
   bottom), **Breakpoint…** and type `main`.
5. **Open the program** in the emulator window: *File > Open…*,
   `hello.zxv`. The machine loads it, runs it and **stops at `main`**: the
   debugger marks the instruction in yellow and at the bottom it says
   *Stopped at a breakpoint: 200340b0 (main)*.
6. **Go on:** F11 runs one instruction; F10 too, but without going into the
   functions it calls; F5 continues to the next breakpoint.

On opening a `.zxv`, `zxv` loads by itself the symbols of the `.elf` next to
it with the same name (the SDK leaves it there): step 2 is only needed to
set the breakpoint **before** the program starts. Without symbols, the
address will do: every program starts at `20034000`.

## The window

![The debugger stopped at the main of the hello example, and the numbers of the table](../../images/tools-debugger-window-en.png)

| No. | What it is |
|---|---|
| 1 | **The Panels menu:** shows or hides each panel and the bar |
| 2 | **The execution bar:** continue, stop and the steps; and, to its right, **Go to**, which takes the code to an address, a register or a symbol |
| 3 | **The code:** the disassembly, with the instruction about to run in yellow and the breakpoints with a red dot |
| 4 | **Follow the pc:** on stopping, the code goes to where the program is |
| 5 | **Registers** and, on the other tab, **Stack** |
| 6 | **Memory:** an area of memory, byte by byte |
| 7 | **The other panels**, in tabs: the breakpoints, the video, the sound and the line table |
| 8 | **The state:** running or stopped (and why), and which program the symbols belong to |

The panels can be moved, floated out of the window and closed; the debugger
remembers how you leave them. What has changed since the previous stop is
shown in red.

## Running step by step

| Button | Key | What it does |
|---|---|---|
| Continue | F5 | The machine goes on to the next breakpoint or watchpoint |
| Stop | Shift+F5 | Stops it wherever it is |
| Step into | F11 | Runs one instruction; if it is a call, it goes into the function |
| Step over | F10 | Runs one instruction; if it is a call, the whole function |
| Step out | Shift+F11 | Goes on to the return address (the `ra` register) |
| To the end of the frame | F6 | Goes on until the frame ends: to see what is drawn in each one |

In the emulator window, *Debug* also has **Step into** (Alt+N) and **To the
end of the frame** (Alt+F), without opening the debugger.

## The code

Each line is an instruction: its **address**, its **code**, the
disassembled **instruction** and some **notes**: `◆ name` where a function
or a label starts, and `→ target` on jumps and calls.

- **A click in the margin** sets or clears a breakpoint on that
  instruction.
- **Go to** (on the bar) takes an address in hexadecimal (`200340b0` or
  `0x200340b0`), a register (`pc`, `ra`, `sp`, `a0`, `x10`…) or a symbol
  (`main`).
- With the right button:

| Option | What it does |
|---|---|
| Set or clear a breakpoint | The same as the click in the margin |
| Run to here | The machine goes on and stops on reaching that instruction |
| Set the pc here | The next instruction will be that one (what is in between is skipped) |
| Show in memory | Takes the memory panel to that address |

## The registers and the stack

**Registers:** the processor's 32, with their name and number (`a0 (x10)`),
the `pc`, the control ones (`mstatus`, `mepc`, `mcause`…) and the cycle and
instruction counters. Each one, in hexadecimal and in decimal, and in the
notes, which symbol it points to. **A double-click on a value** changes it,
with the machine stopped.

**Stack:** what there is from `sp` upwards, four bytes at a time (`sp+0`,
`sp+4`…), with the symbol each value points to: that is how you see the
return addresses. **A double-click** takes the code to where it points.

## The memory

At the top you choose the area:

| Area | What it is |
|---|---|
| User RAM | Your program and its data (from `20034000`) |
| System area | The system variables |
| Video, input and sound registers | The machine's registers |
| Line table | The table of per-line effects |
| VRAM page 0 and 1 | The two video pages |
| ROM | The ROM |
| All of SRAM | All the RAM |

- **Go to** takes you to an address, a register or a symbol, as in the code.
- **A double-click on a byte** changes it, with the machine stopped.
- **Update while running:** the memory is read again with the machine
  running, about twelve times a second.
- On the right, the same bytes as text.
- With the right button on a byte:

| Option | What it does |
|---|---|
| Watch writes (1 byte or 4 bytes) | The machine stops when the program writes there |
| Watch reads (4 bytes) | It stops when it reads it |
| Disassemble here | Takes the code to that address |

## Breakpoints and watchpoints

A **breakpoint** stops the machine on reaching an instruction. A
**watchpoint** stops it when the program reads or writes a memory address:
to find out who changes a variable.

The *Breakpoints* panel shows them all (the type, the address and where it
is: the symbol). A double-click on one takes the code there.

| Button | What it does |
|---|---|
| **Breakpoint…** | Asks for an address, a register or a symbol |
| **Watchpoint…** | Asks for the address, how many bytes and what to stop on: writes, reads or both |
| **Remove** | Removes the chosen one |
| **Remove all** | |

In a program with [code banks](../sdk/README.md#code-banks-more-code-than-fits-at-once),
a breakpoint set by its symbol only stops in the function of that bank, even
if another one from another bank is at the same address.

On stopping, the state says why: *Stopped at a breakpoint*, *Stopped by a
watchpoint: write of 20034210, at…* or *Stopped at an ebreak* (the
instruction a program asks to be stopped with).

## The video, the sound and the line table

**Video:** the registers (`MODE`, `PAGE`, `BORDER`, `SCROLL`, `REMAP`,
`VFLAGS`, `VSIZE`), the two pages as thumbnails, telling which is the
visible one, and the palette with the four remap tables: each cell, the
colour each index turns into. It is for seeing what is drawn on the page
that is **not** shown.

**Sound:** the general registers (`BEEPER`, `AY_STEREO`, `VOLUME`,
`AFLAGS`); for each AY, its three channels (the period, the frequency, the
note, the volume and whether the tone and the noise sound), the noise, the
envelope and its 16 registers; and the AY and beeper queues, with the latest
writes.

**Line table:** whether it is active and, for each line that changes
something, the border, the remap, the horizontal scroll and the source line.

## Symbols

With symbols, the debugger puts a name to addresses: in the notes of the
code, in the registers, in the stack and in the breakpoints, and it takes
them wherever an address is typed.

- On opening a `.zxv`, those of the `.elf` with the same name next to it are
  loaded by themselves.
- *Debug > Load a program's symbols…* loads them from any `.elf`.
- The state tells which program they belong to: *symbols from hello.elf*.

## With GDB

*Debug > GDB server…* (or `zxv --gdb PORT`) makes the emulator a GDB server:
GDB drives the execution, line by line of your C code, and the debugger
window keeps showing the registers, the memory and the chips. The state says
so: *GDB connected (it controls execution)*. See
[GDB](../sdk/README.md#gdb).

## Without a window: `zxv-cli --debug`

`zxv-cli --debug` starts stopped at a console debugger, with the same
breakpoints and watchpoints. Ctrl+C stops the machine and goes back to it.

| Command | What it does |
|---|---|
| `c` | Continue |
| `s [N]` | Run N instructions (1 if not given) |
| `b [ADDR]` | Set a breakpoint; without the address, list them |
| `bd ADDR` | Remove a breakpoint |
| `w ADDR [LEN]` | Watch writes (LEN bytes; 1 if not given) |
| `rw ADDR [LEN]` | Watch reads |
| `wd ADDR [LEN]`, `rwd ADDR [LEN]` | Remove a write or a read watchpoint |
| `r` | The registers |
| `d [ADDR [N]]` | Disassemble (from the `pc`, 10 instructions) |
| `x ADDR [N]` | Dump memory (64 bytes) |
| `set REG VALUE` | Change a register (or the `pc`) |
| `h` | The list of commands |
| `q` | Quit |

Addresses and values are in hexadecimal (register names also work: `pc`,
`sp`, `a0`…), and counts, in decimal. Watchpoints stop after the
instruction that makes the access. Every program starts at `20034000`:
`b 20034000` and `c` stop at its first instruction after you `LOAD` it.

## All the keys

| Key | What it does |
|---|---|
| Alt+D | Opens the debugger (in the emulator window) |
| F5 | Continue |
| Shift+F5 | Stop |
| F11 | Step into |
| F10 | Step over |
| Shift+F11 | Step out |
| F6 | To the end of the frame |
| Alt+N, Alt+F | Step into and to the end of the frame, from the emulator window |
| Alt+B | [The BASIC debugger](basic-debugger.md) |

## From the command line

`zxv` has no option to open the debugger: it opens with Alt+D. What can be
asked for at start-up:

| Option | Effect |
|---|---|
| `--gdb PORT` | Starts with the GDB server: the machine waits stopped for GDB to connect |
| `--strict` | The strict mode |
| `--basic-debug PORT` | The BASIC debugger server, for the VS Code extension |

The others are in [Command-line options](../emulator.md#command-line-options).
