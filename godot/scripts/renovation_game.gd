class_name RenovationGame
extends Control
## The mini-games of the renovations: nail the roof, mend the fence, raise the barn, fire the forge. The
## rules are in core/renovation.h. Like the winch, everything else stands still while it is open.

signal finished(project: int, stars: int)
signal closed

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11
const SCALE := 2.0
const DARK := Color("1a1418")
const PANEL := Color("21191a")
const EDGE := Color("986740")
const CREAM := Color("fff0d4")
const WOOD := Color("9a6a3c")
const WOOD_LIGHT := Color("c89458")
const GREEN := Color("9ddd68")
const YELLOW := Color("e8b23c")
const RED := Color("c8382c")
const TITLES := ["Nail the roof", "Mend the fence", "Raise the barn", "Fire the forge"]
const DONE_TITLES := ["The roof is tight", "The fence stands again", "The barn stands square", "The forge is hot"]
const SCENES := [
	preload("res://art/renovation_roof.png"),
	preload("res://art/renovation_fence.png"),
	preload("res://art/renovation_barn.png"),
	preload("res://art/renovation_forge.png"),
]

enum {READY, PLAY, DONE}

var sfx: Sfx
var haptics: Haptics
var confirm := "A"  ## names of the buttons, for the texts
var back := "B"

var game := RenovationSim.new()
var phase := READY
var _progress := 0
var _mistakes := 0
var _released := false  # the button that opened this does not count


func _init() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	scale = Vector2.ONE * SCALE
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	hide()


func open(project: int, game_seed: int) -> void:
	game.start(project, game_seed)
	phase = READY
	_progress = 0
	_mistakes = 0
	_released = false
	show()
	get_tree().paused = true


func close() -> void:
	hide()
	get_tree().paused = false
	closed.emit()


func _physics_process(_delta: float) -> void:
	if visible:
		advance()


## One step of 1/60 s.
func advance() -> void:
	var pressed := Input.is_action_pressed("attack")
	_released = _released or not pressed
	match phase:
		READY:
			if pressed and _released:
				phase = PLAY
		PLAY:
			game.step(Input.get_axis("move_left", "move_right"), pressed)
			if game.get_progress() > _progress:
				_progress = game.get_progress()
				if game.get_project() != FarmSim.PROJECT_FORGE:
					sfx.play("thud")
			if game.get_mistakes() > _mistakes:
				_mistakes = game.get_mistakes()
				sfx.play("slip")
				haptics.pulse(100, 0.6)
			if game.is_done():
				phase = DONE
				_released = false
				sfx.play("clear", 0.0)
		DONE:
			if pressed and _released:
				close()
				finished.emit(game.get_project(), game.get_stars())
				return
	queue_redraw()


func _unhandled_input(event: InputEvent) -> void:
	if visible and phase != DONE and (event.is_action_pressed("dodge") or event.is_action_pressed("ui_cancel")
			or event.is_action_pressed("pause")):
		get_viewport().set_input_as_handled()
		close()


func _how() -> String:
	match game.get_project():
		FarmSim.PROJECT_ROOF:
			return "%s when the drop reaches the line" % confirm
		FarmSim.PROJECT_FENCE:
			return "%s when the plank lies over the gap" % confirm
		FarmSim.PROJECT_BARN:
			return "Push left or right when the arrow reaches its mark"
	return "Hold %s to pump, let go to cool. Stay in the green" % confirm


func _draw() -> void:
	if not visible:
		return
	var screen := get_viewport_rect().size / SCALE
	var middle := roundf(screen.x / 2.0)
	var project := game.get_project()
	draw_texture_rect(SCENES[project], Rect2(Vector2.ZERO, screen), false)
	draw_rect(Rect2(Vector2.ZERO, screen), Color(DARK, 0.18))
	if phase == DONE:
		_panel(Rect2(middle - 104, 79, 208, 112))
		_centered(middle, 103, DONE_TITLES[project], CREAM, 14)
		for i in 3:
			_star(Vector2(middle - 30 + i * 30, 133), YELLOW if i < game.get_stars() else Color("695149"))
		_centered(middle, 171, "%s  Continue" % confirm)
		return

	_panel(Rect2(middle - 161, 7, 322, 40))
	_centered(middle, 24, TITLES[project], CREAM, 14)
	_centered(middle, 39, _how())
	match project:
		FarmSim.PROJECT_ROOF:
			_draw_roof(middle)
		FarmSim.PROJECT_FENCE:
			_draw_fence(middle)
		FarmSim.PROJECT_BARN:
			_draw_barn(middle)
		_:
			_draw_forge(middle)
	_draw_progress(middle, screen.y - 18)
	if phase == READY:
		_panel(Rect2(middle - 106, screen.y - 53, 212, 19))
		_centered(middle, screen.y - 40, "%s  Start       %s  Later" % [confirm, back])


