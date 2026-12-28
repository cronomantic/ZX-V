**English** · [Español](../../es/hardware/README.md)

# Building the hardware

ZX-V is not only an emulator: you can build the real machine and plug it into
a TV. It is made from two **Raspberry Pi Pico 2** boards (on the PCB, the
CPU one is a Pico 2 W, with Wi-Fi), a handful of connectors and a few dozen small parts. You do not need to write any code: the
software for both Picos comes ready to copy onto them.

> **Status.** **The boards work**, with the two Picos together: they start
> into BASIC on an HDMI screen, and the `boardtest` program passes the picture
> and palettes, the sound, the USB keyboard, the gamepads, the mouse, the mode
> button and the clock (with its coin cell, it keeps the time while off), and
> the microSD card reads, saves and updates the firmware. Through the J5
> header, loading programs from the PC, the `EXT:` drive and updating the
> firmware with no card work too. Revision 2 of the board, the recommended
> one, adds Wi-Fi and a hub with four USB-A ports, also tested. Nobody has
> built the machine on a protoboard yet.
> If you build one now, you will be among the first: read
> [The board](board.md) carefully.

## What you need

- **Two Raspberry Pi Pico 2** boards. They must be the Pico **2** (with the
  RP2350 chip): the original Raspberry Pi Pico does not run the firmware. For
  the PCB, a **Pico 2 W** (the CPU, with Wi-Fi) and a **Pico 2** (the ULA).
- **The board**, ordered assembled from JLCPCB, and the few parts you solder
  yourself ([The board](board.md)). Or, instead, a protoboard or breadboard and
  the parts in [On a protoboard](protoboard.md).
- **The firmware**: two `.uf2` files, one for each Pico
  ([The firmware](firmware.md)).
- **A screen with an HDMI input** (a TV or a monitor) and an HDMI cable.
- **A USB keyboard.** Optionally a USB mouse and up to four USB gamepads: the
  PCB has four USB-A ports (for more devices, a hub).
- **A microSD card**, to save your programs and load others.
- **A USB-C phone charger** of 5 V that can give 3 A (2 A at least), with
  its cable.
- Optionally, **powered speakers** for the audio output, and a **CR2032 coin
  cell** so the clock keeps the date and time.
