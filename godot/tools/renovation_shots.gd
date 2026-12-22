extends SceneTree
## Pictures of the four renovation mini-games, of the menu at the workbench, and of the farm before and
## after, with the cat at a missed crop. Needs a window:
##   Godot --path godot --script res://tools/renovation_shots.gd -- <folder>

const SAVE := "user://renovation_shots.save"
const SETTINGS := "user://renovation_shots.cfg"

var main: Node


func _initialize() -> void:
	_run.call_deferred()


func fast(steps: int) -> void:
	for i in steps:
		main._physics_process(1.0 / 60.0)


func shot(folder: String, name: String) -> void:
	await process_frame
	await process_frame
	root.get_texture().get_image().save_png(folder.path_join(name + ".png"))
	print("saved ", folder.path_join(name + ".png"))


func _run() -> void:
	var args := OS.get_cmdline_user_args()
	var folder: String = args[0] if args.size() > 0 else OS.get_user_data_dir()
	DirAccess.make_dir_recursive_absolute(folder)
	main = load("res://scenes/main.tscn").instantiate()
	main.settings.path = SETTINGS
	main.save.path = SAVE
	main.save.remove()
	main.tells_story = false
	root.add_child(main)
	await process_frame
	main.talk.hide()
	main.get_tree().paused = false
	var farm: FarmSim = main.farm
	for i in 4:
		farm.cheat()
	var save := farm.get_save().replace("\nend\n", "\nflag cat_home\nflag met_tobias\nend\n")
	farm.load_save(save, main._map_text("farm"))
	farm.sleep()  # the ripe row is missed now
	main.go_outside()
	main.sim.stand_below("`")
	fast(200)
	await shot(folder, "farm_before")
	main._open_renovations()
	await shot(folder, "menu")
	main.menu.close()

	for project in FarmSim.PROJECT_COUNT:
		main._open_renovation(project)
		var screen: RenovationGame = main.renovation
		screen.set_physics_process(false)
		screen.phase = RenovationGame.PLAY
		for i in 3000:
			var game := screen.game
			var strike := false
			var steer := 0.0
			match project:
				FarmSim.PROJECT_ROOF:
					strike = game.get_cursor() == game.get_target() - 1
				FarmSim.PROJECT_FENCE:
					strike = not game.is_resting() and absi(game.get_cursor() - game.get_target()) <= 20
				FarmSim.PROJECT_BARN:
					if game.get_cursor() >= game.get_target() - 1:
						steer = game.get_side()
				_:
					strike = game.get_cursor() < game.get_target()
			game.step(steer, strike)
			if i > 500 and game.get_cursor() > 20 and not game.is_resting():
				break
		screen.queue_redraw()
		await shot(folder, "game_%d" % project)
		screen.close()
		farm.renovate(project, 3)

	main.enter("farm")
	main.sim.stand_below("`")
	fast(200)
	await shot(folder, "farm_after")
	main.sim.stand_below("c")
	fast(200)
	await shot(folder, "cat")
	quit()
