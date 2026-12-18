class_name MapView
extends Node2D
## Ground and terrain edges draw below the player. Props sort by their ground contact.

const TILE := 16
const TILES := preload("res://art/tiles.png")
const EDGES := preload("res://art/edges.png")
const FENCE := preload("res://art/fence.png")
const GARDEN := preload("res://art/garden.png")
const MEADOW := preload("res://art/meadow.png")
const PONDLIFE := preload("res://art/pondlife.png")
const DUCK := preload("res://art/duck.png")
const REEDS := preload("res://art/reeds.png")
const CELLAR := preload("res://art/cellar.png")
const CellarFixtures := preload("res://scripts/cellar_fixtures.gd")
const CELLAR_WALLS := "Hbhwdknixg"  # the letters after H: something stands or hangs in front of it
const CELLAR_COLUMNS := {":": 0, "P": 0, "o": 0, "U": 0, "Y": 0, "q": 0, "v": 0, "z": 0, "O": 0, "e": 3, "&": 0, "*": 0}  # the wall: 1 from above, 2 its front
const HOUSE := preload("res://art/house.png")
const HOUSE_WALLS := "jZa"  # drawn like the cellar's; everything else in there is floor
const WINDOW := preload("res://art/window.png")
const DETAIL_SCALE := 0.5
const TERRAIN_FRAME := 32
const PROPS := {
	"T": preload("res://art/tree.png"),
	"r": preload("res://art/rock.png"),
	"C": preload("res://art/cottage.png"),
	"B": preload("res://art/barn.png"),
	"W": preload("res://art/well.png"),
	"P": preload("res://art/post.png"),
	"b": preload("res://art/brazier.png"),
	"*": preload("res://art/brazier.png"),  # the same, standing on the floor
	"h": preload("res://art/shelf.png"),
	"w": preload("res://art/roots.png"),
	"o": preload("res://art/mushrooms.png"),
	"U": preload("res://art/rope.png"),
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
	".": 0, "X": 0, "C": 0, "B": 0, "T": 0, "r": 0, "f": 0, "I": 0, "M": 0, "G": 0, "N": 0, "y": 0, "t": 0,
	",": 1, "@": 1, "W": 1, "S": 1, "A": 1, "E": 1, "1": 1, "2": 1, "3": 1, "4": 1,
	"5": 1, "6": 1, "7": 1, "8": 1, "9": 1,
	"s": 2, "c": 2, "l": 2, "p": 2, "m": 2, "L": 2,
	"~": 3, "u": 3, "#": 4, "R": 5, "D": 6,
}
const LUNCH_COLUMN := 4  # of garden.png
const GARDEN_FRAME := Vector2(32, 36)
const SHADOWS := {
	"T": Vector2(19, 5), "r": Vector2(12, 4), "C": Vector2(64, 7),
	"B": Vector2(47, 6), "W": Vector2(27, 8), "S": Vector2(27, 5), "A": Vector2(12, 4),
	"Y": Vector2(10, 4), "I": Vector2(64, 7), "M": Vector2(47, 6), "G": Vector2(64, 7), "N": Vector2(15, 4),
	"y": Vector2(9, 3), "t": Vector2(7, 3), "1": Vector2(12, 4), "2": Vector2(12, 4), "3": Vector2(12, 4),
	"4": Vector2(11, 4), "*": Vector2(10, 4),
}
const SIDES := [Vector2i.UP, Vector2i.RIGHT, Vector2i.DOWN, Vector2i.LEFT]

var things := Node2D.new()
var props := {}  ## cell -> Sprite2D of what stands there, for Lights

var _sim: WorldSim
var _cellar_fixtures: CellarFixtures
var _opening: Array[Sprite2D] = []
var _well: Sprite2D
var _lunch: Sprite2D
var _people := {}  # tile -> Sprite2D
var _walkers := {} # tile -> Sprite2D
var _indoors := false
var _marks := {}   # tile -> Mark, over a person's head
var _steps := 0


