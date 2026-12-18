class_name GroundFx
extends Node2D
## What lies on the ground under everybody: footprints, shadows, and the warnings before an attack.

const WARN := Color(1.0, 0.32, 0.16)
const LOCKED := Color(1.0, 0.93, 0.7)  ## the last moment: the aim is fixed, now roll (or strike first with the sword)
const SHADOW := Color(0.04, 0.07, 0.09, 0.4)
const CASK_LANE := 170.0
const LEAP := 44.0
const PRINT := Color(0.16, 0.2, 0.26)  # wet
const PRINT_STEP := 7.0

var sim: WorldSim
var trails: Array = []  ## of [from, to], in pixels: small wet footprints, two feet, three toes each
var wet := 0.5          ## how dark they are; they dry over the day


func _draw() -> void:
	if sim == null:
		return
	for trail: Array in trails:
		_trail(trail[0], trail[1])
	_shadow(sim.get_player_position(), 8.0)
	var walkers := sim.get_walkers()
	for i in range(0, walkers.size(), MapView.WALKER_STRIDE):
		_shadow(Vector2(walkers[i + 1], walkers[i + 2]), 7.0 if char(walkers[i]) == MapView.CAT else 11.0)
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
		draw_texture_rect_region(Items.ICONS, Rect2(at - Vector2(6, 9 + lift), Vector2(12, 12)),
				Items.region(Items.found(pickups[i + 1])))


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


## The marked area fills up; when it is full, the attack comes. In the last steps, when the aim is fixed,
## its edge flickers bright.
func _warn(kind: int, at: Vector2, angle: float, radius: float, progress: float, locked: bool) -> void:
	var faint := Color(WARN, 0.16)
	var strong := Color(WARN, 0.4)
	var edge := Color(LOCKED, 0.55 + 0.35 * sin(Time.get_ticks_msec() * 0.04)) if locked else Color(WARN, 0.0)
	if kind == WorldSim.ENEMY_ONION:
		for side in [-1, 0, 1]:
			draw_set_transform(at, angle + side * deg_to_rad(15.0))
			draw_line(Vector2(10, 0), Vector2(10 + 60 * progress, 0), edge if locked else strong, 2.0)
	elif kind == WorldSim.ENEMY_PUFFBALL:
		var reach := float(sim.get_burst_reach())
		draw_circle(at, reach, faint)
		draw_circle(at, reach * progress, strong)
		draw_arc(at, reach, 0.0, TAU, 40, edge if locked else strong, 1.5 if locked else 1.0)
	else:
		var reach := CASK_LANE if kind == WorldSim.ENEMY_CASK else LEAP
		draw_set_transform(at, angle)
		draw_rect(Rect2(0, -radius, reach, radius * 2.0), faint)
		draw_rect(Rect2(0, -radius, reach * progress, radius * 2.0), strong)
		if locked:
			draw_rect(Rect2(0, -radius, reach, radius * 2.0), edge, false, 1.0)
	draw_set_transform(Vector2.ZERO)
