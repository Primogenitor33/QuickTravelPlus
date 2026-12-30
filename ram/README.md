# Quick Travel+ as a main RAM plugin (prototype)

Quick Travel+ without replaced script files: no custom `FIELD.BF` or `LMAP.BF`. It runs on
[PS2-IRX-ME](https://github.com/Primogenitor33/ps2-irx-me). **Only the dorm has a menu so far**, and "Town Map" in it does nothing yet.
The full mod, with its FlowScript sources, is on the `main` branch and the tag `v6.1`. This branch only has what the plugin uses:

- `ram/`: the plugin
- `DATA/FIELD/SCRIPT/QuickTravel.msg`: the texts it is built with
- `DATA/FACILITY/`: the message windows, needed next to the game
- `texture_override/`: optional sharper textures for PCSX2

Quick Travel+ is by Primogenitor, RVRZERO, vim, Alexankitty, teolicht and Tekka.

## Who decides where you can go

The game does. Instead of our own `Chk_Access` checks, the plugin reads the game's script for each door on the way.
A door that would just let you through is passed. At the first one that has something to say, you are put at that door and
the game runs its script there. If you answer yes and get through, the trip goes on.

## Building

In this folder, with a C++23 compiler:

    mkdir -p obj
    g++ -std=c++23 -O2 tools/texts.cpp -o obj/texts
    obj/texts PATH_TO/AtlusScriptCompiler                    # texts, from QuickTravel.msg

Then in the PS2-IRX-ME repository:

    ./irxme plugin PATH_TO/ram --game p3fes --out OUT

`ee/routes_dorm.hpp` is a list of the doors (rooms, entries, script names). `tools/routes.cpp` makes it from the game's own files.

## Using it

Next to the game: `irxme/p3fes/` with `hostfs.irx`, `quicktravel.irx` (Square everywhere, scrolling menus) and the plugin, each listed in
`plugins.txt`, and `DATA/FACILITY` from this repository. Remove `FIELD.BF` and `LMAP.BF` from `DATA/FIELD/SCRIPT` if they are there.

`quicktravel.irx` contains the patches from `cheats/` on the `main` branch (all but `GetFieldID`, which the plugin doesn't need).
