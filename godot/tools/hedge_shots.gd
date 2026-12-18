extends SceneTree
## Saves pictures of the fence on the pond side as the story changes it: broken, with the living wood planted,
## grown into a hedge with Lunch shut out, and with the gate Lunch comes through. Needs a window.
##
##   godot --path godot --script res://tools/hedge_shots.gd -- <folder>

const SAVE := "user://hedge_shots.save"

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
	main.settings.path = "user://hedge_shots.cfg"
	main.save.path = SAVE
	main.save.remove()
	main.tells_story = false
	root.add_child(main)
	main.sfx.enabled = false
	var farm: FarmSim = main.farm
	var map := FileAccess.get_file_as_string("res://maps/farm.txt")
	var start := farm.get_save()
	var stages := {"broken": [], "planted": ["wood_planted"], "hedge": ["wood_planted", "fence_grown"],
		"gate": ["wood_planted", "fence_grown", "gate"]}
	for stage: String in stages:
		var flags: Array = ["arrived", "met_lunch"] + stages[stage]
		farm.load_save(start.replace("\nend\n", "\nflag %s\nend\n" % "\nflag ".join(flags)), map)
		main.go_outside()
		main.sim.come_from(main.HEDGE if stage == "hedge" else main.GATE if stage == "gate" else main.BROKEN_FENCE)
		if stage == "gate":
			main._map.lunch_through_gate()
			await wait(70)
			await shot("hedge_gate_lunch")
		await wait(30)
		await shot("hedge_" + stage)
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
