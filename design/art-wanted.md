# Graphics wanted

State: The original fallback PNGs have replacement art in the game. The sections below record the sprite layouts and art briefs. Sizes are in pixels of the picture
(the game shows them 1:1 at 960 x 540).

For all of them: PNG with real transparency, light from the top left, the same view as Ben and the farm, no shadow on the
ground (the game draws it), feet at the bottom middle of the frame, and every frame of a sheet exactly the same size.

## 1. Most important: Ben in the fight

| File | Frames | What |
|---|---|---|
| `ben_walk.png` | 72 x 84, layout as `player.png` (4 walking poses x down, up, left, right) | **Ben without the watering can.** He carries it through the whole fight now |
| `ben_fight.png` | 96 x 96, 4 rows: down, up, left, right; columns as below | Ben fighting, **hands closed around a shaft, but without the weapon** |

The weapon stays a picture of its own, so that hammer and spear do not need all of Ben again.

Columns of `ben_fight.png` (18):

| Column | Pose |
|---|---|
| 1-3 | Swing 1: pull back, strike, follow through |
| 4-6 | Swing 2, from the other side: pull back, strike, follow through |
| 7-9 | Swing 3, the big one with a lunge: pull back, strike, follow through |
| 10 | Holding the weapon back, gathering strength |
| 11-14 | Roll: dive, curled up, curled up upside down, getting up |
| 15 | Hit: thrown back |
| 16 | Throwing the rope, one arm stretched out |
| 17 | Flying along the rope |
| 18 | Lying on the ground |

If that is too much at once: columns 1-3 and 11-14 first.

## 2. Enemies of the Root Cellars
One row, five frames, **looking right** (the game mirrors them): standing, walking, winding up, attacking, hurt. The
attack must be easy to tell from the rest by its outline alone. More walking frames are welcome, just tell me how many.

| File | Frame | Who |
|---|---|---|
| `turnip.png` | 48 x 56 | The angry turnip from *The Rootmother*. Winding up: crouches flat. Attacking: leaps with its mouth open |
| `cask.png` | 64 x 64 | Barrel on short legs with glowing eyes. Attacking: the barrel as a wheel, seen from its end, a circle of 46 pixels that touches the second-lowest row (the game turns it) |
| `onion.png` | 48 x 60 | Onion that spits seeds. Winding up: cheeks full |
| `puffball.png` | 60 x 60 | Round mushroom full of spores. Winding up: swollen (the game makes it up to 30 % larger as well). Attacking: torn open on top, spores fly out. Hurt: deflated, also shown after its attack |
| `spud.png` | 68 x 60 | Potato with a pot lid as a shield on its right. Winding up: ducks behind it. Attacking: rams with it. Hurt: the lid hangs down, also shown after its attack: now it can be hit |

## 3. The cellar

| File | Size | What |
|---|---|---|
| `cellar.png` | 128 x 128: 4 columns x 4 rows of 32 x 32 | Columns: stone floor, wall from above, wall front, hole the enemies climb out of. Rows: four variants. Floor and walls must join without seams |
| `post.png` | 32 x 60 | Wooden post with the red rope around it: the rope can hook on to it |
| new: `brazier.png`, `shelf.png`, `mushrooms.png`, `roots.png` | about 48 x 64, 96 x 80, 32 x 32, 96 x 64 | Decoration as in *The Rootmother*. In the training room |

### Training room

| File | Size | What |
|---|---|---|
| `banner.png` | 48 x 76 | Red cloth with a scythe, hangs on the wall |
| `tool_rack.png` | 96 x 84 | Fork, spade and rake |
| `crates.png` | 68 x 72 | Two crates and a sack |
| `garlic.png` | 32 x 68 | Two braids on a nail |
| `dummy.png` | 56 x 80 | Straw dummy, stands free in the room |
| `straw.png`, `drain.png`, `cracks.png` | 60 x 40, 40 x 36, 64 x 48 | Flat on the floor |
| `chalk_ring.png` | 384 x 256 | Worn chalk circle in the middle, half transparent |

## 4. Small things

| File | Size | What |
|---|---|---|
| `scythe.png` | 80 x 48 | Lies to the right, blade pointing down; Ben holds it at the point 8, 24 from the top left |
| `hammer.png` | 80 x 48 | Marta's sledge, lent to Ben: long handle black from her hands, head the size of a loaf. Lies to the right like the scythe, held at 8, 24 |
| `sword.png` | 80 x 48 | Forged by Marta: a plain straight blade, brass crossguard, grip wound with leather. Lies to the right, point at the right, held at 8, 24 |
| `spear.png` | 80 x 48 | Forged by Marta: an ash shaft, a cord grip near the back end, a leaf-shaped iron head. Lies to the right, the head at the right edge, held at 8, 24: most of it reaches out in front of Ben |
| `seed.png` | 16 x 16 | The seed the onion spits |
| new: `hook.png` | 16 x 16 | End of the red rope, pointing right |
| new: `cut.png` | 5 frames of 128 x 128 | The light trail of a swing to the right, if you want a drawn one instead of the computed one |

