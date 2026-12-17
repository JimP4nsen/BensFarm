class_name Main
extends Node2D
## The game loop: feeds the input to the core once per physics step and shows the result.
## All rules live in the C++ core (WorldSim); nothing here decides anything.

const WORLD_SCALE := 2  # two art pixels for every simulation pixel
const FARM := "farm"
const TRAINING := "training"
const WELL := "W"
const WELL_REACH := 24
const DEAD_STEPS := 70  # until the question what to do next
const CROWD := 40
const MEASURE_FRAMES := 120

const DUST := Color("cfc3a5")
const SPARK := Color("ffe9a0")
const BLOOD := Color("c8382c")
const ROPE := Color("e0584c")
## What flies off an enemy, by WorldSim.ENEMY_* kind.
const PIECES := [Color("c98abb"), Color("a06a3c"), Color("e8a45c")]

var sim := WorldSim.new()
var settings := Settings.new()
var area := ""
var sfx := Sfx.new()
var haptics := Haptics.new()
var hud := Hud.new()
var menu := PauseMenu.new()

var _map: MapView
var _player: PlayerView
var _enemies := {}  # id -> EnemyView
var _ground_fx: GroundFx
var _fight_fx: FightFx
var _camera := Camera2D.new()
var _shake := 0.0
var _overlay := Label.new()
var _frames: Array[float] = []
## Actions pressed while a menu was open or an area changed: they count again once released.
var _muted := {}


func _ready() -> void:
	settings.load_file()
	_apply_settings()
	add_child(sfx)
	add_child(_camera)
	_camera.make_current()
	var layer := CanvasLayer.new()
	add_child(layer)
	layer.add_child(hud)
	layer.add_child(menu)
	menu.closed.connect(_mute_held)
	_overlay.position = Vector2(8, 60)
	_overlay.scale = Vector2.ONE * WORLD_SCALE
	_overlay.add_theme_font_override("font", Hud.FONT)
	_overlay.add_theme_font_size_override("font_size", Hud.FONT_SIZE)
	_overlay.add_theme_color_override("font_shadow_color", Color.BLACK)
	_overlay.hide()
	layer.add_child(_overlay)
	enter(FARM)


# --- Areas ----------------------------------------------------------------------

## Loads a map and starts it from the beginning. game_seed < 0 picks a random one.
func enter(map_name: String, game_seed := -1) -> void:
	if game_seed < 0:
		game_seed = randi()
	var path := "res://maps/%s.txt" % map_name
	var problem := sim.load_map(FileAccess.get_file_as_string(path), game_seed)
	if problem != "":
		push_error("%s: %s" % [path, problem])
		return
	area = map_name
	if _map:
		remove_child(_map)
		_map.queue_free()
	_enemies.clear()
	_map = MapView.new()
	_map.build(sim)
	_map.scale = Vector2.ONE * WORLD_SCALE
	add_child(_map)
	_player = PlayerView.new(map_name == TRAINING)
	_map.things.add_child(_player)
	_ground_fx = GroundFx.new()
	_ground_fx.sim = sim
	_map.add_child(_ground_fx)
	_map.move_child(_ground_fx, 0)  # over the ground, under everybody
	_fight_fx = FightFx.new()
	_fight_fx.sim = sim
	_map.add_child(_fight_fx)
	hud.sim = sim
	hud.fighting = map_name == TRAINING

	var size := sim.get_map_size() * MapView.TILE * WORLD_SCALE
	_camera.limit_left = 0
	_camera.limit_top = 0
	_camera.limit_right = size.x
	_camera.limit_bottom = size.y
	_shake = 0.0
	_mute_held()
	_show()
	if map_name == TRAINING:
		hud.say("Get ready")


# --- The loop ---------------------------------------------------------------------

func _physics_process(_delta: float) -> void:
	var controls := _controls()
	var buttons := 0
	if _pressed("attack"):
		buttons |= WorldSim.BUTTON_ATTACK
	if _pressed("dodge"):
		buttons |= WorldSim.BUTTON_DODGE
	if _pressed("skill_1"):
		buttons |= WorldSim.BUTTON_HITCH
	var aim := Input.get_vector("aim_left", "aim_right", "aim_up", "aim_down")
	if aim.is_zero_approx() and controls.mouse_aims:
		aim = (_map.get_local_mouse_position() - sim.get_player_position()).normalized()
	sim.step(Input.get_vector("move_left", "move_right", "move_up", "move_down"), aim, buttons)
	_react()
	_fight_fx.advance()
	_show()
	_offer(controls)
	hud.advance()


