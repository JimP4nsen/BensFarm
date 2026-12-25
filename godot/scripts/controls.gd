extends Node
## Input bindings (autoload "Controls").
##
## Gamepad face buttons are bound by their printed label, not by their position. Godot numbers them
## by position (JOY_BUTTON_A = bottom, B = right, X = left, Y = top, as on an Xbox pad). The Retroid
## Pocket 6 has Nintendo-style labels: its label A arrives as JOY_BUTTON_B and its X as JOY_BUTTON_Y.
##
##   Left stick     move           A  use tool / attack, confirm   X  talk / pick up / open
##   Right stick    aim            B  dodge roll, back             Y  inventory
##   R1 R2 L1 L2    skills 1-4 (R1: rope)    D-pad left/right  tool or weapon, up  potion, down  torch
##   Start          pause          Select  map / journal
## The keyboard is laid out for WASD and the right hand on the mouse or J K L.

## True when the pad's labels are Nintendo-style (label A on the right). Default: on Android, where
## the target device is the Retroid; Input.get_joy_name() shows up in the debug overlay to refine this.
var nintendo_labels := OS.get_name() == "Android"

## The last raw gamepad button, for checking the mapping by hand (shown in the debug overlay).
var last_pad_event := "-"
## What the player used last: decides which button names are shown, and whether the mouse aims.
var uses_pad := OS.get_name() == "Android"
var mouse_aims := false
var last_pad_frame := -100  ## when a pad button was last pressed or released

const NAMES := {  # on the pad, on the keyboard
	"attack": ["A", "J or left click"], "dodge": ["B", "Space"], "interact": ["X", "E"], "inventory": ["Y", "Tab"],
	"skill_1": ["R1", "1 or right click"], "skill_2": ["R2", "2"], "skill_3": ["L1", "3"], "skill_4": ["L2", "4"], "pause": ["Start", "Esc"],
	"potion": ["D-pad up", "Q"], "tools": ["D-pad", "K, L"], "journal": ["Select", "M"],
}
const MOVE_DEADZONE := 0.2
const TRIGGER_DEADZONE := 0.3
## In menus one push of the stick is one step: it counts beyond STICK_PRESS, in the direction of the
## stronger axis, and the next one only after the stick came back inside STICK_RELEASE.
const STICK_PRESS := 0.6
const STICK_RELEASE := 0.35

var _stick := Vector2.ZERO
var _stick_action := "" # the ui_* action the stick holds, or ""

const XBOX := {"A": JOY_BUTTON_A, "B": JOY_BUTTON_B, "X": JOY_BUTTON_X, "Y": JOY_BUTTON_Y}
const NINTENDO := {"A": JOY_BUTTON_B, "B": JOY_BUTTON_A, "X": JOY_BUTTON_Y, "Y": JOY_BUTTON_X}


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	apply()


func set_nintendo_labels(on: bool) -> void:
	nintendo_labels = on
	apply()


## What to press for an action, for texts.
func label(action: String) -> String:
	return NAMES[action][0 if uses_pad else 1]


## Puts the buttons' names into a text: "open the bag (<inventory>)".
func fill(text: String) -> String:
	if "<" in text:
		for action: String in NAMES:
			text = text.replace("<%s>" % action, label(action))
	return text


## The Godot button index of the button printed with `label` ("A", "B", "X" or "Y").
func face(label: String) -> JoyButton:
	return (NINTENDO if nintendo_labels else XBOX)[label]


