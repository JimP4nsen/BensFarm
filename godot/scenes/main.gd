class_name Main
extends Node2D
## The game loop: feeds the input to the core once per physics step and shows the result.
## All rules live in the C++ core (WorldSim); nothing here decides anything.

const WORLD_SCALE := 2  # two art pixels for every simulation pixel
const HOUSE_CAMERA_ZOOM := 1.5
const HOUSE_CAMERA_OFFSET := Vector2(0, -6)  # raise the camera to leave space for the HUD
const OUTDOOR_BEN_SCALE := 0.85
const FARM := "farm"
const TOWN := "town"
const HOME := "house"
const TRAINING := "training"
const BOSS := "rootmother"  # her room: the last floor of the cellar, and from the training room in debug builds
const MILLER := "miller"  # his arena, the last floor of the Drowned Mill, and from the training room in debug builds
const ARENAS := [BOSS, MILLER]  # the bosses' rooms, which can be fought from the training room
const FIRST_ROOM := "cellar_1"  # its fixtures are drawn into the wall
## Places to use with the interact button, by their letter on the map.
const HOUSE := "C"
const BARN := "B"
const WELL := "W"
const CART := "S"
const ANVIL := "A"
const ROAD := "E"  # and the door, from inside the house
const BOARD := "N"
const LUNCH := "L"
const BROKEN_FENCE := "-"  # where the living wood is planted
const HEDGE := ")"         # what grows there
const GATE := "/"          # cut into the hedge
const STOVE := "K"
const POND := "~"
const BED := "V"
const DOOR := "d"
const WAY_UP := "U"
const RACK := "i"  # in the training room: the other weapon
const BANNER := "n"  # in the training room: another skill to try
const REACH := 24
const BELL := MapView.BELL  # on the farm: calls up a night raid
const RAID := "raid"  # its arena
const RAID_NIGHT := 21 * 60  # it is at least this dark there
const FARM_PLACES := [BELL, WELL, HOUSE, BARN, LUNCH, BROKEN_FENCE, HEDGE, MapView.WORKBENCH, MapView.COOP, MapView.PRESERVING_SHED, ANVIL, MapView.PUMP]
const TOWN_PLACES := [CART, ANVIL, BOARD, "1", "2", "3", "4", "5", "6", "7", "8", MapView.CAT]
const TABLE := "Q"  # in the house: Ben eats there, for stamina
const HOME_PLACES := {BED: "go to bed", "K": "look at the stove", TABLE: "sit at the table", "a": "look at the books"}
const PROJECT_NAMES := ["Roof", "Fence", "Barn", "Forge"]  # by FarmSim.PROJECT_*
const PROJECT_GAINS := ["meals at the stove, a bigger egg basket", "a second field", "two potions a brew", "upgrades at home"]
const MEAL_NAMES := ["omelette", "vegetable stew", "baked apples", "pea soup", "tomatoes and egg", "leek soup", "roast pumpkin"]
const HOME_NODES := {"K": "house_stove", "Q": "house_table", "a": "house_books"}
const MORNING := 6 * 60
const DEAD_STEPS := 70  # until the question what to do next
const ROOT_HINT := "A root cut cold grows back. Let it lash through a brazier, then cut it while it burns"
## By WorldSim.ENEMY_*: what finished Ben, and how to do better. Shown after a defeat.
const CLUES := [
	"A turnip's leap. It crouches first: roll sideways then (<dodge>)",
	"A rolling cask. Roll aside (<dodge>) and let it hit the wall",
	"An onion's seeds. A swing bats them back",
	"A puffball's burst. When it swells, get out or hit it hard",
	"A spud. Its lid stops light swings: go behind it, or hold <attack> for a heavy one",
	"A root. When the red line stops following him, step out of it",
	"The Rootmother's shove. Keep away from her basket",
	"A snag. Only its roots can be cut",
	"The Miller's swat. Keep away from him unless he strains at the chain",
	"The grindstone. Step out of its band before it rolls, or stand behind a frame of the mill",
	"A water snail's jet. Stand on dry floor and pull it out of the water with the rope",
]
## Buttons the game shows in a fight until Ben has used them once (flag knows_<what>), one after the other.
const LESSONS := {
	"roll": "<dodge>: roll out of the way. Nothing can hit him as he dives",
	"heavy": "Hold <attack> a moment, then let go: a heavy attack",
}
const KIND := ["turnip", "cask", "onion", "puffball", "spud", "root in the floor", "the Rootmother", "snag", "the Miller",
	"grindstone", "water snail"]
const KINDS := ["turnips", "casks", "onions", "puffballs", "spuds", "roots in the floor", "Rootmothers", "snags", "Millers",
	"grindstones", "water snails"]
const CROWD := 40
## The music on the way down the well and up again: the farm's fades out, a silence, the cellar's fades in (Music).
const CLIMB_FADE := 1.2
## While the hedge shuts Lunch out, the farm is quiet; the gate brings its music back.
const QUIET_FADE := 1.5
const GATE_SWELL := 4.0
## Spoons, by physics steps between two and how far they are heard (simulation pixels): somebody eats below the
## well, and Lunch taps its spoon on its lid while it sits outside the hedge.
const WELL_CLINKS := Vector2i(6 * 60, 13 * 60)
const LUNCH_CLINKS := Vector2i(3 * 60, 6 * 60)
const CLINK_REACH := 8.0 * MapView.TILE
const CLINK_FAR_DB := -16.0  # at the edge of the reach
const MEASURE_FRAMES := 120
## When his stamina runs out, Ben sinks down where he stands, the screen goes dark, and he wakes at home.
const COLLAPSE_STEPS := 110
const COLLAPSE_FALL := 24  # steps until he lies on the ground
const COLLAPSE_DARK := 30  # steps before the screen starts to go dark

const DUST := Color("cfc3a5")
const SPARK := Color("ffe9a0")
const BLOOD := Color("c8382c")
const ROPE := Color("e0584c")
const SPORES := Color("b9c46a")
const THORNS := Color("8fa65a")
const SPROUT := Color("6fc24a")
const STEEL := Color("c9d2da")
const ROOTS := Color("7a5a2e")
const WARD := Color("9fd4ff")
## What flies off an enemy, by WorldSim.ENEMY_* kind.
const PIECES := [Color("c98abb"), Color("a06a3c"), Color("e8a45c"), Color("cdb7a0"), Color("b98a52"), Color("7a5434"),
	Color("bd8650"), Color("5e4128"), Color("e6dfcb"), Color("a39d90"),
	Color("7fa8a0")]
const EMBERS := Color("ffb547")
const BARK := Color("7a5434")

## The light of the day: [minute, colour], blended in between.
const LIGHT := [[16 * 60, Color.WHITE], [19 * 60, Color(1.0, 0.86, 0.7)], [21 * 60, Color(0.62, 0.62, 0.85)],
	[24 * 60, Color(0.42, 0.46, 0.75)]]
const WORK_COLOURS := {
	FarmSim.WORK_PLANT: Color("8a5a3c"), FarmSim.WORK_WATER: Color("6cc4e8"),
	FarmSim.WORK_FEED: Color("a6d05e"), FarmSim.WORK_HARVEST: Color("f2c45a"),
	FarmSim.WORK_CHOP: Color("b18c52"), FarmSim.WORK_BREAK_ROCK: Color("a5adb0"), FarmSim.WORK_TILL: Color("8a5a3c"),
	FarmSim.WORK_PICK_APPLES: Color("ef7b58"),
}
const WORK_NAMES := {
	FarmSim.WORK_PLANT: "plant", FarmSim.WORK_WATER: "water",
	FarmSim.WORK_FEED: "spread compost", FarmSim.WORK_HARVEST: "harvest",
	FarmSim.WORK_CHOP: "chop tree", FarmSim.WORK_BREAK_ROCK: "break rock", FarmSim.WORK_TILL: "prepare soil",
	FarmSim.WORK_PICK_APPLES: "pick apples",
}
const WORK_SOUNDS := {
	FarmSim.WORK_PLANT: "plant", FarmSim.WORK_WATER: "water",
	FarmSim.WORK_FEED: "feed", FarmSim.WORK_HARVEST: "harvest",
	FarmSim.WORK_CHOP: "thud", FarmSim.WORK_BREAK_ROCK: "clonk", FarmSim.WORK_TILL: "plant",
	FarmSim.WORK_PICK_APPLES: "harvest",
}
const BUILD_NAMES := {
	FarmSim.BUILD_PATH: "stone path", FarmSim.BUILD_FENCE: "wooden fence", FarmSim.BUILD_GATE: "wooden gate",
	FarmSim.BUILD_COOP: "chicken coop",
	FarmSim.BUILD_APPLE_TREE: "apple tree",
	FarmSim.BUILD_PRESERVING_SHED: "preserving shed",
	FarmSim.BUILD_REMOVE: "remove a piece",
}

var sim := WorldSim.new()
var farm := FarmSim.new()
var save := SaveFile.new()
var settings := Settings.new()
var area := ""
var sfx := Sfx.new()
var haptics := Haptics.new()
var hud := Hud.new()
var menu := PauseMenu.new()
var skill_tree := SkillTree.new()
var winch := WinchGame.new()
var renovation := RenovationGame.new()
var debug_menu := DebugMenu.new()
var play_log := PlayLog.new()
var trade := Trade.new(farm, sfx)
var talk := TalkBox.new()
var tells_story := true  ## switched off by tools that only want to see the fight

var _map: MapView
var _player: PlayerView
var _enemies := {}  # id -> EnemyView
var _ground_fx: GroundFx
var _fight_fx: FightFx
var _boss: BossView  # where roots grow: her room, and rooms with snags
var _mill: MillView  # where the Miller is
var _cat: FarmCat  # on the farm, once it has followed him home
var _nature: NatureView  # outdoors: the duck, the water, leaves and butterflies
var _jams := 0  # stones jammed in this fight: the first one is explained
var _lights: Lights
var _shadows: Shadows
var _cold_cuts := 0  # roots cut without fire in this fight: the first ones are explained
var _field: FieldView
var _work := FieldWork.new()
var _in_hand: int = FarmSim.CARROT_SEED  # one of Items.tools
var _food_slot := 0
var _run_food: Array[int] = []
var _daylight := CanvasModulate.new()
var _rain := preload("res://scripts/rain_view.gd").new()
var _curtain := ColorRect.new()  # fades out when an area was entered
var _hurt_edge := TextureRect.new()  # red at the edges of the screen when Ben is hit, fading
var _camera := Camera2D.new()
var _shake := 0.0
var _drive := 0.0          # how busy the music is: rises quickly while Ben moves, falls slowly when he stops
var _overlay := Label.new()
var _frames: Array[float] = []
## Actions pressed while a menu was open or an area changed: they count again once released.
var _muted := {}
var _building := 0
var _build_held := false
var _after_talk := Callable()
var _training_weapon := WorldSim.WEAPON_SCYTHE  # what Ben took along, unless he changed it at the rack
var _training_second := false  # its second special is the one a full bar makes there
var _training_skill := WorldSim.SKILL_NONE      # what he has learned, unless he tries another at the banner
var _training_slots := PackedInt32Array()       # the same for R2, L1, L2: ACTIVE_*
var _training_variants := PackedInt32Array()    # VARIANT_* of the rope's skill, then of each ACTIVE_* from 1
var _practice := 0         # 1 + ENEMY_*: training against the kind that finished him, 0: the usual waves
var _sleep_after_training := false  # he practises after a defeat: leaving the training room ends the day
var _defeat := []          # lines of what happened, shown while he lies there
var _clink_in := 0         # physics steps to the next spoon on the farm
var _collapse := 0         # physics steps since Ben collapsed from exhaustion; 0 while he is on his feet
var _before_talk := ""     # the save from before the conversation that runs now: it is told again after loading
var _before_run := ""      # the save from before he went down or rang the bell, until what he brings back is settled
var _told_tired := false   # today: the warning that his stamina runs low


