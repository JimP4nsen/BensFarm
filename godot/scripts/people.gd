class_name People
extends RefCounted
## The people of Hollowmere: where they stand on the map, the lines for choosing a present, the journal.
## Their keys are those of the core (farm.h) and of the story.

const TILES := {"1": "marta", "2": "iwan", "3": "grete", "4": "lo", "5": "tobias", "6": "aas", "7": "quill", "8": "wick"}
const LEVELS := ["knows Ben", "likes Ben", "a friend"]
const PRESENTS := [FarmSim.CARROT, FarmSim.CABBAGE, FarmSim.PEPPER, FarmSim.ORE]


static func name_of(who: String) -> String:
	return "Dr. Aas" if who == "aas" else who.capitalize()


## Grete and Lo are met together.
static func is_met(farm: FarmSim, who: String) -> bool:
	return farm.has_flag("met_grete" if who == "lo" else "met_" + who)


## Lines for PauseMenu.open(). `give` is called with the item.
static func presents(farm: FarmSim, who: String, give: Callable) -> Array:
	var lines := [["Nothing after all", func() -> void: pass, true]]
	for item: int in PRESENTS:
		if farm.can_give(who, item):
			lines.append(["%s   (have %d)" % [Items.NAMES[item], farm.get_count(item)], give.bind(item), true,
				func() -> bool: return true, item])
	return lines


static func goals(farm: FarmSim) -> String:
	var lines := PackedStringArray(["To do"])
	for goal in farm.get_goals():
		lines.append("- " + goal)
	if lines.size() == 1:
		lines.append("- Whatever Ben likes")
	return "\n".join(lines)


static func journal(farm: FarmSim) -> String:
	var lines := PackedStringArray(["People"])
	for who: String in TILES.values():
		if not is_met(farm, who):
			continue
		var level := farm.get_friend_level(who)
		var line := "%s: %s" % [name_of(who), LEVELS[level]]
		if level > 0:
			line += ", loves %s" % (Items.NAMES[farm.get_loved_present(who)] as String).to_lower()
		lines.append(line)
	if lines.size() == 1:
		lines.append("Nobody yet")
	return "\n".join(lines)
