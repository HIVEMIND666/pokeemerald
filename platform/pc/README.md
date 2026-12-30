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
- The land and sea beyond the maps is drawn in advance, one picture for each group of
  connected maps, so it stays the same whichever map the player is on.
  `tools/scenery/make_scenery.py` (needs numpy, scipy and Pillow) continues the terrain at
  the maps' edges and adds shores, tree lines and cliffs. Run it again after changing the
  edge of an outdoor map or connecting a new one; `--pictures FOLDER` shows the whole
  region. `src/scenery.c` looks the result up. Spots that need a hand go in `cerulean` and
  the like in that script. Places without scenery repeat their map's border.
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
- `START_BUTTON` is only for this menu. Screens must not use it for anything else.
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
- `PcSetNotice` draws a picture over the finished frame. The sign and the MENU button for the
  mouse use it, so they need no sprites or tiles from the map.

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
| `bindings.c` | What each key and button does, and how the player changes it |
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
- The left button is always A. Beside the items of an open menu, it chooses the item that is
  already selected. If no menu asked about the mouse, it is A from the next frame on.
- The other buttons do what `bindings.c` says. The wheel is up and down in menus.
- The selection follows the pointer only while the mouse was used more recently
  than the keys.
- `PcMouseAddButton` makes an area of the screen press a button, such as a scroll arrow.
- With PLAY WITH set to MOUSE, `src/click_to_move.c` finds a path to the place that was
  clicked, and presses the d-pad and the A Button for the player. It uses the game's own
  collision checks. Keys are ignored on the map and in menus that support the mouse, but
  still work elsewhere, so that no screen is a dead end. Cancel, Menu, Fast-forward and
  Mute always work.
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

Each key has one action, and **an action does the same on every screen**. Code in `src/`
reads actions as buttons. Before using a button for something new, check that it fits here:

| Action | Button | Keys | For |
| --- | --- | --- | --- |
| Confirm, Cancel | `A_BUTTON`, `B_BUTTON` | X or Enter, Z or Backspace | Choosing and going back |
| Menu | `START_BUTTON` | Esc | Only the start menu |
| Run | `RUN_BUTTON` | Shift | Running and Acro Bike tricks |
| Use item | `SELECT_BUTTON` | C | Only the registered item, on the map |
| Sort | `SORT_BUTTON` | R | Rearranging and sorting |
| More | `MORE_BUTTON` | F | Showing more, or jumping to OK or another part of the screen |
| Page left, right | `L_BUTTON`, `R_BUTTON` | Q, E | Changing pages, boxes and tabs |
| Fast-forward, Mute | none | Tab, M | Handled in `bindings.c` |

`RUN_BUTTON`, `SORT_BUTTON` and `MORE_BUTTON` aren't on a GBA. They use free bits of
`REG_KEYINPUT`.

- The defaults for the keyboard, gamepad and mouse are at the top of `bindings.c`. The
  player's choices are under `[Keyboard]`, `[Gamepad]` and `[Mouse]` in `pokeemerald.ini`.
  Keys that were changed under the older `[Keys]` are taken over once.
- `src/controls_menu.c` is the page for changing them (OPTION, CONTROLS, CHANGE KEYS). A new
  action needs a line there too.
- Never write the name of a key in text. `{A_BUTTON}`, `{SORT_BUTTON}` and so on draw a
  picture of the key that the player chose, on the device they used last.
  `DrawKeyNameOnTiles` in `src/key_hints.c` does this for labels that are part of a picture.
- Confirm, Cancel, Menu and the directions can't be left without a key.
- F1-F6 set the window size, F7 toggles the wide map view, F8 changes the size of text and
  menus, and F11 or Alt+Enter toggles fullscreen. These are fixed, in `host_win32.c`.
- The option BUTTON MODE is gone, because L and R always change pages. `optionsButtonMode`
  stays in the save file, unused.

Text prints at the speed set in
the option menu, FAST by default, and holding A or B doesn't change it.

## Kanto

