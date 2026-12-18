class_name BossView
extends Node2D
## The roots of the Rootmother, and of the snags in the cellar floor, bend and stretch across the floor, under everybody.
## Before a root comes down the floor shows where: a band that follows Ben while the root does,
## and turns bright and still once it no longer follows. Before a sweep, the arc it will sweep.

const BARK := preload("res://art/root.png")
const CLAW := preload("res://art/root_tip.png")
const FIRE := preload("res://art/root_burning.png")
const STUMP := preload("res://art/stump.png")
const SNAGS := preload("res://art/snags.png")
const SNAG_FRAME := Vector2(48, 32)
const SAP := Color("efe3b0")
const WARN := Color("ff5a2a")
const FLAMES := [Color("d8461c"), Color("ffb547"), Color("fff0a8")]
const BARK_DARK := Color("2e201b")
const BARK_LIGHT := Color("b17842")
const WICKER_TINT := Color(1.10, 1.36, 1.10)
const SPROUT := Color("80a952")
const THICK := 7.0  # at the root's base, in pixels of the simulation
const REAR := 26.0  # how high a rising root rears its tip
const BARK_LENGTH := 16.0
const SOCKET_HEIGHT := 22.0  # above the floor anchors, inside the wicker
const FIRE_FRAME := Vector2(32, 24)
const SNAG_SOCKET := Vector2(0, -7)  # where a snag's root leaves its stump

## A root stopped following Ben: the band on the floor is now where it comes down (the sound for it is Main's).
signal locked(at: Vector2)

var sim: WorldSim

var _steps := 0
var _pat_at := Vector2.ZERO
var _pat_until := 0
var _revealed_basket := Vector2.ZERO
var _stumps := []  # of [foot, braided], read from the map once
var _braided := false
var _locked := {}  # ids of roots whose aim was locked in the last step


func reveal_basket(at: Vector2) -> void:
	_revealed_basket = at
	queue_redraw()


func pat_embers(at: Vector2) -> void:
	_pat_at = at
	_pat_until = _steps + 34


func _ready() -> void:
	# Mirror the bark tile at each repeat so its edges share the same grain.
	texture_repeat = CanvasItem.TEXTURE_REPEAT_MIRROR


## Called once per physics step.
func advance() -> void:
	_steps += 1
	var enemies := sim.get_enemies()
	var now := {}
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		if int(enemies[i + 1]) == WorldSim.ENEMY_ROOT and int(enemies[i + 4]) == WorldSim.ENEMY_WINDUP \
				and int(enemies[i + 11]) == 1:
			now[int(enemies[i])] = true
			if not _locked.has(int(enemies[i])):
				locked.emit(Vector2(enemies[i + 2], enemies[i + 3]))
	_locked = now
	queue_redraw()


