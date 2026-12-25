extends SceneTree
## Starts the real main scene: walks, trains, dies, tries again, uses the menu; then one small round
## of the game: field, trade, well, cellar, bed, save. Exits with 1 on a failed check.
##
##   godot --headless --path godot --script res://tests/smoke_test.gd
##   godot --path godot --script res://tests/smoke_test.gd -- --shot <file.png>   (needs a window)

const SETTINGS := "user://smoke_settings.cfg"
const SAVE := "user://smoke.save"
const PLAY_LOG := "user://smoke_playtest.log"

var failures := 0
var main: Node


func _initialize() -> void:
	_run.call_deferred()


func check(condition: bool, what: String) -> void:
	if not condition:
		failures += 1
		printerr("FAIL: ", what)


func hold(action: String, steps: int) -> void:
	Input.action_press(action)
	for i in steps:
		await physics_frame
	Input.action_release(action)
	await physics_frame


## Steps the game without waiting for the clock.
func fast(steps: int) -> void:
	for i in steps:
		main._physics_process(1.0 / 60.0)


func tap(action: String) -> void:
	for pressed in [true, false]:
		var event := InputEventAction.new()
		event.action = action
		event.pressed = pressed
		Input.parse_input_event(event)
		await process_frame
		await process_frame


func _run() -> void:
	main = load("res://scenes/main.tscn").instantiate()
	main.settings.path = SETTINGS
	main.save.path = SAVE
	main.play_log.path = PLAY_LOG
	main.play_log.enabled = true
	main.save.remove()
	seed(1)
	root.add_child(main)
	await physics_frame
	var sim: WorldSim = main.sim
	check(sim.get_map_size().x > 0, "the farm map is loaded")
	check(main.talk.visible and paused, "a new game begins with the arrival")
	await check_talk_box()
	check(farm_is_awake(), "and then the day begins")
	sim.come_from("E")
	await hold("move_down", 30)
	check(main.area == "farm", "the door leads out to the farm")
	sim.stand_below("C")
	fast(1)
	check(main.hud.prompt.contains("go inside"), "and in again")

	var start := sim.get_player_position()
	await hold("move_down", 60)
	check(sim.get_player_position().y > start.y + 50, "the player walks down the path")
	check(sim.get_player_facing() == WorldSim.FACING_DOWN, "and faces down")
	await hold("move_right", 90)
	check(sim.get_player_position().x > start.x + 50, "the player walks right")
	check(main._player.position.distance_to(sim.get_player_position()) < 1.0, "the picture follows the core")
	check(not sim.is_player_moving(), "the player stops")

	var args := OS.get_cmdline_user_args()
	var shot := args.find("--shot")
	if shot >= 0 and shot + 1 < args.size():
		await process_frame
		await process_frame
		root.get_texture().get_image().save_png(args[shot + 1])

	await check_training(sim)
	check_boss(sim)
	check_mill(sim)
	await check_menu(sim)
	check_labels()
	check_field()
	await check_town()
	await check_trade()
	await check_well()
	check_cellar()
	check_death()
	check_save()
	check_water()
	check_field_aim()
	check_stamina()
	check_meadow()
	check_building()
	check_coop()
	check_orchard_and_rain()
	check_preserving_shed()
	check_brewing()
	check_cat()
	check_renovation()
	check_seasons()
	check_mill_floors()
	check_raid()
	await check_hedge()
	check_supply_crate()
	check_finding_things()
	check_closing()
	check_debug_menu()

	main.save.remove()
	DirAccess.remove_absolute(ProjectSettings.globalize_path(SETTINGS))
	check(FileAccess.get_file_as_string(PLAY_LOG).contains("first: the bag"), "the playtest log says when the bag was found")
	DirAccess.remove_absolute(ProjectSettings.globalize_path(PLAY_LOG))
	print("smoke test passed" if failures == 0 else "%d check(s) failed" % failures)
	quit(1 if failures else 0)


func farm_is_awake() -> bool:
	return not main.talk.visible and not paused and main.area == "house"


## Lines that run by themselves and by button, on the screen.
func check_talk_box() -> void:
	var talk: TalkBox = main.talk
	check(not talk.is_complete(), "the text is written letter by letter")
	var first: String = talk._text.text
	await tap("ui_accept")
	check(talk.is_complete() and talk._text.text == first, "the button shows all of it")
	await tap("ui_accept")
	check(talk._text.text != first, "and then the next line")
	await tap("pause")
	check(not main.menu.visible, "no pause menu meanwhile")
	talk_through([])
	check_portraits()


## Everybody who speaks in the story has a face.
func check_portraits() -> void:
	var speaker := RegEx.create_from_string("(?m)^  (?:\\[[^\\]]*\\] )?([A-Z][A-Za-z. ]*):")
	for found in speaker.search_all(FileAccess.get_file_as_string("res://story/act1.story")):
		var who := found.get_string(1)
		if not who.begins_with("The "):
			check(TalkBox.PORTRAITS.has(who) and TalkBox.NAME_COLOURS.has(who), "a portrait of " + who)


## Goes through the conversation, with the answers that contain the given words, otherwise the last one.
func talk_through(answers: Array) -> void:
	var talk: TalkBox = main.talk
	check(talk.visible, "somebody talks")
	for i in 200:
		if not talk.visible:
			break
		talk.complete()
		check(talk._text.get_line_count() <= talk._text.get_visible_line_count(), "it fits: " + talk._text.text)
		var buttons := talk.choices()
		if buttons.is_empty():
			talk.go_on()
			continue
		var screen := Rect2(Vector2.ZERO, main.get_viewport_rect().size)
		check(screen.encloses(talk._list.get_global_rect()), "the answers are on the screen")
		var pick: Button = buttons[-1]
		for button: Button in buttons:
			for words: String in answers:
				if button.text.contains(words):
					pick = button
		for words: String in answers.duplicate():
			if pick.text.contains(words):
				answers.erase(words)
		pick.pressed.emit()
	check(not talk.visible, "and comes to an end")
	check(answers.is_empty(), "all answers could be given: %s" % [answers])


## Walks up to somebody and talks.
## Somebody strolling can stand closer: walkers stop while Ben is near, so he steps away and comes back.
func talk_to(tile: String, answers: Array) -> void:
	for i in 30:
		main.sim.stand_below(tile)
		fast(1)
		if main.area != main.TOWN or nearest_place() == tile:
			break
		main.sim.stand_below("y")
		fast(60)
	press("interact")
	talk_through(answers)


func check_training(sim: WorldSim) -> void:
	main.enter("training", 1)
	fast(200)
	check(sim.get_wave() == 1, "the first wave starts")
	check(main._enemies.size() == 3, "its three enemies are shown")
	var health := 0
	Input.action_press("skill_1")
	fast(10)
	Input.action_release("skill_1")
	for i in 60 * 30:  # hammer the attack button
		if i % 2:
			Input.action_press("attack")
		else:
			Input.action_release("attack")
		fast(1)
		if sim.get_wave() > 1:
			break
	Input.action_release("attack")
	check(sim.get_wave() > 1, "the first wave can be beaten by hammering the button")
	check(main._enemies.size() * WorldSim.ENEMY_STRIDE == sim.get_enemies().size(), "dead enemies disappear")
	check(sim.check_replay(sim.get_replay()) == "", "the replay of it ends the same")

	fast(60 * 90)
	check(sim.get_player_state() == WorldSim.STATE_DEAD, "standing around is deadly")
	check(main.hud.prompt.contains("try again"), "and offers to try again")
	Input.action_press("attack")
	fast(1)
	health = sim.get_player_health()
	check(health == sim.get_player_max_health() and sim.get_wave() == 0, "trying again starts over")
	fast(5)
	check(sim.get_player_state() == WorldSim.STATE_WALK, "the confirming press does not swing the scythe")
	Input.action_release("attack")

	main.enter("training", 1)
	main.sim.stand_below(main.RACK)
	fast(1)
	check(main.hud.prompt.ends_with("train with the hammer"), "the rack in the training room offers the hammer")
	press("interact")
	check(sim.get_weapon() == WorldSim.WEAPON_HAMMER and sim.get_wave() == 0, "and the training starts again with it")
	check(main.farm.get_held_weapon() == WorldSim.WEAPON_SCYTHE, "it does not change what he takes into the cellar")
	sim.stand_below(main.RACK)
	fast(1)
	Input.action_press("attack")
	fast(1)
	Input.action_release("attack")
	fast(30)
	check(main._player._weapon.texture == PlayerView.WEAPONS[WorldSim.WEAPON_HAMMER], "he swings the hammer")
	for weapon in [WorldSim.WEAPON_SWORD, WorldSim.WEAPON_SPEAR, WorldSim.WEAPON_SCYTHE, WorldSim.WEAPON_HAMMER]:
		sim.stand_below(main.RACK)
		fast(1)
		var name: String = Trade.WEAPONS[weapon].to_lower()
		check(main.hud.prompt.ends_with("train with the " + name), "the rack goes on to the " + name)
		press("interact")
		check(sim.get_weapon() == weapon, "and he trains with the " + name)
	sim.stand_below(main.BANNER)
	fast(1)
	check(main.hud.prompt.ends_with("try a skill"), "the banner offers skills to try")
	press("interact")
	check(main.menu.visible and main.menu._list.get_child_count() == 11, "it lists his own, the other special and the nine skills")
	check(screen_fits(), "the list fits on the screen")
	line("Rope Blade").pressed.emit()
	check(line("Rank 2 A: Double cut").text != "", "a skill can be tried at rank 1 or as either variant")
	line("Rank 1").pressed.emit()
	check(not main.menu.visible, "choosing closes the menu")
	check(sim.get_skill() == WorldSim.SKILL_BLADE and sim.get_weapon() == WorldSim.WEAPON_HAMMER, "and he tries it with the hammer")
	check(main.farm.get_skill() == WorldSim.SKILL_NONE, "trying it costs no point")
	sim.stand_below(main.BANNER)
	fast(1)
	press("interact")
	line("Counter").pressed.emit()
	line("Rank 2 B").pressed.emit()
	check(sim.get_active() == WorldSim.ACTIVE_COUNTER and sim.get_skill() == WorldSim.SKILL_NONE, "the moves can be tried too")
	check(sim.get_variant(WorldSim.ACTIVE_COUNTER) == WorldSim.VARIANT_B, "as a variant")
	fast(2)
	Input.action_press("skill_2")
	fast(1)
	Input.action_release("skill_2")
	check(sim.get_player_state() == WorldSim.STATE_COUNTER, "and R2 makes him stand ready")
	fast(60)
	# L1 and L2 hold moves of their own: a sprout on L1, thorns on L2.
	var slots := PackedInt32Array([WorldSim.ACTIVE_NONE, WorldSim.ACTIVE_SEEDLING, WorldSim.ACTIVE_THORNS])
	sim.load_training(main._map_text(main.TRAINING), 1, 0, WorldSim.WEAPON_SCYTHE, 0, 0, 0, slots)
	fast(2)
	press("skill_3")
	check(sim.get_sprouts().size() == WorldSim.SPROUT_STRIDE, "L1 plants a sprout")
	press("skill_4")
	check(sim.get_thorns() > 0.0, "L2 makes thorns stand out")
	fast(40)
	check(sim.get_sprouts()[2] >= 1.0, "the sprout has grown")
	# Each weapon's special can be tried in the training room: its bar, the gold glow, and letting go.
	for special in 2 * WorldSim.WEAPON_COUNT:
		var weapon := special / 2
		var second := special % 2 == 1
		sim.load_training(main._map_text(main.TRAINING), 1, 0, weapon, 0, 0, 0, PackedInt32Array(), PackedInt32Array(), true, second)
		fast(2)
		var name: String = Trade.special_of(weapon, second)[0]
		check(sim.has_special() and sim.get_power() == 0.0, "the %s's special has an empty bar" % name)
		sim.fill_power()
		fast(1)
		check(sim.get_power() == 1.0, "a full bar for the %s" % name)
		Input.action_press("attack")
		var ready := false
		for i in 120:
			fast(1)
			if sim.is_special_ready():
				ready = true
				break
		Input.action_release("attack")
		fast(1)
		check(ready, "holding the heavy attack on readies the %s" % name)
		check(sim.get_player_state() == WorldSim.STATE_SPECIAL or sim.get_swing() == WorldSim.SPECIAL,
				"letting go makes the %s" % name)
		check(sim.get_power() == 0.0, "and empties the bar")
		fast(120)
	main.enter("training", 1)

	main.crowd()
	fast(120)
	check(main._enemies.size() == main.CROWD, "a crowd of %d can be shown" % main.CROWD)
	await process_frame