## 5. Farm and way through the cellar (M2)
The original M2 pixel art can be regenerated for comparison in the preview directory with `tools/art/make_farm_art.py`.

| File | Size | What |
|---|---|---|
| `crops.png` | 128 x 108: 4 columns x 3 rows of 32 x 36 | Rows: carrot, cabbage, pepper. Columns: seeds in the soil, sprout, half grown, ripe |
| `items.png` | 9 icons of 32 x 32 in a row | Seed bags of carrot, cabbage, pepper; compost, carrot, cabbage, pepper, ore, coin |
| `stall.png` | 112 x 108 | Grete and Lo's market cart |
| `anvil.png` | 64 x 56 | Marta's anvil with a hammer |
| `door.png` | 2 frames of 64 x 80 | Door in the cellar wall: closed, open |
| `chest.png` | 2 frames of 56 x 52 | Chest: closed, open |
| `rope.png` | 64 x 140 | The red rope up to the well, in a little daylight |
| `well_broken.png` | 124 x 116, as `well.png` | The well before the repair |
| `winch_shaft.png`, `winch_bucket.png` | 248 x 380, 56 x 48 | Side view of the well shaft and the swinging bucket of stones |

## 8. The Rootmother (M5a)
The generated basket, roots and fire are in the game. `godot/scripts/boss_view.gd` bends and tapers the bark along
each root and animates the flames above it.

| File | Size | Content |
|---|---|---|
| `rootmother.png` | 5 frames of 176 x 136, feet in the middle of the lower edge | The basket from *The Rootmother*, seen from the front: resting, breathing, winding up (eyes flare), shoving (squashed wide, mouth open), hurt (eyes shut). The game does not mirror her |
| `root.png`, `root_tip.png` | 32 x 16 and 32 x 20 | Straight bark tiled along each root, with a separate three-clawed tip. Both face right |
| `root_burning.png` | Two 32 x 24 frames in a row | Flames drawn above the root at intervals |
| `stump.png` | 32 x 24 | A cut root at the edge of the basket, sap at the cut; it grows back from here |

What must stay readable whatever the art: a root that lies on the floor can be cut (the game outlines it pale), a
burning one is gone for good when cut, and the red band on the floor shows where the next lash comes down.

## Dungeon details

The shared sheet `dungeon.png` combines two original transparent pixel art sheets from the built-in
image generator. Keep the floor motifs subdued under warnings. The two rows of 192 × 176 frames
hold seed, millstone, water, then blossom, wheat and tree. The row at y = 352 holds roots, a gear,
a pillar, flagstones, an enemy gate, an iron-bound post and an overhead beam. See the rectangles in
`dungeon_scenery.gd`. The 112 × 80 frames at y = 448 hold grain, a puddle, moss, rubble and roots.

## 9. The Drowned Mill (M7a and M7b)

The game now loads `miller_detailed.png`, a 784 × 120 sheet with the original seven poses and
the same ground anchor. The built-in image generator used the original pose sheet and the
Rootmother as references. The brief called for a stout older miller in a white cap, wet indigo
coat and stained apron, with pale teal highlights, aged iron and transparent gaps between poses.
`godot/scripts/mill_view.gd` layers the Mill fixtures over the cellar floor atlas. `EnemyView` draws the water
snail and `MapView` animates the farm pump. `python tools/art/make_mill_art.py` writes the original versions to
`build/art-preview` for comparison.

| File | Size | Content |
|---|---|---|
| `miller.png` | 7 frames of 112 x 120, feet at bottom centre | Rest, heave, brace, swat, hurt, breathing and swat windup. A blue tint and drips mark the open sluice |
| `millstone.png` | 52 x 52 | Grooved stone with a square iron hub. The game rotates it as it rolls |
| `mill_frame.png` | 48 x 84 | Original preview. The timber on tile `\|` now uses the 40 × 84 frame in `dungeon.png`, anchored at the bottom |
| `mill_beam.png` | 3 cells of 32 x 32 | The brass rope eye in the last frame sits on the overhead beam from `dungeon.png` at each hook point (`"`) |
| `race.png` | 8 columns x 4 rows of 32 x 32 | The current shader scrolls the first column. Rows are open water, top bank, bottom bank and both banks |
| `mill_furrow.png` | 32 x 32 | Water texture that scrolls along the stone's route and fades as the furrow drains |
| `snail.png` | 5 frames of 68 x 60, feet at bottom centre | Rest, crawl, jet windup, jet attack and flipped onto its shell. The exposed pale foot marks vulnerability |
| `pump.png` | 4 frames of 80 x 80, feet at bottom centre | Tobias's timber pump, with the Miller's brass wheel turning in place and the trough flowing left |

