class_name GroundFx
extends Node2D
## What lies on the ground under everybody: footprints, shadows, and the warnings before an attack.

const WARN := Color("bd6950")
const LOCKED := Color("edbd80")  ## the aim is fixed, now roll (or strike first with the sword)
const SHADOW := Color(0.04, 0.07, 0.09, 0.4)
const CASK_LANE := 170.0
const LEAP := 44.0
const PRINT := Color(0.16, 0.2, 0.26)  # wet
const PRINT_STEP := 7.0
const LEAF := Color("6fc24a")
const LEAF_DARK := Color("3d7a2c")
const STEM := Color("4f8a34")
const SOIL := Color("4a3218")

var sim: WorldSim
var player_scale := 1.0
var trails: Array = []  ## of [from, to], in pixels: small wet footprints, two feet, three toes each
var wet := 0.5          ## how dark they are; they dry over the day
var _cracks: Array = []  # of [from, to, age]: the hammer's earthquake, running out and fading
const CRACK := Color(0.1, 0.07, 0.05)
const CRACK_RIM := Color("cfc3a5")
const CRACK_SPEED := 8.0  # pixels per step, as kQuakeSpeed
const CRACK_STEPS := 150


## The hammer's earthquake cracks the floor from `from` to `to`; it runs out as the blow does, then fades.
func crack(from: Vector2, to: Vector2) -> void:
	_cracks.append([from, to, 0])


func _draw() -> void:
	if sim == null:
		return
	for trail: Array in trails:
		_trail(trail[0], trail[1])
	_draw_cracks()
	_shadow(sim.get_player_position(), 8.0 * player_scale)
	_draw_sprouts()  # on the ground, so whoever stands at them is drawn over them
	var walkers := sim.get_walkers()
	for i in range(0, walkers.size(), MapView.WALKER_STRIDE):
		var radius := 7.0 * MapView.CAT_SCALE if char(walkers[i]) == MapView.CAT else 11.0 * MapView.TOWN_ADULT_SCALE
		_shadow(Vector2(walkers[i + 1], walkers[i + 2]), radius)
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var kind := int(enemies[i + 1])
		if kind == WorldSim.ENEMY_SNAG:  # BossView draws the stumps with their shadows
			continue
		var at := Vector2(enemies[i + 2], enemies[i + 3])
		var radius := float(sim.get_enemy_radius(kind))
		_shadow(at, radius + 2.0)
		if int(enemies[i + 4]) == WorldSim.ENEMY_WINDUP:
			_warn(kind, at, Vector2(enemies[i + 5], enemies[i + 6]).angle(), radius, enemies[i + 8],
					int(enemies[i + 11]) == 1)
	var shots := sim.get_shots()
	for i in range(0, shots.size(), WorldSim.SHOT_STRIDE):
		_shadow(Vector2(shots[i + 1], shots[i + 2]), 4.0)


	var pickups := sim.get_pickups()
	for i in range(0, pickups.size(), WorldSim.PICKUP_STRIDE):
		var at := Vector2(pickups[i + 2], pickups[i + 3])
		_shadow(at, 4.0)
		var age := pickups[i + 4]
		var lift := 3.0 + absf(sin(age * 0.2)) * maxf(2.0, 14.0 - age * 0.5)
		var rect := Rect2(at - Vector2(6, 9 + lift), Vector2(12, 12))
		var item := Items.found(pickups[i + 1])
		if item == FarmSim.HEALTH_POTION:
			draw_texture_rect(Items.POTION_ICON, rect, false)
		else:
			draw_texture_rect_region(Items.ICONS, rect, Items.region(item))


func _draw_cracks() -> void:
	for c: Array in _cracks:
		c[2] += 1
		var from: Vector2 = c[0]
		var to: Vector2 = c[1]
		var whole := from.distance_to(to)
		var run := minf(whole, c[2] * CRACK_SPEED)
		var along := (to - from).normalized()
		var side := along.orthogonal()
		var points := PackedVector2Array([from])
		for k in range(6, int(run), 6):  # a zigzag, the same every step
			points.append(from + along * k + side * (2.5 if (k / 6) % 2 == 0 else -2.0))
		points.append(from + along * run)
		var alpha := 1.0 - smoothstep(CRACK_STEPS * 0.6, CRACK_STEPS, c[2])
		var rim := PackedVector2Array()  # broken-up floor along its lower edge catches the light
		for p in points:
			rim.append(p + Vector2(0, 1.5))
		draw_polyline(rim, Color(CRACK_RIM, 0.55 * alpha), 2.0)
		draw_polyline(points, Color(CRACK, 0.9 * alpha), 2.5)
	_cracks = _cracks.filter(func(c: Array) -> bool: return c[2] < CRACK_STEPS)


