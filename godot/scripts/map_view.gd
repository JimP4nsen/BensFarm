class_name MapView
extends Node2D
## Ground and terrain edges draw below the player. Props sort by their ground contact.

const TILE := 16
const TILES := preload("res://art/tiles.png")
const EDGES := preload("res://art/edges.png")
const FENCE := preload("res://art/fence.png")
## The broken stretch of the field's fence and what grows there, in 32 × 48 frames.
const HEDGE := preload("res://art/hedge.png")
const HEDGE_FRAMES := {"-": 0, ")": 2, "/": 3}
const HEDGE_PLANTED := 1
const SPOON := 4  # Lunch's, while the hedge shuts it out
const HEDGE_TILES := "-)/"
const GARDEN := preload("res://art/garden.png")
const MEADOW := preload("res://art/meadow.png")
const PONDLIFE := preload("res://art/pondlife.png")
const DUCK := preload("res://art/duck.png")
const REEDS := preload("res://art/reeds.png")
## One atlas per depth. Each contains floor, wall cap, wall face and enemy gate tiles.
const CELLAR_ATLASES: Array[Texture2D] = [
	preload("res://art/cellar.png"),
	preload("res://art/cellar_slate.png"),
	preload("res://art/cellar_moss.png"),
	preload("res://art/cellar_sandstone.png"),
	preload("res://art/cellar_rootbed.png"),
]
const CellarFixtures := preload("res://scripts/cellar_fixtures.gd")
const CELLAR_WALLS := "Hbhwdknixg[]"  # the letters after H: something stands or hangs in front of it
const CELLAR_COLUMNS := {":": 0, "P": 0, "o": 0, "U": 0, "Y": 0, "q": 0, "v": 0, "z": 0, "O": 0, "e": 3, "&": 0, "*": 0, "^": 0, "=": 0, "$": 0, "|": 0, "<": 0, ">": 0, "\"": 0}  # the wall: 1 from above, 2 its front
const HOUSE := preload("res://art/house.png")
const HOUSE_WALLS := "jZaJ+}"
const HOUSE_WALL_RISE := 12.0
const HOUSE_FURNITURE := preload("res://art/house_furniture.png")
const CELLAR_FURNITURE := preload("res://art/cellar_furniture.png")
const SUPPLY_SHELF := preload("res://art/supply_shelf.png")
const WALL_ROOTS := preload("res://art/roots.png")
const EXIT_ROPE := preload("res://art/rope.png")
const ROPE_DROP_STEPS := 30
const HOUSE_FURNITURE_REGIONS := {
	"J": Rect2(0, 0, 40, 56), "+": Rect2(40, 0, 48, 56), "}": Rect2(88, 0, 36, 76),
	"!": Rect2(124, 0, 32, 48), ";": Rect2(156, 0, 36, 38),
}
const RUG := Rect2(0, 80, 148, 88)
const CELLAR_FURNITURE_REGIONS := {"[": Rect2(0, 0, 40, 68), "]": Rect2(40, 0, 46, 68)}
const SIDE_SHELF := Rect2(86, 0, 40, 76)
const SUPPLY_SHELF_FRONT := Rect2(0, 0, 96, 80)
const SUPPLY_SHELF_SIDE := Rect2(96, 0, 40, 76)
## Multipliers relative to the normal art scale, all anchored at the feet or base.
const TOWN_ADULT_SCALE := 0.9
const CAT_SCALE := 0.8
const PROP_SCALES := {"V": 1.2, "a": 1.12, ";": 0.85, "W": 0.85, "A": 0.9}
const CONTACT_SHADOWS := {
	"a": Vector2(34, 8), "V": Vector2(37, 10), "K": Vector2(34, 10), "Q": Vector2(56, 13),
	"!": Vector2(19, 8), ";": Vector2(19, 8), "h": Vector2(46, 10), "x": Vector2(34, 10),
	"b": Vector2(25, 10), "*": Vector2(25, 10), "i": Vector2(44, 9), "Y": Vector2(25, 9),
	"k": Vector2(30, 9), "W": Vector2(61, 14), "S": Vector2(68, 16), "A": Vector2(30, 9),
	"o": Vector2(15, 7),
	"N": Vector2(31, 8), "y": Vector2(15, 7), "t": Vector2(16, 8),
	"1": Vector2(27, 9), "2": Vector2(27, 9), "3": Vector2(27, 9), "4": Vector2(24, 9),
}
## The cart's wheel sits behind and left of its support leg. Mushroom stems end just above the frame edge.
const CONTACT_OFFSETS := {"S": Vector2(-3, -2), "o": Vector2(-1, -1)}
const WINDOW := preload("res://art/window.png")
const DETAIL_SCALE := 0.5
const TERRAIN_FRAME := 32
const TREES := [
	preload("res://art/tree.png"), preload("res://art/tree_birch.png"), preload("res://art/tree_spruce.png"),
]
const WOODLAND := preload("res://art/woodland.png")
const WOODLAND_FRAME := Vector2(128, 136)
const FERN_RECT := Rect2(256, 136, 32, 24)
const PROPS := {
	"r": preload("res://art/rock.png"),
	"C": preload("res://art/cottage.png"),
	"B": preload("res://art/barn.png"),
	"W": preload("res://art/well.png"),
	"P": preload("res://art/post.png"),
	"b": preload("res://art/brazier.png"),
	"*": preload("res://art/brazier.png"),  # the same, standing on the floor
	"h": preload("res://art/shelf.png"),
	"o": preload("res://art/mushrooms.png"),
	"S": preload("res://art/stall.png"),
	"A": preload("res://art/anvil.png"),
	"n": preload("res://art/banner.png"),
	"i": preload("res://art/tool_rack.png"),
	"x": preload("res://art/crates.png"),
	"g": preload("res://art/garlic.png"),
	"Y": preload("res://art/dummy.png"),
	"I": preload("res://art/inn.png"),
	"M": preload("res://art/smithy.png"),
	"G": preload("res://art/shop.png"),
	"N": preload("res://art/board.png"),
	"y": preload("res://art/signpost.png"),
	"t": preload("res://art/lamp.png"),
	"V": preload("res://art/bed.png"),
	"K": preload("res://art/stove.png"),
	"Q": preload("res://art/table.png"),
	"a": preload("res://art/books.png"),
}
## By the tile they stand on. Two frames side by side: breathing in and out.
const PEOPLE := {
	"1": preload("res://art/marta.png"),
	"2": preload("res://art/iwan.png"),
	"3": preload("res://art/grete.png"),
	"4": preload("res://art/lo.png"),
}
## Town walkers have a row for each facing. The cat has one row, mirrored when it faces left.
const WALKERS := {
	"5": preload("res://art/tobias.png"),
	"6": preload("res://art/aas.png"),
	"7": preload("res://art/quill.png"),
	"8": preload("res://art/wick.png"),
	CAT: preload("res://art/cat.png"),
}
const CAT := "9"
const WALKER_STRIDE := 5  # WorldSim.get_walkers(): tile, x, y, facing, moving
const WALK := [2, 0, 3, 0]  # frames of a person walking
const WALK_CAT := [2, 3]
const STRIDE := 9  # steps between these frames
const BREATH := 36  # steps
const BACK := Vector2(0, 5)  # so far up on their tile that Ben in front of them does not hide their faces
## Lie flat on the cellar floor, centred on their tile and drawn under everybody.
const FLOOR_DETAILS := {
	"q": preload("res://art/straw.png"),
	"v": preload("res://art/drain.png"),
	"z": preload("res://art/cracks.png"),
	"O": preload("res://art/chalk_ring.png"),
}
const WELL_BROKEN := preload("res://art/well_broken.png")
## Two frames side by side: closed and open.
const OPENING := {"d": preload("res://art/door.png"), "k": preload("res://art/chest.png")}
const COLUMNS := {
	".": 0, "X": 0, "C": 0, "B": 0, "T": 0, "{": 0, "r": 0, "f": 0, "-": 0, ")": 0, "/": 0, "I": 0, "M": 0, "G": 0, "N": 0, "y": 0, "t": 0,
	",": 1, "@": 1, "W": 1, "S": 1, "A": 1, "E": 1, "1": 1, "2": 1, "3": 1, "4": 1,
	"5": 1, "6": 1, "7": 1, "8": 1, "9": 1,
	"s": 2, "c": 2, "l": 2, "p": 2, "m": 2, "L": 2,
	"~": 3, "u": 3, "#": 4, "R": 5, "D": 6,
}
const LUNCH_COLUMN := 4  # of garden.png
const GARDEN_FRAME := Vector2(32, 36)
const SHADOWS := {
	"T": Vector2(18, 5), "{": Vector2(16, 4), "r": Vector2(12, 4), "C": Vector2(64, 7),
	"B": Vector2(47, 6), "I": Vector2(64, 7), "M": Vector2(47, 6), "G": Vector2(64, 7),
	"^": Vector2(11, 4), "=": Vector2(11, 4),
}
const SIDES := [Vector2i.UP, Vector2i.RIGHT, Vector2i.DOWN, Vector2i.LEFT]