func _draw() -> void:
	if sim == null:
		return
	if _stumps.is_empty():
		_find_stumps()
	var enemies := sim.get_enemies()
	_draw_stumps(enemies)
	var basket_x := NAN
	var paired := sim.get_boss().x == 2 or _braided
	var pat_id := -1
	var closest := INF
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var kind := int(enemies[i + 1])
		if kind == WorldSim.ENEMY_ROOTMOTHER:
			basket_x = enemies[i + 2]
		if _steps < _pat_until and kind == WorldSim.ENEMY_ROOT and int(enemies[i + 4]) == WorldSim.ENEMY_CHASE:
			var distance := _pat_at.distance_to(Vector2(enemies[i + 2], enemies[i + 3]))
			if distance < closest:
				closest = distance
				pat_id = int(enemies[i])
	if is_nan(basket_x) and _revealed_basket != Vector2.ZERO:
		_draw_wicker(_revealed_basket)
		_draw_spoils(_revealed_basket)
		return
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var kind := int(enemies[i + 1])
		var at := Vector2(enemies[i + 2], enemies[i + 3])
		var state := int(enemies[i + 4])
		var point := Vector2(enemies[i + 14], enemies[i + 15])
		if kind == WorldSim.ENEMY_ROOTMOTHER and enemies[i + 7] <= 0.25:
			_draw_vegetable(at, point, state, enemies[i + 8])
		if kind != WorldSim.ENEMY_ROOT:
			continue
		var socket := SNAG_SOCKET if is_nan(basket_x) else Vector2((basket_x - at.x) * 0.34, -SOCKET_HEIGHT)
		if int(enemies[i]) == pat_id:
			var reach := sin((_pat_until - _steps) / 34.0 * PI)
			_body(at, socket, at.direction_to(_pat_at), lerpf(enemies[i + 9], minf(60.0, closest), reach),
					pat_id, reach * 9.0)
			continue
		_draw_root(int(enemies[i]), at, socket, state, Vector2(enemies[i + 5], enemies[i + 6]).normalized(),
				enemies[i + 7], enemies[i + 8], enemies[i + 9], int(enemies[i + 10]), int(enemies[i + 11]),
				Vector2(enemies[i + 12], enemies[i + 13]), paired)
		if state == WorldSim.ENEMY_WINDUP and point != Vector2.ZERO:
			draw_arc(point, 8.0, 0.0, TAU, 16, SAP, 1.0)
	# Draw the knot over both limbs, independent of their order in the simulation.
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		if int(enemies[i + 4]) != WorldSim.ENEMY_TANGLED:
			continue
		var point := Vector2(enemies[i + 14], enemies[i + 15])
		if point != Vector2.ZERO:
			_draw_knot(point, enemies[i + 10] > 0.0, enemies[i + 7])


func _draw_root(id: int, at: Vector2, socket: Vector2, state: int, dir: Vector2, health: float, progress: float, length: float,
		fire: int, detail: int, coals: Vector2, paired: bool) -> void:
	var sway := sin(_steps * 0.05 + id) * 0.12
	match state:
		WorldSim.ENEMY_EMERGE:
			_body(at, socket, dir.rotated(sway), length * progress, id)
		WorldSim.ENEMY_CHASE:
			_body(at, socket, dir.rotated(sway), length, id)
		WorldSim.ENEMY_WINDUP:
			_warn_line(at, dir, length, progress, detail == 1)
			if coals != Vector2.ZERO:
				_coal_sparks(coals)
			var lift := REAR * minf(1.0, progress * 1.5)
			if paired:
				var braid := dir.orthogonal() * 4.0
				_body(at + braid, socket - braid, dir, 30.0, id + 7, lift)
			_body(at, socket, dir, 30.0, id, lift,
					1.0 if detail == 1 and _steps % 4 < 2 else 0.0)
		WorldSim.ENEMY_ACT:
			_body(at, socket, dir, length, id, REAR * (1.0 - progress))
		WorldSim.ENEMY_PINNED, WorldSim.ENEMY_TANGLED:
			var shake := Vector2(1, 0) * sin(_steps * 0.8) if state == WorldSim.ENEMY_TANGLED else Vector2.ZERO
			var braid := dir.orthogonal() * 4.0
			_body(at + shake + braid, socket - shake - braid, dir, length, id + 7)
			_body(at + shake, socket - shake, dir, length, id, 0.0, 0.0, false, 1.0, fire, coals)
		WorldSim.ENEMY_RECOVER:
			_body(at, socket, dir, length, id, 0.0, 0.0, true, 1.0, fire, coals)
			_health(at + dir * length * 0.5, health)
		WorldSim.ENEMY_SWEEP:
			var arc := sim.get_sweep_arc() * detail
			if progress < 1.0:
				_warn_arc(at, dir, length, arc, progress)
				var shiver := Vector2(1, 0) * (1.0 if _steps % 4 < 2 else -1.0) * progress
				_body(at + shiver, socket - shiver, dir, length, id, 0.0, 0.0, true, 1.0, fire, coals)
				_health(at + dir * length * 0.5, health)
			else:
				for ghost in [2, 1]:  # where it just was
					_body(at, socket, dir.rotated(-arc / 12.0 * ghost), length, id, 4.0, 0.0, false, 0.35 / ghost)
				_body(at, socket, dir, length, id, 4.0, 0.0, false, 1.0, fire, coals)
		WorldSim.ENEMY_REGROW:
			draw_set_transform(at + socket, (-socket).angle())
			draw_texture_rect(STUMP, Rect2(0, -6, socket.length(), 12), false)
			draw_set_transform(Vector2.ZERO)
			if length > 0.0:
				var tip := _body(at, socket, dir, length, id)
				draw_line(tip, tip + dir.rotated(-0.9) * 5.0, SPROUT, 2.0)
				draw_line(tip, tip + dir.rotated(0.9) * 5.0, SPROUT, 2.0)
				var shoot := at + dir * length * 0.55
				draw_line(shoot, shoot + dir.rotated(-1.3) * minf(length, 8.0), SPROUT, 2.0)


