# Native PC port

The game is a normal 32-bit program. The code in `src/` still draws, plays sound and
saves through the GBA's memory and registers, and this folder stands in for that
hardware. [How the port works](../../HOW_IT_WORKS.md) explains the whole design. These
are the notes for changing the code.

## Building

| Command | Output | Needs |
| --- | --- | --- |
| `make` | `pokeemerald.exe` for Windows | `gcc-mingw-w64-i686` (Ubuntu or WSL) |
| `make headless` | `build/pokeemerald-headless`, a windowless Linux build for tests | `gcc-multilib` |

Both also need `build-essential`, `libpng-dev` and `python3`. Add `-j4` to build
faster. `make clean` removes everything that was built.

## Changing the game

Edit `src/`, `data/` and `graphics/` directly.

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
doubles them instead. Weather, the darkness of caves and battle transitions are stretched to cover the frame. Battles and
full-screen menus are doubled and centered, with black borders on wide windows.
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

## Start menu

`ShowStartMenu` opens the start menu while the player can walk around. Everywhere
else, such as in battles, cutscenes and other menus, `src/pause_menu.c` opens the
same menu and pauses the game:

- `PcSaveState` copies all of the game's memory, the menu and its pages then run as
  usual, and `PcRestoreState` puts the memory back. Nothing in the game has to know
  about it.
- So only the options outlast a pause. **A new option that is kept in game memory
  must be added to `struct Options` there**, or it is lost when it's changed during a
  battle. Settings in `pokeemerald.ini` need nothing.
- The bag and party can't change anything during a pause, and SAVE is gray. A page
  can check `PauseMenu_IsOpen()`.
- A screen that uses the Start Button must read it with `IsStartButtonPressed()`.
  The menu key (Esc) opens the menu there.
- It can't open before the player is in the game, such as on the title screen.

## Autosave

`src/autosave.c` decides when to autosave, and shows the sign. While the player stands
still on the map with nothing going on, it saves if the last save was a minute ago and
there was a battle or a change of map since, or if it was three minutes ago. It doesn't
save where the start menu has no SAVE, such as the Safari Zone.

- Autosaves go to `pokeemerald-autosave.sav` and never change `pokeemerald.sav`.
- The file is a full save file, holding what `pokeemerald.sav` would after a normal save.
  To restore it by hand, copy it over `pokeemerald.sav`.
- It also contains the save it was made after. If that is still the current one, the
  autosave is newer, and CONTINUE loads it. Left and right on CONTINUE switch to the
  manual save. See `LoadSaveOrAutosave` in `src/save.c`.
- If the player starts a new game or goes back to the manual save, the next autosave
  first renames the old one to `pokeemerald-autosave-previous.sav`.
- `Autosave=0` under `[Game]` in `pokeemerald.ini` turns it off (`PcSetAutosave`).
- `PcSetNotice` draws a picture over the finished frame. The sign uses it, so it needs no
  sprites or tiles from the map.

## Option menu

`src/option_menu.c` has a table of the options on each of its four pages. To add one, put
it in the table, `LoadValues` and `ApplyValue`. A page has room for six options.

Options that the GBA version didn't have are in `settings.c`, read with `PcGetSetting`,
and saved under `[Options]` in `pokeemerald.ini`. Music and sound effects are mixed
separately (`BUS_MUSIC` and `BUS_SOUND`), so that each can have its own volume.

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
| `settings.c` | The port's own settings, kept in `pokeemerald.ini` |
| `mouse.c` | Mouse pointer, clicks and wheel, for the menus in `src/` |
| `typing.c` | Typed text, for the screens that ask for a name |
| `host_win32.c` | Window, keyboard, mouse, gamepad and sound on Windows |
| `host_headless.c` | Test backend; its commands are listed at the top of the file |
| `convert_asm.py`, `align_structs.py` | Build steps that adapt ARM assembly data and structs |

## Mouse

Menus in `src/` find the item under the pointer with `PcMouseInWindow` or
`PcMouseInBox`, then pass it to `PcMouseSelect(item, current)` each frame, before
they read the buttons. It returns the item to select, and adds A to `gMain.newKeys` when that
item was clicked.

- Menus made with `menu.c` or `list_menu.c` already do this. Other screens need
  their own call.
- A click beside the items of an open menu does nothing. If no menu asked about
  the mouse, the click becomes the A Button, so text can be clicked through.
- The right button is B, and opens the start menu on the map. The wheel is up and
  down in menus.
- The selection follows the pointer only while the mouse was used more recently
  than the keys.
- `PcMouseAddButton` makes an area of the screen press a button, such as a scroll arrow.
- With PLAY WITH set to MOUSE, `src/click_to_move.c` finds a path to the place that was
  clicked, and presses the d-pad and the A Button for the player. It uses the game's own
  collision checks. Keys are ignored on the map and in menus that support the mouse, but
  still work elsewhere, so that no screen is a dead end.
- Not done yet: the easy chat, trade, Battle Factory, Battle Dome and Frontier Pass
  screens, the Game Corner, the wall clock and the berry minigames. A click is
  still A there.

## Typing

The naming screen (`src/naming_screen.c`) also takes typed text. A screen that does calls
`PcKeepTyping` each frame and reads `PcGetTypedChar`. Meanwhile the keys that type
text are not buttons, so X types an x. The arrows, the gamepad and the mouse
still work.

- The cursor moves to each typed key, and the page changes without its animation.
- Enter moves to OK, then confirms. If the arrows moved the cursor since the last typed key,
  Enter presses the key under it instead.
- Typing works with every setting of PLAY WITH, including MOUSE.
- Characters that aren't on the on-screen keyboard are ignored, because the game can't
  store most of them.
- The easy chat screens choose from lists of words and don't take typing.

## Controls

X = A, Z = B, Enter = Start, Backspace = Select, Shift = run, arrows or
WASD = D-pad, Q = L, E = R. Hold Tab to fast-forward, M mutes, F1-F6 set the
window size, F7 toggles the wide map view, F8 changes the size of text and menus, F11 or Alt+Enter toggles fullscreen.
Esc opens the start menu on every screen, and Enter does unless the screen uses Start. Xbox-style gamepads work, with X to run.
Mouse: left click selects, right click is B or opens the start menu, the wheel scrolls, and the
middle button is the same as Esc.
`pokeemerald.ini`, created beside the exe, changes the keys.

Running has its own key, `PcRunHeld()`, so B no longer runs. Text prints at the speed set in
the option menu, FAST by default, and holding A or B doesn't change it.
