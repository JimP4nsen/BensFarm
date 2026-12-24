class_name PlayerView
extends Node2D
## Shows Ben. Walking: one row per facing (WorldSim.FACING_*), four columns. Fighting: ben_fight.png
## with the same rows and the columns POSE_*. The weapon is a sprite of its own in his hands.

const WALK_FPS := 8.0
const BODY := preload("res://art/player.png")
const EMPTY_HANDS := preload("res://art/ben_walk.png")
const FIGHT := preload("res://art/ben_fight.png")
const POUR := preload("res://art/ben_pour.png")
## By WorldSim.WEAPON_*. All lie to the right, held at (8, 24).
const WEAPONS := [preload("res://art/scythe.png"), preload("res://art/hammer.png"), preload("res://art/sword.png"),
	preload("res://art/spear.png")]
## How far the spear goes forward out of his hands as it strikes, in pixels of the map.
const THRUST := 9.0
const WALK_FRAMES := Vector2i(4, 4)
const FIGHT_FRAMES := Vector2i(18, 4)
const POUR_FRAMES := Vector2i(3, 4)
const POSE_SIZE := Vector2(96, 96)
const DETAIL_SCALE := 0.5

## Columns of ben_fight.png. A swing has three: pull back, strike, follow through.
const POSE_SWING := 0
const POSE_BIG_SWING := 6
const POSE_CHARGE := 9
const POSES_ROLL := [10, 11, 12, 11, 13]
const POSE_HURT := 14
const POSE_THROW := 15
const POSE_FLY := 16
const POSE_DOWN := 17
const POUR_STEPS := 24
const POUR_LIFT_STEPS := 5
const POUR_LOWER_STEPS := 7
## Spout in pixels of the frame, per facing, for the two pouring poses.
const POUR_SPOUTS := [
	[Vector2(63, 74), Vector2(63, 81)],
	[Vector2(22, 68), Vector2(24, 78)],
	[Vector2(21, 69), Vector2(21, 78)],
	[Vector2(73, 67), Vector2(73, 77)],
]
const FALL_STEPS := 12  # from the last hit until he lies on the ground

## The specials: how high the spear's vault lifts him, in pixels of the map; how often the whirlwind turns him.
const VAULT_HEIGHT := 18.0
const QUAKE_RAISED := 16.0 / 50.0  # the hammer is up for this share of the quake (kQuakeWindup of kQuakeSteps)
const WHIRL_TURN_STEPS := 3
const RUN_STARTS := 6  # steps into the dash cut and the skewer: until then he gathers himself
const SPIN := [WorldSim.FACING_DOWN, WorldSim.FACING_RIGHT, WorldSim.FACING_UP, WorldSim.FACING_LEFT]
## Where the weapon is held, in pixels of the frame: per facing, columns 1 to 10.
const HANDS := [
	[Vector2(34, 65), Vector2(46, 58), Vector2(68, 55), Vector2(62, 64), Vector2(36, 60),
		Vector2(27, 63), Vector2(29, 42), Vector2(61, 62), Vector2(65, 80), Vector2(26, 46)],
	[Vector2(30, 58), Vector2(50, 51), Vector2(72, 52), Vector2(63, 63), Vector2(48, 50),
		Vector2(23, 52), Vector2(27, 38), Vector2(85, 39), Vector2(74, 70), Vector2(27, 39)],
	[Vector2(63, 62), Vector2(33, 55), Vector2(22, 54), Vector2(57, 65), Vector2(34, 55),
		Vector2(24, 64), Vector2(68, 34), Vector2(12, 51), Vector2(22, 71), Vector2(69, 34)],
	[Vector2(32, 62), Vector2(63, 55), Vector2(74, 54), Vector2(37, 65), Vector2(66, 56),
		Vector2(73, 64), Vector2(29, 34), Vector2(85, 52), Vector2(74, 71), Vector2(29, 34)],
]
## The hand with the rope, per facing.
const THROW_HANDS := [Vector2(24, 51), Vector2(89, 43), Vector2(17, 45), Vector2(77, 46)]
const FLY_HANDS := [Vector2(50, 64), Vector2(68, 41), Vector2(15, 58), Vector2(80, 58)]
## In the sheet, Ben throwing upwards stands this far right of the middle of his frame.
const THROW_UP_SHIFT := 13.0