func _ready() -> void:
	settings.load_file()
	_apply_settings()
	debug_menu.main = self
	add_child(sfx)
	add_child(_camera)
	_camera.make_current()
	var layer := CanvasLayer.new()
	add_child(layer)
	add_child(_daylight)
	layer.add_child(_rain)
	_rain.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_rain.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_rain.hide()
	_curtain.color = Color("120d16")
	_curtain.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_curtain.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	layer.add_child(_curtain)
	_hurt_edge.texture = _edge_texture()
	_hurt_edge.stretch_mode = TextureRect.STRETCH_SCALE
	_hurt_edge.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_hurt_edge.set_anchors_and_offsets_preset(Control.PRESET_FULL_RECT)
	_hurt_edge.modulate.a = 0.0
	layer.add_child(_hurt_edge)
	layer.add_child(hud)
	layer.add_child(winch)
	layer.add_child(renovation)
	layer.add_child(talk)
	layer.add_child(menu)
	layer.add_child(skill_tree)
	skill_tree.farm = farm
	skill_tree.chosen.connect(_open_skill_page)
	skill_tree.closed.connect(_mute_held)
	trade.open_menu = func(lines: Array, title: Variant) -> void: menu.open(lines, title, 440)
	trade.open_tree = open_skills
	hud.farm = farm
	talk.farm = farm
	talk.sfx = sfx
	talk.finished.connect(_end_talk)
	for problem in farm.load_story(FileAccess.get_file_as_string("res://story/act1.story")):
		push_error("act1.story: " + problem)
	menu.closed.connect(_mute_held)
	winch.sfx = sfx
	winch.haptics = haptics
	winch.closed.connect(_mute_held)
	winch.visibility_changed.connect(func() -> void: hud.visible = not winch.visible)
	talk.visibility_changed.connect(func() -> void: hud.visible = not talk.visible)
	winch.finished.connect(_repair_well)
	renovation.sfx = sfx
	renovation.haptics = haptics
	renovation.closed.connect(_mute_held)
	renovation.visibility_changed.connect(func() -> void: hud.visible = not renovation.visible)
	renovation.finished.connect(_renovate)
	_work.worked.connect(_show_work)
	_work.refused.connect(_refuse_work)
	_overlay.position = Vector2(8, 60)
	_overlay.scale = Vector2.ONE * WORLD_SCALE
	_overlay.add_theme_font_override("font", Hud.FONT)
	_overlay.add_theme_font_size_override("font_size", Hud.FONT_SIZE)
	_overlay.add_theme_color_override("font_shadow_color", Color.BLACK)
	_overlay.hide()
	layer.add_child(_overlay)
	if not save.read(farm, _map_text(FARM)):
		farm.start(_map_text(FARM))
	play_log.write(farm, "the game starts")
	var minute := farm.get_minute()
	_wake_up()
	if minute > MORNING:  # closed in the middle of the day
		hud.say("Day %d, %d:%02d" % [farm.get_day(), minute / 60, minute % 60])
	if OS.get_name() == "Android":
		# Draw the hit-flash shader once behind the map during startup. Compiling it when the
		# first enemy appears stalls the opening wave on the Retroid.
		var first := EnemyView.new(WorldSim.ENEMY_TURNIP)
		first.scale = Vector2.ONE * 0.05
		_camera.add_child(first)
		RenderingServer.frame_post_draw.connect(first.queue_free, CONNECT_ONE_SHOT)


# --- Areas ----------------------------------------------------------------------

static func _map_text(map_name: String) -> String:
	return FileAccess.get_file_as_string("res://maps/%s.txt" % map_name)


## Beside the bed, in the morning.
func _wake_up() -> void:
	_told_tired = false
	enter(HOME)
	sim.stand_below(BED)
	_show()
	tell("morning", _tell_home)  # after a defeat: what he learned before he fell


## What he brought home from the cellar: her basket's spoils, the first skill point; and in the morning after he
## collapsed, who carried him home.
func _tell_home() -> void:
	tell("basket", tell.bind("wheel", tell.bind("skill_point", tell.bind("collapsed"))))


## Along the road, from the farm to the town or back.
func travel() -> void:
	enter(TOWN if area == FARM else FARM)
	sim.come_from(ROAD)
	_show()
	if area == TOWN:
		hud.say("Hollowmere")
		_curtain.color.a = 0.0  # the game stands still during the story, and it is about what can be seen
		tell("town")


func go_inside() -> void:
	enter(HOME)
	sim.come_from(ROAD)
	_show()
	sfx.play("door")


func go_outside() -> void:
	enter(FARM)
	sim.stand_below(HOUSE)
	_show()
	sfx.play("door")


func is_outside() -> bool:
	return area == FARM or area == TOWN


## The clock runs, and nobody fights.
func is_peaceful() -> bool:
	return is_outside() or area == HOME


## Loads the farm, the town or the training room and starts it from the beginning. game_seed < 0 picks a random one.
func enter(map_name: String, game_seed := -1) -> void:
	if game_seed < 0:
		game_seed = randi()
	_before_run = ""
	var text := _map_text(map_name)
	if map_name == FARM:
		text = farm.shape_map(text)  # the hedge and its gate
	if map_name == TOWN and farm.has_flag("cat_home"):
		text = text.replace(MapView.CAT, ".")  # it lives on the farm now
	if map_name != TRAINING and map_name not in ARENAS:
		_own_gear()
		_practice = 0
	var problem := sim.load_map(text, game_seed)
	if map_name == TRAINING or map_name in ARENAS:
		# Her fight from training takes a full flask along if Ben has pepper oil; it costs him none.
		problem = sim.load_training(text, game_seed, farm.get_weapon(), _training_weapon, _training_skill,
				_practice if map_name == TRAINING else 0,
				3 if map_name == BOSS and farm.get_count(FarmSim.OIL) > 0 else 0, _training_slots, _training_variants, true,
				_training_second, farm.has_ember())
	_build(map_name, problem)


## Down the well, into the first room of a floor of the cellar. Depth 0 is the first floor.
func descend(depth := 0, game_seed := -1, mill := false) -> void:
	var map_name := farm.get_first_map(depth, mill)
	var before := farm.get_save()
	var problem := farm.begin_run(sim, _map_text(map_name), randi() if game_seed < 0 else game_seed, depth, mill)
	if problem == "":
		_before_run = before
		play_log.write(farm, "goes down: %s" % _floor_name(depth, mill))
	_build(map_name, problem)
	_pack_food()
	hud.say(_floor_name(depth, mill))
	Music.play(_song_here(), area, CLIMB_FADE)


func _pack_food() -> void:
	_run_food.assign([WorldSim.FOOD_CARROT, WorldSim.FOOD_PEPPER])
	if farm.has_flag("oil_known") or sim.get_food(WorldSim.FOOD_OIL) > 0:
		_run_food.append(WorldSim.FOOD_OIL)
	if sim.get_food(WorldSim.FOOD_HEALTH_POTION) > 0:
		_run_food.append(WorldSim.FOOD_HEALTH_POTION)
	_food_slot = 0


## Ben rings the bell by the field, and what sleeps under it comes up. Once a day, from dusk on.
func start_raid(game_seed := -1) -> void:
	_own_skills()
	var before := farm.get_save()
	var problem := farm.begin_raid(sim, _map_text(RAID), randi() if game_seed < 0 else game_seed)
	if problem == "":
		_before_run = before
		play_log.write(farm, "rings the bell")
	_build(RAID, problem)
	_pack_food()
	sfx.play("clonk", 0.0)
	hud.say("They are coming for the field")
	Music.play(_song_here(), area, CLIMB_FADE)


func _end_raid(won: bool) -> int:
	var level := farm.get_level()
	var knew := _specials()
	var coins := farm.end_raid(sim, won)
	_before_run = ""
	play_log.write(farm, "the raid is %s" % ("won" if won else "lost"))
	if won:
		enter(FARM)
		sim.stand_below(BELL)
		_show()
		sfx.play("coin")
		hud.say("The field is safe   +%d coins" % coins)
	_say_level(level)
	_say_special(knew)
	return coins


func _offer_bell() -> Array:
	if not farm.knows_raids():
		return ["An old field bell. Not before Ben has fought in the cellar"]
	if farm.can_raid():
		return ["ring the bell", func() -> void: menu.open([
			["Ring it, and defend the field", start_raid, true],
			["Leave it be", func() -> void: pass, true]],
			"Something under the field answers this bell.\nA win brings coins and what they drop.\nThe crops are never at stake", 230)]
	if farm.has_flag("today_raid"):
		return ["The bell has done its work for today"]
	return ["The bell is for the evening, from 18:00"]


func _floor_name(depth: int, mill := false) -> String:
	if mill:
		return "The Miller's floor" if WorldSim.get_room_map(depth, 1, true) == MILLER else "The Drowned Mill, floor %d" % (depth + 1)
	return "The Rootmother's floor" if WorldSim.get_room_map(depth, 1) == BOSS else "Floor %d" % (depth + 1)


## Asks which floor, as soon as there is more than one.
func _choose_level() -> void:
	if farm.get_depth() == 0 and not farm.is_mill_open():
		descend()
		return
	var lines := []
	if farm.is_mill_open():
		for depth in range(farm.get_mill_depth(), -1, -1):
			lines.append([_floor_name(depth, true), descend.bind(depth, -1, true), true])
	for depth in range(farm.get_depth(), -1, -1):
		lines.append([_floor_name(depth), descend.bind(depth), true])
	lines.append(["Not now", func() -> void: pass, true])
	menu.open(lines, "Each floor holds something new,\nand there is more ore deeper down")


func next_room() -> void:
	var map_name := sim.get_next_map()
	var before := sim.get_depth()
	_build(map_name, farm.next_room(sim, _map_text(map_name), randi()))
	sfx.play("door")
	if sim.get_depth() != before:
		hud.say(_floor_name(sim.get_depth(), sim.is_mill()))


## Up the rope with everything he found.
func climb_up() -> void:
	var mill := sim.is_mill()
	var before := farm.get_mill_depth() if mill else farm.get_depth()
	var level := farm.get_level()
	var knew := _specials()
	farm.end_run(sim, false)
	play_log.write(farm, "comes home")
	enter(FARM)
	Music.play(_song_here(), area, CLIMB_FADE)
	var now := farm.get_mill_depth() if mill else farm.get_depth()
	hud.say("%s is open now" % _floor_name(now, mill) if now > before else "Home again")
	_say_level(level)
	_say_special(knew)
	_tell_home()


## After a run: a level of experience gained is a skill point.
func _say_level(before: int) -> void:
	if farm.get_level() > before:
		hud.say_after("Level %d! A skill point: open the bag (%s)" % [farm.get_level() + 1, _controls().label("inventory")])
		sfx.play("upgrade", 0.0)


## After a run: the weapon he fought with has taught him its special attack. The bag says how to make it.
func _say_special(knew: int) -> void:
	var weapon := farm.get_held_weapon()
	if _specials() > knew:
		hud.say_after("The %s's %s! See the bag (%s)" % [Trade.WEAPONS[weapon].to_lower(),
				Trade.special_of(weapon, _specials() == 2)[0], _controls().label("inventory")])
		sfx.play("upgrade", 0.0)


## How many specials of the held weapon he knows.
func _specials() -> int:
	var weapon := farm.get_held_weapon()
	return int(farm.knows_special(weapon)) + int(farm.knows_second(weapon))


## The training room against the kind that finished him, before the day ends. What he kept is settled.
func practise(kind: int) -> void:
	_own_gear()
	_practice = kind + 1
	_sleep_after_training = true
	enter(TRAINING)
	hud.say("Practice: %s" % KINDS[kind])


func leave_training() -> void:
	if _sleep_after_training:
		_sleep_after_training = false
		go_to_sleep()
	else:
		enter(FARM)


func go_to_sleep() -> void:
	farm.sleep()
	play_log.state(farm)
	var saved := save.write(farm.get_save())  # before the morning's story, which is told again after loading
	sfx.play("morning", 0.0)
	hud.say("Day %d" % farm.get_day() if saved else "The game could not be saved!")
	_say_season()
	_wake_up()


## On the first morning of a season.
func _say_season() -> void:
	if farm.get_day() > 1 and (farm.get_day() - 1) % FarmSim.SEASON_DAYS == 0:
		hud.say_after("%s begins. Grete has new seeds" % Items.SEASONS[farm.get_season()])


func start_over() -> void:
	var changed := farm.has_flag(DebugMenu.FLAG)
	farm.start(_map_text(FARM))
	if changed:
		debug_menu.mark()
	save.write(farm.get_save())
	_wake_up()


# --- Story ----------------------------------------------------------------------

## Tells a node of the story, if it has something to say now. `after` runs in any case.
func tell(node: String, after := Callable()) -> void:
	if _before_talk == "":
		_before_talk = farm.get_save()
	if not tells_story or not farm.talk(node):
		_before_talk = ""
		_show_story()
		if after.is_valid():
			after.call()
		return
	_after_talk = after
	talk.open()


func _end_talk(events: PackedStringArray) -> void:
	_before_talk = ""
	_mute_held()
	_show_story()
	for event in events:
		if event == "shop":
			_open_cart()
		elif event == "anvil":
			_open_anvil()
		elif event == "skills":
			open_skills()
		elif event == "gate":
			_cut_gate()
		elif event == "cat_follows":
			_map.hide_cat()
		elif event.begins_with("present_"):
			var who := event.trim_prefix("present_")
			menu.open(People.presents(farm, who, _give.bind(who)), "A present for %s" % People.name_of(who))
		else:
			push_error("act1.story: unknown event " + event)
	var after := _after_talk
	_after_talk = Callable()
	if after.is_valid():
		after.call()


func _give(item: int, who: String) -> void:
	var loved := item == farm.get_loved_present(who)
	if farm.give_present(who, item):
		sfx.play("pickup")
		tell(("present_loved_" if loved else "present_") + who)


## The hedge is cut: the farm with the gate, and Lunch comes in through it.
func _cut_gate() -> void:
	enter(FARM)
	sim.come_from(GATE)
	_show()
	_map.lunch_through_gate(func() -> void: sfx.play("spoon"))
	sfx.play("gate", 0.0)
	Music.set_level(1.0, GATE_SWELL)  # the farm's music comes back, and lively
	_drive = maxf(_drive, 0.7)


## The hedge has grown over night and the gate is not cut yet.
func _lunch_shut_out() -> bool:
	return farm.has_flag("fence_grown") and not farm.has_flag("gate")


