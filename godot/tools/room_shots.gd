extends SceneTree
## Saves a picture of every hand-made room of the cellar's floors (the layouts of kLayouts in core/combat.h and
## the larder) and of the Drowned Mill, two seconds after Ben came down, of the first room of each floor with that
## floor's stone and clutter, of the Mill's floors after eight seconds, and of the pump at the pond.
## Needs a window.
##
##   godot --path godot --script res://tools/room_shots.gd -- <folder>

const SAVE := "user://room_shots.save"
const LAYOUTS := ["cellar_1", "cellar_2", "cellar_3", "cellar_4", "cellar_5", "larder", "mill_1", "mill_2", "mill_3", "mill_4"]

var main: Node
var folder := ""


func _initialize() -> void:
	_run.call_deferred()


func _run() -> void:
	var args := OS.get_cmdline_user_args()
	if args.is_empty():
		printerr("usage: -- <folder>")
		quit(1)
		return
	folder = args[0]
	main = load("res://scenes/main.tscn").instantiate()
	main.settings.path = "user://room_shots.cfg"
	main.save.path = SAVE
	main.save.remove()
	main.tells_story = false
	root.add_child(main)
	main.sfx.enabled = false
	for layout: String in LAYOUTS:
		main.enter(layout, 5)
		await wait(120)
		await shot(layout)
	# A fresh morning with every floor open before each descent, as one run a day closes the well.
	var morning: String = main.farm.get_save()
	morning = RegEx.create_from_string("(?m)^well \\d+$").sub(morning, "well 1")
	morning = RegEx.create_from_string("(?m)^depth \\d+$").sub(morning, "depth 4")
	for depth in 5:
		var problem: String = main.farm.load_save(morning, main._map_text("farm"))
		if problem != "":
			printerr(problem)
		main.descend(depth, 5)
		await wait(120)
		await shot("floor_%d" % (depth + 1))
	var opened := morning.replace("\nend\n", "\nflag mill_open\nflag mill_2\nflag mill_3\nflag irrigation\nend\n")
	for depth in 3:
		main.farm.load_save(opened, main._map_text("farm"))
		main.descend(depth, 5, true)
		for part in 4:
			await wait(120)
			await shot("mill_floor_%d_%d" % [depth + 1, part + 1])
	main.farm.load_save(opened, main._map_text("farm"))
	main.go_outside()
	main.sim.stand_below(MapView.PUMP)
	await wait(120)
	await shot("pump")
	main.save.remove()
	quit()


func wait(frames: int) -> void:
	for i in frames:
		await physics_frame
	await process_frame


func shot(shot_name: String) -> void:
	await process_frame
	root.get_texture().get_image().save_png("%s/%s.png" % [folder, shot_name])
	print("saved ", shot_name)
