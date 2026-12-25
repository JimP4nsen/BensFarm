class_name TalkBox
extends Control
## Shows a conversation: who speaks, the text letter by letter, and what Ben can answer. The
## conversation itself runs in the core (FarmSim.talk). The game stands still while it is open.

signal finished(events: PackedStringArray)

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11
const SCALE := 2.0
const BOX := Rect2(20, 202, 440, 60)  # in pixels of the font
const MARGIN := Vector2(10, 9)
const LETTERS := 1.2  # per step
const AFTER_SOUND := 36.0  # letters' worth of silence, so that a sound in the story is heard before the text
const DARK := Color("1a1418")
const EDGE := Color("ad6741")
const NAME_COLOURS := {
	"Ben": Color("ffb27a"), "Marta": Color("ffc566"), "Iwan": Color("f08a8e"),
	"Grete": Color("cdb4e6"), "Lo": Color("a5cf9b"), "Tobias": Color("f2a066"),
	"Dr. Aas": Color("8fd6c8"), "Quill": Color("9db8ea"), "Wick": Color("f6dc62"),
}
## By the speaker's name in the story. Letters and the narrator have none.
const PORTRAITS := {
	"Ben": preload("res://art/portrait_ben.png"), "Marta": preload("res://art/portrait_marta.png"),
	"Iwan": preload("res://art/portrait_iwan.png"), "Grete": preload("res://art/portrait_grete.png"),
	"Lo": preload("res://art/portrait_lo.png"), "Tobias": preload("res://art/portrait_tobias.png"),
	"Dr. Aas": preload("res://art/portrait_aas.png"), "Quill": preload("res://art/portrait_quill.png"),
	"Wick": preload("res://art/portrait_wick.png"),
}
const PORTRAIT := Rect2(20, 133, 64, 64)  # 128 x 128 pixels of art, stands on the box

var farm: FarmSim
var sfx: Sfx

var _text := Label.new()
var _list := VBoxContainer.new()
var _speaker := ""
var _letters := 0.0
var _steps := 0


func _init() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	scale = Vector2.ONE * SCALE
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	hide()
	var look := Theme.new()
	look.default_font = FONT
	look.default_font_size = FONT_SIZE
	_text.theme = look
	_text.autowrap_mode = TextServer.AUTOWRAP_WORD
	# So that no word jumps to the next line while it is being written.
	_text.visible_characters_behavior = TextServer.VC_CHARS_AFTER_SHAPING
	_text.position = BOX.position + MARGIN
	_text.size = BOX.size - 2 * MARGIN
	add_child(_text)
	for state: String in ["normal", "hover", "pressed", "focus"]:
		var plate := StyleBoxFlat.new()
		plate.bg_color = DARK if state == "normal" else Color("5a3a2c")
		plate.border_color = EDGE if state == "normal" else Color("ffe9a0")
		plate.set_border_width_all(1)
		plate.draw_center = state != "focus"  # drawn over the others
		plate.content_margin_left = 7
		plate.content_margin_right = 7
		look.set_stylebox(state, "Button", plate)
	_list.theme = look
	_list.add_theme_constant_override("separation", 2)
	add_child(_list)


## Shows the conversation that was just started with farm.talk().
func open() -> void:
	show()
	get_tree().paused = true
	_show_line()


func is_complete() -> bool:
	return _letters >= _text.text.length()


func complete() -> void:
	_letters = _text.text.length()
	_text.visible_characters = -1
	_list.visible = _list.get_child_count() > 0
	if _list.visible:
		(_list.get_child(0) as Button).grab_focus()
	queue_redraw()


## The confirm button: first the whole text, then on to the next line.
func go_on() -> void:
	if not is_complete():
		complete()
	elif _list.get_child_count() == 0:
		farm.talk_on()
		_show_line()


func choose(index: int) -> void:
	farm.choose(index)
	_show_line()


func choices() -> Array:
	return _list.get_children()


func _show_line() -> void:
	for old in _list.get_children():
		_list.remove_child(old)
		old.queue_free()
	if not farm.is_talking():
		hide()
		get_tree().paused = false
		finished.emit(farm.take_talk_events())
		return
	_speaker = farm.get_speaker()
	_text.text = get_node("/root/Controls").fill(farm.get_line())
	_text.modulate = Color("d8cdb8") if _speaker == "" else Color.WHITE
	_text.visible_characters = 0
	_letters = 0.0
	for sound in farm.take_talk_sounds():
		sfx.play(sound, 0.0)
		_letters = -AFTER_SOUND
	var answers := farm.get_choices()
	for i in answers.size():
		var button := Button.new()
		button.text = answers[i]
		button.alignment = HORIZONTAL_ALIGNMENT_LEFT
		button.custom_minimum_size = Vector2(150, 18)
		button.pressed.connect(choose.bind(i))
		_list.add_child(button)
	_list.hide()
	_list.reset_size()
	_list.position = Vector2(BOX.end.x, BOX.position.y - 4) - _list.get_combined_minimum_size()
	sfx.play("step_menu", 0.15)
	queue_redraw()


func _physics_process(_delta: float) -> void:
	if not visible:
		return
	_steps += 1
	if not is_complete():
		_letters += LETTERS
		_text.visible_characters = maxi(0, int(_letters))
		if is_complete():
			complete()
	elif _steps % 20 == 0:
		queue_redraw()


func _unhandled_input(event: InputEvent) -> void:
	if not visible:
		return
	var confirms := event.is_action_pressed("ui_accept") or event.is_action_pressed("attack") \
			or event.is_action_pressed("interact")
	if not confirms and not event.is_action_pressed("ui_cancel"):
		return
	get_viewport().set_input_as_handled()
	var answering := is_complete() and _list.get_child_count() > 0
	if not answering:
		go_on()
	elif confirms and not event is InputEventMouseButton:  # J, E and X count too; a click has to hit
		var focused := get_viewport().gui_get_focus_owner()
		if focused in _list.get_children():
			(focused as Button).pressed.emit()


func _draw() -> void:
	preload("res://scripts/interface_art.gd").wood(self, BOX.grow(2))
	if _speaker != "":
		var width := FONT.get_string_size(_speaker, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE).x
		var plate := Rect2(BOX.position + Vector2(8, -13), Vector2(width + 12, 16))
		if PORTRAITS.has(_speaker):
			draw_rect(PORTRAIT.grow(2), EDGE)
			draw_rect(PORTRAIT.grow(1), DARK)
			draw_texture_rect(PORTRAITS[_speaker], PORTRAIT, false)
			plate.position.x = PORTRAIT.end.x + 4
		draw_rect(plate.grow(1), EDGE)
		draw_rect(plate, DARK)
		draw_string(FONT, plate.position + Vector2(6, 12), _speaker, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE,
				NAME_COLOURS.get(_speaker, Color("ffe9a0")))
	if is_complete() and _list.get_child_count() == 0 and _steps % 40 < 20:
		var tip := BOX.end - Vector2(10, 6)
		draw_colored_polygon([tip, tip + Vector2(-4, -5), tip + Vector2(4, -5)], Color("ffe9a0"))
