# Quick Travel+ without script files (prototype)

Quick Travel+ for Persona 3 FES as one plugin for [PS2-IRX-ME](https://github.com/Primogenitor33/ps2-irx-me): no custom `FIELD.BF` or
`LMAP.BF`, no FlowScript, no pnach. **Square works in** the dorm, Gekkoukan High, Paulownia Mall, Iwatodai
Station, Port Island Station, Naganaki Shrine, the inn in Kyoto, Yakushima, Moonlight Bridge and the entrance of Tartarus,
and in the dorm and the mall of The Answer. On the other floors of Tartarus Square opens the game's own menu.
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

On Moonlight Bridge there is nothing to choose: Square asks right away if you are ready for the battle.

"Town Map" in the menu, or Select while it is open, works the same way: to the exit of the area, then to the game's own map.
Pick a place there and a menu asks which room. The plugin asks the doors from the entrance on, and only the
room you picked is loaded. If something on the way has to happen first, you get off there as usual. Cancel opens the map again.
The shrine has no menu, and neither has the school on nights when the map leads to Tartarus.

## Install

`Package.xml` is for [AemulusCPMM](https://github.com/alexankitty/AemulusCPMM) 0.5.5 or later. It tells you if Mod Settings is missing or turned off, and that
this replaces the old Quick Travel+. By hand:

Next to the game, with PS2-IRX-ME set up:

| | |
|---|---|
| `irxme/p3fes/quicktravel.irx` | the plugin |
| `irxme/p3fes/modsettings.irx` | keeps the settings: [Mod Settings](https://github.com/Primogenitor33/p3-mod-settings-lib), with p3toml built in (`71b16fe` or later) |
| `DATA/FACILITY/` | the windows of the menu, loaded by `hostfs.irx` |

`plugins.txt`, in this order:

    hostfs.irx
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
  On the town map it works too: the plugin loads the files of the area you picked for a moment to ask its doors.

**Menu Style**
- Plus: the menu of Quick Travel+. The default.
- Portable: the names, the order and the choice of places of Persona 3 Portable's own Square menu. It leaves some places out, as P3P does, and the town map goes straight to the entrance. "Hide Unreachable Places" does nothing here. The question above the list, and what you read where P3P allows no travel, are P3P's too, and there is no logo and place name at the top left. The box is as high as the list, so nothing scrolls.
- Portable+: the same menu, but every place in it is listed. The town map asks which room, as in Plus.

In every style there is no menu in the school on the night before the Dark Hour when you have to hurry: Yukari says so instead, as in P3P.

Only the menu is different. Yakushima, the bridge and The Answer have no such menu in P3P and keep the one of Plus.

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
