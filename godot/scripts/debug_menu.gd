class_name DebugMenu
extends RefCounted
## The debug menu (debug builds only: pause menu or F8). It jumps to a moment of the story, a floor, a fight or a day by
## editing the text of the save and loading it again, so that whatever waits for a playtest is a few presses away.
##
## Before its first change the player's own game is put aside in a file of its own; the changed one carries the flag
## FLAG until "Back to my own game" brings the other back. A game without the flag is somebody's own, and is put aside
## before the next change.

const FLAG := "debug_game"
const ENDING := ".before_debug"  # beside the save

## Moments of the story, in order: [name, deepest floor of the cellar, flags that stay, flags of this moment only, where].
## Going to one sets the flags of all before it and takes away those that come later, so each can be played again.
## Where: a tile of the farm to stand at, "town" and a tile, "home" (told as when Ben comes home),
## "sleep", or "bowl" (told as when the well has just been repaired).
const BEFORE_THE_WELL := 2  # the first ones: the well is still broken
const STORY := [
	["The saucepan at the well", 0, ["arrived", "footprints", "seen_town"], [], "W"],
	["Repair the well", 0, ["met_lunch", "asked_down", "winch_parts", "met_iwan", "met_grete", "met_marta", "met_tobias",
		"met_aas", "met_quill", "met_wick", "soup_done", "bet_won"], [], "W"],
	["Up comes the bowl", 0, [], [], "bowl"],
	["The first way down", 0, ["well_done"], [], "W"],
	["The first skill point", 0, ["first_descent", "skill_point"], [], "home"],
	["Iwan's pepper oil", 4, ["told_skill_point", "stew_asked", "iwan_one", "iwan_two"], [], "town 2"],
	["The Rootmother's basket", 4, ["oil_known", "beat_rootmother"], [], "home"],
	["Iwan and the supper list", 4, ["told_basket", "supper_list"], ["living_wood"], "town 2"],
	["Wick and the supper list", 4, ["list_iwan"], ["living_wood"], "town 8"],
	["The broken fence", 4, ["list_wick"], ["living_wood"], "-"],
	["The morning of the hedge", 4, ["wood_planted"], [], "sleep"],
	["Cut Lunch a gate", 4, ["fence_grown", "told_hedge"], [], ")"],
	["Tobias hears the Mill", 4, ["gate"], [], "town 5"],
	["The Miller's brass wheel", 4, ["mill_open", "mill_2", "mill_3", "beat_miller"], [], "home"],
	["Tobias and the wheel", 4, ["told_wheel"], ["brass_wheel"], "town 5"],
	["The morning of the pump", 4, ["pump_promised"], [], "sleep"],
]
const SECOND_PAGE := 6  # from here on: after the Rootmother
const STORY_AFTERWARDS := ["irrigation", "told_pump", "oil_cooked"]  # set by the game or by what follows the last one

const FLOORS := 5
const MILL_FLOORS := 3
const PROJECT_KEYS := ["roof", "fence", "barn", "forge"]  # in the save, by FarmSim.PROJECT_*
const LEARNED := 6000  # mastery: enough for both specials

var main: Node  # scenes/main.gd


func open() -> void:
	var lines := [["Close", func() -> void: pass, true]]
	if main.is_peaceful():
		lines.append_array([
			["Story: act one", open_story.bind(0, SECOND_PAGE), true],
			["Story: after the Rootmother", open_story.bind(SECOND_PAGE, STORY.size()), true],
			["Floors of the dungeons", open_floors, true],
			["Fights", open_fights, true],
			["The farm and its days", open_farm, true],
			["Ben and his friends", open_ben, true],
		])
		if has_own_game():
			lines.append(["Back to my own game", restore, true])
	else:
		if main.sim.has_special():
			lines.append(["Fill the special's bar", main.sim.fill_power, true])
		lines.append(["Save the replay", main.save_replay, true])
		if main.sim.get_room() == 0:
			lines.append(["%d enemies" % main.CROWD, main.crowd, true])
			if not main._sleep_after_training:
				lines.append(["Fight the Rootmother", main.enter.bind(main.BOSS), true])
				lines.append(["Fight the Miller", main.enter.bind(main.MILLER), true])
	lines.append(["Show timing", main.toggle_timing, true])
	main.menu.open(lines, "Debug" + ("\nYour own game is put aside" if has_own_game() else ""))


