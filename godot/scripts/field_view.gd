class_name FieldView
extends Node2D
## The field: wet soil and the marked plot on the ground, the plants as sprites among the things.

const TILE := MapView.TILE
const CROPS := preload("res://art/crops.png")
const GARDEN := preload("res://art/garden.png")
const FRAME := Vector2(32, 36)
const WET_COLUMN := 3
const NOWHERE := Vector2i(-1, -1)

var target := NOWHERE:  ## where the tool would work
	set(value):
		if value != target:
			target = value
			queue_redraw()

var _things: Node2D
var _plants := {}  # tile -> Sprite2D
var _wet: Array[Vector2i] = []


func _init(things: Node2D) -> void:
	_things = things


func show_plots(plots: PackedInt32Array) -> void:
	_wet.clear()
	for i in range(0, plots.size(), FarmSim.PLOT_STRIDE):
		var tile := Vector2i(plots[i], plots[i + 1])
		var crop := plots[i + 2]
		if plots[i + 4]:
			_wet.append(tile)
		if crop < 0:
			if _plants.has(tile):
				_plants[tile].queue_free()
				_plants.erase(tile)
			continue
		if not _plants.has(tile):
			_plants[tile] = _add_plant(tile)
		_plants[tile].region_rect = Rect2(Vector2(plots[i + 3], crop) * FRAME, FRAME)
	queue_redraw()


func _add_plant(tile: Vector2i) -> Sprite2D:
	var sprite := Sprite2D.new()
	sprite.texture = CROPS
	sprite.region_enabled = true
	sprite.centered = false
	sprite.offset = Vector2(-FRAME.x / 2.0, -FRAME.y)
	sprite.scale = Vector2.ONE * MapView.DETAIL_SCALE
	sprite.position = Vector2(tile.x + 0.5, tile.y + 1) * TILE
	_things.add_child(sprite)
	return sprite


func _draw() -> void:
	for tile in _wet:
		var area := Rect2(Vector2(tile) * TILE, Vector2.ONE * TILE)
		draw_rect(area, Color(0.16, 0.08, 0.12, 0.4))
		draw_texture_rect_region(GARDEN, Rect2(area.position - Vector2(0, 2), FRAME * MapView.DETAIL_SCALE),
				Rect2(Vector2(WET_COLUMN * FRAME.x, 0), FRAME), Color(1, 1, 1, 0.55))
	if target != NOWHERE:
		draw_rect(Rect2(Vector2(target) * TILE, Vector2.ONE * TILE).grow(-0.5), Color(1.0, 0.95, 0.7, 0.8), false, 1.0)
