**English** · [Español](../../es/hardware/board.md)

# The board

The ZX-V board holds the two Picos and everything they need: HDMI, four USB-A
ports for the keyboard, mouse and gamepads (through a hub on the board),
microSD, audio jack, USB-C power, a real-time clock with its coin cell, Wi-Fi
and the controls. This is **revision 2** (v0.2): it is 120 × 100 mm with two
layers, designed so that JLCPCB can make it **with nearly everything
assembled**, and made to fit a 3D-printed case. When it arrives you only
solder the two Picos, three LEDs and one pin header.

> **Made and tested (December 2026):** it passes `boardtest`; the hub works
> with a keyboard, a mouse and a gamepad at once and hot-plugged; Wi-Fi pairs
> and loads programs from the PC; the card, the clock, loading and updating
> through J5 and from the card, and the CPU Pico flashing the ULA Pico again
> all work. The case is designed, but nobody has printed one yet. The design
> files are in [`pcb/`](../../../pcb/) (KiCad), as open hardware: CERN-OHL-W
> v2 licence. The earlier revisions are at the end: [revision 1](#revision-1),
> the first one made, and
> [revision 1.1](#revision-11-a-reference-design-not-built), a design with
> generic parts, not built.

![The top of the board, without the Picos or the LEDs. The front edge, with
the controls, is at the bottom.](../../images/hardware-board-v2-top.png)

*A KiCad render of the board without the Picos or the LEDs. The front edge is
at the bottom; some connectors are only drawn as their pads. The printed
labels are in English (see [Connectors and controls](#connectors-and-controls)).*

## Ordering it from JLCPCB

Everything you upload is in
[`pcb/fabrication_v2/`](../../../pcb/fabrication_v2/). The files are
generated and checked by `pcb/tools/rev2/fabricate.py`; you do not need KiCad
to order it.

| File | What it is | Where it goes |
|---|---|---|
| `zxv-gerber.zip` | The Gerbers: copper, mask, silkscreen and paste on both sides, the outline and the drill files | The PCB ("Add gerber file") |
| `zxv-bom.csv` | The assembly bill of materials: 104 parts, 36 different LCSC numbers | Assembly, "BOM file" |
| `zxv-cpl.csv` | Where each part goes and how it is rotated | Assembly, "CPL file" |
| `zxv-schematic.pdf` | The schematic, for reference | Not uploaded |

The button and option names below are the ones on JLCPCB's website at the time
of writing; they may change a little.

### 1. The PCB

1. On jlcpcb.com, start a PCB order and upload `zxv-gerber.zip`. The site
   reads the size from the files: it must say **2 layers, 120 × 100 mm**.
2. Choose these options (leave the rest as they are):

   | Option | What to choose |
   |---|---|
   | Base material | FR-4 |
   | Layers | 2 |
   | PCB thickness | 1.6 mm |
   | Surface finish | **LeadFree HASL** |
   | PCB color | Any |
   | **Remove order number** | **Specify a location** |

   JLCPCB now suggests OSP as the finish: change it. The Picos and the LEDs
   are soldered by hand later, sometimes much later, and OSP copes badly with
   time and with a second heating. If LeadFree HASL is not offered, ENIG.
3. **The order number.** JLCPCB prints its order number on the silkscreen. The
   board marks a place for it **under the CPU Pico**: the text
   `JLCJLCJLCJLC`. With *Specify a location* they print it there, where the
   Pico will cover it. (Under the ULA Pico there is another mark, `WayWayWay`,
   for ordering from PCBWay.)

### 2. Assembly

1. Turn on **PCB Assembly** in the same order.
2. Choose **Economic** assembly, on the **Top side**, and how many boards you
   want assembled.
3. Upload `zxv-bom.csv` as the BOM and `zxv-cpl.csv` as the CPL (the
   placement file).
4. In the parts list, check that **all 36 lines have a part** and that they
   are all **in stock**. It has every SMD part and, soldered by hand by
   JLCPCB, the two push buttons and the switch. The Picos, the LEDs and the
   pin headers are not in it: you solder them yourself.

If a part is out of stock, find an equivalent in JLCPCB's catalogue, with the
same value and package.

### 3. The placement preview

JLCPCB places each part using its own footprint, which is not always rotated
like KiCad's or centred in the same place. The CPL already corrects the known
differences, but **look at the placement preview** before you pay. Zoom in and
check that:

- the pin 1 dot of **U3** (the clock, 8 pins), **U4** (the USB hub, 28 pins),
  **Q1** and **D4** (3 pins) and **D5 to D8** (the USB-A protection, 6 pins)
  sits on the board's pin 1 mark;
- the stripe of diodes **D1, D2 and D3** is on the side of the stripe drawn on
  the board;
- the **USB-C** (J1), the **microSD** socket (J3), the **jack** (J8) and the
  four **USB-A** ports (J4, J9, J10 and J11) sit on their pads, and so do the
  HDMI (J7) and the battery holder (BT1);
- the button of push buttons **SW1** and **SW2** and the lever of switch
  **SW3** face their edge: SW1 and SW3 the front, SW2 the back.

If a part comes out rotated, you can usually rotate it in the preview itself,
or ask JLCPCB in the order notes.

### What it costs

Besides the parts, JLCPCB charges once **per order** (not per board) for each
*Extended* part that is not *preferred*: here there are fifteen (the battery
holder, the fuses, the USB-C, the microSD, the USB-A, the HDMI, the jack, the
hub, the crystals, the USB protection, the 220 µF capacitor, the push buttons
and the switch), at about 3 dollars each, plus a fee for soldering the push
buttons and the switch by hand. The real figures are in the quote on the
website.

## The parts you solder yourself

| Ref. | Part | Qty | LCSC | Notes |
|---|---|---|---|---|
| U1 | Raspberry Pi Pico 2 **W** | 1 | — | The CPU Pico (the one with Wi-Fi), on the right. Its footprint says `Pico 2 W` |
| U2 | Raspberry Pi Pico 2 (not W) | 1 | — | The ULA Pico, on the left. Its footprint says `Pico 2 (no W)` |
| LED1 | 3 mm LED, green | 1 | C125082 | `SD` (the card) |
| LED2 | 3 mm LED, blue | 1 | C779435 | `LINK` (the link between the Picos) |
| LED3 | 3 mm LED, red | 1 | C125081 | `POWER` |
| J5 | **Right-angle** 1 × 3 male pin header, 2.54 mm (2.5 mm body, 6 mm pins) | 1 | C32713262 | `UART`: remote loading from the PC |
| J6 | 1 × 4 male pin header, 2.54 mm (optional) | 1 | — | `I2C`: the clock's bus |
| — | CR2032 coin cell | 1 | — | Goes in BT1, which comes assembled |

## Soldering

In this order: the LEDs and the headers; the checks without the Picos; the
firmware on each Pico; the Picos, and the coin cell.

### The LEDs

The three lie flat on the front edge and show through the holes in the front
of the case: `POWER` (LED3, red) on the left, next to the switch; `SD` (LED1,
green) and `LINK` (LED2, blue) on the right, next to `RESET`.

- Bend both legs at 90° so that the LED lies parallel to the board, **2 mm
  above it**, pointing out of the edge. A 2 mm spacer under the body while you
  solder keeps them all the same; that height makes the tip come out through
  its hole in the case.
- **Mind the polarity:** the cathode (the shorter leg, on the flat side of the
  LED's rim) goes to the **square pad**.
- Each colour in its place: the resistors are chosen for each one.

### The headers

**J5** (3 pins, `UART`: `GND`, `TX`, `RX`) is a right-angle male header on the
back edge, between `MODE` and the HDMI. Solder it with the plastic body flat on
the board and the pins pointing out, square to the edge: with the case on they
sit inside a slot where the adapter cable's connector goes. It is for remote
loading (sending programs from the PC, debugging BASIC on the board and
serving the `EXT:` drive; see
[Loading programs from the PC](firmware.md#loading-programs-from-the-pc-j5))
and for updating the firmware without a card.

**J6** (4 pins, `I2C`: `3V3`, `GND`, `SDA`, `SCL`), at the back on the left,
is optional and stays inside the case: a straight 2.54 mm male header, with
pin 1 on the square pad. It brings out the clock's bus, to watch it with a
logic analyser or to connect a DS3231 clock module, which is then used
instead of the one on the board (programs do not use the I2C bus).

### Before the Picos

With a multimeter, with nothing plugged in and without the Picos:

1. **No short circuit.** Measure the resistance between the outer contacts of
   a USB-A port (1, 5 V, and 4, ground): it must not be close to 0 Ω. The four
   USB-A ports share those 5 V.
2. **The power switch.** Plug a USB-C charger (3 A; 2 A at least) into `5 V`,
   at the back on the right. With the lever of SW3 to the **right** (`ON`) the
   red `POWER` LED lights up and there are about 5 V between contacts 1 and 4
   of the USB-A ports; to the left (`OFF`), the LED goes out and there are
   0 V.
3. **What reaches each Pico.** Switched on, on each Pico's footprint, between
   pin 39 (VSYS) and pin 38 (GND), the second and third from the micro-USB end
   on the pin 40 side: a little under 5 V (a protection diode takes a few
   tenths of a volt).
4. Switch off and unplug the charger.

### The firmware, before soldering

Each Pico has its own: `zxv_cpu.uf2` on the Pico 2 W (the CPU) and
`zxv_ula_link.uf2` on the Pico 2 (the ULA), the same files as for revision 1
([Putting the firmware on a Pico](firmware.md#putting-the-firmware-on-a-pico)).
**Put it on before soldering them, and label them:** soldered flush, their
micro-USB sits against the board and the cable does not fit. After that the
firmware is updated from the card or through J5
([Updating](firmware.md#updating)). If the ULA Pico does not answer
during an update, the CPU Pico flashes it again through its debug (SWD)
points, which the board wires together.

### The Picos

**Orientation:** the Pico's components facing up and its **micro-USB towards
the front**. The **ULA Pico (Pico 2) on the left** and the **CPU Pico (Pico 2
W) on the right**, seen from the front: the board says `ULA` and `CPU` in
front of each, and each footprint says `Pico 2 (no W)` or `Pico 2 W`. Do not
swap them: the Pico 2 W's antenna goes over the cut-out at the back right, and
over copper the Wi-Fi would not work well.

**They are soldered flush, by their castellated edges, and only from the
top:**

1. Put a little flux on the board's pads.
2. Rest the Pico with each half-hole on its pad and solder two opposite
   corners.
3. Check that it is flat and centred. If not, reheat a corner and move it.
4. Solder the rest: the solder runs down the half-hole and wets the pad,
   which sticks out beyond the Pico.
5. Check with a magnifier that there are no bridges between neighbouring
   pins.

**The debug (SWD) points**, so that the CPU Pico can flash the ULA again.
Without them everything works except that.

- **ULA Pico (Pico 2):** its three points are at the back end, with a
  half-hole on the edge, like the pins: solder them the same way.
- **CPU Pico (Pico 2 W):** its three points are in the middle of the Pico
  (the antenna takes the end): they are plated holes, and on the board there
  is another hole under each one. Feed solder from the top into the Pico's
  hole until it runs down the board's and shows underneath. The middle one is
  ground and needs more heat. **Do not solder anything from underneath.**

**In sockets or with pin headers** it also works, except the SWD rescue (the
points under the Picos do not reach the board), and the case needs the tall
lid ([The case](#the-case)).

### The coin cell

Put a CR2032 in the holder (BT1, on the left) with the **`+` side (the flat
one, with the lettering) facing up**, as the board's `+` shows. The machine
works without it, but when switched off it forgets the time, the language and
the keyboard layout.

## Assembly checklist

- [ ] No visible solder bridges on the assembled board, above all on the HDMI,
      the USB-C and the hub (U4).
- [ ] LED3 red on `POWER`, LED1 green on `SD` and LED2 blue on `LINK`, 2 mm
      above the board, with the cathode on the square pad.
- [ ] J5, right-angle, with the pins towards the back edge; J6 if you want
      it.
- [ ] Without the Picos: no short on the USB-A ports, and the `POWER` LED and
      the 5 V with `ON`.
- [ ] Each Pico with its firmware: `zxv_cpu.uf2` on the Pico 2 W and
      `zxv_ula_link.uf2` on the Pico 2.
- [ ] The Pico 2 (ULA) on the left and the Pico 2 W (CPU) on the right, with
      the micro-USB towards the front, flat.
- [ ] The 80 Pico pins soldered, with no bridges, and nothing underneath.
- [ ] The six SWD points: the three on the ULA's edge and the three holes of
      the CPU, with solder showing underneath.
- [ ] The CR2032 in, with `+` facing up.

## The first power-on

1. Insert a microSD card and connect the HDMI display and a USB keyboard.
2. **Switch on.** The red `POWER` LED lights up. The blue `LINK` LED blinks
   once (mode 0) and then stays on while the ULA Pico receives frames from the
   CPU Pico. BASIC appears on the screen.
3. **Try it:** `PRINT 6*7`, then `CAT` (the green `SD` LED lights while it
   reads the card) and `BEEP 1,0` for the sound.
4. **The board test:** `LOAD "ROM:boardtest"` checks, one by one, what a
   program sees: the display, the clock, the card, the keyboard, the gamepads,
   the mouse and the sound (keys 1, 2 and 3). Press `MODE` to see the video
   line change and Esc to go back. With **P**, the palettes
   ([revision 1's page](board-rev1.md#the-first-power-on) says what to look
   for).
5. **The hub:** plug a device into each of the four USB-A ports, and then all
   of them at once. Plugging and unplugging a gamepad with the machine running
   does not reset it.
6. **Wi-Fi:** in **EDIT > Wi-Fi**, choose your network and pair the PC
   ([Loading programs over Wi-Fi](firmware.md#loading-programs-over-wi-fi-pico-2-w)).

If something does not work, see [What to check](firmware.md#if-there-is-no-picture-or-no-sound).

## The case

A 3D-printed case, 125 × 105 mm, in two parts: the base, which the board rests
on, and the lid, which meet at the level of the board's top face. The lid
rises in a wedge towards the back. There are two lids for the same base; pick
the one for your Picos:

| File | For | Case height |
|---|---|---|
| `zxv-caja-base` | All | The base, 6.6 mm |
| `zxv-caja-tapa` | Picos soldered flush | From 16.9 mm at the front to 21.9 at the back |
| `zxv-caja-tapa-zocalo` | Picos in sockets or on pin headers | From 20.8 mm at the front to 25.8 at the back |

They are in [`pcb/fabrication_v2/caja/`](../../../pcb/fabrication_v2/caja/),
in STEP and STL, with some PNG views of how it looks.

- **Printing:** with JLC3DP's design rules for a part that size (2 mm walls
  and 0.5 mm clearance around the board), which suit any printing service and
  resin, nylon or filament.
- **Closing it:** four M3 × 10 screws from underneath, through the base and
  the board's corner holes, threading into the lid (into a 2.5 mm pilot hole:
  a plastic or self-tapping screw).
- **The connectors reach the case's outer face:** the board was designed for
  it. The USB-C does not: its hole is the size of the plug's body, 13 × 7 mm.
  If your cable's plug is thicker, change `TAPON_USBC` at the top of
  [`pcb/tools/rev2/caja.py`](../../../pcb/tools/rev2/caja.py) and generate the
  case again (the recipe is in the script).
- **The `UART` header (J5)** sits inside a slot in the back face: the adapter
  cable plugs in without opening the case.
- **The microSD** sits a little inside the right side, with a rounded recess
  to reach it with a finger. The push buttons and the switch stick out; the
  LEDs show through their holes.

> **Not printed yet.** The sizes come from the board model, the datasheets
> and an assembled board, and the model checks that the case touches no part,
> but a printed one has not been tried.

## Connectors and controls

| Label | Where | Part | What it is |
|---|---|---|---|
| `5 V` | Back, right | J1, USB-C | Power: a 5 V, 3 A USB-C charger (2 A at least). Power only, no data |
| `AUDIO` | Back, behind the CPU | J8, 3.5 mm jack | Stereo sound, at line level, always |
| `HDMI` | Back, behind the ULA | J7 | The display: the picture, and the sound in HDMI mode |
| `UART` `GND` `TX` `RX` | Back, between the HDMI and `MODE` | J5 | Remote loading: programs from the PC with `zxv-link` and a 3.3 V USB-serial adapter ([how](firmware.md#loading-programs-from-the-pc-j5)). `TX` is the Pico's output |
| `MODE` | Back, left | SW2 | A short press changes the video mode; held for a second, it shows or hides the diagnostics page; held at power-on, safe mode |
| `I2C` `3V3` `GND` `SDA` `SCL` | Back, left, inside the case | J6 (optional) | The clock's I2C bus, at 3.3 V: to watch it with a logic analyser or for a DS3231 clock module. Programs do not use I2C |
| `OFF` `ON` | Front, left corner | SW3 | Power: lever to the right, on; to the left, off |
| `POWER` | Front, left | LED3, red | On while the board has power |
| `USB` | Front, centre (two), and one on each side | J4, J9, J10, J11, USB-A | Keyboard, mouse and gamepads, through the board's hub (and more with another hub). With a shared 2 A fuse |
| `SD` | Front, right | LED1, green | On while the machine uses the card or the clock |
| `LINK` | Front, right | LED2, blue | At start-up it blinks the mode number plus one; then on while frames arrive from the CPU Pico, blinking if some arrive with errors, and off if none arrive |
| `RESET` | Front, right corner | SW1 | Resets both Picos, like switching off and on |
| `microSD` | Right side | J3 | The SD card (push to insert and push again to eject) |
| `+` | Left side, inside | BT1 | The clock's coin cell, `+` facing up |
| `ULA` *video & sound* | Centre, left | U2 | The ULA Pico (Pico 2) |
| `CPU` *BASIC & programs* | Centre, right | U1 | The CPU Pico (Pico 2 W) |

To start in safe video mode, hold `MODE` while you switch on, or while you
press and release `RESET`.

## Revision 1

The first board that was made (v0.1), tested in November 2026: 100 × 100 mm,
two Pico 2 boards, a single USB-A port, no Wi-Fi, no power LED and no SWD
rescue; the controls and the LEDs at the front, and the Picos can be soldered
or go in sockets. It has its own 3D-printed case. How to order, assemble and
switch it on is on its own page: [Revision 1 of the board](board-rev1.md).

## Revision 1.1: a reference design, not built

> **Nobody has made or tested this board yet.** Revision 1.1 is a design
> only: its files pass the design checks, but no board has been ordered,
> assembled or switched on. If you build it, you are the first: check
> everything before you order.

Revision 1.1 is the basic model, for anyone who wants to make ZX-V **with
generic parts and any PCB maker**. It is [revision 1](board-rev1.md) (100 ×
100 mm, two layers, the same circuits and the same firmware), without revision
2's hub, with these changes:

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
