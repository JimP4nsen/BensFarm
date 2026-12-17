class_name PauseMenu
extends Control
## The pause menu. The owner gives it the lines; the game stands still while it is open.

signal closed

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11
const SCALE := 2.0

var _list := VBoxContainer.new()
var _items: Array = []


func _init() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	hide()


func _ready() -> void:
	set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	var shade := ColorRect.new()
	shade.color = Color(0.06, 0.05, 0.08, 0.7)
	shade.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	add_child(shade)
	var look := Theme.new()
	look.default_font = FONT
	look.default_font_size = FONT_SIZE
	_list.theme = look
	_list.scale = Vector2.ONE * SCALE
	_list.add_theme_constant_override("separation", 3)
	add_child(_list)


## items: Arrays of [text or a Callable that returns it, Callable to run, closes the menu].
func open(items: Array) -> void:
	_items = items
	for old in _list.get_children():
		_list.remove_child(old)
		old.queue_free()
	for item in items:
		var button := Button.new()
		button.custom_minimum_size = Vector2(190, 19)
		button.pressed.connect(_press.bind(item))
		_list.add_child(button)
	_label()
	_list.reset_size()
	_list.position = ((size - _list.get_combined_minimum_size() * SCALE) / 2.0).round()
	show()
	get_tree().paused = true
	(_list.get_child(0) as Button).grab_focus()


func close() -> void:
	if visible:
		hide()
		get_tree().paused = false
		closed.emit()


func _press(item: Array) -> void:
	if item[2]:
		close()
	item[1].call()
	if visible:
		_label()


func _label() -> void:
	for i in _items.size():
		var text: Variant = _items[i][0]
		(_list.get_child(i) as Button).text = text.call() if text is Callable else text


func _unhandled_input(event: InputEvent) -> void:
	if visible and (event.is_action_pressed("pause") or event.is_action_pressed("ui_cancel")):
		get_viewport().set_input_as_handled()
		close()
