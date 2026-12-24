extends Node2D
## MapView paints the masonry once, under its clutter and props. Firelight and machinery move above it.

const ART := preload("res://art/dungeon.png")
const PROPS := preload("res://art/dungeon_props.png")
const PROP_FRAME := Vector2(72, 80)
# Barrels, candle pillar, shelf / stump, sacks, cart / wheel, pipe, millstones.
const PROP_TILES := ";!+J_XRuD"
const PADDLES := preload("res://shaders/waterwheel.gdshader")
const MOSAICS := [
	Rect2(0, 0, 192, 176), Rect2(384, 0, 192, 176), Rect2(0, 176, 192, 176),
	Rect2(192, 176, 192, 176), Rect2(384, 176, 192, 176),
]
const MILLSTONE := Rect2(192, 0, 192, 176)
const ROOTS := Rect2(0, 352, 96, 80)
const COG := Rect2(96, 352, 64, 64)
const PILLAR := Rect2(160, 352, 40, 84)
const FLAGS := Rect2(200, 352, 80, 72)
const GATE := Rect2(280, 352, 40, 34)
const FRAME := Rect2(320, 352, 40, 84)
const BEAM := Rect2(360, 352, 24, 88)
const TILE := 16
# Stone, wet slate, moss, sandstone and the Rootmother's earth.
const STONE := [Color("9888ac"), Color("7596ac"), Color("9d9e7d"), Color("c49479"), Color("a47d75")]
enum { GRAIN, WATER, MOSS, RUBBLE, ROOT_MAT }
const DETAILS := [
	[GRAIN, RUBBLE], [WATER, MOSS, WATER], [MOSS, WATER, MOSS], [RUBBLE, GRAIN], [ROOT_MAT, MOSS, ROOT_MAT],
]

var _sim: WorldSim
var _mill := false
var _boss_room := false
var _standing: Dictionary[Sprite2D, String] = {}
var _paddles: ShaderMaterial
var _drips: Array[Vector2] = []
var _stumps: Array[Vector2] = []
var _stone: Color
var _depth: int
var _inlay := Rect2()
var _wheels: Array[Vector2] = []
var _fires: Array[Vector2] = []
var _reflections: Array[Vector2] = []
var _shade := GradientTexture2D.new()
var _steps := 0


func build(sim: WorldSim, depth: int) -> void:
	_sim = sim
	_mill = sim.find_tile("<").x >= 0 or sim.find_tile(">").x >= 0
	_boss_room = sim.find_tile("&").x >= 0 or sim.find_tile("$").x >= 0
	_depth = 1 if _mill else clampi(depth, 0, STONE.size() - 1)
	_stone = STONE[_depth]
	_shade.gradient = Gradient.new()
	_shade.gradient.offsets = PackedFloat32Array([0.0, 0.25, 1.0])
	_shade.gradient.colors = [Color.WHITE, Color(Color.WHITE, 0.48), Color.TRANSPARENT]
	_shade.fill_to = Vector2(0, 1)
	_shade.width = 2
	_shade.height = 48
	var size := sim.get_map_size()
	if sim.find_tile("U").x >= 0:
		_inlay = _find_inlay(size)
	for y in size.y:
		for x in size.x:
			var tile := sim.get_tile(x, y)
			var foot := Vector2(x + 0.5, y + 1) * TILE
			if tile in "b*":
				_fires.append(foot - Vector2(0, 24))
				if _mill:
					for bank in range(y + 1, mini(size.y, y + 7)):
						if sim.get_tile(x, bank) in "<>":
							_reflections.append(Vector2(foot.x, bank * TILE))
							break
			# One wheel above each drain. Its bottom teeth clear the iron grille.
			if _mill and tile == "]":
				_wheels.append(foot - Vector2(0, 28))


## Mount machinery and stumps on the existing wall footprint to keep the lanes below clear.
func wall_prop(cell: Vector2i) -> String:
	var right := _sim.get_map_size().x - 1
	if cell.x != 0 and cell.x != right:
		return ""
	if _mill:
		return "R" if _sim.get_tile(1 if cell.x == 0 else right - 1, cell.y) in "<>" else "u"
	return "J" if _boss_room else ""