var things := Node2D.new()
var props := {}  ## cell -> Sprite2D of what stands there, for Lights
var house_frame := Rect2()  ## The visible room, in simulation coordinates.
var house_floor := Rect2()  ## The floor and its side trim, for cast shadow clipping.

var _sim: WorldSim
var _cellar_atlas: Texture2D
var _cellar_fixtures: CellarFixtures
var _opening: Array[Sprite2D] = []
var _way: Array[WayLight] = []  # light from behind the door, once it is open
var _exit_rope: Sprite2D
var _rope_drop_step := -1
var _well: Sprite2D
var _lunch: Sprite2D
var _lunch_home := Vector2()
var _spoon: Sprite2D
var _broken: Array[Sprite2D] = []  # the stretch of fence where living wood can be planted
var _hedge_cells: Array[Vector2i] = []  # in the order of the map's text, as bf::shape_farm counts them
var _people := {}  # tile -> Sprite2D
var _walkers := {} # tile -> Sprite2D
var _indoors := false
var _marks := {}   # tile -> Mark, over a person's head
var _steps := 0


func build(sim: WorldSim, integrate_cellar_fixtures: bool, cellar_depth := 0) -> void:
	_sim = sim
	_cellar_atlas = CELLAR_ATLASES[clampi(cellar_depth, 0, CELLAR_ATLASES.size() - 1)]
	if integrate_cellar_fixtures:
		_cellar_fixtures = CellarFixtures.new()
	things.y_sort_enabled = true
	add_child(things)
	_indoors = sim.find_tile("j").x >= 0
	var size := sim.get_map_size()
	var floor_bounds := Rect2()
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			var supply_shelf := tile == "h" and x * 2 >= size.x
			if _indoors and tile not in HOUSE_WALLS:
				var area := Rect2(Vector2(cell * TILE), Vector2.ONE * TILE)
				floor_bounds = floor_bounds.merge(area) if floor_bounds.has_area() else area
				if tile != "E":
					house_floor = house_floor.merge(area) if house_floor.has_area() else area
			var feet := Vector2(x * TILE + TILE / 2.0, (y + 1) * TILE)
			if tile == "V":
				feet.x -= TILE / 2.0  # two tiles wide
			elif tile == "a":
				if _tile(cell + Vector2i.LEFT) == "a":
					continue
				feet.x += TILE / 2.0
				feet.y += 3  # the feet of the bookcase sit just past the baseboard
			if tile == "}" or tile == "h":
				var inward := _side_wall_inward(cell, HOUSE_WALLS if _indoors else CELLAR_WALLS)
				if inward != 0:
					var texture := HOUSE_FURNITURE if _indoors else CELLAR_FURNITURE
					var region: Rect2 = HOUSE_FURNITURE_REGIONS["}"] if _indoors else SIDE_SHELF
					if supply_shelf:
						texture = SUPPLY_SHELF
						region = SUPPLY_SHELF_SIDE
					# Put the back of the profile at the inner edge of the wall tile.
					var inset: float = TILE if _indoors else TILE / 2.0 + region.size.x * DETAIL_SCALE / 2.0
					var sprite := _add_prop(texture, feet + Vector2(inward * inset, 0), region)
					sprite.flip_h = inward < 0
					sprite.set_meta("contact_size", Vector2(18, 12))
					props[cell] = sprite
					continue
				if tile == "}":
					continue
			if _indoors and HOUSE_FURNITURE_REGIONS.has(tile):
				var sprite := _add_prop(HOUSE_FURNITURE, feet, HOUSE_FURNITURE_REGIONS[tile])
				sprite.scale *= float(PROP_SCALES.get(tile, 1.0))
				if tile == "!":
					sprite.flip_h = x % 2 == 0
				if tile in HOUSE_WALLS:
					sprite.set_meta("flat", true)
				props[cell] = sprite
			elif CELLAR_FURNITURE_REGIONS.has(tile):
				var sprite := _add_prop(CELLAR_FURNITURE, feet, CELLAR_FURNITURE_REGIONS[tile])
				sprite.set_meta("flat", true)
				props[cell] = sprite
			elif tile == "T" or tile == "{":
				props[cell] = _add_woodland(tile, cell, feet)
			elif tile == "U":
				_exit_rope = _add_prop(EXIT_ROPE, feet)
				_exit_rope.hide()
			elif PROPS.has(tile):
				var sprite := _add_prop(SUPPLY_SHELF, feet, SUPPLY_SHELF_FRONT) if supply_shelf else _add_prop(PROPS[tile], feet)
				sprite.scale *= float(PROP_SCALES.get(tile, 1.0))
				props[cell] = sprite
				if tile in CELLAR_WALLS or (tile in HOUSE_WALLS and tile != "a"):
					sprite.set_meta("flat", true)  # it hangs in the wall: no shadow on the floor
				if _cellar_fixtures:
					_cellar_fixtures.place(tile, sprite)
				if tile == "W":
					_well = sprite
			elif tile == "f":
				var connections := 0
				for side in SIDES.size():
					if _tile(cell + SIDES[side]) in ["f", ")"]:
						connections |= 1 << side
				var region := Rect2(connections * TERRAIN_FRAME, 0, TERRAIN_FRAME, FENCE.get_height())
				_add_prop(FENCE, feet, region)
			elif OPENING.has(tile):
				var frame: Vector2 = OPENING[tile].get_size() / Vector2(2, 1)
				var sprite := _add_prop(OPENING[tile], feet, Rect2(Vector2.ZERO, frame))
				if tile == "k":
					props[cell] = sprite
				_opening.append(sprite)
				sprite.set_meta("tile", tile)
				sprite.set_meta("flat", true)  # in the wall
				if _cellar_fixtures:
					_cellar_fixtures.place(tile, sprite)
			elif HEDGE_FRAMES.has(tile):
				var sprite := _add_prop(HEDGE, feet, Rect2(HEDGE_FRAMES[tile] * TERRAIN_FRAME, 0, TERRAIN_FRAME, HEDGE.get_height()))
				_hedge_cells.append(cell)
				if tile == "-":
					_broken.append(sprite)
			elif tile == "L":
				var region := Rect2(Vector2(LUNCH_COLUMN * GARDEN_FRAME.x, 0), GARDEN_FRAME)
				_lunch = _add_prop(GARDEN, feet, region)
				_lunch_home = feet
				_spoon = Sprite2D.new()
				_spoon.texture = HEDGE
				_spoon.region_enabled = true
				_spoon.region_rect = Rect2(SPOON * TERRAIN_FRAME, 0, TERRAIN_FRAME, HEDGE.get_height())
				_spoon.centered = false
				_spoon.offset = Vector2(-TERRAIN_FRAME / 2.0 + 9, -HEDGE.get_height() + 1)  # in its hand
				_spoon.hide()
				_lunch.add_child(_spoon)
			elif PEOPLE.has(tile):
				var frame: Vector2 = PEOPLE[tile].get_size() / Vector2(2, 1)
				var sprite := _add_prop(PEOPLE[tile], feet - BACK, Rect2(Vector2.ZERO, frame))
				sprite.scale *= TOWN_ADULT_SCALE
				props[cell] = sprite
				_people[tile] = sprite
				_marks[tile] = _add_mark(sprite.position - Vector2(0, frame.y * sprite.scale.y))
			elif WALKERS.has(tile):
				var frame: Vector2 = WALKERS[tile].get_size() / Vector2(4, 1 if tile == CAT else 4)
				var sprite := _add_prop(WALKERS[tile], feet, Rect2(Vector2.ZERO, frame))
				sprite.scale *= CAT_SCALE if tile == CAT else TOWN_ADULT_SCALE
				_walkers[tile] = sprite
				_marks[tile] = _add_mark(feet - Vector2(0, frame.y * sprite.scale.y))
	if _indoors:
		house_frame = floor_bounds.grow_individual(4, TILE + HOUSE_WALL_RISE, 4, 0)
		house_floor = house_floor.grow_individual(3, 0, 3, 0)
	queue_redraw()


