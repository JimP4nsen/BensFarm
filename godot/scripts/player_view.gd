class_name PlayerView
extends Sprite2D
## One row per facing (WorldSim.FACING_*), four columns of walking.

const WALK_FPS := 8.0

var _walked := 0.0


func _init() -> void:
	texture = preload("res://art/player.png")
	hframes = 4
	vframes = 4
	centered = false
	offset = -Vector2(texture.get_size().x / hframes / 2.0, texture.get_size().y / vframes)
	scale = Vector2.ONE * 0.5


## Called once per physics step.
func show_state(feet: Vector2, facing: int, moving: bool) -> void:
	position = feet.round()
	_walked = _walked + WALK_FPS / Engine.physics_ticks_per_second if moving else 0.0
	frame_coords = Vector2i(int(_walked) % 4, facing)
