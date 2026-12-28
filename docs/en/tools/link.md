[Español](../../es/tools/link.md) · **English**

# Remote loading: `zxv-link-gui`

`zxv-link-gui` is the PC program for working with the **real machine**
without taking the card out: running on the board a program that is on the
PC, browsing and changing what is on its card, serving it a PC folder as one
more drive and updating its firmware.

It talks to the board in one of two ways:

- **by cable**, with a 3.3 V USB-serial adapter on the `UART` header (J5):
  [how to connect it](../hardware/firmware.md#loading-programs-from-the-pc-j5);
- **over Wi-Fi**, if the CPU Pico is a Pico 2 W:
  [how to set it up](../hardware/firmware.md#loading-programs-over-wi-fi-pico-2-w).

It comes with the emulator, for Windows and Linux (in the AppImage,
`./ZX-V-*.AppImage zxv-link-gui`). It speaks Spanish or English, the
system's language, and has two themes, dark and light (since 1.3.0). The
same can be done from the console, for scripts, with
[`zxv-link`](../hardware/firmware.md#loading-programs-from-the-pc-j5), and
from VS Code with the [ZX-V extension](https://github.com/cronomantic/zxv-vscode).

## Your first program on the board, step by step

1. **Connect the board to the PC:** the adapter on J5 (ground to ground, TX
   and RX crossed, `VCC` not connected), or the machine's Wi-Fi turned on.
2. **Turn the machine on** and leave it in BASIC.
3. **Open `zxv-link-gui`.** Under **Machine** are the adapters
   (`COM5 · cable (J5)`) and the ZX-V machines on the network
   (`ZX-V-1A2B · Wi-Fi`).
4. **Choose yours:** choosing it connects, and below it says which firmware
   it has and whether BASIC is waiting for a command. One on the network,
   the first time, asks to be [paired](#connecting).
5. **Drag a program from the PC onto the window** (a `.bas`, a `.zxv`), or
   pick it with **Choose…**
6. **Press Run.** The machine reads it from the PC and runs it: it is not
   copied to the card.

Change the program on the PC and press **Run** again: if the previous one is
still running, it asks before restarting the machine.

To leave it on the card, drag it to the list under **On the machine**, with
the **Card** drive chosen.

## The window

![The zxv-link-gui window connected to the machine by cable, showing its ROM disk, and the numbers of the table](../../images/tools-link-window-en.png)

| No. | What it is |
|---|---|
| 1 | **The menus:** Machine and View |
| 2 | **Machine:** the list of adapters and of ZX-V machines on the network, the search-again button and **Connect** or **Disconnect** |
| 3 | **The state:** not connected, or connected, with the machine's firmware |
| 4 | **Run a file from the PC, straight into memory** |
| 5 | **The drives** of the machine: the card, the ROM and `EXT:` |
| 6 | **What is done with what is chosen:** run, send, fetch, new folder, rename and delete |
| 7 | **The folder** you are in, with the button to go up to its parent and, on the right, the one to read it again |
| 8 | **The list** of what is in that folder |
| 9 | **How it is going**, whatever is being done; while it lasts, **Stop** appears here |
| 10 | **Machine report**, folded: a click opens it |

## Connecting

- **By cable:** choose the adapter under **Machine**. It is the one that
  appears when you plug it in (`COM5` on Windows, `/dev/ttyUSB0` on Linux).
  On Linux you have to be in the `dialout` group.
- **Over Wi-Fi:** choose the ZX-V on the network. The first time it has to
  be **paired** with this PC: until then it accepts nothing from it. With
  **Pair…**, open *EDIT > Wi-Fi > Pair a PC* on the machine and, when it is
  waiting for a PC, accept here. Both show the same six-digit code: check
  that it matches and accept on the machine (Enter). If it does not match,
  reject it there.
- The button with the arrows **searches again** for the adapters and the
  ZX-V machines on the network (it takes a second and a half).
- **Disconnect** releases the port, to use it with another program (such as
  the VS Code extension).
- Next time you open it, it connects by itself to the last machine, if it is
  there.

## Running a file from the PC

Choose the program (`.zxv`, `.bas`, `.zvb`, `.tap`) with **Choose…**, by
dragging it onto the window or from the list of recent ones, and **Run**.

- The machine reads it from the PC and runs it: **it is not copied to the
  card**.
- If the program loads other files (graphics, music…), they must be on the
  machine: it is meant for simple programs, such as a test `.bas`. For a
  game with its files, use [the `EXT:` drive](#the-ext-drive) or send it all
  to the card.
- If a program is running, it asks first: the whole machine restarts, as
  with Ctrl+Alt+Del, and whatever is unsaved in its memory is lost.

## The machine's file browser

**On the machine** is a file browser with three drives:

| Drive | What it is | What can be done |
|---|---|---|
| **Card** | The machine's SD card (`SD:`) | Everything |
| **ROM (read only)** | The machine's ROM disk | Run and fetch; not change |
| **EXT: (PC folder)** | The folder of this PC the machine sees as `EXT:` while it is connected | Everything; what is deleted goes to the PC's recycle bin |

A double-click (or Enter) on a folder goes into it; on a program, it runs
it, going into its folder first so that it finds its files.

| Button | Key | What it does |
|---|---|---|
| **Run** | Enter | Runs the chosen program on the machine |
| **Send…** | | Sends files from the PC to this folder. Also by dragging them to the list |
| **Fetch…** | | Copies what is chosen to a folder on the PC (folders are not fetched: go in and choose its files) |
| **New folder…** | | |
| **Rename…** | F2 | |
| **Delete** | Del | Folders, with everything inside them |
| The up arrow | Backspace | The parent folder |
| Reread | F5 | Reads the folder again |

- **Replacing and deleting ask first.** There is no recycle bin on the card:
  what is deleted cannot be recovered.
- **A file arrives whole or does not arrive.** The board writes it aside and
  only at the end, with everything checked, gives it its name: if something
  cuts it short (**Stop**, the adapter unplugged, the board turned off), the
  one that was there with that name stays as it was.
- What is already the same on the machine is not sent again.
- **Names** on the machine: 1 to 63 letters without accents, without
  `\ / : * ? " < > |` and not ending in a dot or a space.

### The EXT: drive

With **EXT: (PC folder)** chosen there is a **Folder…** button, which
chooses the PC folder the machine sees as the `EXT:` drive. While the
program is connected, the machine reads and writes in it as on its card:
`LOAD "EXT:game"` loads from your working folder, without copying anything.
Choose a folder made for it, because the machine can write in it. See
[The EXT: drive](../hardware/firmware.md#the-ext-drive).

## Updating the firmware

*Machine > Update firmware…* asks for a `zxv-update.bin`, tells its version
and the machine's and, if you accept, updates both Picos without a card.

- Only **by cable**: on restarting to update, the machine only listens to
  J5. It cannot be done over the network (do it with the adapter, or from
  the card with *EDIT > Update firmware*).
- The machine restarts (whatever is unsaved in its memory is lost) and it
  takes two or three minutes. Do not turn it off or unplug the adapter, and
  do not close the program: the machine reads the file from this PC.

The details are in [Updating](../hardware/firmware.md#updating).

## The machine report

At the bottom, folded. It is what the machine tells every 5 seconds: the
link between the two Picos, the sound, the card, USB, the clock and Wi-Fi.
It is for seeing what happens when something is not working; **Clear**
empties it. What each line says is in
[The report](../hardware/firmware.md#the-report).

## The menus and the keys

| Menu | Option | What it does |
|---|---|---|
| **Machine** | Search again | Searches again for the adapters and the ZX-V machines on the network |
| | Pair... | Pairs this PC with the chosen ZX-V on the network |
| | Update firmware... | [Updating the firmware](#updating-the-firmware) |
| | Quit | |
| **View** | Theme | Dark or light; it remembers it |

The keys are those of the file browser: Enter, F2, Del, Backspace and F5.

The program remembers the last machine, the recent programs, the `EXT:`
folder and the theme.

## From the command line

```
zxv-link-gui [PROGRAM]
```

With a program after it, it leaves it ready to run on the board. With
`--lang es` or `--lang en` it speaks that language (otherwise, the
system's); `--help` and `--version`, the usual. For scripts and tests,
`--screenshot CAPTURE.png` saves the window and exits, without connecting to
any machine; with `--port PORT` (a serial port or a ZX-V on the network), it
connects to it first and waits for it to show its folder.

To do it all without a window, [`zxv-link`](../hardware/firmware.md#loading-programs-from-the-pc-j5).