func open_story(from: int, to: int) -> void:
	var lines := [_back()]
	if from == 0:
		lines.append(["The arrival (a new game)", new_game, true])
	for i in range(from, to):
		lines.append([STORY[i][0], go_to.bind(i), true])
	main.menu.open(lines, "Go to a moment of the story")


func open_floors() -> void:
	var lines := [_back()]
	for depth in FLOORS:
		lines.append(["Cellar: %s" % main._floor_name(depth), go_down.bind(depth, false), true])
	for depth in MILL_FLOORS:
		lines.append([main._floor_name(depth, true), go_down.bind(depth, true), true])
	main.menu.open(lines, "Go down, with every floor open")


func open_fights() -> void:
	main.menu.open([_back(),
		["The Rootmother, for practice", main.train.bind(main.BOSS), true],
		["The Miller, for practice", main.train.bind(main.MILLER), true],
		["A raid like on floor 1", raid.bind(0), true],
		["A raid like on floor 2", raid.bind(1), true],
		["A raid like on floor 3", raid.bind(2), true],
		["%d enemies" % main.CROWD, main.crowd, true]], "Fights")


func open_farm() -> void:
	main.menu.open([_back(),
		["Money and ten of everything", give, true],
		["All crops ripe", ripen, true],
		["Evening, 18:00", evening, true],
		["Sleep until a rainy morning", rain, true],
		["Sleep until the next season", next_season, true],
		["Nearly exhausted", tire, true]], "The farm and its days")


func open_ben() -> void:
	var lines := [_back(),
		["One level up", level_up, true],
		["All weapons and their specials", arm, true],
		["Everybody likes Ben one step more", befriend, true],
		["The cat's third day", cat, true]]
	for project in PROJECT_KEYS.size():
		lines.append(["Renovate: %s" % main.PROJECT_NAMES[project], renovate.bind(project), true])
	main.menu.open(lines, "Ben and his friends")


func _back() -> Array:
	return ["Back", open, true]


# --- The player's own game ----------------------------------------------------------------

func has_own_game() -> bool:
	return main.farm.has_flag(FLAG) and FileAccess.file_exists(_own_path())


func _own_path() -> String:
	return main.save.path + ENDING


## Puts the player's own game aside, once. False if that did not work: then nothing may be changed.
func _put_aside() -> bool:
	if main.farm.has_flag(FLAG):
		return true
	var file := FileAccess.open(_own_path(), FileAccess.WRITE)
	if file == null or not file.store_string(main.farm.get_save()):
		main.hud.say("Your game could not be put aside")
		return false
	file.close()
	return true


func restore() -> void:
	var problem: String = main.farm.load_save(FileAccess.get_file_as_string(_own_path()), main._map_text(main.FARM))
	if problem != "":
		push_error("own game: " + problem)
		main.hud.say("Your own game could not be read")
		return
	if main.save.write(main.farm.get_save()):  # else the file stays
		DirAccess.remove_absolute(_own_path())
	main._wake_up()
	main.hud.say("Your own game, day %d" % main.farm.get_day())


# --- Changing the save ---------------------------------------------------------------------

## Loads the game again with other flags and values. values: the first words of a line -> what follows them.
func change(on: Array, off: Array = [], values: Dictionary = {}) -> bool:
	if not _put_aside():
		return false
	var minute: int = main.farm.get_minute()
	var problem: String = main.farm.load_save(edited(main.farm.get_save(), on + [FLAG], off, values), main._map_text(main.FARM))
	if problem != "":
		push_error("debug menu: " + problem)
		return false
	while main.farm.get_minute() < minute and not main.farm.step():
		pass  # a loaded game begins in the morning
	return true


static func edited(text: String, on: Array, off: Array, values: Dictionary) -> String:
	var gone := off.map(func(flag: String) -> String: return "flag " + flag) + on.map(func(flag: String) -> String: return "flag " + flag)
	var lines := []
	for line in text.split("\n", false):
		if line == "end" or line in gone or values.keys().any(func(key: String) -> bool: return line.begins_with(key + " ")):
			continue
		lines.append(line)
	for key: String in values:
		lines.append("%s %s" % [key, values[key]])
	for flag: String in on:
		lines.append("flag " + flag)
	return "\n".join(lines) + "\nend\n"


## The flags of the day: a moment that has been played today can be played again.
func _today() -> Array:
	return Array(main.farm.get_save().split("\n")).filter(func(line: String) -> bool: return line.begins_with("flag today_")) \
			.map(func(line: String) -> String: return line.trim_prefix("flag "))


# --- The story ------------------------------------------------------------------------------

