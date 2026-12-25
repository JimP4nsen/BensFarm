# Bens Farm: Roadmap and Handover

Last updated 2026-12-24 (stamina with food at the table and Dr. Aas, the skill tree as a picture with locks, life
outdoors checked on the Retroid: see their sections). M2 passed. M3 and M3b are built and still need the owner's playthrough. M4 is built (hammer,
first skill point, the choice at the rope, practice after a defeat) and waits for its playtest. M5a's boss fight is
built, and so is Iwan's pepper oil (2026-12-18). M5b is built in a fixed order: five floors (the snag, a root in the
floor, was taken off floors 3 and 4 on 2026-12-24: roots are hers alone), a larder with food, and the Rootmother as floor 5. Shuffled rooms are built too (2026-12-18): a
floor already passed swaps the layouts of its wave rooms by the day; the newest floor stays in order.
M5c's story is built: her basket's living wood and supper list come home; the wood grows into a hedge by the pond,
and Ben cuts Lunch a gate. Its art pass is done (the owner, 2026-12-18), and so is its sound pass (2026-12-18).
The owner treated the demo gate as passed (2026-12-18) and moved on; its playtests are still open below.
Expanding M4 has begun: the sword and the spear are built (2026-12-18), and so are experience and a second skill per
branch on R2 (2026-12-18), the other slots with a third move per branch and rank 2 with variants (2026-12-18), and
the first special attack per weapon and critical hits (2026-12-18), and the second specials (2026-12-24). M7a is built (2026-12-18): the Miller of the Drowned Mill in one arena, from the training room.
Farm expansion has begun with the southern meadow, gathering and new crop plots. M7b is built (2026-12-24): the Mill
as a second dungeon down the same well, the water snail, and the pump at home. It waits for its playtest.

## What to do next

**Everything below is a few presses away in the debug menu** (debug builds: pause menu, "Debug", or F8): moments of the
story, every floor, fights, raids, seasons, renovations, specials. The player's own game is put aside before the first
change and comes back with "Back to my own game".

The graphics pass adds seasonal turf and foliage, worn paths, shallow pond banks, field puddles,
weather and ambient motion, wall scenery for both dungeons, a detailed Miller sheet, and matching
wood and brass panels with a parchment journal. Preview the farm at dawn, in rain and in autumn,
and compare the Miller's wind-up and the Rootmother's lash against the scenery on the handheld.