func _find_stumps() -> void:
	var size := sim.get_map_size()
	for y in size.y:
		for x in size.x:
			var tile := sim.get_tile(x, y)
			if tile == "^" or tile == "=":
				_stumps.append([Vector2((x + 0.5) * MapView.TILE, (y + 1) * MapView.TILE), tile == "="])
				_braided = _braided or tile == "="
	if _stumps.is_empty():
		_stumps.append(null)  # looked: there are none


## The stumps the snags grow from; charred once their roots have burned away.
func _draw_stumps(enemies: PackedFloat32Array) -> void:
	for stump in _stumps:
		if stump == null:
			continue
		var foot: Vector2 = stump[0]
		var alive := false
		for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
			if int(enemies[i + 1]) != WorldSim.ENEMY_SNAG:
				continue
			alive = alive or stump[1] or Vector2(enemies[i + 2], enemies[i + 3]).distance_to(foot) < 2.0
		draw_set_transform(foot + Vector2(0, -1), 0.0, Vector2(1.0, 0.45))
		draw_circle(Vector2.ZERO, 11.0, Color(0.05, 0.04, 0.04, 0.45))
		draw_set_transform(Vector2.ZERO)
		var frame := (2 if stump[1] else 0) + (0 if alive else 1)
		var region := Rect2(frame * SNAG_FRAME.x, 0, SNAG_FRAME.x, SNAG_FRAME.y)
		var size := SNAG_FRAME * MapView.DETAIL_SCALE
		draw_texture_rect_region(SNAGS, Rect2(foot - Vector2(size.x * 0.5, size.y), size), region)


## A root from its socket in the basket along the lash path, tapering to a claw.
## lift raises the tip off the floor; flash and alpha whiten or fade it; open: it can be cut now.
func _body(at: Vector2, socket: Vector2, dir: Vector2, length: float, id: int, lift := 0.0, flash := 0.0,
		open := false, alpha := 1.0, fire := 0, coals := Vector2.ZERO) -> Vector2:
	if length <= 1.0:
		return at
	const PARTS := 10
	var side := dir.orthogonal()
	var points := PackedVector2Array()
	var widths := PackedFloat32Array()
	for k in PARTS + 1:
		var t := k / float(PARTS)
		var bend := sin(t * 7.0 + id * 1.7) * 2.5 * t
		var along := length * t
		var shoulder := 1.0 - smoothstep(0.0, BARK_LENGTH, along)
		var join := socket * shoulder
		points.append(at + dir * along + join + side * bend + Vector2.UP * lift * t * t)
		widths.append(maxf(2.0, THICK * (1.0 - t * 0.7)) + shoulder * 6.0)
	if lift > 0.0:  # its shadow on the floor
		draw_line(at, at + dir * length, Color(0.07, 0.05, 0.06, 0.35 * alpha), THICK)
	var tint := WICKER_TINT + Color(flash, flash, flash, 0.0)
	tint.a = alpha
	var edges := PackedVector2Array()
	for k in PARTS + 1:
		var tangent := points[mini(k + 1, PARTS)] - points[maxi(k - 1, 0)]
		edges.append(tangent.normalized().orthogonal() * (widths[k] + 2.0) * 0.5)
	if open:  # the cuttable edge fades into the wicker
		var outline := PackedVector2Array()
		for k in PARTS + 1:
			var glow := 1.6 * smoothstep(0.0, BARK_LENGTH, length * k / PARTS)
			outline.append(edges[k] + edges[k].normalized() * glow)
		var pulse := Color(SAP, (0.35 + 0.25 * sin(_steps * 0.25)) * alpha)
		for k in PARTS:
			draw_primitive([points[k] - outline[k], points[k + 1] - outline[k + 1],
					points[k + 1] + outline[k + 1], points[k] + outline[k]], [pulse], [])
	var u := 0.0
	for k in PARTS:
		var next_u := u + points[k].distance_to(points[k + 1]) / BARK_LENGTH
		draw_primitive([points[k] - edges[k], points[k + 1] - edges[k + 1],
				points[k + 1] + edges[k + 1], points[k] + edges[k]],
				[tint], [Vector2(u, 0), Vector2(next_u, 0), Vector2(next_u, 1), Vector2(u, 1)], BARK)
		u = next_u
	var tip := points[PARTS]
	draw_set_transform(tip, (tip - points[PARTS - 1]).angle())
	draw_texture_rect(CLAW, Rect2(-3, -3, 10, 6), false, tint)
	draw_set_transform(Vector2.ZERO)
	if fire > 0:
		_burn(points, fire, coals)
	return tip