## The Rootmother's room, from the training room: she is shown, her roots lash at whoever comes close.
func check_boss(sim: WorldSim) -> void:
	for sound in Sfx.NAMES:
		check(ResourceLoader.exists("res://sounds/%s.wav" % sound), "the sound %s exists" % sound)
	main.enter(main.BOSS, 1)
	check(main.area == main.BOSS and sim.get_boss() == Vector2i(4, 4), "the Rootmother waits in her room")
	check(main._boss != null and main._enemies.size() == 1, "the basket and its roots have separate views")
	var heard := {}
	Input.action_press("move_up")
	for i in 60 * 40:
		fast(1)
		var events := sim.get_events()
		for k in range(0, events.size(), WorldSim.EVENT_STRIDE):
			heard[events[k]] = true
		if sim.get_player_state() == WorldSim.STATE_DEAD:
			break
	Input.action_release("move_up")
	check(heard.has(WorldSim.EVENT_RISE) and heard.has(WorldSim.EVENT_LASH), "walking up to her, a root rises and lashes")
	check(heard.has(WorldSim.EVENT_SWEEP_START), "and sweeps back")
	check(sim.get_player_state() == WorldSim.STATE_DEAD, "standing in the way of her roots is deadly")
	fast(main.DEAD_STEPS + 30)  # and the hit stop of the last blow
	check(main.hud.prompt.contains("try again"), "and she can be tried again")
	check(main.hud.note.size() >= 2 and main.hud.note[-1].contains("brazier"), "with a hint how to keep her roots off")
	check(sim.check_replay(sim.get_replay()) == "", "a replay of her fight ends the same")
	main.enter("training", 1)


func check_mill(sim: WorldSim) -> void:
	main.enter(main.MILLER, 1)
	check(main.area == main.MILLER and sim.get_miller().y > 0, "the Miller waits in his arena")
	check(main._mill != null and main._enemies.is_empty(), "the Miller and his stone are drawn by MillView")
	var heard := {}
	var wet := false
	Input.action_press("move_up")  # into the race, where it carries him, and up to the Miller
	for i in 60 * 40:
		if sim.get_player_position().x < sim.get_map_size().x * MapView.TILE / 2.0 + 20.0:
			Input.action_press("move_right")  # under him, past the middle frame
		else:
			Input.action_release("move_right")
		fast(1)
		wet = wet or sim.is_player_wet()
		var events := sim.get_events()
		for k in range(0, events.size(), WorldSim.EVENT_STRIDE):
			heard[events[k]] = true
		if sim.get_player_state() == WorldSim.STATE_DEAD:
			break
	Input.action_release("move_up")
	Input.action_release("move_right")
	check(wet and heard.has(WorldSim.EVENT_SPLASH), "the race wets him")
	check(heard.has(WorldSim.EVENT_HEAVE) and heard.has(WorldSim.EVENT_ROLL), "he heaves his stone and it rolls")
	check(not heard.has(WorldSim.EVENT_JAM), "a stone that no frame stops does not jam")
	check(sim.get_furrows().size() > 0 or heard.has(WorldSim.EVENT_HAUL), "it leaves a furrow, and he hauls it back")
	check(sim.get_player_state() == WorldSim.STATE_DEAD, "standing beside him is deadly")
	fast(main.DEAD_STEPS + 30)
	check(main.hud.prompt.contains("try again"), "and he can be tried again")
	check(main.hud.note.size() >= 2 and main.hud.note[-1].contains("frame"), "with a hint how to open him up")
	check(sim.check_replay(sim.get_replay()) == "", "a replay of his fight ends the same")
	main.enter("training", 1)


func check_menu(sim: WorldSim) -> void:
	await tap("pause")
	check(main.menu.visible and paused, "the pause button opens the menu")
	var screen := Rect2(Vector2.ZERO, main.get_viewport_rect().size)
	var list: Control = main.menu._list
	check(list.size.x > 0 and screen.encloses(list.get_global_rect()), "the menu lies on the screen")
	var middle := list.get_global_rect().get_center()
	check(middle.distance_to(screen.get_center()) < 4.0, "in the middle")
	var before := sim.get_player_timer()
	for i in 5:
		await physics_frame
	check(sim.get_player_timer() == before, "the game stands still")
	for button: Button in main.menu._list.get_children():
		if button.text == "Settings":
			button.pressed.emit()
	check(main.menu.visible and main.menu._title.text == "Settings", "the switches are in a list of their own")
	var shake: bool = main.settings.shake
	for button: Button in main.menu._list.get_children():
		if button.text.begins_with("Screen shake"):
			button.pressed.emit()
			check(button.text.ends_with("off" if shake else "on"), "the switch shows its new state")
	check(main.settings.shake != shake and main.menu.visible, "a switch in the menu works")
	await tap("ui_cancel")
	check(not main.menu.visible and not paused, "back closes the menu")


## Presses a button for one step.
func press(action: String) -> void:
	Input.action_press(action)
	fast(1)
	Input.action_release(action)
	fast(1)


## The menu's list and title are on the screen.
func screen_fits() -> bool:
	var screen := Rect2(Vector2.ZERO, main.get_viewport().get_visible_rect().size)
	return screen.encloses(main.menu._list.get_global_rect()) and main.menu._title.position.y >= 0


func line(text: String) -> Button:
	for button: Button in main.menu._list.get_children():
		if button.text.contains(text):
			return button
	check(false, "the menu has a line with: " + text)
	return Button.new()


func check_field() -> void:
	var farm: FarmSim = main.farm
	main.start_over()
	talk_through([])
	main.go_outside()
	check(farm.get_day() == 1 and farm.get_count(FarmSim.CARROT_SEED) > 0, "a new game starts with seeds")
	main.sim.stand_below("c")  # looks down, at a ripe carrot
	fast(1)
	check(main._field.target != FieldView.NOWHERE, "the plot in front is marked")
	Input.action_press("attack")
	fast(30)
	check(farm.get_count(FarmSim.CARROT) == 2, "holding the button harvests here and in front")
	check(farm.get_count(FarmSim.CARROT_SEED) == 8, "but does not plant again")
	check(main.sim.get_player_state() == WorldSim.STATE_WALK, "and does not swing the scythe")
	Input.action_release("attack")
	fast(1)
	var plants: int = main._field._plants.size()
	press("attack")
	check(farm.get_count(FarmSim.CARROT_SEED) == 7, "the next press plants")
	check(main._field._plants.size() == plants + 1, "and the plant can be seen")
	press("attack")
	press("attack")
	check(farm.get_count(FarmSim.CARROT_SEED) == 6, "then plants the plot under Ben, after watering")


func check_field_aim() -> void:
	var farm: FarmSim = main.farm
	main.start_over()
	talk_through([])
	main.go_outside()
	main.sim.stand_below("c")
	fast(1)
	var feet: Vector2 = main.sim.get_player_position()
	var standing := Vector2i(((feet - Vector2(0, 3)) / MapView.TILE).floor())
	var east := standing + Vector2i.RIGHT
	Input.action_press("aim_right")
	fast(1)
	check(main._field.target == east, "the right stick marks the plot to Ben's right")
	press("attack")
	check(farm.is_thirsty(east.x, east.y), "the stick plants that spot")
	check(main.sim.get_player_position() == feet, "Ben plants without moving")
	press("attack")
	check(east in main._field._wet, "watering shows damp soil at the chosen spot")
	press("attack")
	check(farm.get_count(FarmSim.CARROT_SEED) == 7, "aiming at wet soil leaves its neighbors alone")
	Input.action_release("aim_right")

	var diagonal := standing + Vector2i(1, -1)
	var pointer := (Vector2(diagonal) + Vector2(0.5, 0.5)) * MapView.TILE
	main._work.advance(farm, main.sim, FarmSim.CARROT_SEED, true, Vector2.ZERO, pointer)
	check(main._work.target == diagonal and farm.is_thirsty(diagonal.x, diagonal.y),
			"the mouse selects and plants the exact diagonal plot")
	main._work.advance(farm, main.sim, FarmSim.CARROT_SEED, false)
	main._work.advance(farm, main.sim, FarmSim.CARROT_SEED, true, Vector2.ZERO, pointer + Vector2(MapView.TILE, 0))
	check(main._work.target == FieldView.NOWHERE and farm.get_count(FarmSim.CARROT_SEED) == 6,
			"clicking an out-of-reach plot leaves nearby plots alone")
	fast(1)


