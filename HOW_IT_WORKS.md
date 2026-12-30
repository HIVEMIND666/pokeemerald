# How the port works

This explains how a Game Boy Advance game became a Windows program: what had to be
replaced, how each part works, and how a frame gets from the game's code to your screen.

- [The idea](#the-idea)
- [What the GBA version relied on](#what-the-gba-version-relied-on)
- [Compiling GBA code for a PC](#compiling-gba-code-for-a-pc)
- [Memory](#memory)
- [One frame, start to finish](#one-frame-start-to-finish)
- [How the picture is drawn](#how-the-picture-is-drawn)
- [The wide map view](#the-wide-map-view)
- [Getting the picture into the window](#getting-the-picture-into-the-window)
- [Sound](#sound)
- [Input](#input)
- [Saving, the clock and random numbers](#saving-the-clock-and-random-numbers)
- [Surviving the original game's bugs](#surviving-the-original-games-bugs)
- [Soft reset](#soft-reset)
- [The start menu at any time](#the-start-menu-at-any-time)
- [Testing](#testing)
- [What doesn't work](#what-doesnt-work)

## The idea

There are two common ways to run a GBA game on a PC:

- **An emulator** imitates the GBA's processor and runs the original ROM one instruction
  at a time.
- **A rewrite** makes a new game that behaves like the old one.

This port does neither. [pret/pokeemerald](https://github.com/pret/pokeemerald) is a
decompilation: C source code that builds the original ROM. The port compiles that same C
code for a PC's processor instead, so the battle system, scripts, menus and maps are the
original game's logic running natively.

The catch is that a GBA game talks directly to hardware. There is no operating system to
ask for a window or a sound. To show a sprite, the game writes numbers to fixed memory
addresses, and the screen chip reads them. A PC has none of those chips, so the port
provides software versions of them, in [`platform/pc`](platform/pc).

```mermaid
flowchart TD
    game["The game<br/>src, data, graphics"]
    regs["Arrays that stand in for the<br/>GBA's memory and registers"]
    hw["Software versions of the GBA's chips<br/>gba_ppu.c, gba_audio.c, gba_memory.c"]
    host["Windows layer<br/>host_win32.c"]
    win["Window, speakers,<br/>keyboard, mouse, gamepad"]
    game -- "reads and writes" --> regs
    regs --> hw
    hw --> host
    host --> win
```

So the processor isn't emulated, but the picture and sound chips are imitated closely
enough that the game can't tell the difference.

## What the GBA version relied on

| On a GBA | In the port | File |
| --- | --- | --- |
| ARM processor | The C code is compiled for x86 | `Makefile` |
| Memory at fixed addresses | Ordinary arrays | `gba_memory.c` |
| DMA (fast memory copies) | A copy loop | `gba_memory.c` |
| Interrupts (the hardware calling the game) | Function calls at the right moments | `gba_memory.c` |
| Picture processor (PPU) | A software renderer | `gba_ppu.c` |
| Sound mixer, written in ARM assembly | Rewritten in C | `m4a_engine.c` |
| Four tone generators | Calculated in software | `gba_audio.c` |
| BIOS functions (decompression, square root, rotation) | Rewritten in C | `gba_bios.c` |
| Flash chip that holds the save | A file | `game_devices.c` |
| Battery-powered clock | The computer's clock | `game_devices.c` |
| Buttons | Keyboard, mouse and gamepad | `host_win32.c`, `bindings.c`, `mouse.c`, `typing.c` |
| Link cable and wireless adapter | Always reports that nothing is connected | `game_devices.c` |

## Compiling GBA code for a PC

### Why it's a 32-bit program

The GBA is a 32-bit machine, and the game depends on that. Scripts, maps and songs store
memory addresses in 4-byte fields, and some code keeps pointers in 32-bit integers. In a
64-bit program addresses take 8 bytes, and all of that would break. Windows still runs
32-bit programs, so the port is one. Both processors also store the lowest byte of a
number first, so the data files needed no byte swapping.

### C code

Each file in `src` goes through these steps:

1. The C preprocessor expands macros and includes.
2. `tools/preproc`, from the decompilation, converts text to the game's own character set
   and inserts graphics files.
3. [`align_structs.py`](platform/pc/align_structs.py) adjusts the memory layout of structs.
4. The compiler makes x86 code.

Step 3 matters because the original GBA compiler rounded the size of every struct up to a
multiple of 4 bytes, and PC compilers don't. Three one-byte values take 4 bytes on the
GBA but 3 on a PC. Without the fix, save files would have a different layout.

Some compiler options make other GBA habits safe. For example, `-funsigned-char` makes
plain `char` unsigned as on ARM, and `-fwrapv` makes integers wrap around when they
overflow, which the game relies on.

### Scripts, maps and music

Event scripts, battle scripts, map data and songs aren't C. They are assembly files, but
they contain only data and no ARM instructions.
[`convert_asm.py`](platform/pc/convert_asm.py) changes the spelling of a few directives,
such as `.word` to `.4byte`, so the PC assembler accepts them. The songs start as MIDI
files that the decompilation's `mid2agb` tool turns into this format.

The scripts then run in the game's own interpreters, exactly as before.

## Memory

On a GBA, video memory is always at address `0x06000000`, the color palettes are at
`0x05000000`, and the hardware registers start at `0x04000000`. A Windows program can't
count on having those addresses.

The game's code rarely writes these numbers itself. It uses names such as `VRAM` and
`REG_BG0CNT`, so the port redefines the names in `include/gba` to point to arrays:

```c
// GBA
#define REG_BASE 0x4000000

// PC port
extern unsigned char gPcIoRegs[];
#define REG_BASE ((unsigned int)gPcIoRegs)
```

Code such as `REG_BG0HOFS = 8` now writes to an array, and the renderer reads the array.

**DMA** is hardware that copies memory much faster than the processor can. The game uses it in two ways:

- An immediate copy, which the port does on the spot.
- A copy that repeats after every line of the picture, which creates effects such as wavy
  screens. The port remembers these and runs them after each line it draws.

## One frame, start to finish

The GBA draws 59.7275 frames per second, one line at a time from top to bottom. It has 160
visible lines, then a pause as long as 68 more, called the vertical blank (VBlank). Games
update video memory during that pause.

The game's main loop reads the buttons, runs the logic for one frame, and waits for
VBlank. On a GBA the wait is an empty loop that the hardware interrupts. In the port, the
wait calls `PcRunFrame()` in [`gba_memory.c`](platform/pc/gba_memory.c), which does
everything the hardware would have done in the meantime:

```mermaid
flowchart TD
    A["Game logic for one frame<br/>(input, scripts, battle, menus)"] --> B["Game waits for VBlank:<br/>PcRunFrame()"]
    B --> C["Draw the 160 lines, running the<br/>game's per-line effects after each one"]
    C --> D["Send the picture to the window"]
    D --> E["Sleep until the next frame is due"]
    E --> F["Read keyboard, mouse and gamepad"]
    F --> G["Call the game's VBlank handler: copy sprites,<br/>scrolling and graphics, mix the music"]
    G --> H["Turn the sound into 48 kHz stereo"]
    H --> A
```

A few loops in the game waited for VBlank in other ways, mostly while loading maps. They
would never end on a PC, because nothing interrupts them. Those places now call
`PcRunFrame()`, or `PcPollVBlank()`, which runs a frame after the game has checked many
times.

## How the picture is drawn

The renderer is [`gba_ppu.c`](platform/pc/gba_ppu.c). It runs entirely on the processor,
without the graphics card.

### What the game provides

The game never draws pixels to a screen. It describes the picture, and the chip assembles
it from these parts:

- **Tiles:** 8x8 pixel blocks. Most have 16 colors.
- **Palettes:** lists of colors. A tile's pixels are positions in a palette, so the game
  can fade the whole screen by changing only the palettes.
- **Backgrounds:** up to four layers, each a grid that says which tile goes where. A layer
  can scroll, and some can rotate and scale.
- **Sprites:** up to 128 movable pictures made of tiles, such as people and Pokémon.
- **Windows:** areas of the screen where chosen layers are hidden or shown.
- **Blending:** mixing two layers, or making a layer brighter or darker.

### Drawing a line

For each line, the renderer reads the registers and does what the chip would:

1. It draws each visible background. For every pixel it finds the tile in the grid, the
   pixel in the tile, and the color in the palette.
2. It draws the sprites, including flipped, rotated and scaled ones.
3. It works out which windows cover each pixel.
4. It picks the front two layers at each pixel by priority, and blends them if the game
   asked for that.
5. It converts the GBA's 15-bit color to the 24-bit color that Windows uses.

It works line by line because the game changes registers between lines. Scrolling every
line by a different amount makes a wave, and changing a window's edges on every line makes
a circle. Many battle transitions and move animations depend on this.

It supports the three tile-based video modes. The GBA's bitmap modes are left out, because
Emerald doesn't use them.

### Twice the resolution

The picture is at least 480x320, which is twice the GBA's size in each direction. In
battles and full-screen menus, every GBA pixel becomes a 2x2 block. Rotated and scaled
graphics are calculated at the finer resolution, so they look smoother than on a GBA.

## The wide map view

While you walk around, the port shows more of the map instead of larger pixels:

![The area a GBA shows, in the middle of the larger area that the port shows](platform/pc/images/wide-view.png)

The game itself still believes its screen is 240x160. Everything outside the white box is
added by the port.

### Finding the extra map

The game only keeps enough tiles in video memory for its own screen, so the rest can't
come from there. For every frame, [`field_view.c`](platform/pc/field_view.c) works out
which map block belongs at each position outside the original area:

- **On the current map,** it reads the map data directly.
- **Past the edge,** it follows the map's connections to the neighboring map, and to that
  map's neighbors for the corners.
- **Where there is no map,** it repeats the current map's border pattern, such as trees or
  water.

Neighboring maps can use graphics and colors that aren't loaded. The port unpacks those
graphics itself. For the colors, it compares the loaded palettes before and after the
current fade or weather effect, and applies the same change to the neighbor's palettes.
That way a storm or a fade to black covers the whole picture.

### Different scales in one picture

Parts of the picture need different treatment, so each has its own scale:

| Part | How it's drawn |
| --- | --- |
| Map, people and objects | At their original size, filling the frame |
| Text boxes and menus | At the map's scale, moved to the edge they belong to |
| Weather, darkness and battle transitions | Stretched to cover the frame |
| Battles and full-screen menus | Doubled and centered, with black borders on wide windows |

To place text and menus, the renderer looks at the interface's background layer and groups
the tiles that touch. Each group is one box. A box that touched the right edge of the GBA's
screen moves to the right edge of the frame, and so on. If there is a message box, the
other boxes stay together with it.

### Changes to the game

Some game code did need to know about the larger area:

- **Sprites** are marked as part of the map, the weather or the interface. Those on the map
  also keep their full position, because the GBA's sprite memory can only hold positions
  close to its own screen.
- **People** appear and disappear farther away. The game has just 16 slots for them, so the
  original area gets priority, and a few slots stay free for scripts.

## Getting the picture into the window

The size of the frame depends on the window. Each frame pixel covers a whole number of
window pixels, so the pixels stay square and sharp. The port uses the largest whole number
that still leaves a frame of at least 480x320:

| Window | Frame | Enlarged |
| --- | --- | --- |
| 960x640 | 480x320 | 2 times |
| 1280x720 | 640x360 | 2 times |
| 1920x1080 | 640x360 | 3 times |
| 2560x1440 | 640x360 | 4 times |
| 3440x1440 | 860x360 | 4 times |
| 3840x2160 | 640x360 | 6 times |

This is why 720p, 1080p, 1440p and 4K all show the same area, and an ultrawide window shows
more.

[`host_win32.c`](platform/pc/host_win32.c) shows the finished frame with `StretchDIBits`,
a basic Windows drawing function. The game runs in its own thread, separate from the
window, so moving or resizing the window doesn't pause it.

To keep the right speed, the game sleeps until the next frame is due. Fast-forward skips
that wait for three of every four frames, so it runs at up to four times the normal speed.

## Sound

Emerald has two kinds of sound, and the port combines them.

**Recorded sounds** cover most instruments, sound effects and Pokémon cries. The game's
sound engine plays songs by mixing these recordings, changing their speed to change the
pitch. On the GBA the mixer was written in ARM assembly for speed, which can't run on a PC.
[`m4a_engine.c`](platform/pc/m4a_engine.c) is the same mixer and song player in C. It
keeps the original's 8-bit arithmetic and rate of 13,379 samples per second, so it has the
same character as on a GBA.

**Tone channels** are the simple electronic sounds inherited from the original Game Boy:
two square waves, one short programmable wave and one noise generator. The game controls
them through registers. [`gba_audio.c`](platform/pc/gba_audio.c) reads those registers and
calculates the waves, at four times the output rate to reduce distortion.

Music and sound effects stay separate up to this point, so each has its own volume setting.

The same file then smooths the recorded part up to 48,000 samples per second, adds the
tones, clips the result as the GBA's hardware does, and sends it to Windows.

The sound card's clock never matches the game's timing exactly. The port aims to keep about
67 milliseconds of sound waiting. It makes each frame's sound up to 0.5% longer or shorter
to stay there, which prevents gaps without an audible change in pitch.

## Input

**Keyboard and gamepad:** before each frame, the port finds which actions the held keys
stand for, using the player's choices in [`bindings.c`](platform/pc/bindings.c). It writes
them to the register where the GBA's buttons would be, and the game reads it as usual.

The GBA has only ten buttons, so games gave some of them several jobs: B went back, ran and
did bike tricks, and Select did something else on every screen. The register has room to
spare, so the port adds three buttons to it, for running, sorting and showing more. Each
button now has one job.

**Mouse:** the GBA had nothing like it, so this part is new. The port converts the
pointer's position in the window to a position on the GBA's screen, taking moved menu boxes
into account. Each menu then checks which of its items is there and moves its cursor. A
click makes the menu see a press of the A Button in the same frame, so the game's own code
handles the choice. [`mouse.c`](platform/pc/mouse.c) has the shared part.

**Walking with the mouse:** if you choose to play with only the mouse, a click on the map
picks a tile. [`click_to_move.c`](src/click_to_move.c) searches for the shortest way there
with Dijkstra's algorithm, asking the game's own collision checks which steps are possible.
It then holds the d-pad in the right direction for each step, so the game sees ordinary
walking.

## Saving, the clock and random numbers

**Saves:** the GBA cartridge has a 128 KB flash chip, written in 4 KB sectors. The port
keeps a copy in memory and writes each change to `pokeemerald.sav` straight away. The
layout is the same as on the chip, so the file also works in GBA emulators. If you close
the window during a save, the program finishes the current write to the file first.

**Autosave:** the game also saves by itself to a second file, `pokeemerald-autosave.sav`,
and leaves your own save alone. CONTINUE loads whichever is newer.
[The developer notes](platform/pc/README.md#autosave) have the details.

**Clock:** berries, tides and daily events use your computer's local time.

**Random numbers:** when you start a new game, the GBA version takes your trainer ID and
the starting point for its random numbers from a fast hardware timer. The port uses the
computer's high-precision timer instead.

## Surviving the original game's bugs

The original has harmless mistakes, such as reading from address 0 when there is no object
to look at, or dividing by zero. A GBA shrugs these off. A PC stops the program.

Finding every one of them by hand isn't realistic, so
[`gba_faults.c`](platform/pc/gba_faults.c) handles them as they happen:

1. The processor reports the error, and Windows passes it to the port before closing the
   program.
2. **For a bad read or write near address 0,** the port points that one instruction at a
   block of zeros, lets it run, and puts everything back.
3. **For a call to a function at address 0,** it returns to the caller at once.
4. **For a division by zero,** it sets the result to 0 and skips the instruction.
5. The game carries on.

Any other error is a real crash. The port writes the details to `pokeemerald-crash.txt` and
shows a message.

## Soft reset

Pressing A, B, Start and Select together restarts the game. On a GBA, that clears the memory
and starts again. A PC program has no such reset, so the port saves a copy of the game's
starting values when it opens. On a reset it copies them back, clears everything else, and
jumps to the beginning. The window and sound keep running.

This is why the order of files in the `Makefile` matters. The game's variables must sit
between two markers, `data_start.c` and `data_end.c`, so the port knows what to reset.

## The start menu at any time

The start menu also opens in battles, cutscenes and other menus. The original game has no
way to stop in those places, so the port uses the same trick as the soft reset: all of the
game's variables sit between two markers. It copies everything between them, along with the
GBA's memory, runs the menu, and puts the copy back when the menu closes. The game carries
on from the exact same frame, with the same music and the same random numbers. Only changed
options are carried over. The code is in [`pause_menu.c`](src/pause_menu.c).

## Testing

`make headless` builds the same game for Linux without a window. It takes commands instead
of a player: hold these buttons for this many frames, click here, save a picture, show the
value of a variable. The commands are listed at the top of
[`host_headless.c`](platform/pc/host_headless.c).

This makes it possible to:

- play through the intro, battles and menus automatically and look at the pictures
- visit maps and play move animations one after another to find crashes
- run the same steps before and after a change and check that every picture is identical

The intro's picture and sound were also compared with the original game in the mGBA
emulator.

## What doesn't work

- **Link cable and wireless features:** trading, multiplayer battles, record mixing and the
  Union Room. The game's code for them is still there, but nothing carries the data between
  two computers.
- **A wider view in battles and full-screen menus.** They were designed for exactly 240x160
  pixels.
- **The mouse in some screens,** which are listed in the
  [developer notes](platform/pc/README.md#mouse).

## Kanto

The game is also growing a second region with FireRed's story. That is ordinary game code and data rather than part of
the port, and the rules for it are under "Kanto" in `platform/pc/README.md`.

## Where to go next

- [`README.md`](README.md) explains how to build and play the game.
- [`platform/pc/README.md`](platform/pc/README.md) has the rules to follow when you change
  the code, and a list of the port's files.
