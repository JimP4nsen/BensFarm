class_name SkillTree
extends Control
## The bag's skills as a tree: a bough for each branch (Blade, Ward, Wild), on it the rope's skill and the branch's
## two moves, and beside each the two leaves of rank 2 (variant A and B). Chosen with the D-pad, the stick or the
## mouse; choosing a skill opens its page (Trade.skill_page and move_page), whose "Back" comes here again.
## A move grows from the skill below it on its bough: until that is learned it is locked (bf::Farm::needs).
## What can be learned, and where it goes, the core decides through FarmSim.

signal chosen(move: bool, id: int)  ## a skill to open: move false: WorldSim.SKILL_*, true: WorldSim.ACTIVE_*
signal closed

const FONT := Hud.FONT
const FONT_SIZE := Hud.FONT_SIZE
const SCALE := 2.0
const DARK := Hud.DARK
const GOLD := Color("ffe9a0")
const BARK := Color("6b4a2e")
const BARK_LIGHT := Color("8a6440")
## By branch: Blade, Ward, Wild.
const BRANCHES := ["Blade", "Ward", "Wild"]
const COLOURS := [Color("e8705e"), Color("9fd4ff"), Color("8fcf5a")]
const COLUMN := 128.0  # between two boughs
const TIERS := [158.0, 114.0, 70.0]  # height of the rope's skill, the first move and the second move
const FORK := 178.0  # where the trunk splits into the boughs
const FOOT := 196.0  # the ground under the tree
const INFO := 204.0  # the top of the lines about the chosen skill
const RADIUS := 12.0
const LEAF := Vector2(26, -9)  # from a skill to its leaf of variant B; A is mirrored
const LEAF_RADIUS := 6.0

var farm: FarmSim
var _selected := Vector2i(0, 0)  # branch, tier
var _steps := 0


func _init() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	scale = Vector2.ONE * SCALE
	mouse_filter = Control.MOUSE_FILTER_STOP
	hide()


func open() -> void:
	size = get_viewport_rect().size / SCALE
	show()
	get_tree().paused = true
	queue_redraw()


## Hides it while a skill's page is open: the game stays paused.
func leave() -> void:
	hide()


func close() -> void:
	if visible:
		hide()
		get_tree().paused = false
		closed.emit()


## The skill at a place of the tree: [move, id].
static func skill_at(place: Vector2i) -> Array:
	if place.y == 0:
		return [false, place.x + 1]
	return [true, place.x + 1 + (place.y - 1) * 3]


## Where a skill sits: branch and tier.
static func place_of(move: bool, id: int) -> Vector2i:
	if not move:
		return Vector2i(id - 1, 0)
	return Vector2i((id - 1) % 3, 1 + (id - 1) / 3)


func select(move: bool, id: int) -> void:
	_selected = place_of(move, id)
	queue_redraw()


## Opens the page of the selected skill, as pressing confirm does.
func choose_selected() -> void:
	var skill := skill_at(_selected)
	chosen.emit(skill[0], skill[1])


func _process(_delta: float) -> void:
	if visible:
		_steps += 1
		queue_redraw()


func _unhandled_input(event: InputEvent) -> void:
	if not visible:
		return
	if event.is_action_pressed("ui_cancel") or event.is_action_pressed("pause") or event.is_action_pressed("inventory"):
		get_viewport().set_input_as_handled()
		close()
	elif event.is_action_pressed("ui_accept"):
		get_viewport().set_input_as_handled()
		choose_selected()
	elif event.is_action_pressed("ui_left") or event.is_action_pressed("ui_right"):
		get_viewport().set_input_as_handled()
		_selected.x = posmod(_selected.x + (1 if event.is_action_pressed("ui_right") else -1), 3)
	elif event.is_action_pressed("ui_up") or event.is_action_pressed("ui_down"):
		get_viewport().set_input_as_handled()
		_selected.y = clampi(_selected.y + (1 if event.is_action_pressed("ui_up") else -1), 0, TIERS.size() - 1)


func _gui_input(event: InputEvent) -> void:
	if event is InputEventMouseMotion or (event is InputEventMouseButton and event.pressed):
		var place := _place_under(event.position)
		if place.x >= 0:
			_selected = place
			if event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_LEFT:
				choose_selected()
		elif event is InputEventMouseButton and event.button_index == MOUSE_BUTTON_RIGHT:
			close()
		accept_event()


func _place_under(at: Vector2) -> Vector2i:
	for branch in 3:
		for tier in TIERS.size():
			if at.distance_to(_spot(Vector2i(branch, tier))) <= RADIUS + 4.0:
				return Vector2i(branch, tier)
	return Vector2i(-1, -1)


func _spot(place: Vector2i) -> Vector2:
	return Vector2(size.x / 2.0 + (place.x - 1) * COLUMN, TIERS[place.y])


