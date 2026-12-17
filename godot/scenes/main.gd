class_name Main
extends Node2D
## The game loop: feeds the input to the core once per physics step and shows the result.
## All rules live in the C++ core (WorldSim); nothing here decides anything.

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11  # the font's own size: others would blur
const WORLD_SCALE := 2  # two art pixels for every simulation pixel

var sim := WorldSim.new()

var _player := PlayerView.new()
var _camera := Camera2D.new()
var _overlay := Label.new()


func _ready() -> void:
	var problem := sim.load_map(FileAccess.get_file_as_string("res://maps/farm.txt"))
	if problem != "":
		push_error("farm.txt: " + problem)
		return
	var map := MapView.new()
	map.build(sim)
	map.scale = Vector2.ONE * WORLD_SCALE
	add_child(map)
	map.things.add_child(_player)

	var size := sim.get_map_size() * MapView.TILE * WORLD_SCALE
	_camera.limit_left = 0
	_camera.limit_top = 0
	_camera.limit_right = size.x
	_camera.limit_bottom = size.y
	add_child(_camera)
	_camera.make_current()
	_show_player()

	var layer := CanvasLayer.new()
	add_child(layer)
	_overlay.position = Vector2(8, 4)
	_overlay.scale = Vector2.ONE * WORLD_SCALE
	_overlay.add_theme_font_override("font", FONT)
	_overlay.add_theme_font_size_override("font_size", FONT_SIZE)
	_overlay.add_theme_color_override("font_shadow_color", Color.BLACK)
	_overlay.hide()
	layer.add_child(_overlay)


func _unhandled_key_input(event: InputEvent) -> void:
	if (OS.is_debug_build() and event is InputEventKey and event.pressed
			and not event.echo and event.keycode == KEY_F3):
		_overlay.visible = not _overlay.visible
		get_viewport().set_input_as_handled()


func _physics_process(_delta: float) -> void:
	sim.step(Input.get_vector("move_left", "move_right", "move_up", "move_down"))
	_show_player()


func _process(_delta: float) -> void:
	if _overlay.visible:
		var pad := Input.get_joy_name(0) if Input.get_connected_joypads() else "none"
		_overlay.text = "%d fps   pad: %s   %s" % [Engine.get_frames_per_second(), pad, _controls().last_pad_event]


## By path, not by its autoload name: scripts run with --script do not know autoload names.
func _controls() -> Node:
	return get_node("/root/Controls")


func _show_player() -> void:
	_player.show_state(sim.get_player_position(), sim.get_player_facing(), sim.is_player_moving())
	_camera.position = _player.position * WORLD_SCALE
