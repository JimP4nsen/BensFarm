class_name NatureView
extends Node2D
## Life outdoors that follows no rules: the duck swims about the pond, dabbles, and paddles off when Ben comes close;
## the water glints and rings (in the rain with every drop); leaves blow off the trees; by day butterflies flit over
## the grass. Trees, hedges and plants sway in the wind by their material (sway()). Only for the look: the core
## knows nothing of it, and nothing here is in a replay. Over the ground, under everybody; what flies is over them.

const DUCK := preload("res://art/duck.png")  # faces right
const SWAY := preload("res://shaders/sway.gdshader")
const TILE := MapView.TILE
const WATER := ["~", "u"]
const DUCK_TILE := "u"
const DUCK_SPEED := 7.0 / 60.0  # simulation pixels a step
const DUCK_HURRY := 2.6         # times as fast while it paddles away from Ben
const SHY := 34.0               # Ben closer than this: the duck paddles off
const DIP := 50                 # steps of a dabble, head under, tail up
const WAKE := 14                # steps between two rings behind a swimming duck
const NEAR := 240.0             # leaves and butterflies only this close to Ben, in simulation pixels
const LEAVES_AT_MOST := 10
const LEAF_CHANCE := 0.025      # a step
const LEAF_COLOURS := [Color("6f9a3a"), Color("8fb04a"), Color("c9a43a"), Color("b8742e")]
const BUTTERFLIES_AT_MOST := 8
const WING_COLOURS := [Color("f2e6a0"), Color("ffffff"), Color("e8a05c"), Color("a9c8f0")]
const GLINTS_AT_MOST := 10
const RAIN_WIND := 1.7          # how much harder the wind blows in the rain

static var _materials := {}  # lean -> ShaderMaterial

var _sim: WorldSim
var _farm: FarmSim
var _props: Dictionary  # MapView.props: the trees the leaves come from
var _water := {}  # cell -> true
var _open_water: Array[Vector2i] = []  # water with water all round it: where the duck may swim to
var _ducks: Array[Duck] = []
var _glints := []  # {at, age, life}
var _rings := []   # {at, age, life, size}
var _leaves := []  # {at, ground, fall, phase, colour, rest}
var _butterflies := []  # {home, at, speed, phase, colour}
var _air := Node2D.new()  # leaves and butterflies, over everybody
var _ben := Vector2.ZERO
var _steps := 0
var _rng := RandomNumberGenerator.new()


## A material that makes a sprite sway: `lean` texture pixels across for each pixel of its height.
static func sway(lean: float) -> ShaderMaterial:
	if not _materials.has(lean):
		var material := ShaderMaterial.new()
		material.shader = SWAY
		material.set_shader_parameter("lean", lean)
		_materials[lean] = material
	return _materials[lean]


class Duck extends Sprite2D:
	var at := Vector2()      # where it floats, in simulation pixels
	var target := Vector2()
	var wait := 0            # steps until it swims on
	var dip := 0             # steps of a dabble left
	var hurry := false       # away from Ben
	var phase := 0.0


func build(sim: WorldSim, props: Dictionary, farm: FarmSim) -> void:
	_sim = sim
	_farm = farm
	_props = props
	_rng.seed = hash(sim.get_map_size())
	var size := sim.get_map_size()
	var grass: Array[Vector2i] = []
	for y in size.y:
		for x in size.x:
			var tile := sim.get_tile(x, y)
			if tile in WATER:
				_water[Vector2i(x, y)] = true
			elif tile == "." and (x * 31 + y * 17) % 47 == 0:
				grass.append(Vector2i(x, y))
	for cell: Vector2i in _water:
		if _water_all_round(cell):
			_open_water.append(cell)
	for cell: Vector2i in _water:
		if sim.get_tile(cell.x, cell.y) == DUCK_TILE:
			_add_duck(cell)
	for cell in grass.slice(0, BUTTERFLIES_AT_MOST):
		var home := (Vector2(cell) + Vector2(0.5, 0.5)) * TILE
		_butterflies.append({home = home, at = home, speed = Vector2.ZERO, phase = _rng.randf() * TAU,
			colour = WING_COLOURS[_rng.randi() % WING_COLOURS.size()]})
	_air.z_index = 2
	_air.draw.connect(_draw_air)
	add_child(_air)


func _water_all_round(cell: Vector2i) -> bool:
	for dy in [-1, 0, 1]:
		for dx in [-1, 0, 1]:
			if not _water.has(cell + Vector2i(dx, dy)):
				return false
	return true


func _add_duck(cell: Vector2i) -> void:
	var duck := Duck.new()
	duck.texture = DUCK
	duck.scale = Vector2.ONE * MapView.DETAIL_SCALE
	duck.at = (Vector2(cell) + Vector2(0.5, 0.5)) * TILE
	duck.target = duck.at
	duck.wait = _rng.randi_range(30, 200)
	duck.phase = _rng.randf() * TAU
	duck.position = duck.at
	add_child(duck)
	_ducks.append(duck)


