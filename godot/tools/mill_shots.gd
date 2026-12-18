extends SceneTree
## Lets a bot fight the Miller and saves pictures of it, to check the look without playing. The bot waits behind
## the middle frame so that the stone jams there, keeps out of the band of a stone that will not jam and of one
## that rolls or is hauled back, and while he strains it goes up beside the furrow and strikes him. Needs a window.
##
##   godot --path godot --script res://tools/mill_shots.gd -- <folder> [seconds] [seconds between pictures] [scythe|hammer|sword|spear]

const BAIT := Vector2(248, 222)  # behind the middle frame, as the stone sees it
const STONE_RADIUS := 12.0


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
	main.settings.path = "user://mill_shots.cfg"
	main.tells_story = false
	root.add_child(main)
	main.sfx.enabled = false
	for weapon in WorldSim.WEAPON_COUNT:
		if Trade.WEAPONS[weapon].to_lower() in args.slice(3):
			main._training_weapon = weapon
	main.enter(main.MILLER, 5)
	for i in steps:
		_play(main.sim, i)
		await physics_frame
		if i % between == between - 1:
			await process_frame
			root.get_texture().get_image().save_png("%s/mill_%03d.png" % [args[0], i / between])
	quit()


func _play(sim: WorldSim, step: int) -> void:
	var me := sim.get_player_position()
	var enemies := sim.get_enemies()
	var miller := []
	var stone := []
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		if int(enemies[i + 1]) == WorldSim.ENEMY_MILLER:
			miller = Array(enemies.slice(i, i + WorldSim.ENEMY_STRIDE))
		elif int(enemies[i + 1]) == WorldSim.ENEMY_STONE:
			stone = Array(enemies.slice(i, i + WorldSim.ENEMY_STRIDE))
	var move := Vector2.ZERO
	var attack := false
	var dodge := false
	if not miller.is_empty() and not stone.is_empty():
		var feet := Vector2(miller[2], miller[3])
		var rest := feet + Vector2(0, 20)
		var at := Vector2(stone[2], stone[3])
		var end := Vector2(stone[14], stone[15])
		var state := int(stone[4])
		var a := at if state == WorldSim.ENEMY_ACT else rest
		var b := at if state == WorldSim.ENEMY_SWEEP else end
		var on := Geometry2D.get_closest_point_to_segment(me, a, b)
		var locked: bool = state == WorldSim.ENEMY_WINDUP and stone[11] == 1.0
		var danger: bool = (locked and stone[10] == 0.0) or state in [WorldSim.ENEMY_ACT, WorldSim.ENEMY_SWEEP]
		var spot := feet + Vector2(-28, 20)
		if int(miller[4]) != WorldSim.ENEMY_PINNED and me.distance_to(feet) < 60.0:
			move = (me - feet + Vector2(0, 20)).normalized()
		elif danger and me.distance_to(on) < STONE_RADIUS + 16.0:
			var off := Vector2(stone[5], stone[6]).normalized().orthogonal()
			move = off if off.dot(me - on) >= 0.0 else -off
			dodge = state != WorldSim.ENEMY_WINDUP and me.distance_to(at) < 40.0
		elif int(miller[4]) == WorldSim.ENEMY_PINNED:
			move = _way(sim, me, spot)
			attack = me.distance_to(spot) < 8.0
			if attack:
				move = Vector2.ZERO
				_set_axis("aim_left", "aim_right", (feet - me).normalized().x)
				_set_axis("aim_up", "aim_down", (feet - me).normalized().y)
		else:
			move = _way(sim, me, BAIT)
	_set_axis("move_left", "move_right", move.x)
	_set_axis("move_up", "move_down", move.y)
	_hold("attack", attack and step % 2 == 0)
	_hold("dodge", dodge and step % 2 == 0)


## Towards the place, round a frame on the way, across the water and not up it.
func _way(sim: WorldSim, me: Vector2, to: Vector2) -> Vector2:
	if me.distance_to(to) < 3.0:
		return Vector2.ZERO
	var dir := me.direction_to(to)
	var probe := me + dir * 12.0 - Vector2(0, 3)
	if sim.get_tile(int(probe.x / 16.0), int(probe.y / 16.0)) == "|":
		var middle := (probe / 16.0).floor() * 16.0 + Vector2(8, 8)
		var along := dir.orthogonal()
		if along.dot(me - middle) < 0.0:
			along = -along
		return (along + dir * 0.25).normalized()
	var current := sim.get_current(me)
	if current.dot(dir) < 0.0:
		var across := current.orthogonal().normalized()
		return across if across.dot(dir) >= 0.0 else -across
	return dir


func _set_axis(negative: String, positive: String, value: float) -> void:
	Input.action_press(negative, maxf(0.0, -value)) if value < 0.0 else Input.action_release(negative)
	Input.action_press(positive, value) if value > 0.0 else Input.action_release(positive)


func _hold(action: String, pressed: bool) -> void:
	if pressed:
		Input.action_press(action)
	else:
		Input.action_release(action)
