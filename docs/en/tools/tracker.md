[Español](../../es/tools/tracker.md) · **English**

# The tracker: `zxv-tracker`

`zxv-tracker` is the PC program for making the music and the sound effects
of a ZX-V game. It saves:

- **`.zxm`** songs, the [own format](../sdk/README.md#the-own-format-zxm-and-zxv-music):
  the two AY chips (six voices) and up to 12 sample tracks;
- **PT3** modules, those of Vortex Tracker and the Spectrum players, if the
  song only uses the AY chips;
- **AYFX** effect banks (`.afb`).

It sounds with the same code as the machine (the ULA synthesizer, with its
AY chips and its sample channels): what you hear is what will play. Songs
and effects are played by BASIC, with [`MUSIC`](../basic/reference.md#music)
and [`SFX`](../basic/reference.md#sfx), and by C programs, with the
[music library](../sdk/README.md#tracker-music-and-sound-effects).

It comes with the emulator, for Windows and Linux (in the AppImage,
`./ZX-V-*.AppImage zxv-tracker`). It speaks Spanish or English, the system's
language, and has two themes, dark and light (since 1.3.0). It is free
software under the MIT licence: its code is in
[`sdk/tools/tracker`](../../../sdk/tools/tracker), and that of the machine's
sound, in [`sdk/sound`](../../../sdk/sound) (the same the ULA Pico and the
emulator build). It builds with Qt 6 and SDL2 alone
(`cmake -S sdk/tools/tracker -B build-tracker`).

If you already have the music in another format (MOD, S3M, XM, MIDI), you
can convert it without opening the tracker, with
[`zxv-music`](../sdk/README.md#the-own-format-zxm-and-zxv-music).

## Your first song, step by step

From opening the program to hearing your music on the machine:

1. **Open `zxv-tracker`.** It starts with an empty song with one AY, on the
   **Patterns** tab, with the cursor on row 00 of channel A.
2. **Set Step to 4**, on the bar at the top: it is how far the cursor goes
   down each time you write a note.
3. **Type Z X C V B N M Q.** The letters act as a piano: C, D, E, F, G, A, B
   and the next C. Each note sounds as you write it, carries instrument 1
   (which in a new song is a flat note) and leaves the cursor four rows
   further down.
4. **Press 1:** it puts a rest (`R--`), so that the last note does not keep
   sounding.
5. **Press F5** to hear the song from the start; at the end it starts over.
   **F8** or **Esc** stop it.
6. **Save it** (*File > Save as*) as `scale.zxm` in the folder that acts as
   the emulator's card: `Documents/ZX-V`, unless you have changed it.
7. **Play it on the machine.** Open the emulator and type this program:

   ```
   10 LOAD "scale" MUSIC
   20 MUSIC PLAY
   30 PRINT "The scale is playing"
   40 PAUSE 0
   ```

   `LOAD … MUSIC` brings the song in and `MUSIC PLAY` sets it playing in the
   background: the program goes on while it plays.

![The scale of the example in the pattern: a note every four rows on channel A](../../images/tools-tracker-first-en.png)

From here on: more notes on channels B and C, other instruments (the **AY
instruments** tab, with its templates), more positions to make the song
longer and, if you want recorded sounds, sample tracks.

## The window

![The zxv-tracker window with the scale of the example, and the numbers of the table](../../images/tools-tracker-window-en.png)

| No. | What it is |
|---|---|
| 1 | **The menus** ([The menus](#the-menus)) |
| 2 | **The bar:** play the song, the position or from the cursor, stop and follow what plays; and what the notes you write carry: the octave, the step, the instruments and the automatic envelope |
| 3 | **The tabs:** the patterns, the AY instruments, the ornaments, the samples, the sample instruments and the AYFX effects |
| 4 | **Song:** the title, the author, the speed, the tempo and how many AY chips and sample tracks it uses |
| 5 | **Positions:** the order of the song; in each position, which pattern each AY and each track plays |
| 6 | **The tracks:** the name of each one and, below it, the meter of what plays on it. A click on a name mutes it, and a right click leaves it alone |
| 7 | **The pattern:** the rows of the position, with the cursor's in the middle. This is where the music is written |
| 8 | **The status bar:** the output level, where the cursor is (or what is playing), how long the song lasts and how much it takes |

## Patterns

A song is a list of **positions**, and each position says which **pattern**
each AY and each sample track plays during its rows. The same pattern can
play in several positions.

**The tracks of an AY**, as in Vortex Tracker. Each row has, first, the
envelope period (`Env.`) and the noise period (`Ns`), which belong to the
whole chip; and, on each channel (A, B and C):

| Column | What it is | How it is written |
|---|---|---|
| The note | `C-4`, `D#4`…; `R--` is the rest | With the keyboard as a piano |
| The instrument | The AY instrument that plays it | 1-9 and A-V |
| The envelope | Its shape (1-E), or F for none | In hexadecimal |
| The ornament | 0 to F | In hexadecimal |
| The volume | 1 to F | In hexadecimal |
| The effect | 1 and 2, the tone slides down and up; 3, portamento; 4 and 5, the position in the instrument and in the ornament; 6, vibrato; 9 and A, the envelope slides down and up; B, the tempo | The number and its parameter, in hexadecimal |

**The sample tracks**, to the right of the AY ones (S1, S2…): the note
(`===` releases the note), the instrument (01-80), the volume (00-40) and
two effects, with the letter and the parameter of MOD, S3M and XM.

- **Notes** are written with two rows of the keyboard: `Z S X D C V G B H N
  J M` is one octave (the keys of the row above act as black keys) and
  `Q 2 W 3 E R 5 T 6 Y 7 U`, the next. They sound as you write them. `1` or
  `A` put the rest.
- **The octave** of what you write is on the bar, and changes with `*` and
  `/` on the numeric keypad. The **step** is how far the cursor goes down
  after each note (0: it does not move).
- **Selecting:** with Shift and the arrows, or with Shift and a click. What
  is selected can be copied, cut, pasted and transposed (Ctrl+↑ and Ctrl+↓,
  a semitone; with Shift, an octave). With nothing selected, the track is
  transposed.
- **Del** clears, **Insert** inserts a row and **Backspace** removes it.
- **Muting a track:** a click on its name, in the header; with the right
  button, it is left alone ([Seeing what plays](#seeing-what-plays)).
- **Undo and redo** have no practical limit.

### Seeing what plays

Since 1.4.0:

- **The meter of each track.** Under the name of each AY channel and each
  sample track there is a bar that shows what plays on it: on an AY channel,
  its volume; if it uses the envelope, full and in another colour, because
  the envelope carries the volume; on a sample track, the volume of what it
  plays. It falls little by little, so that it can be seen, and it also
  moves with the note that sounds as you write it. A muted track shows
  nothing.
- **Soloing a track.** A click with the right button on its name mutes all
  the others; another one on the same track brings them back. From the
  keyboard, with the cursor's track: **F9** mutes it (or brings it back) and
  **Shift+F9** leaves it alone. *Play > Unmute all* removes every mute.
- **The time.** The status bar says, when stopped, how long the song lasts
  ("lasts 1:45") and, while it plays, where it is and how long it lasts
  ("0:23 of 1:45"). It is measured by playing it inside with the same
  player, so it counts the tempo changes; it is one pass, up to where the
  song starts again.
- **The output level.** To the left of that, two bars: the left and the
  right of what comes out. If they turn **red**, the mix is clipping (the
  two AYs and twelve sample tracks together can go too far): lower the
  volume of some track.

### Writing faster

These aids are in the **Edit** menu (since 1.4.0). They act on the
selection or, with nothing selected, on the whole track the cursor is in,
and they are undone like everything else.

| Option | What it does |
|---|---|
| **Interpolate** (Ctrl+I) | Fills the cursor's column between the value of the first selected row and that of the last, in a straight line: the volume, the envelope period, the noise or an effect's parameter (the rows in between take the effect of the first). It needs three rows or more, and a value in that column in both end rows |
| **Expand to double** | Spreads the rows twice as far apart, from the first selected one to the end of the pattern: what was on consecutive rows ends up on every other row. What no longer fits is lost |
| **Shrink to half** | Keeps one row in two of the selection (the first, the third…) and puts them together; the others are lost |
| **Swap with the track on the left** or **on the right** | Exchanges the rows with those of the next track of its own kind: a channel of an AY with another of the same AY, or a sample track with another. The cursor goes with them |
| **Change one instrument for another…** | In the notes of the selection, of the cursor's track or of the whole song. With the cursor on an AY, that AY's instruments; on a sample track, the sample instruments |
| **Recalculate the envelope** | Sets again the envelope period of the notes that have one, with the ratio in the bar: after transposing, for example |

When an AY note that has an envelope is moved (by expanding, shrinking or
swapping), the envelope period of its row goes with it.

**The automatic envelope.** In a bass made with the AY's envelope, the
envelope period has to follow the note. With **Auto env.** ticked in the
bar it comes by itself: when you write a note in a cell that already has
the envelope shape (1-E), or set the shape on a row that already has a
note, the period of that row becomes the tone period of the note, times the
ratio next to it and divided by 16. With **1 : 1**, the envelope sounds at
the pitch of the note in the sawtooth shapes (8 and C) and an octave below
in the triangle ones (A and E); **1 : 2** raises it an octave and **2 : 1**
lowers it. Transposing does not change the period: that is what
*Recalculate the envelope* is for.

**The neighbouring rows and the highlight.** Above the first row you see,
dimmed, the last rows of the previous position, and below the last one, the
first rows of the next. They are only to be seen: to change them, go to
their position. *View > Highlight every* chooses how often a row is
highlighted (2, 3, 4, 6 or 8; 4 by default): the program remembers it, not
the song.

### The song and the positions

In the **Song** panel:

| Field | What it is |
|---|---|
| Title, Author | They go in the file |
| Speed | The steps per row, 1 to 255: more is slower (the "tempo" of Vortex Tracker). To start with, 3 |
| Tempo | The steps per second, 32 to 255: 125 is 50, as in a PT3 (which has no other) |
| (below) | What the two give in **beats per minute** (since 1.4.0): at 125 and 3, with 4 rows per beat, 250. The rows of a beat are those of *View > Highlight every* |
| AY | The AY chips the song uses: none, one or both (a TurboSound: six voices) |
| Sample tracks | 0 to 12. With them, the song can only be saved as `.zxm` |
| AY 1 / AY 2 | With two AY chips: the AY whose table and version are shown, and whose instruments and ornaments are edited |
| Table, Version | The note table and the version of Pro Tracker 3 (Vortex Tracker uses table 2 and 3.6) |

In the **Positions** panel, the order list and, below it:

| Button or field | What it does |
|---|---|
| **+** | Adds a position after this one, with the same patterns |
| **-** | Removes the position |
| **▲**, **▼** | Move the position up and down one place (since 1.4.0). The loop mark goes with its position |
| **Copy** | Makes a copy of the pattern of the cursor's track in a free pattern, and puts it in this position: to vary a passage without touching the original |
| **L** | The song goes back to this position at the end |
| **New** | Adds an empty position after this one, with the same rows: each AY, with a free pattern; the sample tracks, with no pattern until you write on them. To start another part of the song (since 1.4.0) |
| **Copy all** | Like **Copy**, but with the patterns of all the tracks at once: to vary a whole part without touching the original (since 1.4.0) |
| Pattern | The pattern of the cursor's track in this position (`--`, none) |
| Rows | The rows of the position, 1 to 256 |

There is room for 256 positions, 85 patterns per AY and 256 for the sample tracks.

## AY instruments and ornaments

An **AY instrument** says how a note sounds step by step (each step, 1/50 of
a second): up to 64 lines, with the **loop**, the line it goes back to at
the end. There are 31, 1 to V.

![AY instruments: the list, the steps of an instrument, what a note sounds like and the piano](../../images/sdk-tracker-ins-en.png)

| Column | What it is |
|---|---|
| T, N, E | Whether the tone, the noise and the envelope sound in that step (space or a click toggles them) |
| Tone | The tone offset (`^` accumulates it from step to step) |
| N/E | That of the noise or, with no noise, that of the envelope |
| Vol | The volume (`+` or `-` slide it); it is painted by dragging the mouse along its bar |

- **Template…** starts from a ready-made instrument: flat note, attack and
  decay, pluck, kick or snare. It can be undone.
- Below the lines, a graph of how a note sounds, and a **piano** to hear it
  (with the keyboard too).
- **Insert** and **Del** add and remove lines.

An **ornament** is what is added to the note in each step, in semitones
(`+` or `-` change the sign): an arpeggio, a trill. There are 16, up to 64
lines each, with their loop. On its tab it sounds with the instrument chosen
on the bar.

### The list: copying, saving and bringing from another song

On the left of both tabs (since 1.4.0) are all the AY instruments, 1 to V,
or all the ornaments, 0 to F: its number, a drawing (the volume of each step
of an instrument: green with tone, orange with noise only and blue with the
envelope; the semitones of an ornament; a line marks the loop), what it has
and in how many notes of the song it is used. The empty ones are grey. A
click chooses one, like the number above or the one on the bar. With two
AYs, they are those of the AY chosen in the **Song** panel.

| Button | What it does |
|---|---|
| **Copy** | Puts the chosen one on the clipboard, as text |
| **Paste** | Puts what was copied into the chosen slot: another number, the other AY, another song or another tracker window |
| **Clear** | Leaves it empty |
| **Save…** | Saves it to a file: `.zxi` for an instrument and `.zxo` for an ornament |
| **Load…** | Puts the one in a file into the chosen slot |
| **From another song…** | Opens a `.zxm` or a PT3, shows its instruments (or its ornaments) and brings the ones you tick to the empty slots, in order; it says where each one went and, if they do not all fit, how many were left out |

Everything can be undone. The files are text, with the same columns as the
tab, and they are the same thing that goes to the clipboard:

```
[zxv-ay-instrument]
loop 4
Tne +000. +00. F.
TNe +001^ -02. E-
```

The loop and, for each step: `T`, `N` and `E` in upper case if the tone,
the noise and the envelope sound; the offset of the tone and that of the
noise (or the envelope), in hexadecimal and with `^` if they accumulate; and
the volume, with `+` or `-` if it slides. An ornament (`[zxv-ay-ornament]`)
has the loop and its semitones, in decimal: `0 4 7`.

Neither the PT3 nor the `.zxm` keeps a name for each AY instrument: that is
why the list has no names. The name of a saved instrument is that of its
file.

## Samples and their instruments

Sample tracks play recorded sounds. Two things are needed: the **sample**
(the recording) and a **sample instrument** that says which sample sounds
with each note.

**The Samples tab:**

- **Import WAV…** brings in a sample from a WAV (8 or 16 bits, mono or
  stereo, with its loop if it has one), tuned so that a C-4 sounds at the
  pitch of the recording, and makes an instrument that plays it on every
  note. If the song had no sample tracks, it adds one.
- You see the wave, and the loop is set with the mouse. Dragging with the
  right button selects a part, to edit it (below).
- A bar tells how much the samples take of the **96 KB** of sound memory. If
  one does not fit, on import it is turned into ADPCM and, if need be,
  halved.

| Field or button | What it is |
|---|---|
| Format | 8 bits (it sounds as recorded) or ADPCM (takes a little over half) |
| Rel. note | The semitones added to every note |
| Fine-tune | In 1/128 of a semitone |
| Volume | 0 to 64 |
| Pan | Its pan (0 left, 128 centre, 255 right); unticked, the track's |
| Loop from | It repeats while the note sounds, from that sample to the end |
| **Halve** | Half the samples: it takes half and sounds at the same pitch, with less treble |
| **Remove** | Removes the sample; the notes of the instruments that had it are left without one |

**Editing a sample** (since 1.4.0). These buttons act on the part selected
on the wave (drag with the right button; a right click removes it) or,
without one, on the whole sample. Everything can be undone.

| Button | What it does |
|---|---|
| **Trim** | Keeps the selected part |
| **Delete** | Removes the selected part |
| **Strip silence** | Removes the silence at the start and at the end of the sample; if it has a loop, only what comes before the loop |
| **Normalize** | Raises the volume to the top without clipping |
| **Fade in**, **Fade out** | From nothing to its volume, or from its volume to nothing, in a straight line |
| **Reverse** | Turns it backwards. If the part touches what repeats, the loop is removed |
| **Generate a wave…** | A new sample without a WAV: one cycle of sine, sawtooth, triangle or square (32 samples, or as many as you say), looped and tuned so that a C-4 sounds at its pitch; or noise. It makes an instrument that plays it, as when importing |
| **Export WAV…** | Saves the sample to a 16-bit WAV, with its loop inside: to edit it in another program and import it again |

- **The loop goes with the sample.** When trimming or deleting, it stays on
  the same sound; if it started before what is left, everything repeats, and
  if it started after, it is removed.
- **Normalizing does not recover quality.** An 8-bit sample that came in
  quiet already has little detail, and raising it raises its noise too:
  better to import it from a WAV that already reaches the top.
- **A sample in ADPCM** is encoded again after each edit.
- The wave is shown whole, across the width: in a long sample each pixel is
  several samples, so the part is approximate.

**The Sample instruments tab**, as in FastTracker 2. There are up to 128,
and their number is the one in the instrument column of the pattern:

- **The note map:** which sample sounds with each of the 96 notes. You
  choose the sample and paint with the mouse over the notes; **On every
  note** puts it on all 96.
- **The volume and pan envelopes:** up to 12 points. A click adds a point,
  dragging moves it and the right button removes it. Each has **On**,
  **Sustain at point** (while the note is not released, it stops there) and
  **Loop from point** (on reaching the second, it goes back to the first).
- **Fadeout:** how much the volume drops in each step once the note is
  released (0, it does not drop; 4095, it goes silent at once).
- Automatic **Vibrato**: the wave (sine, saw or square), the sweep (the
  steps it takes to reach its depth), the depth and the rate.
- **New**, **Copy** and **Remove**, for the list of instruments.

## AYFX effects

The **AYFX effects** tab edits a bank of sound effects (`.afb`), apart from
the song: it has its own **New**, **Open…**, **Save** and **Save as…**
buttons. On the left, the effects of the bank, with their number (the one
`SFX n` uses); a double-click changes the name.

Each effect is a list of frames, one for each 1/50 of a second:

| Column | What it is |
|---|---|
| T, N | Whether the tone and the noise sound (space or a click) |
| Tone | The tone period |
| Ns | The noise period |
| Vol | The volume; it is painted by dragging the mouse |

- **Play (Enter)** makes it sound.
- **Insert** and **Del** add and remove frames.
- The buttons below the list make a new effect or a **copy**, **remove** it
  and move it **up** or **down** one place (its number changes).
- **Import .afx…** and **Export .afx…**, for single effects.

In BASIC, `LOAD "effects" SFX` loads the bank and `SFX 0` plays the first.

## Opening songs from other programs

*File > Open* (or dragging the file onto the window) opens, besides `.zxm`
files:

- **PT3**, from Vortex Tracker and Pro Tracker 3, and TurboSound ones: read
  and saved again they sound the same. If something could not be carried
  over (two effects in the same row, for example), it says so on opening.
- **MOD, S3M and XM**, converted (as `zxv-music` does). For one with more
  than 12 channels with notes, it asks which ones to keep, with those that
  play the most notes already ticked.
- **MIDI** (`.mid`), with a dialog: one row per channel, with its notes and
  how many it plays at once, where you choose:
    - what it sounds with: the AY voices, or the sample tracks with a WAV,
      with a wave (sine, saw or triangle) or with the sound of its program
      in a SoundFont;
    - how many voices it has (or none), its AY instrument (by the family of
      its program, or a template), whether it goes an octave up or down and
      whether it is the drums;
    - and, for the whole song, the drum kit (a WAV for the kick, the toms,
      the snare, the hi-hats and the cymbals, or whatever is missing, from
      the SoundFont), the SoundFont, the grid, whether it goes at the tempo
      of a PT3 and how much sound memory is left for `SAMPLE`.

  The dialog tells what comes out (the voices and tracks it uses, how much
  the samples take, the notes that do not fit, the speed and the tempo) and
  **Listen** plays it before converting. What you choose is saved next to
  the MIDI file, in `song.mid.json`: next time it starts with that, and
  `zxv-music` uses it too.

What is converted has to be saved as `.zxm`.

## Saving and exporting

- **Save** keeps the song in its format: a PT3 stays a PT3 while it only
  uses the AY chips and fits (85 patterns, the tempo of 50 steps per
  second); if it no longer fits, it offers to save it as `.zxm`.
- **Save as…** lets you choose between `.zxm` and PT3.
- **Export as WAV…** records the song once, as it sounds.
- The status bar tells how much the song takes in its format.

## The menus

**File**

| Option | Key | What it does |
|---|---|---|
| New | Ctrl+N | Starts an empty song |
| Open... | Ctrl+O | Opens a song (`.zxm`, PT3, MOD, S3M, XM or MIDI) |
| Open recent | | The last ones you opened |
| Save, Save as... | Ctrl+S, Ctrl+Shift+S | [Saving and exporting](#saving-and-exporting) |
| Export as WAV... | | Records the song to a WAV |
| Quit | Ctrl+Q (on Linux) | Closes the program; if there are unsaved changes, it asks |

**Edit** (in the patterns)

| Option | Key | What it does |
|---|---|---|
| Undo, Redo | Ctrl+Z, Ctrl+Y (or Ctrl+Shift+Z) | |
| Cut, Copy, Paste | Ctrl+X, Ctrl+C, Ctrl+V | What is selected |
| Select all | Ctrl+A | |
| Up a semitone, Down a semitone | Ctrl+↑, Ctrl+↓ | Transposes what is selected, or the track |
| Up an octave, Down an octave | Ctrl+Shift+↑, Ctrl+Shift+↓ | |
| Insert a row | Insert | |
| Remove the row | Backspace | |
| Interpolate | Ctrl+I | [Writing faster](#writing-faster) |
| Expand to double, Shrink to half | | |
| Swap with the track on the left, on the right | | |
| Change one instrument for another... | | |
| Recalculate the envelope | | |

**Play**

| Option | Key | What it does |
|---|---|---|
| The song | F5 | From the start |
| The position | F6 | Only the cursor's position, over and over |
| From the cursor | F7 | |
| Stop | F8 (or Esc) | |
| Follow what plays | Scroll Lock | The cursor goes with what is playing |
| Mute the cursor's track | F9 | [Seeing what plays](#seeing-what-plays) |
| Solo the cursor's track | Shift+F9 | |
| Unmute all | | |
| Higher octave, Lower octave | `*` and `/` on the numeric keypad | That of the notes you write |

**View > Theme:** dark or light; it remembers it. **View > Highlight
every:** how often a row is highlighted in the patterns (2, 3, 4, 6 or 8).

**Help > Keys** (F1) shows a summary of the keys, and **About zxv-tracker**,
the version.

## The bar

| Field | What it is |
|---|---|
| Octave | That of the notes you write, 1 to 8 |
| Step | The rows the cursor goes down as you write, 0 to 16 |
| AY instr. | The instrument of the notes you write on the AY chips (and the one edited on its tab) |
| Ornament | The ornament being edited, and the one heard on its tab |
| Sample instr. | The instrument of the notes you write on the sample tracks |
| Auto env. and its two numbers | The automatic envelope and its ratio ([Writing faster](#writing-faster)) |

## All the keys

In the patterns:

| Keys | What they do |
|---|---|
| Z S X D C V G B H N J M · Q 2 W 3 E R 5 T 6 Y 7 U | The notes, in the note column: two octaves from the chosen one |
| 1 or A | The rest (`R--` on the AY chips; `===`, release the note, on the sample tracks) |
| 0-9 and A-F | The rest of the columns, in hexadecimal (the AY instrument, 1 to 9 and A to V); the effect of a sample track, with its letter |
| \* and / on the numeric keypad | One octave higher or lower |
| Arrows, PgUp, PgDn, Home and End | Moving |
| Tab, Shift+Tab | To the next track or the previous one |
| Shift and the arrows | Selecting |
| Ctrl+C, Ctrl+X, Ctrl+V, Ctrl+A | Copy, cut, paste and select all |
| Ctrl+↑ and Ctrl+↓ (with Shift, an octave) | Transpose what is selected, or the track |
| Del · Insert · Backspace | Clear · insert a row · remove it |
| F5 · F6 · F7 · F8 or Esc | Play the song · the position · from the cursor · stop |
| Scroll Lock | Follow what plays |
| F9 · Shift+F9 | Mute the cursor's track · leave it alone |
| Ctrl+Z · Ctrl+Y | Undo · redo |
| Ctrl+I | Interpolate |
| F1 | The summary of the keys |
| Ctrl+N, Ctrl+O, Ctrl+S, Ctrl+Shift+S | New, open, save and save as |

In the AY instruments, the ornaments and the effects:

| Keys | What they do |
|---|---|
| Arrows, PgUp, PgDn, Home and End | Moving |
| Space (or a click) | Toggles the T, N and E switches |
| Insert, Del | Insert and remove a line |
| The piano keys | Play the instrument or the ornament |
| Enter | Plays the effect |

With the mouse: a click on a track's name mutes it and a right click
leaves it alone; the volume is painted by dragging along its bar; in the
envelopes of the sample instruments, a click adds a point, dragging moves it
and the right button removes it.

## From the command line

```
zxv-tracker [FILE.zxm | .pt3 | .mod | .s3m | .xm | .mid | .afb]
zxv-tracker --wav OUTPUT.wav FILE
```

| Option | Effect |
|---|---|
| `--wav OUTPUT.wav` | Plays the song once to a WAV, with no window, and exits |
| `--channels LIST` | For a MOD, S3M or XM with more than 12 channels, the ones to keep (`1,2,5-9`, from 1, up to 12), without asking |
| `--lang es\|en` | The language (by default, the system's) |
| `--screenshot CAPTURE.png [--tab N]` | For scripts and tests: opens, saves the window (with tab N, 0 to 5) and exits |

A MIDI file, with nobody in front (with `--wav` or `--screenshot`), is
converted without asking, with its `.json` or the defaults.