## The duck swims and the trees sway; work tires Ben, and when nothing is left he collapses and wakes at home.
func check_stamina() -> void:
	var farm: FarmSim = main.farm
	main.start_over()
	talk_through([])
	main.go_outside()
	check(farm.get_stamina() == FarmSim.STAMINA, "Ben starts the day rested")
	var nature: NatureView = main._nature
	check(nature != null and nature._ducks.size() == 1, "a duck is on the pond")
	check(main._map.props.values().any(func(prop: Sprite2D) -> bool: return prop.material is ShaderMaterial),
			"the trees sway in the wind")
	var duck: NatureView.Duck = nature._ducks[0]
	var from := duck.at
	fast(60 * 12)
	check(duck.at.distance_to(from) > 4.0, "the duck swims about")
	check(nature._water.has(Vector2i((duck.at / MapView.TILE).floor())), "and stays on the water")

	var tired := farm.get_save().replace("stamina %d" % FarmSim.STAMINA, "stamina %d" % FarmSim.TIRED)
	check(farm.load_save(tired, main._map_text("farm")) == "", "a save knows how tired he is")
	main.sim.stand_below("c")
	fast(1)
	press("attack")
	check(farm.get_stamina() < FarmSim.TIRED and main.hud._message == "Ben is getting tired", "he is told when he gets tired")

	var spent := farm.get_save().replace("stamina %d" % farm.get_stamina(), "stamina 1")
	farm.load_save(spent, main._map_text("farm"))
	var day := farm.get_day()
	var money := farm.get_money()
	main.sim.stand_below("c")
	fast(1)
	press("attack")
	check(farm.is_exhausted() and main._collapse > 0, "the last of his strength: Ben collapses")
	fast(main.COLLAPSE_STEPS)
	check(main.area == "house" and farm.get_day() == day + 1, "he wakes at home the next morning")
	check(farm.get_stamina() == FarmSim.STAMINA and main._collapse == 0, "rested again")
	check(farm.get_money() == money - mini(50, money / 5), "and some coins poorer")
	talk_through([])
	check(farm.has_flag("today_told_collapsed") and not farm.has_flag("aas_carried"),
			"a note says who brought him: he has not met Dr. Aas yet")
	main.tell("collapsed")
	check(not main.talk.visible, "the note is read once")

	# At the table he eats what he has, for stamina.
	var hungry := RegEx.create_from_string("item carrot \\d+").sub(farm.get_save(), "item carrot 3")
	hungry = hungry.replace("stamina %d" % FarmSim.STAMINA, "stamina 40")
	check(farm.load_save(hungry, main._map_text("farm")) == "", "a tired Ben with carrots")
	main.sim.stand_below(main.TABLE)
	fast(1)
	check(main.hud.prompt.contains("sit at the table"), "the table can be sat at")
	press("interact")
	var eat := line("Eat carrot")
	check(main.menu.visible and not eat.disabled, "it offers the carrots")
	eat.pressed.emit()
	var gain := farm.get_food_stamina(FarmSim.CARROT)
	check(farm.get_stamina() == 40 + gain and farm.get_count(FarmSim.CARROT) == 2, "eating one gives stamina back")
	main.menu.close()


func check_meadow() -> void:
	main.start_over()
	talk_through([])
	main.go_outside()
	var tree: Vector2i = main.sim.find_tile("?")
	main.sim.stand_below("?")
	Input.action_press("aim_up")
	Input.action_press("attack")
	fast(45)
	Input.action_release("attack")
	fast(1)
	check(main.farm.get_count(FarmSim.WOOD) == 3, "holding attack chops a meadow tree and collects its wood")
	check(main.sim.get_tile(tree.x, tree.y) == "\\" and not main._map.props.has(tree),
			"the tree leaves the live collision map and scenery")
	press("attack")
	check(main.sim.get_tile(tree.x, tree.y) == "s", "a fresh press turns the cleared tile into soil")
	press("attack")
	Input.action_release("aim_up")
	check(main.farm.is_thirsty(tree.x, tree.y), "the new plot takes a seed with the regular field controls")
	main.enter("farm")
	check(main.sim.get_tile(tree.x, tree.y) == "s" and main._field._plants.has(tree),
			"returning to the farm rebuilds the new field from the farm state")


func check_building() -> void:
	main.sim.stand_below(MapView.WORKBENCH)
	press("interact")
	check(main.menu.visible, "the workbench opens its building menu")
	(main.menu._list.get_child(1) as Button).pressed.emit()
	check(main._building == FarmSim.BUILD_FENCE, "the menu starts fence placement")

	main.sim.stand_below("?")
	var feet: Vector2 = main.sim.get_player_position()
	var tile := Vector2i(((feet - Vector2(0, 3)) / MapView.TILE).floor()) + Vector2i.RIGHT
	Input.action_press("aim_right")
	press("attack")
	check(main.sim.get_tile(tile.x, tile.y) == "f", "confirm places a solid fence in the aimed meadow tile")
	check(main.farm.get_count(FarmSim.WOOD) == 2, "the fence costs one wood")
	main._choose_build(FarmSim.BUILD_REMOVE)
	press("attack")
	check(main.sim.get_tile(tile.x, tile.y) == "\\" and main.farm.get_count(FarmSim.WOOD) == 3,
			"removing the fence clears it and refunds the wood")
	main._choose_build(FarmSim.BUILD_GATE)
	press("attack")
	Input.action_release("aim_right")
	press("dodge")
	check(main._building == 0, "back puts the construction tools away")
	main.enter("farm")
	check(main.sim.get_tile(tile.x, tile.y) == "'" and main._map._fences.has(tile),
			"returning to the farm restores the wooden gate")


func check_coop() -> void:
	main.farm.cheat()
	var eggs_before: int = main.farm.get_count(FarmSim.EGG)
	main.sim.stand_below(MapView.WORKBENCH)
	press("interact")
	var recipe: Button = main.menu._list.get_children().filter(
			func(button: Button) -> bool: return button.text.begins_with("Chicken Coop")).front()
	recipe.pressed.emit()
	check(main._building == FarmSim.BUILD_COOP, "the workbench offers a coop with two hens")
	main.sim.stand_below("?")
	Input.action_press("aim_down")
	press("attack")
	Input.action_release("aim_down")
	check(main.farm.has_coop() and main._map._hens.size() == 2, "placing the coop brings two visible hens")
	check(main.farm.get_coop_eggs() == 0, "the hens wait until morning to lay")
	main.go_to_sleep()
	talk_through([])
	main.go_outside()
	check(main.farm.get_coop_eggs() == 2 and main._map._hens.size() == 2, "the coop lays two eggs overnight")
	main.sim.come_from(MapView.COOP)
	fast(1)
	check(main.hud.prompt.ends_with("collect 2 eggs"), "the button offers to collect eggs from beside the coop")
	press("interact")
	check(main.farm.get_count(FarmSim.EGG) == eggs_before + 2 and main.farm.get_coop_eggs() == 0,
			"interacting with the coop collects its eggs once")


func check_orchard_and_rain() -> void:
	main._open_cart()
	line("Orchard goods").pressed.emit()
	var saplings: int = main.farm.get_count(FarmSim.SAPLING)
	line("Buy an apple sapling").pressed.emit()
	check(main.farm.get_count(FarmSim.SAPLING) == saplings + 1, "the cart sells apple saplings individually")
	main.menu.close()
	main.sim.stand_below(MapView.WORKBENCH)
	press("interact")
	var recipe := line("Apple Tree")
	if recipe.get_parent() == null:
		recipe.free()
		return
	recipe.pressed.emit()
	main.sim.stand_below("0")
	var feet: Vector2 = main.sim.get_player_position()
	var tile := Vector2i(((feet - Vector2(0, 3)) / MapView.TILE).floor()) + Vector2i.DOWN
	Input.action_press("aim_down")
	press("attack")
	Input.action_release("aim_down")
	check(main.farm.get_apple_stage(tile.x, tile.y) == 0 and main._map._orchard.has(tile),
			"the workbench plants a sapling in the meadow and draws its young frame")
	for i in 4:
		main.go_to_sleep()
		if main.talk.visible:
			talk_through([])
		main.go_outside()
		if main.farm.get_day() == 5:
			check(main.farm.is_raining() and main._rain.visible, "rain on day five is visible when Ben goes outdoors")
	check(main.farm.get_apple_stage(tile.x, tile.y) == 2, "the planted tree bears its first apples after four mornings")
	check(not main._rain.visible, "the rain clears the next morning")
	main.sim.stand_below("0")
	var apples: int = main.farm.get_count(FarmSim.APPLE)
	Input.action_press("aim_down")
	press("attack")
	Input.action_release("aim_down")
	check(main.farm.get_count(FarmSim.APPLE) == apples + 2 and main.farm.get_apple_stage(tile.x, tile.y) == 1,
			"the normal harvest button picks the apples and the tree starts ripening again")