func apply() -> void:
	_bind("move_left", [KEY_A, KEY_LEFT], [], [[JOY_AXIS_LEFT_X, -1.0]], MOVE_DEADZONE)
	_bind("move_right", [KEY_D, KEY_RIGHT], [], [[JOY_AXIS_LEFT_X, 1.0]], MOVE_DEADZONE)
	_bind("move_up", [KEY_W, KEY_UP], [], [[JOY_AXIS_LEFT_Y, -1.0]], MOVE_DEADZONE)
	_bind("move_down", [KEY_S, KEY_DOWN], [], [[JOY_AXIS_LEFT_Y, 1.0]], MOVE_DEADZONE)
	_bind("aim_left", [], [], [[JOY_AXIS_RIGHT_X, -1.0]], MOVE_DEADZONE)
	_bind("aim_right", [], [], [[JOY_AXIS_RIGHT_X, 1.0]], MOVE_DEADZONE)
	_bind("aim_up", [], [], [[JOY_AXIS_RIGHT_Y, -1.0]], MOVE_DEADZONE)
	_bind("aim_down", [], [], [[JOY_AXIS_RIGHT_Y, 1.0]], MOVE_DEADZONE)
	_bind("attack", [KEY_J], [face("A")])
	_add_mouse("attack", MOUSE_BUTTON_LEFT)
	_bind("dodge", [KEY_SPACE], [face("B")])
	_bind("interact", [KEY_E], [face("X")])
	_bind("inventory", [KEY_TAB], [face("Y")])
	_bind("skill_1", [KEY_1], [JOY_BUTTON_RIGHT_SHOULDER])
	_add_mouse("skill_1", MOUSE_BUTTON_RIGHT)
	_bind("skill_2", [KEY_2], [], [[JOY_AXIS_TRIGGER_RIGHT, 1.0]], TRIGGER_DEADZONE)
	_bind("skill_3", [KEY_3], [JOY_BUTTON_LEFT_SHOULDER])
	_bind("skill_4", [KEY_4], [], [[JOY_AXIS_TRIGGER_LEFT, 1.0]], TRIGGER_DEADZONE)
	_bind("tool_prev", [KEY_K], [JOY_BUTTON_DPAD_LEFT])
	_bind("tool_next", [KEY_L], [JOY_BUTTON_DPAD_RIGHT])
	_bind("potion", [KEY_Q], [JOY_BUTTON_DPAD_UP])
	_bind("torch", [KEY_F], [JOY_BUTTON_DPAD_DOWN])
	_bind("pause", [KEY_ESCAPE], [JOY_BUTTON_START])
	_bind("journal", [KEY_M], [JOY_BUTTON_BACK])
	# Menus: Godot's own ui_* actions keep their keys; confirm and back get the labelled buttons.
	_bind_pad_only("ui_accept", [face("A")])
	_bind_pad_only("ui_cancel", [face("B")])
	# Godot's own stick bindings repeat the press with every motion event: _steer_menus replaces them.
	for action in ["ui_up", "ui_down", "ui_left", "ui_right"]:
		for event in InputMap.action_get_events(action):
			if event is InputEventJoypadMotion:
				InputMap.action_erase_event(action, event)


## Turns the left stick into single presses and releases of the ui_* direction actions.
func _steer_menus(event: InputEventJoypadMotion) -> void:
	if event.axis == JOY_AXIS_LEFT_X:
		_stick.x = event.axis_value
	elif event.axis == JOY_AXIS_LEFT_Y:
		_stick.y = event.axis_value
	else:
		return
	var reach := maxf(absf(_stick.x), absf(_stick.y))
	if _stick_action == "" and reach >= STICK_PRESS:
		if absf(_stick.x) > absf(_stick.y):
			_stick_action = "ui_right" if _stick.x > 0.0 else "ui_left"
		else:
			_stick_action = "ui_down" if _stick.y > 0.0 else "ui_up"
		_send(_stick_action, true)
	elif _stick_action != "" and reach < STICK_RELEASE:
		_send(_stick_action, false)
		_stick_action = ""


func _send(action: String, pressed: bool) -> void:
	var event := InputEventAction.new()
	event.action = action
	event.pressed = pressed
	Input.parse_input_event.call_deferred(event)


func _input(event: InputEvent) -> void:
	if event is InputEventJoypadMotion:
		_steer_menus(event)
		if absf(event.axis_value) > STICK_PRESS:
			uses_pad = true
			mouse_aims = false
	elif event is InputEventJoypadButton:
		uses_pad = true
		mouse_aims = false
		last_pad_frame = Engine.get_process_frames()
	elif event is InputEventMouseButton or (event is InputEventMouseMotion and event.relative.length() > 3.0):
		uses_pad = false
		mouse_aims = true
	elif event is InputEventKey:
		uses_pad = false
		if event.is_action("attack") or event.is_action("skill_1"):
			mouse_aims = false  # plays with the keys alone
	if event is InputEventJoypadButton and event.pressed:
		var actions := PackedStringArray()
		for action in InputMap.get_actions():
			if not action.begins_with("ui_") and event.is_action(action):
				actions.append(action)
		last_pad_event = "button %d -> %s" % [event.button_index, ", ".join(actions) if actions else "nothing"]


func _bind(action: String, keys: Array, buttons: Array, axes: Array = [], deadzone := 0.5) -> void:
	if InputMap.has_action(action):
		InputMap.action_erase_events(action)
	else:
		InputMap.add_action(action)
	InputMap.action_set_deadzone(action, deadzone)
	for code in keys:
		var key := InputEventKey.new()
		key.physical_keycode = code
		InputMap.action_add_event(action, key)
	for index in buttons:
		var pad := InputEventJoypadButton.new()
		pad.button_index = index
		InputMap.action_add_event(action, pad)
	for pair in axes:
		var motion := InputEventJoypadMotion.new()
		motion.axis = pair[0]
		motion.axis_value = pair[1]
		InputMap.action_add_event(action, motion)


func _add_mouse(action: String, button: MouseButton) -> void:
	var click := InputEventMouseButton.new()
	click.button_index = button
	InputMap.action_add_event(action, click)


## Replaces only the gamepad buttons of a built-in action.
func _bind_pad_only(action: String, buttons: Array) -> void:
	for event in InputMap.action_get_events(action):
		if event is InputEventJoypadButton:
			InputMap.action_erase_event(action, event)
	for index in buttons:
		var pad := InputEventJoypadButton.new()
		pad.button_index = index
		InputMap.action_add_event(action, pad)