## Once per physics step.
func advance(ben: Vector2) -> void:
	_ben = ben
	_steps += 1
	var raining := _farm != null and _farm.is_raining()
	for material: ShaderMaterial in _materials.values():
		material.set_shader_parameter("wind", RAIN_WIND if raining else 1.0)
	for duck in _ducks:
		_swim(duck)
	_ripple(raining)
	_blow_leaves()
	_flutter(not raining)
	queue_redraw()
	_air.queue_redraw()


# --- The duck ----------------------------------------------------------------------------

func _swim(duck: Duck) -> void:
	if duck.at.distance_to(_ben) < SHY and not duck.hurry and not _open_water.is_empty():
		duck.target = _away_from_ben(duck.at)
		duck.hurry = true
		duck.wait = 0
		duck.dip = 0
	if duck.dip > 0:
		duck.dip -= 1
		var down := sin((1.0 - duck.dip / float(DIP)) * PI)
		duck.rotation = down * 0.9 * (-1.0 if duck.flip_h else 1.0)
		if duck.dip == DIP / 2:
			_rings.append({at = duck.at + Vector2(-7.0 if duck.flip_h else 7.0, 4), age = 0, life = 60, size = 7.0})
	elif duck.wait > 0:
		duck.rotation = 0.0
		duck.wait -= 1
		if duck.wait == 0:
			duck.target = _somewhere(duck.at)
		elif _rng.randf() < 0.004:
			duck.dip = DIP
	else:
		var to := duck.target - duck.at
		var speed := DUCK_SPEED * (DUCK_HURRY if duck.hurry else 1.0)
		if to.length() <= speed:
			duck.at = duck.target
			duck.hurry = false
			duck.wait = _rng.randi_range(90, 420)
		else:
			duck.at += to.normalized() * speed * clampf(to.length() / 8.0, 0.4, 1.0)
			if absf(to.x) > 0.5:
				duck.flip_h = to.x < 0.0
			if _steps % (WAKE / 2 if duck.hurry else WAKE) == 0:
				var tail := duck.at + Vector2(9.0 if duck.flip_h else -9.0, 4)
				_rings.append({at = tail, age = 0, life = 50, size = 5.0})
	duck.position = duck.at + Vector2(0, sin(_steps * 0.05 + duck.phase) * 0.6)


## A point of open water the duck can swim to in a straight line, or where it is if there is none.
func _somewhere(from: Vector2) -> Vector2:
	for attempt in 16:
		var to := _open_point()
		if to.distance_to(from) > 12.0 and _swimmable(from, to):
			return to
	return from


func _away_from_ben(from: Vector2) -> Vector2:
	var best := from
	for attempt in 16:
		var to := _open_point()
		if to.distance_to(_ben) > best.distance_to(_ben) and _swimmable(from, to):
			best = to
	return best


func _open_point() -> Vector2:
	var cell := _open_water[_rng.randi() % _open_water.size()]
	return Vector2(cell) * TILE + Vector2(_rng.randf_range(3, 13), _rng.randf_range(3, 13))


func _swimmable(from: Vector2, to: Vector2) -> bool:
	var steps := ceili(from.distance_to(to) / 4.0)
	for i in steps + 1:
		var cell := Vector2i((from.lerp(to, i / float(maxi(steps, 1))) / TILE).floor())
		if not _water.has(cell) or not _water.has(cell + Vector2i.LEFT) or not _water.has(cell + Vector2i.RIGHT):
			return false
	return true


# --- Water, leaves, butterflies -----------------------------------------------------------

func _ripple(raining: bool) -> void:
	if not _water.is_empty():
		var cells := _water.keys()
		if _glints.size() < GLINTS_AT_MOST and _rng.randf() < 0.18:
			var cell: Vector2i = cells[_rng.randi() % cells.size()]
			_glints.append({at = Vector2(cell) * TILE + Vector2(_rng.randf_range(2, 13), _rng.randf_range(3, 13)), age = 0,
				life = _rng.randi_range(30, 70)})
		var drops := 3 if raining else (1 if _rng.randf() < 0.006 else 0)  # the rain, or a fish
		for i in drops:
			var pool: Array = cells if raining or _open_water.is_empty() else _open_water
			var cell: Vector2i = pool[_rng.randi() % pool.size()]
			_rings.append({at = Vector2(cell) * TILE + Vector2(_rng.randf_range(2, 14), _rng.randf_range(2, 14)), age = 0,
				life = 26 if raining else 70, size = 3.0 if raining else 8.0})
	for list in [_glints, _rings]:
		for thing: Dictionary in list:
			thing.age += 1
	_glints = _glints.filter(func(glint: Dictionary) -> bool: return glint.age < glint.life)
	_rings = _rings.filter(func(ring: Dictionary) -> bool: return ring.age < ring.life)