## Opens the way on and starts lowering the rope back up after a cellar fight.
func open_up() -> void:
	if _exit_rope and _sim.get_room() > 0 and _rope_drop_step < 0:
		_rope_drop_step = 0
	for sprite in _opening:
		sprite.region_rect.position.x = sprite.region_rect.size.x
		if sprite.get_meta("tile") != "d":
			continue
		# On the ground under everybody, and in the doorway over the door.
		for in_doorway in [false, true]:
			var way := WayLight.new()
			way.in_doorway = in_doorway
			way.position = sprite.position
			way.z_index = 1 if in_doorway else 0
			add_child(way)
			if not in_doorway:
				move_child(way, things.get_index())
			_way.append(way)


func exit_rope_ready() -> bool:
	return _rope_drop_step == ROPE_DROP_STEPS


func _advance_exit_rope() -> void:
	if _rope_drop_step < 0 or exit_rope_ready():
		return
	_rope_drop_step += 1
	var size := EXIT_ROPE.get_size()
	var remaining := 1.0 - _rope_drop_step / float(ROPE_DROP_STEPS)
	var hidden := floorf(size.y * remaining * remaining)
	# Reveal from the dangling tip, keeping the attachment and the sprite's depth fixed.
	_exit_rope.region_enabled = true
	_exit_rope.region_rect = Rect2(0, hidden, size.x, size.y - hidden)
	_exit_rope.show()


