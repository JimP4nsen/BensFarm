# Bens Farm (working title)

A pixel-art game that crosses a cosy farm with hack-and-slash dungeons. Godot 4.7.2 + C++20 (GDExtension), built
with CMake, for Windows and Android (Retroid Pocket 6). The plan is in `todo.md`, the story in `design/story.md`.

## Layout
- `core/` - rules and simulation, no Godot dependency: `world` (the step), `player`, `enemy`, `boss` (the Rootmother), `mill` (the Drowned Mill: the race, furrows, the Miller and his stone), `replay`, `tile_map`;
  all numbers of the fight are in `combat.h`, also the floors of the cellar and their rooms (`kFloors`); `farm` (day, field, money, friendship, save; its numbers are in `farm.h`), `winch`,
  `story` (the language of the `.story` files, conversations)
- `bindings/` - GDExtension wrapper classes (`WorldSim`, `FarmSim`, `WinchSim`)
- `tests/` - core unit tests; `tests/saves/` - a save of every version of the format
- `godot/` - Godot project: `scenes/main.gd` (game loop), `scripts/` (views, controls), `maps/` (maps as text),
  `story/` (what people say and what there is to do; the format is explained in `core/story.h`),
  `art/` (game-ready PNGs), `tests/smoke_test.gd`
- `tools/art/make_art.py` - terrain, fence, the hedge by the pond, lily pads, and launcher art
- `tools/art/make_fight_art.py` - fallback combat sprite previews
- `tools/art/make_farm_art.py` - original M2 sprites for farming, trade, the cellar, and the winch
- `tools/art/make_town_art.py` - first version of the town's people, houses and street furniture
- `tools/art/make_home_art.py` - first version of the inside of the house, and the watering can
- `godot/tools/` - scripts that save pictures of the fight, of the Rootmother's room (`boss_shots.gd`, also with pepper oil), of the town, of light and shadows through the day (`light_shots.gd`), of the fence by the pond as it becomes a hedge with a gate (`hedge_shots.gd`), of every layout of the cellar's wave rooms (`room_shots.gd`), and of the Miller's arena (`mill_shots.gd -- <folder> [seconds] [between] [weapon]`, needs a window)
- `tools/art/make_training_art.py` - fallback sprites for the later waves and training room
- `tools/art/make_boss_art.py` - fallback Rootmother sprite
- `tools/art/make_mill_art.py` - the Drowned Mill's boss, stone, timber and water sprites
- `tools/audio/make_sounds.py` - the sound effects (`python tools/audio/make_sounds.py heave` makes only that one).
  `scripts/sfx.gd` plays them, `scripts/music.gd` plays the music; `Music.play(song, room, fade)` fades between
  places, `Music.set_level` makes one quiet for a while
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
The button names on the screen follow what was used last. The training room is in the pause menu.
The game is saved every morning, in `user://farm.save` (on Windows `%APPDATA%\Godot\app_userdata\Bens Farm`).
Debug builds: F3 timing, F5 training room, F6 the Rootmother, F7 the Miller, F9 40 enemies (also in the pause menu, with "save replay",
"money and things" and, in a fight, "fill the special's bar"; the Rootmother and the Miller are in the pause menu of the training room).

| | Gamepad | Keyboard | In menus |
|---|---|---|---|
| Move | left stick | WASD, arrows | D-pad, stick, arrows |
| Aim | right stick, otherwise where Ben looks | mouse, otherwise where Ben looks | |
| Attack; hold, then release: heavy attack. With the special's bar full, hold a moment longer (gold glow), then release: the weapon's special (Whirlwind, Earthquake, Flurry, Vault; each learned by fighting with that weapon). On the field: plant, water, harvest (hold to go on) | A | J, left click | confirm |
| Dodge roll | B | Space | back |
| Use: well, house, bed, pond (fills the can), market cart, anvil (upgrades; once Marta lent the hammer she forges a sword and a spear), door, rope, weapon rack (the next of the four weapons) and banner (any one skill, at rank 1 or as a variant, or his own) in training; talk; after a defeat: practise | X | E | go on |
| Bag (not in the cellar): what he has and his level; which weapon he takes along; skills (a point per level) and which is on each button | Y | Tab | |
| Rope (skill 1); the skill point decides what happens when it lands | R1 | 1, right click | |
| Moves: any learned one of Counter, Bash, Spores, Bleed, Thorns, Seedling, chosen in the bag; a pause after each | R2, L1, L2 | 2, 3, 4 | |
| Choose seeds or compost; in the cellar: food, or the pepper oil once Iwan has shown it | D-pad left / right | K / L | |
| Eat; oil the blade (the next root it meets catches fire) | D-pad up | Q | |
| Torch (not yet) | D-pad down | F | |
| Pause | Start | Esc | |
| Journal | Select | M | |

On the field, point the right stick at a neighboring plot and press A, or click a plot under Ben or
within one tile of him, including diagonally. The corner brackets show the selected plot. With the
stick released or when playing with J, Ben uses the plot in front of him or under his feet.

## Art
The [farm and character studies](design/concept/README.md) guide the playable art. Godot renders at 960 × 540
with nearest-neighbor integer scaling. Map cells stay 16 × 16 in simulation coordinates and occupy
32 × 32 art pixels. Sprites sort by their ground contact so Ben can walk in front of or behind scenery.

The Pillow scripts in `tools/art/` generate fallback previews in `build/art-preview` by default.
They accept an alternate output directory outside the Godot project and keep existing preview files.
The scripts resolve the destination before checking it, so paths through directory links into `godot/` are also rejected.
Pass sprite names without `.png` to select individual outputs, for example
`python tools/art/make_training_art.py puffball spud`.