func _pressed(action: String) -> bool:
	if not Input.is_action_pressed(action):
		_muted.erase(action)
		return false
	return not _muted.has(action)


## Confirming in a menu must not also swing the scythe.
func _mute_held() -> void:
	for action in ["attack", "dodge", "skill_1", "interact"]:
		if Input.is_action_pressed(action):
			_muted[action] = true


func _show() -> void:
	_player.show_state(sim)
	var seen := {}
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var id := int(enemies[i])
		seen[id] = true
		if not _enemies.has(id):
			_enemies[id] = EnemyView.new(int(enemies[i + 1]))
			_map.things.add_child(_enemies[id])
		_enemies[id].show_state(Vector2(enemies[i + 2], enemies[i + 3]), int(enemies[i + 4]),
				Vector2(enemies[i + 5], enemies[i + 6]), enemies[i + 7], enemies[i + 8])
	for id in _enemies.keys():
		if not seen.has(id):
			_enemies[id].queue_free()
			_enemies.erase(id)
	_ground_fx.queue_redraw()
	_shake = maxf(0.0, _shake * 0.86 - 0.05)
	_camera.position = _player.position * WORLD_SCALE
	_camera.offset = Vector2(randf_range(-1, 1), randf_range(-1, 1)) * _shake if settings.shake else Vector2.ZERO


## What the player can do here besides fighting.
func _offer(controls: Node) -> void:
	hud.prompt = ""
	hud.rope_button = controls.label("skill_1")
	if sim.get_player_state() == WorldSim.STATE_DEAD:
		if sim.get_player_timer() < DEAD_STEPS:
			_mute_held()  # still hammering the button from the fight
			return
		hud.prompt = "%s: try again     %s: back to the farm" % [controls.label("attack"), controls.label("dodge")]
		if _pressed("attack"):
			enter(area)
		elif _pressed("dodge"):
			enter(FARM)
	elif area == FARM and sim.near_tile(WELL, WELL_REACH):
		hud.prompt = "%s: climb down the well (training)" % controls.label("interact")
		if _pressed("interact"):
			enter(TRAINING)


# --- Feedback -----------------------------------------------------------------------

func _react() -> void:
	var events := sim.get_events()
	for i in range(0, events.size(), WorldSim.EVENT_STRIDE):
		var at := Vector2(events[i + 1], events[i + 2])
		var value := events[i + 3]
		match events[i]:
			WorldSim.EVENT_SWING:
				sfx.play("swing_heavy" if value >= 2 else "swing")
			WorldSim.EVENT_HIT:
				var big := value >= 18
				sfx.play("hit_heavy" if big else "hit")
				_fight_fx.number(at, str(value), Color("ffd75a") if big else Color.WHITE, big)
				_fight_fx.burst(at, SPARK, 10 if big else 5, 130.0 if big else 90.0)
				_jolt(5.0 if big else 2.0, 45 if big else 20, 0.7 if big else 0.3)
			WorldSim.EVENT_KILL:
				sfx.play("kill")
				_fight_fx.burst(at, PIECES[value], 18, 120.0, 4.0)
			WorldSim.EVENT_PLAYER_HURT:
				sfx.play("hurt")
				_fight_fx.number(at, str(value), Color("ff6a5a"), true)
				_fight_fx.burst(at, BLOOD, 12, 110.0, 3.0)
				_jolt(8.0, 140, 1.0)
			WorldSim.EVENT_PLAYER_DEAD:
				sfx.play("dead", 0.0)
				hud.say("Ben is down")
				_jolt(10.0, 350, 1.0)
			WorldSim.EVENT_DODGE:
				sfx.play("dodge")
				_fight_fx.burst(at - FightFx.HEIGHT, DUST, 6, 50.0, 3.0)
			WorldSim.EVENT_CHARGE_READY:
				sfx.play("charged", 0.0)
				_fight_fx.burst(at, SPARK, 8, 60.0)
				_jolt(0.0, 25, 0.4)
			WorldSim.EVENT_SHOOT:
				sfx.play("shoot")
			WorldSim.EVENT_REFLECT:
				sfx.play("reflect")
				_fight_fx.burst(at, Color.WHITE, 8, 120.0)
				_jolt(2.0, 25, 0.5)
			WorldSim.EVENT_SLAM:
				sfx.play("slam")
				_fight_fx.burst(at, DUST, 16, 110.0, 4.0)
				_jolt(7.0, 80, 0.8)
			WorldSim.EVENT_THROW:
				sfx.play("throw")
			WorldSim.EVENT_HOOK:
				sfx.play("hook")
				_fight_fx.burst(at, ROPE, 6)
				_jolt(1.5, 30, 0.5)
			WorldSim.EVENT_WAVE_START:
				sfx.play("wave", 0.0)
				hud.say("Wave %d" % value)
			WorldSim.EVENT_WAVE_CLEAR:
				sfx.play("clear", 0.0)
				hud.say("Cleared")


