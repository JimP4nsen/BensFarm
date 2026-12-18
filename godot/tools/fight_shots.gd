extends SceneTree
## Lets a simple bot fight in the training room and saves pictures of it, to check the look
## without playing. Needs a window.
##
##   godot --path godot --script res://tools/fight_shots.gd -- <folder> [seconds] [seconds between pictures] [scythe|hammer|sword|spear]
##       [blade|ward|wild|<moves>]
## <moves>: up to three of counter, bash, spores, bleed, thorns, seedling, with commas: on R2, L1, L2.


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	var args := OS.get_cmdline_user_args()
	if args.is_empty():
		printerr("usage: -- <folder> [seconds] [seconds between pictures] [scythe|hammer|sword|spear] [blade|ward|wild|<moves>]")
		quit(1)
		return
	var steps := int((float(args[1]) if args.size() > 1 else 30.0) * 60)
	var between := int((float(args[2]) if args.size() > 2 else 2.0) * 60)
	var main: Node = load("res://scenes/main.tscn").instantiate()
	main.settings.path = "user://fight_shots.cfg"
	main.tells_story = false
	root.add_child(main)
	main.sfx.enabled = false
	if args.size() > 3:
		main._training_weapon = maxi(0, Trade.WEAPONS.map(func(n: String) -> String: return n.to_lower()).find(args[3]))
	main.enter("training", 5)
	if args.size() > 4:  # after enter(), which takes what Ben has learned
		main._training_skill = maxi(0, ["none", "blade", "ward", "wild"].find(args[4]))
		var moves := args[4].split(",")
		main._training_slots = PackedInt32Array([0, 0, 0])
		for slot in mini(moves.size(), WorldSim.SLOTS):
			main._training_slots[slot] = maxi(0, Trade.ACTIVES.map(func(a: Array) -> String: return a[0].to_lower()).find(moves[slot]))
		main.enter("training", 5)
	for i in steps:
		_play(main.sim, i)
		await physics_frame
		if i % between == between - 1:
			await process_frame
			root.get_texture().get_image().save_png("%s/fight_%03d.png" % [args[0], i / between])
	quit()


func _play(sim: WorldSim, step: int) -> void:
	var me := sim.get_player_position()
	var enemies := sim.get_enemies()
	var to := Vector2.ZERO
	var away := Vector2.ZERO
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var offset := Vector2(enemies[i + 2], enemies[i + 3]) - me
		var state := int(enemies[i + 4])
		if state != WorldSim.ENEMY_EMERGE and (to == Vector2.ZERO or offset.length() < to.length()):
			to = offset
		if state == WorldSim.ENEMY_ACT and offset.length() < 50.0:
			away = Vector2(-enemies[i + 6], enemies[i + 5])
	var close := to != Vector2.ZERO and to.length() < 34.0
	var move := away if away != Vector2.ZERO else to.normalized() if not close else Vector2.ZERO
	_set_axis("move_left", "move_right", move.x)
	_set_axis("move_up", "move_down", move.y)
	_hold("dodge", away != Vector2.ZERO and step % 2 == 0)
	_hold("attack", close and away == Vector2.ZERO and step % 2 == 0)
	_hold("skill_1", to.length() > 80.0 and to.length() < 130.0 and step % 2 == 0)
	for slot in WorldSim.SLOTS:
		_hold("skill_%d" % (slot + 2), close and sim.get_slot_ready(slot) >= 1.0 and step % 2 == 0)


func _set_axis(negative: String, positive: String, value: float) -> void:
	Input.action_press(negative, maxf(0.0, -value)) if value < 0.0 else Input.action_release(negative)
	Input.action_press(positive, value) if value > 0.0 else Input.action_release(positive)


func _hold(action: String, pressed: bool) -> void:
	if pressed:
		Input.action_press(action)
	else:
		Input.action_release(action)