## Flames all along a root that caught fire at a brazier.
func _burn(points: PackedVector2Array, fire: int, coals: Vector2) -> void:
	for k in range(1, points.size() - 1):
		var base := points[k]
		var age := fire - base.distance_to(coals) * 0.19
		if age <= 0.0:
			continue
		var height := (8.0 + 3.0 * sin(_steps * 0.45 + k * 1.3)) * minf(1.0, age / 7.0)
		var frame := 0 if (_steps + k * 3) % 12 < 6 else 1
		draw_texture_rect_region(FIRE, Rect2(base - Vector2(7, height), Vector2(14, height + 1)),
				Rect2(Vector2(frame * FIRE_FRAME.x, 0), FIRE_FRAME))


## Where a lash will come down. While the root still follows Ben, faint; once it no longer does, bright.
func _warn_line(at: Vector2, dir: Vector2, length: float, progress: float, locked: bool) -> void:
	var half := dir.orthogonal() * sim.get_lash_width()
	var end := at + dir * length
	var alpha := 0.1 + 0.2 * progress
	if locked:
		alpha = 0.35 if _steps % 6 < 3 else 0.22
	draw_colored_polygon([at + half, end + half, end - half, at - half], Color(WARN, alpha))
	if locked:
		draw_polyline([at + half, end + half, end - half, at - half], Color(WARN, 0.8), 1.0)


## The arc a sweep will go over.
func _warn_arc(at: Vector2, dir: Vector2, length: float, arc: float, progress: float) -> void:
	const PARTS := 12
	var points := PackedVector2Array([at])
	for k in PARTS + 1:
		points.append(at + dir.rotated(arc * k / PARTS) * length)
	draw_colored_polygon(points, Color(WARN, 0.08 + 0.2 * progress))
	draw_polyline(points.slice(1), Color(WARN, 0.3 + 0.4 * progress), 1.0)


func _health(at: Vector2, health: float) -> void:
	if health >= 1.0:
		return
	var top := at + Vector2(0, -14)
	draw_rect(Rect2(top - Vector2(9, 0), Vector2(18, 3)), Color("1a1418"))
	draw_rect(Rect2(top - Vector2(8, -1), Vector2(16 * health, 1)), Color("e0503c"))

func _coal_sparks(at: Vector2) -> void:
	draw_arc(at, 11.0, 0.0, TAU, 16, FLAMES[1], 1.0)
	for k in 5:
		var age := float((_steps + k * 5) % 23) / 23.0
		draw_circle(at + Vector2((k - 2) * (1.0 + age), -age * 19.0), 1.5 - age, FLAMES[k % 3])