# --- Drawing ---------------------------------------------------------------------------

func _draw() -> void:
	if farm == null:
		return
	draw_rect(Rect2(Vector2.ZERO, size), Color(0.06, 0.05, 0.08, 0.7))
	var panel := Rect2(size.x / 2.0 - 224, 6, 448, size.y - 12)
	preload("res://scripts/interface_art.gd").wood(self, panel)
	_draw_header(panel)
	_draw_trunk()
	for branch in 3:
		_draw_bough(branch)
	for branch in 3:
		for tier in TIERS.size():
			_draw_skill(Vector2i(branch, tier))
	_draw_info(panel)


func _draw_header(panel: Rect2) -> void:
	_text(panel.position + Vector2(10, 16), "Skills", GOLD)
	var points := farm.get_skill_points()
	var right := "%s     %d skill point%s" % [_level(), points, "" if points == 1 else "s"]
	_text(Vector2(panel.end.x - 10 - _width(right), panel.position.y + 16), right, GOLD if points > 0 else Color.WHITE)
	for branch in 3:
		var name: String = BRANCHES[branch]
		_text(Vector2(_spot(Vector2i(branch, 2)).x - _width(name) / 2.0, TIERS[2] - 24), name, COLOURS[branch])


func _level() -> String:
	var progress := farm.get_level_progress()
	if progress.y == 0:
		return "Level %d" % (farm.get_level() + 1)
	return "Level %d   %d/%d" % [farm.get_level() + 1, progress.x, progress.y]


## From the ground below the tree up to where it forks into its three boughs.
func _draw_trunk() -> void:
	var foot := Vector2(size.x / 2.0, FOOT)
	var fork := Vector2(size.x / 2.0, FORK)
	draw_line(foot + Vector2(-30, 0), foot + Vector2(30, 0), Color(BARK, 0.6), 1.0)
	for root in [-1.0, 1.0]:
		draw_polyline(PackedVector2Array([foot + Vector2(root * 3, -2), foot + Vector2(root * 9, 0), foot + Vector2(root * 16, 2)]), BARK, 2.0)
	draw_line(foot, fork, BARK, 7.0)
	draw_line(foot + Vector2(-2, 0), fork + Vector2(-2, 0), BARK_LIGHT, 1.0)


## A bough from the fork up through the branch's three skills, bright where the skills on it are learned.
func _draw_bough(branch: int) -> void:
	var fork := Vector2(size.x / 2.0, FORK)
	var base := _spot(Vector2i(branch, 0))
	var colour: Color = COLOURS[branch]
	var curve := PackedVector2Array()
	for i in 9:
		var t := i / 8.0
		var middle := Vector2(base.x, fork.y)
		curve.append(fork.lerp(middle, t).lerp(middle.lerp(base, t), t))
	draw_polyline(curve, BARK, 4.0)
	if _knows(Vector2i(branch, 0)):
		draw_polyline(curve, Color(colour, 0.5), 2.0)
	for tier in range(1, TIERS.size()):
		var from := _spot(Vector2i(branch, tier - 1))
		var to := _spot(Vector2i(branch, tier))
		draw_line(from, to, BARK, 4.0)
		draw_line(from + Vector2(-1, 0), to + Vector2(-1, 0), BARK_LIGHT, 1.0)
		if _knows(Vector2i(branch, tier - 1)) and _knows(Vector2i(branch, tier)):
			draw_line(from, to, Color(colour, 0.5), 2.0)


