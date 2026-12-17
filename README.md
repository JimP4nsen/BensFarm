# Bens Farm (working title)

A pixel-art game that crosses a cosy farm with hack-and-slash dungeons. Godot 4.7.2 + C++20 (GDExtension), built
with CMake, for Windows and Android (Retroid Pocket 6). The plan is in `todo.md`, the story in `design/story.md`.

## Layout
- `core/` - rules and simulation, no Godot dependency
- `bindings/` - GDExtension wrapper classes (`WorldSim`)
- `tests/` - core unit tests
- `godot/` - Godot project: `scenes/main.gd` (game loop), `scripts/` (views, controls), `maps/` (maps as text),
  `art/` (generated), `tests/smoke_test.gd`
- `tools/art/make_art.py` - draws the placeholder art
- `.tools/` - Godot, CMake, Ninja, Aseprite (not committed, see below)

## Setup on a new machine
    git submodule update --init
    cmd /c mklink /J .tools D:\Projekte\Black-Gold-Tycoon\.tools

`.tools` is a directory junction to the installation of Black-Gold-Tycoon; nothing is copied. Remove it only with
`cmd /c rmdir .tools`: a recursive delete could empty the shared folder.

## Build (VS Code: Terminal > Run Task, or F5 to debug)
    .\build.ps1 windows
    .\build.ps1 tests     # core unit tests and the headless Godot smoke test
    .\build.ps1 run
    .\build.ps1 editor
    .\build.ps1 android   # arm64 C++ library only
    .\build.ps1 deploy    # build, export, install and start on the connected device
    .\build.ps1 release   # signed release APK (needs a key in .release\, not created yet)

If Windows blocks the script: `powershell -ExecutionPolicy Bypass -File build.ps1 <action>`.

## Controls
Gamepad buttons go by their printed label. On Android the Nintendo layout of the Retroid is assumed (A on the right).
Only moving does something so far; the other buttons are bound and shown in the debug line at the top.

| | Gamepad | Keyboard | In menus |
|---|---|---|---|
| Move | left stick | WASD, arrows | D-pad, stick, arrows |
| Aim | right stick | (mouse, planned) | |
| Use tool / attack | A | J | confirm |
| Dodge roll | B | Space | back |
| Talk, pick up, open | X | E | |
| Inventory | Y | Tab | |
| Skills 1-4 | R1, R2, L1, L2 | 1-4 | |
| Previous / next tool or weapon | D-pad left / right | K / L | |
| Potion, torch | D-pad up, down | Q, F | |
| Pause | Start | Esc | |
| Map and journal | Select | M | |

## Art
The screen is 480 x 270, shown at 4x on 1920 x 1080. To replace a placeholder, save your picture under the same name
and layout in `godot/art/`, and delete its function in `make_art.py` so that it is not overwritten.

| File | Layout |
|---|---|
| `tiles.png` | one row of 16 x 16 tiles: grass, path, soil, water, rock, fence, wall, roof, door |
| `tree.png` | 24 x 36, the trunk ends at the bottom middle |
| `player.png` | 4 columns (walk, the first one stands) x 4 rows (down, up, left, right), 16 x 24 each, feet at the bottom |
| `icon*.png` | app icon 192 x 192, Android layers 432 x 432 |
