class_name FieldView
extends Node2D
## The field: wet soil and the marked plot on the ground, the plants as sprites among the things.

const TILE := MapView.TILE
const CROPS := preload("res://art/crops.png")
const FRAME := Vector2(32, 36)
const NOWHERE := Vector2i(-1, -1)
const CROP_LEAN := 0.04  # in the wind (NatureView.sway)

static var _damp_soil: ImageTexture

var target := NOWHERE
var _available := false

var _things: Node2D
var _plants := {}  # tile -> Sprite2D
var _wet: Array[Vector2i] = []


func _init(things: Node2D) -> void:
	_things = things
	if not _damp_soil:
		_damp_soil = _make_damp_soil()


func show_target(tile: Vector2i, available: bool) -> void:
	if tile != target or available != _available:
		target = tile
		_available = available
		queue_redraw()


## Tint the existing furrows with a patch that feathers out before the tile boundary.
static func _make_damp_soil() -> ImageTexture:
	var size := MapView.TERRAIN_FRAME
	var image := Image.create_empty(size, size, false, Image.FORMAT_RGBA8)
	for y in size:
		for x in size:
			var uv := (Vector2(x, y) + Vector2(0.5, 0.5)) / float(size) * 2.0 - Vector2.ONE
			var edge := uv.length() + 0.06 * sin(uv.x * 11.0 + uv.y * 7.0) + 0.04 * cos(uv.y * 15.0)
			var alpha := 0.34 * (1.0 - smoothstep(0.38, 0.89, edge))
			image.set_pixel(x, y, Color(0.24, 0.14, 0.09, alpha))
	return ImageTexture.create_from_image(image)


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
	sprite.material = NatureView.sway(CROP_LEAN)
	_things.add_child(sprite)
	return sprite


func _draw() -> void:
	for tile in _wet:
		var area := Rect2(Vector2(tile) * TILE, Vector2.ONE * TILE)
		draw_texture_rect(_damp_soil, area, false)
	if target != NOWHERE:
		var center := (Vector2(target) + Vector2(0.5, 0.5)) * TILE
		var ink := Color("ffe6ad") if _available else Color(0.92, 0.84, 0.69, 0.5)
		for direction in [Vector2(-1, -1), Vector2(1, -1), Vector2(-1, 1), Vector2(1, 1)]:
			var corner: Vector2 = center + direction * (TILE / 2.0 - 1.0)
			var bracket := PackedVector2Array([corner - Vector2(direction.x * 4.0, 0), corner,
					corner - Vector2(0, direction.y * 4.0)])
			draw_polyline(bracket, Color(0.22, 0.12, 0.07, 0.75), 2.0)
			draw_polyline(bracket, ink, 1.0)