func place(sprite: Sprite2D, tile: String) -> void:
	_standing[sprite] = tile
	sprite.set_meta("contact_size", Vector2(30, 10) if tile in "!u" else Vector2(39, 12))
	sprite.modulate = Color("e4dde0")
	match tile:
		"R":
			if not _paddles:
				_paddles = ShaderMaterial.new()
				_paddles.shader = PADDLES
			sprite.material = _paddles
		"u":
			_drips.append(sprite.position + Vector2(-13 if sprite.flip_h else 13, 0))
		"J":
			_stumps.append(sprite.position)


func remove_stock(sprite: Sprite2D) -> String:
	var tile := _standing[sprite]
	_standing.erase(sprite)
	return tile


func advance(ben: Vector2, enemies: PackedFloat32Array) -> void:
	_steps += 1
	if _paddles:
		_paddles.set_shader_parameter("angle", _steps * 0.012)
	# A tall object should never hide someone moving along its far side.
	for sprite in _standing:
		var behind := _behind(sprite.position, ben)
		for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
			if behind:
				break
			behind = _behind(sprite.position, Vector2(enemies[i + 2], enemies[i + 3]))
		sprite.modulate.a = move_toward(sprite.modulate.a, 0.35 if behind else 1.0, 0.16)
	if _steps % 3 == 0:
		queue_redraw()


static func _behind(foot: Vector2, at: Vector2) -> bool:
	return at.y <= foot.y and at.y > foot.y - 36 and absf(foot.x - at.x) < 21


func draw_floor(canvas: CanvasItem) -> void:
	var size := _sim.get_map_size()
	if _inlay.has_area():
		_pool(canvas, _inlay.get_center(), _inlay.size * 1.7, Color("161221", 0.32))
		var motif: Rect2 = MILLSTONE if _mill else MOSAICS[_depth]
		canvas.draw_texture_rect_region(ART, _inlay, motif, Color(_stone, 0.48))
	for y in size.y:
		for x in size.x:
			var tile := _sim.get_tile(x, y)
			var at := Vector2(x + 0.5, y + 0.5) * TILE
			if tile in "<>\"":
				_draw_bank(canvas, Vector2i(x, y), at)
			elif tile == "e":
				# Keep the dark opening at the same centre as the old gate tile.
				canvas.draw_texture_rect_region(ART, Rect2(at - Vector2(10, 8.5), GATE.size / 2), GATE,
					_stone * 0.86)
			elif tile in "P|v*!RuD":
				# Older slabs show through the cobbles beneath heavy fittings.
				canvas.draw_set_transform(at + Vector2(0, 5), (x + y) % 4 * PI / 2)
				canvas.draw_texture_rect_region(ART, Rect2(-20, -18, 40, 36), FLAGS, Color(_stone, 0.32))
				canvas.draw_set_transform(Vector2.ZERO)
			if tile in PROP_TILES:
				_pool(canvas, at + Vector2(2, 5), Vector2(54, 25), Color("140e1b", 0.54))
			if tile in "b*":
				_pool(canvas, at + Vector2(0, 12), Vector2(110, 63), Color("ff984a", 0.13))
			elif tile in "dk":
				_pool(canvas, at + Vector2(0, 10), Vector2(108, 80), Color("161221", 0.42))
			elif tile in "J_XuD":
				var kind := MOSS if tile in "JX" else WATER if tile == "u" else GRAIN
				_spill(canvas, at, kind, x * 2 > size.x)
	for stump in _stumps:
		if _boss_room:
			_spill(canvas, stump, ROOT_MAT, stump.x > size.x * TILE / 2)
	for drip in _drips:
		_pool(canvas, drip, Vector2(21, 10), Color("297985", 0.36))


func _spill(canvas: CanvasItem, at: Vector2, kind: int, left: bool) -> void:
	var source := Rect2(kind * 112, 448, 112, 80)
	canvas.draw_set_transform(at, 0.0, Vector2(-1 if left else 1, 1))
	canvas.draw_texture_rect_region(ART, Rect2(-15, -10, 46, 32), source, Color(_stone.lerp(Color.WHITE, 0.4), 0.65))
	canvas.draw_set_transform(Vector2.ZERO)


