# Native PC port

Builds the game as a normal 32-bit program instead of a GBA ROM. The game code
in `src/` is compiled as it is; this folder replaces the GBA hardware.

## Building

| Command | Output | Needs |
| --- | --- | --- |
| `make pc` | `pokeemerald.exe` for Windows | `gcc-mingw-w64-i686` (Ubuntu or WSL) |
| `make pc-headless` | `build/pokeemerald-headless`, a windowless Linux build for tests | `gcc-multilib` |

Both also need the normal pokeemerald requirements: `build-essential`,
`libpng-dev`, `python3` and an ARM assembler (`binutils-arm-none-eabi`).
Add `-j4` to build faster. `make` and `make compare` still build the GBA ROM.

## Changing the game

Edit `src/`, `data/` and `graphics/` as for the GBA. Use `#ifdef PC_PORT` for
anything that should differ on PC.

- The build must stay 32-bit, because the game stores pointers in 32-bit fields.
- `align_structs.py` gives structs the same layout as on the GBA, so save files
  keep the GBA format.
- A loop that waits for an interrupt must call `PcRunFrame()`, or it never ends.

## Wide map view

The picture is at least 480x320, twice the GBA's size each way, and grows to
match the shape of the window. `frame_size.h` picks the largest whole number of
window pixels per frame pixel that keeps this minimum. For example, 1280x720 and
1920x1080 both give a 640x360 frame, enlarged 2 and 3 times.

While the player walks around, the map is drawn at its original size and fills
the frame. Text and menus on the map have the same scale: `FindPanels` in
`gba_ppu.c` finds each box and moves it to the edge of the frame it belongs to, or
keeps it with the message box if there is one. F8, or a window under 960x640,
doubles them instead. Weather, the darkness of caves and battle transitions are
stretched to cover the frame.
Battles and full-screen pages are centered at about two thirds of the largest size
that fits, using their own frame size (`smallPage` in `frame_size.h`).
`FillAroundPage` in `gba_ppu.c` continues the page's background around them. It
takes the colors at the edges of the rearmost layer, and repeats patterns. F8, or
a small window, makes pages large with black borders. The intro, title screen and
credits are always large; `PcSetMovie` marks them.

F7 switches the wide view off and on.

The game's own logic still works on the original 240x160 area, which sits in the
middle of the frame.

- `field_view.c` finds the map tiles outside that area, including those of
  neighboring maps. People in a neighboring map appear once the player enters it.
- Sprites that belong to the map must be made with `CreateWorldSprite`, or have
  `coordOffsetEnabled` set. Weather uses `SetWeatherSprite`.
  Others are treated as interface and doubled.
- `VIEW_EXTRA_X` and `VIEW_EXTRA_Y` hold how much extra map is shown past each edge
  of the original area. They change with the frame size.
- There are only 16 object slots, so in crowded places the people farthest away
  may appear late.

## Resolution setting

RESOLUTION in the option menu sets the size of the window. `resolutions.c` has the
list; sizes larger than the monitor are left out. A size that leaves no room for
the title bar, such as the monitor's own, gets a window without a border. The
choice is kept in `pokeemerald.ini`, not in the save file, so saves still work on a
GBA.

## Files

| File | Purpose |
| --- | --- |
| `gba_memory.c` | Memory areas, DMA, interrupts and the frame loop |
| `gba_ppu.c` | Draws the picture line by line |
| `field_view.c` | Finds the map tiles for the wide map view |
| `resolutions.c`, `frame_size.h` | The list of window sizes, and the frame size for each |
| `gba_audio.c`, `m4a_engine.c` | Tone channels, and the music mixer rewritten in C |
| `gba_bios.c` | BIOS functions, start-up and soft reset |
| `gba_faults.c` | Lets harmless NULL reads and divisions by zero continue, as on a GBA |
| `game_devices.c` | Save file and clock. There is no link cable or wireless support |
| `host_win32.c` | Window, keyboard, gamepad and sound on Windows |
| `host_headless.c` | Test backend; its commands are listed at the top of the file |
| `convert_asm.py`, `align_structs.py` | Build steps that adapt ARM assembly data and structs |

## Controls

X = A, Z = B, Enter = Start, Backspace or right Shift = Select, arrows or
WASD = D-pad, Q = L, E = R. Hold Tab to fast-forward, M mutes, F1-F6 set the
window size, F7 toggles the wide map view, F8 changes the size of text and menus, F11 or Alt+Enter toggles fullscreen. Xbox-style gamepads work.
`pokeemerald.ini`, created beside the exe, changes the keys.