func check_preserving_shed() -> void:
	main.farm.cheat()
	main.sim.stand_below(MapView.WORKBENCH)
	press("interact")
	line("Preserving Shed").pressed.emit()
	main.sim.stand_below("0")
	Input.action_press("aim_right")
	press("attack")
	Input.action_release("aim_right")
	press("dodge")
	check(is_instance_valid(main._map._shed), "the workbench places a preserving shed")
	if not is_instance_valid(main._map._shed):
		return
	main.sim.come_from(MapView.PRESERVING_SHED)
	press("interact")
	var apples: int = main.farm.get_count(FarmSim.APPLE)
	var jam: int = main.farm.get_count(FarmSim.APPLE_JAM)
	line("Make apple jam").pressed.emit()
	check(main.farm.get_count(FarmSim.APPLE) == apples - 2 and not main.farm.preserves_ready(),
			"starting jam uses two apples and waits overnight")
	main.go_to_sleep()
	if main.talk.visible:
		talk_through([])
	main.go_outside()
	check(main.farm.preserves_ready() and main._map._shed.region_rect.position.x == MapView.SHED_FRAME.x * 2,
			"the shed shows the finished batch after sleeping")
	main.sim.come_from(MapView.PRESERVING_SHED)
	press("interact")
	check(main.farm.get_count(FarmSim.APPLE_JAM) == jam + 1 and not main.farm.preserves_ready(),
			"interacting with the shed collects the finished jar")
	main._open_cart()
	line("Orchard goods").pressed.emit()
	var before: int = main.farm.get_money()
	var price: int = main.farm.get_sell_price(FarmSim.APPLE_JAM, jam + 1)
	line("apple jam").pressed.emit()
	check(main.farm.get_count(FarmSim.APPLE_JAM) == 0 and main.farm.get_money() == before + price,
			"the orchard page buys the finished preserves")
	main.menu.close()


func check_water() -> void:
	var farm: FarmSim = main.farm
	main.start_over()
	talk_through([])
	main.go_outside()
	main.sim.stand_below("c")
	fast(1)
	Input.action_press("attack")
	fast(30)
	Input.action_release("attack")
	fast(1)
	for i in 4:  # plants and waters, in front of him and where he stands
		press("attack")
	check(farm.get_water() < farm.get_can_size(), "watering takes water from the can")
	for i in 60:  # waters all it can: plant and water plot by plot
		if farm.get_water() == 0:
			break
		for tile in farm_plots():
			if farm.work_at(tile.x, tile.y, FarmSim.CARROT_SEED) == FarmSim.WORK_WATER:
				farm.work(tile.x, tile.y, FarmSim.CARROT_SEED, FarmSim.WORK_WATER)
		farm.cheat()
		for tile in farm_plots():
			if farm.work_at(tile.x, tile.y, FarmSim.CARROT_SEED) == FarmSim.WORK_PLANT:
				farm.work(tile.x, tile.y, FarmSim.CARROT_SEED, FarmSim.WORK_PLANT)
	check(farm.get_water() == 0, "until it is empty")
	var dry := farm_plots().filter(func(at: Vector2i) -> bool: return farm.is_thirsty(at.x, at.y))
	check(not dry.is_empty(), "some plants stay thirsty")
	main.sim.stand_below("~")
	Input.action_press("move_down")  # to the bank, in case this was not the edge
	fast(1)
	Input.action_release("move_down")
	fast(1)
	check(main.hud.prompt.contains("fill the can"), "the pond fills the can")
	press("interact")
	check(farm.get_water() == farm.get_can_size(), "up to the top")
	fast(1)
	check(main.hud.prompt == "", "once is enough")
	check_levels()


func check_levels() -> void:
	var farm: FarmSim = main.farm
	var saved := farm.get_save()
	var at_well := func(depth: int) -> void:
		var text := RegEx.create_from_string("(?m)^depth \\d+$").sub(saved, "depth %d" % depth)
		text = RegEx.create_from_string("(?m)^well \\d+$").sub(text, "well 1")
		check(farm.load_save(text, FileAccess.get_file_as_string("res://maps/farm.txt")) == "", "a save with %d floors" % (depth + 1))
		main.go_outside()
		main.sim.stand_below("W")
		fast(1)
		press("interact")
		if main.talk.visible:
			talk_through([])
		check(main.menu.visible and main.menu._list.get_child_count() == depth + 2, "the well asks which floor")
	at_well.call(2)
	line("Floor 3").pressed.emit()
	check(main.area == "cellar_1" and main.sim.get_depth() == 2, "and leads down to it")
	check(main.hud.fighting, "where Ben fights")

	var sim: WorldSim = main.sim
	# A floor already passed shuffles its rooms by the day: the farm says which layout it starts in.
	at_well.call(3)
	var first: String = farm.get_first_map(0)
	line("Floor 1").pressed.emit()
	check(main.area == first and first.begins_with("cellar_") and sim.get_room() == 1, "a passed floor starts in a shuffled layout")
	var doors := 0
	for y in sim.get_map_size().y:
		for x in sim.get_map_size().x:
			doors += 1 if sim.get_tile(x, y) == "d" else 0
	check(doors == 1 and sim.get_next_map().begins_with("cellar_"), "and its door leads to the next one")

	at_well.call(3)
	line("Floor 4").pressed.emit()
	check(main.area == "cellar_4" and sim.get_room_waves() == 2, "floor 4 begins with a fight")
	check(main._boss == null, "without roots: those are the Rootmother's alone")

	at_well.call(4)
	check(line("Rootmother").text != "", "her floor is open")
	line("Rootmother").pressed.emit()
	check(main.area == main.BOSS and sim.get_room() == 1 and sim.get_boss() == Vector2i(4, 4), "she waits on the last floor")
	main.open_menu()
	check(not main.menu._list.get_children().any(func(b: Button) -> bool: return b.text.contains("again")),
			"there is no way out but through her")
	main.menu.close()


func farm_plots() -> Array:
	var plots: PackedInt32Array = main.farm.get_plots()
	var tiles := []
	for i in range(0, plots.size(), FarmSim.PLOT_STRIDE):
		tiles.append(Vector2i(plots[i], plots[i + 1]))
	return tiles


func check_town() -> void:
	var farm: FarmSim = main.farm
	var sim: WorldSim = main.sim
	main.sim.stand_below("W")
	fast(1)
	press("interact")
	talk_through([])
	check(not farm.can_repair_well(), "the well has to wait")
	sim.come_from("E")
	Input.action_press("move_right")
	fast(30)
	Input.action_release("move_right")
	check(main.area == "town", "the road leads into town")
	talk_through([])
	check(sim.get_tile_below() != "E" and sim.get_player_position().x < 60, "Ben comes in from the west")
	check(main.hud.goal.contains("Harvest"), "the first goal is what Ben has: two ripe carrots are left")
	check(main._map._marks["3"].visible and not main._map._marks["3"].chat, "Grete has an errand")
	check(main._map._marks["5"].visible and main._map._marks["5"].chat, "a stranger only has a chat")
	var before := farm.get_minute()
	fast(100)
	check(farm.get_minute() > before, "time goes on in town")
	press("attack")
	check(sim.get_player_state() == WorldSim.STATE_WALK, "no swinging the scythe among people")
	main.sim.stand_below("A")
	fast(1)
	check(main.hud.prompt == "", "the anvil belongs to somebody he has not met")
	talk_to("1", [])
	talk_to("2", ["weather"])
	talk_to("3", ["Show me"])
	check(main.menu.visible, "Grete opens the shop")
	await tap("ui_cancel")
	check(not main._map._marks["3"].visible, "then the mark is gone")
	var walkers := sim.get_walkers()
	check(walkers.size() == 5 * MapView.WALKER_STRIDE, "four people and a cat walk about")
	fast(600)
	check(sim.get_walkers() != walkers, "and do not stand still")
	for tile in ["5", "6", "7", "8", "9"]:
		talk_to(tile, [])
	check(farm.has_flag("met_wick") and farm.has_flag("met_aas"), "Ben has met them")
	talk_to("2", ["brought you"])
	check(main.menu.visible, "a present can be chosen")
	line("Carrots").pressed.emit()
	talk_through([])
	check(farm.get_count(FarmSim.CARROT) == 1, "and is given")
	sim.stand_below("N")
	fast(1)
	press("interact")
	talk_through([])
	await tap("journal")
	check(main.menu.visible and main.menu._title.text.contains("To do"), "the journal knows what to do")
	await process_frame
	check(main.menu._title.position.y >= 0, "that fits on the screen")
	line("People").pressed.emit()
	check(main.menu._title.text.contains("Iwan: knows Ben"), "the journal knows the people")
	await process_frame
	check(main.menu._title.position.y >= 0, "the journal fits on the screen")
	await tap("ui_cancel")


func nearest_place() -> String:
	var place := ""
	var nearest: int = main.REACH + 1
	for tile: String in main.TOWN_PLACES:
		var distance: int = main.sim.distance_to(tile, main.REACH)
		if distance >= 0 and distance < nearest:
			nearest = distance
			place = tile
	return place


## Stands below a place in town until it is what the interact button offers; see talk_to.
func stand_at(tile: String, offer: String) -> void:
	for i in 30:
		main.sim.stand_below(tile)
		fast(1)
		if main.hud.prompt.ends_with(offer):
			return
		main.sim.stand_below("y")
		fast(60)
	check(false, "the button offers to " + offer)


func check_trade() -> void:
	var farm: FarmSim = main.farm
	stand_at("S", "trade")
	press("interact")
	check(main.menu.visible, "the cart opens its menu")
	var money := farm.get_money()
	line("Buy 5 carrot").pressed.emit()
	check(farm.get_money() == money - 15 and farm.get_count(FarmSim.CARROT_SEED) == 11, "seeds can be bought")
	check(line("Buy 5 cabbage").disabled, "what is too expensive cannot be chosen")
	check(line("Sell 1 carrots").text.contains("short for Lo's bet"), "the cart warns before an errand is sold")
	line("Sell 1 carrots").pressed.emit()
	check(farm.get_money() == money - 15 + 8, "carrots can be sold")
	var screen := Rect2(Vector2.ZERO, main.get_viewport_rect().size)
	await process_frame
	check(screen.encloses(main.menu._list.get_global_rect()) and main.menu._title.position.y >= 0, "the menu fits on the screen")
	await tap("ui_cancel")
	check(not main.menu.visible, "back leaves the cart")

	farm.cheat()
	farm.cheat()
	stand_at("A", "use the anvil")
	press("interact")
	line("Scythe +1").pressed.emit()
	check(farm.get_weapon() == 1, "the anvil makes the scythe better")
	await tap("ui_cancel")

	# Once Marta has lent the hammer she forges a sword and a spear.
	var map := FileAccess.get_file_as_string("res://maps/farm.txt")
	var saved := farm.get_save()
	check(farm.load_save(saved.replace("\nend\n", "\nflag hammer\nend\n"), map) == "", "a save with Marta's hammer")
	farm.cheat()
	press("interact")
	check(line("Forge a sword").text.contains("strike just before"), "the anvil offers a sword and says what it does")
	line("Forge a spear").pressed.emit()
	check(farm.has_weapon(WorldSim.WEAPON_SPEAR) and not farm.has_weapon(WorldSim.WEAPON_SWORD), "Marta forges a spear")
	check(line("Scythe, hammer and spear +2").text != "", "and the next level counts for it too")
	await tap("ui_cancel")
	check(farm.load_save(saved, map) == "", "back to the save from before")


