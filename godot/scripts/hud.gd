class_name Hud
extends Control
## Fighting: health, the rope, the wave, loot, food. Farm: the day, money, what is in hand. Messages. Drawn in pixels of the font, shown at twice the size.

const FONT := preload("res://fonts/text.fnt")
const InterfaceArt := preload("res://scripts/interface_art.gd")
const FONT_SIZE := 11
const SCALE := 2.0
const DARK := Color("1a1418")
const CAN := preload("res://art/can.png")
const MESSAGE_STEPS := 100
const SEASON_COLOURS := [Color("a9d66c"), Color("f2c95c"), Color("e59a5a")]  # by FarmSim.get_season()

var sim: WorldSim
var prompt := ""      ## a line at the bottom, e.g. what the interact button does here
var rope_button := ""
var attack_button := "" ## for the bar of the special attack
var slot_buttons := ["R2", "L1", "L2"]  ## the buttons' names as the player knows them
var fighting := false ## shows health and the wave instead of the day and the money
var farm: FarmSim
var goal := ""
var goal_more := ""  ## a second line below it
var shows_can := false ## how much water is left
var slots: Array = [] ## of [item, count], bottom left
var slot := 0         ## the chosen one
var slot_hint := ""
var note: Array = []  ## lines above the prompt: what is at stake at the rope, or what happened after a defeat

var _message := ""
var _message_age := 0
var _later: Array = []  # messages that wait for the one shown
var _shown_health := 1.0  # follows the real one slowly, so a loss can be seen


func _init() -> void:
	scale = Vector2.ONE * SCALE
	mouse_filter = Control.MOUSE_FILTER_IGNORE


func say(text: String) -> void:
	_message = text
	_message_age = 0
	_later.clear()


## After the message shown now, or at once if there is none.
func say_after(text: String) -> void:
	if _message == "" or _message_age >= MESSAGE_STEPS:
		say(text)
	else:
		_later.append(text)


## Called once per physics step.
func advance() -> void:
	_message_age += 1
	if _message_age >= MESSAGE_STEPS and _later:
		_message = _later.pop_front()
		_message_age = 0
	_shown_health = move_toward(_shown_health, _health(), 0.008) if _shown_health > _health() else _health()
	queue_redraw()


func _health() -> float:
	return sim.get_player_health() / float(sim.get_player_max_health())


func _draw() -> void:
	if sim == null:
		return
	var screen := get_viewport_rect().size / SCALE
	if fighting:
		_draw_fight(screen)
	elif farm:
		_draw_farm(screen)
	_draw_slots(screen)
	if _message != "" and _message_age < MESSAGE_STEPS:
		var alpha := clampf((MESSAGE_STEPS - _message_age) / 25.0, 0.0, 1.0)
		draw_set_transform(Vector2(screen.x / 2.0 - _width(_message), screen.y * 0.3), 0.0, Vector2(2, 2))
		_text(Vector2.ZERO, _message, Color(1.0, 0.95, 0.75, alpha))
		draw_set_transform(Vector2.ZERO)
	if note:
		_draw_note(screen)
	if prompt != "":
		var width := _width(prompt)
		InterfaceArt.wood(self, Rect2(roundf((screen.x - width) / 2.0) - 6, screen.y - 48, width + 12, 17))
		_text(Vector2(roundf((screen.x - width) / 2.0), screen.y - 35), prompt)


func _draw_note(screen: Vector2) -> void:
	var width := 0.0
	for line: String in note:
		width = maxf(width, _width(line))
	var top := screen.y - 56 - note.size() * 13
	draw_rect(Rect2(roundf((screen.x - width) / 2.0) - 8, top, width + 16, note.size() * 13 + 6), Color(DARK, 0.8))
	for i in note.size():
		_text(Vector2(roundf((screen.x - width) / 2.0), top + 13 + i * 13), note[i], Color("ffe9a0") if i == 0 else Color.WHITE)


