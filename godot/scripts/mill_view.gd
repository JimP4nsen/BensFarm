class_name MillView
extends Node2D
## The Drowned Mill. Under everybody: the race and the furrows the grindstone leaves, with their water running, the
## band where the stone will roll, and its chain. Among everybody (in the map's things, sorted by their feet): the
## Miller, his grindstone and the frames of the mill. Over everybody: the beams across the race.
const MILLER := preload("res://art/miller_detailed.png")
const STONE := preload("res://art/millstone.png")
const Scenery := preload("res://scripts/dungeon_scenery.gd")
const ROPE_EYE := preload("res://art/mill_beam.png")
const RACE := preload("res://art/race.png")
const CURRENT := preload("res://shaders/mill_race.gdshader")
const FURROW := preload("res://art/mill_furrow.png")
const FLASH := preload("res://shaders/flash.gdshader")
const ART_SCALE := 0.5
const TILE_ART := 32.0
enum Pose { IDLE, HEAVE, BRACE, SWAT, HURT, BREATHE, REAR }

const FOAM := Color("a9d3da")
const IRON := Color("4a4c52")
const IRON_LIGHT := Color("8a8d94")
const SILT := Color("4c4143")
const SOAKED := Color("99b8c5")
const OPEN := Color("ffe39a")  ## he strains at the chain: strike now
const STONE_RADIUS := 12.0
const STONE_AHEAD := 20.0  # below his feet, where the stone rests (kStoneAhead)
const FURROW_HALF := 10.0  # kFurrowWidth

var sim: WorldSim

var _steps := 0
var _miller: Piece
var _miller_sprite: Sprite2D
var _miller_cues: Piece
var _miller_material := ShaderMaterial.new()
var _stone: Piece
var _beams: Piece
var _current := ShaderMaterial.new()
var _water: Array[Vector4i] = []  # x, y, flow sign, bank variant
var _beam_spans: Array[Vector3i] = []  # column, first row, last row
var _miller_data := []   # this step's numbers of the Miller and his stone, from WorldSim.get_enemies
var _stone_data := []
var _flash := 0          # steps of white after a blow landed on him
var _health := 1.0       # his share of it in the step before


## Something that stands among the things and is drawn by a callable.
class Piece extends Node2D:
	var paint: Callable

	func _draw() -> void:
		paint.call(self)


func build(things: Node2D) -> void:
	texture_repeat = CanvasItem.TEXTURE_REPEAT_ENABLED  # the furrow texture scrolls along the stone's route
	var size := sim.get_map_size()
	for y in size.y:
		for x in size.x:
			var tile := sim.get_tile(x, y)
			if tile in ["<", ">", "\""]:
				var cell := Vector2i(x, y)
				var flow := -1 if sim.get_current(Vector2(cell * MapView.TILE) + Vector2(8, 9)).x < 0.0 else 1
				var banks := int(not _is_water(cell + Vector2i.UP)) + 2 * int(not _is_water(cell + Vector2i.DOWN))
				_water.append(Vector4i(x, y, flow, banks))
				if tile == "\"" and sim.get_tile(x, y - 1) != "\"":
					var bottom := y
					while sim.get_tile(x, bottom + 1) == "\"":
						bottom += 1
					_beam_spans.append(Vector3i(x, y, bottom))
			elif tile == "|":
				var frame := _sprite(Scenery.ART)
				frame.region_enabled = true
				frame.region_rect = Scenery.FRAME
				frame.offset = Scenery.FRAME.size * Vector2(-0.5, -1.0)
				frame.position = Vector2(x * MapView.TILE + MapView.TILE / 2.0, (y + 1) * MapView.TILE)
				things.add_child(frame)
	# The race goes below GroundFx so neither a shadow nor a warning disappears in the water.
	var race := _piece(get_parent(), _draw_race)
	_current.shader = CURRENT
	race.material = _current
	get_parent().move_child(race, 0)
	_miller = _piece(things, _draw_miller_shadow)
	_miller_sprite = _sprite(MILLER, Pose.size())
	_miller_material.shader = FLASH
	_miller_sprite.material = _miller_material
	_miller.add_child(_miller_sprite)
	_miller_cues = _piece(_miller, _draw_miller_cues)
	_stone = _piece(things, _draw_stone)
	_beams = _piece(get_parent(), _draw_beams)
	_beams.z_index = 5  # over everybody
	advance()


