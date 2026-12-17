# Bens Farm: Roadmap and Handover

Last updated: 2026-12-17 (M0 done: project set up, walking on the farm on Windows and the Retroid)

## How to use this file
Read this first in a new session. Tick items off as they are finished and record new decisions here. Build
instructions and controls are in `README.md`, the story is in `design/story.md`. Sister projects with the same stack:
`D:\Projekte\Black-Gold-Tycoon` (BGT) and `D:\Projekte\PirateIsland` (real-time, closest to this one).

## Project
A cross of a farming game and an action RPG. By day we restore a farm and get to know a town, below it we fight
through dungeons.

### Requirements (from the owner)
- C++ and Godot, set up like BGT and using its Godot installation
- Pixel art; rough art first, replaced later
- Runs on Windows and Android (Retroid Pocket 6, its button layout as in the other games)
- Farming simpler than in Stardew Valley; fighting more elaborate: skills, skill tree, weapon upgrades, ...
- Renovating the farm in mini-games, people to get to know, a portal to dungeons with monsters and end bosses

### Boundaries
Stardew Valley and Diablo are inspirations for the genre only. Names, art, text, music, numbers and levels are our own.

## The idea in one loop
    farm (food, potions, money) --> dungeon (ore, compost, parts) --> town (upgrades, repairs) --> farm
Every reward must be useful on the other side. A feature that serves only one half needs a good reason.

## Design

### Time
- One day is about 12 minutes. Time stands still in menus, conversations and **in the dungeon**: a run costs a fixed
  part of the day instead (proposal: the evening), so fighting is never against the clock.
- Sleeping ends the day, grows the crops and saves. No stamina bar: the day is the limit.

### Farming (deliberately simple)
- Three steps: **plant, water, harvest.** No separate tilling, no fertiliser grades, no crop quality.
- Crops grow only on watered days; they never die, they only wait. Three seasons of 14 days, no winter.
- About 12 crops. Each has a use in the fight: food (a bonus for the next run), potion ingredient or money.
- Irrigation (from the Drowned Mill) waters automatically later, so the chore disappears as the dungeons grow.

### Renovation mini-games
Each is 30-60 seconds, skill-based and cannot be failed for good; a better result saves material. Tobias can do it
for money instead. One per project: roof (nail in rhythm), well (balance the winch), fence (fit the planks),
barn (raise the frame in time), forge (keep the heat). Each project also unlocks something:

| Project | Unlocks |
|---|---|
| House | saving, storage, cooking |
| Well | the portal |
| Fence | fields safe at night, second field |
| Barn | potion brewing |
| Forge | weapon upgrades at home |

### Fighting (the elaborate half)
- Real-time, top-down. Light combo of three, held heavy attack, dodge roll with a short invulnerable time,
  up to four skills at once. Attack goes where the right stick aims, otherwise where we look, with slight aim help.
