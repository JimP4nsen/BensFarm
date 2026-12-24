class_name FightFx
extends Node2D
## What flies over everybody: the cut, the rope, seeds, sparks, numbers, health bars.

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11
const SEED := preload("res://art/seed.png")
const ROPE := Color("d23c34")
const ROPE_DARK := Color("6e1c1e")
const CUT := Color("fff3c4")
const WARD := Color("9fd4ff")
const ROOT_DARK := Color("4a3218")
const ROOT_LIGHT := Color("9a7440")
const HOSTILE_SEED := Color("ff863d")
const RETURNED_SEED := Color("6ce8ff")
const OIL_FLAME := Color("ff9a3c")  ## the oiled blade, until it sets a root alight
const OIL_CORE := Color("ffe28a")
const FLASH_STEPS := 8
const MAX_FLASHES := 12
const DASH_STEPS := 16
const HEIGHT := Vector2(0, -10)  # things fly this high above the ground
const MAX_BITS := 240
const NUMBER_STEPS := 40
const MAX_RINGS := 16
const SLASH_STEPS := 7
const GLINT := Color("fff6d8")  ## over an enemy whose aim is fixed: its attack comes now
const DUST := Color("cfc3a5")
const SPORES := Color("b9c46a")
const BLOOD := Color("c83c3c")
const THORNS := Color("8fa65a")
const THORN_TIPS := Color("d8e0a0")
const SPECIAL := Color("ffd75a")  ## the special attack: its bar, its readiness, its start

var sim: WorldSim

var _glow_layer: Node2D
var _shots := PackedFloat32Array()
var _flashes: Array[Dictionary] = []  # {at, colour, start}
var _dashes: Array[Dictionary] = []  # {from, to, start}
var _bits: Array[Dictionary] = []     # {at, speed, age, life, colour, size}
var _numbers: Array[Dictionary] = []  # {at, text, age, colour, size}
var _ghosts: Array[Dictionary] = []   # {at, age}: the trail of a roll
var _rings: Array[Dictionary] = []    # {at, colour, radius, age, life, width}: shock waves on the ground
var _slashes: Array[Dictionary] = []  # {at, angle, colour, age, length}: where a blow landed
var _states := {}                     # enemy id -> state in the step before, for dust when a leap starts or ends
var _steps := 0


func _ready() -> void:
	material = Lights.unshaded()  # cuts, sparks and numbers stay as bright in the cellar as by day
	var glow_material := Lights.unshaded()
	glow_material.blend_mode = CanvasItemMaterial.BLEND_MODE_ADD
	_glow_layer = Node2D.new()
	_glow_layer.name = "Glow"
	_glow_layer.material = glow_material
	_glow_layer.texture_filter = CanvasItem.TEXTURE_FILTER_LINEAR
	_glow_layer.show_behind_parent = true
	_glow_layer.draw.connect(_draw_seed_glow)
	add_child(_glow_layer)


func clear() -> void:
	_bits.clear()
	_numbers.clear()
	_ghosts.clear()
	_flashes.clear()
	_rings.clear()
	_slashes.clear()
	_dashes.clear()
	_states.clear()


## The same flash marks a seed shattering or changing direction when Ben bats it back.
func seed_impact(at: Vector2, reflected: bool) -> void:
	var colour := RETURNED_SEED if reflected else HOSTILE_SEED
	if _flashes.size() == MAX_FLASHES:
		_flashes.pop_front()
	_flashes.append({at = at + HEIGHT, colour = colour, start = _steps})
	burst(at, colour, 12, 180.0, 3.0)
	burst(at, Color.WHITE, 5, 135.0, 2.0)


func burst(at: Vector2, colour: Color, count: int, speed := 90.0, size := 2.0) -> void:
	for i in mini(count, MAX_BITS - _bits.size()):
		_bits.append({at = at + HEIGHT, speed = Vector2.from_angle(randf() * TAU) * randf_range(0.3, 1.0) * speed,
			age = 0, life = randi_range(12, 26), colour = colour, size = randf_range(1.0, size), streak = false})


