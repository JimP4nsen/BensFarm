class_name PauseMenu
extends Control
## The pause menu, also used for trading. The owner gives it the lines; the game stands still while it is open.

signal closed

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11
const SCALE := 2.0

var _list := VBoxContainer.new()
var _title := Label.new()
var _frame := Panel.new()
var _title_text: Variant = ""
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
	_frame.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_frame.add_theme_stylebox_override("panel", _lined_box("211719", "9c703f", 2))
	_frame.hide()
	add_child(_frame)
	var look := Theme.new()
	look.default_font = FONT
	look.default_font_size = FONT_SIZE
	_list.theme = look
	_list.scale = Vector2.ONE * SCALE
	_list.add_theme_constant_override("separation", 3)
	add_child(_list)
	_title.theme = look
	_title.scale = Vector2.ONE * SCALE
	_title.add_theme_color_override("font_color", Color("ffe9a0"))
	_title.add_theme_color_override("font_shadow_color", Color.BLACK)
	_title.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	add_child(_title)


## items: Arrays of [text or a Callable that returns it, Callable to run, closes the menu] and, if
## wanted, [..., Callable that returns whether it can be chosen, item column or a Texture2D].
func open(items: Array, title: Variant = "", width := 190, workshop := false, parchment := false) -> void:
	_items = items
	_title_text = title
	for old in _list.get_children():
		_list.remove_child(old)
		old.queue_free()
	for item in items:
		var button := Button.new()
		button.custom_minimum_size = Vector2(width, 21 if workshop else 19)
		if item.size() > 4 and item[4] != null:
			button.icon = item[4] if item[4] is Texture2D else Items.icon(item[4])
			button.expand_icon = true
			button.alignment = HORIZONTAL_ALIGNMENT_LEFT
		_style_workshop_button(button)
		button.pressed.connect(_press.bind(item))
		_list.add_child(button)
	_label()
	_list.reset_size()
	var room := _list.get_combined_minimum_size() * SCALE
	_title.reset_size()
	var above := _title.get_combined_minimum_size() * SCALE if _title.text else Vector2.ZERO
	_list.position = ((size - room + Vector2(0, above.y)) / 2.0).round()
	_title.position = Vector2(roundf((size.x - above.x) / 2.0), _list.position.y - above.y - 8)
	var content := Rect2(_list.position, room)
	if _title.text:
		content = content.merge(Rect2(_title.position, above))
	var border := content.grow(10)
	_frame.hide()
	_title.add_theme_color_override("font_color", Color("422a20" if parchment else "ffe9a0"))
	_title.add_theme_color_override("font_shadow_color", Color.TRANSPARENT if parchment else Color.BLACK)
	var panel := _lined_box("e1c798" if parchment else "211719", "9c703f", 2)
	_frame.add_theme_stylebox_override("panel", panel)
	_frame.position = border.position
	_frame.size = border.size
	_frame.show()
	show()
	get_tree().paused = true
	for button: Button in _list.get_children():
		if not button.disabled:
			button.grab_focus()
			break


func _style_workshop_button(button: Button) -> void:
	button.add_theme_stylebox_override("normal", _lined_box("38281f", "6e4b33"))
	button.add_theme_stylebox_override("hover", _lined_box("503722", "be874d"))
	button.add_theme_stylebox_override("pressed", _lined_box("684529", "efc278"))
	button.add_theme_stylebox_override("disabled", _lined_box("2c2220", "524038"))
	var focus := _lined_box("000000", "efc278", 2)
	focus.draw_center = false
	button.add_theme_stylebox_override("focus", focus)
	button.add_theme_color_override("font_color", Color("f6e1bf"))
	button.add_theme_color_override("font_disabled_color", Color("bdac96"))
	button.add_theme_constant_override("h_separation", 10)


func _lined_box(fill: String, edge: String, thickness := 1) -> StyleBoxFlat:
	var box := StyleBoxFlat.new()
	box.bg_color = Color(fill)
	box.border_color = Color(edge)
	box.set_border_width_all(thickness)
	box.content_margin_left = 6.0
	box.content_margin_right = 6.0
	box.content_margin_top = 2.0
	box.content_margin_bottom = 2.0
	return box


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
		var button: Button = _list.get_child(i)
		button.text = text.call() if text is Callable else text
		if _items[i].size() > 3:
			button.disabled = not _items[i][3].call()
	_title.text = _title_text.call() if _title_text is Callable else _title_text


func _unhandled_input(event: InputEvent) -> void:
	if visible and (event.is_action_pressed("pause") or event.is_action_pressed("ui_cancel")):
		get_viewport().set_input_as_handled()
		close()
