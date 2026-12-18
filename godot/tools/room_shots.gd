extends SceneTree
## Saves a picture of every hand-made layout of the cellar's wave rooms (kLayouts in core/combat.h), two seconds
## after Ben came down.
## Needs a window.
##
##   godot --path godot --script res://tools/room_shots.gd -- <folder>

const SAVE := "user://room_shots.save"
const LAYOUTS := ["cellar_1", "cellar_2", "cellar_3", "cellar_4", "cellar_5"]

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
