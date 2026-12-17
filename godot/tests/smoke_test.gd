extends SceneTree
## Starts the real main scene and walks. Exits with 1 on a failed check.
##
##   godot --headless --path godot --script res://tests/smoke_test.gd
##   godot --path godot --script res://tests/smoke_test.gd -- --shot <file.png>   (needs a window)

var failures := 0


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


func _run() -> void:
	var main: Node = load("res://scenes/main.tscn").instantiate()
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

	# The Retroid prints A on the right-hand button, an Xbox pad on the bottom one.
	var controls: Node = root.get_node("Controls")
	for nintendo in [true, false]:
		controls.set_nintendo_labels(nintendo)
		var press := InputEventJoypadButton.new()
		press.button_index = JOY_BUTTON_B if nintendo else JOY_BUTTON_A
		check(press.is_action("attack"), "label A attacks (nintendo labels: %s)" % nintendo)
		check(press.is_action("ui_accept"), "label A confirms (nintendo labels: %s)" % nintendo)

	var args := OS.get_cmdline_user_args()
	var shot := args.find("--shot")
	if shot >= 0 and shot + 1 < args.size():
		await process_frame
		await process_frame
		root.get_texture().get_image().save_png(args[shot + 1])
	print("smoke test passed" if failures == 0 else "%d check(s) failed" % failures)
	quit(1 if failures else 0)