func _draw_skill(place: Vector2i) -> void:
	var at := _spot(place)
	var skill := skill_at(place)
	var move: bool = skill[0]
	var id: int = skill[1]
	var colour: Color = COLOURS[place.x]
	var learned := _knows(place)
	var variant := _variant(move, id)
	# The two leaves of rank 2: the chosen one full, the other one a faint outline.
	for side in [WorldSim.VARIANT_A, WorldSim.VARIANT_B]:
		var leaf := at + Vector2(LEAF.x * (-1 if side == WorldSim.VARIANT_A else 1), LEAF.y)
		draw_line(at + (leaf - at).normalized() * RADIUS, leaf - (leaf - at).normalized() * LEAF_RADIUS, BARK, 2.0)
		_draw_leaf(leaf, side, colour, variant == side, variant != WorldSim.VARIANT_NONE)
	# The skill itself.
	if place == _selected:
		var pulse := 0.6 + 0.4 * sin(_steps * 0.12)
		draw_circle(at, RADIUS + 4.0, Color(GOLD, 0.25 * pulse))
		draw_arc(at, RADIUS + 3.0, 0.0, TAU, 32, Color(GOLD, pulse), 1.0)
	draw_circle(at, RADIUS, Color("2a2024"))
	if learned:
		draw_circle(at, RADIUS - 1.0, colour.darkened(0.55))
	draw_arc(at, RADIUS, 0.0, TAU, 32, colour if learned else Color(colour, 0.45), 2.0 if learned else 1.0)
	var locked := _locked(place)
	_draw_glyph(move, id, at + Vector2(1, 1), Color("171111", 0.72))
	_draw_glyph(move, id, at, colour.lightened(0.3) if learned else Color(0.6, 0.6, 0.6, 0.3 if locked else 0.7))
	if locked:  # a small padlock: it grows from the skill below it
		var lock := at + Vector2(RADIUS - 5, 2)
		draw_arc(lock + Vector2(3, 0), 2.5, PI, TAU, 8, Color(GOLD, 0.8), 1.0)
		draw_rect(Rect2(lock + Vector2(0, 0), Vector2(7, 5)), Color(GOLD, 0.8))
		draw_rect(Rect2(lock + Vector2(3, 1), Vector2(1, 2)), DARK)
	if variant != WorldSim.VARIANT_NONE:
		_text(at + Vector2(-RADIUS - 7, RADIUS + 1), "II", GOLD)
	# Which button it is on.
	var button := _button(move, id)
	if button != "":
		var width := _width(button) + 6
		var badge := Rect2(at + Vector2(RADIUS - 2, 1), Vector2(width, 11))
		draw_rect(badge, DARK)
		draw_rect(badge, colour, false, 1.0)
		_text(badge.position + Vector2(3, 9), button, Color.WHITE)
	# Its name.
	var name: String = (Trade.ACTIVES if move else Trade.SKILLS)[id][0]
	var left := at + Vector2(-_width(name) / 2.0, RADIUS + 11)
	draw_rect(Rect2(left + Vector2(-2, -9), Vector2(_width(name) + 4, 11)), Color(DARK, 0.85))
	_text(left, name, Color.WHITE if learned else Color(1, 1, 1, 0.55))


func _draw_leaf(at: Vector2, side: int, colour: Color, chosen_one: bool, ranked: bool) -> void:
	var shape := PackedVector2Array()
	var tilt := -0.5 if side == WorldSim.VARIANT_A else 0.5
	for i in 12:
		var angle := i / 12.0 * TAU
		shape.append(at + Vector2(cos(angle) * LEAF_RADIUS * 0.8, sin(angle) * LEAF_RADIUS).rotated(tilt))
	if chosen_one:
		draw_colored_polygon(shape, colour)
	shape.append(shape[0])
	draw_polyline(shape, colour if ranked else Color(colour, 0.35), 1.0)
	var letter := "AB"[side - 1]
	_text(at + Vector2(-_width(letter) / 2.0, 4), letter, DARK if chosen_one else Color(colour, 0.8 if ranked else 0.4))


## A small picture of what the skill does, drawn in lines.
func _draw_glyph(move: bool, id: int, at: Vector2, ink: Color) -> void:
	var key := ("move" if move else "rope") + str(id)
	match key:
		"rope1":  # Blade: a quick cut
			draw_line(at + Vector2(-5, 5), at + Vector2(5, -5), ink, 2.0)
			draw_line(at + Vector2(-5, 1), at + Vector2(-1, 5), ink, 1.0)
		"rope2":  # Ward: braced behind a shield
			draw_colored_polygon(PackedVector2Array([at + Vector2(-5, -5), at + Vector2(5, -5), at + Vector2(5, 0),
					at + Vector2(0, 6), at + Vector2(-5, 0)]), ink)
		"rope3":  # Wild: roots come up
			draw_line(at + Vector2(-5, -4), at + Vector2(5, -4), ink, 1.0)
			for root in [[-3, -5, -4], [0, 0, 0], [3, 5, 4]]:
				draw_polyline(PackedVector2Array([at + Vector2(root[0], -4), at + Vector2(root[1], 1), at + Vector2(root[2], 5)]), ink, 1.0)
		"move1":  # Counter: crossed blades
			draw_line(at + Vector2(-5, 5), at + Vector2(5, -5), ink, 2.0)
			draw_line(at + Vector2(-5, -5), at + Vector2(5, 5), ink, 2.0)
		"move2":  # Bash: a shove
			draw_line(at + Vector2(-6, 0), at + Vector2(2, 0), ink, 2.0)
			draw_colored_polygon(PackedVector2Array([at + Vector2(1, -4), at + Vector2(6, 0), at + Vector2(1, 4)]), ink)
			draw_line(at + Vector2(-5, -4), at + Vector2(-2, -4), ink, 1.0)
			draw_line(at + Vector2(-5, 4), at + Vector2(-2, 4), ink, 1.0)
		"move3":  # Spores: a cloud
			draw_circle(at + Vector2(-3, 2), 2.5, ink)
			draw_circle(at + Vector2(3, 2), 2.5, ink)
			draw_circle(at + Vector2(0, -2), 3.0, ink)
			draw_rect(Rect2(at + Vector2(-6, -6), Vector2.ONE), ink)
			draw_rect(Rect2(at + Vector2(5, -5), Vector2.ONE), ink)
		"move4":  # Bleed: a drop
			draw_circle(at + Vector2(0, 2), 3.5, ink)
			draw_colored_polygon(PackedVector2Array([at + Vector2(-3, 1), at + Vector2(3, 1), at + Vector2(0, -6)]), ink)
		"move5":  # Thorns: spines all round
			draw_circle(at, 2.5, ink)
			for spine in 8:
				var out := Vector2.RIGHT.rotated(spine * TAU / 8.0)
				draw_line(at + out * 3.0, at + out * 6.5, ink, 1.0)
		"move6":  # Seedling: a sprout
			draw_line(at + Vector2(0, 6), at + Vector2(0, -1), ink, 1.0)
			for leaf in [[-1, -3.5, -2], [1, 3.5, -4]]:
				var shape := PackedVector2Array()
				for i in 8:
					var angle := i / 8.0 * TAU
					shape.append(at + Vector2(leaf[1], leaf[2]) + Vector2(cos(angle) * 3.0, sin(angle) * 1.6).rotated(leaf[0] * -0.5))
				draw_colored_polygon(shape, ink)