func _blow_leaves() -> void:
	if _leaves.size() < LEAVES_AT_MOST and _rng.randf() < LEAF_CHANCE and not _props.is_empty():
		var cells := _props.keys()
		for attempt in 4:
			var cell: Vector2i = cells[_rng.randi() % cells.size()]
			var tree: Sprite2D = _props[cell]
			if not is_instance_valid(tree) or _sim.get_tile(cell.x, cell.y) not in ["T", "?", "{"]:
				continue
			if tree.position.distance_to(_ben) > NEAR:
				continue
			var crown := tree.position + Vector2(_rng.randf_range(-16, 16), -_rng.randf_range(26, 54))
			_leaves.append({at = crown, ground = tree.position.y + _rng.randf_range(-4, 12), fall = _rng.randf_range(0.15, 0.3),
				phase = _rng.randf() * 100.0, colour = LEAF_COLOURS[_rng.randi() % LEAF_COLOURS.size()], rest = 0})
			break
	for leaf in _leaves:
		if leaf.at.y < leaf.ground:
			leaf.at += Vector2(0.22 + sin((_steps + leaf.phase) * 0.07) * 0.4, leaf.fall)
		else:
			leaf.rest += 1
	_leaves = _leaves.filter(func(leaf: Dictionary) -> bool: return leaf.rest < 150)


func _flutter(weather: bool) -> void:
	for butterfly in _butterflies:
		if butterfly.home.distance_to(_ben) > NEAR or not weather:
			continue
		butterfly.speed += Vector2(_rng.randf_range(-0.08, 0.08), _rng.randf_range(-0.08, 0.08))
		var home: Vector2 = butterfly.home - butterfly.at
		if home.length() > 18.0:
			butterfly.speed += home.normalized() * 0.03
		butterfly.speed = butterfly.speed.limit_length(0.55)
		butterfly.at += butterfly.speed


## 1 by day, 0 at night, in between at dawn and dusk.
func _daylight() -> float:
	if _farm == null:
		return 1.0
	var minute := _farm.get_minute()
	return clampf((minute - 6.5 * 60) / 60.0, 0.0, 1.0) * clampf((19.5 * 60 - minute) / 60.0, 0.0, 1.0)


func _draw() -> void:
	var day := _daylight()
	for duck in _ducks:  # its shadow on the water
		draw_set_transform(duck.position + Vector2(0, 6), 0.0, Vector2(1.0, 0.28))
		draw_circle(Vector2.ZERO, 11.0, Color(0.08, 0.16, 0.24, 0.22))
	draw_set_transform(Vector2.ZERO)
	for ring in _rings:
		var t: float = ring.age / float(ring.life)
		draw_set_transform(ring.at, 0.0, Vector2(1.0, 0.45))
		draw_arc(Vector2.ZERO, 1.0 + ring.size * t, 0.0, TAU, 18, Color(0.85, 0.95, 1.0, 0.4 * (1.0 - t)), 1.0)
	draw_set_transform(Vector2.ZERO)
	for glint in _glints:
		var shine := sin(glint.age / float(glint.life) * PI)
		draw_rect(Rect2(glint.at.round(), Vector2(2, 1)), Color(1.0, 1.0, 0.95, 0.55 * shine * (0.35 + 0.65 * day)))


func _draw_air() -> void:
	for leaf in _leaves:
		var fade: float = 1.0 - leaf.rest / 150.0
		var colour: Color = leaf.colour
		var flat: bool = int((_steps + leaf.phase) / 7.0) % 2 == 0 or leaf.rest > 0
		_air.draw_rect(Rect2(leaf.at.round(), Vector2(2, 1) if flat else Vector2(1, 2)), Color(colour, fade))
	var day := _daylight()
	if day <= 0.0 or (_farm and _farm.is_raining()):
		return
	for butterfly in _butterflies:
		if butterfly.home.distance_to(_ben) > NEAR:
			continue
		var at: Vector2 = (butterfly.at + Vector2(0, -6 + sin(_steps * 0.09 + butterfly.phase) * 2.0)).round()
		var colour := Color(butterfly.colour, day)
		var open := sin(_steps * 0.6 + butterfly.phase) > 0.0
		_air.draw_rect(Rect2(at, Vector2(1, 2)), Color(0.15, 0.1, 0.08, day))
		if open:
			_air.draw_rect(Rect2(at + Vector2(-2, -1), Vector2(2, 2)), colour)
			_air.draw_rect(Rect2(at + Vector2(1, -1), Vector2(2, 2)), colour)
		else:
			_air.draw_rect(Rect2(at + Vector2(-1, -1), Vector2(1, 2)), colour)
			_air.draw_rect(Rect2(at + Vector2(1, -1), Vector2(1, 2)), colour)
		# Its shadow on the grass.
		_air.draw_rect(Rect2((butterfly.at + Vector2(0, 2)).round(), Vector2(2, 1)), Color(0, 0, 0, 0.18 * day))