What must stay readable: the lane on the floor shows where the stone will roll, it turns solid once his aim is fixed,
and a pulsing ring marks a frame that will jam it. Only then, while he strains at the chain, can he be hurt.

## Not yet
Icons for skills. The list will follow here. The four special attacks are drawn in code for now: the whirlwind spins Ben's
frames round with the scythe, the hammer's earthquake is a zigzag crack on the floor, the vault lifts the charge pose. A
spin pose, a crack decal and a vaulting pose would read better once the specials are kept; their sounds are borrowed. Sword and spear use the swing poses of
`ben_fight.png` for now (the spear is pushed forward as it strikes); a thrust pose of its own would read better.
For the hammer the game uses the columns 7-9 of `ben_fight.png` (the big swing) for every blow. Its own three poses (lifting it
over the shoulder, bringing it down, the head on the floor) would make it read better; ask before drawing them.

## 6. Town (M3)
The town's four stationary people, three buildings and street furniture have replacement sprites.

| File | Size | What |
|---|---|---|
| `marta.png` | 2 frames of 80 x 92 side by side: breathing in, breathing out | The smith as in *faces-of-hollowmere*: curls under an orange scarf, leather apron, hammer over her shoulder. Ben's proportions (large head), a little taller than he is |
| `iwan.png` | the same | The innkeeper: round, bald, big moustache, red waistcoat, white apron, towel over his arm |
| `grete.png` | the same | Shopkeeper: small, grey bun, glasses, lilac dress, orange shawl |
| `lo.png` | the same | Shopkeeper: tall, thin, flat cap, short grey beard, long green coat, ledger |
| `inn.png`, `shop.png` | 280 x 186 | Inn with a red roof and general store with an awning. Door centers at x = 115 and x = 163 respectively |
| `smithy.png` | 204 x 167 | Timber workshop with an open forge |
| `board.png`, `signpost.png`, `lamp.png` | 64 x 72, 60 x 72, 36 x 100 | Notice board, signpost, street lamp |

## 7. Portraits, people who walk, the house (M3b, delivered)
The pictures in this section are in the game. Keep their filenames and frame sizes when revising them.

### Portraits: nine pictures of 128 x 128
Head and shoulders, seen from the front or turned slightly to the **right** (the portrait stands at the left edge of the
screen), face in the middle, the eyes about 56 pixels from the top. A calm, dark background or a transparent one; the
game draws the frame. The style of *faces-of-hollowmere*.

| File | Who |
|---|---|
| `portrait_ben.png` | Ben: ginger curls, red scarf, dark shirt with straw lacing. Tired, friendly, a little on his guard |
| `portrait_marta.png` | The smith: dark curls under an orange scarf, leather apron, hammer over her shoulder |
| `portrait_iwan.png` | The innkeeper: bald, huge moustache, red waistcoat and bow tie. Beams |
| `portrait_grete.png` | The shopkeeper: grey bun, glasses, orange shawl |
| `portrait_lo.png` | The other shopkeeper: flat cap, short grey beard, green coat |
| `portrait_tobias.png` | The carpenter: ginger curls and beard, a pencil behind each ear, dungarees over an orange shirt |
| `portrait_aas.png` | The doctor: blonde curls and a long plait, round glasses, white coat, a flask of something green |
| `portrait_quill.png` | The mayor: top hat, white whiskers, blue coat, chain of office, a cane |
| `portrait_wick.png` | Wick, a child: dark curls, a yellow raincoat that is too big |

Later, if you like: more expressions of the same size (happy, worried, angry). Tell me, and I build them in.

### People who walk
`tobias.png`, `aas.png`, `quill.png`, `wick.png`: 4 frames of 80 x 92 side by side: standing, breathing in, left foot
forward, right foot forward. They are seen from the front even when they walk sideways or away. Better would be the layout
of `player.png` (4 walking poses x down, up, left, right) in frames of 80 x 92; I would adapt the game to it.

`cat.png`: 4 frames of 48 x 36, looking right: sitting, sitting with its tail up, two steps.

### Ben waters
So far the can is a picture that tilts in his hand. Better: `ben_pour.png`, 96 x 96, 4 rows (down, up, left, right), 3
columns: lifting the can, pouring, pouring (arm a little lower), **with** the can, without the water (the game draws it).
Needs a small change in the game. Until then: `can.png`, 40 x 30, spout to the right, handle at 13, 5.

### Inside the house
| File | Size | What |
|---|---|---|
| `house.png` | 128 x 128: 4 columns x 4 rows of 32 x 32 | Columns: wooden floor, wall from above, wall front, door mat. Rows: four variants. No seams |
| `bed.png` | 60 x 76 | Odette's old bed, the quilt in patches |
| `stove.png` | 64 x 92 | Iron stove with a pipe and a kettle |
| `table.png` | 100 x 70 | Table with the letter, a bowl and a candle |
| `books.png` | 64 x 56 | Bookshelf, stands against the wall |
| `window.png` | 44 x 32 | Window in the wall, morning light |
