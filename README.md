# Quick Travel+ without script files (prototype)

Quick Travel+ for Persona 3 FES as one plugin for [PS2-IRX-ME](https://github.com/Primogenitor33/ps2-irx-me): no custom `FIELD.BF` or
`LMAP.BF`, no FlowScript, no pnach. **Square works in** the dorm, Gekkoukan High, Paulownia Mall, Iwatodai
Station, Port Island Station, Naganaki Shrine and the inn in Kyoto. Still missing: the rooms of a place you pick on the town map,
Tartarus, Yakushima, Moonlight Bridge and The Answer.
The full mod is on the `main` branch and the tag `v6.1`.

Quick Travel+ is by Primogenitor, RVRZERO, vim, Alexankitty, teolicht and Tekka. GPL-3.0.

## Who decides where you can go

The game does. The plugin reads the game's own script for each door on the way. A door that would just let you through is passed.
At the first one that has something to say, you are put at that door and the game runs its script there. If you answer yes and
get through, the trip goes on.

Rooms on the way count too. If something happens when you enter one, like an invitation to Tartarus in the lounge, you get off
there. After a few words the trip goes on. It ends if a real scene plays, if you leave for Tartarus, or if a new day begins.

Shops and the like are in the menu too, or under Start while it is open. You are put in front of the shop and the game's own script for
it runs, as if you had pressed X there. Nothing of the shops is in the plugin.

"Town Map" in the menu, or Select while it is open, works the same way: to the exit of the area, then to the game's own map.

## Install

Next to the game, with PS2-IRX-ME set up:

| | |
|---|---|
| `irxme/p3fes/quicktravel.irx` | the plugin |
| `irxme/p3fes/modsettings.irx` | keeps the settings: [Mod Settings](https://github.com/Primogenitor33/p3-mod-settings-lib), with hidden settings (`6b3f1c9` or later) |
| `irxme/p3fes/p3toml.irx` | needed by Mod Settings, 1.1 or later |
| `DATA/FACILITY/` | the windows of the menu, loaded by `hostfs.irx` |

`plugins.txt`, in this order:

    hostfs.irx
    p3toml.irx
    modsettings.irx
    quicktravel.irx

Remove `FIELD.BF` and `LMAP.BF` of the old version from `DATA/FIELD/SCRIPT`. `texture_override/` has optional sharper textures for PCSX2.

## Settings

In the game: **Config** in the camp menu or the main menu, then **R1**, then Quick Travel+. They are kept for each playthrough.

**Hide Unreachable Places**

- Off: every place of the zone you are in. If a door on the way is closed, you are taken to that door.
- On: only places you can get to right now. Doors that ask you something first count as open.
  Shops that are closed, full or sold out are hidden too. The plugin reads that from the game's own scripts.
  The school shop, Octopia and Rafflesia stay listed until you are in their room.

The buttons are explained once in each playthrough, when you first open the menu. Mod Settings remembers that, too.

The old version used a flag in the save for the explanation. This one adds nothing of its own to your save: the only flags it changes
are those the game's doors change themselves.

## Build

With the PS2-IRX-ME toolchain, in its repository:

    ./irxme plugin PATH_TO/quicktravel --game p3fes --out OUT

| In `quicktravel/` | |
|---|---|
| `ee/places.hpp` | all places and texts. Translate or add places here |
| `ee/menu.cpp` | the menu, and what the doors say |
| `ee/script_file.hpp` | turns the texts into the game's format while compiling |
| `ee/routes_*.hpp` | the doors of each area. `tools/routes.cpp` makes them from the game's files |
| `ee/patches.cpp` | scrolling menus, Square everywhere |
| `ee/p3settings.hpp` | from Mod Settings, unchanged |
| `main.cpp` | puts it all into main RAM |
| `tests/script_file.cpp` | compares `script_file.hpp` with a file from AtlusScriptCompiler |

`#define QT_TEST` at the top of `main.cpp` and `ee/menu.cpp` adds a log and a jump to any room, for tests.