func _sprite(texture: Texture2D, frames: int = 1) -> Sprite2D:
	var sprite := Sprite2D.new()
	sprite.texture = texture
	sprite.hframes = frames
	sprite.centered = false
	sprite.offset = Vector2(-texture.get_width() / (2.0 * frames), -texture.get_height())
	sprite.scale = Vector2.ONE * ART_SCALE
	return sprite


func _piece(parent: Node, paint: Callable) -> Piece:
	var piece := Piece.new()
	piece.paint = paint
	parent.add_child(piece)
	return piece


## Called once per physics step.
func advance() -> void:
	_steps += 1
	_current.set_shader_parameter("travel", floorf(_steps * 1.6))  # 48 simulation pixels/s at twice the resolution
	_flash = maxi(0, _flash - 1)
	_miller_data = []
	_stone_data = []
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var kind := int(enemies[i + 1])
		if kind == WorldSim.ENEMY_MILLER:
			_miller_data = Array(enemies.slice(i, i + WorldSim.ENEMY_STRIDE))
		elif kind == WorldSim.ENEMY_STONE:
			_stone_data = Array(enemies.slice(i, i + WorldSim.ENEMY_STRIDE))
	_miller.visible = not _miller_data.is_empty()
	_stone.visible = not _stone_data.is_empty()
	if _miller.visible:
		_miller.position = Vector2(_miller_data[2], _miller_data[3])
		if _miller_data[7] < _health:
			_flash = 10
		_health = _miller_data[7]
		_show_miller()
	if _stone.visible:
		_stone.position = Vector2(_stone_data[2], _stone_data[3])
	_miller_cues.queue_redraw()
	_stone.queue_redraw()
	queue_redraw()


func _draw_race(race: Piece) -> void:
	for cell in _water:
		var area := Rect2(Vector2(cell.x, cell.y) * MapView.TILE, Vector2.ONE * MapView.TILE)
		var source := Rect2(0, cell.w * TILE_ART, TILE_ART, TILE_ART)
		# The shader uses the red channel for the current's direction, including under a beam.
		race.draw_texture_rect_region(RACE, area, source, Color.WHITE if cell.z > 0 else Color.BLACK)


func _draw() -> void:
	if sim == null:
		return
	_draw_furrows()
	_draw_beam_shadows()
	_draw_stone_lane()
	_draw_chain()
	if sim.is_player_wet():
		var feet := sim.get_player_position()
		var ripple := fmod(_steps * 0.4, 8.0)
		draw_arc(feet, 5.0 + ripple, 0.0, TAU, 18, Color(FOAM, 0.5 * (1.0 - ripple / 8.0)), 1.0)
		draw_arc(feet, 6.0, 0.0, TAU, 18, Color(FOAM, 0.35), 1.0)


func _is_water(cell: Vector2i) -> bool:
	return sim.get_tile(cell.x, cell.y) in ["<", ">", "\""]


func _draw_furrows() -> void:
	var furrows := sim.get_furrows()
	for i in range(0, furrows.size(), 5):
		var from := Vector2(furrows[i], furrows[i + 1])
		var to := Vector2(furrows[i + 2], furrows[i + 3])
		if from.distance_to(to) < 1.0:
			continue
		var left: float = furrows[i + 4]
		var fade := clampf(left * 5.0, 0.0, 1.0)  # it drains in its last fifth
		var dir := from.direction_to(to)
		var half := dir.orthogonal() * FURROW_HALF
		var groove := PackedVector2Array([from + half * 1.2, to + half * 1.2, to - half * 1.2, from - half * 1.2])
		draw_colored_polygon(groove, Color(SILT, 0.55))
		var water := PackedVector2Array([from + half, to + half, to - half, from - half])
		var end := from.distance_to(to) / MapView.TILE
		var shift := fposmod(-_steps * 0.9 / MapView.TILE, 1.0)  # kFurrowSpeed: 54 pixels a second
		var uv := PackedVector2Array([Vector2(shift, 0), Vector2(end + shift, 0),
			Vector2(end + shift, 1), Vector2(shift, 1)])
		draw_polygon(water, PackedColorArray([Color(1.0, 1.0, 1.0, 0.88 * fade)]), uv, FURROW)


