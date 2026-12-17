class_name Hud
extends Control
## Health, the rope, the wave, and messages. Drawn in pixels of the font, shown at twice the size.

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11
const SCALE := 2.0
const DARK := Color("1a1418")
const MESSAGE_STEPS := 100

var sim: WorldSim
var prompt := ""      ## a line at the bottom, e.g. what the interact button does here
var rope_button := ""
var fighting := false ## shows the wave

var _message := ""
var _message_age := 0
var _shown_health := 1.0  # follows the real one slowly, so a loss can be seen


func _init() -> void:
	scale = Vector2.ONE * SCALE
	mouse_filter = Control.MOUSE_FILTER_IGNORE


func say(text: String) -> void:
	_message = text
	_message_age = 0


## Called once per physics step.
func advance() -> void:
	_message_age += 1
	_shown_health = move_toward(_shown_health, _health(), 0.008) if _shown_health > _health() else _health()
	queue_redraw()


func _health() -> float:
	return sim.get_player_health() / float(sim.get_player_max_health())


func _draw() -> void:
	if sim == null:
		return
	var screen := get_viewport_rect().size / SCALE
	draw_rect(Rect2(8, 8, 104, 10), DARK)
	draw_rect(Rect2(10, 10, 100 * _shown_health, 6), Color("f0c860"))
	draw_rect(Rect2(10, 10, 100 * _health(), 6), Color("c8382c"))
	draw_rect(Rect2(10, 10, 100 * _health(), 2), Color("e8705e"))

	var ready := sim.get_hitch_ready()
	draw_rect(Rect2(8, 21, 44, 5), DARK)
	draw_rect(Rect2(9, 22, 42 * ready, 3), Color("d23c34") if ready >= 1.0 else Color("7c4a48"))
	_text(Vector2(56, 28), "Rope  " + rope_button, Color.WHITE if ready >= 1.0 else Color(1, 1, 1, 0.5))

	if fighting and sim.get_wave() > 0:
		var text := "Wave %d   %d left" % [sim.get_wave(), sim.get_enemies_left()]
		_text(Vector2(screen.x - 8 - _width(text), 18), text)
	if _message != "" and _message_age < MESSAGE_STEPS:
		var alpha := clampf((MESSAGE_STEPS - _message_age) / 25.0, 0.0, 1.0)
		draw_set_transform(Vector2(screen.x / 2.0 - _width(_message), screen.y * 0.3), 0.0, Vector2(2, 2))
		_text(Vector2.ZERO, _message, Color(1.0, 0.95, 0.75, alpha))
		draw_set_transform(Vector2.ZERO)
	if prompt != "":
		var width := _width(prompt)
		draw_rect(Rect2(roundf((screen.x - width) / 2.0) - 6, screen.y - 30, width + 12, 17), Color(DARK, 0.75))
		_text(Vector2(roundf((screen.x - width) / 2.0), screen.y - 17), prompt)


func _width(text: String) -> float:
	return FONT.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE).x


func _text(at: Vector2, text: String, colour := Color.WHITE) -> void:
	draw_string(FONT, at + Vector2.ONE, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, Color(0, 0, 0, colour.a))
	draw_string(FONT, at, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, colour)