func check_well() -> void:
	var farm: FarmSim = main.farm
	main.go_to_sleep()
	talk_through([])
	check(main.area == "house", "Ben wakes up in the house")
	check(main._ground_fx.trails.size() == 1, "wet footprints lead from the stove to the door")
	for tile in ["K", "a"]:
		talk_to(tile, [])
	main.sim.stand_below(main.TABLE)  # the table is for eating first; its story is a line of the menu
	fast(1)
	press("interact")
	line("Look at the table").pressed.emit()
	talk_through([])
	main.go_outside()
	check(farm.get_goals()[0].contains("footprints"), "footprints in the morning")
	check(main._ground_fx.trails.size() == 1, "they can be seen from the house to the well")
	check(not main._map._lunch.visible, "nobody sits in the field yet")
	talk_to("W", ["name"])
	check(main._map._lunch.visible, "Lunch moves into the field")
	check(main._ground_fx.trails.is_empty(), "and the footprints have done their job")
	talk_to("L", ["Knock"])
	main.travel()
	talk_to("2", ["lives in my well"])
	talk_to("2", ["Three carrots"])
	talk_to("4", [])
	talk_to("1", [])
	main.travel()
	main.sim.stand_below("W")
	fast(1)
	check(main.hud.prompt.contains("repair"), "the well wants to be repaired")
	var money := farm.get_money()
	press("interact")
	var winch: WinchGame = main.winch
	check(winch.visible and paused, "the winch opens")
	await tap("ui_cancel")
	check(not winch.visible and not paused and not farm.has_well(), "and can be left")
	press("interact")
	winch.advance()
	Input.action_press("attack")
	var before := 0.0
	for i in 60 * 60:
		var swing: float = winch.winch.get_swing()
		var lean := swing + (swing - before) * 40.0
		before = swing
		Input.action_release("move_left")
		Input.action_release("move_right")
		if absf(lean) > 0.04:
			Input.action_press("move_left" if lean > 0.0 else "move_right")
		winch.advance()
		if winch.phase == WinchGame.DONE:
			break
	for action in ["move_left", "move_right", "attack"]:
		Input.action_release(action)
	check(winch.phase == WinchGame.DONE and winch.winch.get_stars() == 3, "steady hands get three stars")
	winch.advance()
	Input.action_press("attack")
	winch.advance()
	Input.action_release("attack")
	check(farm.has_well() and farm.get_money() == money - 30, "the well is repaired, with material saved")
	talk_through([])
	fast(1)
	check(not winch.visible and main.hud.prompt.contains("climb down"), "now it leads down")


## Walks up to enemies and hammers the button, until the room is clear.
func clear_room() -> bool:
	var sim: WorldSim = main.sim
	for i in 60 * 90:
		var closest := Vector2.INF
		var enemies := sim.get_enemies()
		for e in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
			var to := Vector2(enemies[e + 2], enemies[e + 3]) - sim.get_player_position()
			if to.length() < closest.length():
				closest = to
		for action in ["move_left", "move_right", "move_up", "move_down", "attack", "potion"]:
			Input.action_release(action)
		if closest != Vector2.INF:
			Input.action_press("move_right" if closest.x > 0 else "move_left", clampf(absf(closest.x) / 20.0, 0.3, 1.0))
			Input.action_press("move_down" if closest.y > 0 else "move_up", clampf(absf(closest.y) / 20.0, 0.3, 1.0))
		if i % 2:
			Input.action_press("attack")
			if sim.get_player_health() < 70:
				Input.action_press("potion")
		fast(1)
		if sim.is_room_clear() or sim.get_player_state() == WorldSim.STATE_DEAD:
			break
	for action in ["move_left", "move_right", "move_up", "move_down", "attack", "potion"]:
		Input.action_release(action)
	return sim.is_room_clear()


## Three days of stroking and the cat comes home, where it paws at what was left ripe.
func check_cat() -> void:
	var farm: FarmSim = main.farm
	var before := farm.get_save()
	var clean := PackedStringArray()
	for line in before.split("\n"):
		if not (line.begins_with("flag cat_") or line == "flag met_cat" or line == "flag today_cat"):
			clean.append(line)
	check(farm.load_save("\n".join(clean), main._map_text("farm")) == "", "a farm without the cat")
	for day in 3:
		main.enter("town")
		talk_to("9", [])
		farm.sleep()
	check(farm.has_flag("cat_home"), "on the third day it follows him")
	main.enter("town")
	check(main.sim.find_tile("9").x < 0, "and is gone from the town")
	main.enter("farm")
	check(main._cat != null, "it is on the farm")
	check(farm.get_missed_crop().x >= 0 and main._cat_spot().z > 0.0, "it paws at what was missed")
	main._cat.go(main._cat_spot(), true)
	main.sim.stand_below("T")  # away from everything else
	main._cat.position = main.sim.get_player_position() + Vector2(6, 0)
	fast(1)
	check(main.hud.prompt.ends_with("stroke the cat"), "and can be stroked there")
	press("interact")
	talk_through([])
	farm.load_save(before, main._map_text("farm"))


## Plays the open mini-game with the pad's actions, on the beat.
func play_renovation() -> void:
	var screen: RenovationGame = main.renovation
	var game := screen.game
	screen.advance()
	Input.action_press("attack")
	screen.advance()
	Input.action_release("attack")
	var pump := false
	for i in 60 * 120:
		if screen.phase == RenovationGame.DONE:
			break
		for action in ["attack", "move_left", "move_right"]:
			Input.action_release(action)
		match game.get_project():
			FarmSim.PROJECT_ROOF:
				if game.get_cursor() == game.get_target() - 1:
					Input.action_press("attack")
			FarmSim.PROJECT_FENCE:
				if not game.is_resting() and absi(game.get_cursor() - game.get_target()) <= 20:
					Input.action_press("attack")
			FarmSim.PROJECT_BARN:
				if not game.is_resting() and game.get_cursor() >= game.get_target() - 1:
					Input.action_press("move_left" if game.get_side() < 0 else "move_right")
			_:
				if game.get_cursor() < game.get_target() - 40:
					pump = true
				elif game.get_cursor() > game.get_target() + 40:
					pump = false
				if pump:
					Input.action_press("attack")
		screen.advance()
	for action in ["attack", "move_left", "move_right"]:
		Input.action_release(action)
	check(screen.phase == RenovationGame.DONE and game.get_stars() == 3, "a steady hand finishes with three stars")
	screen.advance()
	Input.action_press("attack")
	screen.advance()
	Input.action_release("attack")
	check(not screen.visible and not paused, "and the game goes on")


func check_renovation() -> void:
	var farm: FarmSim = main.farm
	var before := farm.get_save()
	for i in 4:  # enough wood and stone for all of it
		farm.cheat()
	main.enter("farm")
	var plots := farm.get_plots().size()
	for project in FarmSim.PROJECT_COUNT:
		main._open_renovations()
		check(main.menu.visible, "the workbench lists the renovations")
		main.menu.close()
		main._open_renovation(project)
		check(main.renovation.visible and paused, "the mini-game opens")
		play_renovation()
		check(farm.is_renovated(project), "and its project is done")
	check(farm.get_plots().size() == plots + 16 * FarmSim.PLOT_STRIDE, "the mended fence opens a second field")
	check(main.sim.get_tile(10, 20) == "s", "with soil on the map")
	check(farm.get_egg_basket() == 12 and farm.get_brew_yield() == 2, "roof and barn pay off")
	stand_at("A", "use the forge")
	press("interact")
	check(main.menu.visible, "the forge at home works")
	main.menu.close()
	main.go_inside()
	stand_at("K", "cook at the stove")
	press("interact")
	check(main.menu.visible, "the stove cooks meals")
	main.menu.close()
	farm.load_save(before, main._map_text("farm"))
	main.enter("farm")
	check(farm.get_plots().size() == plots, "an unmended save has one field")


## Every season sells its own seeds; they can be sown, and all menus fit with everything in the bag.
func check_seasons() -> void:
	var farm: FarmSim = main.farm
	var before := farm.get_save()
	var map: String = main._map_text("farm")
	farm.cheat()
	var rich := farm.get_save()
	for season in FarmSim.SEASON_COUNT:
		var day := RegEx.create_from_string("\\nday \\d+").sub(rich, "\nday %d" % (season * FarmSim.SEASON_DAYS + 1))
		check(farm.load_save(day, map) == "" and farm.get_season() == season, "a save in this season")
		main.enter("town")
		main._open_cart()
		check(screen_fits(), "the cart fits")
		line("seeds and crops").pressed.emit()
		var crops := farm.get_season_crops(season)
		var had := farm.get_count(crops[0])
		line("Buy 5 " + Items.NAMES[crops[0]].to_lower()).pressed.emit()
		check(farm.get_count(crops[0]) == had + 5 and screen_fits(), "Grete sells the season's seeds")
		check(not farm.buy(farm.get_season_crops((season + 1) % 3)[0], 1), "and no others")
		line("Crops of the other seasons").pressed.emit()
		check(screen_fits(), "the other seasons' page fits")
		main.menu.close()
	check(Items.tools(farm, FarmSim.CARROT_SEED).size() == 13, "all seeds and the compost can be in hand")
	check(main.trade.bag_title().get_slice_count("\n") < 16, "a full bag stays short")
	main.go_inside()
	main._open_table()
	check(screen_fits(), "the table fits")
	main.menu.close()
	main._open_brewing()
	check(not line("beetroots").disabled and screen_fits(), "beetroots brew a potion too")
	main.menu.close()
	main.enter("farm")
	main._in_hand = FarmSim.RADISH - 1  # pumpkin seeds
	var sown := false
	for tile in farm_plots():
		if farm.work_at(tile.x, tile.y, main._in_hand) == FarmSim.WORK_PLANT:
			farm.work(tile.x, tile.y, main._in_hand, FarmSim.WORK_PLANT)
			sown = true
			break
	main._field.show_plots(farm.get_plots())
	fast(2)
	check(sown and main.hud.slots.size() == 13, "a pumpkin is sown and the slots show it")
	farm.load_save(before, map)
	main._in_hand = FarmSim.CARROT_SEED