## Sparks that fly one way, drawn as short streaks: away from Ben when he hits something.
func spray(at: Vector2, angle: float, colour: Color, count: int, speed := 160.0, spread := 0.6, size := 2.0) -> void:
	for i in mini(count, MAX_BITS - _bits.size()):
		var a := angle + randf_range(-spread, spread)
		_bits.append({at = at + HEIGHT, speed = Vector2.from_angle(a) * randf_range(0.5, 1.0) * speed,
			age = 0, life = randi_range(8, 16), colour = colour, size = randf_range(1.0, size), streak = true})


## A shock wave that runs out over the ground and fades.
func ring(at: Vector2, colour: Color, radius := 26.0, life := 14, width := 2.0) -> void:
	if _rings.size() == MAX_RINGS:
		_rings.pop_front()
	_rings.append({at = at, colour = colour, radius = radius, age = 0, life = life, width = width})


## A bright cut across the place where a blow landed.
func slash(at: Vector2, angle: float, colour: Color, length := 18.0) -> void:
	_slashes.append({at = at + HEIGHT, angle = angle, colour = colour, age = 0, length = length})


## A little dust at the feet, that stays low.
func dust(at: Vector2, count: int, speed := 40.0) -> void:
	for i in mini(count, MAX_BITS - _bits.size()):
		_bits.append({at = at + Vector2(randf_range(-4, 4), -1), speed = Vector2(randf_range(-1, 1), randf_range(-0.5, 0.1))
			* speed, age = 0, life = randi_range(14, 24), colour = DUST, size = randf_range(1.5, 3.0), streak = false})


func number(at: Vector2, text: String, colour: Color, big := false) -> void:
	_numbers.append({at = at + Vector2(randf_range(-6, 6), -26), text = text, age = 0, colour = colour,
		size = 2.0 if big else 1.0})


## Called once per physics step.
func advance() -> void:
	_steps += 1
	_shots = sim.get_shots()
	if not _flashes.is_empty():
		_flashes = _flashes.filter(func(flash: Dictionary) -> bool: return _steps - flash.start < FLASH_STEPS)
	_glow_layer.queue_redraw()
	for bit in _bits:
		bit.age += 1
		bit.at += bit.speed / Engine.physics_ticks_per_second
		bit.speed *= 0.9
	_bits = _bits.filter(func(bit: Dictionary) -> bool: return bit.age < bit.life)
	for n in _numbers:
		n.age += 1
		n.at.y -= 0.9 * (1.0 - n.age / float(NUMBER_STEPS))
	_numbers = _numbers.filter(func(n: Dictionary) -> bool: return n.age < NUMBER_STEPS)
	if sim.get_player_state() in [WorldSim.STATE_DODGE, WorldSim.STATE_FLY] and _steps % 2 == 0:
		_ghosts.append({at = sim.get_player_position(), age = 0})
	for ghost in _ghosts:
		ghost.age += 1
	_ghosts = _ghosts.filter(func(ghost: Dictionary) -> bool: return ghost.age < 12)
	for r in _rings:
		r.age += 1
	_rings = _rings.filter(func(r: Dictionary) -> bool: return r.age < r.life)
	for cut in _slashes:
		cut.age += 1
	_slashes = _slashes.filter(func(cut: Dictionary) -> bool: return cut.age < SLASH_STEPS)
	_advance_ben()
	_advance_enemies()
	if sim.is_oiled() and _steps % 5 == 0:  # embers rise from the oiled blade
		var hand := PlayerView.rope_hand(sim) + Vector2(randf_range(-3.0, 3.0), -2.0)
		_bits.append({at = hand, speed = Vector2(randf_range(-10.0, 10.0), randf_range(-38.0, -20.0)), age = 0,
			life = 22, colour = OIL_FLAME if randf() < 0.7 else OIL_CORE, size = 1.5})
	queue_redraw()


