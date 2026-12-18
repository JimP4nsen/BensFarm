extends SceneTree
## Lets a bot fight the Rootmother and saves pictures of it, to check the look without playing. The bot
## waits behind the left brazier, steps out of the line once the root no longer follows, cuts the burning root
## and gets away from the sweep. Needs a window.
##
## With "oil" Ben brings a flask of pepper oil: he oils the blade and cuts the roots wherever they lie.
##
##   godot --path godot --script res://tools/boss_shots.gd -- <folder> [seconds] [seconds between pictures] [scythe|hammer|sword|spear] [oil]

const BAIT := Vector2(104, 172)  # behind the left brazier, as the first root sees it


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	var args := OS.get_cmdline_user_args()
	if args.is_empty():
		printerr("usage: -- <folder> [seconds] [seconds between pictures] [scythe|hammer|sword|spear]")
		quit(1)
		return
	var steps := int((float(args[1]) if args.size() > 1 else 40.0) * 60)
	var between := int((float(args[2]) if args.size() > 2 else 1.0) * 60)
	var main: Node = load("res://scenes/main.tscn").instantiate()
	main.settings.path = "user://boss_shots.cfg"
	main.tells_story = false
	root.add_child(main)
	main.sfx.enabled = false
	for weapon in WorldSim.WEAPON_COUNT:
		if Trade.WEAPONS[weapon].to_lower() in args.slice(3):
			main._training_weapon = weapon
	var oil := "oil" in args.slice(3)
	if oil:
		main.farm.cheat()  # money and things, the oil among them
	main.enter(main.BOSS, 5)
	if oil:
		main._choose(-1)  # the flask
	for i in steps:
		_play(main.sim, i)
		_hold("potion", oil and not main.sim.is_oiled() and i % 2 == 0)
		await physics_frame
		if i % between == between - 1:
			await process_frame
			root.get_texture().get_image().save_png("%s/boss_%03d.png" % [args[0], i / between])
	quit()


func _play(sim: WorldSim, step: int) -> void:
	var me := sim.get_player_position()
	var enemies := sim.get_enemies()
	var move := (BAIT - me).normalized() if me.distance_to(BAIT) > 3.0 else Vector2.ZERO
	var attack := false
	var dodge := false
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		if int(enemies[i + 1]) != WorldSim.ENEMY_ROOT:
			continue
		var at := Vector2(enemies[i + 2], enemies[i + 3])
		var dir := Vector2(enemies[i + 5], enemies[i + 6]).normalized()
		var state := int(enemies[i + 4])
		var length: float = enemies[i + 9]
		var on := Geometry2D.get_closest_point_to_segment(me, at, at + dir * length)
		var side := signf(dir.cross(me - at))
		if state == WorldSim.ENEMY_WINDUP and enemies[i + 11] == 1.0 and me.distance_to(on) < 24.0:
			move = dir.orthogonal() * (side if side != 0.0 else 1.0)
			break
		if state == WorldSim.ENEMY_SWEEP and me.distance_to(on) < 40.0:
			move = -dir.orthogonal() * enemies[i + 11]
			dodge = enemies[i + 8] > 0.8
			break
		if state in [WorldSim.ENEMY_RECOVER, WorldSim.ENEMY_SWEEP] and (enemies[i + 10] > 0.0 or sim.is_oiled()):
			move = (on - me).normalized() if me.distance_to(on) > 18.0 else Vector2.ZERO
			attack = me.distance_to(on) <= 24.0
	_set_axis("move_left", "move_right", move.x)
	_set_axis("move_up", "move_down", move.y)
	_hold("attack", attack and step % 2 == 0)
	_hold("dodge", dodge and step % 2 == 0)


func _set_axis(negative: String, positive: String, value: float) -> void:
	Input.action_press(negative, maxf(0.0, -value)) if value < 0.0 else Input.action_release(negative)
	Input.action_press(positive, value) if value > 0.0 else Input.action_release(positive)


func _hold(action: String, pressed: bool) -> void:
	if pressed:
		Input.action_press(action)
	else:
		Input.action_release(action)