## What the story changes on the map.
func _show_story() -> void:
	_map.show_lunch(farm.has_flag("met_lunch"))
	_map.show_hedge(farm.has_flag("wood_planted"))
	_map.shut_out_lunch(_lunch_shut_out())
	if _ground_fx:
		_ground_fx.trails = _footprints()
	for tile: String in People.TILES:
		_map.show_mark(tile, farm.get_news(People.TILES[tile]))


func _open_cart() -> void:
	menu.open(trade.cart(_open_orchard, _open_season), trade.cart_title, 230)


func _open_season() -> void:
	menu.open(trade.season(_open_cart, _open_other_seasons), trade.cart_title, 230)


func _open_other_seasons() -> void:
	menu.open(trade.other_seasons(_open_season), trade.cart_title, 230)


func _open_orchard() -> void:
	menu.open(trade.orchard(_open_cart), trade.cart_title, 230)


func _open_anvil(at_home := false) -> void:
	menu.open(trade.anvil(at_home), trade.anvil_title.bind(at_home), 230)


func open_skills() -> void:
	play_log.once(farm, "the skill tree")
	skill_tree.open()


## A skill chosen in the tree: its page, to learn it, put it on a button or choose its rank 2.
func _open_skill_page(move: bool, id: int) -> void:
	skill_tree.leave()
	menu.open(trade.move_page(id) if move else trade.skill_page(id), trade.page_title.bind(move, id), 440)


## The thief's way on the second morning, until Ben has found it: from the stove out of the door, and from the
## house to the well.
func _footprints() -> Array:
	if not farm.has_flag("footprints") or farm.has_flag("met_lunch"):
		return []
	if area == FARM:
		return [[_at(HOUSE, Vector2(0.5, 1.3)), _at(WELL, Vector2(0.5, 1.4))]]
	if area == HOME:
		return [[_at(STOVE, Vector2(0.5, 1.3)), _at(ROAD, Vector2(1.0, 0.3))]]
	return []


## A point of the first tile with this letter, `inside` counted in tiles from its top left corner.
func _at(tile: String, inside: Vector2) -> Vector2:
	return (Vector2(sim.find_tile(tile)) + inside) * MapView.TILE


## Shows the map that was just loaded into the core.
func _build(map_name: String, problem: String) -> void:
	if problem != "":
		push_error("%s: %s" % [map_name, problem])
		return
	area = map_name
	_building = 0
	_build_held = false
	_defeat = []
	hud.note = []
	_curtain.color.a = 1.0
	if _map:
		remove_child(_map)
		_map.queue_free()
	_enemies.clear()
	_map = MapView.new()
	_map.season = farm.get_season()
	_map.wet_outdoors = is_outside() and farm.is_raining()
	# A shuffled room keeps the visuals of the floor it was assigned to.
	var cellar_depth := 4 if map_name == BOSS else sim.get_depth()  # her floor's stone, from the training room too
	if sim.is_mill():
		cellar_depth = 0 if map_name == MILLER else 1  # damp slate; his room keeps the stone it was drawn for
	_map.open_air = is_outside() or map_name == RAID
	_map.build(sim, map_name == FIRST_ROOM, cellar_depth, farm if map_name == FARM else null)
	_map.show_renovations()
	_map.scale = Vector2.ONE * WORLD_SCALE
	add_child(_map)
	_map.show_well(farm.has_well())
	_show_story()
	_player = PlayerView.new(map_name != FARM)
	if is_outside() or map_name == RAID:
		_player.scale *= OUTDOOR_BEN_SCALE
	_map.things.add_child(_player)
	_ground_fx = GroundFx.new()
	_ground_fx.sim = sim
	_ground_fx.player_scale = _player.scale.x
	_map.add_child(_ground_fx)
	_map.move_child(_ground_fx, _map.things.get_index())  # over the scenery, under everybody
	_ground_fx.trails = _footprints()
	_field = null
	if map_name == FARM:
		_field = FieldView.new(_map.things)
		_map.add_child(_field)
		_map.move_child(_field, 0)
		_field.show_plots(farm.get_plots())
	elif map_name == RAID:
		_field = FieldView.new(_map.things)
		_map.add_child(_field)
		_map.move_child(_field, 0)
		_field.show_plots(_raid_plots())
	_cat = null
	if map_name == FARM and farm.has_flag("cat_home"):
		_cat = FarmCat.new()
		_map.things.add_child(_cat)
		_cat.go(_cat_spot(), true)
	_boss = null
	_cold_cuts = 0
	if _has_roots():
		_boss = BossView.new()
		_boss.sim = sim
		_boss.locked.connect(func(_at: Vector2) -> void: sfx.play("lock", 0.0))
		_map.add_child(_boss)
		_map.move_child(_boss, _map.things.get_index())
	_mill = null
	_jams = 0
	if sim.get_miller().y > 0 or ["<", ">"].any(func(race: String) -> bool: return sim.find_tile(race).x >= 0):
		_mill = MillView.new()
		_mill.sim = sim
		_map.add_child(_mill)
		_map.move_child(_mill, _map.things.get_index())
		_mill.build(_map.things)
	_nature = null
	if is_outside():
		_nature = NatureView.new()
		_nature.build(sim, _map.props, farm)
		_map.add_child(_nature)
		_map.move_child(_nature, _map.things.get_index())  # over the ground, under everybody
	_lights = Lights.new()
	_lights.build(sim, _map.props)
	_map.add_child(_lights)
	_shadows = Shadows.new()
	_shadows.things = _map.things
	_shadows.lights = _lights
	_shadows.floor_clip = _map.house_floor
	_map.add_child(_shadows)
	_map.move_child(_shadows, _map.things.get_index())  # over the ground, under everybody
	_fight_fx = FightFx.new()
	_fight_fx.sim = sim
	_map.add_child(_fight_fx)
	hud.sim = sim
	hud.fighting = not is_peaceful()
	hud.shows_can = map_name == FARM

	var size := sim.get_map_size() * MapView.TILE * WORLD_SCALE
	_camera.limit_left = 0
	_camera.limit_top = 0
	_camera.limit_right = size.x
	_camera.limit_bottom = size.y
	_camera.zoom = Vector2.ONE * (HOUSE_CAMERA_ZOOM if map_name == HOME else 1.0)
	_shake = 0.0
	_hurt_edge.modulate.a = 0.0
	_mute_held()
	_show()
	if map_name == TRAINING:
		hud.say("Get ready")
	elif map_name == BOSS:
		hud.say("The Rootmother")
	elif map_name == MILLER:
		hud.say("The Miller")


## The crops that stand in the raid's arena, by its letters; only to look at.
func _raid_plots() -> PackedInt32Array:
	var plots := PackedInt32Array()
	for y in sim.get_map_size().y:
		for x in sim.get_map_size().x:
			var crop := "clp".find(sim.get_tile(x, y))
			if crop >= 0:
				plots.append_array([x, y, crop, 3, 0])
	return plots


## Where the cat wants to be: beside a crop that was left ripe overnight, else by the door.
func _cat_spot() -> Vector3:
	var plot := farm.get_missed_crop()
	if plot.x >= 0:
		var at := (Vector2(plot) + Vector2(0.95, 1.0)) * MapView.TILE
		return Vector3(at.x, at.y + 1.0, 1.0)  # z: it paws at it
	var door := _at(HOUSE, Vector2(2.5, 1.6))
	return Vector3(door.x, door.y, 0.0)


## Roots in this map: hers, or a snag's. BossView draws them.
func _has_roots() -> bool:
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		if int(enemies[i + 1]) in [WorldSim.ENEMY_ROOT, WorldSim.ENEMY_SNAG]:
			return true
	return false


## A boss's room, fought from the training room: no run, nothing to lose.
func _training_boss() -> bool:
	return area in ARENAS and sim.get_room() == 0


# --- The loop ---------------------------------------------------------------------

func _physics_process(_delta: float) -> void:
	# Release muted buttons even when the prompt that used them has disappeared.
	for action in _muted.keys():
		if not Input.is_action_pressed(action):
			_muted.erase(action)
	if _collapse > 0:
		_fall_over()
		return
	var controls := _controls()
	var buttons := 0
	var attack := _pressed("attack")
	var aim := Input.get_vector("aim_left", "aim_right", "aim_up", "aim_down")
	var pointer := _map.get_local_mouse_position() if controls.mouse_aims else Vector2.INF
	if area == FARM:
		# A firmer push selects a plot, so a resting stick cannot override Ben's facing.
		var field_aim := aim if aim.length_squared() >= 0.04 else Vector2.ZERO
		var field_pointer := pointer if field_aim.is_zero_approx() else Vector2.INF
		if _building:
			_advance_build(attack, field_aim, field_pointer)
			attack = false
		else:
			_work.advance(farm, sim, _in_hand, attack, field_aim, field_pointer)
			_field.show_target(_work.target, _work.available)
			attack = attack and not _work.busy
	if attack and area not in [TOWN, HOME]:  # not among people
		buttons |= WorldSim.BUTTON_ATTACK
	if _pressed("dodge"):
		buttons |= WorldSim.BUTTON_DODGE
	if _pressed("skill_1") and area not in [TOWN, HOME]:
		buttons |= WorldSim.BUTTON_HITCH
	if _pressed("skill_2") and area not in [TOWN, HOME]:
		buttons |= WorldSim.BUTTON_ACTIVE
	if _pressed("skill_3") and area not in [TOWN, HOME]:
		buttons |= WorldSim.BUTTON_L1
	if _pressed("skill_4") and area not in [TOWN, HOME]:
		buttons |= WorldSim.BUTTON_L2
	if _pressed("potion"):
		if sim.get_room() > 0 and not _run_food.is_empty():
			buttons |= Items.FOOD_BUTTONS[_run_food[_food_slot]]
		elif _training_boss():
			buttons |= WorldSim.BUTTON_OIL_BLADE
	if aim.is_zero_approx() and pointer.is_finite():
		aim = (pointer - sim.get_player_position()).normalized()
	sim.step(Input.get_vector("move_left", "move_right", "move_up", "move_down"), aim, buttons)
	_react()
	_direct_music()
	_clink()
	_fight_fx.advance()
	if _nature:
		_nature.advance(sim.get_player_position())
	if _boss:
		_boss.advance()
	if _mill:
		_mill.advance()
	_curtain.color.a = maxf(0.0, _curtain.color.a - 0.05)
	_show()
	_show_slots(controls)
	hud.advance()
	if is_peaceful() and farm.step():
		go_to_sleep()
		hud.say("Asleep on the spot. Day %d" % farm.get_day())
		_say_season()
		return
	if is_outside() and sim.get_tile_below() == ROAD:
		travel()
		return
	if area == HOME and sim.get_tile_below() == ROAD:
		go_outside()
		return
	_offer(controls)


func _pressed(action: String) -> bool:
	if not Input.is_action_pressed(action):
		_muted.erase(action)
		return false
	return not _muted.has(action)


## Confirming in a menu must not also swing the scythe.
func _mute_held() -> void:
	for action in ["attack", "dodge", "skill_1", "skill_2", "skill_3", "skill_4", "interact", "potion"]:
		if Input.is_action_pressed(action):
			_muted[action] = true


func _show() -> void:
	_player.show_state(sim)
	var seen := {}
	var enemies := sim.get_enemies()
	for i in range(0, enemies.size(), WorldSim.ENEMY_STRIDE):
		var id := int(enemies[i])
		if int(enemies[i + 1]) in [WorldSim.ENEMY_ROOT, WorldSim.ENEMY_SNAG, WorldSim.ENEMY_MILLER, WorldSim.ENEMY_STONE]:
			continue  # drawn by BossView and MillView
		seen[id] = true
		if not _enemies.has(id):
			_enemies[id] = EnemyView.new(int(enemies[i + 1]))
			_map.things.add_child(_enemies[id])
		_enemies[id].show_state(Vector2(enemies[i + 2], enemies[i + 3]), int(enemies[i + 4]),
				Vector2(enemies[i + 5], enemies[i + 6]), enemies[i + 7], enemies[i + 8])
	for id in _enemies.keys():
		if not seen.has(id):
			_enemies[id].queue_free()
			_enemies.erase(id)
	_ground_fx.queue_redraw()
	_map.show_people(sim.get_player_position(), enemies)
	if _cat:
		_cat.go(_cat_spot())
		_cat.advance(sim.get_player_position())
	_show_light()
	_ground_fx.wet = lerpf(0.6, 0.25, clampf((farm.get_minute() - 6 * 60) / (12.0 * 60), 0.0, 1.0))
	_shake = maxf(0.0, _shake * 0.86 - 0.05)
	_hurt_edge.modulate.a = maxf(0.0, _hurt_edge.modulate.a - 0.03)
	var camera_target := _map.house_frame.get_center() + HOUSE_CAMERA_OFFSET if area == HOME else _player.position
	_camera.position = camera_target * WORLD_SCALE
	_camera.offset = Vector2(randf_range(-1, 1), randf_range(-1, 1)) * _shake if settings.shake else Vector2.ZERO