func build(sim: WorldSim, integrate_cellar_fixtures: bool) -> void:
	_sim = sim
	if integrate_cellar_fixtures:
		_cellar_fixtures = CellarFixtures.new()
	things.y_sort_enabled = true
	add_child(things)
	_indoors = sim.find_tile("j").x >= 0
	var size := sim.get_map_size()
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			var feet := Vector2(x * TILE + TILE / 2.0, (y + 1) * TILE)
			if tile == "V":
				feet.x -= TILE / 2.0  # two tiles wide
			elif tile == "a":
				if _tile(cell + Vector2i.LEFT) == "a":
					continue
				feet.x += TILE / 2.0
			if PROPS.has(tile):
				var sprite := _add_prop(PROPS[tile], feet)
				props[cell] = sprite
				if tile in CELLAR_WALLS or tile in HOUSE_WALLS:
					sprite.set_meta("flat", true)  # it hangs in the wall: no shadow on the floor
				if _cellar_fixtures:
					_cellar_fixtures.place(tile, sprite)
				if tile == "W":
					_well = sprite
				if tile == "T":
					sprite.flip_h = (x + y) % 2 == 0
					if _variation(cell) == 1:
						sprite.modulate = Color(0.86, 0.94, 0.93)
			elif tile == "f":
				var connections := 0
				for side in SIDES.size():
					if _tile(cell + SIDES[side]) == "f":
						connections |= 1 << side
				var region := Rect2(connections * TERRAIN_FRAME, 0, TERRAIN_FRAME, FENCE.get_height())
				_add_prop(FENCE, feet, region)
			elif OPENING.has(tile):
				var frame: Vector2 = OPENING[tile].get_size() / Vector2(2, 1)
				var sprite := _add_prop(OPENING[tile], feet, Rect2(Vector2.ZERO, frame))
				_opening.append(sprite)
				sprite.set_meta("flat", true)  # in the wall
				if _cellar_fixtures:
					_cellar_fixtures.place(tile, sprite)
			elif tile == "L":
				var region := Rect2(Vector2(LUNCH_COLUMN * GARDEN_FRAME.x, 0), GARDEN_FRAME)
				_lunch = _add_prop(GARDEN, feet, region)
			elif PEOPLE.has(tile):
				var frame: Vector2 = PEOPLE[tile].get_size() / Vector2(2, 1)
				_people[tile] = _add_prop(PEOPLE[tile], feet - BACK, Rect2(Vector2.ZERO, frame))
				_marks[tile] = _add_mark(feet - BACK - Vector2(0, frame.y * DETAIL_SCALE))
			elif WALKERS.has(tile):
				var frame: Vector2 = WALKERS[tile].get_size() / Vector2(4, 1 if tile == CAT else 4)
				_walkers[tile] = _add_prop(WALKERS[tile], feet, Rect2(Vector2.ZERO, frame))
				_marks[tile] = _add_mark(feet - Vector2(0, frame.y * DETAIL_SCALE))
	queue_redraw()


## Opens the door and the chest of a cellar room.
func open_up() -> void:
	for sprite in _opening:
		sprite.region_rect.position.x = sprite.region_rect.size.x


func show_well(repaired: bool) -> void:
	if _well:
		_well.texture = PROPS["W"] if repaired else WELL_BROKEN


func show_lunch(at_home: bool) -> void:
	if _lunch:
		_lunch.visible = at_home


## Once per physics step. They breathe, and look at Ben when he is close.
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
		_marks[tile].position = sprite.position - Vector2(0, sprite.region_rect.size.y * DETAIL_SCALE + 3 + bob)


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


func _draw() -> void:
	if _sim == null:
		return
	var size := _sim.get_map_size()
	if _indoors:
		_draw_house(size)
		return
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			if tile in CELLAR_WALLS or CELLAR_COLUMNS.has(tile):
				var front := tile in CELLAR_WALLS and y + 1 < size.y and _tile(cell + Vector2i.DOWN) not in CELLAR_WALLS
				var column: int = CELLAR_COLUMNS.get(tile, 2 if front else 1)
				_draw_region(CELLAR, Rect2(x * TILE, y * TILE, TILE, TILE), column, _variation(cell), TERRAIN_FRAME)
				continue
			var terrain: int = COLUMNS[tile]
			var area := Rect2(x * TILE, y * TILE, TILE, TILE)
			var variation := _variation(cell)
			_draw_region(TILES, area, terrain, variation, TERRAIN_FRAME)
			if terrain == 1 or terrain == 3:
				_draw_edges(cell, area, terrain)
			if tile == "." and (x * 19 + y * 7) % 23 < 2:
				_draw_detail(MEADOW, area.get_center())
			elif terrain == 3:
				_draw_pondlife(cell, tile, area, variation)
	if _cellar_fixtures:
		_cellar_fixtures.draw(self, CELLAR, size)
	for y in size.y:
		for x in size.x:
			var tile := _tile(Vector2i(x, y))
			if FLOOR_DETAILS.has(tile):  # larger than their tile, so only once all the ground is there
				draw_set_transform(Vector2.ZERO)
				_draw_detail(FLOOR_DETAILS[tile], Vector2(x + 0.5, y + 0.5) * TILE)
			if SHADOWS.has(tile):
				var center := Vector2(x * TILE + 10, (y + 1) * TILE - 3)
				draw_set_transform(center, 0.0, SHADOWS[tile])
				draw_circle(Vector2.ZERO, 1.0, Color(0.13, 0.18, 0.14, 0.35))
	draw_set_transform(Vector2.ZERO)


func _draw_house(size: Vector2i) -> void:
	var windows: Array[Vector2i] = []
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			var column := 3 if tile == "E" else 0
			if tile in HOUSE_WALLS:
				column = 2 if y + 1 < size.y and _tile(cell + Vector2i.DOWN) not in HOUSE_WALLS + "E" else 1
			_draw_region(HOUSE, Rect2(x * TILE, y * TILE, TILE, TILE), column, _variation(cell), TERRAIN_FRAME)
			if tile == "Z":
				windows.append(cell)
	for cell in windows:
		_draw_detail(WINDOW, (Vector2(cell) + Vector2(0.5, 0.4)) * TILE)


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