FireRed's story is being added to this game, one place at a time. So far there are Vermilion City with
Lt. Surge, the Underground Path, Cerulean City with Misty, Bill's cottage, Mt. Moon, Routes 3 and 4,
Pewter City with the museum and Brock, the north of Route 2, and Diglett's Cave. The plan is to go back and
forth between the regions: Surge, Misty and Brock after Hoenn's 4th badge, then Erika, Koga, Sabrina and
Team Rocket after the 6th, and Blaine and Giovanni after the 8th. The end game comes after all 16.

- **Art.** Kanto's maps, people and buildings keep FireRed's art. Don't redraw them. The player, the
  menus, the Pokédex, the battle screens and everything else that belongs to the interface are Emerald's.
- **Importing.** `python3 tools/import_kanto/import_kanto.py PATH_TO_POKEFIRERED` converts layouts,
  tilesets, characters and trainers from a copy of [pokefirered](https://github.com/pret/pokefirered).
  List the maps in `maps.txt` and the trainers and their levels in `trainers.txt`. Running it again is
  safe, because `data/maps` isn't touched. `new_map.py` makes a map's `map.json` and `scripts.inc` once, and
  after that they are changed by hand to fit the story. Changes to a FireRed team go in `TEAM_CHANGES`
  in `trainers.py`, and changes to a FireRed map's tiles in `LAYOUT_CHANGES` in `import_kanto.py`.
- **Graphics ids.** There are only 256 ids for people on the map, and Emerald uses most of them. In Kanto,
  the ids that Kanto's maps don't need stand for FireRed's sprites instead. If something from
  Emerald has to appear there, such as the S.S. Anne, add it to `KEEP` in `objects.py`.
- **Pokémon.** FireRed's Pokémon live in Kanto and Emerald's in Hoenn. Species that neither
  game has in the wild can go on either side, in the grass or on a trainer's team. Legendary Pokémon are
  left out of this.
- **The ship.** The S.S. Anne docks in Slateport's harbor and sails to Vermilion from the
  fourth badge on. The S.S. Tidal and its destinations still wait for the Hall of Fame, after which the
  same attendant offers both. The dock is only closed while `VAR_SLATEPORT_HARBOR_STATE` is 1, when Team
  Aqua's stolen submarine is there.
- **What opens what.** Vermilion's Gym needs Cut, which only the Cutter in Rustboro gives. The Underground Path
  needs the Thunder Badge. The robbed house in Cerulean opens after helping Bill. The road west to
  Mt. Moon opens after beating the Rocket who robbed it, and Diglett's Cave opens on Vermilion's side after
  Brock, or on coming out of it. Saffron, Route 9, Route 12, Viridian Forest and the south of Route 2 are
  closed by people in the way, until those places are added. Fossils from Mt. Moon and Pewter's museum are
  revived at the Devon Corporation in Rustboro.
- **The Pokédex** gets its National Mode from the captain of the S.S. Anne on the first visit. Its area screen
  shows the region the player is in first, and A switches to the other one.
- **The region map.** The PokéNav, the wall maps, Fly and the Pokédex show Kanto in Kanto.
  `tools/import_kanto/region_map.py` makes Kanto's map from FireRed's, in the colors of Emerald's PokéNav, and
  `pokenav_labels.py` makes the "KANTO MAP" labels. The small city maps of the zoomed-in view
  come from `tools/scenery/city_maps.py`. Fly only goes to places in the same region.
- **Flags** for Kanto start at `KANTO_FLAGS_START` and are kept in `kantoFlags` in `SaveBlock1`, in space
  that was unused. Older saves still load, with all of these flags clear. Trainers from
  `TRAINER_KANTO_START` on keep their flags there too: use `TRAINER_FLAG(id)` and not
  `TRAINER_FLAGS_START + id`. A save made in Vermilion before its FireRed maps
  existed continues at the Pokémon Center there (`FLAG_KANTO_HAS_FIRERED_MAPS`).
- `IsPlayerInKanto()` goes by the map's region map section. In Kanto the trainer card shows Kanto's
  badges, battles have FireRed's music, and the region map is Kanto's.