## The day's colour over everything, and the lights and shadows.
func _show_light() -> void:
	var minute := maxi(farm.get_minute(), RAID_NIGHT) if area == RAID else farm.get_minute()
	var day := _light(minute)
	var rain_outside := is_outside() and farm.is_raining()
	_rain.advance(rain_outside)
	if rain_outside:
		day *= Color("c2d0e0")
	var cellar := not is_peaceful()
	var dark := 1.0 if cellar and area != RAID else Lights.darkness(day)
	_lights.visible = settings.lights
	_shadows.visible = settings.lights
	var clouded := is_outside() and not rain_outside and settings.lights
	_map.set_clouds(1.0 - Lights.darkness(day) if clouded else 0.0)
	if not settings.lights:
		_daylight.color = day if is_outside() or area == RAID else Color.WHITE
		return
	if is_outside() or area == RAID:
		_daylight.color = day
	elif area == HOME:
		_daylight.color = Color.WHITE.lerp(Lights.HOUSE_AT_NIGHT, dark)
	else:
		_daylight.color = Lights.CELLAR
	_lights.advance(sim, minute, dark, is_outside() or area == RAID, _player, cellar)
	_shadows.advance()


static func _light(minute: int) -> Color:
	for i in range(1, LIGHT.size()):
		if minute < LIGHT[i][0]:
			var before: Array = LIGHT[i - 1]
			return before[1].lerp(LIGHT[i][1], clampf(inverse_lerp(before[0], LIGHT[i][0], minute), 0.0, 1.0))
	return LIGHT[-1][1]


func _show_slots(controls: Node) -> void:
	hud.slots = []
	if is_peaceful():
		var goals := farm.get_goals()
		hud.goal = _controls().fill(goals[0]) if goals else trade.goal()
		hud.goal_more = trade.affordable() if goals else ""
	if area == FARM:
		var tools := Items.tools(farm, _in_hand)
		hud.slot = tools.find(_in_hand)
		hud.slot_hint = "%s: choose" % controls.label("tools")
		if _building:
			hud.slot_hint = "%s: %s     %d wood / %d stone" % [
				controls.label("attack"), BUILD_NAMES[_building], farm.get_count(FarmSim.WOOD), farm.get_count(FarmSim.STONE)]
		elif _work.available:
			var work := farm.work_at(_work.target.x, _work.target.y, _in_hand)
			if work != FarmSim.WORK_NONE:
				hud.slot_hint = "%s: %s" % [controls.label("attack"), WORK_NAMES[work]]
		elif _work.dry:
			hud.slot_hint = "The can is empty. There is water in the pond"
		for item in tools:
			hud.slots.append([item, farm.get_count(item)])
	elif sim.get_room() > 0 and not _run_food.is_empty():
		hud.slot = _food_slot
		var use := "eat"
		match _run_food[_food_slot]:
			WorldSim.FOOD_OIL:
				use = "oil the blade"
			WorldSim.FOOD_HEALTH_POTION:
				use = "drink health potion"
		hud.slot_hint = "%s: %s" % [controls.label("potion"), use]
		for kind in _run_food:
			hud.slots.append([Items.FOOD[kind], sim.get_food(kind)])


func _choose(by: int) -> void:
	if is_peaceful():
		var tools := Items.tools(farm, _in_hand)
		_in_hand = tools[posmod(tools.find(_in_hand) + by, tools.size())]
	elif sim.get_room() > 0 and not _run_food.is_empty():
		_food_slot = posmod(_food_slot + by, _run_food.size())


func _open_workbench() -> void:
	var lines := []
	for piece: int in BUILD_NAMES:
		var cost := farm.get_build_cost(piece)
		var label: String = BUILD_NAMES[piece].capitalize()
		if cost:
			var material: String = Items.NAMES[farm.get_build_material(piece)].to_lower()
			label += "   %d %s" % [cost, material]
		if piece == FarmSim.BUILD_COOP:
			label += "   (two hens)"
		lines.append([label, _choose_build.bind(piece), true])
	lines.append(["Renovate the farm", _open_renovations, true])
	lines.append(["Put tools away", _choose_build.bind(0), true])
	menu.open(lines, "Workbench\n%d wood     %d stone" % [farm.get_count(FarmSim.WOOD), farm.get_count(FarmSim.STONE)])


## The four projects: Ben does one himself with material and a mini-game, or Tobias does it for coins.
func _open_renovations() -> void:
	var lines := []
	for project in FarmSim.PROJECT_COUNT:
		var name: String = PROJECT_NAMES[project]
		if farm.is_renovated(project):
			lines.append(["%s   Complete" % name, func() -> void: pass, false,
					func() -> bool: return false, RenovationGame.SCENES[project]])
			continue
		var cost := farm.get_project_cost(project)
		var parts := PackedStringArray()
		if cost.x:
			parts.append("%d wood" % cost.x)
		if cost.y:
			parts.append("%d stone" % cost.y)
		lines.append(["%s   %s   (%s)" % [name, ", ".join(parts), PROJECT_GAINS[project]], _open_renovation.bind(project), true,
				farm.can_renovate.bind(project), RenovationGame.SCENES[project]])
		if farm.has_flag("met_tobias"):
			lines.append(["%s: Tobias does it   %d coins" % [name, cost.z], _hire.bind(project), true, farm.can_hire.bind(project)])
	lines.append(["Back", _open_workbench, true])
	menu.open(lines, "Renovations\n%d wood     %d stone     %d coins" % [farm.get_count(FarmSim.WOOD),
			farm.get_count(FarmSim.STONE), farm.get_money()], 388, true)


func _open_renovation(project: int) -> void:
	renovation.confirm = _controls().label("attack")
	renovation.back = _controls().label("dodge")
	renovation.open(project, randi())


func _renovate(project: int, stars: int) -> void:
	if farm.renovate(project, stars):
		_renovated(project)


func _hire(project: int) -> void:
	if farm.hire(project):
		sfx.play("coin")
		_renovated(project)


func _renovated(project: int) -> void:
	_building = 0
	if project == FarmSim.PROJECT_FENCE:  # the new field is on the map from now on
		enter(FARM)
		sim.stand_below(MapView.WORKBENCH)
		_show()
	else:
		_map.show_renovations()
	hud.say("%s done: %s" % [PROJECT_NAMES[project], PROJECT_GAINS[project]])


## The stove, once the roof is tight: meals are cooked and eaten at once.
func _open_stove() -> void:
	var lines := [["Leave", func() -> void: pass, true]]
	for meal in FarmSim.MEAL_COUNT:
		var needs := farm.get_meal(meal)
		var parts: String = "%d %s" % [needs.y, Items.NAMES[needs.x].to_lower()]
		if needs.w:
			parts += ", %d %s" % [needs.w, Items.NAMES[needs.z].to_lower()]
		lines.append(["Cook %s   +%d   (%s)" % [MEAL_NAMES[meal], farm.get_meal_stamina(meal), parts], _cook.bind(meal), false,
				farm.can_cook.bind(meal)])
	lines.append(["Look at the stove", tell.bind(HOME_NODES[STOVE]), true])
	menu.open(lines, func() -> String: return "Stamina %d of %d" % [farm.get_stamina(), FarmSim.STAMINA], 300)


func _cook(meal: int) -> void:
	if farm.cook(meal):
		sfx.play("sizzle")
		if farm.get_stamina() >= FarmSim.TIRED:
			_told_tired = false
	else:
		sfx.play("refuse")


func _choose_build(piece: int) -> void:
	_building = piece
	_build_held = false
	_work.advance(farm, sim, _in_hand, false)
	if piece == 0:
		_map.show_build_preview(FieldView.NOWHERE, 0, false)


func _advance_build(attack: bool, aim: Vector2, pointer: Vector2) -> void:
	if _pressed("dodge"):
		_mute_held()
		_choose_build(0)
		return
	var tile := FieldWork.aimed_tile(sim, aim, pointer)
	if attack and not _build_held and tile != FieldView.NOWHERE:
		var problem := farm.build(sim, tile.x, tile.y, _building)
		if problem.is_empty():
			_map.refresh_building(tile)
			sfx.play("pickup" if _building == FarmSim.BUILD_REMOVE else "thud")
			if _building == FarmSim.BUILD_COOP:
				hud.say("The hens are home. Check the coop in the morning")
		else:
			hud.say(problem)
			sfx.play("refuse")
	_build_held = attack
	var available := farm.can_build(tile.x, tile.y, _building)
	_field.show_target(tile, available)
	_map.show_build_preview(tile, _building, available)


func _show_work(tile: Vector2i, work: int) -> void:
	if work == FarmSim.WORK_HARVEST:
		_field.lift_harvest(tile)
	if work == FarmSim.WORK_PICK_APPLES:
		_map.refresh_apple_tree(tile)
		hud.say("Picked apples")
	if work in [FarmSim.WORK_CHOP, FarmSim.WORK_BREAK_ROCK, FarmSim.WORK_TILL]:
		var changed := farm.update_meadow(sim, tile.x, tile.y)
		var tree := work == FarmSim.WORK_CHOP
		_map.show_clearing(tile, changed, tree)
		if changed and work != FarmSim.WORK_TILL:
			hud.say("+3 wood" if tree else "+2 stone")
	_field.show_plots(farm.get_plots())
	var center := (Vector2(tile) + Vector2(0.5, 0.5)) * MapView.TILE
	if work != FarmSim.WORK_WATER:
		_fight_fx.burst(center + Vector2(0, MapView.TILE / 2.0), WORK_COLOURS[work], 6, 45.0, 2.0)
	if work in [FarmSim.WORK_HARVEST, FarmSim.WORK_PICK_APPLES]:
		_fight_fx.burst(center, Color("b6ce59"), 5, 58.0, 1.4)
	sfx.play(WORK_SOUNDS[work])
	if work == FarmSim.WORK_WATER:
		_player.pour(center)
		if farm.get_water() == 0:
			hud.say("The can is empty")
	_feel_tired()


## After a job: a warning when his stamina runs low, and when none is left he collapses.
func _feel_tired() -> void:
	if farm.is_exhausted():
		_collapse = 1
		_work.reset()
		hud.prompt = ""
		hud.say("Ben collapses...")
		sfx.play("thud")
		haptics.pulse(300, 0.6)
	elif farm.get_stamina() < FarmSim.TIRED and not _told_tired:
		_told_tired = true
		hud.say("Ben is getting tired")
		hud.say_after("Eat at home or sleep, or he will collapse")


## Ben sinks to the ground where he stands, the screen goes dark, and he wakes at home the next morning. Whoever
## carried him there kept some coins.
func _fall_over() -> void:
	_collapse += 1
	var fall := minf(1.0, _collapse / float(COLLAPSE_FALL))
	_player.rotation = (PI / 2.0) * fall * fall * (-1.0 if sim.get_player_direction().x < 0.0 else 1.0)
	_curtain.color.a = clampf((_collapse - COLLAPSE_DARK) / float(COLLAPSE_STEPS - COLLAPSE_DARK - 20), 0.0, 1.0)
	hud.advance()
	if _collapse < COLLAPSE_STEPS:
		return
	_collapse = 0
	var lost := farm.collapse()
	var saved := save.write(farm.get_save())
	_wake_up()
	if not saved:
		hud.say("The game could not be saved!")
		return
	hud.say("Day %d" % farm.get_day())
	_say_season()
	if lost > 0:
		hud.say_after("Dr. Aas's fee: -%d coins" % lost)


func _refuse_work() -> void:
	sfx.play("refuse")
	if _work.dry:
		hud.say("The can is empty")


func _fill_can() -> void:
	farm.fill_can()
	sfx.play("water")
	_fight_fx.burst(sim.get_player_position() + sim.get_player_direction() * 12.0, WORK_COLOURS[FarmSim.WORK_WATER], 12,
			60.0, 2.0)


func _repair_well(stars: int) -> void:
	var before := farm.get_money()
	_before_talk = farm.get_save()  # the note in the bowl belongs to the repair
	if farm.repair_well(stars):
		_map.show_well(true)
		hud.say("The well works again  -%d" % (before - farm.get_money()))
		tell("well_repaired")


## What the player can do here besides fighting.
func _offer(controls: Node) -> void:
	hud.prompt = ""
	hud.rope_button = controls.label("skill_1")
	hud.attack_button = controls.label("attack")
	hud.slot_buttons = [controls.label("skill_2"), controls.label("skill_3"), controls.label("skill_4")]
	if _building:
		hud.prompt = "%s: workbench     %s: stop building" % [controls.label("interact"), controls.label("dodge")]
		if _pressed("interact"):
			_mute_held()
			_open_workbench()
		return
	if sim.get_player_state() == WorldSim.STATE_DEAD:
		if sim.get_player_timer() < DEAD_STEPS:
			_mute_held()  # still hammering the button from the fight
			return
		if sim.is_raid():
			if _defeat.is_empty():
				var kind := sim.get_last_hurt_by()
				_end_raid(false)
				_defeat = ["They grow bored and sink back into the ground", "The crops are untouched, but there is no reward"]
				if kind >= 0:
					_defeat.append(_controls().fill(CLUES[kind]))
			hud.note = _defeat
			hud.prompt = "%s: crawl into bed" % controls.label("attack")
			if _pressed("attack"):
				go_to_sleep()
			return
		if sim.get_room() > 0:
			_offer_defeat(controls)
			return
		if area == BOSS:
			hud.note = _boss_lines()
		elif area == MILLER:
			hud.note = _miller_lines()
		hud.prompt = "%s: try again     %s: %s" % [controls.label("attack"), controls.label("dodge"),
				"home to bed" if _sleep_after_training else "back to the farm"]
		if _pressed("attack"):
			enter(area)
		elif _pressed("dodge"):
			leave_training()
		return
	var offer := _offer_peaceful() if is_peaceful() else _offer_cellar()
	if offer.is_empty():
		hud.prompt = _lesson()
		return
	if offer.size() == 1:  # only words
		hud.prompt = offer[0]
		return
	hud.prompt = "%s: %s" % [controls.label("interact"), offer[0]]
	if _pressed("interact"):
		_mute_held()
		offer[1].call()


