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
const CELLAR_WALLS := "Hbhw"  # with a brazier, shelf or roots in front of it
const CELLAR_COLUMNS := {":": 0, "P": 0, "o": 0, "e": 3}  # the wall: 1 from above, 2 its front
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
	"h": preload("res://art/shelf.png"),
	"w": preload("res://art/roots.png"),
	"o": preload("res://art/mushrooms.png"),
}
const COLUMNS := {
	".": 0, "X": 0, "C": 0, "B": 0, "T": 0, "r": 0, "f": 0,
	",": 1, "@": 1, "W": 1,
	"s": 2, "c": 2, "l": 2, "p": 2, "m": 2, "L": 2,
	"~": 3, "u": 3, "#": 4, "R": 5, "D": 6,
}
const CROPS := {"c": 0, "l": 1, "p": 2, "m": 3, "L": 4}
const GARDEN_FRAME := Vector2(32, 36)
const SHADOWS := {
	"T": Vector2(19, 5), "r": Vector2(12, 4), "C": Vector2(64, 7),
	"B": Vector2(47, 6), "W": Vector2(27, 8),
}
const SIDES := [Vector2i.UP, Vector2i.RIGHT, Vector2i.DOWN, Vector2i.LEFT]

var things := Node2D.new()

var _sim: WorldSim


func build(sim: WorldSim) -> void:
	_sim = sim
	things.y_sort_enabled = true
	add_child(things)
	var size := sim.get_map_size()
	for y in size.y:
		for x in size.x:
			var cell := Vector2i(x, y)
			var tile := _tile(cell)
			var feet := Vector2(x * TILE + TILE / 2.0, (y + 1) * TILE)
			if PROPS.has(tile):
				var sprite := _add_prop(PROPS[tile], feet)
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
			elif CROPS.has(tile):
				var region := Rect2(Vector2(CROPS[tile] * GARDEN_FRAME.x, 0), GARDEN_FRAME)
				_add_prop(GARDEN, feet, region)
	queue_redraw()


func _draw() -> void:
	if _sim == null:
		return
	var size := _sim.get_map_size()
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
	for y in size.y:
		for x in size.x:
			var tile := _tile(Vector2i(x, y))
			if SHADOWS.has(tile):
				var center := Vector2(x * TILE + 10, (y + 1) * TILE - 3)
				draw_set_transform(center, 0.0, SHADOWS[tile])
				draw_circle(Vector2.ZERO, 1.0, Color(0.13, 0.18, 0.14, 0.35))
	draw_set_transform(Vector2.ZERO)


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