- Optionally, **a 3.3 V USB-serial adapter** for the board's J5 header: with
  it you send programs from the PC and run them without taking the card out,
  debug BASIC on the board and serve a folder on the PC as the `EXT:` drive
  ([Loading programs from the PC](firmware.md#loading-programs-from-the-pc-j5)).
- With the CPU's Pico 2 W, all of that also works over **Wi-Fi**, with no
  cables, with the same firmware ([Loading programs over
  Wi-Fi](firmware.md#loading-programs-over-wi-fi-pico-2-w)).
- A soldering iron, solder, and a computer with a micro-USB cable to put the
  firmware on the Picos.
- Optionally, **the case**, 3D-printed ([The case](board.md#the-case)).

## Two ways to build it

| | The PCB (recommended) | A protoboard or breadboard |
|---|---|---|
| What it is | A 120 × 100 mm board with everything on it, made for a 3D-printed case | The two Picos and modules wired by hand |
| Soldering | Only the two Picos, three LEDs and the J5 header for remote loading (the coin cell clips into its holder) | Many wires; HDMI and the link between the Picos need short, tidy wiring |
| Connectors | HDMI, four USB-A ports with a hub, microSD, audio jack, USB-C for power, real-time clock and Wi-Fi | Breakout boards and modules |
| Status | **Works**: it passes `boardtest`, uses the microSD card, keeps the time with the coin cell, loads programs through J5 and over Wi-Fi, updates through J5 or from the card, and the hub works with several devices at once | Each Pico tested on its own; the wiring of the two together on a protoboard, **not yet** (together they work on the board) |
| Guide | [The board](board.md) | [On a protoboard](protoboard.md) |

Both run the same firmware and behave the same.

## What each Pico does

The two Picos split the work like the chips in the original Spectrum. The
**CPU Pico** is the computer itself: it runs the BASIC and your programs, and
looks after the keyboard, mouse and gamepads (through the USB-A ports), the SD
card and the clock. The **ULA Pico** makes the picture and the sound: it
receives each finished image from the CPU Pico, sends it to the screen over
HDMI, and plays the sound both on the HDMI and on the audio jack. It also
carries the video mode button and the link LED. They talk over an 8-bit bus and
a few extra wires. For your programs there is only one machine: they cannot
tell that there are two chips.

![The two Picos: what is connected to each one and what goes between them](../../images/hardware-picos-en.svg)

## Connecting it

### The screen (HDMI)

Plug any HDMI TV or monitor into the **HDMI** connector. The picture is
always 640 × 480 at 60 Hz, a mode every HDMI screen must accept, and the ULA
Pico has two output modes:

| Mode | Output | Sound on the screen | The link LED blinks at start-up |
|---|---|---|---|
| 0 | HDMI (the default) | Yes | Once |
| 1 | DVI (the **safe mode**) | No | Twice |

- **A short press of the mode button** (`MODE`; `MODO` on revision 1)
  switches to the other mode. The ULA
  Pico restarts with it (the BASIC carries on) and remembers it when you
  switch off.
- **Holding it for a second** shows or hides the diagnostic page (see
  [The firmware](firmware.md#the-diagnostic-page)).
- **Holding MODE down while you switch on** starts in the safe mode, just that
  once. Every screen should accept it, including old DVI monitors that reject
  HDMI.
- Programs cannot change the mode, only read it.

### Sound

The sound comes out on the HDMI (in mode 0) and, always, on the
**3.5 mm stereo jack** (labelled `AUDIO`). The jack gives a line-level signal:
connect powered speakers, an amplifier or your TV's audio input. Headphones
need an amplifier.

### Keyboard, mouse and gamepads

Plug them into any of the board's four **USB-A** ports (two at the front and
one on each side; revision 1 has one, at the front). For more devices, use a
USB hub (a powered hub is best). ZX-V understands ordinary USB keyboards,
mice and most gamepads. With a gamepad and no keyboard, 3 seconds after
switching on it opens the [start-up menu](../basic/editor.md#the-start-up-menu)
by itself, which works with the gamepad (since 1.3.0).

- **Ctrl+Alt+F1**, **F2** and **F3** choose the keyboard layout: Spanish,
  British or US. The machine remembers it.
- **Ctrl+Alt+Del** is the emergency reset: it restarts the machine, as if you
  switched it off and on, even if a program has hung. A BASIC program you have
  not saved is lost.
- **Ctrl+Alt+F12** shows or hides the diagnostic page (see
  [The firmware](firmware.md#the-diagnostic-page)).

USB devices can be plugged in and out with the machine on. With a hub that has
no power of its own, something that draws a lot of current (an Xbox controller,
or the whole hub with what is on it) can restart the whole machine when you
plug it in or out: connect it before switching on ([The
machine](../machine.md#input-devices) explains it).

[The machine](../machine.md) explains how the keyboard, mouse and gamepads are
seen by programs.

### The SD card

Insert a microSD card in the slot on the right-hand side. It can be formatted
FAT, FAT32 or exFAT (cards come formatted like this), of any size. You can take
it out and put it back with the machine on. On the board the machine notices
at once: a card that goes in is ready, and a file that was open when it came
out can only be closed (what was already written to it is kept). Close your
files before taking the card out.
The green **SD** LED lights while the machine reads or writes the card.

The built-in examples are not on the card: they are in the `ROM:` drive, which
comes inside the CPU Pico's firmware.

### Power

Plug a USB-C charger into the **5 V** connector at the back, and slide the
power switch (at the front, on the left) to the right, to `ON`; to the left is
`OFF`. A 3 A charger is plenty and a 2 A one is enough: the whole machine
uses under 1 A with a few USB devices, and Wi-Fi has peaks while
transmitting. The USB-C port only takes power; it does
not carry data.

### The clock and the language

The board has a real-time clock with a CR2032 coin cell. It keeps the date and
time (used to date the files you save), the machine's language and the
keyboard layout while the power is off. To set the time, open the editor's
menu (EDIT, the Tab key) and choose **Date and time** ([how it
works](../basic/editor.md#the-date-and-time)), or use `CLOCK` in the BASIC,
for example `CLOCK 2026,10,20,18,30` (year, month, day, hour and minutes).

The machine starts in **English**. Type `LANGUAGE "es"` to switch to Spanish;
with the coin cell in place it is remembered.

## In this section

- **[The board](board.md)**: revision 2, ordering it assembled from JLCPCB,
  the parts you solder, a checklist, the first power-on, the case and what
  every connector and control is; and revision 1.1, with generic parts for
  any maker (designed, not built yet).
- **[Revision 1 of the board](board-rev1.md)**: the first one made, with a
  single USB-A port and no Wi-Fi.
- **[The firmware](firmware.md)**: getting the `.uf2` files, putting them on
  each Pico, updating, building them yourself, and what to check if there is
  no picture or no sound.
- **[On a protoboard](protoboard.md)**: building ZX-V without the PCB, with the
  wiring between the two Picos and to each connector.
- **[The protocol](protocol.md)**: what travels through J5, for anyone who
  wants to write their own server for the `EXT:` drive or talk to the board.