## What to press, while there is somebody to fight.
func _lesson() -> String:
	if is_peaceful() or sim.get_enemies().is_empty():
		return ""
	for what: String in LESSONS:
		if not farm.has_flag("knows_" + what):
			return _controls().fill(LESSONS[what])
	return ""


func _learn(what: String) -> void:
	if not is_peaceful() and not farm.has_flag("knows_" + what):
		farm.learn_button(what)
		play_log.write(farm, "learned: " + what)


## After a defeat in the cellar: what he kept, what finished him, and a chance to practise against it.
func _offer_defeat(controls: Node) -> void:
	var kind := sim.get_last_hurt_by()
	if _defeat.is_empty():
		_defeat = _defeat_lines(kind)
		var level := farm.get_level()
		var knew := _specials()
		farm.end_run(sim, true)  # what he keeps is settled now, whatever he does next
		_before_run = ""
		play_log.write(farm, "falls to: %s" % (KIND[kind] if kind >= 0 else "?"))
		_say_level(level)
		_say_special(knew)
	hud.note = _defeat
	hud.prompt = "%s: wake up at home" % controls.label("attack")
	var practice := kind >= 0 and kind < WorldSim.WAVE_KINDS  # roots do not come in waves
	if practice:
		hud.prompt += "     %s: practise first" % controls.label("interact")
	if _pressed("attack"):
		go_to_sleep()
	elif practice and _pressed("interact"):
		_mute_held()
		practise(kind)


func _defeat_lines(kind: int) -> Array:
	var kept := []
	var lost := []
	for loot in Items.LOOT.size():
		var had := sim.get_loot(loot)
		var keeps := farm.get_kept_after_defeat(had)
		var name: String = Items.NAMES[Items.LOOT[loot]].to_lower()
		if keeps:
			kept.append("%d %s" % [keeps, name])
		if had > keeps:
			lost.append("%d %s" % [had - keeps, name])
	var lines := ["He keeps %s" % (", ".join(kept) if kept else "nothing") + ("; lost %s" % ", ".join(lost) if lost else "")]
	if sim.get_boss().y > 0:
		lines.append_array(_boss_lines())
	elif sim.get_miller().y > 0:
		lines.append_array(_miller_lines())
	elif kind >= 0:
		lines.append(_controls().fill(CLUES[kind]))
		if kind == WorldSim.ENEMY_ROOT:
			lines.append(ROOT_HINT)
	return lines


## When the room is clear: the choice between the rope home and the door on. What is at stake, what waits
## behind the door, and whether the ore is enough for Marta.
func _stake_lines() -> Array:
	var lines := []
	var have := []
	var keeps := []
	for loot in Items.LOOT.size():
		var name: String = Items.NAMES[Items.LOOT[loot]].to_lower()
		if sim.get_loot(loot):
			have.append("%d %s" % [sim.get_loot(loot), name])
			keeps.append("%d %s" % [farm.get_kept_after_defeat(sim.get_loot(loot)), name])
	if have:
		lines.append("On him: %s. If he falls he keeps %s" % [", ".join(have), ", ".join(keeps)])
	var supplies := "Health %d, %d carrots left" % [sim.get_player_health(), sim.get_food(WorldSim.FOOD_CARROT)]
	if sim.get_food(WorldSim.FOOD_HEALTH_POTION) > 0:
		supplies += ", 1 health potion"
	lines.append(supplies)
	var next := sim.get_next_room()
	if next.is_empty():
		lines.append("The last room. Nothing more down here today")
	elif next[WorldSim.ENEMY_ROOTMOTHER]:
		lines.append("Behind the door, further down: the Rootmother")
	elif next[WorldSim.ENEMY_MILLER]:
		lines.append("Behind the door, further down: the Miller")
	else:
		var foes := []
		for kind in next.size():
			if next[kind] == 1:
				foes.append(("a %s" if kind == WorldSim.ENEMY_ROOT else "1 %s") % KIND[kind])
			elif next[kind]:
				foes.append("%d %s" % [next[kind], KINDS[kind]])
		var room := "Behind the door: %s" % ", ".join(foes)
		if sim.is_next_chest():
			room += ", then the chest: %d ore" % sim.get_chest(WorldSim.LOOT_ORE)
		lines.append(room)
	var price := farm.get_upgrade_price()
	if price != Vector2i.ZERO:
		var ore := farm.get_count(FarmSim.ORE) + sim.get_loot(WorldSim.LOOT_ORE)
		lines.append("Marta's +%d: %d of %d ore" % [farm.get_weapon() + 1, ore, price.x] if ore < price.x
				else "Enough ore for Marta's +%d" % (farm.get_weapon() + 1))
	return lines


## [text, what happens], only [text] if it is not possible, or nothing.
func _offer_peaceful() -> Array:
	var place := ""
	var nearest := REACH + 1
	for tile: String in {FARM: FARM_PLACES, TOWN: TOWN_PLACES, HOME: HOME_PLACES.keys()}[area]:
		if tile == MapView.CAT and farm.has_flag("cat_home"):
			continue  # gone from town
		var distance := sim.distance_to(tile, REACH)
		if distance >= 0 and distance < nearest:
			nearest = distance
			place = tile
	if place == HEDGE and farm.has_flag("gate"):
		place = ""  # nothing more to do there: walk through the gate
	if _cat and sim.get_player_position().distance_to(_cat.position) < nearest:
		return ["stroke the cat", tell.bind("cat")]
	if area == FARM and place == MapView.PRESERVING_SHED:
		if farm.preserves_ready():
			var recipe := farm.get_preserve_recipe(farm.get_preserve_batch())
			return ["collect %s" % Items.NAMES[recipe.z].to_lower(), _collect_preserves]
		if farm.get_preserve_batch() != 0:
			return ["The preserves will be ready in the morning"]
		return ["use the preserving shed", _open_preserving_shed]
	if area == HOME and place == STOVE and farm.is_renovated(FarmSim.PROJECT_ROOF):
		return ["cook at the stove", _open_stove]
	if area == FARM and place == ANVIL:
		if farm.is_renovated(FarmSim.PROJECT_FORGE):
			return ["use the forge", _open_anvil.bind(true)]
		return ["The forge is cold. See the workbench"]
	if area == FARM and place == BELL:
		return _offer_bell()
	if area == FARM and place == MapView.PUMP:
		return ["The pump waters both fields every morning"]
	match place:
		MapView.WORKBENCH:
			return ["use the workbench", _open_workbench]
		MapView.COOP:
			var eggs := farm.get_coop_eggs()
			if eggs > 0:
				return ["collect %d %s" % [eggs, "egg" if eggs == 1 else "eggs"], _collect_eggs]
			return ["The hens lay in the morning"]
		WELL:
			return _offer_well()
		HOUSE:
			return ["go inside", go_inside]
		BARN:
			return ["brew health potions", _open_brewing]
		TABLE:
			return [HOME_PLACES[TABLE], _open_table]
		BED:
			return [HOME_PLACES[BED], func() -> void: menu.open([["Sleep until morning", go_to_sleep, true],
				["Not yet", func() -> void: pass, true]], "The game is saved every morning")]
		LUNCH:
			return ["talk to Lunch", tell.bind("lunch")] if farm.has_flag("met_lunch") and not _lunch_shut_out() else []
		BROKEN_FENCE:
			if farm.has_flag("wood_planted"):
				return ["The living wood grows at night"]
			return ["plant the living wood" if farm.has_flag("living_wood") else "look at the fence", tell.bind("fence")]
		HEDGE:
			return ["cut a little gate", tell.bind("fence")]
		CART:
			return ["trade", _open_cart] if People.is_met(farm, "grete") else []
		ANVIL:
			return ["use the anvil", _open_anvil] if People.is_met(farm, "marta") else []
		BOARD:
			return ["read", tell.bind("board")]
		MapView.CAT:
			return ["stroke the cat", tell.bind("cat")]
	if HOME_NODES.has(place):
		return [HOME_PLACES[place], tell.bind(HOME_NODES[place])]
	if place != "":
		var who: String = People.TILES[place]
		return ["talk to %s" % People.name_of(who) if People.is_met(farm, who) else "say hello", tell.bind(who)]
	if area == FARM and farm.get_water() < farm.get_can_size() and sim.near_tile(POND, REACH):
		return ["fill the can", _fill_can]
	return []


## At the table: food he has gives stamina back; or he looks at what lies there (the story).
func _open_table() -> void:
	var lines := [["Leave", func() -> void: pass, true]]
	for item in FarmSim.ITEM_COUNT:
		if farm.get_food_stamina(item) > 0 and farm.get_count(item) > 0:
			lines.append([func() -> String: return "Eat %s   +%d   (have %d)" % [Items.NAMES[item].to_lower(),
					farm.get_food_stamina(item), farm.get_count(item)],
				func() -> void: _eat(item), false, func() -> bool: return farm.can_eat(item), item])
	if lines.size() == 1:
		lines.append(["Nothing to eat: carrots, cabbages, eggs, apples or jars", func() -> void: pass, false,
				func() -> bool: return false])
	lines.append(["Look at the table", tell.bind(HOME_NODES[TABLE]), true])
	menu.open(lines, func() -> String: return "Stamina %d of %d" % [farm.get_stamina(), FarmSim.STAMINA], 300)


func _eat(item: int) -> void:
	if farm.eat(item):
		sfx.play("eat", 0.0)
		if farm.get_stamina() >= FarmSim.TIRED:
			_told_tired = false
	else:
		sfx.play("refuse")


func _open_brewing() -> void:
	var title := "Barn brewing\nA brew makes %d. Each restores up to %d health; Ben packs one per run." % [
		farm.get_brew_yield(), WorldSim.POTION_HEAL]
	var lines := []
	for brew in FarmSim.BREW_COUNT:
		var needs := farm.get_brew(brew)
		var parts := "%d %s" % [needs.y, Items.NAMES[needs.x].to_lower()]
		var have := "have %d" % farm.get_count(needs.x)
		if needs.w:
			parts += ", %d %s" % [needs.w, Items.NAMES[needs.z].to_lower()]
			have += ", %d" % farm.get_count(needs.z)
		lines.append(["Brew health potion   %s   (%s)" % [parts, have], _brew_health_potion.bind(brew), true,
				farm.can_brew_health_potion.bind(brew), FarmSim.HEALTH_POTION])
	lines.append(["Leave", func() -> void: pass, true])
	menu.open(lines, title, 280)


func _brew_health_potion(brew: int) -> void:
	if farm.brew_health_potion(brew):
		sfx.play("sizzle")
		hud.say("+%d health potion%s" % [farm.get_brew_yield(), "s" if farm.get_brew_yield() > 1 else ""])


func _collect_eggs() -> void:
	var eggs := farm.collect_eggs()
	if eggs > 0:
		sfx.play("pickup")
		hud.say("+%d %s" % [eggs, "egg" if eggs == 1 else "eggs"])


func _open_preserving_shed() -> void:
	var lines := []
	for recipe: int in range(1, FarmSim.PRESERVE_COUNT):
		var details := farm.get_preserve_recipe(recipe)
		var name: String = Items.NAMES[details.z].to_lower()
		var ingredient: String = Items.NAMES[details.x].to_lower()
		var label := "Make %s   %d %s (have %d)" % [name, details.y, ingredient, farm.get_count(details.x)]
		lines.append([label, _start_preserves.bind(recipe), true, farm.can_preserve.bind(recipe), details.z])
	lines.append(["Leave", func() -> void: pass, true])
	menu.open(lines, "Preserving shed\nOne batch, ready in the morning", 240)


func _start_preserves(recipe: int) -> void:
	if farm.start_preserves(recipe):
		_map.show_preserving_shed()
		sfx.play("plant")
		hud.say("The batch will be ready in the morning")


func _collect_preserves() -> void:
	var item := farm.collect_preserves()
	if item >= 0:
		_map.show_preserving_shed()
		sfx.play("pickup")
		hud.say("+1 jar of %s" % Items.NAMES[item].to_lower())


func _offer_well() -> Array:
	if farm.can_descend():
		return ["climb down the well", tell.bind("first_descent", _choose_level)]
	if farm.has_well():
		return ["The cellar is quiet now. Again tomorrow"]
	if farm.can_repair_well():
		return ["repair the well", _open_winch]
	return ["look into the well", tell.bind("well")]