func _draw() -> void:
	if sim == null:
		return
	for ghost in _ghosts:
		draw_circle(ghost.at + HEIGHT, 9.0 - ghost.age * 0.5, Color(0.85, 0.95, 1.0, 0.22 * (1.0 - ghost.age / 12.0)))
	_draw_clouds()
	_draw_thorns()
	_draw_rope()
	_draw_guard()
	_draw_cut()
	_draw_seeds()
	_draw_hammer()
	_draw_dashes()
	_draw_enemies()
	for r in _rings:
		var progress: float = r.age / float(r.life)
		var radius: float = r.radius * (0.25 + 0.75 * sqrt(progress))
		draw_set_transform(r.at + Vector2(0, -1), 0.0, Vector2(1.0, 0.5))  # it lies on the ground
		draw_arc(Vector2.ZERO, radius, 0.0, TAU, 32, Color(r.colour, 0.8 * (1.0 - progress)), r.width * (1.5 - progress))
		draw_set_transform(Vector2.ZERO)
	for bit in _bits:
		var size: float = bit.size
		var colour := Color(bit.colour, 1.0 - bit.age / float(bit.life))
		if bit.get("streak", false):
			draw_line(bit.at, bit.at - bit.speed * 0.04, colour, size * 0.75)
		else:
			draw_rect(Rect2(bit.at - Vector2.ONE * size / 2.0, Vector2.ONE * size), colour)
	for cut in _slashes:
		var progress: float = cut.age / float(SLASH_STEPS)
		var along: Vector2 = Vector2.from_angle(cut.angle) * cut.length * (0.6 + 0.4 * progress) / 2.0
		var width := 3.0 * (1.0 - progress)
		draw_line(cut.at - along, cut.at + along, Color(cut.colour, 1.0 - progress), width + 1.0)
		draw_line(cut.at - along * 0.8, cut.at + along * 0.8, Color(1, 1, 1, 1.0 - progress), maxf(0.5, width - 1.0))
	for n in _numbers:
		var alpha := clampf((NUMBER_STEPS - n.age) / 12.0, 0.0, 1.0)
		var width := FONT.get_string_size(n.text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE).x
		draw_set_transform(n.at.round(), 0.0, Vector2.ONE * n.size)
		draw_string(FONT, Vector2(-width / 2.0 + 1, 1), n.text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, Color(0, 0, 0, alpha))
		draw_string(FONT, Vector2(-width / 2.0, 0), n.text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, Color(n.colour, alpha))
	draw_set_transform(Vector2.ZERO)


## Sparks drawn into his hands while he gathers strength; dust under his feet in a roll.
func _advance_ben() -> void:
	var state := sim.get_player_state()
	var me := sim.get_player_position()
	if state == WorldSim.STATE_CHARGE and _steps % 2 == 0 and _bits.size() < MAX_BITS:
		var ready := sim.get_charge() >= 1.0
		var special := sim.is_special_ready()
		var from := Vector2.from_angle(randf() * TAU) * randf_range(16.0, 24.0) * (1.4 if special else 1.0)
		_bits.append({at = me + HEIGHT + from, speed = -from * (5.0 if ready else 3.5), age = 0, life = 8,
			colour = SPECIAL if special else Color.WHITE if ready else CUT, size = 2.0 if special else 1.5, streak = true})
	if state == WorldSim.STATE_SPECIAL and sim.is_second_special() and _bits.size() < MAX_BITS:
		var behind := -sim.get_player_direction()
		if sim.is_hammer_away():
			_bits.append({at = sim.get_thrown_hammer() + HEIGHT, speed = Vector2.from_angle(randf() * TAU) * 20.0, age = 0, life = 14,
				colour = SPECIAL, size = 2.0, streak = false})
		elif sim.get_weapon() != WorldSim.WEAPON_HAMMER and sim.get_player_timer() >= PlayerView.RUN_STARTS:
			for side: float in [-6.0, 0.0, 6.0]:  # the wind of the run
				_bits.append({at = me + HEIGHT + behind * 8.0 + behind.orthogonal() * side, speed = behind * 60.0, age = 0, life = 10,
					colour = CUT, size = 1.5, streak = true})
	elif state == WorldSim.STATE_SPECIAL and sim.get_weapon() == WorldSim.WEAPON_SCYTHE and _bits.size() < MAX_BITS:
		var angle := _steps * 0.5  # the blade's edge leaves a trail all round
		var edge := me + HEIGHT + Vector2.from_angle(angle) * Vector2(30.0, 18.0)
		_bits.append({at = edge, speed = Vector2.from_angle(angle + PI / 2.0) * 40.0, age = 0, life = 10,
			colour = CUT, size = 1.5, streak = true})
	if state == WorldSim.STATE_DODGE and _steps % 3 == 0:
		dust(me, 2, 30.0)


