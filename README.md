# Bens Farm (working title)

A pixel-art game that crosses a cosy farm with hack-and-slash dungeons. Godot 4.7.2 + C++20 (GDExtension), built
with CMake, for Windows and Android (Retroid Pocket 6). The plan is in `todo.md`, the story in `design/story.md`.

## Layout
- `core/` - rules and simulation, no Godot dependency: `world` (the step), `player`, `enemy`, `replay`, `tile_map`;
  all numbers of the fight are in `combat.h`
- `bindings/` - GDExtension wrapper classes (`WorldSim`)
- `tests/` - core unit tests
- `godot/` - Godot project: `scenes/main.gd` (game loop), `scripts/` (views, controls), `maps/` (maps as text),
  `art/` (generated), `tests/smoke_test.gd`
- `tools/art/make_art.py` - regenerates the terrain, fence, lily pads, and launcher art
- `tools/art/make_fight_art.py` - placeholder art of the fight; `tools/audio/make_sounds.py` - the sound effects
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
The well on the farm leads to the training room. The button names on the screen follow what was used last.
Debug builds: F3 timing, F5 training room, F9 40 enemies (also in the pause menu, with "save replay").

| | Gamepad | Keyboard | In menus |
|---|---|---|---|
| Move | left stick | WASD, arrows | D-pad, stick, arrows |
| Aim | right stick, otherwise where Ben looks | mouse, otherwise where Ben looks | |
| Attack; hold, then release: heavy attack | A | J, left click | confirm |
| Dodge roll | B | Space | back |
| Talk, pick up, open | X | E | |
| Inventory | Y | Tab | |
| Rope (skill 1) | R1 | 1, right click | |
| Skills 2-4 (not yet) | R2, L1, L2 | 2-4 | |
| Previous / next tool or weapon | D-pad left / right | K / L | |
| Potion, torch | D-pad up, down | Q, F | |
| Pause | Start | Esc | |
| Map and journal | Select | M | |

## Art
The [farm and character studies](design/concept/README.md) guide the playable art. Godot renders at 960 × 540
with nearest-neighbor integer scaling. Map cells stay 16 × 16 in simulation coordinates and occupy
32 × 32 art pixels. Sprites sort by their ground contact so Ben can walk in front of or behind scenery.

| File | Layout |
|---|---|
| `tiles.png` | 32 × 32 frames with four variants per terrain type |
| `edges.png` | 16 × 16 masks for paths and pond banks |
| `fence.png` | 32 × 48 frames indexed by the four neighboring fence connections |
| `garden.png` | five 32 × 36 frames for carrots, cabbage, sprouts, watered soil, and Lunch |
| `player.png` | 72 × 84 frames, four poses per facing (down, up, left, right), feet at the bottom |
| `ben_walk.png` | Same layout as `player.png`, with empty hands for the cellar and combat |
| `ben_fight.png` | 96 × 96 frames, 18 poses per facing, in the order listed in [the art brief](design/art-wanted.md). `player_view.gd` holds the position of the hands per frame |
| Cottage, barn, well, trees, and rocks | Individual transparent sprites, anchored at bottom center |
| `turnip.png`, `cask.png`, `onion.png` | Five right-facing frames each. The game mirrors them |
| `cellar.png`, `post.png` | 32 × 32 cellar tiles in a 4 × 4 atlas, and a 32 × 60 hitching post |
| `brazier.png`, `shelf.png`, `mushrooms.png`, `roots.png` | Cellar decorations, letters `b`, `h`, `w` (in a wall) and `o` (on the floor) in the map |
| `scythe.png`, `seed.png` | Placeholder weapon and seed |
| `icon*.png` | app icon 192 x 192, Android layers 432 x 432 |