var _walked := 0.0
var _steps := 0
var _in_cellar: bool
var _body := Sprite2D.new()
var _weapon := Sprite2D.new()
var _water := Node2D.new()
var _scarf := Line2D.new()
var _pouring := 0  # steps left
var _pour_facing := 0
var _pour_at := Vector2.ZERO
var _idle_steps := 0


func _init(in_cellar := false) -> void:
	_in_cellar = in_cellar
	_scarf.width = 2.0
	_scarf.default_color = Color("a33425")
	_scarf.hide()
	add_child(_scarf)
	_body.centered = false
	_body.scale = Vector2.ONE * DETAIL_SCALE
	add_child(_body)
	_weapon.centered = false
	_weapon.offset = Vector2(-8, -24)  # the end Ben holds
	_weapon.scale = Vector2.ONE * DETAIL_SCALE
	_weapon.hide()
	add_child(_weapon)
	_water.draw.connect(_draw_water)
	add_child(_water)


## Ben pours toward the chosen plot, even when it is off to one side.
func pour(at: Vector2) -> void:
	_pour_at = at
	var direction := at - position
	if absf(direction.x) > absf(direction.y):
		_pour_facing = WorldSim.FACING_LEFT if direction.x < 0 else WorldSim.FACING_RIGHT
	else:
		_pour_facing = WorldSim.FACING_UP if direction.y < 0 else WorldSim.FACING_DOWN
	_pouring = POUR_STEPS - POUR_LIFT_STEPS if _pouring > 0 else POUR_STEPS


## Called once per physics step.
func show_state(sim: WorldSim) -> void:
	_steps += 1
	position = sim.get_player_position().round()
	var state := sim.get_player_state()
	var facing := sim.get_player_facing()
	if state == WorldSim.STATE_SPECIAL:
		if sim.is_second_special():
			pass  # they stay on the ground, and look where they go
		elif sim.get_weapon() == WorldSim.WEAPON_SCYTHE:  # the whirlwind turns him round and round
			facing = SPIN[(_steps / WHIRL_TURN_STEPS) % SPIN.size()]
		elif sim.get_weapon() == WorldSim.WEAPON_SPEAR:  # up over it and down behind it
			position.y -= roundf(VAULT_HEIGHT * sin(PI * sim.get_player_progress()))
	_walked = _walked + WALK_FPS / Engine.physics_ticks_per_second if sim.is_player_moving() else 0.0
	var pose := _pose(sim, state)
	_idle_steps = _idle_steps + 1 if pose < 0 and not sim.is_player_moving() else 0
	_scarf.visible = pose < 0 and sim.is_player_moving() and facing in [WorldSim.FACING_LEFT, WorldSim.FACING_RIGHT]
	if _scarf.visible:
		var side := 1.0 if facing == WorldSim.FACING_LEFT else -1.0
		_scarf.points = PackedVector2Array([Vector2(side * 4, -19), Vector2(side * 10, -20),
			Vector2(side * 15, roundf(-20 + sin(_steps * 0.44) * 2.5))])
	_pouring = maxi(0, _pouring - 1) if pose < 0 else 0
	_water.queue_redraw()
	if _pouring > 0:
		_show_frame(POUR, POUR_FRAMES, Vector2i(_pour_frame(), _pour_facing))
	elif pose < 0:
		_show_frame(EMPTY_HANDS if _in_cellar else BODY, WALK_FRAMES, Vector2i(int(_walked) % WALK_FRAMES.x, facing))
	else:
		_show_frame(FIGHT, FIGHT_FRAMES, Vector2i(pose, facing))
		_body.offset.x -= _shift(state, facing)
	var stretch := 0.0
	if _idle_steps > 270 and _pouring == 0:
		stretch = sin(PI * minf(fposmod(_idle_steps - 270, 330) / 42.0, 1.0))
	_body.scale = Vector2(1.0 - 0.035 * stretch, 1.0 + 0.055 * stretch) * DETAIL_SCALE
	# Safe after a hit: blinks.
	var blinks := sim.is_player_safe() and state != WorldSim.STATE_DEAD and state != WorldSim.STATE_FLY
	modulate.a = 0.45 if blinks and _steps % 8 < 4 else 1.0
	_weapon.texture = WEAPONS[sim.get_weapon()]
	_show_weapon(sim, state, facing, pose)
	if state == WorldSim.STATE_SPECIAL:
		_show_special(sim, facing, pose)