## Dust where a turnip leaps off and lands, and behind a rolling cask.
func _advance_enemies() -> void:
	var enemies := sim.get_enemies()
	var now := {}
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var id := int(enemies[i])
		var kind := int(enemies[i + 1])
		var state := int(enemies[i + 4])
		var at := Vector2(enemies[i + 2], enemies[i + 3])
		now[id] = state
		var before: int = _states.get(id, state)
		if kind == WorldSim.ENEMY_CASK and state == WorldSim.ENEMY_ACT and _steps % 2 == 0:
			dust(at - Vector2(enemies[i + 5], enemies[i + 6]) * 8.0, 1, 50.0)
		elif kind in [WorldSim.ENEMY_TURNIP, WorldSim.ENEMY_SPUD] and (state == WorldSim.ENEMY_ACT) != (before == WorldSim.ENEMY_ACT):
			dust(at, 5, 50.0)
	_states = now


## The area the swing really reaches.
func _draw_cut() -> void:
	if sim.get_player_state() != WorldSim.STATE_SWING:
		return
	var phase := sim.get_swing_phase()
	if phase <= 1.0 or phase >= 2.6:
		return
	var alpha := 0.85 if phase < 2.0 else 0.85 * (1.0 - (phase - 2.0) / 0.6)
	var arc := sim.get_swing_arc()
	var from := sim.get_player_direction().angle() - PlayerView.swing_side(sim) * arc
	var to := PlayerView.swing_angle(sim)
	var outer := float(sim.get_swing_reach())
	var middle := sim.get_player_position() + HEIGHT
	const PARTS := 20
	for i in PARTS:
		# A crescent: thin where the cut began, thick at the blade.
		var a := lerpf(from, to, i / float(PARTS))
		var b := lerpf(from, to, (i + 1) / float(PARTS))
		var inner_a := outer * lerpf(1.0, 0.55, i / float(PARTS))
		var inner_b := outer * lerpf(1.0, 0.55, (i + 1) / float(PARTS))
		if absf(b - a) < 0.001:
			break
		var colour := Color(OIL_FLAME if sim.is_oiled() else CUT, alpha * (i + 1) / PARTS)
		draw_primitive([middle + Vector2.from_angle(a) * outer, middle + Vector2.from_angle(b) * outer,
			middle + Vector2.from_angle(b) * inner_b], [colour, colour, colour], [])
		if i > 0:
			draw_primitive([middle + Vector2.from_angle(a) * outer, middle + Vector2.from_angle(b) * inner_b,
				middle + Vector2.from_angle(a) * inner_a], [colour, colour, colour], [])