## After a defeat by the Rootmother: what finished Ben, and what would keep her roots off.
func _boss_lines() -> Array:
	var boss := sim.get_boss()
	var lines := ["The Rootmother is still in the ground"]
	if boss.x > 1:
		lines[0] = "She still has %d of %d roots" % [boss.x, boss.y]
	if sim.get_last_hurt_by() >= 0:
		lines.append(CLUES[sim.get_last_hurt_by()])
	if boss.x == boss.y:
		lines.append("A root cut cold grows back. Make it lash through a brazier, then cut it while it burns")
	elif boss.x == 2:
		lines.append("Make the second root land across the first. Fire can spread where they cross")
	elif boss.x == 1:
		lines.append("Those leaves look just like a turnip's")
	return lines


## After a defeat by the Miller: how far he is, and how to open him up.
func _miller_lines() -> Array:
	var miller := sim.get_miller()
	var lines := ["The Miller has %d%% of his strength left" % ceili(100.0 * miller.x / maxf(1.0, miller.y))]
	if sim.get_last_hurt_by() >= 0:
		lines.append(CLUES[sim.get_last_hurt_by()])
	if miller.x == miller.y:
		lines.append("Stand behind a frame of the mill: the stone jams on it, and he has to strain at the chain")
	else:
		lines.append("The race carries you along; a beam over it swings you across with the rope")
	return lines


func _offer_cellar() -> Array:
	if sim.is_raid():
		if not sim.is_room_clear() or not sim.get_pickups().is_empty():
			return []
		return ["home with the spoils", _end_raid.bind(true)]
	hud.note = _stake_lines() if sim.get_room() > 0 and sim.is_room_clear() else []
	if _training_boss() and sim.is_room_clear():
		return ["fight %s again" % ("her" if area == BOSS else "him"), enter.bind(area)]
	if area == TRAINING and sim.near_tile(RACK, REACH):
		return ["train with the %s" % Trade.WEAPONS[(_training_weapon + 1) % WorldSim.WEAPON_COUNT].to_lower(),
				_swap_training_weapon]
	if area == TRAINING and sim.near_tile(BANNER, REACH):
		return ["try a skill", open_tries]
	if sim.get_room() == 0 or not sim.is_room_clear():
		return []
	if sim.near_tile(DOOR, REACH):
		return ["go deeper", next_room]
	if _map.exit_rope_ready() and sim.near_tile(WAY_UP, REACH):
		return ["climb up with the loot", climb_up]
	return []


## For the training room: what he holds, which special it makes, and his skills.
func _own_gear() -> void:
	_training_weapon = farm.get_held_weapon()
	_training_second = farm.uses_second(_training_weapon)
	_own_skills()


## From the farm to the training room or a boss for practice, with what he has chosen in the bag just now.
func train(map_name := TRAINING) -> void:
	_own_gear()
	enter(map_name)


## What he has learned, on his buttons, as the training room starts with it.
func _own_skills() -> void:
	_training_skill = farm.get_skill()
	_training_slots = farm.get_slots()
	_training_variants = PackedInt32Array([farm.get_skill_variant(_training_skill)])
	for active in range(1, WorldSim.ACTIVE_COUNT):
		_training_variants.append(farm.get_active_variant(active))


## The banner: every skill can be tried here before a point is spent, at rank 1 or as either variant.
func open_tries() -> void:
	var other := Trade.special_of(_training_weapon, not _training_second)
	menu.open(trade.tries(_try_skill, ["Special: %s" % other[0], _try_other_special, true]), "Try a skill, for free", 440)


## Both specials of every weapon can be tried here.
func _try_other_special() -> void:
	_training_second = not _training_second
	enter(TRAINING)
	sfx.play("pickup")
	hud.say("%s: %s" % Trade.special_of(_training_weapon, _training_second))


## skill or active: the one to try alone (0: none), at this variant; all -1: his own again. The waves begin again.
func _try_skill(skill: int, active: int, variant: int) -> void:
	if skill < 0:
		_own_skills()
	else:
		_training_skill = skill
		_training_slots = PackedInt32Array([active, 0, 0])
		_training_variants = PackedInt32Array()
		_training_variants.resize(WorldSim.ACTIVE_COUNT)
		_training_variants[active] = variant  # 0 is the rope's
	enter(TRAINING)
	sfx.play("pickup")
	if skill < 0:
		hud.say("His own skills")
	elif active:
		var line: String = Trade.ACTIVE_VARIANTS[active][variant - 1][0] if variant else Trade.ACTIVES[active][1]
		hud.say("%s (%s): %s" % [Trade.ACTIVES[active][0], hud.slot_buttons[0], line])
	else:
		var line: String = Trade.SKILL_VARIANTS[skill][variant - 1][0] if variant else Trade.SKILLS[skill][1]
		hud.say("%s: %s" % [Trade.SKILLS[skill][0], line])


## Here it costs nothing: every weapon, from the start, one after the other, and the waves begin again.
func _swap_training_weapon() -> void:
	_training_weapon = (_training_weapon + 1) % WorldSim.WEAPON_COUNT
	enter(TRAINING)
	sfx.play("pickup")
	hud.say("The %s: %s" % [Trade.WEAPONS[_training_weapon].to_lower(), Trade.WEAPON_HINTS[_training_weapon]])


func _open_winch() -> void:
	winch.confirm = _controls().label("attack")
	winch.back = _controls().label("dodge")
	winch.open(randi())


# --- Feedback -----------------------------------------------------------------------

## Which song plays here: the farm's by day, the house's at night and indoors; each map seeds its own tune.
func _song_here() -> String:
	if area == FARM:
		return "house" if farm.get_minute() >= 19 * 60 else "farm"
	if area == HOME:
		return "house"
	if area == TOWN:
		return "town"
	if area == TRAINING:
		return "training"
	if area in ARENAS:
		return "boss"
	return "cellar"


## The music follows what Ben does (Music.energy: 0 breakdown, 0.5 the song as written, 1 peak): calm while he
## talks, trades or lies beaten, busier the moment he walks, and in a fight with every enemy that is awake.
func _direct_music() -> void:
	Music.play(_song_here(), area)
	Music.set_level(0.0 if area == FARM and _lunch_shut_out() else 1.0, QUIET_FADE)
	var moving := sim.get_player_state() in [WorldSim.STATE_WALK, WorldSim.STATE_DODGE] \
			and Input.get_vector("move_left", "move_right", "move_up", "move_down").length() > 0.3
	var target := 0.3
	if sim.get_player_state() == WorldSim.STATE_DEAD:
		target = 0.1
	elif menu.visible or talk.visible or winch.visible or renovation.visible:
		target = 0.2
	elif is_peaceful():
		target = 0.6 if moving else 0.3
	else:
		var awake := sim.get_enemies().size() / WorldSim.ENEMY_STRIDE
		target = 0.5 + 0.08 * minf(awake, 4.0) + (0.1 if moving else 0.0)
		if sim.get_boss().y > 0 or sim.get_miller().y > 0:
			target = maxf(target, 0.8)
	# Per step: falls 0.15 a second, so it does not flicker when he stops for a moment. It rises 0.4 a second in a fight,
	# but only 0.05 in peace: a walk builds the music over a few bars (0.25, 0.375, 0.5, 0.625).
	var rise := 0.0008 if is_peaceful() else 0.007
	_drive = move_toward(_drive, target, rise if target > _drive else 0.0024)
	Music.energy = _drive


## Spoons on the farm: below the well somebody eats, and Lunch outside the hedge taps its lid. Heard near them only,
## fainter further away.
func _clink() -> void:
	if area != FARM or menu.visible or talk.visible or winch.visible or renovation.visible:
		return
	_clink_in -= 1
	if _clink_in > 0:
		return
	var shut_out := _lunch_shut_out()
	var gaps: Vector2i = LUNCH_CLINKS if shut_out else WELL_CLINKS
	_clink_in = randi_range(gaps.x, gaps.y)
	var from := _map.lunch_position() if shut_out else _at(WELL, Vector2(0.5, 0.5))
	var far := sim.get_player_position().distance_to(from) / CLINK_REACH
	if far < 1.0:
		sfx.play("spoon" if shut_out else "spoon_far", 0.0, CLINK_FAR_DB * far)