| File | Layout |
|---|---|
| `tiles.png` | 32 × 32 frames with four variants per terrain type |
| `edges.png` | 16 × 16 masks for paths and pond banks |
| `fence.png` | 32 × 48 frames indexed by the four neighboring fence connections |
| `hedge.png` | Five 32 × 48 frames for the broken fence (`-`), planted living wood, the grown hedge (`)`), the open gate (`/`), and Lunch's spoon |
| `garden.png` | five 32 × 36 frames for carrots, cabbage, sprouts, watered soil, and Lunch |
| `player.png` | 72 × 84 frames, four poses per facing (down, up, left, right), feet at the bottom |
| `ben_walk.png` | Same layout as `player.png`, with empty hands for the cellar and combat |
| `ben_fight.png` | 96 × 96 frames, 18 poses per facing, in the order listed in [the art brief](design/art-wanted.md). `player_view.gd` holds the position of the hands per frame |
| Cottage, barn, well, trees, and rocks | Individual transparent sprites, anchored at bottom center |
| `woodland.png` | Alternate apple, birch and spruce in the top row of 128 × 136 frames. The lower row holds two bramble thickets and a 32 × 24 fern at the third frame's upper-left corner. Tree tiles (`T`) form groves with both silhouettes, thickets (`{`) are solid, and ferns decorate nearby grass |
| `turnip.png`, `cask.png`, `onion.png` | Five right-facing frames each. The game mirrors them |
| `puffball.png`, `spud.png` | The same five frames, 60 × 60 and 68 × 60. The last one also shows them after their attack |
| `banner.png`, `tool_rack.png`, `crates.png`, `garlic.png` | Training room, in front of a wall: letters `n`, `i`, `x`, `g` |
| `dummy.png` | Straw dummy, letter `Y`, solid |
| `straw.png`, `drain.png`, `cracks.png`, `chalk_ring.png` | Flat on the floor, centred on their tile: letters `q`, `v`, `z`, `O` |
| `cellar.png`, `post.png` | 32 × 32 cellar tiles in a 4 × 4 atlas, and a 32 × 60 hitching post |
| `brazier.png`, `shelf.png`, `mushrooms.png`, `roots.png` | Cellar decorations `b`, `h`, `o` and `w`. Roots follow connected wall segments at one depth. `*` is a brazier standing on the floor |
| `cellar_furniture.png` | Wall chains (`[`), grates (`]`), and the side view of the shelf (`h`) |
| `supply_shelf.png` | Alternate cellar shelf stocked with crates and casks. The first 96 × 80 frame faces front, and the 40 × 76 frame beside it faces sideways |
| `rootmother.png` | Five front-facing 176 × 136 frames. She stands on the tiles `&` |
| (drawn in code) | The Drowned Mill (`maps/miller.txt`, `scripts/mill_view.gd`): `<` and `>` are the mill race flowing left or right, `"` a beam over it to swing across with the rope, `\|` a frame the stone jams on (solid), `$` the Miller's niche |
| `snags.png` | Four 48 × 32 frames for cellar snags, in order: single (`^`), charred single, braided (`=`), charred braided |
| `root.png`, `root_tip.png`, `root_burning.png`, `stump.png` | Repeating bark, claw tip, two frames of fire, and cut roots. `boss_view.gd` bends and animates them |
| `crops.png` | 32 × 36 frames; rows carrot, cabbage, pepper; columns seeds, sprout, half grown, ripe |
| `items.png` | 32 × 32 icons in a row, in the order of `Item` in `core/farm.h`, then the coin |
| `door.png`, `chest.png` | Two frames side by side, closed and open: 64 × 80 and 56 × 52 |
| `stall.png`, `anvil.png`, `rope.png`, `well_broken.png` | Market cart, anvil, way up from the cellar, well before the repair |
| `winch_shaft.png`, `winch_bucket.png` | 248 × 380 shaft and 56 × 48 swinging bucket for the well repair |
| `marta.png`, `iwan.png`, `grete.png`, `lo.png` | Two 80 × 92 frames, breathing in and out, seen from the front, feet at the bottom. The game mirrors them |
| `tobias.png`, `aas.png`, `quill.png`, `wick.png` | Four 80 × 92 frames for people who walk about: standing, breathing, two steps |
| `cat.png` | Four 48 × 36 frames, looking right: sitting, tail up, two steps |
| `portrait_*.png` | 128 × 128 faces for the conversations, no transparency. `talk_box.gd` lists them by the speaker's name |
| `house.png` | 32 × 32 tiles of the house in a 4 × 4 atlas: floor, wall from above, wall front, door mat |
| `bed.png`, `stove.png`, `table.png`, `books.png`, `window.png` | Furniture, letters `V`, `K`, `Q`, `a`, `Z`; solid floor beside it is `_` |
| `house_furniture.png` | Picture (`J`), pan rack (`+`), side cabinet (`}`), plant (`!`), stool (`;`), and rug (`%`) |
| `can.png` | 40 × 30 watering can, spout to the right, held at 13, 5 |
| `inn.png`, `smithy.png`, `shop.png` | Like cottage and barn: 280 × 186 and 204 × 167 |
| `board.png`, `signpost.png`, `lamp.png` | Street furniture, anchored at bottom center |
| `scythe.png`, `hammer.png`, `sword.png`, `spear.png` | Ben's weapons (80 × 48, held at 8, 24) |
| `seed.png` | The onion's seed projectile |
| `icon*.png` | app icon 192 x 192, Android layers 432 x 432 |

`tools/art/make_interior_art.py` can recreate the original furniture previews for comparison.
Place a cabinet or a side-facing shelf on a wall cell beside the floor. The renderer mirrors the profile
to face into the room. The rug is centred on its floor cell and can be walked over.
