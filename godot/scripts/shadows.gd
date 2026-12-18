class_name Shadows
extends Node2D
## Everybody's shadow on the ground: their own picture in black, laid flat from their feet and slanted away from
## the light. By day the sun throws them; at night and in the cellar the fires and lamps near them (Lights).
## Each kind of shadow is painted into a CanvasGroup first and darkened once, so where two overlap the ground
## does not get darker twice. Over the ground, under everybody.

const SUN_ALPHA := 0.38
const LAMP_ALPHA := 0.45
const VIEW := Vector2(330, 220)  # half the screen plus room for off-screen casters, in simulation pixels
const SHORTEST := 0.02  # per pixel of height; shorter shadows are left out

var things: Node2D  ## MapView.things: the pictures that throw shadows
var lights: Lights
var floor_clip := Rect2()  ## House floor bounds in map coordinates, empty outdoors and in cellars.

var _sun := CanvasGroup.new()
var _lamps := CanvasGroup.new()
var _sun_canvas := Node2D.new()
var _lamp_canvas := Node2D.new()


func _ready() -> void:
	var layer: CanvasItem = self
	if floor_clip.has_area():
		var clip := Control.new()
		clip.position = floor_clip.position
		clip.size = floor_clip.size
		clip.clip_contents = true
		clip.mouse_filter = Control.MOUSE_FILTER_IGNORE
		add_child(clip)
		layer = clip
	for pair in [[_sun, _sun_canvas, SUN_ALPHA], [_lamps, _lamp_canvas, LAMP_ALPHA]]:
		var group: CanvasGroup = pair[0]
		group.self_modulate = Color(0, 0, 0, pair[2])
		group.position = -floor_clip.position
		layer.add_child(group)
		group.add_child(pair[1])
	_sun_canvas.draw.connect(_draw_shadows.bind(_sun_canvas, true))
	_lamp_canvas.draw.connect(_draw_shadows.bind(_lamp_canvas, false))


## Called once per physics step, after Lights.advance().
func advance() -> void:
	_sun.visible = lights.sun_strength > 0.0
	_sun.self_modulate.a = SUN_ALPHA * lights.sun_strength
	_sun_canvas.queue_redraw()
	_lamp_canvas.queue_redraw()


func _draw_shadows(canvas: Node2D, by_sun: bool) -> void:
	var centre := get_global_transform_with_canvas().affine_inverse() * get_viewport_rect().get_center()
	for thing in things.get_children():
		if not thing is Node2D or not thing.visible or thing.has_meta("flat"):
			continue
		var ground: Vector2 = thing.position
		if thing is EnemyView:
			ground = thing.ground_position
		if absf(ground.x - centre.x) > VIEW.x or absf(ground.y - centre.y) > VIEW.y:
			continue
		var away := lights.sun if by_sun else lights.shadow(ground, thing)
		if away.length_squared() < SHORTEST * SHORTEST:
			continue
		# Each point keeps its distance across, and its height above the feet becomes a length along `away`.
		var flat := Transform2D(0.0, ground) * Transform2D(Vector2.RIGHT, -away, Vector2.ZERO) * Transform2D(0.0, -ground)
		if thing is Sprite2D:
			_draw_sprite(canvas, thing, flat * thing.transform)
		for part in thing.get_children():
			if part is Sprite2D and part.visible:
				_draw_sprite(canvas, part, flat * thing.transform * part.transform)
	canvas.draw_set_transform_matrix(Transform2D.IDENTITY)


## Draws the picture the way Sprite2D draws it, but black.
static func _draw_sprite(canvas: Node2D, sprite: Sprite2D, where: Transform2D) -> void:
	if sprite.texture == null:
		return
	var size: Vector2
	var source: Rect2
	if sprite.region_enabled:
		source = sprite.region_rect
		size = source.size
	else:
		size = sprite.texture.get_size() / Vector2(sprite.hframes, sprite.vframes)
		source = Rect2(Vector2(sprite.frame_coords) * size, size)
	var corner := sprite.offset - (size / 2.0 if sprite.centered else Vector2.ZERO)
	var area := Rect2(corner.floor(), size)
	if sprite.flip_h:
		area.size.x = -area.size.x
	if sprite.flip_v:
		area.size.y = -area.size.y
	canvas.draw_set_transform_matrix(where)
	canvas.draw_texture_rect_region(sprite.texture, area, source, Color.BLACK)