## Where the door and the chest stand, for the dust when they open.
func openings() -> Array[Vector2]:
	var at: Array[Vector2] = []
	for sprite in _opening:
		at.append(sprite.position)
	return at


func show_well(repaired: bool) -> void:
	if _well:
		_well.texture = PROPS["W"] if repaired else WELL_BROKEN


func show_lunch(at_home: bool) -> void:
	if _lunch:
		_lunch.visible = at_home


## Living wood planted along the broken stretch of the fence, before it has grown.
func show_hedge(planted: bool) -> void:
	for sprite in _broken:
		sprite.region_rect.position.x = (HEDGE_PLANTED if planted else HEDGE_FRAMES["-"]) * TERRAIN_FRAME


## Lunch on the far side of the hedge, spoon in hand, or back on the field.
func shut_out_lunch(outside: bool) -> void:
	if not _lunch or _hedge_cells.is_empty():
		return
	_lunch.position = _outside_hedge() if outside else _lunch_home
	_lunch.flip_h = outside  # it looks back at the field
	_spoon.visible = outside


## Where Lunch sits now (or would, if there is none on this map).
func lunch_position() -> Vector2:
	return _lunch.position if _lunch else Vector2.ZERO


## Lunch comes in through the gate that was just cut, and goes back to its place on the field. `arrived` runs
## when it hops through the gate.
func lunch_through_gate(arrived := Callable()) -> void:
	if not _lunch or _hedge_cells.is_empty():
		return
	shut_out_lunch(true)
	var gate := _feet(_hedge_cells[_hedge_cells.size() / 2])
	var tween := create_tween()
	tween.tween_interval(0.6)
	tween.tween_callback(func() -> void: _spoon.hide())
	for to: Vector2 in [gate, gate + Vector2(-TILE, 0), _lunch_home]:
		var steps := maxi(2, int(_lunch.position.distance_to(to) / 6.0))  # small hops
		tween.tween_property(_lunch, "position", to, steps * 0.12)
		if to == gate and arrived.is_valid():
			tween.tween_callback(arrived)
	tween.tween_callback(func() -> void: _lunch.flip_h = false)


