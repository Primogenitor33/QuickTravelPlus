# Quick Travel+ without script files (prototype)

Quick Travel+ for Persona 3 FES as one plugin for [PS2-IRX-ME](https://github.com/Primogenitor33/ps2-irx-me): no custom `FIELD.BF` or
`LMAP.BF`, no FlowScript, no pnach. **Only the dorm has a menu so far**, and "Town Map" in it does nothing yet.
The full mod is on the `main` branch and the tag `v6.1`.

Quick Travel+ is by Primogenitor, RVRZERO, vim, Alexankitty, teolicht and Tekka. GPL-3.0.

## Who decides where you can go

The game does. The plugin reads the game's own script for each door on the way. A door that would just let you through is passed.
At the first one that has something to say, you are put at that door and the game runs its script there. If you answer yes and
get through, the trip goes on.

## Install

Next to the game, with PS2-IRX-ME set up:

| | |
|---|---|
| `irxme/p3fes/quicktravel.irx` | the plugin |
| `irxme/p3fes/quicktravel.toml` | its settings |
| `irxme/p3fes/p3toml.irx` | reads the settings. Without it or the settings file, the defaults are used |
| `DATA/FACILITY/` | the windows of the menu, loaded by `hostfs.irx` |

`plugins.txt`, in this order:

    hostfs.irx
    p3toml.irx
    quicktravel.irx

Remove `FIELD.BF` and `LMAP.BF` of the old version from `DATA/FIELD/SCRIPT`. `texture_override/` has optional sharper textures for PCSX2.

## Settings

    [menu]
    hide_unreachable = false

- `false`: every place of the zone you are in. If a door on the way is closed, you are taken to that door.
- `true`: only places you can get to right now. Doors that ask you something first count as open.

    [tutorial]
    shown = false

Quick Travel+ sets this to `true` once it has explained the buttons. The old version used a flag in the save for that. This one adds
nothing of its own to your save: the only flags it changes are those the game's doors change themselves.

## Build

With the PS2-IRX-ME toolchain, in its repository:

    ./irxme plugin PATH_TO/quicktravel --game p3fes --out OUT

| In `quicktravel/` | |
|---|---|
| `ee/places.hpp` | all places and texts. Translate or add places here |
| `ee/menu.cpp` | the menu, and what the doors say |
| `ee/script_file.hpp` | turns the texts into the game's format while compiling |
| `ee/routes_dorm.hpp` | the doors of the dorm. `tools/routes.cpp` makes it from the game's files |
| `ee/patches.cpp` | scrolling menus, Navi window, Square everywhere |
| `main.cpp` | reads the settings, puts it all into main RAM |
| `tests/script_file.cpp` | compares `script_file.hpp` with a file from AtlusScriptCompiler |

`#define QT_TEST` at the top of `main.cpp` and `ee/menu.cpp` adds a log and a jump to any room, for tests.
