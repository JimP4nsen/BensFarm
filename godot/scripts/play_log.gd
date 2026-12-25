class_name PlayLog
extends RefCounted
## What a playtest wants to know afterwards, as lines of text: when Ben first rolled, opened the bag or fell, and what
## he had each morning. Debug builds only, on this machine only (user://playtest.log). See design/playtest.md.

const MOST := 256 * 1024  # bytes; a longer log starts over

var path := "user://playtest.log"  ## the smoke test points this elsewhere
## Not for the scripts in tools/ and tests/, which play by themselves.
var enabled := OS.is_debug_build() and "--script" not in OS.get_cmdline_args() and "-s" not in OS.get_cmdline_args()

var _once := {}


func write(farm: FarmSim, what: String) -> void:
	if not enabled:
		return
	var file: FileAccess = null
	if FileAccess.file_exists(path):
		file = FileAccess.open(path, FileAccess.READ_WRITE)
	if file and file.get_length() < MOST:
		file.seek_end()
	else:
		file = FileAccess.open(path, FileAccess.WRITE)
	if file == null:
		return
	var seconds := Time.get_ticks_msec() / 1000
	var minute := farm.get_minute()
	file.store_line("%3d:%02d  day %d %02d:%02d  %s" % [seconds / 60, seconds % 60, farm.get_day(), minute / 60, minute % 60, what])


## Only the first time since the game was started.
func once(farm: FarmSim, what: String) -> void:
	if not _once.has(what):
		_once[what] = true
		write(farm, "first: " + what)


## What he has and has not spent.
func state(farm: FarmSim) -> void:
	write(farm, "%d coins, %d ore, %s +%d, level %d, %d skill points free" % [farm.get_money(), farm.get_count(FarmSim.ORE),
			Trade.WEAPONS[farm.get_held_weapon()].to_lower(), farm.get_weapon(), farm.get_level() + 1, farm.get_skill_points()])