## The bell answers at dusk, once: a raid won brings coins, a raid lost costs nothing but them.
## The Drowned Mill beside the cellar in the well's menu, a water snail and its jet, the way to the Miller, and the
## pump that his wheel becomes at home.
func check_mill_floors() -> void:
	var farm: FarmSim = main.farm
	var sim: WorldSim = main.sim
	var before := farm.get_save()
	var at_well := func(flags: Array) -> void:
		var text := RegEx.create_from_string("(?m)^well \\d+$").sub(before, "well 1")
		text = RegEx.create_from_string("(?m)^depth \\d+$").sub(text, "depth 1")
		text = text.replace("\nend\n", "\nflag %s\nend\n" % "\nflag ".join(["first_descent", "mill_open"] + flags))
		check(farm.load_save(text, main._map_text("farm")) == "", "a save with the Mill open")
		main.go_outside()
		sim.stand_below("W")
		fast(1)
		press("interact")
		if main.talk.visible:
			talk_through([])
		check(main.menu.visible and screen_fits(), "the well asks which floor, the Mill's too")
	at_well.call([])
	check(main.menu._list.get_child_count() == 4, "one floor of the Mill, two of the cellar")
	line("The Drowned Mill, floor 1").pressed.emit()
	check(main.area == "mill_1" and sim.is_mill() and sim.get_depth() == 0, "and leads down to it")
	check(main._mill != null and main.hud.fighting, "where the race runs and Ben fights")

	# He stays on the bank, throws the rope at a snail near enough and does nothing else.
	var heard := {}
	var jets := 0
	for i in 60 * 40:
		var me := sim.get_player_position()
		var enemies := sim.get_enemies()
		var to := Vector2.INF
		for e in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
			var way := Vector2(enemies[e + 2], enemies[e + 3]) - me
			if int(enemies[e + 1]) == WorldSim.ENEMY_SNAIL and way.length() < to.length():
				to = way
		for action in ["move_left", "move_right", "aim_left", "aim_right", "aim_up", "aim_down", "skill_1"]:
			Input.action_release(action)
		if to != Vector2.INF:
			if absf(to.x) > 40.0:
				Input.action_press("move_right" if to.x > 0 else "move_left")
			var aim := to.normalized()
			Input.action_press("aim_right" if aim.x > 0 else "aim_left", absf(aim.x))
			Input.action_press("aim_down" if aim.y > 0 else "aim_up", absf(aim.y))
			if i % 2 and jets > 0:
				Input.action_press("skill_1")
		fast(1)
		var shots := sim.get_shots()
		for k in range(0, shots.size(), WorldSim.SHOT_STRIDE):
			jets += 1 if shots[k + 6] == 1.0 else 0
		var events := sim.get_events()
		for k in range(0, events.size(), WorldSim.EVENT_STRIDE):
			heard[events[k]] = true
		if heard.has(WorldSim.EVENT_FLIP) or sim.get_player_state() == WorldSim.STATE_DEAD:
			break
	for action in ["move_left", "move_right", "aim_left", "aim_right", "aim_up", "aim_down", "skill_1"]:
		Input.action_release(action)
	check(jets > 0, "a water snail spits a jet")
	check(heard.has(WorldSim.EVENT_FLIP), "and the rope flips it out of the race")
	check(sim.check_replay(sim.get_replay()) == "", "a replay of the Mill ends the same")

	at_well.call(["mill_2", "mill_3"])
	check(main.menu._list.get_child_count() == 6, "all three floors are open")
	line("The Miller's floor").pressed.emit()
	check(main.area == main.MILLER and sim.is_mill() and sim.get_miller().y > 0, "the Miller waits on the last one")

	at_well.call(["told_wheel", "beat_miller", "pump_promised"])
	main.menu.close()
	check(sim.find_tile(MapView.PUMP).x < 0, "no pump on the day it is promised")
	main.go_to_sleep()
	while main.talk.visible:
		talk_through([])
	check(farm.has_flag("irrigation"), "Tobias builds it overnight")
	main.go_outside()
	check(sim.find_tile(MapView.PUMP).x >= 0 and main._map._pump != null and main._mill == null, "it stands on the bank")
	sim.stand_below(MapView.PUMP)
	fast(1)
	check(main.hud.prompt.contains("waters both fields"), "and says what it does")
	check(farm.load_save(before, main._map_text("farm")) == "", "back to the save from before")
	main.go_outside()


## The debug menu: every moment of the story starts what it says, the rest does what its line says, and the
## player's own game comes back untouched.
func check_debug_menu() -> void:
	var farm: FarmSim = main.farm
	var sim: WorldSim = main.sim
	var debug: DebugMenu = main.debug_menu
	main.go_outside()
	var before := farm.get_save()
	main.open_menu()
	check(screen_fits(), "the pause menu fits")
	line("Debug").pressed.emit()
	check(main.menu.visible and main.menu._title.text == "Debug" and screen_fits(), "it leads to the debug menu")
	for page: Callable in [debug.open_story.bind(0, DebugMenu.SECOND_PAGE), debug.open_story.bind(DebugMenu.SECOND_PAGE, DebugMenu.STORY.size()),
			debug.open_floors, debug.open_fights, debug.open_farm, debug.open_ben]:
		page.call()
		check(screen_fits(), "its page fits: " + main.menu._title.text)
	main.menu.close()

	# Backwards, so that each has to take away what belongs to later ones.
	for moment in range(DebugMenu.STORY.size() - 1, -1, -1):
		var title: String = DebugMenu.STORY[moment][0]
		debug.go_to(moment)
		if not main.talk.visible:
			fast(1)
			press("interact")
		check(main.talk.visible or main.winch.visible, "it can be played: " + title)
		if main.winch.visible:
			main.winch.close()
		var talked := 0
		while main.talk.visible and talked < 5:
			talk_through([])
			talked += 1
		main.menu.close()
		main.skill_tree.close()
	debug.go_to(12)
	var spoken: String = main.talk._text.text if main.talk.visible else ""
	fast(1)
	press("interact")
	talk_through([])
	check(spoken == "" and farm.is_mill_open(), "Tobias opens the Mill")
	debug.go_to(DebugMenu.STORY.size() - 1)
	talk_through([])
	check(farm.has_flag("irrigation") and farm.has_flag("told_pump"), "the pump's morning is told")

	for depth in DebugMenu.FLOORS:
		debug.go_down(depth, false)
		check(sim.get_depth() == depth and not sim.is_mill() and not main.is_peaceful(), "down to floor %d" % (depth + 1))
	for depth in DebugMenu.MILL_FLOORS:
		debug.go_down(depth, true)
		check(sim.get_depth() == depth and sim.is_mill(), "down to the Mill's floor %d" % (depth + 1))
	main.open_menu()
	line("Debug").pressed.emit()
	check(screen_fits() and not main.menu._list.get_children().any(func(b: Button) -> bool: return b.text.contains("Story")),
			"in a dungeon it leaves the farm alone")
	main.menu.close()
	debug.raid(2)
	check(sim.is_raid() and main.area == "raid", "a raid begins")
	main.enter("farm")
	debug.go_to(3)
	debug.evening()
	check(farm.get_minute() >= FarmSim.DUSK, "it can be evening")
	debug.give()
	check(farm.get_minute() >= FarmSim.DUSK and farm.get_count(FarmSim.ORE) >= 10, "and stays so when there are things")
	var level := farm.get_level()
	debug.level_up()
	check(farm.get_level() == level + 1, "a level up")
	debug.arm()
	check(farm.knows_special(WorldSim.WEAPON_SPEAR), "all weapons and specials")
	main.menu.open(main.trade.bag(main.open_skills), main.trade.bag_title)
	check(main.menu._title.position.x >= 0.0, "also from side to side")
	check(screen_fits(), "the bag fits with everything in it")
	line("Special: ").pressed.emit()
	check(farm.uses_second(farm.get_held_weapon()) and line("Special: ").text.contains(Trade.SECONDS[farm.get_held_weapon()][0]),
			"the bag chooses the second special")
	main.menu.close()
	main.train()
	check(sim.is_second_special(), "which he takes along")
	main.open_tries()
	check(screen_fits(), "the list of what to try fits")
	line("Special: ").pressed.emit()
	check(not sim.is_second_special(), "and the training room has both")
	main.enter("farm")
	debug.befriend()
	debug.befriend()
	check(farm.get_friend_level("wick") == 2, "friends")
	debug.ripen()
	debug.tire()
	check(farm.get_stamina() == 4, "tired")
	var season := farm.get_season()
	debug.next_season()
	while main.talk.visible:
		talk_through([])
	check(farm.get_season() != season and farm.get_minute() < FarmSim.EVENING, "the next season")
	debug.rain()
	while main.talk.visible:
		talk_through([])
	check(farm.is_raining(), "a rainy morning")
	debug.renovate(FarmSim.PROJECT_BARN)
	check(main.renovation.visible, "a renovation")
	play_renovation()
	check(farm.is_renovated(FarmSim.PROJECT_BARN), "which can be finished")
	debug.cat()
	fast(1)
	press("interact")
	talk_through([])
	check(farm.has_flag("cat_home"), "the cat follows him")
	debug.new_game()
	while main.talk.visible:
		talk_through([])
	check(farm.has_flag(DebugMenu.FLAG) and farm.get_day() == 1, "even a new game")
	debug.give()  # must not put the new game aside in place of the own one

	check(debug.has_own_game(), "all the while the own game waits")
	debug.open()
	line("Back to my own game").pressed.emit()
	while main.talk.visible:
		talk_through([])
	check(not farm.has_flag(DebugMenu.FLAG) and not debug.has_own_game(), "and comes back")
	check(FileAccess.get_file_as_string(SAVE) == before, "as it was")  # Ben wakes up in it, which may tell something
	main.go_outside()


