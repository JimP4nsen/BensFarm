extends SceneTree
## Saves pictures of the town, conversations and the journal, to check the look without playing.
## Needs a window.
##
##   godot --path godot --script res://tools/town_shots.gd -- <folder>

const SAVE := "user://town_shots.save"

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
	main.settings.path = "user://town_shots.cfg"
	main.save.path = SAVE
	main.save.remove()
	root.add_child(main)
	main.sfx.enabled = false
	for i in 40:
		main.talk._physics_process(0.0)
	await shot("arrival")
	_skip()
	await wait(40)
	await shot("house")
	main.go_outside()
	main.sim.stand_below("c")
	await wait(30)
	for facing in ["left", "down", "right", "up"]:
		Input.action_press("move_" + facing)
		await wait(2)
		Input.action_release("move_" + facing)
		main._player.pour()
		await wait(10)
		await shot("pour_" + facing)
	await shot("farm")
	main.travel()
	_skip()
	await wait(120)
	await shot("town")
	for tile: String in People.TILES:
		main.sim.stand_below(tile)
		await wait(30)
		await shot(People.TILES[tile])
		main.tell(People.TILES[tile])
		for i in 20:
			main.talk.complete()
			if main.talk.choices() or not main.talk._speaker in ["", "Ben"]:
				break
			main.talk.go_on()
		await shot(People.TILES[tile] + "_talk")
		_skip()
	main.sim.stand_below("I")
	await wait(30)
	await shot("inn")
	main.open_journal()
	await shot("journal")
	main.menu.close()
	main._open_people()
	await shot("people")
	main.menu.close()
	while main.farm.get_minute() < 21 * 60 + 30:
		main.farm.step()
	await wait(30)
	await shot("night")
	main.save.remove()
	quit()


func _skip() -> void:
	while main.talk.visible:
		main.talk.complete()
		if main.talk.choices():
			main.talk.choices()[-1].pressed.emit()
		else:
			main.talk.go_on()


func wait(steps: int) -> void:
	for i in steps:
		await physics_frame


func shot(picture: String) -> void:
	await process_frame
	await process_frame
	root.get_texture().get_image().save_png("%s/%s.png" % [folder, picture])