func _draw_farm(screen: Vector2) -> void:
	var minute := farm.get_minute() / 10 * 10
	var time := "Day %d   %d:%02d" % [farm.get_day(), minute / 60, minute % 60]
	if farm.is_raining():
		time += "   Rain"
	var season: String = Items.SEASONS[farm.get_season()]
	var width := maxf(maxf(_width(time) + 15, 75), 24 + _width(str(farm.get_money())) + _width(season)) + 12
	InterfaceArt.wood(self, Rect2(8, 8, width, 32))
	InterfaceArt.clock(self, Vector2(18, 17), minute)
	_text(Vector2(28, 20), time)
	_icon(Items.COIN, Vector2(13, 25), 12)
	_text(Vector2(29, 35), str(farm.get_money()), Color("ffe9a0"))
	_text(Vector2(2 + width - _width(season), 35), season, SEASON_COLOURS[farm.get_season()])
	_draw_stamina(Vector2(8, 43), width)
	if shows_can:
		var full := farm.get_water() / float(farm.get_can_size())
		InterfaceArt.wood(self, Rect2(8, 63, width, 18))
		draw_texture_rect(CAN, Rect2(11, 64, 20, 15), false)
		draw_rect(Rect2(35, 69, 42, 6), DARK)
		draw_rect(Rect2(36, 70, 40 * full, 4), Color("5aaed8"))
		draw_rect(Rect2(36, 70, 40 * full, 1), Color("a9e2f2"))
		if full == 0.0:
			draw_rect(Rect2(35, 69, 42, 6), Color("ff6a5a"), false, 1.0)
	var top := 8
	for line: String in [goal, goal_more]:
		if line != "":
			InterfaceArt.wood(self, Rect2(screen.x - 20 - _width(line), top, _width(line) + 12, 17))
			_text(Vector2(screen.x - 14 - _width(line), top + 12), line)
			top += 20


## How much work Ben has left in him today, beside a bolt: green, yellow below half, red and pulsing when he is
## tired. When it is empty he collapses.
func _draw_stamina(at: Vector2, width: float) -> void:
	var share := farm.get_stamina() / float(FarmSim.STAMINA)
	var tired := farm.get_stamina() < FarmSim.TIRED
	InterfaceArt.wood(self, Rect2(at, Vector2(width, 18)))
	var bolt := PackedVector2Array([Vector2(13, 2), Vector2(7, 10), Vector2(11, 10), Vector2(9, 16), Vector2(16, 7),
			Vector2(12, 7), Vector2(14, 2)])
	for i in bolt.size():
		bolt[i] += at
	var colour := Color("e8705e") if tired else Color("e0c060") if share < 0.5 else Color("8fcf5a")
	draw_colored_polygon(bolt, Color("ffd75a") if not tired else colour)
	bolt.append(bolt[0])
	draw_polyline(bolt, DARK, 1.0)
	if tired:
		colour = colour.lerp(Color.WHITE, 0.2 + 0.2 * sin(_message_age * 0.2))
	draw_rect(Rect2(at + Vector2(27, 6), Vector2(42, 6)), DARK)
	draw_rect(Rect2(at + Vector2(28, 7), Vector2(40 * share, 4)), colour)
	draw_rect(Rect2(at + Vector2(28, 7), Vector2(40 * share, 1)), colour.lightened(0.4))
	if share == 0.0:
		draw_rect(Rect2(at + Vector2(27, 6), Vector2(42, 6)), Color("ff6a5a"), false, 1.0)


func _draw_slots(screen: Vector2) -> void:
	for i in slots.size():
		var at := Vector2(8 + i * 23, screen.y - 29)
		InterfaceArt.wood(self, Rect2(at, Vector2(21, 21)), i == slot)
		_icon(slots[i][0], at + Vector2(2, 1), 16, 1.0 if slots[i][1] else 0.35)
		var count := str(slots[i][1])
		_text(at + Vector2(20 - _width(count), 20), count)
	if slots and slot_hint != "":
		draw_rect(Rect2(8 + slots.size() * 23, screen.y - 25, _width(slot_hint) + 8, 17), Color(DARK, 0.75))
		_text(Vector2(12 + slots.size() * 23, screen.y - 14), slot_hint, Color(1, 1, 1, 0.7))


func _icon(column: int, at: Vector2, side: float, alpha := 1.0) -> void:
	var rect := Rect2(at, Vector2(side, side))
	var tint := Color(1, 1, 1, alpha)
	if column == Items.COIN:  # not an item: a column of the sheet
		draw_texture_rect_region(Items.ICONS, rect, Items.region(column), tint)
	else:
		draw_texture_rect(Items.icon(column), rect, false, tint)


