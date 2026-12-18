extends RefCounted
## Surface art for the first cellar. The map still supplies the fixtures and their positions.

const TILE := 16
const ATLAS_TILE := 32
const MORTAR := Color("292330")
const STONE_EDGE := Color("625668")

var _door := Vector2.ZERO
var _shelves: Array[Vector2] = []
var _braziers: Array[Vector2] = []
var _falloff := _make_falloff()
var _wall_shadow := GradientTexture2D.new()


func _init() -> void:
	_wall_shadow.gradient = Gradient.new()
	_wall_shadow.gradient.colors = [Color(1, 1, 1, 1), Color(1, 1, 1, 0)]
	_wall_shadow.width = 2
	_wall_shadow.height = 16
	_wall_shadow.fill_to = Vector2(0, 1)


func place(tile: String, sprite: Sprite2D) -> void:
	var feet := sprite.position
	match tile:
		"d", "k":  # the door, or the chest that stands in its place in a floor's last room
			_door = feet
			sprite.modulate = Color(0.96, 0.92, 0.95)
		"h":
			sprite.position.y += 1.5
			_shelves.append(sprite.position)
			sprite.modulate = Color(0.88, 0.85, 0.88)
		"b":
			_braziers.append(feet)
			sprite.set_meta("contact_size", Vector2.ZERO)  # the wall mount has its own shadow


func draw(canvas: CanvasItem, atlas: Texture2D, size: Vector2i) -> void:
	var wall_foot := _door.y
	var top := wall_foot - 2.5 * TILE
	var inside_width := (size.x - 2) * TILE
	canvas.draw_texture_rect(_wall_shadow, Rect2(TILE, wall_foot - 0.5, inside_width, 8),
		false, Color("17131e", 0.59))
	var inside_bottom := (size.y - 1) * TILE
	var inside_height := inside_bottom - top
	for wall: Vector2 in [Vector2(TILE, top), Vector2((size.x - 1) * TILE, top)]:
		var left := wall.x == TILE
		canvas.draw_set_transform(wall, -PI / 2 if left else PI / 2)
		canvas.draw_texture_rect(_wall_shadow, Rect2(-inside_height if left else 0.0, 0, inside_height, 9),
			false, Color("17131e", 0.45))
	canvas.draw_set_transform(Vector2(TILE, inside_bottom), 0.0, Vector2(1, -1))
	canvas.draw_texture_rect(_wall_shadow, Rect2(0, 0, inside_width, 7), false, Color("17131e", 0.45))
	canvas.draw_set_transform(Vector2.ZERO)

	for feet in _shelves:
		_draw_shelf(canvas, feet)
	for feet in _braziers:
		_draw_brazier(canvas, atlas, feet)
	_draw_door(canvas, atlas)


## Build a tall front face from the atlas's cap and brick courses.
static func draw_wall_segment(canvas: CanvasItem, atlas: Texture2D, x: int, wall_foot: float) -> void:
	var top := wall_foot - 2.5 * TILE
	var variation := (x * 3 + x / 5) & 3
	var source := Vector2(2 * ATLAS_TILE, variation * ATLAS_TILE)
	canvas.draw_texture_rect_region(atlas, Rect2(x * TILE, top, TILE, 5),
		Rect2(source, Vector2(ATLAS_TILE, 10)), Color(0.90, 0.87, 0.94))
	for course in 3:
		var row := (variation + course * 3) & 3
		var shade := 1.0 - course * 0.06
		canvas.draw_texture_rect_region(atlas, Rect2(x * TILE, top + 5 + course * 11.5, TILE, 11.5),
			Rect2(2 * ATLAS_TILE, row * ATLAS_TILE + 5, ATLAS_TILE, 23), Color(shade, shade, shade))


func _draw_shelf(canvas: CanvasItem, feet: Vector2) -> void:
	_shadow(canvas, feet + Vector2(2, -17), Vector2(47, 49), 0.72)
	_shadow(canvas, feet + Vector2(-14, -0.5), Vector2(16, 5), 0.80)
	_shadow(canvas, feet + Vector2(15, -0.5), Vector2(16, 5), 0.80)
	# Iron straps continue from the uprights into the brickwork.
	for x in [-21, 17]:
		var anchor := feet + Vector2(x, -24)
		canvas.draw_rect(Rect2(anchor, Vector2(4, 7)), MORTAR)
		canvas.draw_rect(Rect2(anchor + Vector2(0.5, 0.5), Vector2(3, 5)), Color("49434e"))
		canvas.draw_rect(Rect2(anchor + Vector2(1.5, 1.5), Vector2(1, 1)), Color("887768"))


func _draw_brazier(canvas: CanvasItem, atlas: Texture2D, feet: Vector2) -> void:
	_shadow(canvas, feet + Vector2(1, -25), Vector2(25, 41), 0.82)
	_shadow(canvas, feet, Vector2(27, 8), 0.77)
	canvas.draw_set_transform(feet)
	_draw_stone(canvas, atlas, PackedVector2Array([
		Vector2(-7, -0.5), Vector2(-4, -2), Vector2(6, -2), Vector2(8, 0.5),
		Vector2(6, 2.5), Vector2(-5, 2.5),
	]), Vector2(-7, -2), Vector2(1, 82), Color(0.88, 0.82, 0.78))
	canvas.draw_rect(Rect2(-4, 2, 2, 0.5), MORTAR)
	canvas.draw_rect(Rect2(7, 3, 1, 0.5), MORTAR)
	canvas.draw_set_transform(Vector2.ZERO)