## Short steps that waddle from side to side.
func _trail(from: Vector2, to: Vector2) -> void:
	var along := (to - from).normalized()
	var side := along.orthogonal()
	var colour := Color(PRINT, wet)
	for i in int(from.distance_to(to) / PRINT_STEP):
		var at := from + along * (i + 0.5) * PRINT_STEP + side * (1.8 if i % 2 == 0 else -1.8)
		draw_set_transform(at, along.angle())
		draw_circle(Vector2.ZERO, 1.5, colour)
		for toe in [-1, 0, 1]:
			draw_circle(Vector2(2.6, toe * 1.4), 0.8, colour)
	draw_set_transform(Vector2.ZERO)


func _shadow(at: Vector2, radius: float) -> void:
	draw_set_transform(at - Vector2(0, 1), 0.0, Vector2(1.0, 0.45))
	draw_circle(Vector2.ZERO, radius, SHADOW)
	draw_set_transform(Vector2.ZERO)


## The marked area fills up until the attack comes. When the aim is fixed, the edge turns gold.
func _warn(kind: int, at: Vector2, angle: float, radius: float, progress: float, locked: bool) -> void:
	var faint := Color(WARN, 0.16)
	var strong := Color(WARN, 0.46)
	var pulse := 0.8 + 0.2 * sin(Engine.get_physics_frames() * 0.35)
	if kind == WorldSim.ENEMY_ONION:
		for side in [-1, 0, 1]:
			var dir := Vector2.from_angle(angle + side * deg_to_rad(15.0))
			var tip := at + dir * (10 + 60 * progress)
			draw_lane(self, at + dir * 10, tip, dir.orthogonal() * 3.0,
					Color(LOCKED, 0.7 * pulse) if locked else strong)
			draw_spark(self, tip, Color(LOCKED if locked else WARN, 0.8), 2.5)
	elif kind == WorldSim.ENEMY_SNAIL:
		var dir := Vector2.from_angle(angle)
		var tip := at + dir * (10 + 90 * progress)
		draw_lane(self, at + dir * 10, tip, dir.orthogonal() * 4.0, Color(LOCKED, 0.7 * pulse) if locked else strong)
		draw_spark(self, tip, Color(LOCKED if locked else WARN, 0.8), 2.5)
	elif kind == WorldSim.ENEMY_PUFFBALL:
		var reach := float(sim.get_burst_reach())
		draw_circle(at, reach, Color(WARN, 0.08))
		draw_circle(at, reach * progress, Color(WARN, 0.14 + 0.1 * progress))
		var ring := PackedVector2Array()
		for k in 41:
			ring.append(at + Vector2.from_angle(TAU * k / 40.0) * reach)
		draw_glow_line(self, ring, Color(LOCKED, 0.62 * pulse) if locked else strong, 1.0)
	else:
		var reach := CASK_LANE if kind == WorldSim.ENEMY_CASK else LEAP
		var dir := Vector2.from_angle(angle)
		var half := dir.orthogonal() * radius
		var end := at + dir * reach
		draw_lane(self, at, end, half, faint)
		draw_lane(self, at, at.lerp(end, progress), half, Color(LOCKED, 0.5 * pulse) if locked else strong)
		draw_flow(self, at, end, half, Color(LOCKED, 0.8) if locked else Color(WARN, 0.55), 1.6 if locked else 0.7)


## Across the lane a glow, bright in the middle and clear past both sides; along it, it fades in
## at the start and out at the far end, so it has no hard edge anywhere.
const _ACROSS := [[-1.6, 0.0, 0.0], [-1.0, 0.28, 0.0], [-0.5, 0.7, 0.15], [-0.12, 1.0, 0.55],
		[0.12, 1.0, 0.55], [0.5, 0.7, 0.15], [1.0, 0.28, 0.0], [1.6, 0.0, 0.0]]  # [offset, alpha, white]