func _draw_beam_shadows() -> void:
	for span in _beam_spans:
		var shadow := Vector2(span.x * MapView.TILE + 5, span.y * MapView.TILE)
		draw_rect(Rect2(shadow, Vector2(11, (span.z - span.y + 1) * MapView.TILE)), Color(0, 0, 0, 0.25))


## Where the stone will roll: the band follows Ben while the Miller aims, and turns bright once it no longer does.
## Where a frame will stop it, the end is marked.
func _draw_stone_lane() -> void:
	if _stone_data.is_empty() or _miller_data.is_empty() or int(_stone_data[4]) != WorldSim.ENEMY_WINDUP:
		return
	var rest := Vector2(_stone_data[12], _stone_data[13]) + Vector2(0, STONE_AHEAD)
	var end := Vector2(_stone_data[14], _stone_data[15])
	if rest.distance_to(end) < 2.0:
		return
	var progress: float = _stone_data[8]
	var locked: bool = _stone_data[11] == 1.0
	var half := rest.direction_to(end).orthogonal() * STONE_RADIUS
	var colour := Color(GroundFx.LOCKED, 0.42) if locked else Color(GroundFx.WARN, 0.15 + 0.22 * progress)
	GroundFx.draw_lane(self, rest, end, half, colour)
	GroundFx.draw_flow(self, rest, end, half, Color(GroundFx.LOCKED if locked else GroundFx.WARN, 0.7),
			1.6 if locked else 0.7)
	if _stone_data[10] == 1.0:  # a frame will jam it
		var pulse := 0.5 + 0.5 * sin(_steps * 0.3)
		draw_arc(end, STONE_RADIUS + 2.0 + pulse * 2.0, 0.0, TAU, 24, Color(OPEN, 0.5 + 0.4 * pulse), 1.5)


func _draw_chain() -> void:
	if _stone_data.is_empty() or _miller_data.is_empty():
		return
	var hand := Vector2(_miller_data[2], _miller_data[3]) + Vector2(0, -4)
	var stone := Vector2(_stone_data[2], _stone_data[3])
	var length := hand.distance_to(stone)
	if length < 4.0:
		return
	var dir := hand.direction_to(stone)
	var taut := int(_stone_data[4]) in [WorldSim.ENEMY_PINNED, WorldSim.ENEMY_SWEEP]
	var d := 2.0
	var k := 0
	while d < length - STONE_RADIUS + 2.0:
		var sag := 0.0 if taut else sin(d / length * PI) * minf(6.0, length * 0.05)
		var at := hand + dir * d + Vector2(0, sag)
		var link := dir * 2.0 if k % 2 == 0 else dir.orthogonal() * 1.5
		draw_line(at - link, at + link, IRON, 2.0)
		draw_line(at - link * 0.5, at + link * 0.5, IRON_LIGHT, 1.0)
		d += 3.0
		k += 1


# --- Among everybody ---------------------------------------------------------------------

func _draw_stone(piece: Piece) -> void:
	if _stone_data.is_empty():
		return
	var state := int(_stone_data[4])
	var direction: float = _stone_data[5]
	var turn: float = _stone_data[9] / STONE_RADIUS * (-1.0 if direction < -0.1 else 1.0)
	var lift := 0.0
	if state == WorldSim.ENEMY_WINDUP:
		lift = sin(_stone_data[8] * PI * 6.0) * 1.5 * _stone_data[8]
	var center := Vector2(0, -STONE_RADIUS + 3 - lift)
	piece.draw_set_transform(Vector2(0, -1), 0.0, Vector2(1.0, 0.35))
	piece.draw_circle(Vector2.ZERO, STONE_RADIUS + 1.0, Color(0, 0, 0, 0.35))
	piece.draw_set_transform(center, turn, Vector2.ONE * ART_SCALE)
	piece.draw_texture(STONE, -STONE.get_size() / 2.0)
	piece.draw_set_transform(Vector2.ZERO)
	if state == WorldSim.ENEMY_PINNED:
		piece.draw_arc(center, STONE_RADIUS + 1.0, 0.0, TAU, 24, Color(OPEN, 0.55), 1.0)


