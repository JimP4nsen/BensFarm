extends SceneTree
## Starts the real main scene: walks, climbs down the well, fights, dies, tries again, uses the
## menu. Exits with 1 on a failed check.
##
##   godot --headless --path godot --script res://tests/smoke_test.gd
##   godot --path godot --script res://tests/smoke_test.gd -- --shot <file.png>   (needs a window)

const SETTINGS := "user://smoke_settings.cfg"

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
	root.add_child(main)
	await physics_frame
	var sim: WorldSim = main.sim
	check(sim.get_map_size().x > 0, "the farm map is loaded")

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
	await check_menu(sim)
	check_labels()

	DirAccess.remove_absolute(ProjectSettings.globalize_path(SETTINGS))
	print("smoke test passed" if failures == 0 else "%d check(s) failed" % failures)
	quit(1 if failures else 0)


func check_training(sim: WorldSim) -> void:
	# The well leads to the training room.
	main.enter("farm", 1)
	Input.action_press("move_right")
	for i in 60:
		if main.hud.prompt != "":
			break
		fast(1)
	Input.action_release("move_right")
	check(main.hud.prompt.contains("well"), "the well offers to climb down")
	Input.action_press("interact")
	fast(1)
	Input.action_release("interact")
	check(main.area == "training", "the well leads to the training room")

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

	main.crowd()
	fast(120)
	check(main._enemies.size() == main.CROWD, "a crowd of %d can be shown" % main.CROWD)
	await process_frame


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
	var shake: bool = main.settings.shake
	for button: Button in main.menu._list.get_children():
		if button.text.begins_with("Screen shake"):
			button.pressed.emit()
			check(button.text.ends_with("off" if shake else "on"), "the switch shows its new state")
	check(main.settings.shake != shake and main.menu.visible, "a switch in the menu works")
	await tap("ui_cancel")
	check(not main.menu.visible and not paused, "back closes the menu")


func check_labels() -> void:
	# The Retroid prints A on the right-hand button, an Xbox pad on the bottom one.
	var controls: Node = root.get_node("Controls")
	for nintendo in [true, false]:
		controls.set_nintendo_labels(nintendo)
		var press := InputEventJoypadButton.new()
		press.button_index = JOY_BUTTON_B if nintendo else JOY_BUTTON_A
		check(press.is_action("attack"), "label A attacks (nintendo labels: %s)" % nintendo)
		check(press.is_action("ui_accept"), "label A confirms (nintendo labels: %s)" % nintendo)
