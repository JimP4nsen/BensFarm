extends SceneTree
## Saves pictures of the light and the shadows: the farm through the day, the town and the house at night,
## a cellar room and the Rootmother's room. Needs a window.
##
##   godot --path godot --script res://tools/light_shots.gd -- <folder>

const SAVE := "user://light_shots.save"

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
	main.settings.path = "user://light_shots.cfg"
	main.save.path = SAVE
	main.save.remove()
	main.tells_story = false
	root.add_child(main)
	main.sfx.enabled = false
	main.go_outside()
	for hour in [8, 13, 18, 20, 23]:
		_until(hour)
		await wait(30)
		await shot("farm_%02d" % hour)
	main.travel()
	main.sim.stand_below("t")
	await wait(30)
	await shot("town_23")
	main.go_inside()
	await wait(30)
	await shot("house_23")
	main.enter("cellar_1")
	await wait(30)
	await shot("cellar_1")
	main.enter("training", 5)
	await wait(200)
	await shot("training")
	main.enter("rootmother", 5)
	await wait(240)
	await shot("rootmother")
	main.save.remove()
	quit()


## Lets the clock run until this hour.
func _until(hour: int) -> void:
	while main.farm.get_minute() < hour * 60:
		main.farm.step()


func wait(frames: int) -> void:
	for i in frames:
		await physics_frame
	await process_frame


func shot(shot_name: String) -> void:
	await process_frame
	root.get_texture().get_image().save_png("%s/%s.png" % [folder, shot_name])
	print("saved ", shot_name)
