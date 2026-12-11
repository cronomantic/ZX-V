**English** · [Español](../../es/hardware/board.md)

# The board

The ZX-V board holds the two Picos and everything they need: HDMI, USB-A for
the keyboard, microSD, audio jack, USB-C power, a real-time clock with its coin
cell, and the front controls. It is 100 × 100 mm with two layers, and it is
designed so that JLCPCB can make it **with all the small surface-mount (SMD)
parts already soldered**. When it arrives you only solder the two Picos and a
few large through-hole parts.

> **The first boards have been made and one has been tested:** with the two
> Picos together it passes `boardtest`, uses the microSD card, keeps the time
> with the clock's coin cell and loads and updates through J5. If you order
> it, check everything this page asks you to check.
> The design files are in [`pcb/`](../../../pcb/) (KiCad), as open hardware:
> CERN-OHL-W v2 licence. There is also a [revision 1.1](#revision-11-a-reference-design-not-built)
> with generic parts, for any maker: designed, but not built yet.

![The top of the board, without the Picos. The front edge, with the controls,
is at the bottom.](../../images/hardware-board-top.png)

*A KiCad render of the bare board, without the Picos. The front edge is at the
bottom; some connectors are only drawn as their pads. The printed labels are
in Spanish (see [Connectors and controls](#connectors-and-controls)).*

## Ordering it from JLCPCB

Everything you upload is in [`pcb/fabrication/`](../../../pcb/fabrication/).
The files are generated and checked by `pcb/tools/fabricate.py`; you do not need
KiCad to order the board.

| File | What it is | Where it goes |
|---|---|---|
| `zxv-gerber.zip` | The Gerber files: copper, solder mask, silkscreen and paste for both sides, the outline and the drill files | The board ("Add gerber file") |
| `zxv-bom.csv` | The bill of materials for assembly: 76 parts, 28 different LCSC part numbers | Assembly, "BOM file" |
| `zxv-cpl.csv` | Where each part goes and how it is rotated | Assembly, "CPL file" |
| `zxv-schematic.pdf` | The schematic, for reference | Not uploaded |

The names of the buttons and options below are the ones JLCPCB's website uses
at the time of writing; they may change slightly.

### 1. The board

1. On jlcpcb.com, start a PCB order and upload `zxv-gerber.zip`. The website
   reads the size from the files: it should say **2 layers, 100 × 100 mm**.
2. Choose these options (leave anything else at its default):

   | Option | Choose |
   |---|---|
   | Base material | FR-4 |
   | Layers | 2 |
   | PCB thickness | 1.6 mm |
   | Surface finish | HASL, lead-free |
   | PCB colour | Any you like |
   | **Remove order number** | **Specify a location** |

3. **The order number.** JLCPCB prints its own order number on the
   silkscreen. The board has a place marked for it **under the CPU Pico**: the
   text `JLCJLCJLCJLC`. With *Specify a location* they print the number there,
   where the Pico will hide it; if you leave the default, they put it wherever
   they want, perhaps right on the front. (There is also a `WayWayWay` mark
   under the ULA Pico, for ordering from PCBWay.)

### 2. Assembly

1. Turn on **PCB Assembly** in the same order.
2. Choose the **Economic** assembly, on the **top side**. Everything to be
   assembled is SMD on the top, so the cheap option is enough. Choose how many
   of the boards you want assembled.
3. Upload `zxv-bom.csv` as the BOM and `zxv-cpl.csv` as the CPL (pick-and-place)
   file.
4. In the list of parts, check that **all 28 lines are matched** to a part and
   that every part is **in stock**. The Picos, buttons, switch, LEDs and pin
   headers do not appear: you solder those yourself, so they are not in the
   files.

If a part is out of stock, look for an equivalent with the same value and
package in JLCPCB's catalogue. For example, if the eight 240 Ω resistors of
the HDMI (C17572) were out of stock, any other 240 Ω resistor in the same
0805 package would do.

### 3. The placement preview

JLCPCB places each part using its own footprint, which is not always rotated
like KiCad's or centred in the same place. The CPL file already corrects the
known differences, but **look at the placement preview** before you pay. Zoom
in and check that:

- the pin 1 dot of **U3** (the clock chip, 8 pins), **Q1** and **D4** (3 pins
  each) sits on the pin 1 mark of the board;
- the stripe of the diodes **D1, D2 and D3** is on the side of the stripe
  printed on the board;
- the **USB-C** (J1), the **microSD** socket (J3) and the **audio jack** (J8)
  sit squarely on their pads, as do the HDMI (J7), the USB-A (J4) and the coin
  cell holder (BT1).

If a part looks rotated, you can usually rotate it in the preview, or ask
JLCPCB in the order notes.

### What it costs

The parts come to roughly 5 US dollars per board (without the Picos). On top
of that, JLCPCB charges a one-off fee **per order** (not per board) for each
*Extended* part that is not a *preferred* one: here that is eight parts (the
coin cell holder, the two fuses, the USB-C, the microSD socket, the USB-A, the
HDMI and the audio jack), around 3 dollars each. Spread over an order of 5 boards
that is about 5 dollars per board. These figures are estimates: the quote on
the website has the real ones.

### Without JLCPCB's assembly

Every SMD part can also be soldered by hand: the resistors and capacitors are
0805 (a comfortable size) with long pads, the chips have visible legs, and only
the clock crystal is small (3.2 × 1.5 mm, two pads; easy with flux). You can
also order a stencil with the boards and use a hot plate or an oven: all the
SMD parts are on the top side. The same LCSC part numbers in `zxv-bom.csv` work
from LCSC or any other shop.

## The parts you solder yourself

| Ref. | Part | Qty | LCSC | Notes |
|---|---|---|---|---|
| U1, U2 | Raspberry Pi Pico 2 | 2 | — | U1 is the CPU Pico, U2 the ULA Pico |
| (U1, U2) | Male pin header, 1 × 20, 2.54 mm | 4 | C50981 | Not needed if you solder the Picos by their edges, or if your Picos come with headers |
| (U1, U2) | Female pin header, 1 × 20, 2.54 mm (optional) | 4 | — | Sockets, so the Picos can be removed; with the male headers on the Picos |
| SW1, SW2 | Push button, 6 × 6 mm, right-angle (Omron B3F-3152) | 2 | C231320 | RESET and MODO (mode) |
| SW3 | Slide switch, right-angle (Shou Han SK12D07VG4) | 1 | C393937 | Power (`OFF` / `ON`) |
| LED1 | LED, 3 mm, diffused green (Lite-On LTL-4231N) | 1 | C125082 | SD |
| LED2 | LED, 3 mm, diffused red (Lite-On LTL-4221N) | 1 | C125081 | ENLACE (link) |
| J5 | Male pin header, 1 × 3, 2.54 mm (optional) | 1 | — | UART |
| J6 | Male pin header, 1 × 4, 2.54 mm (optional) | 1 | — | I2C |
| — | CR2032 coin cell | 1 | — | Goes in BT1, which comes assembled |

## Soldering

Solder the low parts at the front first, then the optional headers, and the
Picos last.

### The front controls and LEDs

All five sit at the front edge and stick out of it, so that they can come
through holes in the front of a case. They are right-angle parts that lie flat
on the board.

- **The push buttons (SW1, SW2)**: push each one fully onto the board, with its
  body up to the edge; the button sticks out about 4 mm. The pins only fit one
  way.
- **The slide switch (SW3)**: push it fully onto the board and solder its three
  pins and its two mounting tabs. The lever sticks out about 3.4 mm. Seen from
  the front, the lever to the **right** is on and to the **left** is off: the
  board says `OFF` above the left half and `ON` above the right half.
- **The LEDs (LED1 green, LED2 red)**: they lie flat, pointing out of the front
  edge. Bend both legs at a right angle so that the LED lies parallel to the
  board, about 2 mm above it, with its tip about 1 mm past the edge. **Polarity
  matters:** the cathode (the shorter leg, on the flat side of the LED's rim)
  goes to the **square pad**. Do not mix them up: the green one is LED1
  (`SD`), the red one is LED2 (`ENLACE`).

### The optional headers

**J5** (3 pins, `UART`) and **J6** (4 pins, `I2C`) are at the back right. You
only need them for remote loading (J5: sending programs from the PC,
debugging BASIC on the board and serving the `EXT:` drive; see
[Loading programs from the PC](firmware.md#loading-programs-from-the-pc-j5))
or to watch the clock's bus with an analyser, or to connect a DS3231 clock
module, which is used instead of the on-board one (J6; programs do not use
I2C). Straight 2.54 mm male headers.

### The Picos

The footprint accepts the Picos three ways:

- **In sockets** (recommended on a board you are still testing): solder two
  1 × 20 female headers into the holes of the board, and two male headers to
  the Pico (or buy it with them fitted). The Pico plugs in and comes out
  without desoldering anything: you can swap it for another one, swap the two,
  or measure the board without them. It sits higher, about 8.5 mm above the
  board: check it if the board is going into a case.
- **With pin headers**: the Pico's male headers soldered straight into the
  holes of the board. The Pico sits a little above the board.
- **By their castellated edges**: lay the Pico flat on the board, with each
  half-hole on its pad, and solder along both edges. Half the joints, and the
  lowest; the hardest to undo.

**To keep them straight**, use the board as a jig: put the headers in their
holes (for sockets, the female ones with the male ones plugged in), rest the
Pico on top and solder the four corners on the Pico first. Check that the Pico
sits flat, solder the rest, and then, with the Pico still in place so nothing
tilts, the headers under the board, also corners first. Do it with nothing
plugged in, and look for bridges between neighbouring pins with a magnifier.

**Orientation:** the Pico's components face up and its **micro-USB connector
points to the front edge** (towards the USB-A and the buttons). The **ULA Pico
goes on the left** and the **CPU Pico on the right**, as seen from the front;
the board says `ULA` and `CPU` in front of each one.

Both Picos are identical until they have firmware. **If you solder them
directly** (with pin headers or by their edges), **put the firmware on them
first** and label them, CPU or ULA ([Putting the firmware on a Pico](firmware.md#putting-the-firmware-on-a-pico)):
that way you know each one starts and takes its firmware before it becomes
hard to remove, and you don't have to flash it later with the board powered.
In sockets it doesn't matter: you take them out and flash them whenever you
like. Once soldered you can still do it: the micro-USB and the BOOTSEL button
stay accessible.

### The coin cell

Slide a CR2032 into the holder (`CR2032`, on the right-hand side) with its
**`+` side (the flat side with the writing) facing up**, as marked by the `+`
on the board. Without it the machine works, but forgets the time, the language
and the keyboard layout when switched off.

### A capacitor on the USB-A port (recommended)

With a hub that has no power of its own, plugging or unplugging something that
draws a lot of current (an Xbox controller, or the whole hub with what is on
it) can make the board's voltage dip for an instant and restart the whole
machine. An electrolytic capacitor on the USB-A port prevents it; it has been
tested on the board with a 220 µF one:

- **Which:** an electrolytic of 100 to 220 µF, rated 10 V or more.
- **Where:** on the top side, behind `J4` (the USB-A), soldered to the tails
  of its pins 1 (VBUS) and 4 (GND), which are 7 mm apart. Looking at the port
  from the front, pin 1 is the left one: the **+** leg goes there; pin 4, on
  the right, takes the **−** leg. The data pins (2 and 3) sit close between
  them: keep the solder off them.
- **Carefully:** right behind the pads are the protection diodes `D5` and
  `D6`: cover them with insulating tape and rest the capacitor on top. Nothing
  on the underside of the board (it has to sit flat) and nothing on the Picos.

[Revision 1.1](#revision-11-a-reference-design-not-built) already has it on
the board.

## Assembly checklist

- [ ] The assembled board has no visible solder bridges, especially on the
      HDMI and USB-C connectors.
- [ ] SW1 (`RESET`) and SW2 (`MODO`) pushed fully down and soldered.
- [ ] SW3 (`OFF` / `ON`) soldered, with its mounting tabs.
- [ ] LED1 green at `SD`, LED2 red at `ENLACE`, cathode on the square pad.
- [ ] Optional: J5 and J6.
- [ ] Each Pico flashed with its firmware: `zxv_cpu.uf2` on the CPU Pico,
      `zxv_ula_link.uf2` on the ULA Pico.
- [ ] ULA Pico on the left, CPU Pico on the right, micro-USB to the front.
- [ ] All 80 pins of the Picos soldered (40 each), or the Picos in sockets
      with all 80 socket pins soldered.
- [ ] CR2032 in place, `+` up.

## The first power-on

Do the first checks **before soldering the Picos**, with a multimeter.

1. **No short circuit.** With nothing plugged in, measure the resistance
   between the two outer contacts of the USB-A port (5 V and ground). It must
   not be close to 0 Ω.
2. **The power switch.** Plug in the USB-C charger and measure the voltage
   between those same two contacts of the USB-A port: about 5 V with the lever
   to the right (`ON`), 0 V with it to the left (`OFF`). You can also measure,
   on each Pico footprint, between pin 39 (VSYS) and pin 38 (GND), the second
   and third pins from the micro-USB end on the pin 40 side: a little less than
   5 V when on (a protection diode drops a few tenths of a volt). Unplug the
   charger.
3. **Solder the Picos**, insert a microSD card, and connect the HDMI screen and
   a USB keyboard.
4. **Switch on.** The red `ENLACE` LED blinks once (mode 0), and then stays
   lit while the ULA Pico receives images from the CPU Pico. The screen shows
   the BASIC.
5. **Try it:** `PRINT 6*7`, then `CAT` (the green `SD` LED flashes while it
   reads the card), then `BEEP 1,0` for sound.
6. **The board test:** `LOAD "ROM:boardtest"` checks, one by one, what a program
   can see: the screen (by its HPD), the clock, the SD card, the keyboard, the
   gamepads, the mouse and the sound (keys 1, 2 and 3: beeper, AY left and
   right). Press MODE to see the video line change, and Esc to go back. Press
   **P** for the palettes: the ROM's usual colours and the same ones set by
   hand, line by line, with no stripes showing; a grey ramp; a fire ramp that
   cycles; and the border, which changes every second (black, black, orange
   and purple) while nothing else does. Space stops the ramp, and the
   "Palettes CRC" must read `95AF97D6`, the same as in the emulator and as on
   the diagnostic page (Ctrl+Alt+F12), in the ULA's line: the palettes reach
   the ULA intact. P again goes back to the test.
7. **The settings, in the clock:** the test's "Key click" line says whether
   the editor's keys click. Go back to BASIC with Esc, change it in the EDIT
   menu (Tab, "Key click off"), press RESET and load the test again: the
   line must have changed. RESET restarts the firmware, which reads it back
   from the clock (Ctrl+Alt+Del works too, as it restarts it as well). If it
   goes back to "on", the clock does not keep it (or there is no clock).

The Picos can still be connected to a computer by their micro-USB while the
board is powered: the protection diodes keep the two supplies apart. **Not
while it is switched off**: a single Pico would feed the other one through the
link pins. If something does not work, see
[What to check](firmware.md#if-there-is-no-picture-or-no-sound).

## Connectors and controls

The labels printed on the board are in Spanish.

| Label | Where | Part | What it is |
|---|---|---|---|
| `5 V` | Back, left | J1, USB-C | Power: any 5 V USB-C charger of 2 A. Power only, no data |
| `HDMI` | Back, behind the ULA | J7 | The screen: picture, and sound in the HDMI mode |
| `AUDIO` | Back, behind the CPU | J8, 3.5 mm jack | Stereo line-level sound, always on |
| `OFF` `ON` | Front, far left | SW3 | Power switch: lever to the right is on, to the left is off |
| `MODO` | Front, left | SW2 | **Mode**: a short press switches video mode; held for a second, it shows or hides the diagnostic page; held at power-on, the safe mode |
| `USB` | Front, centre | J4, USB-A | Keyboard, mouse, gamepads (several through a hub). Protected by a 500 mA fuse |
| `RESET` | Front, right | SW1 | Restarts both Picos, like switching off and on |
| `SD` | Front, right | LED1, green | Lit while the machine uses the SD card or the clock |
| `ENLACE` | Front, far right | LED2, red | **Link**: at start-up it blinks the mode number plus one; then it is lit while images arrive from the CPU Pico, blinks if some arrive with errors, and is off if none arrive |
| `microSD` | Right side | J3 | The SD card (push to insert, push again to release) |
| `CR2032` `+` | Right side | BT1 | The clock's coin cell, `+` up |
| `UART` `GND` `TX` `RX` | Back, right | J5 (not fitted) | Remote loading: programs from the PC with `zxv-link` and a 3.3 V USB-serial adapter ([how](firmware.md#loading-programs-from-the-pc-j5)). `TX` is the Pico's output |
| `I2C` `3V3` `GND` `SDA` `SCL` | Back, right | J6 (not fitted) | The clock's I2C bus, 3.3 V: to watch it with an analyser, or for a DS3231 clock module, which is used instead of the on-board one. Programs do not use I2C |
| `ULA` *vídeo y sonido* | Centre left | U2 | The ULA Pico ("video and sound") |
| `CPU` *BASIC y programas* | Centre right | U1 | The CPU Pico ("BASIC and programs") |

To start in the safe video mode on this board, hold `MODO` down while you
switch on, or while you press and release `RESET`.

## Revision 1.1: a reference design, not built

> **Nobody has made or tested this board yet.** Revision 1.1 is a design
> only: its files pass the design checks, but no board has been ordered,
> assembled or switched on. If you build it, you are the first: check
> everything before you order.

Revision 1.1 is the basic model, for anyone who wants to make ZX-V **with
generic parts and any PCB maker**. It is the board on this page (100 × 100 mm,
two layers, the same circuits and the same firmware) with these changes:

- **Better USB power:** a 2 A resettable fuse and a USBLC6-2SC6 ESD protection
  chip on the USB-A port, and more capacitance on its 5 V (220 µF + 22 µF).
- **A steadier reset:** a 100 nF capacitor at each end of the reset line.
- **A red power LED** (`POWER`) next to the power switch; the link LED
  (`LINK`) becomes blue.
- **The debug (SWD) pads of each Pico wired to the other one**, so that one
  Pico can reprogram the other through its debug port.
- **Made for a 3D-printed case:** the connectors reach the outer face of a
  2 mm wall. The case is included: base and lid in STEP and STL, held by four
  M3 × 10 screws.
- **The CPU Pico can be a Pico 2 or a Pico 2 W.** The Picos are soldered flush:
  put the firmware on them before soldering them ([The Picos](#the-picos)).
  A Pico 2 W can also go in sockets, with a taller lid for the case.
- **The controls move:** `MODE` and the `UART` header (now a right-angle one)
  are at the back; `POWER`, `RESET`, `SD` and `LINK` are at the front. The
  labels are in English.
- **Every part can be soldered by hand** (0805 and 1206 passives, SOT-23,
  SOIC; the finest is the HDMI connector, with a 0.5 mm pitch). Each one is listed with its manufacturer part number and at least two
  sources (LCSC and Mouser or DigiKey).

| | Where |
|---|---|
| KiCad project | [`pcb/ZX-V/ZX-V_v1.1/`](../../../pcb/ZX-V/ZX-V_v1.1/) |
| Fabrication files | [`pcb/fabrication_v1.1/`](../../../pcb/fabrication_v1.1/): Gerbers, a bill of materials and a pick-and-place file in the format PCBWay asks for (any assembler can use them), an assembly drawing and the schematic. In `jlcpcb/`, the same for JLCPCB. Its README lists every file |
| The case | [`pcb/fabrication_v1.1/caja/`](../../../pcb/fabrication_v1.1/caja/) |
| Scripts | [`pcb/tools/rev1_1/`](../../../pcb/tools/rev1_1/) |
