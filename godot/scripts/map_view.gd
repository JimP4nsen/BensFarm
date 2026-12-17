class_name MapView
extends Node2D
## Draws the core's map: flat tiles, and on top the things that stand on it, sorted by their feet.

const TILE := 16
const TILES := preload("res://art/tiles.png")
const TREE := preload("res://art/tree.png")
## Tile character (core/tile_map.h) -> column in tiles.png.
const COLUMNS := {".": 0, ",": 1, "s": 2, "~": 3, "r": 4, "f": 5, "#": 6, "R": 7, "D": 8, "T": 0, "@": 1}

var things := Node2D.new()  ## trees, the player, later people and monsters

var _sim: WorldSim


func build(sim: WorldSim) -> void:
	_sim = sim
	things.y_sort_enabled = true
	add_child(things)
	var size := sim.get_map_size()
	for y in size.y:
		for x in size.x:
			if sim.get_tile(x, y) == "T":
				var tree := Sprite2D.new()
				tree.texture = TREE
				tree.centered = false
				tree.offset = Vector2(-TREE.get_width() / 2.0, -TREE.get_height())
				tree.position = Vector2((x + 0.5) * TILE, (y + 1) * TILE)
				things.add_child(tree)


func _draw() -> void:
	var size := _sim.get_map_size()
	for y in size.y:
		for x in size.x:
			var column: int = COLUMNS[_sim.get_tile(x, y)]
			draw_texture_rect_region(TILES, Rect2(x * TILE, y * TILE, TILE, TILE),
					Rect2(column * TILE, 0, TILE, TILE))
