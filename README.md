# Bens Farm (working title)

A pixel-art game that crosses a cosy farm with hack-and-slash dungeons. Godot 4.7.2 + C++20 (GDExtension), built
with CMake, for Windows and Android (Retroid Pocket 6). The plan is in `todo.md`, the story in `design/story.md`.

## Layout
- `core/` - rules and simulation, no Godot dependency: `world` (the step), `player`, `enemy`, `boss` (the Rootmother), `mill` (the Drowned Mill: the race, furrows, the water snail, the Miller and his stone), `replay`, `tile_map`;
  all numbers of the fight are in `combat.h`, also the floors of the cellar and their rooms (`kFloors`); `farm` (day, field, money, friendship, save; its numbers are in `farm.h`), `winch`,
  `renovation` (the four mini-games of the renovations), `story` (the language of the `.story` files, conversations)
- `bindings/` - GDExtension wrapper classes (`WorldSim`, `FarmSim`, `WinchSim`, `RenovationSim`)
- `tests/` - core unit tests; `tests/saves/` - a save of every version of the format
- `godot/` - Godot project: `scenes/main.gd` (game loop), `scripts/` (views, controls), `maps/` (maps as text),
  `story/` (what people say and what there is to do; the format is explained in `core/story.h`),
  `art/` (game-ready PNGs), `tests/smoke_test.gd`
- `tools/art/make_art.py` - terrain, fence, the hedge by the pond, lily pads, and launcher art
- `tools/art/make_fight_art.py` - fallback combat sprite previews
- `tools/art/make_farm_art.py` - original M2 sprites for farming, trade, the cellar, and the winch
- `tools/art/make_crop_art.py` - the seasons' crops, their icons and jars, and the field bell
- `tools/art/make_town_art.py` - first version of the town's people, houses and street furniture
- `tools/art/make_home_art.py` - first version of the inside of the house, and the watering can
- `godot/tools/` - scripts that save pictures of the fight, of the Rootmother's room (`boss_shots.gd`, also with pepper oil), of the town, of light and shadows through the day (`light_shots.gd`), of the fence by the pond as it becomes a hedge with a gate (`hedge_shots.gd`), of every hand-made room of the cellar and the Drowned Mill, the first room of each floor, and the pump at the pond (`room_shots.gd`), and of the Miller's arena (`mill_shots.gd -- <folder> [seconds] [between] [weapon]`, needs a window), of the renovation mini-games, the second field and the cat (`renovation_shots.gd -- <folder>`, needs a window), of the seasons' crops, the cart, the bag and a night raid (`season_shots.gd -- <folder>`, needs a window), and of the pond with its duck, the skill tree and Ben collapsing (`nature_shots.gd -- <folder>`, needs a window)
- `tools/art/make_training_art.py` - fallback sprites for the later waves and training room
- `tools/art/make_boss_art.py` - fallback Rootmother sprite
- `tools/art/make_mill_art.py` - the Drowned Mill's boss, stone, timber, water and water snail, and the pump
- `tools/art/make_cellar_clutter.py` - fallback cellar decoration previews: small things, heaps and stains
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
The game is saved every morning and when it is closed or sent to the background, in `user://farm.save` (on Windows
`%APPDATA%\Godot\app_userdata\Bens Farm`). Closed in the middle of a day, it goes on at home at that time of day; a run or
a night raid that was going on has not happened. The buttons are also listed in the pause menu under "Controls".
Debug builds note in `user://playtest.log` what a playtest wants to know (`design/playtest.md`).
Debug builds: F8 or "Debug" in the pause menu opens the debug menu (moments of the story, floors, fights, days, skills; your own game is put aside and can be brought back). F3 timing, F5 training room, F6 the Rootmother, F7 the Miller, F9 40 enemies.