## Spores (R2): a drifting cloud that thins out as its time runs out.
func _draw_clouds() -> void:
	var clouds := sim.get_clouds()
	for i in range(0, clouds.size(), WorldSim.CLOUD_STRIDE):
		var at := Vector2(clouds[i], clouds[i + 1])
		var left := clouds[i + 2]
		var reach := clouds[i + 3]
		var fade := minf(1.0, left * 5.0) * minf(1.0, (1.0 - left) * 12.0)
		for puff in 9:
			var angle := TAU * puff / 9.0 + _steps * 0.01 * (1 if puff % 2 else -1)
			var spot := at + Vector2(cos(angle) * reach * 0.6, sin(angle) * reach * 0.3 - 8.0)
			draw_circle(spot, reach * 0.35 + 2.0 * sin(_steps * 0.05 + puff), Color(SPORES, 0.16 * fade))
		draw_circle(at + Vector2(0, -8), reach * 0.45, Color(SPORES, 0.14 * fade))
		if _steps % 6 == 0 and _bits.size() < MAX_BITS:  # spores drift up out of it
			_bits.append({at = at + Vector2(randf_range(-reach, reach) * 0.7, randf_range(-6.0, 2.0)),
				speed = Vector2(randf_range(-6.0, 6.0), -14.0), age = 0, life = 30, colour = SPORES, size = 1.5})


## Thorns: spines stand out all round Ben while they last.
func _draw_thorns() -> void:
	var left := sim.get_thorns()
	if left <= 0.0:
		return
	var at := sim.get_player_position() + Vector2(0, -7)
	var grown := minf(1.0, (1.0 - left) * 12.0) * minf(1.0, left * 8.0)
	for spine in 12:
		var angle := TAU * spine / 12.0 + sin(_steps * 0.05) * 0.1
		var base := at + Vector2(cos(angle) * 7.0, sin(angle) * 9.0)
		var point := at + Vector2(cos(angle) * (7.0 + 5.0 * grown), sin(angle) * (9.0 + 5.0 * grown))
		draw_line(base, point, THORNS, 2.0)
		draw_rect(Rect2(point - Vector2(0.5, 0.5), Vector2(1, 1)), THORN_TIPS)


## Ward: a ring at Ben's feet while the next blow would be stopped; Counter: a bright ring closing in while he
## stands ready.
func _draw_guard() -> void:
	if sim.get_player_state() == WorldSim.STATE_COUNTER:
		var closing := 1.0 - sim.get_player_progress()
		draw_arc(sim.get_player_position() + Vector2(0, -6), 8.0 + 10.0 * closing, 0.0, TAU, 24, Color(CUT, 0.9), 1.5)
	if not sim.is_guarding():
		return
	var at := sim.get_player_position() + Vector2(0, -2)
	var pulse := 0.5 + 0.5 * sin(_steps * 0.3)
	draw_arc(at, 11.0, 0.0, TAU, 24, Color(WARD, 0.45 + 0.3 * pulse), 1.5)


## Wild: roots curl round the feet of whoever they hold, and sink back as the time runs out.
func _draw_roots(at: Vector2, progress: float, seed_id: int) -> void:
	var grown := minf(1.0, progress * 8.0) * (1.0 - smoothstep(0.8, 1.0, progress))
	draw_set_transform(at, 0.0, Vector2(1.0, 0.4))
	draw_circle(Vector2.ZERO, 13.0 * grown, Color(ROOT_DARK, 0.55))
	draw_set_transform(Vector2.ZERO)
	var height := 16.0 * grown
	for i in 6:
		var angle := TAU * i / 6.0 + seed_id
		var foot := at + Vector2(cos(angle) * 11.0, sin(angle) * 4.0)
		var bend := Vector2(-cos(angle) * 5.0, -height * 0.6)
		var tip := foot + Vector2(-cos(angle) * 8.0, -height)
		draw_polyline([foot, foot + bend, tip], ROOT_DARK, 3.0)
		draw_polyline([foot + Vector2(0, -1), foot + bend, tip], ROOT_LIGHT, 1.0)


