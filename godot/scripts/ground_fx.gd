class_name GroundFx
extends Node2D
## What lies on the ground under everybody: shadows, and the warnings before an attack.

const WARN := Color(1.0, 0.32, 0.16)
const SHADOW := Color(0.04, 0.07, 0.09, 0.4)
const CASK_LANE := 170.0
const LEAP := 44.0

var sim: WorldSim


func _draw() -> void:
	if sim == null:
		return
	_shadow(sim.get_player_position(), 8.0)
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var kind := int(enemies[i + 1])
		var at := Vector2(enemies[i + 2], enemies[i + 3])
		var radius := float(sim.get_enemy_radius(kind))
		_shadow(at, radius + 2.0)
		if int(enemies[i + 4]) == WorldSim.ENEMY_WINDUP:
			_warn(kind, at, Vector2(enemies[i + 5], enemies[i + 6]).angle(), radius, enemies[i + 8])
	var shots := sim.get_shots()
	for i in range(0, shots.size(), WorldSim.SHOT_STRIDE):
		_shadow(Vector2(shots[i + 1], shots[i + 2]), 4.0)


func _shadow(at: Vector2, radius: float) -> void:
	draw_set_transform(at - Vector2(0, 1), 0.0, Vector2(1.0, 0.45))
	draw_circle(Vector2.ZERO, radius, SHADOW)
	draw_set_transform(Vector2.ZERO)


## The marked area fills up; when it is full, the attack comes.
func _warn(kind: int, at: Vector2, angle: float, radius: float, progress: float) -> void:
	var faint := Color(WARN, 0.16)
	var strong := Color(WARN, 0.4)
	if kind == WorldSim.ENEMY_ONION:
		for side in [-1, 0, 1]:
			draw_set_transform(at, angle + side * deg_to_rad(15.0))
			draw_line(Vector2(10, 0), Vector2(10 + 60 * progress, 0), strong, 2.0)
	else:
		var reach := CASK_LANE if kind == WorldSim.ENEMY_CASK else LEAP
		draw_set_transform(at, angle)
		draw_rect(Rect2(0, -radius, reach, radius * 2.0), faint)
		draw_rect(Rect2(0, -radius, reach * progress, radius * 2.0), strong)
	draw_set_transform(Vector2.ZERO)
