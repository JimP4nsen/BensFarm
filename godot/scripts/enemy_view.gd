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
## By WorldSim.ENEMY_* kind. BossView handles the Rootmother's articulated roots.
const SHEETS := [preload("res://art/turnip.png"), preload("res://art/cask.png"), preload("res://art/onion.png"),
	preload("res://art/puffball.png"), preload("res://art/spud.png"), null, preload("res://art/rootmother.png"), null, null, null,
	preload("res://art/snail.png")]
const WHEEL_RADIUS := 23.0  # of the rolling cask, in pixels of its sheet

var health := 1.0
var ground_position := Vector2.ZERO  ## Feet stay on the ground while the sprite lifts or rotates.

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
	if health_now < health and _kind == WorldSim.ENEMY_ROOTMOTHER:
		_flash = 40  # she lost a root for good: she flinches for a while
	health = health_now
	_flash = maxi(0, _flash - 1)

	ground_position = at.round()
	position = ground_position
	offset = Vector2(-_size.x / 2.0, -_size.y)
	rotation = 0.0
	scale = Vector2.ONE * DETAIL_SCALE
	flip_h = direction.x < 0.0
	var glow := 0.0
	if _kind == WorldSim.ENEMY_ROOTMOTHER:
		visible = health_now > 0.25
		glow = _show_rootmother(state, progress)
		_material.set_shader_parameter("colour", Color.WHITE if _flash > 34 else Color("ff5a2a"))
		_material.set_shader_parameter("amount", 0.8 if _flash > 34 else glow)
		return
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
			if _kind == WorldSim.ENEMY_SNAIL and state == WorldSim.ENEMY_STAGGER:
				frame = STAND  # only on its back is it open
		WorldSim.ENEMY_RECOVER:
			# Deflated, or with the lid down: the moment to hit back.
			frame = HURT if _kind in [WorldSim.ENEMY_PUFFBALL, WorldSim.ENEMY_SPUD] else STAND
		_:
			frame = STAND
	if _flash > 0 and state != WorldSim.ENEMY_ACT:  # squashed by the blow, springing back
		scale *= Vector2(1.0 + 0.035 * _flash, 1.0 - 0.03 * _flash)
	_material.set_shader_parameter("colour", Color.WHITE if _flash > 0 else Color("ff5a2a"))
	_material.set_shader_parameter("amount", 0.9 if _flash > 0 else glow)


## She breathes slowly, flares up before a shove, and flinches when a root burns away. Returns the glow.
## In her final phase (half of her roots gone) she glows a little all the time.
func _show_rootmother(state: int, progress: float) -> float:
	var angry := 0.12 if health <= 0.5 else 0.0
	frame = STAND if _steps % 70 < 35 else WALK
	match state:
		WorldSim.ENEMY_EMERGE:
			scale.y = DETAIL_SCALE * maxf(0.05, progress)
		WorldSim.ENEMY_WINDUP:
			frame = WINDUP
			position.x += 1 if _steps % 4 < 2 else -1
			return angry + 0.4 * progress
		WorldSim.ENEMY_ACT, WorldSim.ENEMY_RECOVER:
			frame = ATTACK if state == WorldSim.ENEMY_ACT or progress < 0.4 else STAND
	if _flash > 0:
		frame = HURT
	return angry