| | Gamepad | Keyboard | In menus |
|---|---|---|---|
| Move | left stick | WASD, arrows | D-pad, stick, arrows |
| Aim | right stick, otherwise where Ben looks | mouse, otherwise where Ben looks | |
| Attack; hold, then release: heavy attack. With the special's bar full, hold a moment longer (gold glow), then release: the weapon's special (Whirlwind, Earthquake, Flurry, Vault, later a second one to choose in the bag; each learned by fighting with that weapon). On the field: plant, water, harvest (hold to go on) | A | J, left click | confirm |
| Dodge roll | B | Space | back |
| Use: well, house, bed, pond (fills the can), market cart, anvil (upgrades; once Marta lent the hammer she forges a sword and a spear), door, rope, weapon rack (the next of the four weapons) and banner (any one skill, at rank 1 or as a variant, or his own) in training; talk; after a defeat: practise | X | E | go on |
| Bag (not in the cellar): what he has and his level; which weapon he takes along; skills (a point per level) and which is on each button | Y | Tab | |
| Rope (skill 1); the skill point decides what happens when it lands | R1 | 1, right click | |
| Moves: any learned one of Counter, Bash, Spores, Bleed, Thorns, Seedling, chosen in the bag; a pause after each | R2, L1, L2 | 2, 3, 4 | |
| Choose seeds or compost. In the cellar, choose food, pepper oil, or a packed health potion | D-pad left / right | K / L | |
| Eat, oil the blade, or drink the selected potion | D-pad up | Q | |
| Torch (not yet) | D-pad down | F | |
| Pause | Start | Esc | |
| Journal | Select | M | |

On the field, point the right stick at a neighboring plot and press A, or click a plot under Ben or
within one tile of him, including diagonally. The corner brackets show the selected plot. With the
stick released or when playing with J, Ben uses the plot in front of him or under his feet.

Work tires Ben: the bar with the bolt under the clock is his stamina. Chopping and breaking rocks cost the most.
When it runs out he collapses, wakes at home the next morning and has lost some coins to Dr. Aas, who carried
him home. Sleeping fills it again; so does eating at the house table (carrots, cabbages, eggs, apples, jars).

The bag's skills are a tree: move between the skills with the D-pad, stick or mouse, and confirm to open one.
A move grows from the skill below it on its bough and stays locked until that one is learned.

Head south past the field and pond to reclaim the meadow. Aim at a neighboring tree or rock and
hold A (J or left click) to clear it and collect wood or stone. Press again on meadow grass to prepare
a new crop plot, then use the normal planting and watering controls. Materials are shown in the bag.
Cleared land and new plots are saved with everything else.

Use the workbench beside the barn with **X** or **E** to select a stone path, wooden fence, wooden gate,
or removal. Aim at a nearby tile in the southern meadow and press **A**, **J**, or left click to place
or remove the piece. **X** or **E** reopens the build menu, and **B** or **Space** returns to farm work.
Paths cost one stone, fences one wood, and gates two wood. Gates provide an open passage. Removing a
piece refunds its materials, and construction saves in the morning.

The chicken coop costs nine wood at the workbench and comes with two hens. Place it in the meadow and
leave a walkable side. After sleeping, use **X** or **E** beside the coop to collect two eggs. The basket
holds six, and Grete and Lo buy eggs at the market. If you pack up the coop to move it, its uncollected
eggs stay in the basket until you set it up again.

Buy an apple sapling under **Orchard goods and preserves** at Grete and Lo's cart, then select **Apple Tree** at the
workbench and plant it on clear meadow grass. Aim at a fruiting tree and press the usual harvest button
to pick two apples. Trees first bear after four mornings and fruit again two mornings after picking.
The cart buys apples. Removing a tree returns its sapling, and planting it again starts its growth over.

On rainy days the farm waters itself, including crops planted during the rain. The first rainy day is day 5.

Build a preserving shed in the meadow for 12 wood. Use **X** or **E** beside it to turn two apples into
one jar of jam or two cabbages into one jar of pickled cabbage. The shed handles one batch at a time,
and the jar is ready to collect the next morning. Sell jars under **Orchard goods and preserves**.
Collect any finished batch before moving the shed.

