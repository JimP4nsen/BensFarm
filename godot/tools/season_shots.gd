extends SceneTree
## Pictures of the seasons' crops, the cart, the full bag, the bell at dusk and a night raid. Needs a window:
##   Godot --path godot --script res://tools/season_shots.gd -- <folder>

const SAVE := "user://season_shots.save"
const SETTINGS := "user://season_shots.cfg"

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
	paused = false
	main.set_physics_process(false)
	var farm: FarmSim = main.farm
	farm.cheat()
	var text := farm.get_save()
	for line in text.split("\n"):  # an empty field, then every seasonal crop half grown and ripe
		if line.begins_with("plot"):
			text = text.replace(line + "\n", "")
	var rows := ""
	var names := ["radish", "peas", "strawberry", "tomato", "cucumber", "corn", "beetroot", "leek", "pumpkin"]
	for i in 8:
		rows += "plot %d 14 %s 1 0\nplot %d 16 %s 5 0\n" % [6 + i, names[i + 1], 6 + i, names[i + 1]]
	rows += "plot 5 14 radish 1 0\nplot 5 16 radish 2 0\n"
	text = text.replace("\nend\n", "\n%sflag skill_point\nflag fixed_fence\nend\n" % rows).replace("\nday 1\n", "\nday 29\n")
	var problem := farm.load_save(text, main._map_text("farm"))
	if problem != "":
		printerr(problem)
	main.enter("farm")
	main.sim.stand_below("N")
	while farm.get_minute() < FarmSim.DUSK + 60:
		farm.step()
	fast(60)
	await shot(folder, "bell")
	main._open_season()
	await shot(folder, "cart")
	main.menu.close()
	main.menu.open(main.trade.bag(main.open_skills), main.trade.bag_title)
	await shot(folder, "bag")
	main.menu.close()
	main.start_raid(2)
	fast(150)
	await shot(folder, "raid")
	fast(120)
	await shot(folder, "raid_later")
	quit()