func _draw_rope() -> void:
	if sim.get_player_state() not in [WorldSim.STATE_HITCH, WorldSim.STATE_FLY]:
		return
	var from := PlayerView.rope_hand(sim)
	var to := sim.get_hook_position() + HEIGHT
	draw_line(from + Vector2.DOWN, to + Vector2.DOWN, ROPE_DARK, 2.0)
	draw_line(from, to, ROPE, 1.5)
	draw_circle(to, 3.0, ROPE_DARK)
	draw_circle(to, 2.0, Color("d8dee8"))


func _draw_seed_glow() -> void:
	var glow := Lights.texture()
	for i in range(0, _shots.size(), WorldSim.SHOT_STRIDE):
		var at := Vector2(_shots[i + 1], _shots[i + 2]) + HEIGHT
		var colour := RETURNED_SEED if _shots[i + 5] > 0.0 else MillView.FOAM if _shots[i + 6] > 0.0 else HOSTILE_SEED
		var pulse := 0.5 + 0.5 * sin(_steps * 0.28 + _shots[i] * 0.9)
		var radius := Vector2.ONE * lerpf(11.0, 14.0, pulse)
		_glow_layer.draw_texture_rect(glow, Rect2(at - radius, radius * 2.0), false, Color(colour, 0.65))
	if sim.get_player_state() == WorldSim.STATE_CHARGE:  # strength gathers in his hands
		var hand := PlayerView.rope_hand(sim)
		var full := sim.get_charge() >= 1.0
		var special := sim.is_special_ready()  # bigger, and gold
		var size := Vector2.ONE * (lerpf(3.0, 10.0, minf(1.0, sim.get_charge())) + (1.5 * sin(_steps * 0.6) if full else 0.0))
		if special:
			size *= 1.6
		_glow_layer.draw_texture_rect(glow, Rect2(hand - size, size * 2.0), false,
				Color(SPECIAL, 0.95) if special else Color(CUT, 0.9 if full else 0.6))
	if sim.is_oiled():  # a small flame in Ben's hand
		var hand := PlayerView.rope_hand(sim)
		var flicker := Vector2.ONE * (6.0 + 1.5 * sin(_steps * 0.7) + 0.8 * sin(_steps * 1.9))
		_glow_layer.draw_texture_rect(glow, Rect2(hand - flicker, flicker * 2.0), false, Color(OIL_FLAME, 0.8))
	for flash in _flashes:
		var progress := (_steps - int(flash.start)) / float(FLASH_STEPS)
		var radius := Vector2.ONE * lerpf(9.0, 21.0, progress)
		_glow_layer.draw_texture_rect(glow, Rect2(flash.at - radius, radius * 2.0), false,
			Color(flash.colour, 0.95 * (1.0 - progress)))


## The thrown hammer turns over and over, above its shadow.
func _draw_hammer() -> void:
	if not sim.is_hammer_away():
		return
	var at := sim.get_thrown_hammer()
	var art := PlayerView.WEAPONS[WorldSim.WEAPON_HAMMER]
	draw_circle(at, 5.0, Color(0, 0, 0, 0.3))
	draw_set_transform(at + HEIGHT, _steps * 0.55, Vector2.ONE * PlayerView.DETAIL_SCALE)
	draw_texture(art, -art.get_size() / 2.0)
	draw_set_transform(Vector2.ZERO)


## The dash cut: a line of light where he went, from FightFx.dash.
func _draw_dashes() -> void:
	_dashes = _dashes.filter(func(s: Dictionary) -> bool: return _steps - int(s.start) < DASH_STEPS)
	for s in _dashes:
		var left := 1.0 - (_steps - int(s.start)) / float(DASH_STEPS)
		draw_line(s.from + HEIGHT, s.to + HEIGHT, Color(SPECIAL, 0.7 * left), 5.0 * left)
		draw_line(s.from + HEIGHT, s.to + HEIGHT, Color(Color.WHITE, left), 2.0 * left)


func dash(from: Vector2, to: Vector2) -> void:
	_dashes.append({from = from, to = to, start = _steps})