func _draw_door(canvas: CanvasItem, atlas: Texture2D) -> void:
	_shadow(canvas, _door + Vector2(0, -16), Vector2(51, 42), 0.85)
	canvas.draw_set_transform(_door)
	# The arch recess and sill remain fixed when the door sprite switches frames.
	canvas.draw_colored_polygon(PackedVector2Array([
		Vector2(-17, 0), Vector2(-17, -19), Vector2(-15, -25), Vector2(-10, -30),
		Vector2(-5, -32), Vector2(6, -32), Vector2(12, -29), Vector2(16, -24),
		Vector2(18, -17), Vector2(18, 0),
	]), MORTAR)
	canvas.draw_colored_polygon(PackedVector2Array([
		Vector2(-16, -1), Vector2(16, -1), Vector2(20, 3), Vector2(17, 5),
		Vector2(-16, 5), Vector2(-20, 3),
	]), MORTAR)
	_draw_stone(canvas, atlas, PackedVector2Array([
		Vector2(-16, -1), Vector2(-5, 0), Vector2(-7, 3), Vector2(-18, 3.5),
	]), Vector2(-18, -1), Vector2(2, 14), Color(1.13, 1.08, 1.05))
	_draw_stone(canvas, atlas, PackedVector2Array([
		Vector2(-4, -1), Vector2(6, -1), Vector2(7.5, 3.5), Vector2(-6, 3),
	]), Vector2(-6, -1), Vector2(3, 46), Color(1.23, 1.18, 1.15))
	_draw_stone(canvas, atlas, PackedVector2Array([
		Vector2(7, -1), Vector2(16, 0), Vector2(18, 3), Vector2(8.5, 3.5),
	]), Vector2(7, -1), Vector2(4, 78), Color(1.14, 1.08, 1.04))
	canvas.draw_line(Vector2(-16, 3.5), Vector2(-8, 3), STONE_EDGE)
	canvas.draw_set_transform(Vector2.ZERO)


static func draw_post_base(canvas: CanvasItem, atlas: Texture2D, feet: Vector2) -> void:
	canvas.draw_texture_rect(Lights.texture(), Rect2(feet + Vector2(-13, -5), Vector2(28, 12)),
		false, Color("16121d", 0.85))
	canvas.draw_set_transform(feet)
	canvas.draw_colored_polygon(PackedVector2Array([
		Vector2(-8, 0), Vector2(-6, -3), Vector2(1, -3.5), Vector2(7, -2.5),
		Vector2(8, 1), Vector2(5, 3.5), Vector2(-4, 3.5),
	]), MORTAR)
	_draw_stone(canvas, atlas, PackedVector2Array([
		Vector2(-7, -0.5), Vector2(-5, -2.5), Vector2(1, -3), Vector2(6, -2),
		Vector2(7, 1), Vector2(4, 2.5), Vector2(-4, 3),
	]), Vector2(-7, -3), Vector2(3, 16), Color(1.15, 1.12, 1.14))
	canvas.draw_line(Vector2(-6, 0.5), Vector2(-4, 2.5), STONE_EDGE)
	canvas.draw_line(Vector2(4, -1.5), Vector2(6, 1.5), MORTAR)
	canvas.draw_line(Vector2(-7.5, 1), Vector2(-10, 2), MORTAR)
	canvas.draw_rect(Rect2(-2, -1, 5, 1.5), MORTAR)
	canvas.draw_set_transform(Vector2.ZERO)


func _shadow(canvas: CanvasItem, center: Vector2, size: Vector2, opacity: float) -> void:
	canvas.draw_texture_rect(_falloff, Rect2(center - size / 2, size), false, Color("16121d", opacity))


## Cut the sill and socket surfaces from the room's own paving, at its original pixel scale.
static func _draw_stone(canvas: CanvasItem, atlas: Texture2D, edge: PackedVector2Array,
		origin: Vector2, source: Vector2, tint: Color) -> void:
	var uv := PackedVector2Array()
	for point in edge:
		uv.append((source + (point - origin) * 2) / atlas.get_size())
	canvas.draw_polygon(edge, PackedColorArray([tint]), uv, atlas)


static func _make_falloff() -> GradientTexture2D:
	var falloff := GradientTexture2D.new()
	falloff.gradient = Gradient.new()
	falloff.gradient.offsets = [0.0, 0.20, 0.55, 1.0]
	falloff.gradient.colors = [Color.WHITE, Color(1, 1, 1, 0.82), Color(1, 1, 1, 0.25), Color(1, 1, 1, 0)]
	falloff.fill = GradientTexture2D.FILL_RADIAL
	falloff.fill_from = Vector2(0.5, 0.5)
	falloff.fill_to = Vector2(1.0, 0.5)
	return falloff