func _react() -> void:
	var events := sim.get_events()
	for i in range(0, events.size(), WorldSim.EVENT_STRIDE):
		var at := Vector2(events[i + 1], events[i + 2])
		var value := events[i + 3]
		match events[i]:
			WorldSim.EVENT_SWING:
				if value == WorldSim.SPECIAL and sim.get_weapon() == WorldSim.WEAPON_SCYTHE:  # a turn of the whirlwind, the reaping arc
					sfx.play("swing_heavy")
					_fight_fx.ring(sim.get_player_position(), FightFx.CUT, float(sim.get_swing_reach()) + 4.0, 10, 2.0)
				elif value >= WorldSim.CUT:  # the skills' quick cuts and the specials' blows, whatever the weapon
					sfx.play("swing")
				elif sim.get_weapon() == WorldSim.WEAPON_HAMMER:
					sfx.play("heave")
				else:
					sfx.play("swing_heavy" if value >= 2 else "swing")
			WorldSim.EVENT_IMPACT:
				if value == WorldSim.HEAVY:
					_learn("heavy")
				if sim.get_weapon() == WorldSim.WEAPON_HAMMER and value < WorldSim.CUT:  # the scythe makes its noise when it hits
					var heavy := value == 3
					sfx.play("smash")
					_fight_fx.burst(at, DUST, 16 if heavy else 8, 130.0 if heavy else 80.0, 4.0)
					_fight_fx.ring(at, DUST, 52.0 if heavy else 30.0, 18 if heavy else 12, 3.0 if heavy else 2.0)
					_jolt(6.0 if heavy else 3.5, 70 if heavy else 40, 0.8 if heavy else 0.5)
				elif value == 3 or value == WorldSim.WIDE_CUT:  # the heavy swing of the others, and the wide cut
					_fight_fx.ring(sim.get_player_position(), FightFx.CUT, float(sim.get_swing_reach()) + 6.0, 14, 2.0)
			WorldSim.EVENT_BRACE:
				sfx.play("brace")
				_fight_fx.burst(at, WARD, 14, 110.0, 3.0)
				_fight_fx.ring(at, WARD, 40.0, 16, 2.5)
				_lights.flash(at, WARD, 0.6, 10)
				_jolt(3.0, 50, 0.6)
			WorldSim.EVENT_GUARD:
				sfx.play("guard")
				_fight_fx.number(at, "guard", WARD)
				_fight_fx.burst(at, WARD, 10, 130.0)
				_fight_fx.ring(at, WARD, 22.0, 10, 2.0)
				_jolt(2.0, 40, 0.6)
			WorldSim.EVENT_ROOT:
				if value == 1:
					sfx.play("root")
					_jolt(2.5, 60, 0.5)
				_fight_fx.burst(at, ROOTS, 8, 50.0, 3.0)
			WorldSim.EVENT_CRASH:
				sfx.play("crash")
				_fight_fx.burst(at, DUST, 12, 120.0, 4.0)
				_fight_fx.burst(at, SPARK, 6, 100.0)
				_fight_fx.ring(at, DUST, 28.0, 12, 2.0)
				_lights.flash(at, SPARK, 0.5, 8)
				_jolt(5.0, 60, 0.7)
			WorldSim.EVENT_HIT:
				var big := value >= 18
				sfx.play("hit_heavy" if big else "hit")
				_fight_fx.number(at, str(value), Color("ffd75a") if big else Color.WHITE, big)
				_fight_fx.burst(at, SPARK, 6 if big else 3, 130.0 if big else 90.0)
				if sim.get_player_state() in [WorldSim.STATE_SWING, WorldSim.STATE_SPECIAL]:  # Ben's blow: a cut across it, sparks flying on
					var way := sim.get_player_direction().angle()
					var thrust := sim.get_weapon() == WorldSim.WEAPON_SPEAR and sim.get_swing() < WorldSim.CUT
					_fight_fx.slash(at, way if thrust else way + PI / 2.0 + randf_range(-0.5, 0.5),
							Color("ffd75a") if big else FightFx.CUT, 26.0 if big else 18.0)
					_fight_fx.spray(at, way, SPARK, 10 if big else 6, 190.0 if big else 140.0)
					if big:
						_fight_fx.ring(at, SPARK, 20.0, 10, 1.5)
				if big:
					_lights.flash(at + FightFx.HEIGHT, SPARK, 0.6, 8)
				_jolt(5.0 if big else 2.0, 45 if big else 20, 0.7 if big else 0.3)
			WorldSim.EVENT_KILL when value == WorldSim.ENEMY_MILLER:
				sfx.play("rage", 0.0)
				sfx.play("slam", 0.0)
				_fight_fx.burst(at + Vector2(0, -30), PIECES[value], 70, 200.0, 5.0)
				_fight_fx.burst(at + Vector2(0, -10), MillView.FOAM, 40, 170.0, 3.0)
				_lights.flash(at + Vector2(0, -30), MillView.OPEN, 1.0, 40)
				_jolt(12.0, 500, 1.0)
			WorldSim.EVENT_KILL when value == WorldSim.ENEMY_ROOTMOTHER:
				if _boss:
					_boss.reveal_basket(at)
				sfx.play("rage", 0.0)
				sfx.play("kill")
				_fight_fx.burst(at + Vector2(0, -24), PIECES[value], 60, 200.0, 5.0)
				_fight_fx.burst(at + Vector2(0, -24), EMBERS, 30, 160.0, 3.0)
				_lights.flash(at + Vector2(0, -24), EMBERS, 1.0, 40)
				_jolt(12.0, 500, 1.0)
			WorldSim.EVENT_KILL:
				sfx.play("kill")
				_fight_fx.burst(at, PIECES[value], 18, 120.0, 4.0)
				_fight_fx.spray(at, (at - sim.get_player_position()).angle(), PIECES[value], 8, 170.0, 0.8, 3.0)
				_fight_fx.ring(at, PIECES[value], 30.0, 14, 2.5)
				_fight_fx.dust(at, 6, 60.0)
				_lights.flash(at + FightFx.HEIGHT, PIECES[value], 0.4, 8)
			WorldSim.EVENT_PLAYER_HURT:
				sfx.play("hurt")
				_fight_fx.number(at, str(value), Color("ff6a5a"), true)
				_fight_fx.burst(at, BLOOD, 12, 110.0, 3.0)
				_hurt_edge.modulate.a = 0.85
				_jolt(8.0, 140, 1.0)
			WorldSim.EVENT_PLAYER_DEAD:
				sfx.play("dead", 0.0)
				hud.say("Ben is down")
				_jolt(10.0, 350, 1.0)
			WorldSim.EVENT_DODGE:
				_learn("roll")
				sfx.play("dodge")
				_fight_fx.burst(at - FightFx.HEIGHT, DUST, 6, 50.0, 3.0)
			WorldSim.EVENT_SPECIAL_READY:  # letting go now makes the special
				sfx.play("charged", 0.0, 3.0)
				_fight_fx.burst(at, FightFx.SPECIAL, 14, 90.0)
				_fight_fx.ring(at, FightFx.SPECIAL, 30.0, 16, 2.0)
				_lights.flash(at, FightFx.SPECIAL, 0.6, 10)
				_jolt(0.0, 40, 0.6)
			WorldSim.EVENT_SPECIAL:
				sfx.play(["swing_heavy", "heave", "swing_heavy", "dodge"][value])
				_fight_fx.ring(at, FightFx.SPECIAL, 36.0, 14, 3.0)
				_fight_fx.burst(at, FightFx.SPECIAL, 18, 140.0, 2.0)
				_lights.flash(at, FightFx.SPECIAL, 0.8, 12)
				_jolt(3.0, 70, 0.8)
			WorldSim.EVENT_QUAKE:  # the crack runs from his feet to `at`
				var from := sim.get_player_position()
				sfx.play("smash")
				sfx.play("slam", 0.0)
				_ground_fx.crack(from, at)
				for k in range(0, value + 1, 12):
					var point := from.lerp(at, k / maxf(1.0, float(value)))
					_fight_fx.burst(point, DUST, 6, 90.0, 3.0)
				_fight_fx.ring(from, DUST, 40.0, 16, 3.0)
				_jolt(9.0, 160, 1.0)
			WorldSim.EVENT_HURL:  # 0: the hammer leaves his hand, 1: it turns round, 2: he catches it
				sfx.play(["heave", "clonk", "hook"][value])
				_fight_fx.burst(at, SPARK if value == 1 else DUST, 8, 80.0)
				if value == 2:
					_jolt(2.0, 40, 0.5)
			WorldSim.EVENT_DASH:  # the cut opens on all he passed, from `at` to him
				var to := sim.get_player_position()
				sfx.play("swing_heavy", 0.0, 2.0)
				_fight_fx.dash(at, to)
				_fight_fx.dust(to, 8, 70.0)
				_lights.flash((at + to) / 2.0 + FightFx.HEIGHT, FightFx.SPECIAL, 0.7, 10)
				_jolt(4.0, 70, 0.7)
			WorldSim.EVENT_PIN:  # against a wall or a post
				sfx.play("crash", 0.0)
				_fight_fx.number(at, "pinned", FightFx.SPECIAL)
				_fight_fx.burst(at, DUST, 14, 110.0, 3.0)
				_fight_fx.ring(at, FightFx.SPECIAL, 24.0, 12, 2.0)
				_jolt(6.0, 100, 0.9)
			WorldSim.EVENT_VAULT:  # value 0: he takes off; 1: he lands behind it
				sfx.play("thud" if value == 1 else "dodge")
				_fight_fx.dust(at, 8 if value == 1 else 5, 60.0)
				if value == 1:
					_fight_fx.ring(at, DUST, 22.0, 12, 2.0)
					_jolt(3.0, 50, 0.6)
			WorldSim.EVENT_CRIT:  # half as hard again: its Hit shows the number
				sfx.play("hit_heavy", 0.0, 2.0)
				_fight_fx.number(at + Vector2(0, -12), "critical", FightFx.SPECIAL)
				_fight_fx.burst(at, FightFx.SPECIAL, 10, 150.0)
				_fight_fx.ring(at, FightFx.SPECIAL, 18.0, 10, 2.0)
				_lights.flash(at + FightFx.HEIGHT, FightFx.SPECIAL, 0.7, 10)
				_jolt(4.0, 60, 0.8)
			WorldSim.EVENT_CHARGE_READY:
				sfx.play("charged", 0.0)
				_fight_fx.burst(at, SPARK, 8, 60.0)
				_fight_fx.ring(at, FightFx.CUT, 22.0, 12, 1.5)
				_jolt(0.0, 25, 0.4)
			WorldSim.EVENT_SHOOT when value == 1:  # a water snail's jet
				sfx.play("jet")
				_fight_fx.burst(at, MillView.FOAM, 8, 70.0, 2.0)
			WorldSim.EVENT_SHOOT:
				sfx.play("shoot")
			WorldSim.EVENT_FLIP:  # out of the race and onto its back: it is open
				sfx.play("flip")
				_fight_fx.number(at, "flipped", MillView.OPEN)
				_fight_fx.burst(at, MillView.FOAM, 18, 110.0, 3.0)
				_fight_fx.ring(at, MillView.OPEN, 24.0, 12, 2.0)
				_jolt(4.0, 60, 0.7)
			WorldSim.EVENT_SHOT_IMPACT:
				_fight_fx.seed_impact(at, value == 1)
			WorldSim.EVENT_REFLECT:
				sfx.play("reflect")
				_fight_fx.seed_impact(at, true)
				_fight_fx.slash(at, sim.get_player_direction().angle() + PI / 2.0, FightFx.RETURNED_SEED, 16.0)
				_jolt(2.0, 25, 0.5)
			WorldSim.EVENT_SLAM:
				sfx.play("slam")
				_fight_fx.burst(at, DUST, 16, 110.0, 4.0)
				_fight_fx.ring(at, DUST, 40.0, 16, 3.0)
				_jolt(7.0, 80, 0.8)
			WorldSim.EVENT_BURST:
				sfx.play("burst")
				_fight_fx.burst(at, SPORES, 40, 190.0, 5.0)
				_fight_fx.ring(at, SPORES, float(sim.get_burst_reach()) * 1.2, 18, 3.0)
				_jolt(4.0, 60, 0.5)
			WorldSim.EVENT_BLOCK when value == 1:  # wood: the basket, or a root that does not lie there
				sfx.play("thud")
				_fight_fx.burst(at, BARK, 4, 60.0, 2.0)
			WorldSim.EVENT_COUNTER when value == 1:  # a blow fell into the stance: answered
				sfx.play("guard")
				_fight_fx.number(at, "countered", FightFx.CUT)
				_fight_fx.ring(at, FightFx.CUT, 26.0, 12, 2.0)
				_fight_fx.burst(at, SPARK, 12, 150.0)
				_lights.flash(at, SPARK, 0.6, 10)
				_jolt(3.0, 60, 0.7)
			WorldSim.EVENT_COUNTER:
				sfx.play("brace")
			WorldSim.EVENT_BASH:
				sfx.play("smash")
				_fight_fx.ring(at, WARD, 34.0, 14, 3.0)
				_fight_fx.spray(at, sim.get_player_direction().angle(), DUST, 14, 170.0, 0.7, 3.0)
				_jolt(5.0, 70, 0.8)
			WorldSim.EVENT_SPORES:
				sfx.play("burst")
				_fight_fx.burst(at, SPORES, 30, 110.0, 4.0)
				_fight_fx.ring(at, SPORES, float(value) * 1.6, 20, 2.5)  # value: its reach
				_jolt(2.0, 40, 0.4)
			WorldSim.EVENT_BLEED when value == 0:  # a wound opens
				sfx.play("snip")
				_fight_fx.number(at, "bleeding", BLOOD)
				_fight_fx.spray(at, sim.get_player_direction().angle(), BLOOD, 8, 120.0, 0.6, 2.0)
			WorldSim.EVENT_BLEED:  # and bleeds: the Hit with it shows the number
				_fight_fx.burst(at, BLOOD, 3, 40.0, 2.0)
			WorldSim.EVENT_BURN when value == 0:  # the ember rune: it catches fire
				sfx.play("ignite")
				_fight_fx.burst(at + FightFx.HEIGHT, EMBERS, 16, 80.0, 2.0)
				_lights.flash(at + FightFx.HEIGHT, EMBERS, 0.7, 20)
			WorldSim.EVENT_BURN when value == 1:  # the Hit with it shows the number
				_fight_fx.burst(at + FightFx.HEIGHT, EMBERS, 8, 45.0, 2.0)
				_lights.flash(at + FightFx.HEIGHT, EMBERS, 0.5, 24)
			WorldSim.EVENT_BURN:  # the water puts it out
				sfx.play("sizzle")
				_fight_fx.burst(at + FightFx.HEIGHT, MillView.FOAM, 10, 50.0, 2.0)
			WorldSim.EVENT_THORNS when value == 1:  # they prick somebody
				sfx.play("snip")
				_fight_fx.burst(at, THORNS, 8, 110.0, 2.0)
				_fight_fx.ring(at, THORNS, 16.0, 8, 1.5)
			WorldSim.EVENT_THORNS:
				sfx.play("rustle")
				_fight_fx.burst(at, THORNS, 14, 90.0, 3.0)
				_fight_fx.ring(at, THORNS, 28.0, 14, 2.0)
				_jolt(2.0, 40, 0.4)
			WorldSim.EVENT_SPROUT:
				sfx.play("plant")
				_fight_fx.burst(at, ROOTS, 8, 50.0, 2.0)
			WorldSim.EVENT_BITE:
				sfx.play("snip")
				_fight_fx.burst(at, SPROUT, 6, 90.0, 2.0)
				_jolt(1.5, 25, 0.3)
			WorldSim.EVENT_FIZZLE:
				sfx.play("pop")
				_fight_fx.number(at, "cough", SPORES)
				_fight_fx.burst(at, SPORES, 8, 60.0, 2.0)
			WorldSim.EVENT_INTERRUPT:  # the sword struck first: the attack is broken off
				sfx.play("guard")
				_fight_fx.number(at, "broken", SPARK)
				_fight_fx.burst(at, STEEL, 10, 140.0)
				_fight_fx.ring(at, FightFx.GLINT, 26.0, 12, 2.0)
				_lights.flash(at, SPARK, 0.5, 8)
				_jolt(3.0, 50, 0.6)
			WorldSim.EVENT_BLOCK:
				sfx.play("block")
				_fight_fx.number(at, "clang", STEEL)
				_fight_fx.burst(at, STEEL, 6, 110.0)
				_jolt(1.0, 20, 0.3)
			WorldSim.EVENT_THROW:
				sfx.play("throw")
			WorldSim.EVENT_HOOK:
				sfx.play("hook")
				_fight_fx.burst(at, ROPE, 6)
				_jolt(1.5, 30, 0.5)
			WorldSim.EVENT_RISE:
				sfx.play("creak")
			WorldSim.EVENT_LASH:
				sfx.play("slam" if value == 1 else "lash")
				_fight_fx.burst(at, DUST, 18 if value == 1 else 12, 120.0, 4.0)
				_fight_fx.ring(at, DUST, 34.0 if value == 1 else 22.0, 14, 2.5)
				_jolt(7.0 if value == 1 else 5.0, 70, 0.8)
			WorldSim.EVENT_IGNITE:
				sfx.play("ignite")
				if value == 1:  # the oiled blade did it
					sfx.play("sizzle", 0.0)
				_fight_fx.burst(at, EMBERS, 24, 110.0, 3.0)
				_lights.flash(at, EMBERS, 0.9, 18)
				_jolt(2.0, 40, 0.4)
			WorldSim.EVENT_SEVER:
				sfx.play("sever")
				_fight_fx.burst(at, BARK, 16, 120.0, 4.0)
				if value == 1:
					sfx.play("sizzle", 0.0)
					_fight_fx.burst(at, EMBERS, 30, 150.0, 3.0)
					_lights.flash(at, EMBERS, 1.0, 24)
					_jolt(8.0, 160, 1.0)
					if _boss and sim.get_boss().x > 1:
						_boss.pat_embers(at)
						hud.say("Burned off. That one is gone")
				else:
					_jolt(4.0, 60, 0.6)
					_cold_cuts += 1
					if _cold_cuts <= 2:
						hud.say("Cut... but it is still alive")
			WorldSim.EVENT_REGROW:
				sfx.play("regrow", 0.0)
				_fight_fx.burst(at, Color("80a952"), 10, 60.0, 2.0)
				if _cold_cuts <= 2:
					hud.say("The root grows back")
			WorldSim.EVENT_SWEEP_START:
				sfx.play("rustle")
			WorldSim.EVENT_FIERCE when _mill:
				sfx.play("rage", 0.0)
				sfx.play("crash", 0.0)
				_fight_fx.burst(at, MillView.FOAM, 40, 160.0, 4.0)
				_jolt(10.0, 400, 1.0)
				hud.say("The sluice bursts open: the furrows stay flooded")
			WorldSim.EVENT_FIERCE:
				sfx.play("rage", 0.0)
				_jolt(10.0, 400, 1.0)
				hud.say("The Rootmother braids her last two roots")
			WorldSim.EVENT_HEAVE:
				sfx.play("heave", 0.0)
				sfx.play("creak")
				_fight_fx.burst(at, DUST, 8, 50.0, 3.0)
			WorldSim.EVENT_ROLL:
				sfx.play("roll", 0.05)
				_fight_fx.dust(at, 8, 70.0)
				_jolt(3.0, 60, 0.5)
			WorldSim.EVENT_JAM:
				sfx.play("jam", 0.0)
				_fight_fx.burst(at, SPARK, 14, 140.0)
				_fight_fx.burst(at, DUST, 16, 100.0, 4.0)
				_fight_fx.ring(at, MillView.OPEN, 30.0, 14, 2.5)
				_lights.flash(at, SPARK, 0.8, 14)
				_jolt(7.0, 100, 0.9)
				_jams += 1
				if _jams == 1:
					hud.say("Jammed! He strains at the chain: now")
			WorldSim.EVENT_HAUL:
				sfx.play("haul", 0.05)
			WorldSim.EVENT_SPLASH:
				sfx.play("water", 0.12, -6.0)
				_fight_fx.burst(at, MillView.FOAM, 8 if value == 0 else 4, 60.0, 2.0)
			WorldSim.EVENT_TANGLE:
				sfx.play("creak", 0.0)
				_fight_fx.burst(at, EMBERS if value == 1 else BARK, 20, 90.0, 3.0)
				_jolt(4.0, 90, 0.6)
			WorldSim.EVENT_BASKET_BREAK:
				sfx.play("slam", 0.0)
				_fight_fx.burst(at, BARK, 35, 130.0, 5.0)
				_fight_fx.ring(at, BARK, 70.0, 22, 4.0)
				_jolt(9.0, 170, 1.0)
			WorldSim.EVENT_UPROOT:
				sfx.play("pop", 0.0)
				_fight_fx.burst(at, DUST, 26, 135.0, 4.0)
				_fight_fx.ring(at, DUST, 50.0, 18, 3.0)
				_jolt(8.0, 130, 0.9)
			WorldSim.EVENT_WAVE_START:
				sfx.play("wave", 0.0)
				hud.say("Wave %d" % value)
			WorldSim.EVENT_WAVE_CLEAR:
				sfx.play("clear", 0.0)
				hud.say("Cleared")
			WorldSim.EVENT_ROOM_CLEAR:
				_map.open_up()
				for opening in _map.openings():
					_fight_fx.burst(opening + Vector2(0, -2), DUST, 22, 80.0, 3.0)
					_lights.flash(opening + Vector2(0, -12), Lights.LAMP, 1.0, 40)
				_jolt(4.0, 90, 0.5)
				sfx.play("door")
				var way_on := sim.get_next_map() != ""
				hud.say("The way on is open" if way_on else "The chest springs open")
				if area == RAID:
					hud.say("The field is quiet again")
				elif area == BOSS:
					hud.say("The Rootmother falls")
				elif area == MILLER:
					hud.say("The Miller falls")
				elif sim.get_room() > 0 and not farm.has_flag("skill_point"):
					hud.say("A skill point! " + ("The way on is open" if way_on else "And the chest"))
			WorldSim.EVENT_PICKUP:
				sfx.play("pickup")
				if value == WorldSim.LOOT_COUNT + WorldSim.FOOD_HEALTH_POTION:
					if WorldSim.FOOD_HEALTH_POTION not in _run_food:
						_run_food.append(WorldSim.FOOD_HEALTH_POTION)
					hud.say("+1 health potion")
			WorldSim.EVENT_CRATE_BREAK:
				_map.break_crate(at)
				sfx.play("thud")
				_fight_fx.burst(at - Vector2(0, 7), Color("b18b5d"), 18, 75.0, 3.0)
			WorldSim.EVENT_EAT:
				if value == WorldSim.FOOD_OIL:
					sfx.play("ignite")
					_fight_fx.burst(PlayerView.rope_hand(sim), EMBERS, 16, 60.0, 2.0)
					_lights.flash(at, EMBERS, 0.6, 14)
				elif value == WorldSim.FOOD_HEALTH_POTION:
					sfx.play("eat")
					var healing := Color("a6e970")
					_fight_fx.burst(at, healing, 22, 75.0, 3.0)
					_lights.flash(at, healing, 0.5, 14)
				else:
					sfx.play("eat")
					_fight_fx.burst(at, Color("7ad05e") if value == WorldSim.FOOD_CARROT else BLOOD, 14, 70.0, 3.0)