func _show_miller() -> void:
	var state := int(_miller_data[4])
	var pose := Pose.IDLE if _steps % 60 < 36 else Pose.BREATHE
	if state == WorldSim.ENEMY_PINNED:
		pose = Pose.HURT if _flash > 0 else Pose.BRACE
	elif state == WorldSim.ENEMY_WINDUP:
		pose = Pose.REAR
		_miller_sprite.flip_h = sim.get_player_position().x < _miller.position.x
	elif state == WorldSim.ENEMY_ACT or (state == WorldSim.ENEMY_RECOVER and _miller_data[8] < 0.5):
		pose = Pose.SWAT
	elif not _stone_data.is_empty() and int(_stone_data[4]) == WorldSim.ENEMY_WINDUP:
		pose = Pose.HEAVE
	_miller_sprite.frame = pose
	if pose not in [Pose.REAR, Pose.SWAT]:
		_miller_sprite.flip_h = false
	_miller_sprite.self_modulate = SOAKED if sim.is_flooded() else Color.WHITE
	_miller_material.set_shader_parameter("amount", minf(_flash / 8.0, 0.85))


func _draw_miller_shadow(piece: Piece) -> void:
	piece.draw_set_transform(Vector2(0, -2), 0.0, Vector2(1.0, 0.4))
	piece.draw_circle(Vector2.ZERO, 22.0, Color(0, 0, 0, 0.35))


func _draw_miller_cues(piece: Piece) -> void:
	if _miller_data.is_empty():
		return
	if sim.is_flooded():
		for k in 3:
			var drip := fmod(_steps * 0.5 + k * 9.0, 26.0)
			var at := Vector2(-14 + k * 14, -39 + drip)
			piece.draw_line(at, at + Vector2(0, 2), Color(FOAM, 0.8 * (1.0 - drip / 26.0)), 1.0)
	if int(_miller_data[4]) == WorldSim.ENEMY_PINNED:
		var pulse := 0.5 + 0.5 * sin(_steps * 0.3)
		piece.draw_arc(Vector2(0, -30), 30.0 + pulse * 3.0, 0.0, TAU, 32, Color(OPEN, 0.3 + 0.35 * pulse), 2.0)
	if _health < 1.0:
		# The niche is near the top edge of the arena, where a bar above his head would be clipped.
		var bar := Vector2(36, -26)
		piece.draw_rect(Rect2(bar, Vector2(40, 4)), Color("1a1418"))
		piece.draw_rect(Rect2(bar + Vector2(1, 1), Vector2(38 * _health, 2)), Color("e0503c"))
		piece.draw_line(bar + Vector2(20, 0), bar + Vector2(20, 4), Color("f0e0c0"), 1.0)  # sluice


# --- Over everybody --------------------------------------------------------------------

func _draw_beams(beams: Piece) -> void:
	var tile := Vector2.ONE * MapView.TILE
	for span in _beam_spans:
		var top := Vector2(span.x, span.y) * MapView.TILE
		var bottom := Vector2(span.x, span.z + 1) * MapView.TILE
		var span_area := Rect2(top + Vector2(2, -5), Vector2(12, bottom.y - top.y + 10))
		beams.draw_texture_rect_region(Scenery.ART, span_area, Scenery.BEAM)
		var ring := Rect2(TILE_ART * 2, 0, TILE_ART, TILE_ART)
		for y in range(span.y, span.z + 1):
			var cell := Vector2(span.x, y) * MapView.TILE
			beams.draw_texture_rect_region(ROPE_EYE, Rect2(cell, tile), ring)