func _pour_frame() -> int:
	if _pouring >= POUR_STEPS - POUR_LIFT_STEPS:
		return 0
	return 2 if _pouring <= POUR_LOWER_STEPS else 1


## Drops on their way from the spout to the ground.
func _draw_water() -> void:
	var frame := _pour_frame()
	if _pouring == 0 or frame == 0:
		return
	var spout := _from_feet(POUR_SPOUTS[_pour_facing][frame - 1])
	var target := transform.affine_inverse() * _pour_at
	for i in 5:
		var fall := fposmod(_steps * 0.09 + i / 5.0, 1.0)
		var landing := target + Vector2(i % 3 - 1, 0)
		var at := spout.lerp(landing, fall) + Vector2(0, -16.0 * fall * (1.0 - fall))
		_water.draw_rect(Rect2(at.round(), Vector2(0.5, 1.0)), Color(0.63, 0.82, 0.86, 0.8))


func _show_frame(sheet: Texture2D, frames: Vector2i, at: Vector2i) -> void:
	_body.texture = sheet
	_body.hframes = frames.x
	_body.vframes = frames.y
	_body.frame_coords = at
	var size := sheet.get_size() / Vector2(frames)
	_body.offset = Vector2(-size.x / 2.0, -size.y)  # the feet are at the bottom middle


## The column of ben_fight.png, or -1 while he only walks.
static func _pose(sim: WorldSim, state: int) -> int:
	match state:
		WorldSim.STATE_SWING:
			var part := clampi(int(sim.get_swing_phase()), 0, 2)
			var swing := sim.get_swing()
			if swing >= 2 or sim.get_weapon() == WorldSim.WEAPON_HAMMER:  # the hammer comes down from above
				return POSE_BIG_SWING + part
			# Seen from the front and from the right, the drawn swings go the other way round
			# than the scythe, so they change places.
			if sim.get_player_facing() in [WorldSim.FACING_DOWN, WorldSim.FACING_RIGHT]:
				swing = 1 - swing
			return POSE_SWING + swing * 3 + part
		WorldSim.STATE_CHARGE, WorldSim.STATE_COUNTER:  # gathering strength, or standing ready
			return POSE_CHARGE
		WorldSim.STATE_BASH:  # a shoulder first
			return POSES_ROLL[0]
		WorldSim.STATE_SPECIAL:  # the whirlwind and the quake swing big; the vault holds on to the spear
			if sim.is_second_special():
				return _second_pose(sim)
			match sim.get_weapon():
				WorldSim.WEAPON_SCYTHE:
					return POSE_BIG_SWING + 1
				WorldSim.WEAPON_HAMMER:
					return POSE_CHARGE if sim.get_player_progress() < QUAKE_RAISED else POSE_BIG_SWING + 2
			return POSE_CHARGE
		WorldSim.STATE_DODGE:
			return POSES_ROLL[mini(int(sim.get_player_progress() * POSES_ROLL.size()), POSES_ROLL.size() - 1)]
		WorldSim.STATE_HURT:
			return POSE_HURT
		WorldSim.STATE_HITCH:
			return POSE_THROW
		WorldSim.STATE_FLY:
			return POSE_FLY
		WorldSim.STATE_DEAD:
			return POSE_HURT if sim.get_player_timer() < FALL_STEPS else POSE_DOWN
	return -1


## The second specials: the hammer is raised and let go, the sword and the spear are held ahead in a run.
static func _second_pose(sim: WorldSim) -> int:
	if sim.get_weapon() == WorldSim.WEAPON_HAMMER:
		return POSE_BIG_SWING + 2 if sim.is_hammer_away() else POSE_CHARGE
	return POSE_CHARGE if sim.get_player_timer() < RUN_STARTS else POSE_BIG_SWING + 1


static func _shift(state: int, facing: int) -> float:
	return THROW_UP_SHIFT if state == WorldSim.STATE_HITCH and facing == WorldSim.FACING_UP else 0.0


## From a pixel of a fight or watering frame to a place seen from the feet.
static func _from_feet(pixel: Vector2) -> Vector2:
	return (pixel - Vector2(POSE_SIZE.x / 2.0, POSE_SIZE.y)) * DETAIL_SCALE