## Beside the middle of the hedge, on the side away from the field.
func _outside_hedge() -> Vector2:
	var middle := _hedge_cells[_hedge_cells.size() / 2]
	var side := Vector2i.RIGHT if _tile(middle + Vector2i.LEFT) in "sclpmL" else Vector2i.LEFT
	return _feet(middle + side)


func _feet(cell: Vector2i) -> Vector2:
	return Vector2(cell.x * TILE + TILE / 2.0, (cell.y + 1) * TILE)


## Updates the people and cellar exits once per physics step.
func show_people(ben: Vector2) -> void:
	_steps += 1
	var bob := absf(sin(_steps * 0.08)) * 3.0
	_show_walkers(ben, bob)
	for tile: String in _people:
		var sprite: Sprite2D = _people[tile]
		var frame := (_steps / BREATH + tile.unicode_at(0)) % 2
		sprite.region_rect.position.x = frame * sprite.region_rect.size.x
		var to := ben - sprite.position
		if to.length() < 60.0 and absf(to.x) > 4.0:
			sprite.flip_h = to.x < 0.0
		_marks[tile].position.y = _marks[tile].get_meta("y") - bob
	for way in _way:
		way.advance()
	_advance_exit_rope()


func _show_walkers(ben: Vector2, bob: float) -> void:
	var walkers := _sim.get_walkers()
	for i in range(0, walkers.size(), WALKER_STRIDE):
		var tile := char(walkers[i])
		var sprite: Sprite2D = _walkers[tile]
		sprite.position = Vector2(walkers[i + 1], walkers[i + 2])
		var facing := walkers[i + 3]
		var moving := walkers[i + 4] != 0
		var to_ben := ben - sprite.position
		var frame := (_steps / BREATH + walkers[i]) % 2
		if moving:
			var walk: Array = WALK_CAT if tile == CAT else WALK
			frame = walk[_steps / STRIDE % walk.size()]
		if tile == CAT:
			if moving and facing in [WorldSim.FACING_LEFT, WorldSim.FACING_RIGHT]:
				sprite.flip_h = facing == WorldSim.FACING_LEFT
			elif not moving and to_ben.length_squared() < 60.0 * 60.0 and absf(to_ben.x) > 4.0:
				sprite.flip_h = to_ben.x < 0.0
		else:
			if not moving and to_ben.length_squared() < 60.0 * 60.0:
				if absf(to_ben.x) > absf(to_ben.y):
					facing = WorldSim.FACING_LEFT if to_ben.x < 0.0 else WorldSim.FACING_RIGHT
				elif absf(to_ben.y) > 4.0:
					facing = WorldSim.FACING_UP if to_ben.y < 0.0 else WorldSim.FACING_DOWN
			sprite.region_rect.position.y = facing * sprite.region_rect.size.y
		sprite.region_rect.position.x = frame * sprite.region_rect.size.x
		_marks[tile].position = sprite.position - Vector2(0, sprite.region_rect.size.y * sprite.scale.y + 3 + bob)


## Over the head of somebody who has something new to say.
## news: FarmSim.NEWS_*. An errand gets an exclamation mark, a chat a fainter bubble with dots.
func show_mark(tile: String, news: int) -> void:
	if not _marks.has(tile):
		return
	var mark: Mark = _marks[tile]
	mark.visible = news != FarmSim.NEWS_NONE
	if mark.chat != (news == FarmSim.NEWS_CHAT):
		mark.chat = news == FarmSim.NEWS_CHAT
		mark.queue_redraw()


func _add_mark(head: Vector2) -> Mark:
	var mark := Mark.new()
	mark.material = Lights.unshaded()  # readable at night
	mark.position = head - Vector2(0, 3)
	mark.set_meta("y", mark.position.y)
	mark.z_index = 1  # never behind a tree
	mark.hide()
	add_child(mark)
	return mark


## A speech bubble with an exclamation mark, or with three dots for a chat; its position is the lower end.
class Mark extends Node2D:
	var chat := false

	func _draw() -> void:
		if chat:
			draw_rect(Rect2(-6, -10, 12, 9), Color("3a2018", 0.7))
			draw_rect(Rect2(-5, -9, 10, 7), Color("d8cdb8", 0.7))
			draw_rect(Rect2(-2, -1, 2, 2), Color("3a2018", 0.7))
			for x in [-4, -1, 2]:
				draw_rect(Rect2(x, -6, 2, 2), Color("5a3a2c"))
			return
		draw_rect(Rect2(-5, -13, 10, 13), Color("3a2018"))
		draw_rect(Rect2(-4, -12, 8, 11), Color("fff4d8"))
		draw_rect(Rect2(-1, -10, 2, 5), Color("c8382c"))
		draw_rect(Rect2(-1, -4, 2, 2), Color("c8382c"))