## Clear in the middle, red towards the edges.
static func _edge_texture() -> GradientTexture2D:
	var gradient := Gradient.new()
	gradient.set_offset(0, 0.55)
	gradient.set_color(0, Color(0.85, 0.08, 0.05, 0.0))
	gradient.set_offset(1, 1.0)
	gradient.set_color(1, Color(0.85, 0.08, 0.05, 0.55))
	var texture := GradientTexture2D.new()
	texture.gradient = gradient
	texture.fill = GradientTexture2D.FILL_RADIAL
	texture.fill_from = Vector2(0.5, 0.5)
	texture.fill_to = Vector2(1.0, 0.5)
	texture.width = 128
	texture.height = 72
	return texture


func _jolt(shake: float, msec: int, strength: float) -> void:
	_shake = maxf(_shake, shake)
	haptics.pulse(msec, strength)


# --- Menu and settings -----------------------------------------------------------------

func open_menu() -> void:
	if menu.visible or winch.visible or renovation.visible or talk.visible:
		return
	var items := [["Go on", func() -> void: pass, true]]
	if area == TRAINING:
		items.append(["Start the training again", enter.bind(TRAINING), true])
		items.append(["Home to bed" if _sleep_after_training else "Back to the farm", leave_training, true])
	elif _training_boss():
		items.append(["Fight %s again" % ("her" if area == BOSS else "him"), enter.bind(area), true])
		items.append(["Back to the training", enter.bind(TRAINING), true])
		items.append(["Back to the farm", leave_training, true])
	elif is_peaceful():
		items.append(["Bag", open_bag, true])
		items.append(["Journal", open_journal, true])
		if area == FARM:
			items.append(["Training room", train, true])
	items.append(["Controls", open_controls, true])
	items.append(["Settings", open_settings, true])
	if is_peaceful():
		items.append(["Start a new game", _ask_start_over, true])
	if OS.is_debug_build():
		items.append(["Debug", debug_menu.open, true])
	items.append(["Quit", _quit, true])
	menu.open(items, "Quit now, and this fight will not have happened" if _before_run != ""
			else "" if area == TRAINING or area in ARENAS else "Saved every morning and when you quit")


func _quit() -> void:
	save_now()
	get_tree().quit()


## Saves in the middle of a day. What cannot be cut in two, a run or a conversation, is saved as it was before.
func save_now() -> bool:
	return save.write(_before_talk if _before_talk != "" else _before_run if _before_run != "" else farm.get_save())


func open_bag() -> void:
	play_log.once(farm, "the bag")
	menu.open(trade.bag(open_skills), trade.bag_title)


## What the buttons do, on the device he uses now.
func open_controls() -> void:
	var lines := PackedStringArray(["Controls", ""])
	for row: Array in [["Work, attack", "<attack>"], ["Heavy attack", "hold <attack>, then let go"], ["Roll", "<dodge>"],
			["Talk, open, use", "<interact>"], ["Bag: weapons and skills", "<inventory>"], ["Rope", "<skill_1>"],
			["Learned moves", "<skill_2>, <skill_3>, <skill_4>"], ["Choose seeds or food", "<tools>"],
			["Eat in a fight", "<potion>"], ["Journal", "<journal>"], ["Menu", "<pause>"]]:
		lines.append(_controls().fill("%s:  %s" % row))
	menu.open([["Back", open_menu, true]], "\n".join(lines), 190, false, true)


## The switches, in a list of their own so that the pause menu fits on the screen.
func open_settings() -> void:
	menu.open([["Back", open_menu, true], _switch("Sound", "sound"), _switch("Vibration", "vibration"),
		_switch("Screen shake", "shake"), _switch("Lights and shadows", "lights"),
		[func() -> String: return "A button:  %s" % ("right" if settings.nintendo_labels else "bottom"),
			_flip.bind("nintendo_labels"), false]], "Settings")


func open_journal() -> void:
	menu.open([["Close", func() -> void: pass, true], ["People", _open_people, true]], _controls().fill(People.goals(farm)), 190, false, true)


func _open_people() -> void:
	menu.open([["Close", func() -> void: pass, true], ["To do", open_journal, true]], People.journal(farm), 190, false, true)


func _ask_start_over() -> void:
	menu.open([["No, go on", func() -> void: pass, true], ["Yes, start a new game", start_over, true]],
			"The farm as it is now will be lost")


func _switch(text: String, setting: String) -> Array:
	return [func() -> String: return "%s:  %s" % [text, "on" if settings.get(setting) else "off"],
		_flip.bind(setting), false]


func _flip(setting: String) -> void:
	settings.set(setting, not settings.get(setting))
	settings.save_file()
	_apply_settings()


func _apply_settings() -> void:
	sfx.enabled = settings.sound
	haptics.enabled = settings.vibration
	_controls().set_nintendo_labels(settings.nintendo_labels)


## By path, not by its autoload name: scripts run with --script do not know autoload names.
func _controls() -> Node:
	return get_node("/root/Controls")


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("pause"):
		get_viewport().set_input_as_handled()
		open_menu()
	elif event.is_action_pressed("tool_prev"):
		_choose(-1)
	elif event.is_action_pressed("tool_next"):
		_choose(1)
	elif event.is_action_pressed("journal") and is_peaceful():
		get_viewport().set_input_as_handled()
		open_journal()
	elif event.is_action_pressed("inventory") and is_peaceful():
		get_viewport().set_input_as_handled()
		open_bag()
	elif OS.is_debug_build() and event is InputEventKey and event.pressed and not event.echo:
		match event.keycode:
			KEY_F3:
				toggle_timing()
			KEY_F8 when not (menu.visible or winch.visible or renovation.visible or talk.visible):
				debug_menu.open()
			KEY_F5 when sim.get_room() == 0:
				enter(TRAINING)
			KEY_F9 when sim.get_room() == 0:
				crowd()
			KEY_F6 when sim.get_room() == 0 and not _sleep_after_training:
				enter(BOSS)
			KEY_F7 when sim.get_room() == 0 and not _sleep_after_training:
				enter(MILLER)


func _notification(what: int) -> void:
	if what == NOTIFICATION_WM_GO_BACK_REQUEST:
		# The pad's B button can also send Android's back request, and B is the roll.
		if Engine.get_process_frames() - _controls().last_pad_frame > 10:
			open_menu()
	elif what == NOTIFICATION_APPLICATION_PAUSED:  # Android may end the game without another word
		if _map:
			save_now()
			open_menu()
	elif what == NOTIFICATION_WM_CLOSE_REQUEST and _map:
		save_now()


# --- Debugging (see also DebugMenu) -----------------------------------------------------

func toggle_timing() -> void:
	_overlay.visible = not _overlay.visible


func crowd() -> void:
	if area != TRAINING:
		enter(TRAINING)
	sim.spawn_crowd(CROWD)


func save_replay() -> String:
	DirAccess.make_dir_recursive_absolute("user://replays")
	var path := "user://replays/%s.replay" % Time.get_datetime_string_from_system().replace(":", "-")
	var file := FileAccess.open(path, FileAccess.WRITE)
	file.store_string(sim.get_replay())
	file.close()
	hud.say("Replay saved")
	print("replay saved: ", ProjectSettings.globalize_path(path))
	return path


func _process(delta: float) -> void:
	if not _overlay.visible:
		_frames.clear()
		return
	_frames.append(delta * 1000.0)
	if _frames.size() < MEASURE_FRAMES:
		return
	var late := _frames.filter(func(ms: float) -> bool: return ms > 20.0).size()
	_overlay.text = "%d fps   worst %.1f ms   late %d of %d\nscript %.1f ms   physics %.1f ms   enemies %d\npad: %s" % [
		Engine.get_frames_per_second(), _frames.max(), late, MEASURE_FRAMES,
		Performance.get_monitor(Performance.TIME_PROCESS) * 1000.0,
		Performance.get_monitor(Performance.TIME_PHYSICS_PROCESS) * 1000.0,
		sim.get_enemies_left(), _controls().last_pad_event]
	print(_overlay.text.replace("\n", "   "))  # for adb logcat
	_frames.clear()
