class_name EnemyView
extends Sprite2D
## Shows one enemy. Sheets have five frames looking right: standing, walking, winding up,
## attacking, hurt.

const FRAMES := 5
const STAND := 0
const WALK := 1
const WINDUP := 2
const ATTACK := 3
const HURT := 4
const DETAIL_SCALE := 0.5
const FLASH := preload("res://shaders/flash.gdshader")
## By WorldSim.ENEMY_* kind.
const SHEETS := [preload("res://art/turnip.png"), preload("res://art/cask.png"), preload("res://art/onion.png"),
	preload("res://art/puffball.png"), preload("res://art/spud.png")]
const WHEEL_RADIUS := 23.0  # of the rolling cask, in pixels of its sheet

var health := 1.0

var _kind: int
var _flash := 0
var _steps := 0
var _size: Vector2
var _material := ShaderMaterial.new()


func _init(kind: int) -> void:
	_kind = kind
	texture = SHEETS[kind]
	hframes = FRAMES
	centered = false
	_size = Vector2(texture.get_width() / float(FRAMES), texture.get_height())
	_material.shader = FLASH
	material = _material


## Called once per physics step.
func show_state(at: Vector2, state: int, direction: Vector2, health_now: float, progress: float) -> void:
	_steps += 1
	if health_now < health:
		_flash = 6
	health = health_now
	_flash = maxi(0, _flash - 1)

	position = at.round()
	offset = Vector2(-_size.x / 2.0, -_size.y)
	rotation = 0.0
	scale = Vector2.ONE * DETAIL_SCALE
	flip_h = direction.x < 0.0
	var glow := 0.0
	match state:
		WorldSim.ENEMY_EMERGE:
			frame = STAND
			scale.y = DETAIL_SCALE * maxf(0.05, progress)
		WorldSim.ENEMY_CHASE:
			frame = WALK if _steps % 16 < 8 else STAND
		WorldSim.ENEMY_WINDUP:
			frame = WINDUP
			position.x += 1 if _steps % 4 < 2 else 0
			glow = 0.35 * progress
			if _kind == WorldSim.ENEMY_PUFFBALL:
				scale *= 1.0 + 0.3 * progress
		WorldSim.ENEMY_ACT:
			frame = ATTACK
			if _kind == WorldSim.ENEMY_TURNIP:
				offset.y -= 22.0 * sin(progress * PI)
			elif _kind == WorldSim.ENEMY_CASK:
				# Turns around the middle of the wheel.
				offset.y = WHEEL_RADIUS + 2.0 - _size.y
				position.y -= WHEEL_RADIUS * DETAIL_SCALE
				flip_h = false
				rotation = _steps * 0.35 * (-1.0 if direction.x < 0.0 else 1.0)
		WorldSim.ENEMY_STAGGER, WorldSim.ENEMY_STUNNED, WorldSim.ENEMY_HOOKED:
			frame = HURT
			rotation = 0.12 * sin(_steps * 0.5)
		WorldSim.ENEMY_RECOVER:
			# Deflated, or with the lid down: the moment to hit back.
			frame = HURT if _kind in [WorldSim.ENEMY_PUFFBALL, WorldSim.ENEMY_SPUD] else STAND
		_:
			frame = STAND
	_material.set_shader_parameter("colour", Color.WHITE if _flash > 0 else Color("ff5a2a"))
	_material.set_shader_parameter("amount", 0.9 if _flash > 0 else glow)