func _draw_knot(at: Vector2, burning: bool, health: float) -> void:
	var pulse := 1.0 + 0.12 * sin(_steps * 0.24)
	draw_circle(at, 13.0, BARK_DARK)
	for k in 3:
		draw_arc(at, 9.0 + k, k * 2.0, k * 2.0 + 2.5, 9, BARK_LIGHT, 2.0)
	draw_circle(at, 6.0 * pulse, FLAMES[2] if burning else SPROUT)
	if burning:
		_coal_sparks(at)
		_health(at + Vector2(0, -4), health)


func _draw_wicker(basket: Vector2) -> void:
	for k in 7:
		var chip := basket + Vector2((k - 3) * 11, -7.0 + sin(k * 3.0) * 7.0)
		draw_line(chip, chip + Vector2(7, -9 if k % 2 == 0 else 6), BARK_DARK, 6.0)
		draw_line(chip, chip + Vector2(7, -9 if k % 2 == 0 else 6), BARK_LIGHT, 2.0)

func _draw_spoils(basket: Vector2) -> void:
	var wood := basket + Vector2(-14, 8)
	draw_line(wood + Vector2(-9, 3), wood + Vector2(9, -4), BARK_DARK, 8.0)
	draw_line(wood + Vector2(-7, 2), wood + Vector2(8, -4), BARK_LIGHT, 4.0)
	draw_line(wood, wood + Vector2(-3, -8), SPROUT, 2.0)
	draw_circle(wood + Vector2(-5, -8), 3.0, SPROUT)
	draw_set_transform(basket + Vector2(13, 9), 0.18)
	draw_rect(Rect2(-8, -10, 16, 20), BARK_DARK)
	draw_rect(Rect2(-7, -9, 14, 18), SAP)
	for k in 4:
		draw_line(Vector2(-4, k * 3 - 6), Vector2(4 - k % 2 * 3, k * 3 - 6), BARK_LIGHT, 1.0)
	draw_set_transform(Vector2.ZERO)


func _draw_vegetable(basket: Vector2, at: Vector2, state: int, progress: float) -> void:
	_draw_wicker(basket)
	var soil := basket + Vector2(0, 28)
	draw_rect(Rect2(soil - Vector2(15, 3), Vector2(30, 7)), BARK_DARK)
	if state == WorldSim.ENEMY_BURIED:
		draw_arc(soil, 12.0 + progress * 12.0, 0.0, TAU, 20, Color(SAP, progress * 0.75), 1.0)
		return
	var uprooted := state == WorldSim.ENEMY_UPROOTED
	var rise := 1.0 if uprooted else progress if state == WorldSim.ENEMY_UPROOTING else 0.0
	var center := at + Vector2(0, -8.0 - sin(rise * PI) * 17.0)
	draw_set_transform(center, PI if uprooted else -rise * 0.7)
	draw_circle(Vector2.ZERO, 12.0 + rise * 3.0, BARK_DARK)
	draw_circle(Vector2(0, -2), 10.0 + rise * 3.0, Color("f6ddbc"))
	draw_colored_polygon([Vector2(-6, 6), Vector2(8, 6), Vector2(0, 17)], Color("d8a482"))
	for side in [-1, 1]:
		var leaf_tip := Vector2(side * 13, -25 - sin(_steps * 0.18) * 2)
		draw_colored_polygon([Vector2(0, -8), Vector2(side * 13, -15), leaf_tip,
				Vector2(side * 4, -24)], Color("a6cb5b"))
		draw_line(Vector2(0, -9), leaf_tip, Color("507a42"), 2.0)
		draw_line(Vector2(side * 3, -4), Vector2(side * 8, -6), BARK_DARK, 2.0)
	draw_set_transform(Vector2.ZERO)
	if state == WorldSim.ENEMY_CHASE:
		draw_rect(Rect2(soil - Vector2(17, 1), Vector2(34, 8)), BARK_DARK)
		draw_line(soil + Vector2(-14, 0), soil + Vector2(14, 0), BARK_LIGHT, 2.0)