## Where the rope leaves Ben's hand, on the map.
static func rope_hand(sim: WorldSim) -> Vector2:
	var state := sim.get_player_state()
	var facing := sim.get_player_facing()
	var hand: Vector2 = (FLY_HANDS if state == WorldSim.STATE_FLY else THROW_HANDS)[facing]
	return sim.get_player_position() + _from_feet(hand - Vector2(_shift(state, facing), 0))


## The weapon in a special: the scythe spins, the hammer is raised and comes down, the spear swings over as a pole.
func _show_special(sim: WorldSim, facing: int, pose: int) -> void:
	var progress := sim.get_player_progress()
	_weapon.position = _from_feet(HANDS[facing][pose])
	var way := sim.get_player_direction().angle()
	_weapon.flip_v = false
	if sim.is_second_special():
		_weapon.visible = not sim.is_hammer_away()  # FightFx draws it on its way
		var ahead := sim.get_weapon() != WorldSim.WEAPON_HAMMER
		_weapon.rotation = way if ahead else way - _big_swing_side(sim) * 2.2
		if ahead and sim.get_player_timer() >= RUN_STARTS:
			_weapon.position += sim.get_player_direction() * THRUST
		move_child(_weapon, 0 if sin(_weapon.rotation) < 0.0 else 1)
		return
	match sim.get_weapon():
		WorldSim.WEAPON_SCYTHE:
			_weapon.rotation = _steps * TAU / (WHIRL_TURN_STEPS * SPIN.size())
		WorldSim.WEAPON_HAMMER:
			var side := _big_swing_side(sim)
			_weapon.flip_v = side < 0.0
			_weapon.rotation = way - side * 2.2 if progress < QUAKE_RAISED else way
		WorldSim.WEAPON_SPEAR:
			_weapon.rotation = way + PI / 2.0 - PI * progress  # planted ahead, then behind him
	move_child(_weapon, 0 if sin(_weapon.rotation) < 0.0 else 1)


func _show_weapon(sim: WorldSim, state: int, facing: int, pose: int) -> void:
	_weapon.visible = state in [WorldSim.STATE_SWING, WorldSim.STATE_CHARGE, WorldSim.STATE_COUNTER, WorldSim.STATE_SPECIAL]
	if not _weapon.visible:
		return
	_weapon.position = _from_feet(HANDS[facing][pose])
	if state in [WorldSim.STATE_CHARGE, WorldSim.STATE_COUNTER]:
		var side := _big_swing_side(sim)
		_weapon.flip_v = side < 0.0
		_weapon.rotation = sim.get_player_direction().angle() - side * 2.2
		if sim.get_charge() >= 1.0:
			_weapon.rotation += 0.06 * (1 if _steps % 4 < 2 else -1)
	else:
		_weapon.flip_v = swing_side(sim) < 0.0  # the blade goes first
		_weapon.rotation = swing_angle(sim)
		if sim.get_weapon() == WorldSim.WEAPON_SPEAR:  # it thrusts more than it swings
			var out := sin(PI * clampf((sim.get_swing_phase() - 0.6) / 1.8, 0.0, 1.0))
			_weapon.position += sim.get_player_direction() * THRUST * out
	# Behind Ben while it points away from the viewer, or while his back hides his hands.
	move_child(_weapon, 0 if facing == WorldSim.FACING_UP or sin(_weapon.rotation) < 0.0 else 1)


## 1: the swing goes clockwise, -1: the other way.
static func swing_side(sim: WorldSim) -> float:
	match sim.get_swing():
		0:
			return 1.0
		1:
			return -1.0  # comes back
	return _big_swing_side(sim)


## The way the big swing is drawn: from the raised hand down to the other side.
static func _big_swing_side(sim: WorldSim) -> float:
	return -1.0 if sim.get_player_facing() in [WorldSim.FACING_DOWN, WorldSim.FACING_LEFT] else 1.0


## Where the weapon points during a swing.
static func swing_angle(sim: WorldSim) -> float:
	var arc := sim.get_swing_arc()
	var through := smoothstep(0.0, 1.0, clampf(sim.get_swing_phase() - 1.0, 0.0, 1.0))
	return sim.get_player_direction().angle() + swing_side(sim) * lerpf(-arc, arc, through)
