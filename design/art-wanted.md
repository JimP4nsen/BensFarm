# Graphics wanted

State: M1 (the fight). Everything here already works in the game with a placeholder, so each picture can be replaced on
its own, in any order. Sizes are in pixels of the picture (the game shows them 1:1 at 960 x 540).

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

## 3. The cellar

| File | Size | What |
|---|---|---|
| `cellar.png` | 128 x 128: 4 columns x 4 rows of 32 x 32 | Columns: stone floor, wall from above, wall front, hole the enemies climb out of. Rows: four variants. Floor and walls must join without seams |
| `post.png` | 32 x 60 | Wooden post with the red rope around it: the rope can hook on to it |
| new: `brazier.png`, `shelf.png`, `mushrooms.png`, `roots.png` | about 48 x 64, 96 x 80, 32 x 32, 96 x 64 | Decoration as in *The Rootmother*. In the training room |

## 4. Small things

| File | Size | What |
|---|---|---|
| `scythe.png` | 80 x 48 | Lies to the right, blade pointing down; Ben holds it at the point 8, 24 from the top left |
| `seed.png` | 16 x 16 | The seed the onion spits |
| new: `hook.png` | 16 x 16 | End of the red rope, pointing right |
| new: `cut.png` | 5 frames of 128 x 128 | The light trail of a swing to the right, if you want a drawn one instead of the computed one |

## Not yet
The Rootmother herself, other weapons, icons for skills and items, portraits for conversations: from M2 on. The lists will
follow here.