func _draw_fight(screen: Vector2) -> void:
	draw_rect(Rect2(8, 8, 104, 10), DARK)
	draw_rect(Rect2(10, 10, 100 * _shown_health, 6), Color("f0c860"))
	draw_rect(Rect2(10, 10, 100 * _health(), 6), Color("c8382c"))
	draw_rect(Rect2(10, 10, 100 * _health(), 2), Color("e8705e"))

	var ready := sim.get_hitch_ready()
	draw_rect(Rect2(8, 21, 44, 5), DARK)
	draw_rect(Rect2(9, 22, 42 * ready, 3), Color("d23c34") if ready >= 1.0 else Color("7c4a48"))
	var rope := "Rope  " + rope_button
	if sim.get_skill() != WorldSim.SKILL_NONE:
		rope += "   " + Trade.SKILLS[sim.get_skill()][0]
	_text(Vector2(56, 28), rope, Color.WHITE if ready >= 1.0 else Color(1, 1, 1, 0.5))
	if sim.is_guarding():
		draw_rect(Rect2(8, 28, 44, 3), Color("9fd4ff"))
	var y := 33
	for slot in WorldSim.SLOTS:  # R2, L1, L2: each pause runs out like the rope's; empty ones take no room
		var move := sim.get_slot(slot)
		if move == WorldSim.ACTIVE_NONE:
			continue
		var ready_now := sim.get_slot_ready(slot)
		draw_rect(Rect2(8, y, 44, 5), DARK)
		draw_rect(Rect2(9, y + 1, 42 * ready_now, 3), Color("e0c060") if ready_now >= 1.0 else Color("6e6040"))
		var name: String = Trade.ACTIVES[move][0] + Trade.RANK[sim.get_variant(move)]
		_text(Vector2(56, y + 7), "%s  %s" % [slot_buttons[slot], name], Color.WHITE if ready_now >= 1.0 else Color(1, 1, 1, 0.5))
		y += 12
	if sim.has_special():  # the special attack: the bar fills with the weapon's blows
		var power := sim.get_power()
		var full := power >= 1.0
		draw_rect(Rect2(8, y, 44, 5), DARK)
		var glow := 0.75 + 0.25 * sin(_message_age * 0.25) if full else 1.0
		draw_rect(Rect2(9, y + 1, 42 * power, 3), Color("ffd75a") * glow if full else Color("8a6a30"))
		var name: String = Trade.special_of(sim.get_weapon(), sim.is_second_special())[0]
		_text(Vector2(56, y + 7), "%s  hold %s" % [name, attack_button] if full else name,
				Color("ffe9a0") if full else Color(1, 1, 1, 0.5))
		y += 12
	if sim.get_thorns() > 0.0:  # a thin green bar under the rope's while the thorns last
		draw_rect(Rect2(8, 28, 44 * sim.get_thorns(), 3), Color("8fa65a"))

	var boss := sim.get_boss()
	if boss.y > 0:  # two cuts, the knot, then the harvest
		var title := "The Rootmother"
		var left := roundf((screen.x - _width(title)) / 2.0)
		_text(Vector2(left, 18), title, Color("ffe9a0"))
		var mark_x := roundf(screen.x / 2.0 - boss.y * 7 + 1)
		for k in boss.y:
			var at := Vector2(mark_x + k * 14, 23)
			draw_rect(Rect2(at, Vector2(12, 6)), DARK)
			draw_rect(Rect2(at + Vector2.ONE, Vector2(10, 4)), Color("a37a4e") if k < boss.x else Color(0.3, 0.25, 0.25))
	if sim.is_spiced():
		_icon(FarmSim.PEPPER, Vector2(115, 5), 14)
	if sim.is_oiled():
		_icon(FarmSim.OIL, Vector2(131, 5), 14)
	var in_cellar := sim.get_room() > 0
	var text := "Floor %d   Room %d of %d" % [sim.get_depth() + 1, sim.get_room(), sim.get_room_count()] if in_cellar else ""
	if sim.is_mill() and in_cellar:
		text = "The Mill   " + text
	if sim.is_raid():
		text = "Night raid"
	if sim.get_wave() > 0 and not sim.is_room_clear() and (sim.get_room_waves() > 0 or not in_cellar):
		var wave := "Wave %d of %d" % [sim.get_wave(), sim.get_room_waves()] if in_cellar else "Wave %d" % sim.get_wave()
		text += "%s%s   %d left" % ["   " if in_cellar else "", wave, sim.get_enemies_left()]
	_text(Vector2(screen.x - 8 - _width(text), 18), text)
	if in_cellar:
		var x := screen.x - 8
		for kind in Items.LOOT.size():
			var count := str(sim.get_loot(kind))
			x -= _width(count)
			_text(Vector2(x, 35), count, Color("ffe9a0"))
			x -= 16
			_icon(Items.LOOT[kind], Vector2(x, 24), 14)
			x -= 8


func _width(text: String) -> float:
	return FONT.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE).x


func _text(at: Vector2, text: String, colour := Color.WHITE) -> void:
	draw_string(FONT, at + Vector2.ONE, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, Color(0, 0, 0, colour.a))
	draw_string(FONT, at, text, HORIZONTAL_ALIGNMENT_LEFT, -1, FONT_SIZE, colour)