## Warm light from behind an open door: a bright flash as it swings open, then a slow pulse. On the ground it falls
## out across the floor; in the doorway it fills the dark arch, and sparks drift out of it. Its position is the
## door's feet. Unshaded, so it shows in the dark cellar, and added to what is below.
class WayLight extends Node2D:
	const COLOUR := Color("ffc46a")
	const SPARK := Color("ffe9a0")
	const OPEN_STEPS := 50  # from the flash down to the pulse
	const SPARKS := 10
	const LAYERS := 7  # of the light on the floor

	var in_doorway := false
	var _steps := 0
	var _sparks: Array[Dictionary] = []  # {at, speed, age, life}

	func _ready() -> void:
		var glow := CanvasItemMaterial.new()
		glow.light_mode = CanvasItemMaterial.LIGHT_MODE_UNSHADED
		glow.blend_mode = CanvasItemMaterial.BLEND_MODE_ADD
		material = glow

	func advance() -> void:
		_steps += 1
		if in_doorway:
			if _sparks.size() < SPARKS and _steps % 9 == 0:
				_sparks.append({at = Vector2(randf_range(-5, 5), randf_range(-20, -4)),
					speed = Vector2(randf_range(-0.15, 0.15), randf_range(0.12, 0.3)), age = 0,
					life = randi_range(60, 110)})
			for spark in _sparks:
				spark.age += 1
				spark.at += spark.speed
				spark.at.x += sin((_steps + spark.life) * 0.07) * 0.08
			_sparks = _sparks.filter(func(spark: Dictionary) -> bool: return spark.age < spark.life)
		queue_redraw()

	## 0..1: full at the moment the door opens, then a pulse around 0.45.
	func _strength() -> float:
		var opening := 1.0 - minf(1.0, _steps / float(OPEN_STEPS))
		return lerpf(0.45 + 0.12 * sin(_steps * 0.06), 1.0, opening * opening)

	func _draw() -> void:
		var strength := _strength()
		if not in_doorway:
			# The light falls out of the doorway and spreads over the floor.
			# Many faint layers, each a little narrower and shorter, so that it fades towards its edges and its end.
			for layer in LAYERS:
				var inner := layer / float(LAYERS - 1)
				var half := lerpf(7.0, 3.0, inner)
				var spread := lerpf(30.0, 8.0, inner)
				var reach := lerpf(52.0, 16.0, inner)
				draw_colored_polygon(PackedVector2Array([
					Vector2(-half, 0), Vector2(half, 0), Vector2(spread, reach), Vector2(-spread, reach),
				]), Color(COLOUR, 0.07 * strength))
			return
		# The dark arch behind the open door glows: brighter at the bottom, where the light comes through.
		for band in 5:
			var top := -26.0 + band * 5.0
			var half := 4.0 if band == 0 else 6.0
			draw_rect(Rect2(-half, top, half * 2.0, -top), Color(COLOUR, 0.14 * strength))
		for spark in _sparks:
			var fade: float = 1.0 - spark.age / float(spark.life)
			draw_rect(Rect2(spark.at.round(), Vector2.ONE), Color(SPARK, 0.9 * fade * minf(1.0, spark.age / 10.0)))


func _draw() -> void:
	if _sim == null:
		return
	var size := _sim.get_map_size()
	if _indoors:
		_draw_house(size)
		return
	var cellar_faces: Array[Vector2i] = []
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			if tile in CELLAR_WALLS or CELLAR_COLUMNS.has(tile):
				var front := _is_cellar_face(cell, size.y)
				var column: int = CELLAR_COLUMNS.get(tile, 2 if front else 1)
				_draw_region(_cellar_atlas, Rect2(x * TILE, y * TILE, TILE, TILE), column, _variation(cell), TERRAIN_FRAME)
				if front:
					cellar_faces.append(cell)
				elif tile == "w":
					# Side-wall roots tuck into the masonry of their own tile.
					draw_texture_rect(WALL_ROOTS, Rect2(x * TILE + 2, y * TILE + 1, 12, 14), false)
				continue
			var terrain: int = COLUMNS[tile]
			var area := Rect2(x * TILE, y * TILE, TILE, TILE)
			var variation := _variation(cell)
			_draw_region(TILES, area, terrain, variation, TERRAIN_FRAME)
			if terrain == 1 or terrain == 3:
				_draw_edges(cell, area, terrain)
			if tile == ".":
				if hash(cell) % 5 == 0 and SIDES.any(func(side: Vector2i) -> bool: return _tile(cell + side) in ["T", "{"]):
					var fern_size := FERN_RECT.size * DETAIL_SCALE
					draw_texture_rect_region(WOODLAND, Rect2(area.get_center() - fern_size * 0.5, fern_size), FERN_RECT)
				elif (x * 19 + y * 7) % 23 < 2:
					_draw_detail(MEADOW, area.get_center())
			elif terrain == 3:
				_draw_pondlife(cell, tile, area, variation)
	for cell in cellar_faces:
		CellarFixtures.draw_wall_segment(self, _cellar_atlas, cell.x, (cell.y + 1) * TILE)
		_draw_wall_roots(cell, size.y)
	if _cellar_fixtures:
		_cellar_fixtures.draw(self, _cellar_atlas, size)
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			if FLOOR_DETAILS.has(tile):  # larger than their tile, so only once all the ground is there
				draw_set_transform(Vector2.ZERO)
				_draw_detail(FLOOR_DETAILS[tile], Vector2(x + 0.5, y + 0.5) * TILE)
			elif tile == "P":
				draw_set_transform(Vector2.ZERO)
				CellarFixtures.draw_post_base(self, _cellar_atlas, props[cell].position)
			if SHADOWS.has(tile):
				var center := Vector2(x * TILE + 10, (y + 1) * TILE - 3)
				if tile == "T" or tile == "{":
					center = props[cell].position - Vector2(0, 3)
				draw_set_transform(center, 0.0, SHADOWS[tile])
				draw_circle(Vector2.ZERO, 1.0, Color(0.13, 0.18, 0.14, 0.35))
	draw_set_transform(Vector2.ZERO)
	_draw_contact_shadows()