func _panel(rect: Rect2) -> void:
	draw_rect(Rect2(rect.position + Vector2(2, 2), rect.size), Color(DARK, 0.78))
	draw_rect(rect, PANEL)
	draw_rect(rect, EDGE, false)


## Timing bands use the same bounds as the simulation, with a bright center mark.
func _timing_band(x: float, y: float, width: float, height: float, active: bool) -> void:
	var bounds := Rect2(x - width / 2, y - height / 2, width, height)
	draw_rect(bounds, Color(GREEN, 0.34 if active else 0.16))
	draw_rect(bounds, GREEN if active else WOOD_LIGHT, false)
	draw_rect(Rect2(x - width / 2, y, width, 1), CREAM if active else WOOD_LIGHT)


## A drop falls from the eaves on the beat; a shingle for every nail.
func _draw_roof(middle: float) -> void:
	_panel(Rect2(middle - 91, 166, 182, 49))
	for i in game.get_goal():
		var row := i / 10
		var at := Vector2(middle - 83 + (i % 10) * 16 + row % 2 * 6, 201 - row * 13)
		var placed := i < game.get_progress()
		draw_rect(Rect2(at, Vector2(14, 11)), Color("b45833") if placed else Color("47302b"))
		draw_rect(Rect2(at, Vector2(14, 2)), Color("ec945a") if placed else Color("624236"))
		if i < game.get_progress():
			draw_rect(Rect2(at + Vector2(6, 4), Vector2(2, 2)), DARK)
	var strike := 135.0
	var drop := lerpf(56.0, strike, game.get_cursor() / float(game.get_target()))
	var near := absi(game.get_cursor() - game.get_target()) <= game.get_window() and not game.is_resting()
	draw_rect(Rect2(middle - 5, 54, 10, 102), Color(DARK, 0.64))
	_timing_band(middle, strike, 48, 2 * (strike - 56) * game.get_window() / game.get_target(), near)
	if drop <= 161:
		draw_rect(Rect2(middle - 2, drop - 7, 4, 8), Color("769fc3"))
		draw_rect(Rect2(middle - 4, drop - 2, 8, 6), Color("8cd2ed"))
		draw_rect(Rect2(middle - 2, drop - 2, 3, 3), Color("e6f9ff"))


func _draw_fence(middle: float) -> void:
	const HALF := 140.0
	var y := 135.0
	var gap := middle - HALF + game.get_target() / 1000.0 * HALF * 2.0
	var half := game.get_window() / 1000.0 * HALF * 2.0
	var aligned := absi(game.get_cursor() - game.get_target()) <= game.get_window() and not game.is_resting()
	_panel(Rect2(middle - HALF - 18, y - 18, HALF * 2 + 36, 36))
	draw_rect(Rect2(middle - HALF, y - 1, HALF * 2, 2), EDGE)
	_timing_band(gap, y, half * 2, 29, aligned)
	if not game.is_resting():
		var plank := middle - HALF + game.get_cursor() / 1000.0 * HALF * 2.0
		draw_rect(Rect2(plank - 14, y - 7, 28, 14), DARK)
		draw_rect(Rect2(plank - 13, y - 6, 26, 12), WOOD)
		draw_rect(Rect2(plank - 13, y - 6, 26, 3), WOOD_LIGHT)
		draw_rect(Rect2(plank - 11, y + 2, 15, 1), EDGE)
		draw_rect(Rect2(plank - 1, y - 10, 2, 20), CREAM)
	for i in game.get_goal():
		var at := Vector2(middle - 65 + i * 11, y + 24)
		draw_rect(Rect2(at, Vector2(8, 14)), WOOD_LIGHT if i < game.get_progress() else DARK)