func _jolt(shake: float, msec: int, strength: float) -> void:
	_shake = maxf(_shake, shake)
	haptics.pulse(msec, strength)


# --- Menu and settings -----------------------------------------------------------------

func open_menu() -> void:
	if menu.visible:
		return
	var items := [["Go on", func() -> void: pass, true]]
	if area == TRAINING:
		items.append(["Start the training again", enter.bind(TRAINING), true])
		items.append(["Back to the farm", enter.bind(FARM), true])
	else:
		items.append(["Training room", enter.bind(TRAINING), true])
	items.append(_switch("Sound", "sound"))
	items.append(_switch("Vibration", "vibration"))
	items.append(_switch("Screen shake", "shake"))
	items.append([func() -> String: return "A button:  %s" % ("right" if settings.nintendo_labels else "bottom"),
		_flip.bind("nintendo_labels"), false])
	if OS.is_debug_build():
		items.append(["Debug: save replay", save_replay, true])
		items.append(["Debug: %d enemies" % CROWD, crowd, true])
		items.append(["Debug: show timing", func() -> void: _overlay.visible = not _overlay.visible, true])
	items.append(["Quit", func() -> void: get_tree().quit(), true])
	menu.open(items)


func _switch(text: String, setting: String) -> Array:
	return [func() -> String: return "%s:  %s" % [text, "on" if settings.get(setting) else "off"],
		_flip.bind(setting), false]


func _flip(setting: String) -> void:
	settings.set(setting, not settings.get(setting))
	settings.save_file()
	_apply_settings()


func _apply_settings() -> void:
	sfx.enabled = settings.sound
	haptics.enabled = settings.vibration
	_controls().set_nintendo_labels(settings.nintendo_labels)


## By path, not by its autoload name: scripts run with --script do not know autoload names.
func _controls() -> Node:
	return get_node("/root/Controls")


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("pause"):
		get_viewport().set_input_as_handled()
		open_menu()
	elif OS.is_debug_build() and event is InputEventKey and event.pressed and not event.echo:
		match event.keycode:
			KEY_F3:
				_overlay.visible = not _overlay.visible
			KEY_F5:
				enter(TRAINING)
			KEY_F9:
				crowd()


func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_GO_BACK_REQUEST:
		# The pad's B button can also send Android's back request, and B is the roll.
		if Engine.get_process_frames() - _controls().last_pad_frame > 10:
			open_menu()
	elif what == NOTIFICATION_APPLICATION_PAUSED:
		open_menu()


# --- Debugging --------------------------------------------------------------------------

func crowd() -> void:
	if area != TRAINING:
		enter(TRAINING)
	sim.spawn_crowd(CROWD)


func save_replay() -> String:
	DirAccess.make_dir_recursive_absolute("user://replays")
	var path := "user://replays/%s.replay" % Time.get_datetime_string_from_system().replace(":", "-")
	var file := FileAccess.open(path, FileAccess.WRITE)
	file.store_string(sim.get_replay())
	file.close()
	hud.say("Replay saved")
	print("replay saved: ", ProjectSettings.globalize_path(path))
	return path


func _process(delta: float) -> void:
	if not _overlay.visible:
		_frames.clear()
		return
	_frames.append(delta * 1000.0)
	if _frames.size() < MEASURE_FRAMES:
		return
	var late := _frames.filter(func(ms: float) -> bool: return ms > 20.0).size()
	_overlay.text = "%d fps   worst %.1f ms   late %d of %d\nscript %.1f ms   physics %.1f ms   enemies %d\npad: %s" % [
		Engine.get_frames_per_second(), _frames.max(), late, MEASURE_FRAMES,
		Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0,
		Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0,
		sim.get_enemies_left(), _controls().last_pad_event]
	print(_overlay.text.replace("\n", "   "))  # for adb logcat
	_frames.clear()