func check_raid() -> void:
	var farm: FarmSim = main.farm
	var before := farm.get_save()
	var map: String = main._map_text("farm")
	farm.load_save(before.replace("\nend\n", "\nflag skill_point\nend\n"), map)
	main.enter("farm")
	stand_at("N", "from 18:00")
	while farm.get_minute() < FarmSim.DUSK:
		farm.step()
	stand_at("N", "ring the bell")
	press("interact")
	line("Ring it").pressed.emit()
	check(main.area == "raid" and main.sim.is_raid() and not main.is_peaceful(), "the raid begins")
	var plots := farm.get_plots()
	for i in 60 * 120:  # do nothing, and fall
		fast(1)
		if main.sim.get_player_state() == WorldSim.STATE_DEAD:
			break
	var money := farm.get_money()
	fast(100)
	check(main.hud.note.size() >= 2 and main.hud.prompt.contains("bed"), "a defeat says that nothing is lost")
	check(farm.get_plots() == plots and farm.get_money() == money and not farm.can_raid(), "crops and coins stay")
	press("attack")
	check(main.area == "house", "and he wakes at home")
	if main.talk.visible:
		talk_through([])
	while farm.get_minute() < FarmSim.DUSK:
		farm.step()
	main.enter("farm")
	money = farm.get_money()
	main.start_raid(3)
	fast(400)
	check(main.sim.get_wave() == 1 and main.sim.get_room_waves() == 3, "three waves come")
	main._end_raid(true)
	check(main.area == "farm" and farm.get_money() > money, "a win pays and leads home")
	stand_at("N", "for today")
	farm.load_save(before, map)
	main.enter("farm")


func check_brewing() -> void:
	main.enter("farm")
	main.sim.stand_below("B")
	fast(1)
	check(main.hud.prompt.contains("brew health potions"), "the barn offers potion brewing")
	press("interact")
	var recipe := line("Brew health potion")
	check(main.menu.visible and not recipe.disabled and screen_fits(), "the brewing menu fits and accepts the ingredients")
	var carrots: int = main.farm.get_count(FarmSim.CARROT)
	var apples: int = main.farm.get_count(FarmSim.APPLE)
	var potions: int = main.farm.get_count(FarmSim.HEALTH_POTION)
	recipe.pressed.emit()
	check(main.farm.get_count(FarmSim.CARROT) == carrots - 1 and main.farm.get_count(FarmSim.APPLE) == apples - 1,
			"brewing uses a carrot and an apple")
	check(main.farm.get_count(FarmSim.HEALTH_POTION) == potions + 1 and main.trade.bag_title().contains("Health potions"),
			"the brewed potion appears in the bag")


func check_cellar() -> void:
	var farm: FarmSim = main.farm
	var sim: WorldSim = main.sim
	var ore := farm.get_count(FarmSim.ORE)
	press("interact")
	talk_through([])
	check(main.area == "cellar_1" and sim.get_room() == 1, "the well leads into the cellar")
	check(sim.get_food(WorldSim.FOOD_CARROT) == 3, "with three carrots")
	check(not main._map._exit_rope.visible, "the exit rope stays hidden during the fight")
	sim.stand_below("d")
	fast(1)
	# "Money and things" gave him pepper oil and potions too.
	check(main.hud.slots.size() == 4 and sim.get_food(WorldSim.FOOD_OIL) == 3, "the flask of pepper oil comes along")
	check(sim.get_food(WorldSim.FOOD_HEALTH_POTION) == 1, "Ben packs one health potion")
	main._choose(-1)
	fast(1)
	check(main.hud.slot_hint.contains("drink health potion"), "the potion has its own action")
	press("potion")
	check(sim.get_food(WorldSim.FOOD_HEALTH_POTION) == 1, "the potion is saved at full health")
	main._choose(-1)
	fast(1)
	check(main.hud.slot_hint.contains("oil the blade"), "and is chosen like food")
	Input.action_press("potion")
	fast(1)
	Input.action_release("potion")
	fast(1)
	check(sim.is_oiled() and sim.get_food(WorldSim.FOOD_OIL) == 2, "one charge oils the blade")
	main._choose(2)
	check(main.hud.prompt == "", "the door is closed at first")
	check(clear_room(), "the first room can be cleared")
	sim.stand_below("d")
	fast(60)
	check(main.hud.prompt.contains("deeper"), "then the door opens")
	check(main.hud.note.any(func(text: String) -> bool: return text.begins_with("Behind the door")),
			"and it is said what waits behind it")
	var health := sim.get_player_health()
	press("interact")
	check(sim.get_room() == 2 and main.area == "cellar_2", "and leads to the second room")
	check(sim.get_player_health() == health, "wounds stay")
	var rope: Sprite2D = main._map._exit_rope
	check(not rope.visible, "the next room starts with its rope hidden too")
	check(clear_room(), "the second room can be cleared")
	check(rope.visible and rope.region_rect.size.y < rope.texture.get_height(), "the rope starts lowering after the fight")
	sim.stand_below("U")
	fast(1)
	check(not main.hud.prompt.contains("climb up"), "the climb prompt waits for the rope to reach the floor")
	fast(200)
	check(rope.region_rect.size == rope.texture.get_size(), "the rope has fully descended")
	var loot := sim.get_loot(WorldSim.LOOT_ORE)
	check(loot > 0, "there is ore")
	check(main.hud.prompt.contains("climb up"), "the rope leads up")
	press("interact")
	check(main.area == "farm" and farm.get_count(FarmSim.ORE) == ore + loot, "the ore comes home")
	check(farm.get_skill_points() == 1, "the first cleared room gives a skill point")
	talk_through(["Choose now"])
	var tree: SkillTree = main.skill_tree
	check(tree.visible and main.get_tree().paused, "the skills can be chosen, on a tree")
	check(tree.size == main.get_viewport().get_visible_rect().size / SkillTree.SCALE, "the tree fills the screen")
	tree.select(false, WorldSim.SKILL_WARD)
	tree.choose_selected()
	check(not tree.visible and main.menu.visible and main.get_tree().paused, "a skill has a page of its own")
	check(line("Learn it").text != "" and screen_fits(), "which fits on the screen")
	line("Learn it").pressed.emit()
	check(farm.get_skill() == WorldSim.SKILL_WARD and farm.get_skill_points() == 0, "Ben learns one")
	check(line("> On the rope").disabled and line("Rank 2 A").disabled, "it is on the rope, and no point is left for rank 2")
	line("Back").pressed.emit()
	check(tree.visible and not main.menu.visible and main.get_tree().paused, "back on the tree")
	check(tree._button(false, WorldSim.SKILL_WARD) == "R1" and tree._knows(SkillTree.place_of(false, WorldSim.SKILL_WARD)),
			"the tree shows it learned and on the rope")
	tree.select(true, WorldSim.ACTIVE_BASH)
	tree.choose_selected()
	check(line("Learn it").disabled and line("Put it on L1").disabled, "a move he has not learned waits for a point")
	line("Back").pressed.emit()
	check(not tree._locked(SkillTree.place_of(true, WorldSim.ACTIVE_BASH)), "Bash grows from Ward, which he knows")
	check(tree._locked(SkillTree.place_of(true, WorldSim.ACTIVE_THORNS))
			and tree._locked(SkillTree.place_of(true, WorldSim.ACTIVE_COUNTER)), "the moves above what he lacks are locked")
	tree.select(true, WorldSim.ACTIVE_THORNS)
	tree.choose_selected()
	check(line("Learn Bash first").disabled, "a locked move says what it grows from")
	main.menu.close()
	check(farm.get_xp() > 0 and farm.get_level() == 0, "what fell is experience, and it came home")
	var mastery := farm.get_mastery(farm.get_held_weapon())
	check(mastery > 0 and not farm.knows_special(farm.get_held_weapon()), "so did the weapon's mastery")
	main.menu.open(main.trade.bag(main.open_skills), main.trade.bag_title)
	check(line("Rope: Ward").text != "", "the bag shows it")
	check(main.trade.bag_title().contains("% learned"), "and how far its special is learned")
	check(screen_fits(), "the bag fits on the screen")
	main.menu.close()
	check(farm.get_minute() >= FarmSim.EVENING, "it is evening")
	sim.stand_below("W")
	fast(1)
	check(main.hud.prompt.contains("tomorrow"), "one run a day")


func check_death() -> void:
	var farm: FarmSim = main.farm
	main.sim.stand_below("C")
	fast(1)
	press("interact")
	check(main.area == "house", "the house can be entered")
	main.sim.stand_below("V")
	fast(1)
	press("interact")
	check(main.menu.visible, "the house offers the bed")
	line("Sleep").pressed.emit()
	check(farm.get_day() == 3 and main.area == "house" and not paused, "the next day begins")
	main.go_outside()
	main.sim.stand_below("W")
	fast(1)
	press("interact")
	check(main.area == "cellar_1", "the cellar is open again")
	fast(60 * 120)
	check(main.sim.get_player_state() == WorldSim.STATE_DEAD, "standing around is deadly there too")
	check(main.sim.get_skill() == WorldSim.SKILL_WARD, "he took the skill along")
	fast(1)
	check(main.hud.note.size() == 2 and main.hud.note[0].begins_with("He keeps"), "he hears what he keeps and what finished him")
	check(main.hud.prompt.contains("practise"), "and may practise against it")
	var kind: int = main.sim.get_last_hurt_by()
	press("interact")
	check(main.area == "training" and farm.get_day() == 3, "practice is in the training room, the same evening")
	fast(400)
	var enemies: PackedFloat32Array = main.sim.get_enemies()
	var alone: bool = enemies.size() > 0
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		alone = alone and int(enemies[i + 1]) == kind
	check(alone, "against the kind that finished him")
	main.leave_training()
	check(main.area == "house" and farm.get_day() == 4, "Ben wakes up at home")
	farm.step()
	for i in 60 * 60 * 13:
		if farm.get_day() > 4:
			break
		if farm.get_minute() < FarmSim.MIDNIGHT - 1:
			farm.step()
		else:
			fast(1)
	check(farm.get_day() == 5, "at midnight he falls asleep")


