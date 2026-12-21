extends SceneTree
## Pictures of the pond with its duck and the stamina bar, of the skill tree, and of Ben collapsing. Needs a window:
##   Godot --path godot --script res://tools/nature_shots.gd -- <folder>

const SAVE := "user://nature_shots.save"
const SETTINGS := "user://nature_shots.cfg"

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
	main.go_outside()
	main.sim.stand_below("~")
	var tired: String = main.farm.get_save().replace("stamina 100", "stamina 40")
	main.farm.load_save(tired, main._map_text("farm"))
	fast(240)
	await shot(folder, "pond")
	fast(400)
	await shot(folder, "pond_later")

	main.farm.cheat()
	main.farm.load_save(main.farm.get_save().replace("\nxp 0\n", "\nxp 560\n"), main._map_text("farm"))  # five points
	main.farm.learn_skill(WorldSim.SKILL_WARD)
	main.farm.choose_skill_variant(WorldSim.SKILL_WARD, WorldSim.VARIANT_B)
	main.farm.learn_active(WorldSim.ACTIVE_BASH)
	main.farm.learn_active(WorldSim.ACTIVE_SEEDLING)
	main.open_skills()
	main.skill_tree.select(true, WorldSim.ACTIVE_BASH)
	await shot(folder, "skill_tree")
	main.skill_tree.close()

	var spent: String = main.farm.get_save().replace("stamina %d" % main.farm.get_stamina(), "stamina 1")
	main.farm.load_save(spent, main._map_text("farm"))
	main.sim.stand_below("c")
	fast(1)
	Input.action_press("attack")
	fast(2)
	Input.action_release("attack")
	fast(22)
	await shot(folder, "collapse")
	main.save.remove()
	quit()