func new_game() -> void:
	if change([]):
		main.start_over()  # which marks the new one with the flag too


## A new game begun from a changed one is no game of the player's own: without the flag it would be put aside in
## place of theirs at the next change.
func mark() -> void:
	main.farm.load_save(edited(main.farm.get_save(), [FLAG], [], {}), main._map_text(main.FARM))


func go_to(moment: int) -> void:
	var on := []
	var off := STORY_AFTERWARDS + _today()
	for i in STORY.size():
		(on if i <= moment else off).append_array(STORY[i][2])
		(on if i == moment else off).append_array(STORY[i][3])
	off = off.filter(func(flag: String) -> bool: return flag not in on)
	var values := {"well": 0 if moment < BEFORE_THE_WELL else 1, "depth": STORY[moment][1],
		"day": maxi(3, main.farm.get_day()), "money": maxi(100, main.farm.get_money())}
	if not change(on, off, values):
		return
	var where: String = STORY[moment][4]
	if where == "sleep":
		main.go_to_sleep()
		return
	if where.begins_with("town"):
		_stand(main.TOWN, where.right(1))
	elif where == "home":
		main.enter(main.FARM)
		main._show()
		main._tell_home()
	elif where == "bowl":
		_stand(main.FARM, main.WELL)
		main.tell("well_repaired")
	else:
		_stand(main.FARM, where)


## Beside something in the farm or the town. The fence and the hedge are too long to have a place below them.
func _stand(area: String, tile: String) -> void:
	main.enter(area)
	if tile in [main.BROKEN_FENCE, main.HEDGE]:
		main.sim.come_from(tile)
	else:
		main.sim.stand_below(tile)
	main._show()


# --- Dungeons and fights --------------------------------------------------------------------

func go_down(depth: int, mill: bool) -> void:
	if change(["first_descent", "mill_open", "mill_2", "mill_3"], [], {"well": 1, "depth": FLOORS - 1}):
		main.descend(depth, -1, mill)


func raid(strength: int) -> void:
	if change(["skill_point"], ["today_raid"], {"depth": strength}):
		_until_dusk()  # before that the bell stays silent
		main.start_raid()


# --- The farm -------------------------------------------------------------------------------

func give() -> void:
	if change([]):
		main.farm.cheat()


func ripen() -> void:
	if change([]):
		main.farm.ripen()
		_stand(main.FARM, main.HOUSE)


func evening() -> void:
	if change([]):
		_until_dusk()
		_stand(main.FARM, main.BELL)


func _until_dusk() -> void:
	while main.farm.get_minute() < FarmSim.DUSK and not main.farm.step():
		pass


func rain() -> void:
	if change([]):
		main.farm.sleep()
		while not main.farm.is_raining():
			main.farm.sleep()
		_morning()


func next_season() -> void:
	if not change([]):
		return
	var season: int = main.farm.get_season()
	while main.farm.get_season() == season:
		main.farm.sleep()
	_morning()


## After nights that went by on their own.
func _morning() -> void:
	main.save.write(main.farm.get_save())
	main._wake_up()
	main.hud.say("Day %d" % main.farm.get_day())
	main._say_season()


func tire() -> void:
	if change([], [], {"stamina": 4}):
		_stand(main.FARM, main.HOUSE)


# --- Ben ------------------------------------------------------------------------------------

func level_up() -> void:
	var progress: Vector2i = main.farm.get_level_progress()
	if change([], [], {"xp": main.farm.get_xp() + progress.y - progress.x}):
		main.hud.say("Level %d" % (main.farm.get_level() + 1))


func arm() -> void:
	var values := {}
	for key in ["scythe", "hammer", "sword", "spear"]:
		values["mastery " + key] = LEARNED
	if change(["hammer", "sword", "spear"], [], values):
		main.hud.say("All four weapons and their specials")


func befriend() -> void:
	if not change([]):
		return
	var values := {}
	for who: String in People.TILES.values():
		values["friend " + who] = [5, 12, 12][main.farm.get_friend_level(who)]
	if change([], [], values):
		main.hud.say("Everybody likes Ben more")


func cat() -> void:
	if change(["met_cat", "cat_strokes_1", "cat_strokes_2", "seen_town"], ["cat_home", "today_cat"]):
		_stand(main.TOWN, MapView.CAT)


func renovate(project: int) -> void:
	if change(["met_tobias"], ["fixed_" + PROJECT_KEYS[project]]):
		main.farm.cheat()
		main.farm.cheat()
		main.enter(main.FARM)
		main._show()
		main._open_renovation(project)