func _draw_seeds() -> void:
	for i in range(0, _shots.size(), WorldSim.SHOT_STRIDE):
		var at := Vector2(_shots[i + 1], _shots[i + 2]) + HEIGHT
		var direction := Vector2(_shots[i + 3], _shots[i + 4])
		var reflected := _shots[i + 5] > 0.0
		var jet := _shots[i + 6] > 0.0
		var colour := RETURNED_SEED if reflected else MillView.FOAM if jet else HOSTILE_SEED
		var tail := direction * (16.0 if reflected else 11.0)
		draw_line(at, at - tail, Color(colour, 0.5), 2.0)
		draw_line(at, at - tail * 0.55, Color(colour, 0.85), 3.0)
		if jet:  # a blob of water with drops behind it
			draw_circle(at, 4.0, Color("2f6f7d"))
			draw_circle(at, 3.0, colour)
			draw_circle(at - Vector2(1, 1), 1.0, Color.WHITE)
			for drop in 3:
				draw_circle(at - direction * (6.0 + drop * 4.0) + direction.orthogonal() * sin(_steps * 0.5 + drop * 2.0) * 2.0,
						1.5 - drop * 0.3, Color(colour, 0.8 - drop * 0.2))
			continue
		draw_texture_rect(SEED, Rect2(at - Vector2(4, 4), Vector2(8, 8)), false,
			Color("b8f5ff") if reflected else Color("ffd0b0"))
		draw_rect(Rect2(at - Vector2(1.5, 1.5), Vector2(2.5, 2.5)), Color("fff3d4"))


func _draw_enemies() -> void:
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		if int(enemies[i + 1]) >= WorldSim.WAVE_KINDS and int(enemies[i + 1]) != WorldSim.ENEMY_SNAIL:  # the Rootmother's health is in the corner, her roots' at the roots
			continue
		var at := Vector2(enemies[i + 2], enemies[i + 3]).round()
		var top := at - Vector2(0, 38 if int(enemies[i + 1]) == WorldSim.ENEMY_CASK else 31)
		if enemies[i + 7] < 1.0:
			draw_rect(Rect2(top - Vector2(9, 0), Vector2(18, 3)), Color("1a1418"))
			draw_rect(Rect2(top - Vector2(8, -1), Vector2(16 * enemies[i + 7], 1)), Color("e0503c"))
		if int(enemies[i + 4]) == WorldSim.ENEMY_WINDUP and int(enemies[i + 11]) == 1:
			_draw_glint(top + Vector2(0, -5))
		if enemies[i + 16] > 0.0 and _steps % 8 == 0 and _bits.size() < MAX_BITS:  # bleeding: drops fall
			_bits.append({at = at + Vector2(randf_range(-4.0, 4.0), -12.0 - randf() * 8.0),
				speed = Vector2(randf_range(-4.0, 4.0), 30.0), age = 0, life = 14, colour = BLOOD, size = 1.5})
		if int(enemies[i + 4]) == WorldSim.ENEMY_ROOTED:
			_draw_roots(at, enemies[i + 8], int(enemies[i]))
		if int(enemies[i + 4]) == WorldSim.ENEMY_STUNNED:
			for star in 3:
				var angle := _steps * 0.12 + star * TAU / 3.0
				draw_rect(Rect2(top + Vector2(cos(angle) * 10.0 - 1, sin(angle) * 3.0 - 5), Vector2(2, 2)), Color("ffe07a"))


## A four-pointed glint: the enemy's aim is fixed, the attack comes now.
func _draw_glint(at: Vector2) -> void:
	var size := 4.0 + 1.5 * sin(_steps * 0.9)
	for axis in [Vector2.RIGHT, Vector2.DOWN]:
		draw_line(at - axis * size, at + axis * size, Color(GLINT, 0.9), 1.0)
	draw_rect(Rect2(at - Vector2.ONE, Vector2(2, 2)), Color.WHITE)
