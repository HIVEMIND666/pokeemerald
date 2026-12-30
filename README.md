# Pokémon Emerald PC port

Pokémon Emerald as a native Windows program. It's compiled from the
[pret/pokeemerald](https://github.com/pret/pokeemerald) decompilation, with the
GBA's hardware rewritten for PC, so it doesn't use an emulator.
[Read how it works](HOW_IT_WORKS.md).

![Fortree City in the wide map view](platform/pc/screenshot.png)

## Features

- **Wide map view:** the map fills the window and shows much more than a GBA screen.
- **More options in the game:** resolution, volume, controls, running, autosave and more.
- **Mouse control** in most menus. You can also play with only the mouse: click a place
  to walk there.
- **Consistent controls:** each key does the same thing on every screen.
- **Fast text** by default.
- **Keyboard and gamepad**, with keys you can change in the game.
- **GBA-compatible saves:** the save file has the same format as on a GBA.
- **Autosave:** the game also saves by itself, beside your own save. CONTINUE loads the
  newest, and left and right on it switch to your own.

Link cable and wireless features, such as trading, don't work. Battles and
full-screen menus keep their original shape, with black bars on wide windows.

## Building

There is no download, so you need to build the game yourself. On Ubuntu, or Ubuntu in
[WSL](https://learn.microsoft.com/windows/wsl/install) on Windows:

```bash
sudo apt install build-essential git libpng-dev python3 gcc-mingw-w64-i686
git clone https://github.com/HIVEMIND666/pokeemerald
cd pokeemerald
make -j4
```

This makes `pokeemerald.exe`, which runs on Windows without any other files. It
creates `pokeemerald.sav` (your save) and `pokeemerald.ini` (settings) beside itself.

## Controls

Each key does one thing, on every screen:

| Action | Keyboard | Xbox-style gamepad | What it does |
| --- | --- | --- | --- |
| Move | Arrow keys or WASD | D-pad or left stick | Moves you and the cursor |
| Confirm | X or Enter | A | Talks, chooses, continues text (the GBA's A) |
| Cancel | Z or Backspace | B | Goes back (the GBA's B) |
| Menu | Esc | Menu | Opens the start menu anywhere, and pauses |
| Run | Shift | X | Runs with the Running Shoes, and does Acro Bike tricks |
| Use item | C | Y | Uses the registered item |
| Sort | R | LT | Rearranges items and moves, searches the Pokédex |
| More | F | View | Shows more of a screen, or jumps to OK |
| Page left / right | Q / E | LB / RB | Changes the page, box or tab |
| Fast-forward (hold) | Tab | RT | Speeds up the game |
| Mute | M | | Turns the sound off and on |

To change them, open OPTION, go to the CONTROLS page and choose CHANGE KEYS. The hints on
the screen show the keys you chose. When you name something, letters type instead, Enter
confirms and Backspace deletes.

These keys are fixed:

| Key | What it does |
| --- | --- |
| F1 to F6 | Window size |
| F7 | Wide map view on or off |
| F8 | Small or large text and menus on the map |
| F11 or Alt+Enter | Fullscreen |

Mouse buttons are consistent too: left click is Confirm, right click is Cancel, and the
wheel moves through lists. Pressing the wheel is Menu, and the side buttons are Run and Use
item. All but the left click and the wheel's turning can be changed.

To play without the keyboard, set PLAY WITH to MOUSE on the CONTROLS page. A MENU button
appears in the corner of the map, and you walk by clicking:

| Mouse | What it does on the map |
| --- | --- |
| Click a place | Walk there |
| Click a person, sign, door or water | Walk there and use it |
| Click twice | Run there |
| Hold | Keep walking towards the pointer, which also pushes boulders |
| Click yourself | Confirm, such as to pick up a hidden item in front of you |

## Development

[How the port works](HOW_IT_WORKS.md) explains how the game was ported, including how
it draws, plays sound and saves without an emulator.

The port is in [platform/pc](platform/pc), and its [README](platform/pc/README.md) has
notes for changing the code. The game's own code is in `src`, `data` and `graphics`.

This project no longer builds a GBA ROM. For that, use
[pret/pokeemerald](https://github.com/pret/pokeemerald).

## Credits

The decompilation is the work of [pret](https://pret.github.io/) and its contributors.
This is an unofficial fan project, not affiliated with Nintendo, Game Freak or The
Pokémon Company.
