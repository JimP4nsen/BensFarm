class_name WinchGame
extends Control
## The mini-game of the well: hold the button to crank the stones up, steer against the swinging.
## The rules are in core/winch.h. Everything else stands still while it is open.

signal finished(stars: int)
signal closed

const FONT := preload("res://fonts/text.fnt")
const FONT_SIZE := 11
const SCALE := 2.0
const SHAFT := preload("res://art/winch_shaft.png")
const BUCKET := preload("res://art/winch_bucket.png")
const DARK := Color("1a1418")
const STONE_DARK := Color("4c4654")
const ROPE := Color("d23c34")
const GREEN := Color("6fae48")
const YELLOW := Color("e8b23c")
const RED := Color("c8382c")
const CRANK_SOUND := 14  # steps

enum {READY, PLAY, DONE}

var sfx: Sfx
var haptics: Haptics
var confirm := "A"  ## names of the buttons, for the texts
var back := "B"

var winch := WinchSim.new()
var phase := READY
var _steps := 0
var _slips := 0
var _released := false  # the button that opened this does not count


func _init() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	scale = Vector2.ONE * SCALE
	mouse_filter = Control.MOUSE_FILTER_IGNORE
	hide()


func open(game_seed: int) -> void:
	winch.start(game_seed)
	phase = READY
	_steps = 0
	_slips = 0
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
	_steps += 1
	match phase:
		READY:
			if pressed and _released:
				phase = PLAY
		PLAY:
			winch.step(Input.get_axis("move_left", "move_right"), pressed)
			if pressed and _steps % CRANK_SOUND == 0 and not winch.is_slipping():
				sfx.play("crank")
			if winch.get_slips() > _slips:
				_slips = winch.get_slips()
				sfx.play("slip")
				haptics.pulse(120, 0.8)
			if winch.is_done():
				phase = DONE
				_released = false
				sfx.play("clear", 0.0)
		DONE:
			if pressed and _released:
				close()
				finished.emit(winch.get_stars())
				return
	queue_redraw()


func _unhandled_input(event: InputEvent) -> void:
	if visible and phase != DONE and (event.is_action_pressed("ui_cancel") or event.is_action_pressed("pause")):
		get_viewport().set_input_as_handled()
		close()


func _draw() -> void:
	var screen := get_viewport_rect().size / SCALE
	draw_rect(Rect2(Vector2.ZERO, screen), Color(0.06, 0.05, 0.08, 0.85))
	var middle := roundf(screen.x / 2.0)
	var shaft_size := SHAFT.get_size() / SCALE
	draw_texture_rect(SHAFT, Rect2(middle - shaft_size.x / 2.0, 22, shaft_size.x, shaft_size.y), false)
	_draw_load(middle)
	_draw_gauge(middle, screen.y - 42)
	_draw_height(middle + 92)

	var text := "Hold %s: crank      Left and right: keep the load straight" % confirm
	match phase:
		READY:
			_centered(middle, screen.y - 12, "%s: start      %s: later" % [confirm, back])
			_centered(middle, 16, text, YELLOW)
		PLAY:
			_centered(middle, 16, text)
			if winch.is_slipping():
				_centered(middle, 120, "It slips!", Color("ff8a70"))
		DONE:
			_centered(middle, 16, "The well works again")
			for i in 3:
				_star(Vector2(middle - 30 + i * 30, 120), YELLOW if i < winch.get_stars() else STONE_DARK)
			_centered(middle, screen.y - 12, "%s: go on" % confirm)


func _draw_load(middle: float) -> void:
	var top := Vector2(middle, 28)
	var length := lerpf(150.0, 42.0, winch.get_height())
	var end := top + Vector2.DOWN.rotated(-winch.get_swing() * minf(0.9, 36.0 / length)) * length
	draw_line(top, end, Color("482434"), 2.5)
	draw_line(top, end, ROPE, 1.0)
	var lean := -winch.get_swing() * 0.5
	draw_set_transform(end, lean)
	var bucket_size := BUCKET.get_size() / SCALE
	draw_texture_rect(BUCKET, Rect2(Vector2(-bucket_size.x / 2.0, 0), bucket_size), false)
	draw_set_transform(Vector2.ZERO)


## How far it swings: green is fast, red is slow and close to slipping.
func _draw_gauge(middle: float, y: float) -> void:
	const HALF := 80.0
	draw_rect(Rect2(middle - HALF - 2, y - 2, HALF * 2 + 4, 12), DARK)
	draw_rect(Rect2(middle - HALF, y, HALF * 2, 8), RED)
	draw_rect(Rect2(middle - HALF * winch.get_wide(), y, HALF * 2 * winch.get_wide(), 8), YELLOW)
	draw_rect(Rect2(middle - HALF * winch.get_straight(), y, HALF * 2 * winch.get_straight(), 8), GREEN)
	var x := middle + winch.get_swing() * HALF
	draw_rect(Rect2(x - 2, y - 4, 4, 16), DARK)
	draw_rect(Rect2(x - 1, y - 3, 2, 14), Color.WHITE)


func _draw_height(x: float) -> void:
	const TALL := 150.0
	draw_rect(Rect2(x, 34, 10, TALL + 4), DARK)
	var done := roundf(TALL * winch.get_height())
	draw_rect(Rect2(x + 2, 36 + TALL - done, 6, done), Color("f0c860"))
	for notch in range(1, 6):  # it slips back to these
		draw_rect(Rect2(x - 3, 36 + TALL - TALL * notch / 6.0, 16, 1), Color(1, 1, 1, 0.5))


func _star(at: Vector2, colour: Color) -> void:
	var points := PackedVector2Array()
	for i in 10:
		points.append(at + Vector2.UP.rotated(i * TAU / 10.0) * (12.0 if i % 2 == 0 else 5.0))
	draw_colored_polygon(points, colour)


func _centered(x: float, y: float, text: String, colour := Color.WHITE) -> void:
	var width := FONT.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE).x
	var at := Vector2(roundf(x - width / 2.0), y)
	draw_string(FONT, at + Vector2.ONE, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, Color.BLACK)
	draw_string(FONT, at, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, colour)