func _is_cellar_face(cell: Vector2i, height: int) -> bool:
	return _tile(cell) in CELLAR_WALLS and cell.y + 1 < height and _tile(cell + Vector2i.DOWN) not in CELLAR_WALLS


func _draw_wall_roots(cell: Vector2i, height: int) -> void:
	# Fit the whole root to the available segments at its anchor's depth.
	# Draw it one segment at a time so nearer walls can cover it with their own stone.
	for dx in [-1, 0, 1]:
		var anchor := cell + Vector2i(dx, 0)
		if _tile(anchor) != "w" or not _is_cellar_face(anchor, height):
			continue
		var left := int(_is_cellar_face(anchor + Vector2i.LEFT, height))
		var right := int(_is_cellar_face(anchor + Vector2i.RIGHT, height))
		var strip_width := WALL_ROOTS.get_width() / float(1 + left + right)
		var area := Rect2(cell.x * TILE, (cell.y + 1) * TILE - 32, TILE, 32)
		var source := Rect2((left - dx) * strip_width, 0, strip_width, WALL_ROOTS.get_height())
		draw_texture_rect_region(WALL_ROOTS, area, source)


func _draw_house(size: Vector2i) -> void:
	draw_rect(Rect2(Vector2.ZERO, Vector2(size * TILE)), Color("21181d"))
	var windows: Array[Vector2i] = []
	var wall_faces: Array[Vector2i] = []
	var floor_edges: Array[Rect2] = []
	var rug_cell := Vector2i(-1, -1)
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			var area := Rect2(x * TILE, y * TILE, TILE, TILE)
			if tile in HOUSE_WALLS:
				if y + 1 < size.y and _tile(cell + Vector2i.DOWN) not in HOUSE_WALLS + "E":
					wall_faces.append(cell)
				if tile == "Z":
					windows.append(cell)
				continue
			if tile != "E":
				if _tile(cell + Vector2i.LEFT) in HOUSE_WALLS:
					floor_edges.append(Rect2(area.position - Vector2(3, 0), Vector2(3, TILE)))
				if _tile(cell + Vector2i.RIGHT) in HOUSE_WALLS:
					floor_edges.append(Rect2(area.position + Vector2(TILE, 0), Vector2(3, TILE)))
				if _tile(cell + Vector2i.DOWN) in HOUSE_WALLS:
					floor_edges.append(Rect2(area.position + Vector2(0, TILE), Vector2(TILE, 3)))
			_draw_region(HOUSE, area, 3 if tile == "E" else 0, _variation(cell), TERRAIN_FRAME)
			if tile == "%":
				rug_cell = cell
	for edge in floor_edges:
		draw_rect(edge, Color("613e31"))
		var along := Vector2(edge.size.x, 0) if edge.size.x > edge.size.y else Vector2(0, edge.size.y)
		draw_line(edge.position, edge.position + along - along.normalized(), Color("866049"))
	for cell in wall_faces:
		_draw_house_wall(cell)
	for cell in windows:
		_draw_detail(WINDOW, (Vector2(cell) + Vector2(0.5, 0.4)) * TILE - Vector2(0, 5))
	if rug_cell.x >= 0:
		var rug_center := (Vector2(rug_cell) + Vector2(0.5, 0.5)) * TILE
		var rug_size := RUG.size * DETAIL_SCALE
		draw_texture_rect_region(HOUSE_FURNITURE, Rect2(rug_center - rug_size / 2.0, rug_size), RUG)
	_draw_contact_shadows()


func _draw_house_wall(cell: Vector2i) -> void:
	var at := Vector2(cell * TILE)
	var source := Vector2(2 * TERRAIN_FRAME, _variation(cell) * TERRAIN_FRAME)
	# Raise the cap and extend the plaster above the original baseboard.
	draw_texture_rect_region(HOUSE, Rect2(at - Vector2(0, HOUSE_WALL_RISE), Vector2(TILE, 2)),
		Rect2(source, Vector2(TERRAIN_FRAME, 4)))
	draw_texture_rect_region(HOUSE, Rect2(at - Vector2(0, HOUSE_WALL_RISE - 2), Vector2(TILE, HOUSE_WALL_RISE)),
		Rect2(source + Vector2(0, 4), Vector2(TERRAIN_FRAME, 18)))
	draw_texture_rect_region(HOUSE, Rect2(at + Vector2(0, 2), Vector2(TILE, 14)),
		Rect2(source + Vector2(0, 4), Vector2(TERRAIN_FRAME, 28)))