1. **Play the opening from a fresh save** with Ben and the owner. Start with [M3c](#m3c-the-first-three-days).
   Watch where they get stuck and when they first want to fight. Keep the existing save safe.
2. **Playtest M4's two ways to win the same fight.** Hammer at the rack, the three skills at the banner of the
   training room, then the cellar. See the questions under [M4](#m4-two-ways-to-fight).
3. **Play the Rootmother** (debug menu, "Fights", or F6). See the questions
   under [M5a](#m5a--build-the-boss-in-one-room-first). Fix the cue before the numbers.
4. **Play floors 3 to 5** (a save with `depth 4` opens all of them at the well). See the questions under
   [M5b](#m5b--make-every-floor-teach-something): are the fights in place of the root rooms fair?
5. **Play the morning after** (a save with `flag beat_rootmother` tells the basket at the next morning). See the
   questions under [M5c](#m5c--give-the-win-a-morning-of-its-own). Listen for the questions of its sound pass there.
6. **Try the pepper oil** (a save with `depth 2` and a pepper: Iwan tells the recipe, the stove at home cooks it; or
   "money and things" in the pause menu, then F6). See the questions under [M5a](#m5a--build-the-boss-in-one-room-first).
7. **Walk through shuffled floors** (a save with `depth 3`, then floor 1 or 2 at the well; it changes every day).
   See the questions under [M5b](#m5b--make-every-floor-teach-something).
8. **Try the sword and the spear** in the training room (the rack goes round all four weapons), then at Marta's anvil
   with a save that has `flag hammer`. See the questions under [After the demo passes](#after-the-demo-passes--expand-m4-in-small-batches).
9. **Try R2 and levels** (training room: the banner goes on past the three rope skills to Counter, Bash and Spores
   on R2; at home a level brings a skill point). See the questions under [After the demo passes](#after-the-demo-passes--expand-m4-in-small-batches).
10. **Try L1, L2 and rank 2** (training room: the banner lists every skill, at rank 1 or either variant; a save with
   `xp 560` has five points for the bag). See the questions under [After the demo passes](#after-the-demo-passes--expand-m4-in-small-batches).
11. **Try the special attacks** (training room: every weapon has its special there; fight until the bar under the moves
   is gold, or "Fill the special's bar" in the debug menu, then hold the heavy attack past its glow and let go). At
   home a save with `mastery scythe 2400` knows the Whirlwind. See the questions under [After the demo passes](#after-the-demo-passes--expand-m4-in-small-batches).
12. **Fight the Miller** (debug menu, "Fights", or F7). See the questions under
   [M7a](#m7a--the-miller-in-one-arena-built-2026-12-18). Watch whether the lane and the ring say "lure it into a frame".
13. **Play the renovations and fetch the cat** ("money and things" in the pause menu a few times, then the workbench
    by the barn; stroke the cat in town on three days). See the questions under [M6](#m6-farm-complete).
    Then **go down the Drowned Mill** (a save with `well 1`, `flag first_descent` and `flag mill_open` has its first
    floor in the well's menu; `flag mill_2` and `flag mill_3` open the rest; `flag pump_promised` and a night build the
    pump). See the questions under [M7b](#m7b--the-mills-floors-and-the-pump-built-2026-12-24).
14. **Sow a season and ring the bell** ("money and things", the season's page at the cart; the bell by the field from
    18:00). See the questions under [M6](#m6-farm-complete).
15. **The demo playtest** of [M5c](#m5c--give-the-win-a-morning-of-its-own) is still worth doing, even though the gate counts as passed.

The plan from M3c onward is a proposal. The moment to aim for comes from [the concept](design/concept/README.md).
Ben grows peppers to burn the Rootmother's roots, brings living wood home and grows a fence overnight.
In the morning Lunch is stranded on the wrong side, spoon in hand. **Let the player put the little gate in.**
That one job should make the player care about the harvest, learn a fight and change a place they know.

## How to use this file
Read this first in a new session. Tick items off as they are finished and record new decisions here. Build
instructions and controls are in `README.md`, the story is in `design/story.md`, the newer and more detailed version
of it with concept art in `design/concept/README.md`, wanted graphics in `design/art-wanted.md`. Sister projects with the same stack:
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
  part of the day instead (built in M2: one run a day, afterwards it is 22:00), so fighting is never against the clock.
- Sleeping ends the day, grows the crops and saves. ~~No stamina bar: the day is the limit.~~ Changed by the owner
  (2026-12-21): Ben has stamina for work on the farm; see [Stamina](#stamina-built-2026-12-21).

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
| House | storage and more recipes. Morning saves already work from day 1 |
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
- The rules count in pixels of a 480 x 270 screen with tiles of 16 x 16; the art has twice that resolution and the
  screen is 960 x 540 (x2 on the Retroid).
- Maps are text files, so that core and tests read the same source. To be reviewed in M1: draw them in the Godot
  editor instead (as in PirateIsland) once they get bigger.
- Items, crops, enemies and skills are tables in the core, not code. The game is in English only, so texts stand where
  they are used, without keys; conversations are in `godot/story/`.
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

### M1: The fight feels good (built and passed 2026-12-17)
- [x] Ben: three swings, held heavy attack, roll (safe for its first 14 of 20 steps, interrupts everything), health
- [x] Three enemies: turnip (swarms, leaps), cask (rolls, stuns itself on walls, then takes double damage, hurts other
      enemies on its way), onion (spits seeds that can be batted back). At most 3 attack at the same time
- [x] **Hitch**, the rope from the concept: pulls light enemies in, flies to casks (and interrupts them), posts, fences
- [x] Training room with endless waves, reached through the pause menu; some health back after each wave
- [x] Feel: hit stop, knock-back, flashes, numbers, sparks, shake, vibration, generated sounds
- [x] Aim with the right stick or the mouse, aim help in a 45 degree cone
- [x] Pause menu with switches for sound, vibration, shake and the A button
- [x] 32 core tests; a bot plays the waves (8 seeds: reaches wave 12.5 on average when it rolls, 6.5 when it does not)
- [x] Replays: every fight is recorded, "save replay" in the menu; a replay must end in the same world. No replay files
      in the tests yet, because every change of the numbers would break them: add some after the gate
- [x] Retroid with 43 enemies: 60 fps, about one slower frame (24-28 ms) every four seconds
- [ ] Owner checks by hand: gamepad in the fight, menu with the pad, vibration, sound (cannot be tested with adb)
- [x] Art integration: `ben_fight.png` in `player_view.gd` (a table there says where the hands are in each frame, for the
      scythe and the rope; change it together with the sheet), enemies, cellar, posts, decorations in `training.txt`
- [x] Added after the gate: two enemies from wave 7 on, only in the training room. Puffball (swells, bursts all round, hurts
      its friends too), spud (a pot lid stops light swings from the front; heavy swing, rope, whole combo or from behind).
      Bot: wave 12.8 rolling, 7.5 not rolling. Replacement pixel art for both and nine training-room decorations
- [ ] Owner checks by hand: are the two new enemies fun and easy to read? Then decide whether the cellar gets them
- [x] **Gate:** ten minutes in the training room are fun without any loot

### M2: One small round of the whole game (built and passed 2026-12-17)
- [x] Day of 12 minutes (6:00 to 24:00), daylight, sleeping, saving every morning with a backup, new game; money; bag
- [x] Field: one button plants, waters, harvests, spreads compost; held down it goes on with the same job. Carrots heal
      in the cellar, peppers make strong there, cabbages are only good for money
- [x] Market cart (buy seeds, sell) and Marta's anvil (scythe +1 to +3) stand on the farm until there is a town
- [x] Well: winch mini-game (`core/winch`), three stars save 50 of the 80 coins; it opens the cellar
- [x] Three rooms in a fixed order with two waves each, loot (ore, compost), food, a chest in the last one. After each
      room: deeper, or up the rope with the loot. One run a day, it ends at 22:00. Death: half of the loot is lost
- [x] 55 core tests; the smoke test plays the whole round; a save of version 1 in `tests/saves`
- [x] Original pixel art for crop growth, item icons, market cart, anvil, broken well, cellar door, chest, exit rope, and the winch repair
- [x] Balance by bot (never rolls, 60 runs): bare 2.0 of 3 rooms, with food 2.9, with scythe +3 2.3, with both 3.0.
      So food matters most for somebody who gets hit a lot
- [x] Final art for farm, trade, cellar and winch from the owner, checked in the game
- [ ] Retroid: not tested yet, it was not connected. The Android build compiles and exports
- [ ] Owner checks by hand: prices and length of the first days, winch with the stick, menus with the pad, sounds
- [x] **Gate:** farm, dungeon and upgrade pull us round the loop for 30 minutes

### M3: Town and people (built 2026-12-17)
- [x] Town map; the road (tile `E`) joins it to the farm, the clock goes on there. Cart and anvil moved into town
- [x] Story language (`core/story.h`, from PirateIsland's, plus numbers, friendship, goals and news marks);
      act 1 is `godot/story/act1.story`. All its rules are in the core, the save knows its flags (version 2)
- [x] Marta, Iwan, Grete and Lo: friendship by talking (1 a day), a present (1, or 3 if they love it, once a day) and
      errands (3 to 5). Level 1 (5 points): a scene. Level 2 (12): a scene and a help: cheaper upgrades, cheaper seeds,
      better prices, one more of each food in the cellar
- [x] Act 1 from the arrival to the opened well: Lunch, two errands before Marta gives the winch parts, then three more
      errands. The well can open on day 2 if Lo sees the carrots before Iwan gets them (see M3c)
- [x] Journal (Select / M): what to do, and who likes Ben how much. The next goal is in the corner of the screen
- [x] 75 core tests (act 1 played in order, and 200 times at random); the smoke test plays it in the real game
- [x] First version of the art for town and people (`tools/art/make_town_art.py`)
- [ ] Retroid: not tested, it was not connected (neither was it for M2)
- [ ] Owner checks by hand: tone of the dialogue, speed of the text, is day 3 too late for the well, menus with the pad.
      Start a new game for it: an old save begins after the arrival
- [ ] Not built: dungeon floors that change with the story, a level 3 of friendship

### M3b: Wishes after M3 (built 2026-12-17)
The owner wanted more people and portraits; Ben sent a list of ten wishes. Where each of them went:

| Ben's wish | Where |
|---|---|
| Watering animation, the can runs empty and is refilled | done here |
| Go into the house | done here |
| A road to a town where one talks to people | done in M3 |
| Harder levels with harder enemies, not just more small ones | first step here; more enemies in M5 |
| Skill tree, more weapons | first choices in M4, full set after the M5 demo |
| More bosses | M5 the first, M7 three more |
| Extend the farm, things to build, pets | first change to the farm in M5, more land, building and pets in M6 |
| Main story | through the well in M3, finish act 1 in M5, acts 2 to 4 in M7 |

- [x] Tobias, Dr. Aas, Mayor Quill and Wick stroll about (`Walker` in `core/world`), and so does a cat. Each has first
      talks, an errand and two levels of friendship. Their help at level 2: a can for 20 plots; only a quarter of the
      loot lost on death; 10 coins every morning; 1 compost every morning
- [x] Portraits in conversations (placeholders, 128 x 128), by the speaker's name in `talk_box.gd`
- [x] Can for 12 plots, filled at the pond on the farm; Ben tilts it while watering
- [x] The inside of the house: he wakes up and sleeps there; stove, table and books can be looked at
- [x] Replacement art for all nine dialogue portraits and the house interior, four-direction town walkers,
      the cat, and Ben's four-direction watering animation
- [x] Cellar levels 1 to 3: 40 % more health and damage per level, one more attacker at a time, spuds and puffballs, more
      ore. Coming home from the third room opens the next one. Bot that rolls: 3.0, 3.0 and 2.2 of 3 rooms; one that
      never rolls: 2.9, 2.1 and 0.7
- [x] 75 core tests, smoke test extended, save version 3
- [ ] Owner checks by hand: is 12 plots the right size for the can, is the way to the pond short enough, are levels 2
      and 3 hard in a fun way, can people be caught while they walk
- [ ] Retroid: not tested

### M3c: The first three days

- [x] Let the right stick or mouse select a neighboring plot without moving Ben. Mark the selection with
      corner brackets and tint watered ground with soft edges so the soil texture shows through.
- [ ] **First playtest, before changing anything.** Give the player the pad and no directions. Note real minutes
      to first harvest, Lunch, first fight and first return. Write down the first time they ask for help and what
      they think will happen if they sleep. Cover the outstanding M2, M3 and M3b hand checks above.
- [ ] Repeat on the Retroid. Check prompts, text speed, catching walkers, refilling the can, steering the winch
      and picking food under pressure. Record pad and sound feedback separately from automated tests. Follow
      `AGENTS.md` for sleep and verification after each device test.

**Two routes verified in the headless simulation, 2026-12-17.** Both start with four ripe carrots, three sprouts,
eight seeds and 30 coins. Harvest, plant and water on day 1. Meet Grete, Iwan and Marta. On day 2 follow the
footprints, meet Lunch and ask Iwan about the well. In both routes sell Lo's prize cabbage for 20 coins
and collect the winch parts from Marta.

| Route | What makes it work | At the well |
|---|---|---|
| Lo first | Keep four carrots. Lunch takes one. Harvest three, show Lo all six, give Iwan three for 40 coins. | Day 2, 90 coins, 3 carrots |
| Soup first | Give Iwan three on day 1. Lunch takes the last one. Harvest three, refill and water on day 2. Pick eight more on day 3 and visit Lo. | Day 3, 90 coins, 11 carrots |

Buying a pack of five carrot seeds costs 15 coins. That leaves 75 of the 80 needed up front. On the soup route
selling the surplus carrots at the cart pays for the repair and leaves three for the fight.

- [x] Turn both routes into tests in `tests/test_story.cpp` using real plots, trade and sleep. Check that Ben
      enters with food. Done 2026-12-17: `the_well_opens_on_day_two_when_lo_sees_the_carrots_first` and
      `..._on_day_three_when_the_soup_comes_first`; the second also buys a pack of seeds and sells the surplus.
      The table above held exactly. The smoke test still uses `farm.cheat()`.
- [x] Fix `footprints` in `godot/story/act1.story`. With exactly one carrot, taking it also triggers the missing
      bread line. Done 2026-12-17: the node branches with `goto` (`footprints_carrot`, `footprints_door`);
      `the_thief_takes_a_carrot_or_the_bread` tests 0, 1, 2 and 7 carrots and a reload of that morning.
- [x] Let players follow wet, three-toed prints from the kitchen to the well. Play the clonk before the first
      line of text. Done 2026-12-17: `GroundFx.trails` from the stove to the door and from the house to the
      well until Lunch is met, drying over the day; the story's new `sound clonk` plays and the text waits
      half a second. The footprints goal now comes first in the corner, above any errand.
- [ ] Playtest: do they find Lunch? Do they notice the prints without the goal?
- [x] Make the first goal match the starting bag. Point to the ripe row, then to Grete at the cart. Distinguish
      the current errand from optional chats in the crowd. Show counts in the journal and make it clear that
      Lo only looks at the carrots. Flag a sale that would leave Ben short for an errand or sell his last meal.
      Done 2026-12-17: goals can show values (`{carrot}/3`), there is a value `ripe`; `chat` lines give a faint
      bubble with dots, `news` the exclamation mark; `need` lines make the cart say "short for Lo's bet", and
      selling the last carrots or peppers after the well says "no food for the cellar".
- [x] Replace the remaining Pillow-generated game sprites, including the town and farm art, combat props, launcher,
      watering-can icon and Lunch's idle sprite. The fallback tools write previews outside the Godot project.
- [ ] If the wait for combat drags, try a short optional lesson with Marta on day 1. Hitch to a fence post,
      pull a turnip into a swing in the training room, return to the same day. Keep the mystery of the well.
- [ ] **Owner check.** Can a new player open the well unaided, explain why Marta helped and choose what to
      plant after the first run? Record the sticking point, change one thing and repeat that stretch.

### M4: Two ways to fight

Start with Ben's skill tree and second weapon. Use the same enemies and seed to find out what each choice changes.

- [x] **Scythe and hammer.** Built 2026-12-17. Weapons are a table in `combat.h` (`kWeapons`: swings, combo length,
      charge time); the scythe's numbers are unchanged. The hammer: two blows of 12 and 14 steps wind-up, 45 degrees to
      each side, 24 and 30 damage, enough poise to go through a spud's lid. What it hits flies (`Enemy::flung`) and hurts
      the first enemy it crashes into, or itself against a wall (14). The heavy blow comes after 34 steps of holding,
      all round. The roll still breaks off every blow. Marta lends it in `marta_hammer` right after asking for the ore
      (a goal and a mark point to her); the bag (Y) chooses which weapon goes into the cellar. In the training room the
      rack (`i`) swaps it for free and starts the waves again. Sounds `heave` (lifting), `smash` (it lands, also on
      nothing) and `crash`; dust and shake on impact. Generated `hammer.png`; Ben uses the big-swing poses for it.
      Bot in training: rolling 12.8 waves with the scythe, 11.3 with the hammer; never rolling 7.5 and 7.3. The bot
      does not aim enemies at each other, so this only says that neither weapon is useless
- [ ] Owner checks by hand: does the hammer feel heavy but not sluggish, can one see what it will hit, is knocking a
      spud into a turnip something one does on purpose? Then compare both in the cellar
- [x] **First skill point.** Built 2026-12-18. All three change what happens when the rope *lands*: a pulled enemy
      arrives, or Ben reaches a post or a heavy enemy (`World::land`, numbers in `combat.h`). **Blade:** a quick cut
      (swing `kCut`, 18 damage, 2 steps wind-up) at what he caught, or at the closest enemy in front; none at an empty
      post. **Ward:** shoves back what is close (poise 40) and stops the next blow within 75 steps; who struck it
      staggers. A blue ring at his feet and a bar under the rope show it. **Wild:** roots hold everybody within 48 px
      for 100 steps (`EnemyState::Rooted`: no walking, no attacks; hits, knock-back and the hammer's fling still
      work). None depends on the weapon. The point comes with the first cleared room, also when Ben dies afterwards
      (`Setup::cleared`, flag `skill_point`). The story tells it once he is home (`skill_point`, also after a
      defeat, the morning after); the bag (Y) chooses. Dr. Aas makes him forget it for 15 coins (`aas_unlearn`), and
      the point is free again. At the banner (`n`) in the training room each skill can be tried for free, with
      either weapon; the HUD names it beside the rope. Sounds `brace`, `guard`, `root`.
      Bot that ropes whoever stands 50 to 120 px away, 16 seeds, training: scythe 13.6 waves without a skill, blade
      13.5, ward 14.0, wild 14.1; hammer 12.3, 12.3, 13.5, 12.0. The bot does not play to a skill (it never waits for
      the roots or stays in the guard), so these only say that none costs more than 5 % and none simply wins. Roots
      leave a cask that is stunned against a wall alone, so it keeps taking double damage
- [ ] Owner checks by hand: is a skill visible enough to be noticed without being told, does each one change how
      Ben uses the rope, is Ward too safe with the hammer (it gains the most), are the roots readable as "held"?
- [x] **One hard choice on the way home.** Built 2026-12-18. When a room is clear a box above the prompt says what
      he carries and what he keeps if he falls, health and carrots, who waits behind the door (and the chest's ore
      before the last room) and whether the ore is enough for Marta's next level. After a defeat: what he kept, and
      a clue to what finished him (`World::last_hurt_by`, texts in `main.gd`). **Practise first** (X) goes to the
      training room with waves of that kind alone (`Setup::practice`); the loss is settled before, and leaving the
      training room ("Home to bed") ends the day as waking up would
- [x] Carry weapon type, level and skills through `Farm`, `Setup`, training, room changes and replay. Read v1–v3
      saves as scythe owners with their upgrades intact. Add a save fixture and replay checks for each new format.
      Weapon type done 2026-12-17: save version 4 (`held`), `tests/saves/v4.txt`, `Setup::held` (last field, so the
      older brace initialisations still fit), the replay's `setup` line has it as last number (missing: scythe).
      Skills done 2026-12-18: they are flags, so the save format stays at version 4 (no new fixture); a save with a
      deeper level open gets the point it earned before there were points. `Setup::skill`, `practice` and `cleared`
      follow `held` in the replay's `setup` line, each optional; tests read a ten-number line as before
- [ ] **Playtest.** Face a swarm, a spud and a cask with both weapons. Can Ben demonstrate a different tactic
      with each and say when he'd switch? Compare rooms cleared, hits to stagger and damage taken with the same
      food and upgrades. If one always wins, change its reach or timing first.

### M5: The Root Cellars and the morning after

#### M5a · Build the boss in one room first

- [x] **The Rootmother.** Three phases in `core/boss.cpp`, tuned in `combat.h`.
  1. **Burn two roots.** A root tracks Ben, locks its aim and lashes down. The brazier sparks when it lies in
     the lash's path. The root catches fire from the coals. Cold cuts grow back and burning cuts stick.
     A root left on the floor sweeps back towards Ben. Dodge across it or Hitch to a post.
  2. **Cross the last two roots.** The first braided root pins itself to the floor while the second takes aim.
     A crossing makes a knot. If either root is burning, the fire spreads and Ben has 4.5 seconds to break the knot.
     A cold knot or a missed crossing resets the pair, preserving the first two cuts.
  3. **Harvest her.** The basket breaks and reveals a turnip-like crown. A swing sends her underground briefly.
     Hitch to the leaves to pull her out. Ben has five seconds to hit her upside down, and damage carries across
     pulls. Victory reveals the living wood and supper list in the room. M5c gives those items their story use.
  Both starting weapons won 10 of 10 bot runs without food, skills or upgrades. The core tests also check the
  phase order, the need to use Hitch and replay determinism.
- [ ] Playtest each discovery without directions. Watch whether players see the coal sparks, read the crossing
      preview and recognise the leaves as a Hitch target. Check the bash and dodge timing with both weapons.
- [x] Let Iwan show Ben how to turn a home-grown pepper into oil at the stove. Try a flask with three charges.
      An oiled strike can ignite a root. The last two roots still need to cross, and the leaves still need Hitch.
      Built 2026-12-18. Once her floor is open (`depth>=4`; until 2026-12-24 it was floor 3, with the snag), Iwan has news (`iwan_oil`): Odette
      fetched a flask of his pepper oil every autumn, "for the roots". It sets `oil_known`; the stove at home
      (`house_stove_oil`) then turns one pepper into a full flask (`Item::Oil`, the item counts charges, at most
      `kOilCharges` = 3; a part-full flask is topped up). In the cellar the flask is a third slot beside the food
      (`Food::Oil`, button `kOilBlade`, D-pad up like eating), shown once Iwan told the recipe or Ben carries oil.
      One charge oils the blade (`Setup::oiled`, kept into the next room); the next strike that meets a root lying
      on the floor sets it alight (`World::oil_root`: Recover, the start of Sweep, Pinned, and a cold knot, which
      lights both roots), event `Ignite` with value 1. Oil on oil, or with an empty flask, does nothing. A pinned root
      that burns still blocks: the roots must still cross, and she still needs Hitch. The flask is equipment: a defeat
      keeps what is left. Look: embers and a small flame at Ben's hand, an orange cut, the flask beside the pepper in
      the HUD; the icon is column 8 of `items.png` (`oil_flask` in `make_farm_art.py`; the coin moved to column 9).
      Her fight from training takes a full flask if Ben owns oil; `boss_shots.gd ... oil` shows a bot using it.
      Tests: `oil_goes_on_the_blade_one_charge_at_a_time_and_never_twice`,
      `an_oiled_strike_sets_a_snag_root_alight_without_a_brazier`,
      `an_oiled_strike_lights_a_pinned_root_but_the_roots_still_have_to_cross`,
      `iwan_shows_ben_the_pepper_oil_once_her_floor_is_open_and_the_stove_fills_the_flask`, smoke test `check_cellar`
- [ ] Owner checks the oil: is three charges for one pepper too generous (she has four roots and one knot), does
      the oil make her braziers pointless, is the flame at Ben's hand visible enough on the Retroid, should Iwan tell
      it as soon as her floor is open (as now) or only after a defeat by a root?
- [x] Try the fight from training during development: "Debug: fight the Rootmother" in the training room's pause
      menu, or F6; her pause menu has "Fight her again", "Back to the training" and "Back to the farm". Takes the
      weapon and skill of the training room. `godot/tools/boss_shots.gd` saves pictures of a bot fighting her.
- [ ] Retroid: not tested. Check frame times with four roots and their flames, and the warning colours on its screen.

#### M5b · Make every floor teach something

- [x] Turn the three selectable levels into the first three floors. Keep one descent a day, a way home after
      each cleared room and a choice of unlocked floors at the well. Map old `depth` to the same unlocked floor.
      Keep the current unlock on returning from the last room of floors 1–3. Clearing floor 4 opens the boss
      room immediately and on later days, even after defeat. Check retreat, defeat and victory separately.
      Built 2026-12-18. `kFloors` in `combat.h`: per floor a strength (`level`: health, damage and attackers as the
      old levels did) and its rooms, each with its map, waves (0: clear once what waits in it is gone), roots in the
      floor, a boss mark and food for the chest. `depth` in the save and the `Setup` is the floor now, with the same
      numbers, so the save stays at version 4. `next_room()` in `farm.h` leads on: after the last room of floor 4,
      down to her (`cleared` starts again at 0 there). `Farm::end_run` opens floors 1–3 as before; floor 4 cleared, or
      any run that reached her, opens floor 5 also after a defeat; beating her sets the flag `beat_rootmother` (for
      M5c). The map names come from the core (`WorldSim.get_room_map`, `get_next_map`). Roots, snags and the
      Rootmother keep their own health and damage on every floor; her floor has strength 0, as she was tuned.
      Tests: `the_cellar_opens_floor_by_floor`, `a_door_leads_to_the_next_room_and_from_floor_four_down_to_her`,
      `cellar_rooms_have_all_they_need` (every room of every floor against its map), smoke test `check_levels`

| Floor | What the player learns |
|---|---|
| 1 | Pull a turnip, bat back a seed, dodge a cask into a wall. Leave space to see each trick. |
| 2 | Get behind a spud or break its guard. Turn a puffball's burst against it. |
| 3 | All five kinds together, stronger. |
| 4 | The same, and an extra fight for supplies. |
| 5 | The Rootmother combines fire, crossing roots and Hitch. |

- The floor and walls have their own tile atlas on each depth: original stone, damp slate, mossy stone,
  sandstone, and root-threaded earth. Shuffled layouts use the atlas for the depth they appear on.
  The deeper atlases are generated by `tools/art/make_cellar_floors.py`.

- [x] **The snag** (built 2026-12-18, on no floor since 2026-12-24: the owner wants roots that lash only in the
      Rootmother's fight. Its code, art and the maps `roots_1` and `roots_2` are still there for the tests): a stump in the floor (`^`, solid) with one root that
      behaves like hers: it waits until Ben comes within reach, rises, lashes, lies there, sweeps back; cut cold it
      grows back, cut while it burns the snag dies (4 ore). Snags on `=` are one enemy, braided: their roots lash in
      pairs like hers when she is fierce, and only a burning knot kills them. `EnemyKind::Snag` owns its roots as she
      does (`World::owner_of`, `paired`, `step_owner` in `boss.cpp`); BossView draws stumps (charred when dead) and
      roots without a basket. No art of its own yet: the stump is drawn in code from `root.png`.
- [x] Fixed order (built 2026-12-18; since 2026-12-24 `cellar_2` and `cellar_4` with two waves each stand in for
      `roots_1` and `roots_2`, so the numbers for floors 3 and 4 below are old). Floors 1 and 2: the old levels 1 and 2. Floor 3: `cellar_1`, the quiet room
      `roots_1` (one snag, one brazier, Ben enters out of its reach), `cellar_3`. Floor 4: `roots_2` (two braided
      snags, braziers between them, three posts), then `larder` (two waves, its chest holds 2 carrots and a pepper
      besides the ore), whose door leads down to her. Floor 5: `rootmother` (it has a rope up now, for after the win).
      Bots: floor 1 rolling 3.0 of 3 rooms, never rolling 2.9; floor 2 3.0 and 2.1; floor 3 2.8 and 1.1 (it was 2.2 and
      0.7 with three wave rooms); floor 4 2.0 of 2 and 1.7. The root bot (`bf_test::root_input` in `tests/bot.h`, her
      bot made general) clears both root rooms 10 of 10 with both weapons and without a hit: it reads the warnings
      perfectly, so this says only that the rooms can be solved
- [ ] Owner checks by hand: does she teach fire and crossing roots on her own, now that no floor prepares for it
      (the death clue names the brazier), is the larder an "extra fight for supplies" or should it be a side
      room one may skip (not built: today it is on the way), is floor 4 too easy after floor 3?
- [x] Play the rooms in a fixed order first. Then shuffle hand-made rooms by seed, keeping introductions before
      combinations. Test spawn space, reachable exits, useful posts and replays across seeds. Compare the bots'
      rooms cleared with M3b.
      Built 2026-12-18. What waits in a room stays where `kFloors` puts it, so every floor still introduces before it
      combines; the walls, posts and gates around it change. Rooms that hold only waves (`shuffles` in `combat.h`)
      take a layout from `kLayouts`: `cellar_1` to `cellar_3` and two new ones, `cellar_4` (four posts round a
      drain) and `cellar_5` (Ben comes down on the left, the gates are on the right). Roots, the larder and her keep
      their rooms. `Setup::layout` seeds the shuffle (`room_map` in `farm.h`, no layout twice on a floor); 0 is the
      fixed order. `Farm::begin_run` shuffles a floor only once it is passed (below `depth`), by the day, so the first
      visits are as built and a reload in the morning finds the same rooms; the save did not change. Every layout has
      a door in its top wall; `shape_room` makes it the chest where no door leads on (cellar_3 had a chest of its own
      before). `FarmSim.get_first_map(depth)` names the first room, `WorldSim.get_next_map` follows the layout.
      Replays write the layout after the oil. Bots, 40 runs, in order and shuffled: floor 1 3.0/3.0 and 3.0/3.0,
      floor 2 3.0/3.0 and 2.1/2.0, floor 3 2.8/2.8 and 1.0/1.1 (rolling, never rolling). Pictures: `room_shots.gd`.
      Tests: `cellar_rooms_have_all_they_need` (now over 40 layouts too),
      `every_layout_has_room_to_come_up_to_reach_and_to_hitch` (gates with space, not near Ben, everything reachable
      from the rope, posts free all round), `shuffled_rooms_keep_what_waits_in_them_and_change_by_day`,
      `a_floor_is_in_order_until_it_is_passed_then_shuffled_by_day`, `shuffled_rooms_can_be_replayed`,
      `shuffled_floors_are_about_as_hard_as_the_fixed_order`, smoke test `check_levels`
- [ ] Owner checks shuffled floors: do they feel new or only rearranged (then: more layouts, or shuffle the order
      of rooms that teach the same), is `cellar_5` fair with the gates far from the rope, should the newest floor
      shuffle too once it has been cleared once instead of once it is passed? In playtests, watch for deaths where
      the player couldn't see the next hit coming. Retroid: `cellar_5` is the widest room (36 tiles), check its camera.

#### M5c · Give the win a morning of its own

- [x] Bring home living wood and the supper list. Let Wick recognise the handwriting. Give Iwan a different
      response if he already told Ben about the list over stew. Keep the reason Ben fled open.
      Built 2026-12-18. The story's node `basket` is told once Ben is home after her (after climbing up, else the
      next morning; `told_basket`), so a second win brings nothing: it sets `living_wood` and `supper_list`. Goals
      lead to Iwan (`iwan_list`; with `stew_done` he knows the list from his wall, `iwan_list_known`), who sends Ben
      to Wick (`wick_list`): the muddy hand is Wick's, Lunch carried the food down through the keyhole. Shown to Wick
      first, Iwan does not send Ben there again. Nobody says why Ben fled.
- [x] Plant the wood by the field, sleep, then cut a gate for Lunch on the pond side. It also shortens the
      refill trip. Show Lunch using it and leave the gate in place on later mornings. Test sleeping before
      planting, reloading after growth and beating the boss twice. Keep the story rewards safe and unique.
      Built 2026-12-18. The field's fence has a broken stretch on the pond side (`-` in `farm.txt`, solid: the
      brambles hold it up, Lunch slips under). The story's node `fence` plants the wood there (`wood_planted`);
      `Farm::sleep` grows it (`fence_grown`), and `shape_farm` (core) turns the stretch into a hedge (`)`, solid,
      the rope holds on to it) and, with `gate`, its middle tile into the gate (`/`). `main.gd` loads the farm through
      `FarmSim.shape_map`, so the hedge and gate come from the save's flags. The morning after the growth
      (`morning_hedge`) Lunch sits outside with a spoon; cutting the gate (`fence_cut`, event `gate`) builds the farm
      again and Lunch hops in through it (`MapView.lunch_through_gate`). From the field's east edge to the pond:
      21 tiles round the field, 7 through the gate. The five-frame hedge atlas shows the broken fence, planted wood,
      grown hedge, open gate and Lunch's spoon. Use `hedge_shots.gd` to capture the stages.
      Tests: `the_morning_after_the_rootmother_grows_a_hedge_and_lunch_gets_a_gate`,
      `the_hedge_shuts_the_field_and_the_gate_is_the_short_way_to_the_pond`,
      `iwan_knows_the_supper_list_and_wick_wrote_its_last_year`, smoke test `check_hedge`
- [ ] Owner checks by hand: is the broken stretch noticed before the wood comes (it only says "look at the
      fence"), does Lunch outside the hedge read as shut out (the spoon is small), is cutting the gate one job too
      few to feel like "changing a place", should Lunch also walk through the gate on later mornings?
- [x] Give the demo its own sound and art pass. Hear a spoon clink below the well, let the farm music fade
      on descent and bring it back at the gate. Prioritise Lunch, the changing fence, faces and boss cues.
      Art: done by the owner (2026-12-18: `snags.png`, `woodland.png`, the hedge, shelves, furniture, items).
      Sound, built 2026-12-18. New sounds in `make_sounds.py`: `spoon` (Lunch's spoon on its lid), `spoon_far`
      (a bowl far down, each tap echoed twice by the shaft), `grow`, `snip`, `gate` (a latch and a rising figure on
      the piano, `Sfx.STINGS`) and `lock`. `Sfx.play` takes a gain for what is far away.
      - Below the well: on the farm somebody eats from a bowl, every 6 to 13 seconds, heard within 8 tiles of the
        well and fainter with distance (`Main._clink`); the story plays it where it says so (`well_lunch`, and
        before the bowl comes back up in `well_repaired`).
      - Music: `Music.play(song, room, fade)` fades out what plays, waits for the stream's buffer and 1.2 s of
        silence, then fades the new song in over 3 s. Down the well and up the rope (`CLIMB_FADE`).
        `Music.set_level`: the farm is quiet while the hedge shuts Lunch out; cutting the gate brings the music
        back over 4 s, lively (`GATE_SWELL`), under the `gate` figure.
      - Lunch: while it sits outside the hedge it taps its spoon every 3 to 6 seconds (heard within 8 tiles: it
        leads to the hedge); a clink when it hops through the gate (`MapView.lunch_through_gate(arrived)`); the
        knock on its lid is the saucepan's `clonk`.
      - The fence: `rustle` as the planted buds turn, `grow` in the night it becomes a hedge, `snip` for the gate.
      - Boss cue: `lock` the moment a root stops following Ben and its band on the floor turns bright
        (`BossView.locked`), in her room and in snag rooms. It was the one warning without a sound.
      Smoke test `check_hedge` checks the quiet farm and the music coming back.
- [ ] Owner listens: is the spoon below the well heard, and is it a mystery or a nuisance (it plays every
      day, also once Lunch is known)? Is the silent farm on the hedge morning noticed as Lunch's absence, or does
      it sound broken? Is the fade on the way down too long before the first wave (about 1.2 + 0.5 + 1.2 s of
      quiet)? Is `lock` heard over a busy fight, and is it too much with two braided roots?
      Replaced the hedge stages and spoon, cellar snag stumps, pepper-oil icon, and interior furniture atlases.
      Broke up the farm's tree line with groves, thorn thickets, and ferns. The new thicket tiles keep the same blocked footprint as the trees they replace.
- [x] **Gate — a demo we would show to others.** Watch a first-time player on Windows and one on the Retroid.
      Can they choose supplies, risk another room, learn from a loss and spot what changed at home without help?
      After they let Lunch through, stop giving objectives. Write down what they choose to do next and what they remember.
      The owner decides if act 1 passes. **Passed by the owner's decision (2026-12-18)**, without the recorded playtest:
      work goes on with M4's expansion; the playtests and owner checks of M5 stay open.

#### After the demo passes · Expand M4 in small batches

- [ ] Add experience, sword, spear, the rest of the three branches, eight skills with variants and four equipped
      slots. Test each addition against an existing room where it should change the player's approach.
      Batches: 1. sword and spear (built), 2. experience and more skill points (built), 3. a second skill per branch on R2 (built),
      4. variants and the other slots (built), 5. special attacks per weapon (the first of each built, below).
- [x] **Sword and spear** (built 2026-12-18). Both are rows of `kWeapons` in `combat.h`, each with one thing of its own,
      as the hammer has its fling. **Sword** (`Swing::interrupt`): quick and narrow (2 steps wind-up, 60 degrees to each
      side, 10, 10, 15 damage, heavy a lunge of 30). A blow that lands in the last `kAimLockSteps` of an enemy's windup,
      when it no longer turns after Ben, breaks the attack off: full poise, so it staggers, also a cask before it rolls
      and a spud through its lid (event `Interrupt`: "broken", sparks, the `guard` sound). Earlier it is an ordinary
      blow. **Spear** (`Swing::tip`): two thrusts of 14 with 52 px reach in a line 22 degrees to each side, so they hit
      all on it; what the outer `kTipDepth` (20 px) of the reach hits takes half as much again: a turnip at the tip falls
      in one thrust. The heavy one runs forward through the line. `PlayerView` pushes the spear forward as it strikes.
      **Where from:** Marta forges both at the anvil once she has lent the hammer, 10 ore and 40 coins each (cheaper for
      her friends; `kForge`, `Farm::forge`, flags `sword` and `spear`, so the save stays at version 4). Her upgrades
      count for all of them. The bag (Y) lists every weapon he has; the training room's rack goes round all four for free.
      Art: replacement `sword.png` and `spear.png` follow the weapon brief in `design/art-wanted.md`.
      Bot in training (8 seeds), rolling: scythe 12.8 waves, hammer 11.3, sword 13.6, spear 13.7; never rolling: 7.5,
      7.3, 10.7, 7.8. The sword's parry stands in for the roll: a bot that swings non-stop lands it often. With the
      rope and a skill all four lie between 12.0 and 14.9. Rootmother: 10 of 10 with each weapon (sword 39 s, spear 41 s,
      scythe 66 s); both root rooms 10 of 10 with each. The bot keeps the spear's reach (it stands at `reach - 8`).
      Tests: `the_sword_stops_a_cask_before_it_rolls`, `the_sword_strikes_through_a_spuds_lid_just_before_it_attacks`,
      `the_sword_does_not_break_what_is_not_winding_up`, `the_spear_reaches_further_and_its_tip_hits_harder`,
      `the_spear_is_narrow_but_hits_everything_along_its_line`, `every_weapon_carries_the_bot_through_the_training`,
      `marta_forges_a_sword_and_a_spear_once_she_has_lent_the_hammer`; smoke test: the rack, the anvil
- [ ] Owner checks the sword and the spear: can one see the moment for the sword's parry (only the windup's glow
      shows it now; a flash at the lock would be the next step), is it too forgiving for somebody who mashes the button
      (narrow the window), does the spear's tip change where one stands, against an onion and a swarm? Is 10 ore each
      right, and should the story say that Marta forges them (now only the anvil does)?
- [x] **Experience and R2** (built 2026-12-18, the owner chose new skills on R2 for the extra points). Each kind
      that falls gives experience (`kXp`: turnip 2, cask 6, onion 3, puffball and spud 4, a root 3
      as it burns, a snag 12, the Rootmother 60); the run's
      experience comes home also after a defeat (`Farm::end_run`). Levels at 80, 200, 360, 560, 800, 1100, 1450, 1850
      (`kLevels`); each level is a skill point. Points = the old `skill_point` + level - skills learned on both buttons.
      Save version 5 (`xp` line, fixture `tests/saves/v5.txt`); the skills are flags (`skill_counter`, `skill_bash`,
      `skill_spores`), which one is on a button is a `use_` flag; the bag shows the level and opens the skill list
      (three for the rope, three for R2; learning one puts it on). Aas's unlearning clears both kinds.
      **R2** (button `kActive`, a pause of `kActivePause` = 2.5 s after each use): **Counter** (Blade): 0.4 s ready
      stance; a blow then is not taken, the attacker staggers and a quick cut answers it. **Bash** (Ward): a shove,
      60 degrees, 40 px: 6 damage and full poise, so a rolling cask stops and a spud's lid does not help; roots do not
      care. **Spores** (Wild): a cloud 44 px ahead for 4 s; nothing in it starts an attack, and one winding up in it
      fizzles. Effects: the counter's closing ring, the bash's shock ring, spore puffs, "fizzled"; the HUD has an R2 bar.
      Bot in training (8 seeds, rolling, scythe; the bot presses R2 at the attacker instead of rolling when it is
      ready): without 12.5 waves, counter 13.0, bash 12.2, spores 12.7. Never rolling the bot never sees the attack, so
      all four are 7.5. Tests: `counter_takes_no_blow_and_answers_with_a_cut`, `bash_stops_a_rolling_cask_and_goes_through_a_lid`,
      `spores_make_an_attack_come_to_nothing`, `what_falls_is_experience`, `r2_and_experience_are_in_the_replay`,
      `every_r2_skill_helps_the_bot`, `experience_comes_home_also_after_a_defeat_and_every_level_gives_a_point`,
      `points_buy_skills_for_both_buttons_and_the_bag_chooses_which_is_on_them`; smoke test: banner, R2, skill list.
- [ ] Owner checks R2 and levels: is the first level (80, about two good runs on floor 1) too soon or too late?
      Does the counter's window (0.4 s) feel fair, and should it answer seeds by throwing them back? Is the bash too
      strong against casks (it ends their whole threat)? Do the spores read as a cloud on the Retroid's screen? Should
      a level be said at home only, or also in the cellar when it is reached (now: at home, after the climb or a defeat)?
- [x] **L1, L2, a third move per branch, rank 2** (built 2026-12-18; the owner chose free slots with three new moves,
      and rank 2 as a choice of two that the bag swaps for free). **Slots:** R2, L1 and L2 are equal: any learned move
      goes on any of them (`Setup::slots`, buttons `kSlotButtons`), each with its own pause (`kActivePauses`: 2.5 s, 6 s
      for Thorns, 7 s for Seedling). A move put on a slot swaps places with what was there; learning one puts it on the
      first free slot. **New moves:** **Bleed** (Blade): a quick notch (swing `kNotch`, 8 damage); the wound takes 3
      every half second for 4 s (`Enemy::bleed`), so a turnip falls to the notch and its wound; roots do not bleed.
      **Thorns** (Ward): for 3 s whoever strikes Ben in close combat takes 16 and is shoved off; he still takes the blow.
      **Seedling** (Wild): a sprout 24 px ahead grows for half a second, then bites the closest enemy within 40 px every
      0.75 s (8 damage, a turnip reels) for 6 s (`World::sprouts`). **Rank 2** (a second point; `Variant`, flags
      `rank_<name>` and `alt_<name>` for B): rope: Blade A *Double cut*, B *Wide cut* (all round, `kWideCut`, also at
      an empty post); Ward A *Long guard* (2.5 s), B *Wide shove* (60 px, what it shoves reels); Wild A *Deep roots*
      (twice as long, `Enemy::hold`), B *Wide roots* (80 px). Moves: Counter A *Riposte* (two cuts), B *Patience*
      (twice as long); Bash A *Charge* (runs twice as far, safe while it runs, 12 damage), B *Ring* (all round);
      Spores A *Thick* (60 px), B *Lingering* (8 s); Bleed A *Deep wound* (8 s), B *Spreading* (when one falls, those
      within 40 px bleed); Thorns A *Bark* (blows cost half), B *Bramble* (also pricks who stands within 28 px every
      half second); Seedling A *Quick* (bites twice as often), B *Old growth* (12 s, so two can stand). Flags only, so
      the save stays at version 5; `clear skills` in the story forgets all of it (Dr. Aas). Replays write L1, L2 and
      the variants after the experience; older ones read as none. **Bag:** one line per skill (where it is, its rank);
      choosing one opens its page: learn it, which button, rank 2 A or B. **Banner:** a list of his own skills and all
      nine, each at rank 1 or either variant. HUD: a bar per filled slot, a green bar while the thorns last. Effects:
      blood drops on a wounded enemy, spines round Ben, a sprout with leaf jaws, sounds borrowed (`snip`, `rustle`,
      `plant`); no new art or sound yet.
      Bot in training (16 seeds, R2, rolling): without 12.5 waves, counter 13.0, bash 12.2, spores 12.7, bleed 13.3,
      thorns 12.5, seedling 13.4; never rolling 7.5 without, 8.7, 8.8, 8.4 for the new three. Variants (8 seeds, rank 1
      / A / B): counter 13.1/13.1/13.2, bash 11.8/12.3/13.1, spores 12.7/13.3/12.8, bleed 13.7/13.2/13.3, thorns
      12.7/12.7/12.7, seedling 13.6/13.7/14.8; with the rope blade 13.5/13.6/13.7, ward 14.0/13.8/14.0, wild
      14.3/14.0/13.6. The bot does not play to a variant (it never stands in Thorns on purpose), so these only say
      that no variant costs it more than 10 %. Charge first cost it 2 waves (it ran into the next blow) until it was
      made safe while running and no longer than the plain bash. Tests: `bleed_notches_and_the_wound_finishes_a_turnip`,
      `a_spreading_wound_passes_to_those_close_when_one_falls`, `thorns_prick_whoever_strikes_and_bark_halves_the_blow`,
      `a_seedling_sprouts_and_bites_what_comes_near`, `three_buttons_each_with_its_own_pause`,
      `rank_two_variants_change_the_moves`, `rank_two_variants_change_what_the_rope_does`,
      `slots_and_variants_are_in_the_replay`, `no_variant_costs_the_bot_anything`,
      `three_buttons_hold_any_moves_and_a_second_point_makes_a_skill_rank_two`; smoke test: banner list, L1 and L2, bag pages.
- [ ] Owner checks L1, L2 and rank 2: are three moves at once too much to keep in mind on a handheld, or the right
      amount? Which variant is never chosen (that one needs a better idea)? Is Bramble readable (who is pricked), and
      is a sprout read as Ben's and not as an enemy? Should Charge go through enemies instead of stopping at them?
      Does the bag's page per skill feel quick enough, and should the banner remember the last skill tried?
      Sounds and art for the new moves are borrowed or drawn in code: add them to `design/art-wanted.md` once kept.
- [x] **Special attacks, the first of each weapon** (built 2026-12-18; the owner chose: the heavy attack's variant,
      mastery by use, a bar filled by hits, one special per weapon first). **Learning:** the damage a weapon's blows deal
      is its mastery (`Setup::mastery` in a run, `Farm::mastery` at home, also after a defeat; save version 6, a line
      `mastery scythe 1200` per weapon above 0, fixture `tests/saves/v6.txt`). At `kSpecialMastery` (2400) he knows its
      special; Dr. Aas's forgetting does not touch it. Counted by damage, not by blows: by blows the hammer took three
      times as many runs as the sword. Bot on floor 1: 813 a run with the scythe, 993 hammer, 814 sword, 964 spear, so
      2.4 to 3.0 runs (`a_special_takes_a_few_runs_on_the_first_floor_with_any_weapon`). Home says "The scythe's
      Whirlwind! See the bag"; the bag shows how far it is learned, or how to make it. **The bar:** the weapon's own blows
      fill it by their damage before the weapon's level (`kPowerFull` = 160, about a room of floor 1); not the skills'
      cuts, not the special. Empty in every room. **Making it:** with the bar full, the heavy attack held `kSpecialHold`
      (6 steps) past its charge glows gold (`SpecialReady`); letting go makes the special (`Special`), and the bar
      empties. Let go at the first glow, it is the plain heavy attack. In the training room every weapon's special can be
      tried (`load_training(..., special)`), and the pause menu can fill the bar in debug builds.
      **Whirlwind** (scythe): 96 steps of spinning, a turn all round every 12 (40 px, 10 damage, poise 24, little
      knock so they stay close); he walks at half speed with it; a roll ends it. **Earthquake** (hammer): 16 steps
      raised, then a crack runs 8 px a step up to 112 px or a wall; what is within 14 px of it takes 22, full poise (so a
      spud's lid does not help, a cask reels) and is flung like the hammer's blows. **Flurry** (sword): three quick cuts
      of 12 (`Swing::breaks`): each breaks off an attack at any time of its windup, and goes through a spud's lid.
      **Vault** (spear): he leaps over the closest one in front (up to 80 px; 40 px beyond its middle, else 64 px), safe
      in the air for 20 steps, and thrusts back as he lands (30, half as much again at the tip, poise 50). Effects: gold
      glow and ring, a ring per turn, a zigzag crack (`GroundFx.crack`), dust at take-off and landing, the scythe spins
      Ben's frames, the vault lifts him off his shadow; sounds borrowed.
      Bot in training (16 seeds, rolling; it uses the special when two are close): scythe 12.5 waves without, 12.8 with
      (9.8 specials a run), hammer 11.7 / 12.1 (3.3), sword 13.7 / 12.8 (12.2), spear 13.2 / 12.7 (5.8). With 24 steps of
      holding all four cost it 10 to 25 %: it stood still in the crowd, so the hold is short now. The bot does not play to
      them (it never saves the vault for a rolling cask), so these only say none costs more than 10 %.
      Tests: `the_weapons_blows_fill_the_bar_and_count_as_mastery`,
      `holding_on_past_the_charge_readies_the_special_only_with_a_full_bar`, `the_whirlwind_cuts_all_round_while_ben_walks`,
      `the_earthquake_flings_what_stands_on_its_line`, `the_flurry_cuts_three_times_and_breaks_any_windup`,
      `the_vault_leaps_over_a_cask_and_thrusts_at_it_from_behind`, `specials_are_in_the_replay`,
      `no_special_costs_the_bot_much`, `blows_of_a_weapon_teach_its_special_also_after_a_defeat`; smoke test: each
      weapon's special in training, mastery in the bag. `godot/tools/fight_shots.gd ... none special` takes pictures of them.
- [ ] Owner checks the specials: can the gold glow be told from the white one on the Retroid, or should the hold be
      longer (24 steps cost the bot a lot; 6 is the minimum to tell them apart)? Does about once a room feel right, and
      should the bar keep what it had from one room to the next? Is the whirlwind fun to steer, or should it pull light
      enemies in? Does the vault feel safe, and is landing behind a cask worth it? Is the flurry too plain beside the
      sword's own parry? Are three runs right for the first special? Sounds and art are borrowed or drawn in code.
- [x] **Critical hits** (built 2026-12-18, the owner's wish): one blow of Ben's in ten (`kCritChance`, drawn from the
      world's dice, so replays keep them) lands half as hard again (`kCritDamage`), from every weapon, special and the
      earthquake's crack. Not for bleeding, thorns, sprouts or a cask's crash, not on a blow a spud's lid stops, nor on
      what cannot be hurt. The core sends `Crit` (its damage) just before the `Hit`; the game plays the heavy hit
      sound, a gold "critical" over the number, a gold burst, ring and flash, and a small jolt.
      Bot in training (16 seeds, rolling) moved by a few tenths: scythe 12.6 waves, hammer 12.0, sword 13.5, spear 13.2.
      Tests: `some_blows_are_critical_and_land_half_as_hard_again` (35 of 400 blows); tests that count damage exactly
      call `World::no_crits()`. The Rootmother's arena tests do too, so their numbers are without crits.
- [ ] Owner checks the critical hits: is one in ten too often to feel special, or too rare to notice? Should the
      hammer's slow blows crit more often than the scythe's quick ones? Is the gold too close to the special's gold?
- [x] **The second special of each weapon** (built 2026-12-24, as the owner decided on 2026-12-18): learned at 6000
      mastery (`kSecondMastery`), and **the bag chooses** which one a full bar makes (flag `second_<weapon>`,
      `Setup::second`; no new save version). Numbers in `kSecondSwings`.
      **Reaping arc** (scythe): one wide cut, 62 px, that pulls light enemies in to 20 px; it comes from behind, so a
      spud's lid does not help. **Hammer throw**: 126 px out or to a wall, and back to his hand, 18 each way, flings on
      the way out; he can walk slowly, and a roll calls it back. **Dash cut** (sword): through the closest one, safe on
      the way, 34 to all he passed, and he turns to their backs. **Skewer** (spear): a run of 108 px that carries the
      first light one; a wall or post pins it for 2 s (`Pin`, 24 more), a heavy one stops him. He is not safe in it.
      Bot (16 seeds, waves without / first / second): scythe 12.6 / 12.6 / 11.8, hammer 12.1 / 11.8 / 12.1, sword
      13.3 / 13.0 / 13.1, spear 13.3 / 12.8 / 12.6. The training room's banner switches between the two.
- [ ] Owner checks the second specials: does each change how a room is fought (the arc against turnips, the throw against
      onions, the dash against spuds, the skewer in a room with posts)? Should the skewer be safe while he runs? Are
      6000 mastery (about seven runs) too many? Sounds are borrowed.
- [x] Upgrades to +10: +50 % each up to +3, then +30 % (`level_damage`), each still saves some weapon a hit on the strongest
      floors. +4 to +10 cost 480 ore and 5650 coins, for the time after about week two, when everything else is bought. One
      rune, for all weapons: **Ember** (`kBurnSteps`, flag `rune_ember`, from +3 on, 40 ore and 500 coins): the last light
      swing of a combo sets them alight, and the fire jumps over. For the bot it changes little:
      floor 3 at +3 clears 2.8 of 3 rooms with and without it.
- [ ] Owner plays with the ember rune: does it make him finish combos and herd them together? Are the prices right?
- [ ] Only then: a second rune, both slots and four loot rarities. Keep or swap should be a quick decision on a handheld.

**Finding what is there (2026-12-25).** A save from the Retroid (day 39) had four unspent skill points, a scythe at +0 and
90 ore. The bag's button is now named wherever the bag is (`<inventory>` in the story, `Controls.fill`), the bag and a page of
controls are in the pause menu, the roll and the heavy attack are shown in a fight until used once (`LESSONS`, flags
`knows_*`), the anvil says how much damage a level gives, and what Ben can afford stands below the goal.
Save version 16 has the time of day: the game is also saved when it is closed (`save_now` in `main.gd`).
- [ ] Watch somebody play for half an hour without help: `design/playtest.md`.
- [ ] Retroid: close the game from the recent apps in the middle of a day, and in a run, and start it again.

### M6: Farm complete
- [x] Open the meadow south of the original farm. Chop trees and break rocks for wood and stone.
      Prepare meadow grass one tile at a time with the same button used for crops. Cleared land and
      new crop plots go in save version 7. Existing saves gain the meadow when loaded.
- [x] Workbench by the barn, with a placement preview for stone paths, wooden fences and walk-through gates.
      Remove and rebuild a piece for the same materials. New construction is limited to clear meadow,
      rejects fences that cut off a route, and survives reloads in save version 8.
- [ ] Try the meadow and workbench on the Retroid. Check whether players find both, and whether the
      path, fence, gate and coop placement is comfortable with the right stick.
- [x] One movable chicken coop with two hens. Two eggs a morning, a basket that holds six, and
      egg sales at the market. The basket and bag save in version 9.
- [x] Rain automatically waters crops on some days. Plant apple saplings in the meadow, pick fruit when
      it ripens, and sell apples at the cart. Orchard growth saves in version 10.
- [x] A movable preserving shed makes apple jam and pickled cabbage one batch at a time. The market
      buys jars, and unfinished and ready batches save in version 11.
- [x] Brew health potions at the barn with a carrot and an apple. Ben packs one per cellar run.
      It restores up to 60 health. Potions in the bag save in version 12.
- [x] Breakable supply crates in several cellar layouts and the larder. They can hold ore, compost,
      or one health potion per run. Check whether players spot the crates while fighting.
- [x] Replacement pixel art for the workbench, coop and hens, orchard, preserving shed, new item icons
      and intact and broken supply crates.
- [x] The town cat (2026-12-22): stroked on three different days it follows Ben home (flag `cat_home`; the town
      map loses its `9`, the farm gets `FarmCat`). It paws at a crop that was ripe overnight (such a plot counts one
      day past ripe, `Farm::missed_crop`, story value `missed`), else it sits by the door.
- [ ] Watch whether players seek the cat out even on days when the field is empty.
- [x] The renovations (2026-12-22): roof, fence, barn and forge at the workbench, each as a mini-game
      (`core/renovation.h`) or by Tobias for coins. Flags `fixed_<project>`, numbers `kProjects` in `farm.h`; save
      version 14. Choices made while building, **for the owner to confirm**: the roof gives meals at the stove and
      an egg basket of 12 (there was no storage to unlock); the barn makes two potions a brew; the forge at home only
      upgrades, Marta still forges new weapons; the second field is at `kSecondField` (two trees in front of it went).
      The whole farm yields 66 wood and 38 stone and trees do not grow back: the projects take 40 and 24, coop and
      shed another 21 wood.
- [x] ImageGen art for the workbench's renovation list and the four games, with timing markers drawn over
      each scene. The cottage roof, barn and home forge show their repairs as soon as the job is done.
- [ ] Owner plays the four games (are they fun, is half a minute right, do they need their own sounds?).
      "Fields safe at night" waits for the raids.
- [x] Twelve crops over three seasons of 14 days (2026-12-24; the owner agreed to the proposal). Carrot, cabbage and
      pepper stay on sale all year, because errands and the cellar's food need them; nine more come three to a
      season (`kCrops`, `Farm::for_sale`). Each has a meal, a jar, a potion or a price; all pay 4 to 5.6 coins a day
      and plot. Save version 15. The nine crops have replacement pixel art for all four stages, with matching
      seed-bag, harvest and preserve icons. `make_crop_art.py` still makes the original fallback previews.
- [ ] Owner plays a season: do the nine crops feel different, and are 13 slots of seeds too many to step through?
- [ ] Compare a morning with one field to two with the pump (now possible: M7b). More land should leave
      time for friends and a run.
- [x] Night raids (2026-12-24; the owner agreed to the proposal): the bell by the field (`N`), from 18:00, once a day,
      after the first cleared room. An arena of its own (`raid.txt`), because enemies do not find their way round the
      farm's fences. `Setup::raid` with `kRaids` by depth; only the reward is at stake. The mended fence adds rails.
      The field bell has replacement pixel art with a bronze bell and red pull rope.
- [ ] Owner plays the raids: are they too easy (the bot that rolls wins them all, with three carrots; the test
      `night_raids_can_be_won_and_replayed` prints the numbers)? Are 40, 60 and 90 coins worth the evening? Does
      anybody find the bell? Nothing in the story mentions it yet.

### M7: Acts 2 to 4
- [ ] In each act, change a familiar room or street after a win. Give a friend a level 3 scene where they
      do something with Ben. Add the remaining people as their part in the story comes up.
- [ ] The Drowned Mill teaches Hitch over currents. Beat the Miller to bring irrigation home. Play this
      alongside the second field in M6 so the benefit can be felt. Built: [M7a](#m7a--the-miller-in-one-arena-built-2026-12-18)
      and [M7b](#m7b--the-mills-floors-and-the-pump-built-2026-12-24); open until the owner has played both.

#### M7a · The Miller in one arena (built 2026-12-18)
The owner's choices (2026-12-18): the Miller first, in one arena, playable from the training room as M5a was; floors
and the irrigation reward come in later batches. Currents push, and beams overhead are rope targets. The Miller sends
his grindstone along lanes; a stone jammed on a frame leaves him open. Two phases as the Rootmother has. The floors'
one new enemy is the **water snail** (built in M7b).

- **Water** (`core/mill.cpp`, numbers in `combat.h` under "The Drowned Mill"). `<` and `>` are the race: it carries
  Ben and drifting enemies at `kRaceSpeed` (48 px/s), and Ben wades at half his walking speed (`kWadeSpeed`). A beam
  `"` over the race is hookable: the rope pulls Ben to the beam and he lands on the mirror point beyond it, dry
  (`Player::land`). Rolling, flying and the spear's vault keep him dry. The core sends `Splash` (0 in, 1 out).
- **The Miller** (`$`, 200 health, in a niche in the top wall). He swats Ben who comes within 50 px. Otherwise, after
  a pause of `kMillPause` plus up to half a second, he heaves the stone (`Heave`): it rests 20 px in front of his
  feet, aims at Ben for 1.2 s and locks its aim for the last third of a second. Then it rolls (`Roll`, the reach in px)
  at 5 px a step to the wall or a frame, hurting what it meets, and leaves a **furrow**: a strip of water running
  along its lane at 54 px/s for 5 s, three at most.
- **Jam.** A frame `|` in the lane stops the stone (`Jam`): the Miller strains at the chain for 5 s and only then can
  be hurt. A stone that hits the wall rests 50 steps. Then it is hauled back (`Haul`) at 3 px a step, hurting on the way.
  The probe for frames ignores what the stone only grazes (half its radius), so a frame has to be in the lane.
- **The sluice.** At half health (`Fierce`) the stone is faster (6 px a step), the heave shorter (0.9 s), the strain
  4 s, and furrows stay 15 s; the old ones are refreshed too.
- **View** (`godot/scripts/mill_view.gd`): original pixel art for the Miller's poses, rotating stone, frames, rope
  eyes, race and furrows. His warning lane locks onto its route, a ring marks a jam, and a blue tint and drips
  show the open sluice. His stone has sounds of its own since M7b (`roll`, `jam`, `haul`). Arena `godot/maps/miller.txt`.
- **Game.** Pause menu "Debug: fight the Miller", F7; after a defeat the notes give the strength left and the hint for
  frames or for the race and beams, and offer to fight him again. Music `boss`.
- **Bot** (`mill_input` in `tests/bot.h`): waits behind the closest frame so the stone jams, strikes while he strains,
  steps off the lane at right angles and crosses water at right angles. 10 seeds each: scythe 10 of 10 (health left 26,
  54 s, 7 jams), hammer 10 (79, 38 s, 5), sword 10 (53, 38 s, 5), spear 10 (71, 30 s, 4). The Rootmother for comparison:
  64, 41, 39 and 53 s. A bot that never baits the stone into a frame cannot win.
- **Tests** `tests/test_mill.cpp`: the race carries and Ben wades, a beam swings him across dry, heave and furrow, a frame
  jams and only then he can be hurt, the sluice at half health, every weapon wins, no bait no win, replay. The smoke
  test (`check_mill`) wades, sees a heave and a roll, dies and reads a note about frames, and replays.
- [ ] Owner plays the Miller: is the warning lane enough to see where the stone goes, and is the ring readable as
      "stand behind this frame"? Is 5 s of strain long enough for the hammer's slow blows? Is the swat fair (it has no
      warning on the floor yet)? Is the race too strong or too weak? Is the scythe's 54 s too long?
- [x] The Mill's floors, the way in from the farm, irrigation at home and his own sounds: M7b.

#### M7b · The Mill's floors and the pump (built 2026-12-24)
Built without asking the owner first; the choices below are proposals until they have played it.

- **A second dungeon, not more floors of the cellar.** `Dungeon {Cellar, Mill}` and `Setup::dungeon`; `kMillFloors`
  has three floors: two rooms, two rooms, the Miller. They open floor by floor, clearing floor 2 leads on down to him,
  and the rooms are never shuffled. Same well, listed above the cellar's floors; one run a day for both together.
- **The way in** is a story: once the hedge has its gate, Tobias hears a wheel turning under the pond (`tobias_mill`,
  flag `mill_open`). So the Mill comes after the Rootmother and her morning.
- **Water snail** (`Snail`, `mill.cpp`). It clings to the race, comes out of it, and is shut to every blow while it
  is wet. The rope thrown by Ben **standing on dry floor** flips it out onto its back (`Flip`): stunned, double damage.
  From the water he has no footing and it stays shut. A dry one crawls back to the nearest water. It keeps 60 to
  110 px away and spits a jet that pushes harder than a blow (`kJetPush`), often into the race.
- **Rooms** `mill_1` to `mill_4.txt`: one race; two that flow against each other; a dry bridge between two pieces; three
  races with a frame. Floor 1 is as strong as the cellar's second, floor 2 as its third.
- **The pump.** The Miller leaves a brass wheel (`wheel`), Tobias builds it in overnight (`pump_promised`, then
  `irrigation`), and `morning_pump` tells of it. It stands on the bank and waters both fields every morning, also what
  is sown there during the day. **Not the meadow:** more land still costs time, and rain keeps a point.
- **Art:** replacement pixel art for the snail's five poses and the pump's four animation frames. The snail rears
  up before firing and exposes its pale foot when flipped. The wheel turns as water spills from the trough.
- **No new save version:** all progress is flags (`mill_open`, `mill_2`, `mill_3`, `beat_miller` and those above).
- **Sounds** `roll`, `jam`, `haul`, `jet` and `flip` (`make_sounds.py`), made without anybody having listened to them.
- **Bot, scythe** (numbers printed by `test_mill.cpp`): floor 1 rolling 1.8 of 2 rooms, never rolling 1.4; floor 2 1.6
  and 0.8. Without the rope the snails cannot be beaten.
- **Tests:** snail, flip, jet, rooms, floors, replay, opening order and pump in `test_mill.cpp`, the story in
  `test_story.cpp`, all of it once through the game in `check_mill_floors` of the smoke test. Pictures: `room_shots.gd`.
- [ ] Owner plays the Mill: does anybody work out "dry feet, then the rope" without the note after a defeat? Is a shut
      snail a riddle or a nuisance? Do two races against each other confuse or amuse? Is floor 2 too hard after floor 1?
- [ ] Owner listens to the five sounds: does the stone's rumble end about when it stops, and is the jam the best of them?
- [ ] Owner lives with the pump for a week: is the watering can missed? Is it right that the meadow stays dry?
- [x] Retroid (2026-12-24): floor 2 of the Mill, 60 fps with at most one late frame in 120. Not played by hand there.
- [ ] Agree with the owner on why Ben fled before writing act 3. In the Ember Quarry interrupt the Foreman's
      bell, bring back greenhouse glass and find Odette.
- [ ] In the Hollow Court face the Keeper Before with Ben's own moves. Test all three endings, including
      whether a player can tell who would share the watch and how to earn their help.

### M8: Finish
- [ ] Finish art and music, balance prices and harder tiers, and check text speed, contrast, controls, sound,
      shake and vibration. Make every dangerous attack readable with sound and vibration off.
- [ ] Play from a new save and an upgraded one on Windows and Android. Check suspend, resume, backup recovery
      and frame times in the busiest fights. Back up the release key and test an upgrade before shipping both builds.

## Music (built 2026-12-18)
Endless piano music from DustyKeys' loop generator, played live on its Grand (not the Felt Grand that PirateIsland uses).
- `core/music/`: `loop_generator.*`, `sketches.cpp`, `theory.*`, `mood_performance.h` are DustyKeys' own files (copy from
  VstExperiments 88b3f12, newer than PirateIsland's 7f056bf: 40 moods, performances, chord pins, energy), with only the
  includes renamed. `chord_import.h` stands in for DustyKeys' MIDI and sample-chord import, which the game never uses;
  `juce_shim.h` is a small stand-in for JUCE. To carry over a change: diff the file against `Source/` in DustyKeys.
  `song_player.*` (namespace `bfm`, from PirateIsland) plays the loop; `dr_flac.h` decodes the samples.
- `bindings/music_synth.*` (`MusicSynth`), autoload `Music` (`scripts/music.gd`: the songs, one per place, each map
  seeds its own tune), `tools/render_music.gd` (songs as WAVs in `build/music/`, to listen without playing).
- `sounds/grand/`: 210 files, 19 MB (Salamander layers 3, 6, 9, 12, 14, 16, every third key, at most 4 s, 32 kHz; cut by
  `tools/audio/make_grand.py` from DustyKeys' `Resources/Multisamples`), exported as plain files (`include_filter`). Decoded
  on a worker thread at start: 2.5 s on Windows (debug), about 90 MB in memory. The player follows DustyKeys' Grand: no
  felt low-pass, gain 1, and each layer is matched to the one below (`SongPlayer::match_edges`).
- **Mood (owner, 2026-12-18): Rising Light in 4/4, F minor pentatonic, everywhere.** A place differs by the seed of its chords
  (`SONGS` in `music.gd`), each map by the seed of its tune.
- `Main._direct_music`: the energy follows Ben. 0.1 beaten, 0.2 in menus, talks and the winch, 0.3 standing and 0.6
  walking in peace; in a fight 0.5 plus 0.08 for each awake enemy (to 4) and 0.1 moving; 0.8 at least with the Rootmother.
  It rises 0.4 a second in a fight but 0.05 in peace (a walk builds it over 2-3 bars), and falls 0.15, so stopping
  for a moment does not make it flicker.
- [ ] Owner listens: does one mood everywhere get samey, which places want another one (`SONGS` in `music.gd`), the energy rates
      (set the music in the pause menu if it should be switchable)
- **Sound effects join the music (owner, 2026-12-18: they sounded off and too loud).**
  - Tunes on the piano: `Sfx.STINGS` (wave, clear, morning, upgrade, coin, pickup, charged, harvest, feed, eat, door)
    go to `Music.sting`: the figure is played on the Grand in the chord one hears now (`MusicSynth.get_chord_tones`),
    the long ones on the next eighth. Only the noise of the sound (`<name>_rest.wav`) plays as a file. Pickups in a
    quick run climb the chord. The notes are rendered once each on a worker thread (`SongPlayer::render_note`, about
    10 ms in a debug build) and play from their own players: the music's stream runs 0.51 s ahead (Godot rounds
    its buffer up to 16384 frames), which `Music._lag` measures and the chord and beat take into account.
  - Every steady pitch in `make_sounds.py` is a note of F minor pentatonic (`hz("Eb6")`); `Sfx.TONAL` lets `vary`
    move them only to other notes of the scale. **If the music changes its key, retune both.**
  - Loudness by tiers in `make_sounds.py` (K-weighted, the loudest 100 ms): in the game loud -21 dB, normal -24, soft
    -27, quiet -30; the music is about -25 most of the time and -20 at its louder moments. Sting notes land in the same
    tiers by velocity (0.45 about -27, 0.6 -23, 0.7 -21). Before: the loud ones were at -17.
  - [ ] Owner listens: are hits still clear in a busy fight, are the tiers right, are the stings late or too
        many (a pickup in every chord)? Retroid: frame times when many notes are new at once
- [ ] Retroid: not tested. Check load time and memory of the piano (about 90 MB decoded) and frame times
- [ ] Credits: the piano is the Salamander Grand Piano by Alexander Holm (CC BY 3.0): name it on a credits screen
- [ ] Not built: no switch for the music in the pause menu; the farm's day and night songs change only by the clock

## Stamina (built 2026-12-21)
The owner's wish: Ben cannot work all day; when his stamina is empty he collapses, wakes at home and loses
something; sleeping refreshes it.
- Core (`Farm`): `kStamina` = 100 each morning. Every job costs `kWorkCost`: planting, watering, compost, harvest
  and picking apples 1, preparing soil 3, each blow at a tree 4 (a tree: 12), at a rock 5 (a rock: 10). The last job
  may take more than is left. At 0 `work_at` offers nothing. `Farm::collapse` costs a fifth of his coins (at most
  `kCollapseMost` = 50) and ends the day as `sleep` does. Fighting costs none: the cellar has its own limit. A field
  day with a full can (plant, water, harvest 12 plots: 36) leaves him above `kTired` (25), checked by a `static_assert`.
- Save version 13 (`stamina` line, fixture `tests/saves/v13.txt`); older saves read as rested. The story can ask
  for `stamina`.
- Game: a bar with a bolt under the clock (green, yellow below half, red and pulsing below `TIRED`). Crossing
  `TIRED` says "Ben is getting tired" and "Eat at home or sleep, or he will collapse". At 0: "Ben collapses...", a
  thud, he tips over (`Main._fall_over`), the screen goes dark, he wakes in bed the next morning: "Day N", "Dr. Aas's
  fee: -N coins". The fee is the price (owner, 2026-12-21).
- Food at home (owner, 2026-12-21): the house table (`Q`) opens a menu, "Stamina N of 100", a line per food he has:
  carrot 15, cabbage 20, egg 10, apple 15, apple jam 25, pickled cabbage 25 (`kFoodStamina`, `Farm::eat`, never
  above 100). "Look at the table" still tells `house_table`.
- Who carried him (owner, 2026-12-21): the story node `collapsed`, told in the morning after it (flag `today_collapsed`,
  set by `collapse`). Before Ben has met Dr. Aas, a note signed "S. Aas" (`collapsed_note`); the first time after,
  she is at his bed (`aas_carried`), with Lunch at the foot of the bed if Ben knows Lunch; later times, a shorter scene
  (`collapsed_again`).
- Tests: `work_tires_ben_until_he_collapses_and_sleep_makes_him_fresh`, `food_eaten_at_home_gives_stamina_back`,
  `old_saves_can_still_be_read`; smoke test `check_stamina` (collapse, the note, eating at the table).
- [ ] Owner checks: is 100 right (about eight trees, or a field day and three trees)? Are the food values right?
      Should low stamina slow his work?
- Not built: midnight still puts him to sleep on the spot without a price, as before.

## Skill tree (built 2026-12-21)
The owner's wish: the skill tree should be graphical. `SkillTree` (`godot/scripts/skill_tree.gd`), opened from the
bag and by the story's `skills` event: a tree drawn in code, a bough per branch (Blade red, Ward blue, Wild green), on
each the rope's skill, then the branch's first and second move, with a glyph each. Beside every skill two leaves, A
and B, for rank 2: the chosen one is filled. Badges say which button it is on (R1, R2, L1, L2), "II" marks rank 2.
The lines below say what the selected skill does, its rank and both variants. D-pad, stick or mouse move; confirm
opens the skill's page (`Trade.skill_page` / `move_page`, as before), whose "Back" returns to the tree.
- The tree locks (owner, 2026-12-21): a branch's first move grows from its rope skill, its second move from the
  first (`Farm::needs`, `Farm::unlocked`; `learn` refuses a locked move). A locked move is dim with a padlock; the
  info line and its page say "Learn X first". The rope's skills are never locked. Forgetting takes all skills at
  once (`forget_skills`), so a move never outlives what it grows from.
- [ ] Owner checks: is it readable on the Retroid, are the glyphs clear enough or should they become pixel art
      (`design/art-wanted.md`)?

## Life outdoors (built 2026-12-21)
The owner's wish: more animation in the environment, the duck swimming, trees moving softly in the wind. Only for
the look, not in the core or replays.
- `godot/shaders/sway.gdshader` (`NatureView.sway(lean)`): trees, thickets, apple trees, the grown hedge and the
  crops lean with the wind; the feet stay, the top moves, each a little out of step, under a slow gust; harder in
  the rain. Leans in `MapView` (`TREE_LEAN`, `THICKET_LEAN`, `APPLE_LEAN`) and `FieldView.CROP_LEAN`. Shadows stay still.
- `NatureView` (`godot/scripts/nature_view.gd`, farm and town): the duck starts on `u` and swims to points of open
  water in straight lines, rests, dabbles (tail up, a ring), and paddles away when Ben comes within 34 px; rings
  behind it. Glints on the water, now and then a fish's ring, rain drops on the pond in the rain. Leaves blow off
  trees near Ben and settle. By day (not in the rain) butterflies flit round fixed spots of grass.
- Pictures: `godot/tools/nature_shots.gd -- <folder>` (needs a window): the pond, the skill tree, the collapse.
- [x] Retroid (2026-12-21): on the farm with every tree swaying, 59-60 fps, at most 1 late frame of 120 (worst
      27 ms), no Godot errors in the log. Two screenshots 0.9 s apart differ on the trees and the duck, not elsewhere.
- [ ] Owner check: is the sway too much or too little, by eye on the Retroid?

## Fight effects (owner: "more visual effects during the fight", 2026-12-18)
Only for the look; the core knows nothing of it, apart from `WorldSim.get_enemies` saying when an enemy's aim locked.
- `FightFx.ring`: shock waves on the ground (heavy swings, the hammer, kills, slams, a puffball's burst, charge ready,
  Ward's brace and guard, the sword's parry, lashes, the basket and the uprooting).
- `FightFx.slash` and `spray`: where Ben's blow lands, a cut across it (along the thrust for the spear, gold for a
  big hit) and sparks streaking on, away from him. Kills spray pieces away from Ben and raise dust.
- The last moment of an attack (`kAimLockSteps`; for roots `kLashAim`): the warning on the floor gets a flickering
  bright edge and a glint shines over the enemy. Roll now, or strike first with the sword.
- While he charges, sparks are drawn into his hands and a glow grows there; dust under his feet in a roll, behind a
  rolling cask, where a turnip or spud leaps off and lands. Hit enemies squash for a few steps.
- When Ben is hurt the edges of the screen flash red (`Main._hurt_edge`) and fade over half a second.
- [ ] Owner checks: too much in a crowd (rings from every kill), is the glint readable on the Retroid, should the red
      edge follow the "shake" switch in the pause menu? Retroid: frame times in the 40-enemy crowd (F9).

## Ground and cloud shadows (built 2026-12-24)
Only for the look. Farm, town and the raid's arena (`MapView.open_air`).
- `godot/shaders/ground.gdshader` (`GroundView`): grass, paths, dug soil and the pond in one pass. The borders come
  from a picture of the terrain (one texel per tile, filtered) plus noise, so they are round and ragged; dug soil
  stays square. The pond has depth, moving light and foam at the bank. The stones along it are still drawn by `MapView`.
- `godot/shaders/clouds.gdshader`: shadows of clouds over everything, from the farm and the town by day; not in the
  rain, and not with "Lights and shadows" off. They replace `NatureView`'s four faint ellipses.
- Rows 0-4 of `edges.png` (the old borders) are no longer drawn; row 5 (stones) is.
- [x] Retroid: GPU time per frame fell from 4.5-5.7 ms to 2.7-3.1 ms (farm and town), still 60 fps.
- [ ] Owner check: the round borders, the water and the strength of the clouds, by eye on the Retroid.

## Light and shadows (built 2026-12-18)
Only for the look; the core knows nothing of it. Settings (in the pause menu): "Lights and shadows".
- `Lights` (`godot/scripts/lights.gd`): point lights by the letter of a prop (`SOURCES`): braziers, stove and forge
  flicker; lamps and windows come on at dusk; daylight and moonlight fall through the house's windows. Moving lights:
  a glow around Ben where it is dark, burning roots, short flashes on heavy hits and fire. The ground is dimmed by
  the `CanvasModulate`: the day's colour outside, `CELLAR` in the cellar rooms, `HOUSE_AT_NIGHT` at night indoors.
  The light fades smoothly: rings in steps looked banded on the Retroid (the owner liked the glow, not the steps).
- `Shadows` (`godot/scripts/shadows.gd`): every sprite in `MapView.things` throws its own picture, black and slanted
  from its feet. By day the sun (long to the left in the morning, short at noon, to the right in the evening), at
  night and in the cellar the lights near it. Two `CanvasGroup`s, so overlapping shadows do not get darker twice.
  Props in a wall have the meta `flat` and throw none. Pictures: `godot/tools/light_shots.gd`.
- Cellar mushrooms have a small shadow under their stems. The market cart's contact shadow spans the wheel and
  support leg. Cast shadows stay inside the house floor, and the cask's cast shadow uses its ground position as it rolls.
- Ben's glow fades out where the props' lights and burning roots already light his spot
  (`GLOW_FADE_FROM`/`GLOW_FADE_TO` in `lights.gd`). Fixed lamps, windows and the sun set the direction of scenery shadows.
- `FightFx` and the speech bubbles are unshaded. Attack warnings pick up the room lighting, with softer lane edges
  and a gold edge or line when the aim locks.
- Onion seeds have a pulsing glow and short orange trail. Batting them back turns them cyan. A flash and sparks
  mark the point where a seed is deflected or hits its target. The projectile glow uses an additive layer in `FightFx`.
- [ ] Owner checks on the Retroid: is the cellar too dark to read the enemies, are the sun's shadows too faint?

## Interior furnishing
- Ben's house uses a fixed, closer camera that fits the room and doorway. The taller back wall holds the
  bookcase against the plaster. The room has a side cabinet, stool, rug, plants, a picture and a pan rack.
- Cellar shelves run parallel to the back wall or stand against the inner edge of the side walls. Chains, grates
  and worn floor details dress the cellar rooms. The new cellar scenery uses the existing wall and floor footprints.
- Tree tiles choose between apple, birch and spruce by position. Cellar shelves on the right hold crates and
  casks. Wall roots draw on the brickwork at the depth of their map tile and end where that wall steps away.
- Furniture and floor-standing fixtures have soft contact shadows. Hitching posts in every room sit in stone sockets.
  The house table candle also lights nearby furniture.
- Ben's sprite is 15% smaller on the farm and in town. The house bed is 20% larger, anchored at its foot.
- Town adults and the cat are scaled to fit outdoor Ben. The well, anvil, bookcase and stool are adjusted against
  the characters in their own areas.
- The door to the next room is always in the middle of the back wall: the cellar rooms have an odd width
  (31, 35) so that one tile is the exact middle. Leave space on either side for the stone pillars and keep the floor
  in front of it clear. Once the room is clear, dust and a flash burst from the door; then warm light pulses
  in the arch and falls across the floor, and sparks drift out (`MapView.WayLight`, shown even with lights off).
- The exit rope lowers into a cellar room when its last enemy is beaten. The climb prompt appears when it reaches the floor.
- Fuller cellar floors (owner: "the dungeons are very empty", 2026-12-20). `MapView._scatter_clutter` dresses
  every cellar room (a map with the rope `U`) when it is built, not from the map: small things on single tiles
  (pebbles, rubble, puddles, moss, shards, bones, leaves, roots, toadstools, grain, a candle stub, soil), large faint
  stains (damp, worn, soot, moss), and 2 x 2 heaps against the side and bottom walls (rubble, a burst barrel, an
  empty sack, a big puddle, a root mat, planks). Each floor has its own mix (`CLUTTER_MIX`, `STAIN_MIX`, `HEAP_MIX`)
  and its own tint (a row per floor in the sheets). They are flat and walkable, with no rules, and they keep clear
  of gates, the rope, Ben's start, posts, stumps, crates, the map's own floor details and the floor in front of the
  door. The choice comes from a hash of the tile, so a room looks the same every visit and on every platform.
  Replacement pixel art is in `cellar_clutter.png`, `cellar_heaps.png` and `cellar_stains.png`.
  The rough versions can be regenerated in the preview directory with `tools/art/make_cellar_clutter.py`.
  Two more supply crates each in `cellar_2`, `cellar_4` and `roots_2`, which had none.
  Pictures of every room and of the first room of each floor: `godot/tools/room_shots.gd`.
- [x] Dungeon scenery (2026-12-24). The cellar's paving tells the story of a seed with water, a blossom,
      the harvest and finally the Rootmother's tree. The motif follows the depth through a shuffle. The Mill
      has a carved millstone where dry ground permits. Keep these inlays faint under the warnings.
      `dungeon_scenery.gd` draws the fixed stonework through MapView. Sparks, reflections and gears turn up
      on a separate layer. The mill race runs under GroundFx so the current cannot hide an attack warning.
      All this uses the existing maps and collision shapes.
- [x] Checked the rooms and both boss cues in Windows captures, then timed four rooms on the Retroid
      in an isolated debug app. Drawing the hit-flash shader behind the map at startup on Android took
      the first wave's worst frame from 108 ms to 25 ms. Five 120-frame samples including a second visit
      to the cellar averaged 59.3–59.7 fps each, worst 29.1 ms in the Miller fight. Hand play still open.
- [x] Freestanding scenery (2026-12-24). The five cellar layouts, larder and four Mill rooms have 76 new
      solid objects between them. The 32 barrel stacks and sacks break with a swing, leave walkable debris
      and have a one-in-four chance of compost. Their own random stream keeps the crate rolls and fights
      reproducible. Pillars light the floor, waterwheels turn, pipes drip and motes drift around stumps.
      Tall props fade for anyone moving behind them. In the boss rooms only side walls changed.
- [x] Checked the rooms in Windows captures and six 120-frame samples in an isolated Retroid debug app
      (58.8–59.8 fps per sample). Moved obstacles off the Mill banks where the bot got stuck trying to hook
      a snail. `every_layout_has_room_to_come_up_to_reach_and_to_hitch` now includes the Mill and larder and
      checks all walkable tiles before anything breaks. Keep solid objects isolated, out of beam landings
      and away from gates, posts and entrances. A side-wall `h` carries a wheel or pipe in the Mill and a
      stump in the Rootmother's arena.
- [ ] Owner checks the fuller floors on the Retroid. Are the barrels and grain sacks recognisably breakable?
      Can Ben see the warnings and find a clear angle for his rope, especially between the Mill's currents?

## Decisions in M5
- Shuffled rooms change the layout, not the order of what waits (2026-12-18): the waves of a floor introduce each
  kind before they mix them, and a shuffle of whole rooms would break that or leave nothing to shuffle. A floor
  shuffles only once it is passed, so the first visits are the rooms as they were built and tested. The layout comes
  from the day, not from a random number, so a reload does not reroll the rooms and the save needs no new field.
- The pepper oil is a third kind of cellar food, not a new button (2026-12-18): it is chosen with the D-pad and used
  with D-pad up, so the handheld needs no new control, and D-pad down stays free for the torch. An oiled blade lights
  only roots, and the oil stays on it until one catches, so a charge is never wasted on a turnip.
- The hedge and the gate are flags, not a new save format (2026-12-18): `shape_farm` changes the farm's map text by
  them before it is loaded. The broken stretch is solid before, so the gate is a real shortcut, not a gap given
  back. Lunch is drawn outside the hedge while it is shut out and cannot be talked to then.
- The Rootmother's four marks track two permanent cuts, the burning knot and the harvest. Her basket only thuds
  until Ben breaks the knot. Hitch does the pulling for either weapon.
- A lash ends 24 px beyond Ben, not at full reach (2026-12-18), so the brazier has to be between them: "duck behind a
  brazier". With full reach a brazier behind Ben caught fire too, and the trick was hardly needed.
- Roots and the basket are enemies like the others (2026-12-18), with `anchored` in their `EnemySpec`. Ben's blows,
  aim help, the rope and the skills ask `World::body_point` and `World::vulnerable`, so a root is hit along its line.
- She is floor 5 (M5b) and still comes from the training room in debug builds. She does not drop loot.
- Snags and their roots, like hers, are not made stronger by the floor (2026-12-18): the bot was lashed for 39 on
  floor 3 and died in the quiet room. Their numbers stay the ones she was tuned with.
- The second of two braided roots rises only when Ben is within its reach (2026-12-18), as with hers; the rule was
  not changed for the snags. A player has to come closer to the other stump to make the roots cross.

## Decisions in M4
- Critical hits are random, one in ten, half as hard again (2026-12-18, the owner's choices): no timing to learn, and
  x1.5 keeps the counts of whole hits close (a turnip of 20 still takes two scythe blows). Only Ben's own blows crit.
- Special attacks (2026-12-18, the owner's choices): the heavy attack's variant (no new button), learned by using the
  weapon, a bar filled by hits so they come about once a fight, one per weapon first. Mastery and the bar count damage,
  not blows, so a slow weapon learns as fast as a quick one. The bar empties in every room. The extra hold is 6 steps:
  at 24 the bot lost 10 to 25 % of its waves standing still in the crowd.
- Sword and spear come from Marta's anvil for ore and coins (2026-12-18), after she lent the hammer: ore from the
  cellar buys a new way to fight at home, and weapons stay flags, so the save needed no new version.
- The sword's parry works only in the last steps of a windup, where the enemy stops turning after Ben (2026-12-18).
  At any time in the windup a bot that never rolls reached wave 11.0 against the scythe's 7.5: it was a free stagger.
- R2, L1 and L2 are equal slots (2026-12-18, the owner's choice): any learned move goes on any of them, so six moves
  for three buttons stay a choice. A move put on a taken slot swaps with what was there, so nothing drops off by
  accident; one from the bag puts the other away.
- Rank 2 is a second point and a choice of two, swapped for free at home (2026-12-18, the owner's choice): the point
  buys the rank, the variant is a matter of taste and of the floor. Learning a skill again after Dr. Aas starts it at
  rank 1: the old rank flags are cleared.
- The first skill point changes the rope's landing for all three branches (2026-12-18), so the three can be
  compared on the same move and none depends on the weapon. Later skills (R2, L1, L2) can be moves of their own.
- Skills are flags like Marta's hammer (2026-12-18): the story can take them back, and the save needed no new
  version. Dr. Aas's price stands in the story (`aas_unlearn`), not in the core.
- A defeat settles the loot at once (2026-12-18), so practising afterwards cannot change it, and the practice
  ends the day: it never costs tomorrow's run.
- One weapon level for both weapons (2026-12-17): Marta's work at the anvil counts for scythe and hammer, so trying
  the hammer never costs the upgrades. If the owner wants a choice of what to improve, split `Farm::weapon_` later.
- The hammer is free in the training room from the start, as the plan says; in the cellar only after Marta lent it.

## Open questions for the owner
1. Is the hero *Ben*, and may the player change name and looks? (assumed: Ben, fixed)
2. Why did he flee? `design/concept/README.md` has an answer (the three tugs at the floodgates), but the owner wants to
   keep it open (2026-12-17). Nobody may hint at it in act 1; the flags `said_weather`, `said_knots` and `said_food`
   remember how he changed the subject.
3. Does time stop in the dungeon? (assumed: yes)
4. Language: decided 2026-12-17, English only.
5. Is the final title "Bens Farm"?

## Known quirks (see also the lists in BGT and PirateIsland)
- A new crop: `Crop`, `kCrops`, its seed and fruit in `Item`, `kItems` and `kFoodStamina` (`farm.h`), the names in
  `items.gd`, a row in `crops_seasons.png` and icons in `produce.png`. New items go at the end: icons go by order.
- **Debug menu** (`debug_menu.gd`): it edits the text of the save and loads it again. A new moment of the story goes into
  `STORY`, in order, with the flags it adds; the smoke test plays them all. The flag `debug_game` marks a changed game; the
  own one waits in `farm.save.before_debug`.
- `|` is a frame in the mill and the pump on the farm (all letters are used up); `<`/`>` on a map bring in `MillView`.
- `Setup::dungeon` decides what `depth` means: ask `is_mill()` before using `get_depth()` as a floor of the cellar.
- A room with snails in its waves needs a race: they come out of the water (`race_gate`), not out of the gates.
- A night raid counts as room 1 of a floor (`WorldSim.get_room()` is 1, for loot and food): ask `is_raid()` first.
- A `sound` in the story must be one of `Sfx.NAMES`; add it to the list in `the_story_fits_on_the_screen...` too.
- A condition in the story is checked when its line is reached, not when the node starts. After `take`, a later
  `[carrot<1]` can hold too: branch with `goto` instead (see `footprints`).
- People who walk (`5` to `9`) have no fixed tile: `distance_to` and `stand_below` know where they are, `get_tile` only
  where they started. They stop when Ben is near, and he can walk through them.
- A new speaker in the story needs an entry in `PORTRAITS` and `NAME_COLOURS` of `talk_box.gd`; the smoke test checks it.
- A node the game tells on its own (every morning: `morning`, then `skill_point`) must check its own condition at
  the top (`[!skill_point] end`), or it is told at the first chance.
- An enemy hit with damage 0 (Ward's shove) makes no event; `Block` comes only when a spud's lid stopped real damage.
- The letter `E` is the road outside and the door inside the house. A map with the letter `j` is drawn as a house.
- The game is saved in the morning *before* the story's node `morning`, which is told again after loading. So what it
  takes or gives is not counted twice, and nothing else may happen between the two.
- A scene in the story that can come in between (friendship) ends with `goto` back to the person, otherwise it swallows
  the conversation the player came for.
- Enemies do not look for a way round walls: keep rooms free of inner corners, single posts are fine.
- Damage only counts in whole hits (a turnip has 20 health, a swing does 10): check changes of the numbers against
  `every_level_of_the_scythe_saves_hits`.
- The farm's letters `c l p m` are the field of a new game only; later the save says what grows. Saves find plots by their
  tile, so moving the field on the map empties it.
- A test that counts damage or kills exactly needs `w.no_crits()` after `load_map`, else one blow in ten lands half
  as hard again (a crit kill once made `find()` return null and crashed the tests). Bot runs keep them.
- Owner rule: after every test on the device, switch the screen off: `adb shell input keyevent KEYCODE_SLEEP`.
- A new event or sound for the hammer only: the core sends `Swing` and `Impact` for both weapons, the view decides
  by `WorldSim.get_weapon()` what to play.
- `adb` can press keys in the game: `input keyevent 133` is F3 (timing, also in `adb logcat -s godot`), 135 F5, 139 F9.
- Full-screen Controls made in code need `set_anchors_and_offsets_preset`: `set_anchors_preset` keeps the size 0.
- Do not pipe the output of `build.ps1 deploy`: the adb server it may start keeps the pipe open, and the command
  seems to hang although it is finished.
- `.tools` also holds the editor settings shared by all three projects.
- The thin vertical line at the right edge on the Retroid is a system overlay, not ours.
- Gamepad buttons cannot be sent with adb; keys can: `adb shell input keyevent --longpress KEYCODE_S`.
- Enemy kinds from `kWaveKinds` on (the root, the Rootmother, the snag) never come in waves, practice or `spawn_crowd`;
  arrays by kind in `main.gd` (`CLUES`, `KIND`, `KINDS`, `PIECES`) and `EnemyView.SHEETS` still need an entry for them.
  After a defeat by one of them there is no "practise first".
- The farm map the game loads is `shape_farm`'s (`FarmSim.shape_map`), not `farm.txt` itself: the broken stretch
  `-` turns into the hedge `)` and the gate `/`. `farm.start` and the save read the plain map (only its soil counts).
- A new room of the cellar: add it to `kFloors` and as `godot/maps/<name>.txt`; `cellar_rooms_have_all_they_need`
  checks its rope, door, chest, gates and roots against the table. Only `cellar_1` gets the wall fixtures.
- A new layout for wave rooms: add it to `kLayouts` and as a map with one door `d` in its top wall, no chest;
  `every_layout_has_room_to_come_up_to_reach_and_to_hitch` checks it. A room map is loaded through `shape_room`
  (the bindings and the tests' `room_text` do it): in a floor's last room the door becomes the chest.
- The map of a cellar room comes from `room_map(setup)` (`FarmSim.get_first_map`, `WorldSim.get_next_map`), not from
  `room_spec(...)->map`, which is only the fixed order. `WorldSim.get_room_map` is the fixed order too.
- A braided snag (`=`) is one enemy in the middle between its stumps; its roots grow at the stumps.
- A new move: a value of `Active` (`combat.h`; its branch comes from its place, Blade, Ward, Wild in turn), its pause
  in `kActivePauses`, flags in `kActiveFlags`, `kSlotFlags` and `kActiveNames` (`farm.h`), `Trade.ACTIVES` and
  `ACTIVE_VARIANTS`, the bot's choice in `bot.h`, the names in the balance tests' `kNames`.
- The skills' cuts (`kCut`, `kNotch`, `kWideCut`) are swing indices above the weapon's: the views treat every index from
  `WorldSim.CUT` on as a quick cut. `WorldSim.ENEMY_STRIDE` is 17 now: the last value is how much it still bleeds.
- `Setup::special` and `Setup::mastery` come after the variants in replays; older ones read as none. `World::fill_power`
  (and `WorldSim.fill_power`, debug) is not an input: the replay loses its inputs, as with `spawn_crowd`.
- The specials' blows are swing `kSpecial` (7) of the held weapon (`kSpecialSwings`): the views treat it as a quick cut
  like `kCut`, except the scythe's (a turn of the whirlwind) and the hammer's (the quake, `EVENT_QUAKE`).
- With the Godot editor open, the debug DLL in `godot/bin` is locked and the build cannot link it: rename the locked one
  to `~libbensfarm...dll.old` (ignored by git; Windows allows renaming a loaded DLL), then build.
- `Setup::oiled` is the last field of `Setup`, so the tests' brace lists (`{1, 2, 80, {2, 1}, ...}`) still fit;
  new fields go at the end. Replays write the oil after `cleared`; older replays read as no oil.
- "Money and things" gives 10 of every item, the pepper oil too: the smoke test's cellar carries a full flask.
- A new weapon: a row in `kWeapons` and the `Weapon` enum (`combat.h`), its flag in `kWeaponFlags` and price in
  `kForge` (`farm.h`), its save key in `kWeaponKeys` (`farm.cpp`), `Trade.WEAPONS` and `WEAPON_HINTS`,
  `PlayerView.WEAPONS`, `bf_test::weapon_name`. The balance tests loop over `kWeaponCount` on their own.
- Use `WorldSim.ENEMY_STRIDE` to read the enemy array. After length, fire and the state detail come the brazier
  position and the crossing or knot position. For the Rootmother the last position is her target point.
- A root's `length` while it rises is where it will come down (the warning), not the root itself.
- The smoke test's town part stands Ben beside walkers; they stop while he is close, so `talk_to` and `stand_at`
  step away and come back when somebody else is closer. Do not go back to a single `stand_below`.