## Find the widest dry spot near the middle. Use a smaller roundel in a narrow stretch, or none.
func _find_inlay(size: Vector2i) -> Rect2:
	var middle := Vector2i((size.x - 1) / 2, (size.y + 2) / 2)
	for radius in [3, 2]:
		for offset: int in [0, 1, -1, 2, -2, 3, -3, 4, -4]:
			var cell := middle + Vector2i(0, offset)
			if _clear_paving(cell, radius):
				var centre := Vector2(cell.x + 0.5, cell.y + 0.5) * TILE
				var extent := Vector2(48, 44) if radius == 3 else Vector2(33, 30)
				return Rect2(centre - extent, extent * 2)
	return Rect2()


func _clear_paving(cell: Vector2i, radius: int) -> bool:
	for dy in range(-radius, radius + 1):
		for dx in range(-radius, radius + 1):
			if dx * dx + dy * dy <= radius * radius + 1 and _sim.get_tile(cell.x + dx, cell.y + dy) != ":":
				return false
	return true


## The stain positions already have clear ground and spacing. Keep the route to the door open too.
func draw_details(canvas: CanvasItem, stains: Array[Vector3i]) -> void:
	var mix: Array = DETAILS[_depth]
	var index := 0
	for stain in stains:
		var at := Vector2(stain.x + 0.5, stain.y + 0.5) * TILE
		if _inlay.has_area() and _inlay.grow(21).has_point(at):
			continue
		if stain.y <= 6 and absi(stain.x - _sim.get_map_size().x / 2) <= 3:
			continue
		var kind: int = mix[index]
		var source := Rect2(kind * 112, 448, 112, 80)
		var scale_factor := 0.36 if index == 2 else 0.46
		var tint := Color(_stone.lerp(Color.WHITE, 0.38), 0.62 if kind != RUBBLE else 0.46)
		canvas.draw_set_transform(at, 0.0, Vector2(-1 if (stain.x + index) % 2 else 1, 1))
		var extent := (source.size * scale_factor / 2).round()
		canvas.draw_texture_rect_region(ART, Rect2(-extent, extent * 2), source, tint)
		canvas.draw_set_transform(Vector2.ZERO)
		index += 1
		if index == mix.size():
			break


## Damp coping stones on the dry side, including the ends of the split race.
func _draw_bank(canvas: CanvasItem, cell: Vector2i, at: Vector2) -> void:
	for side: Vector2i in MapView.SIDES:
		var next := _sim.get_tile(cell.x + side.x, cell.y + side.y)
		if next in MapView.CELLAR_WALLS + "<>\"":
			continue
		canvas.draw_set_transform(at + Vector2(side) * 8, Vector2(side).angle() - PI / 2)
		canvas.draw_texture_rect(_shade, Rect2(-8, 0, TILE, 14), false, Color("267484", 0.38))
		var variant := (cell.x * 17 + cell.y * 7) % 5
		canvas.draw_rect(Rect2(-8, 0, TILE, 4), Color("171625"))
		canvas.draw_texture_rect_region(ART, Rect2(-7.5, 0.5, 15.5, 3),
			Rect2(FLAGS.position + Vector2(8, 6 + variant * 11), Vector2(31, 6)), Color("8099a3"))
		canvas.draw_rect(Rect2(-7, 0.5, 13 - variant, 0.5), Color("89bac0", 0.65))
		canvas.draw_set_transform(Vector2.ZERO)