- Readable enemies: each attack is announced, each enemy has one clear weakness. Poise: enough hits stagger.
- **Weapon types:** sword (balanced), hammer (slow, staggers), spear (reach), scythe (sweeps; the farmer's weapon).
- **Upgrades:** level +1 to +10 with ore; two rune slots change *how* a weapon works (e.g. the third hit burns).
- **Loot:** four rarities, few but meaningful properties. Better 1 item worth a thought than 30 to sell.
- **Skill tree:** three branches, freely mixed, about 12 nodes each:
  *Blade* (combos, counter, bleeding), *Ward* (shield, stagger, thorns), *Wild* (roots, spores, pets grown from seeds).
  Skills themselves have ranks with a choice of two variants. Dr. Aas resets the tree for a small price.
- **Death:** wake up at home in the morning, lose the unsecured half of the materials, never equipment.

### Dungeons
Hand-made rooms put together at random by seed. 4 dungeons x 5 floors; floor 5 is the boss. A shortcut opens after
each boss. After the first win: harder tiers with better loot.

## Technical decisions
- **All rules in C++ (`core/`), integers only, fixed 60 steps per second.** Same input and seed give the same
  result on both platforms, so fights can be tested and replayed. GDScript only shows things and passes input on.
- Screen 480 x 270, tiles 16 x 16, whole-number scaling (x4 on the Retroid).
- Maps are text files, so that core and tests read the same source. To be reviewed in M1: draw them in the Godot
  editor instead (as in PirateIsland) once they get bigger.
- Items, crops, enemies and skills are tables in the core, not code. Texts go through keys from M3 on, in case we
  want German and English.
- Saving: versioned text format like BGT's `core/save.cpp`, with old saves kept as test data.
- App id `org.bensfarm.game`. It can change until somebody has a save they want to keep.

## Roadmap
The riskiest part is whether the fighting feels good, so it comes before the content. A **gate** is a point where the
owner plays and decides; nothing is built on top before that.

### M0: Foundation (done 2026-12-17)
- [x] CMake, presets, `build.ps1`, VS Code tasks, godot-cpp 10.0.0 submodule, `.tools` junction
- [x] Core: text maps, walking with collision, 9 unit tests; Godot smoke test
- [x] Farm map, placeholder art generator, controls bound by label, debug line
- [x] Runs on Windows and on the Retroid (60 fps in two spot checks; pad recognised, label A = attack)

### M1: The fight feels good (next)
- [ ] Player: combo, heavy attack, dodge roll, hit points, being hit
- [ ] Three enemies (swarmer, charger, shooter) and a training room; entities, hit boxes and seeded `Rng` in the core
- [ ] Feel: hit stop, knock-back, flashes, damage numbers, screen shake, vibration, first sounds
- [ ] Aim with the right stick and the mouse; aim help
- [ ] Replays of inputs as tests (as in PirateIsland); measure frame times with 40 enemies on the Retroid
- [ ] **Gate:** ten minutes in the training room are fun without any loot

### M2: One small round of the whole game
- [ ] Day, sleep, save and load; money; inventory
- [ ] Plant, water, harvest with 3 crops; selling
- [ ] Well as the first mini-game, the portal opens; 3 dungeon rooms with loot; one weapon upgrade
- [ ] **Gate:** farm, dungeon and upgrade pull us round the loop for 30 minutes

### M3: Town and people
- [ ] Town map and map changes, conversations (look at PirateIsland's `.story` language first), friendship, errands
- [ ] Marta, Iwan, Grete and Lo; shop and smithy; act 1 playable from arrival to the opened well

### M4: Depth of fighting
- [ ] Experience, skill tree, 8 skills with variants, four weapon types, runes, loot with rarities

### M5: First dungeon complete
- [ ] Random assembly of rooms, 5 floors, 6 enemies, the Rootmother
- [ ] **Gate:** act 1 with the first dungeon is a demo we would show to others

### M6: Farm complete
- [ ] All renovation projects and mini-games, 12 crops, seasons, cooking, potions, night raids

### M7: Acts 2 to 4
- [ ] Decide why Ben fled; three more dungeons and bosses, remaining people, endings

### M8: Finish
- [ ] Real art and music, balancing, harder tiers, options, release key, releases for Windows and Android

## Open questions for the owner
1. Is the hero *Ben*, and may the player change name and looks? (assumed: Ben, fixed)
2. Why did he flee? (candidates in `design/story.md`; needed by M7)
3. Does time stop in the dungeon? (assumed: yes)
4. Language: English only, or German too? (assumed: English first, prepared for both)
5. Is the final title "Bens Farm"?

## Known quirks (see also the lists in BGT and PirateIsland)
- Owner rule: after every test on the device, switch the screen off: `adb shell input keyevent KEYCODE_SLEEP`.
- Do not pipe the output of `build.ps1 deploy`: the adb server it may start keeps the pipe open, and the command
  seems to hang although it is finished.
- `.tools` also holds the editor settings shared by all three projects.
- The thin vertical line at the right edge on the Retroid is a system overlay, not ours.
- Gamepad buttons cannot be sent with adb; keys can: `adb shell input keyevent --longpress KEYCODE_S`.
