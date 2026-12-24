class_name GroundView
extends Node2D
## Grass, paths, dug soil and water of the farm, the town and the raid's arena, painted by ground.gdshader behind
## everything MapView draws. The shader rounds the borders: it reads a small picture of the map's terrain.

const SHADER := preload("res://shaders/ground.gdshader")
const OutdoorGround := preload("res://scripts/outdoor_ground.gd")
const TILE := MapView.TILE
const FRAME := MapView.TERRAIN_FRAME

var _size: Vector2i
var _terrain: PackedInt32Array  # per tile, the column of tiles.png
var _variation: PackedInt32Array
var _map: ImageTexture


func _init() -> void:
	show_behind_parent = true
	var paint := ShaderMaterial.new()
	paint.shader = SHADER
	material = paint


## terrain, shaded and variation: one entry per tile, row by row.
func show_map(size: Vector2i, terrain: PackedInt32Array, shaded: PackedByteArray, variation: PackedInt32Array,
		season: int, wet: bool) -> void:
	_size = size
	_terrain = terrain
	_variation = variation
	# r: path, g: water, b: in the shade of trees, a: how far from the bank.
	var image := Image.create(size.x, size.y, false, Image.FORMAT_RGBA8)
	for y in size.y:
		for x in size.x:
			var i := y * size.x + x
			image.set_pixel(x, y, Color(float(terrain[i] == 1), float(terrain[i] == 3), float(shaded[i]),
					_depth(Vector2i(x, y)) if terrain[i] == 3 else 0.0))
	if _map and Vector2i(_map.get_size()) == size:
		_map.update(image)
	else:
		_map = ImageTexture.create_from_image(image)
	var paint: ShaderMaterial = material
	paint.set_shader_parameter("terrain", _map)
	paint.set_shader_parameter("map_size", Vector2(size))
	paint.set_shader_parameter("grass_tint", _rgb(OutdoorGround.GRASS[season]))
	paint.set_shader_parameter("path_tint", _rgb(OutdoorGround.PATH))
	paint.set_shader_parameter("soil_tint", _rgb(OutdoorGround.SOIL))
	paint.set_shader_parameter("wet", 1.0 if wet else 0.0)
	queue_redraw()


static func _rgb(colour: Color) -> Vector3:
	return Vector3(colour.r, colour.g, colour.b)


## 0 at the bank, 1 three tiles out.
func _depth(cell: Vector2i) -> float:
	var far := 3.0
	for dy in range(-3, 4):
		for dx in range(-3, 4):
			var other := (cell + Vector2i(dx, dy)).clamp(Vector2i.ZERO, _size - Vector2i.ONE)
			if _terrain[other.y * _size.x + other.x] != 3:
				far = minf(far, Vector2(dx, dy).length() - 0.5)
	return far / 3.0


func _draw() -> void:
	for y in _size.y:
		for x in _size.x:
			var i := y * _size.x + x
			# Grass's picture for every tile; the red channel tells the shader where the dug soil is.
			draw_texture_rect_region(MapView.TILES, Rect2(x * TILE, y * TILE, TILE, TILE),
					Rect2(0, _variation[i] * FRAME, FRAME, FRAME), Color(float(_terrain[i] == 2), 0, 0))
