# Pokémon Emerald PC port

Pokémon Emerald as a native Windows program. It's compiled from the
[pret/pokeemerald](https://github.com/pret/pokeemerald) decompilation, with the
GBA's hardware rewritten for PC, so it doesn't use an emulator.

![Fortree City in the wide map view](platform/pc/screenshot.png)

## Features

- **Wide map view:** the map fills the window and shows much more than a GBA screen.
- **Resolution setting** on the in-game option page, up to the size of your monitor.
- **Mouse control** in most menus.
- **Running on its own key**, separate from the B Button.
- **Fast text** by default.
- **Keyboard and gamepad**, with keys you can change.
- **GBA-compatible saves:** the save file has the same format as on a GBA.

Link cable and wireless features, such as trading, don't work. Battles and
full-screen menus keep their original shape, with black bars on wide windows.

## Building

There is no download, so you need to build the game yourself. On Ubuntu, or Ubuntu in
[WSL](https://learn.microsoft.com/windows/wsl/install) on Windows:

```bash
sudo apt install build-essential git libpng-dev python3 binutils-arm-none-eabi gcc-mingw-w64-i686
git clone https://github.com/mdc1998/pokeemerald
cd pokeemerald
make pc -j4
```

This makes `pokeemerald.exe`, which runs on Windows without any other files. It
creates `pokeemerald.sav` (your save) and `pokeemerald.ini` (settings) beside itself.

## Controls

| Action | Keyboard | Xbox-style gamepad |
| --- | --- | --- |
| Move | Arrow keys or WASD | D-pad or left stick |
| A | X | A |
| B | Z | B |
| Run (needs the Running Shoes) | Shift | X |
| Start | Enter | Menu |
| Select | Backspace | View |
| L / R | Q / E | LB / RB |

| Key | What it does |
| --- | --- |
| Tab (hold) | Fast-forward |
| M | Mute |
| F1 to F6 | Window size |
| F7 | Wide map view on or off |
| F8 | Small or large text and menus on the map |
| F11 or Alt+Enter | Fullscreen |

With the mouse, left click chooses menu items, continues text and talks to the
person you're facing. Right click goes back, or opens the start menu on the map. The
wheel scrolls. To change the keys, edit `pokeemerald.ini`.

## Development

The port is in [platform/pc](platform/pc), and its [README](platform/pc/README.md)
explains how it works. Changes to the game itself are marked with `#ifdef PC_PORT`.

The original GBA ROM still builds, and `make compare` checks that it is identical to:

* [**pokeemerald.gba**](https://datomatic.no-intro.org/index.php?page=show_record&s=23&n=1961) `sha1: f3ae088181bf583e55daf962a92bb46f4f1d07b7`

See [INSTALL.md](INSTALL.md) for how to set that up.

## Credits

The decompilation is the work of [pret](https://pret.github.io/) and its contributors.
This is an unofficial fan project, not affiliated with Nintendo, Game Freak or The
Pokémon Company.