Use **X** or **E** at the barn to brew a health potion from one carrot and one apple, or from two beetroots.
Ben automatically packs one potion per dungeon run. Select it with **D-pad left/right** or **K/L**,
then press **D-pad up** or **Q** to restore up to 60 health. An unused potion comes home in the bag.

Strike wooden supply crates along the edges of some cellar rooms. They can hold ore, compost,
or a health potion. At most one crate drops a potion per run.

In the cellar and the Drowned Mill, a swing breaks a barrel stack or grain sacks, opening a way
through and sometimes leaving compost. Hide behind the stone pillars, shelves, carts and machinery
to stop incoming seeds or a charging cask. Tall objects fade when Ben or an enemy moves behind them.

**Renovations.** **Renovate the farm** at the workbench: do a project yourself for wood and stone, with a
mini-game of about half a minute, or, once Ben has met Tobias, pay him instead. A slip never loses the work; each
star above the first saves a fifth of the material. **B** or **Space** leaves a game, **A** or **J** plays it (the
barn takes left and right).

| Project | Wood, stone, or coins | Mini-game | Then |
|---|---|---|---|
| Roof | 10, 4, or 120 | press on the beat | meals at the stove (omelette, stew, baked apples give more stamina than what goes in); the egg basket holds 12 |
| Fence | 14, 0, or 150 | press when the plank is over the gap | a second field of 16 plots south of the first |
| Barn | 12, 6, or 180 | left or right when the call reaches the line | a brew makes two potions |
| Forge | 4, 14, or 220 | pump the bellows and stay in the band | the anvil by the barn upgrades at home (new weapons are still Marta's) |

**Weapon levels.** At the anvil ore and coins make all of Ben's weapons better, up to +10: the first three levels give 50 %
damage each, the later ones 30 % and cost more. From +3 on Marta also cuts the **ember rune** (40 ore, 500 coins): the last
light swing of a combo sets what it hits alight, and the fire jumps to whoever stands close. Water puts it out, and roots
still burn only from a brazier or pepper oil.

**Seasons.** Spring, summer and autumn last 14 days each and repeat; there is no winter. Carrots, cabbages and
peppers are sold all year. Each season adds three seeds on their own page at the cart. A season only limits what is
sold: planted crops grow on and never die. Seeds Ben has are added to the slots at the bottom left.

| Season | Crop (days) | Good for |
|---|---|---|
| Spring | Radish (2), peas (3), strawberry (4) | quick money; pea soup; jam in the shed, or raw |
| Summer | Tomato (3), cucumber (3), corn (5) | tomatoes and egg; pickles in the shed; money |
| Autumn | Beetroot (3), leek (4), pumpkin (5) | a health potion; leek soup; roast pumpkin or the best price |

Meals need the renovated roof.

**Night raids.** From 18:00, once a day, ring the bell between the field and the pond (after Ben has cleared a room
of the cellar). Three waves come in an arena of their own, as strong as the first three floors, by the deepest one
that is open. Food comes along as in the cellar. A win brings 40, 60 or 90 coins and all that was dropped. A defeat
brings neither, and never costs crops, coins or things already at home; the food eaten is gone, and experience stays.
With the mended fence there are rails to hitch to and for casks to run into. A raid ends at 23:00.

**The cat.** Stroke the town cat on three different days and it follows Ben home. There it paws at a crop that was
left ripe overnight, and otherwise sits by the door.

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
| `snail.png` | The same five frames, 68 × 60. The last one is the snail on its back |
| `pump.png` | Four 80 × 80 frames of the pump turning, tile `\|` on the farm once `irrigation` is set |
| `puffball.png`, `spud.png` | The same five frames, 60 × 60 and 68 × 60. The last one also shows them after their attack |
| `banner.png`, `tool_rack.png`, `crates.png`, `garlic.png` | Training room, in front of a wall: letters `n`, `i`, `x`, `g` |
| `dummy.png` | Straw dummy, letter `Y`, solid |
| `straw.png`, `drain.png`, `cracks.png`, `chalk_ring.png` | Flat on the floor, centred on their tile: letters `q`, `v`, `z`, `O` |
| `cellar.png`, `post.png` | 32 × 32 cellar tiles in a 4 × 4 atlas, and a 32 × 60 hitching post |
| `brazier.png`, `shelf.png`, `mushrooms.png`, `roots.png` | Cellar decorations `b`, `h`, `o` and `w`. Roots follow connected wall segments at one depth. `*` is a brazier standing on the floor |
| `cellar_furniture.png` | Wall chains (`[`), grates (`]`), and the side view of the shelf (`h`) |
| `supply_shelf.png` | Alternate cellar shelf stocked with crates and casks. The first 96 × 80 frame faces front, and the 40 × 76 frame beside it faces sideways |
| `cellar_clutter.png`, `cellar_heaps.png`, `cellar_stains.png` | `MapView` scatters them over the open floor of every cellar room. A column per thing, a row per floor tinted to its stone: 32 × 32 small things, 64 × 64 heaps against the walls, 128 × 96 stains |
| `dungeon.png` | Shared masonry and fittings. `dungeon_scenery.gd` holds the frame rectangles, places a mosaic on clear paving by depth, follows stepped wall edges and lights the water under braziers. `mill_view.gd` uses the timber and overhead beams and animates `race.png` with `shaders/mill_race.gdshader`. |
| `rootmother.png` | Five front-facing 176 × 136 frames. She stands on the tiles `&` |
| (drawn in code) | The Drowned Mill (`maps/mill_1.txt` to `mill_4.txt`, `maps/miller.txt`, `scripts/mill_view.gd`): `<` and `>` are the mill race flowing left or right, `"` a beam over it to swing across with the rope, `\|` a frame the stone jams on (solid), `$` the Miller's niche |
| `snags.png` | Four 48 × 32 frames for cellar snags, in order: single (`^`), charred single, braided (`=`), charred braided |
| `root.png`, `root_tip.png`, `root_burning.png`, `stump.png` | Repeating bark, claw tip, two frames of fire, and cut roots. `boss_view.gd` bends and animates them |
| `crops.png` | 32 × 36 frames; rows carrot, cabbage, pepper; columns seeds, sprout, half grown, ripe |
| `crops_seasons.png` | The same frames for the nine crops of the seasons, in the order of `Crop` from the radish on |
| `produce.png` | 32 × 32 icons in the order of `Item` from the radish seeds on: nine seeds, nine crops, two jars |
| `bell.png` | 48 × 72 field bell, letter `N` on the farm (in town the notice board) |
| `items.png` | 32 × 32 icons in a row, in the order of `Item` in `core/farm.h`, then the coin |
| `door.png`, `chest.png` | Two frames side by side, closed and open: 64 × 80 and 56 × 52 |
| `supply_crate.png` | Two 40 × 40 cellar crate frames side by side, intact and splintered |
| `dungeon_props.png` | Three rows of 72 × 80 frames. Barrels (`;`), candle pillar (`!`), shelf (`+`), stump (`J`), sacks (`_`), cart (`X`), waterwheel (`R`), pipe (`u`), millstones (`D`). These symbols have their dungeon meanings on maps with cellar walls. The wheel's axle is at 36, 207 in the sheet for `waterwheel.gdshader`. |
| `workbench.png`, `coop.png` | 78 × 56 carpenter's bench and 56 × 58 chicken coop, anchored at bottom center |
| `hens.png`, `apple_trees.png`, `preserving_shed.png` | Two 28 × 28 hens, three 60 × 80 orchard stages (sapling, leafy, fruiting), and three 68 × 72 shed states (idle, working, ready) |
| `egg.png`, `orchard_items.png`, `preserves.png`, `health_potion.png` | 32 × 32 item icon cells. Orchard icons are sapling and apple, and preserves are jam and pickled cabbage |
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