static func draw_lane(canvas: CanvasItem, at: Vector2, end: Vector2, half: Vector2, colour: Color) -> void:
	var length := at.distance_to(end)
	if length < 1.0:
		return
	var fade_in := minf(8.0, length * 0.3) / length
	var fade_out := minf(18.0, length * 0.35) / length
	var along := [[0.0, 0.0], [fade_in, 1.0], [1.0 - fade_out, 1.0], [1.0, 0.0]]
	for a in along.size() - 1:
		for c in _ACROSS.size() - 1:
			var points := PackedVector2Array()
			var colours := PackedColorArray()
			for corner in [[a, c], [a + 1, c], [a + 1, c + 1], [a, c + 1]]:
				var s: Array = along[corner[0]]
				var t: Array = _ACROSS[corner[1]]
				points.append(at.lerp(end, s[0]) + half * t[0])
				colours.append(Color(colour.lerp(Color.WHITE, t[2]), minf(1.0, colour.a * s[1] * t[1] * 1.3)))
			canvas.draw_polygon(points, colours)


## Chevrons drifting along the lane towards where the blow goes; they fade in and out at its ends.
static func draw_flow(canvas: CanvasItem, at: Vector2, end: Vector2, half: Vector2, colour: Color, speed: float) -> void:
	const GAP := 18.0
	var length := at.distance_to(end)
	if length < GAP:
		return
	var dir := (end - at) / length
	var wing := half * 0.55
	var head := dir * minf(4.0, half.length() * 0.6)
	var d := fmod(Engine.get_physics_frames() * speed, GAP)
	while d < length:
		var fade := clampf((d - head.length()) / 10.0, 0.0, 1.0) * minf(1.0, (length - d) / 16.0)
		if fade > 0.0:
			var p := at + dir * d
			draw_glow_line(canvas, PackedVector2Array([p - head + wing, p, p - head - wing]),Color(colour, colour.a * fade), 1.0)
		d += GAP


## A line with a soft halo around a light core.
static func draw_glow_line(canvas: CanvasItem, points: PackedVector2Array, colour: Color, width: float) -> void:
	canvas.draw_polyline(points, Color(colour, colour.a * 0.12), width + 6.0)
	canvas.draw_polyline(points, Color(colour, colour.a * 0.22), width + 3.5)
	canvas.draw_polyline(points, Color(colour, colour.a * 0.45), width + 1.5)
	canvas.draw_polyline(points, Color(colour.lerp(Color.WHITE, 0.45), colour.a), width)


## A small soft point of light.
static func draw_spark(canvas: CanvasItem, at: Vector2, colour: Color, radius: float) -> void:
	canvas.draw_circle(at, radius * 1.8, Color(colour, colour.a * 0.15))
	canvas.draw_circle(at, radius, Color(colour, colour.a * 0.35))
	canvas.draw_circle(at, radius * 0.45, Color(colour.lerp(Color.WHITE, 0.6), colour.a))


## Seedling: a sprout pushes up, sways, snaps at what it bites, and droops as it wilts.
func _draw_sprouts() -> void:
	var sprouts := sim.get_sprouts()
	for i in range(0, sprouts.size(), WorldSim.SPROUT_STRIDE):
		var at := Vector2(sprouts[i], sprouts[i + 1]).round()
		var grown := sprouts[i + 2]
		var left := sprouts[i + 3]
		var wilt := 1.0 - smoothstep(0.0, 0.15, left)  # the last of its life
		var height := (4.0 + 8.0 * grown) * (1.0 - 0.5 * wilt)
		var sway := sin(Engine.get_physics_frames() * 0.12 + at.x) * 1.5 + wilt * 4.0
		if sprouts[i + 4] > 0.0:
			sway += 3.0  # it lunges
		draw_set_transform(at, 0.0, Vector2(1.0, 0.4))
		draw_circle(Vector2.ZERO, 5.0, Color(SOIL, 0.6))  # the soil it broke
		draw_set_transform(Vector2.ZERO)
		var tip := at + Vector2(sway, -height)
		var leaf := Color(LEAF.lerp(Color("a89a4a"), wilt), 1.0)
		draw_polyline([at, at + Vector2(sway * 0.4, -height * 0.5), tip], STEM, 2.0)
		if grown >= 1.0:
			# Two leaves like jaws at the top.
			var open := 0.4 + 0.3 * absf(sin(Engine.get_physics_frames() * 0.2 + at.y))
			for side in [-1.0, 1.0]:
				var end := tip + Vector2.from_angle(-PI / 2.0 + side * open) * 6.0
				draw_colored_polygon([tip, tip + (end - tip) * 0.5 + Vector2(side * 2.0, 0), end], leaf)
				draw_line(tip, end, LEAF_DARK, 1.0)
		else:
			draw_circle(tip, 1.5 + grown, leaf)