## Two ropes and a beam; a call falls along one of the ropes.
func _draw_barn(middle: float) -> void:
	var line := 139.0
	var top := 57.0
	var rise := float(game.get_progress()) / game.get_goal() * 23.0
	var beam := Vector2(middle - 82, 205 - rise)
	draw_rect(Rect2(beam + Vector2(0, 3), Vector2(164, 13)), DARK)
	draw_rect(Rect2(beam, Vector2(164, 12)), WOOD)
	draw_rect(Rect2(beam, Vector2(164, 3)), WOOD_LIGHT)
	draw_rect(Rect2(beam + Vector2(4, 8), Vector2(156, 1)), EDGE)
	var active := phase == PLAY and not game.is_resting() and game.get_cursor() > 0
	var near := active and absi(game.get_cursor() - game.get_target()) <= game.get_window()
	for side in [-1, 1]:
		var x: float = middle + side * 50.0
		draw_line(Vector2(x + 1, top), Vector2(x + 1, beam.y), DARK, 4.0)
		draw_line(Vector2(x, top), Vector2(x, beam.y), WOOD_LIGHT, 2.0)
		_timing_band(x, line, 38, 2 * (line - top) * game.get_window() / game.get_target(),
				near and game.get_side() == side)
		_panel(Rect2(x - 21, line + 14, 42, 16))
		_centered(x, line + 26, "Left" if side < 0 else "Right")
	if active:
		var x := middle + game.get_side() * 50.0
		var y := lerpf(top, line, game.get_cursor() / float(game.get_target()))
		var arrow := PackedVector2Array()
		for p: Vector2 in [Vector2(10, 0), Vector2(-2, -9), Vector2(-2, 9)]:
			arrow.append(Vector2(x, y) + Vector2(p.x * game.get_side(), p.y))
		draw_colored_polygon(arrow, GREEN if near else YELLOW)
		arrow.append(arrow[0])
		draw_polyline(arrow, DARK, 2.0)


func _draw_forge(middle: float) -> void:
	const TALL := 130.0
	const BOTTOM := 197.0
	_panel(Rect2(middle - 21, BOTTOM - TALL - 7, 42, TALL + 14))
	draw_rect(Rect2(middle - 7, BOTTOM - TALL, 14, TALL), DARK)
	for i in range(0, 11):
		var y := BOTTOM - i * TALL / 10
		draw_rect(Rect2(middle - 17, y, 5, 1), EDGE)
		draw_rect(Rect2(middle + 12, y, 5, 1), EDGE)
	var band := game.get_window() / 1000.0 * TALL
	var centre := BOTTOM - game.get_target() / 1000.0 * TALL
	var in_range := absi(game.get_cursor() - game.get_target()) <= game.get_window() and not game.is_resting()
	draw_rect(Rect2(middle - 18, centre - band, 36, band * 2), Color(GREEN, 0.31))
	draw_rect(Rect2(middle - 18, centre - band, 36, band * 2), GREEN, false)
	var heat := game.get_cursor() / 1000.0 * TALL
	draw_rect(Rect2(middle - 6, BOTTOM - heat, 12, heat), RED if game.is_resting() else Color("d87a34"))
	draw_rect(Rect2(middle - 3, BOTTOM - heat, 3, heat), YELLOW)
	draw_rect(Rect2(middle - 18, BOTTOM - heat - 1, 36, 3), DARK)
	draw_rect(Rect2(middle - 17, BOTTOM - heat, 34, 1), CREAM if not in_range else GREEN)


func _draw_progress(middle: float, y: float) -> void:
	const HALF := 100.0
	_panel(Rect2(middle - HALF - 4, y - 4, HALF * 2 + 8, 13))
	draw_rect(Rect2(middle - HALF, y - 1, HALF * 2, 7), DARK)
	var filled := floorf(HALF * 2 * game.get_progress() / game.get_goal())
	draw_rect(Rect2(middle - HALF, y - 1, filled, 7), Color("bc7937"))
	draw_rect(Rect2(middle - HALF, y - 1, filled, 2), YELLOW)


func _star(at: Vector2, colour: Color) -> void:
	var points := PackedVector2Array()
	for i in 10:
		points.append(at + Vector2.UP.rotated(i * TAU / 10.0) * (12.0 if i % 2 == 0 else 5.0))
	draw_colored_polygon(points, colour)
	points.append(points[0])
	draw_polyline(points, CREAM if colour == YELLOW else EDGE, 1.0)


func _centered(x: float, y: float, text: String, colour := CREAM, font_size := FONT_SIZE) -> void:
	var width := FONT.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x
	var at := Vector2(roundf(x - width / 2.0), y)
	draw_string(FONT, at + Vector2.ONE, text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, Color.BLACK)
	draw_string(FONT, at, text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, colour)