func check_save() -> void:
	var farm: FarmSim = main.farm
	var map := FileAccess.get_file_as_string("res://maps/farm.txt")
	var other := FarmSim.new()
	check(main.save.read(other, map) and other.get_save() == farm.get_save(), "the morning is saved")
	var file := FileAccess.open(SAVE, FileAccess.WRITE)
	file.store_string("bensfarm 1\nday")
	file.close()
	check(main.save.read(other, map) and other.get_day() == 4, "a broken save falls back to the day before")
	check(FileAccess.file_exists(SAVE + ".broken"), "and is kept")


## M5c: the living wood from her basket grows into a hedge over night. Lunch is shut out until Ben cuts a gate.
func check_hedge() -> void:
	var farm: FarmSim = main.farm
	var sim: WorldSim = main.sim
	var map := FileAccess.get_file_as_string("res://maps/farm.txt")
	var saved := farm.get_save()
	var flags := ["arrived", "footprints", "met_lunch", "told_skill_point", "beat_rootmother"]
	var text := saved.replace("\nend\n", "\nflag %s\nend\n" % "\nflag ".join(flags))
	check(farm.load_save(text, map) == "", "a save from after her fall")
	main.go_to_sleep()
	while main.talk.visible:
		talk_through([])
	check(farm.has_flag("living_wood") and farm.has_flag("supper_list"), "her basket is unpacked at home")
	main.go_outside()
	sim.come_from(main.BROKEN_FENCE)
	fast(1)
	check(main.hud.prompt.ends_with("plant the living wood"), "the broken fence wants the wood")
	press("interact")
	talk_through(["Plant"])
	check(farm.has_flag("wood_planted"), "it is planted")
	check(main._map._broken[0].region_rect.position.x == MapView.HEDGE_PLANTED * MapView.TERRAIN_FRAME, "and shows")

	main.go_to_sleep()
	while main.talk.visible:
		talk_through([])
	main.go_outside()
	var gate := sim.find_tile(main.HEDGE) + Vector2i.DOWN  # the middle of three
	check(sim.get_tile(gate.x, gate.y) == main.HEDGE and sim.get_tile(gate.x, gate.y + 1) == main.HEDGE, "a hedge has grown")
	var lunch: Sprite2D = main._map._lunch
	check(lunch.position.x > (gate.x + 1) * MapView.TILE and main._map._spoon.visible, "Lunch sits outside with a spoon")
	sim.come_from(main.HEDGE)
	fast(1)
	check(root.get_node("Music")._level == 0.0, "the farm is quiet while Lunch is shut out")
	check(main.hud.prompt.ends_with("cut a little gate"), "the hedge can be cut")
	press("interact")
	talk_through(["Cut"])
	check(main.area == "farm" and sim.get_tile(gate.x, gate.y) == main.GATE, "the farm has a gate now")
	check(lunch != main._map._lunch and main._map._lunch.position.x > (gate.x + 1) * MapView.TILE, "Lunch comes in")
	check(root.get_node("Music")._level == 1.0, "and the farm's music comes back")
	await hold("move_right", 40)
	check(sim.get_player_position().x > (gate.x + 1) * MapView.TILE, "and Ben walks out through it")
	check(farm.load_save(saved, map) == "", "back to the save from before")
	main.go_outside()


## The bag's button, the roll, the heavy attack and what the anvil does are said where they are needed.
func check_finding_things() -> void:
	var farm: FarmSim = main.farm
	var map: String = main._map_text("farm")
	var bag: String = main._controls().label("inventory")
	check(farm.load_save("bensfarm 16\nwell 1\nxp 100\nflag arrived\nflag met_lunch\nflag well_done\nflag first_descent\nflag skill_point\n"
			+ "flag told_skill_point\nflag footprints\nflag met_grete\nflag met_marta\nflag met_iwan\nflag asked_down\n"
			+ "flag winch_parts\nflag soup_done\nflag bet_won\nitem ore 200\nmoney 2000\nend\n", map) == "", "a save with points to spend")
	main.enter("farm")
	fast(1)
	check(main.hud.goal.contains("(%s)" % bag) and not main.hud.goal.contains("<"), "the goal names the bag's button: " + main.hud.goal)
	check(main.hud.goal_more.contains("+1") and main.hud.goal_more.contains("50%"), "and below it, what he can afford")
	main.open_menu()
	check(screen_fits(), "the pause menu fits")
	line("Bag").pressed.emit()
	check(main.menu.visible and main.trade.bag_title() == main.menu._title.text, "the pause menu opens the bag")
	main.menu.close()
	main.open_controls()
	check(screen_fits() and main.menu._title.text.contains("Roll:") and not main.menu._title.text.contains("<"), "the controls fit on a page")
	main.menu.close()

	main._open_anvil()
	check(line("Scythe +1").text.contains("+50% damage"), "the anvil says what a level does")
	check(line("Ember rune").disabled, "the rune needs better weapons")
	for i in 3:
		line("Scythe +").pressed.emit()
	check(line("Scythe +4").text.contains("+30% damage"), "there are levels after the third")
	line("ember rune").pressed.emit()
	check(farm.has_ember() and screen_fits(), "Marta cuts the rune")
	main.menu.close()
	main.open_bag()
	check(main.menu._title.text.contains("ember rune"), "the bag shows it")
	main.menu.close()

	main.descend(0, 6)
	fast(200)
	var roll: String = main._controls().label("dodge")
	check(main.hud.prompt.begins_with(roll + ": roll"), "the first fight shows how to roll: " + main.hud.prompt)
	Input.action_press("move_down")
	press("dodge")
	Input.action_release("move_down")
	fast(30)
	check(farm.has_flag("knows_roll") and main.hud.prompt.begins_with("Hold"), "then the heavy attack: " + main.hud.prompt)
	for i in 5:  # a blow may interrupt it
		Input.action_press("attack")
		fast(70)
		Input.action_release("attack")
		fast(20)
	check(farm.has_flag("knows_heavy") and not main.hud.prompt.begins_with("Hold"), "and then no more")


## Closing the game in the middle of a day keeps the day.
func check_closing() -> void:
	var farm: FarmSim = main.farm
	var map: String = main._map_text("farm")
	var kept := FarmSim.new()
	check(farm.load_save("bensfarm 16\nwell 1\nminute 700\nflag arrived\nflag met_lunch\nflag well_done\nmoney 77\nitem carrot 5\nend\n",
			map) == "", "a save from the middle of a day")
	main.enter("farm")
	farm.sell(FarmSim.CARROT, 1)
	var money := farm.get_money()
	main.notification(Node.NOTIFICATION_WM_CLOSE_REQUEST)
	check(main.save.read(kept, map) and kept.get_money() == money and kept.get_minute() == 700, "closing it saves the day")

	main.sim.stand_below("W")  # what a conversation changes is kept only once it is over
	main.tell("first_descent")
	check(main.talk.visible and main.save_now(), "closing it while somebody talks")
	check(main.save.read(kept, map) and not kept.has_flag("first_descent"), "saves what was before")
	talk_through([])
	check(main.save_now() and main.save.read(kept, map) and kept.has_flag("first_descent"), "and afterwards what is now")

	var carrots := farm.get_count(FarmSim.CARROT)
	main.descend(0, 6)
	fast(30)
	check(farm.get_count(FarmSim.CARROT) < carrots, "he takes food down")
	main.notification(Node.NOTIFICATION_APPLICATION_PAUSED)
	check(main.menu.visible and main.menu._title.text.contains("will not have happened"), "the menu says what happens to the run")
	check(main.save.read(kept, map) and kept.get_count(FarmSim.CARROT) == carrots and kept.get_minute() == 700,
			"in a run, the day from before it is kept")
	main.menu.close()
	for i in 60 * 120:
		fast(1)
		if not main._defeat.is_empty():
			break
	check(main.save_now() and main.save.read(kept, map) and kept.get_minute() >= FarmSim.EVENING, "a defeat cannot be undone by closing it")
	main.go_to_sleep()
	while main.talk.visible:
		talk_through([])
	main.go_outside()


func check_supply_crate() -> void:
	var sim: WorldSim = main.sim
	var map := FileAccess.get_file_as_string("res://maps/farm.txt")
	check(main.farm.load_save("bensfarm 12\nwell 1\nend\n", map) == "", "load a farm without packed potions")
	main.descend(0, 6) # This seed puts a potion in the first crate.
	fast(1)
	var cell := sim.find_tile("%")
	var crate: Sprite2D = main._map.props.get(cell)
	check(crate != null and main.hud.slots.size() <= 2, "the crate is drawn and Ben has no potion slot yet")
	if crate == null:
		return
	sim.come_from("%")
	Input.action_press("aim_right")
	press("attack")
	fast(35)
	Input.action_release("aim_right")
	check(sim.get_tile(cell.x, cell.y) == ":" and crate.region_rect.position.x == MapView.CRATE_FRAME.x,
			"the attack clears the crate and leaves splinters")
	check(sim.get_food(WorldSim.FOOD_HEALTH_POTION) == 1 and main.hud.slots.size() == 3,
			"the found potion appears in the item bar even without a potion packed")
	for tile in [";", "_"]:
		cell = sim.find_tile(tile)
		var stock: Sprite2D = main._map.props.get(cell)
		check(stock != null and stock.texture == MapView.DungeonScenery.PROPS, "the stores stand on their tiles")
		if not stock:
			continue
		sim.come_from(tile)
		Input.action_press("aim_right")
		press("attack")
		fast(35)
		Input.action_release("aim_right")
		check(sim.get_tile(cell.x, cell.y) == ":" and stock.texture == MapView.HEAPS and stock.get_parent() == main._map,
				"broken stores leave only debris underfoot")


func check_labels() -> void:
	# The Retroid prints A on the right-hand button, an Xbox pad on the bottom one.
	var controls: Node = root.get_node("Controls")
	for nintendo in [true, false]:
		controls.set_nintendo_labels(nintendo)
		var press := InputEventJoypadButton.new()
		press.button_index = JOY_BUTTON_B if nintendo else JOY_BUTTON_A
		check(press.is_action("attack"), "label A attacks (nintendo labels: %s)" % nintendo)
		check(press.is_action("ui_accept"), "label A confirms (nintendo labels: %s)" % nintendo)