func _draw_contact_shadows() -> void:
	for cell: Vector2i in props:
		var sprite: Sprite2D = props[cell]
		var tile := _tile(cell)
		var size: Vector2 = sprite.get_meta("contact_size", CONTACT_SHADOWS.get(tile, Vector2.ZERO))
		if size == Vector2.ZERO:
			continue
		size *= sprite.scale / DETAIL_SCALE
		var offset: Vector2 = CONTACT_OFFSETS.get(tile, Vector2(1, 0))
		var center := sprite.position + offset
		draw_texture_rect(Lights.texture(), Rect2(center - size / 2.0, size), false, Color("1b1118", 0.76))


## The south-facing wall uses front art. A run along either side uses an inward-facing profile.
func _side_wall_inward(cell: Vector2i, walls: String) -> int:
	if _tile(cell + Vector2i.DOWN) not in walls + "#":
		return 0
	if _tile(cell + Vector2i.RIGHT) not in walls + "#":
		return 1
	if _tile(cell + Vector2i.LEFT) not in walls + "#":
		return -1
	return 0


func _draw_edges(cell: Vector2i, area: Rect2, terrain: int) -> void:
	var exposed := 0
	for side in SIDES.size():
		var neighbour: int = COLUMNS[_tile(cell + SIDES[side])]
		if terrain == 3 and neighbour != 3:
			exposed |= 1 << side
			_draw_region(EDGES, area, side, 1)
			_draw_region(EDGES, area, side, 2)
			if (cell.x * 17 + cell.y * 19 + side) % 7 < 2:
				_draw_region(EDGES, area, side, 5)
		elif terrain == 1 and neighbour == 0:
			exposed |= 1 << side
			_draw_region(EDGES, area, side, 0)
	for side in SIDES.size():
		var corner := (1 << side) | (1 << ((side + 3) % 4))
		if (exposed & corner) == corner:
			_draw_region(EDGES, area, side, 4 if terrain == 3 else 3)


func _draw_pondlife(cell: Vector2i, tile: String, area: Rect2, variation: int) -> void:
	if tile == "u":
		_draw_detail(DUCK, area.get_center())
	elif variation < 2 and _tile(cell + Vector2i.UP) not in ["~", "u"]:
		_draw_detail(REEDS, area.get_center())
	elif (cell.x + 3 * cell.y) % 11 == 0:
		_draw_detail(PONDLIFE, area.get_center())


## Nearby trees tend to be the same species. A separate cell hash picks the silhouette and trunk position.
func _add_woodland(tile: String, cell: Vector2i, feet: Vector2) -> Sprite2D:
	var variation := hash(cell)
	var offset := Vector2(variation % 9 - 4, -((variation >> 8) & 7))
	var sprite: Sprite2D
	if tile == "{":
		var origin := Vector2(((variation >> 16) & 1) * WOODLAND_FRAME.x, WOODLAND_FRAME.y)
		sprite = _add_prop(WOODLAND, feet + offset, Rect2(origin, WOODLAND_FRAME))
	else:
		var grove := Vector2i(Vector2(cell) / 5.0)
		var species := hash(grove) % TREES.size()
		if variation % 5 == 0:
			species = (species + 1) % TREES.size()
		if (variation >> 16) & 1:
			var origin := Vector2(species * WOODLAND_FRAME.x, 0)
			sprite = _add_prop(WOODLAND, feet + offset, Rect2(origin, WOODLAND_FRAME))
		else:
			sprite = _add_prop(TREES[species], feet + offset)
	sprite.flip_h = bool((variation >> 24) & 1)
	return sprite


func _add_prop(texture: Texture2D, feet: Vector2, region := Rect2()) -> Sprite2D:
	var sprite := Sprite2D.new()
	sprite.texture = texture
	sprite.centered = false
	sprite.region_enabled = region.has_area()
	sprite.region_rect = region
	var frame_size := region.size if region.has_area() else texture.get_size()
	sprite.offset = Vector2(-frame_size.x / 2.0, -frame_size.y)
	sprite.scale = Vector2.ONE * DETAIL_SCALE
	sprite.position = feet
	things.add_child(sprite)
	return sprite


func _draw_detail(texture: Texture2D, center: Vector2) -> void:
	var size := texture.get_size() * DETAIL_SCALE
	draw_texture_rect(texture, Rect2(center - size / 2.0, size), false)


func _draw_region(texture: Texture2D, area: Rect2, column: int, row: int, size := TILE) -> void:
	draw_texture_rect_region(texture, area, Rect2(column * size, row * size, size, size))


func _tile(cell: Vector2i) -> String:
	var tile := _sim.get_tile(cell.x, cell.y)
	# The start has no ground of its own: in a cellar it looks like the tile beside it.
	if tile == "@" and _sim.get_tile(cell.x - 1, cell.y) == ":":
		return ":"
	return tile


func _variation(cell: Vector2i) -> int:
	return hash(cell) & 3