## What the selected skill does, its rank and where it is, and how to choose.
func _draw_info(panel: Rect2) -> void:
	var skill := skill_at(_selected)
	var move: bool = skill[0]
	var id: int = skill[1]
	var named: Array = (Trade.ACTIVES if move else Trade.SKILLS)[id]
	var variants: Array = (Trade.ACTIVE_VARIANTS if move else Trade.SKILL_VARIANTS)[id]
	var variant := _variant(move, id)
	var top := INFO
	draw_line(Vector2(panel.position.x + 8, top - 2), Vector2(panel.end.x - 8, top - 2), Color("5a3a2c"), 1.0)
	var x := panel.position.x + 12
	var title: String = ("" if move else "Rope: ") + named[0]
	var state := ""
	if _locked(_selected):
		state = "locked: learn %s first" % Trade.needs(id)
	elif not _knows(_selected):
		state = "not learned yet: a skill point" if farm.get_skill_points() > 0 else "not learned yet: it takes a skill point"
	elif variant == WorldSim.VARIANT_NONE:
		state = "rank 1. A second point: rank 2, A or B"
	else:
		state = "rank 2 %s: %s" % ["AB"[variant - 1], variants[variant - 1][0]]
	var button := _button(move, id)
	if button != "":
		state += ", on " + button
	_text(Vector2(x, top + 11), title, COLOURS[_selected.x])
	_text(Vector2(x + _width(title) + 8, top + 11), state, Color(1, 1, 1, 0.7))
	_text(Vector2(x, top + 24), named[1], Color.WHITE)
	_text(Vector2(x, top + 37), "A %s: %s     B %s: %s" % [variants[0][0], variants[0][1], variants[1][0], variants[1][1]],
			Color(1, 1, 1, 0.55))
	var hint := "%s: open     %s: close     Try them at the banner in the training room" % _buttons()
	_text(Vector2(x, panel.end.y - 5), hint, Color(GOLD, 0.8))


func _buttons() -> Array:
	var controls := get_node_or_null("/root/Controls")
	if controls and controls.uses_pad:
		return ["A", "B"]
	return ["Enter", "Esc"]


func _knows(place: Vector2i) -> bool:
	var skill := skill_at(place)
	return farm.knows_active(skill[1]) if skill[0] else farm.knows_skill(skill[1])


## A move that cannot be learned yet: what it grows from is not learned.
func _locked(place: Vector2i) -> bool:
	var skill := skill_at(place)
	return skill[0] and not farm.knows_active(skill[1]) and not farm.is_unlocked(skill[1])


func _variant(move: bool, id: int) -> int:
	return farm.get_active_variant(id) if move else farm.get_skill_variant(id)


## The button a skill is on, by the pad's names as the bag gives them, or "".
func _button(move: bool, id: int) -> String:
	if not move:
		return "R1" if farm.get_skill() == id else ""
	var slot := farm.get_slots().find(id)
	return "" if slot < 0 else Trade.SLOT_NAMES[slot]


func _width(text: String) -> float:
	return FONT.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE).x


func _text(at: Vector2, text: String, colour := Color.WHITE) -> void:
	draw_string(FONT, at + Vector2.ONE, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, Color(0, 0, 0, colour.a))
	draw_string(FONT, at, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, colour)