func draw_walls(canvas: CanvasItem) -> void:
	var size := _sim.get_map_size()
	for y in size.y:
		for x in size.x:
			var tile := _sim.get_tile(x, y)
			if tile not in MapView.CELLAR_WALLS:
				continue
			var centre := Vector2(x + 0.5, y + 0.5) * TILE
			for side: Vector2i in MapView.SIDES:
				var next := _sim.get_tile(x + side.x, y + side.y)
				if next in MapView.CELLAR_WALLS + "#$":
					continue
				# Follow every step in the walls, even where an alcove is only a single tile deep.
				canvas.draw_set_transform(centre + Vector2(side) * 8, Vector2(side).angle() - PI / 2)
				canvas.draw_texture_rect(_shade, Rect2(-8, 0, TILE, 19), false, Color("140f20", 0.69))
				canvas.draw_rect(Rect2(-8, -1, TILE, 1), Color("171421", 0.85))
				canvas.draw_rect(Rect2(-7.5, -2, 15, 0.5), Color(_stone, 0.4))
			canvas.draw_set_transform(Vector2.ZERO)
	for opening: String in ["d", "k"]:
		var cell := _sim.find_tile(opening)
		if cell.x < 0 or absi(cell.x - size.x / 2) > 1:
			continue
		var foot := Vector2(cell.x + 0.5, cell.y + 1) * TILE
		const SPAN := 3
		if _sim.get_tile(cell.x - SPAN, cell.y) != "H" or _sim.get_tile(cell.x + SPAN, cell.y) != "H":
			continue
		for side in [-1, 1]:
			var base := foot + Vector2(side * SPAN * TILE, 1)
			_pool(canvas, base - Vector2(0, 19), Vector2(45, 54), Color("130e1b", 0.77))
			_pool(canvas, base, Vector2(35, 10), Color("100c19", 0.84))
			canvas.draw_set_transform(base, 0, Vector2(side, 1))
			canvas.draw_texture_rect_region(ART, Rect2(-10, -42, 20, 42), PILLAR, _stone)
			canvas.draw_set_transform(Vector2.ZERO)
	for at in _wheels:
		_pool(canvas, at, Vector2(49, 48), Color("121020", 0.89))


static func _pool(canvas: CanvasItem, at: Vector2, size: Vector2, colour: Color) -> void:
	canvas.draw_texture_rect(Lights.texture(), Rect2(at - size / 2, size), false, colour)


func _draw() -> void:
	for at in _drips:
		var tick := posmod(_steps + int(at.x), 69)
		if tick < 18:
			var drop := at + Vector2(0, -27 + tick * tick * 0.09)
			draw_rect(Rect2(drop.round(), Vector2(1.5, 2.5)), Color("acdde5"))
		elif tick < 36:
			var age := (tick - 18) / 18.0
			draw_set_transform(at, 0, Vector2(1, 0.45))
			draw_arc(Vector2.ZERO, 2 + age * 6, 0, TAU, 12, Color("a6e2e9", 0.8 - age * 0.8), 0.8)
			draw_set_transform(Vector2.ZERO)
	for at in _stumps:
		for i in 4:
			var phase := _steps * 0.024 + i * 2.3 + at.y
			var mote := at + Vector2(17 * sin(phase), -23 + sin(phase * 2.4) * 9)
			draw_rect(Rect2(mote.round(), Vector2.ONE), Color("fada83", 0.5 + 0.45 * sin(phase)))
	# Only the nearest run of water catches the flame. Break the reflection into short, shifting flecks.
	for at in _reflections:
		_pool(self, at + Vector2(0, 9), Vector2(39, 29), Color("ff9646", 0.16))
		for i in 9:
			var phase := _steps * 0.08 + i * 7.8 + at.x
			var shift := Vector2(roundf(3 * sin(phase)), 3 + i * 2)
			var width := roundf(4.0 + 2.0 * sin(phase * 2.1))
			draw_rect(Rect2(at + shift - Vector2(width * 0.5, 0), Vector2(width, 0.5)),
				Color("ffc675", (0.4 + 0.14 * sin(phase)) * (1.0 - i / 10.0)))
	for at in _wheels:
		draw_set_transform(at, _steps * 0.008 + at.x)
		draw_texture_rect_region(ART, Rect2(-14, -14, 28, 28), COG, Color("c3bfbd"))
		draw_set_transform(Vector2.ZERO)
	for at in _fires:
		for spark in 4:
			var age := posmod(_steps + int(at.x) + 13 * spark, 53)
			var drift := Vector2(4 * sin(age * 0.09 + spark * 7) + spark * 2 - 3, -age * 0.44)
			draw_rect(Rect2((at + drift).round(), Vector2.ONE), Color("ffbb57", 1.0 - age / 53.0))
