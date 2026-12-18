class_name Trade
extends RefCounted
## The lines of the menus at the market cart, at the anvil and of the bag, for PauseMenu.open().

const PACK := 5  # seeds bought at once
## By WorldSim.WEAPON_*.
const WEAPONS := ["Scythe", "Hammer", "Sword", "Spear"]
## What each does differently, by WorldSim.WEAPON_*: said when he picks it up in the training room and at the anvil.
const WEAPON_HINTS := [
	"quick, and wide",
	"slow, but what it hits flies",
	"strike just before they do, and their attack breaks off",
	"long and narrow: keep them at the tip, it hits harder",
]
## By WorldSim.SKILL_*: name, and what happens when the rope lands.
const SKILLS := [
	["No skill", "the rope only pulls"],
	["Blade", "a quick cut follows, at what he caught"],
	["Ward", "he lands braced: shoves back, stops the next blow"],
	["Wild", "roots come up and hold what is near"],
]
## By WorldSim.ACTIVE_*: the second skill of each branch, on R2.
const ACTIVES := [
	["Nothing", ""],
	["Counter", "stand ready: a blow is not taken, and answered with a cut"],
	["Bash", "a shove: what is in front loses its balance, a rolling cask too"],
	["Spores", "a cloud ahead: nothing in it can start an attack"],
]
const MONEY := -1  # for FarmSim.get_need()

var farm: FarmSim
var sfx: Sfx


func _init(the_farm: FarmSim, sounds: Sfx) -> void:
	farm = the_farm
	sfx = sounds


func money() -> String:
	return "%d coins" % farm.get_money()


func cart_title() -> String:
	return "Grete and Lo's cart     %s" % money()


func cart() -> Array:
	var lines := [["Leave", func() -> void: pass, true]]
	for seed_item: int in [FarmSim.CARROT_SEED, FarmSim.CABBAGE_SEED, FarmSim.PEPPER_SEED]:
		var price := farm.get_buy_price(seed_item, PACK)
		lines.append([
			func() -> String: return "Buy %d %s   -%d   (have %d)%s" % [PACK, Items.NAMES[seed_item].to_lower(), price,
				farm.get_count(seed_item), warning(MONEY, farm.get_money() - price)],
			func() -> void: _sound(farm.buy(seed_item, PACK), "coin"),
			false, func() -> bool: return farm.get_money() >= price, seed_item])
	for item: int in [FarmSim.CARROT, FarmSim.CABBAGE, FarmSim.PEPPER, FarmSim.COMPOST, FarmSim.ORE]:
		lines.append([_offer.bind(item),
			func() -> void: _sound(farm.sell(item, farm.get_sell_offer(item)), "coin"),
			false, func() -> bool: return farm.get_sell_offer(item) > 0, item])
	return lines


func _offer(item: int) -> String:
	var count := farm.get_sell_offer(item)
	var thing: String = Items.NAMES[item].to_lower()
	if count == 0:
		return "No %s to sell" % thing
	var kept := farm.get_count(item) - count
	return "Sell %d %s   +%d%s%s" % [count, thing, farm.get_sell_price(item, count), "   (keep %d)" % kept if kept else "",
			warning(item, kept)]


## What is wrong with keeping only `left` of an item (MONEY: coins), for the end of a line; empty if nothing.
## Errands come first (the story's `need` lines), then the last food for the cellar.
func warning(item: int, left: int) -> String:
	var need := farm.get_need(item)
	if left < need[0]:
		return "   short for %s" % need[1]
	if item in [FarmSim.CARROT, FarmSim.PEPPER] and left == 0 and farm.has_well():
		return "   no food for the cellar"
	return ""


func anvil_title() -> String:
	return "Marta's anvil     %s     %d ore" % [money(), farm.get_count(FarmSim.ORE)]


func anvil() -> Array:
	var lines := [
		["Leave", func() -> void: pass, true],
		[func() -> String:
			var price := farm.get_upgrade_price()
			if price == Vector2i.ZERO:
				return "%s cannot get any better" % weapons() if _owned().size() > 1 \
					else "The scythe cannot get any better"
			return "%s +%d   %d ore, %d coins" % [weapons(), farm.get_weapon() + 1, price.x, price.y],
		func() -> void: _sound(farm.upgrade_weapon(), "upgrade"), false, can_upgrade, FarmSim.ORE],
	]
	# Once she has lent the hammer she forges the others; each one only once.
	for weapon in WorldSim.WEAPON_COUNT:
		if farm.get_forge_price(weapon) == Vector2i.ZERO:
			continue
		lines.append([func() -> String:
			var price := farm.get_forge_price(weapon)
			if price == Vector2i.ZERO:
				return "%s: forged" % WEAPONS[weapon]
			return "Forge a %s   %d ore, %d coins   (%s)" % [WEAPONS[weapon].to_lower(), price.x, price.y,
				WEAPON_HINTS[weapon]],
		func() -> void: _sound(farm.forge_weapon(weapon), "upgrade"), false, can_forge.bind(weapon), FarmSim.ORE])
	return lines


func can_upgrade() -> bool:
	var price := farm.get_upgrade_price()
	return price != Vector2i.ZERO and farm.get_count(FarmSim.ORE) >= price.x and farm.get_money() >= price.y


func can_forge(weapon: int) -> bool:
	var price := farm.get_forge_price(weapon)
	return price != Vector2i.ZERO and farm.get_count(FarmSim.ORE) >= price.x and farm.get_money() >= price.y


## The weapons Ben has, by WorldSim.WEAPON_*.
func _owned() -> Array:
	return range(WorldSim.WEAPON_COUNT).filter(func(weapon: int) -> bool: return farm.has_weapon(weapon))


## What Marta works on: everything Ben has, for the level counts for all of it.
func weapons() -> String:
	var names: Array = _owned().map(func(weapon: int) -> String: return WEAPONS[weapon].to_lower())
	var text: String = names[0] if names.size() == 1 else ", ".join(names.slice(0, -1)) + " and " + names[-1]
	return text[0].to_upper() + text.substr(1)


func weapon_name(weapon: int) -> String:
	return WEAPONS[weapon] + (" +%d" % farm.get_weapon() if farm.get_weapon() else "")


func bag_title() -> String:
	var lines := [money(), weapon_name(farm.get_held_weapon()), level()]
	for item in FarmSim.ITEM_COUNT:
		if farm.get_count(item):
			lines.append("%s: %d" % [Items.NAMES[item], farm.get_count(item)])
	return "\n".join(lines)


## Ben's level of experience, and how far he is towards the next.
func level() -> String:
	var progress := farm.get_level_progress()
	if progress.y == 0:
		return "Level %d" % (farm.get_level() + 1)
	return "Level %d   %d/%d to the next" % [farm.get_level() + 1, progress.x, progress.y]


## The lines of the bag: the skills, and once Marta has lent the hammer, which weapon he takes along.
func bag(open_skills: Callable) -> Array:
	var lines := [["Close", func() -> void: pass, true]]
	var points := farm.get_skill_points()
	if points > 0:
		lines.append(["Choose a skill  (%d point%s)" % [points, "" if points == 1 else "s"], open_skills, true])
	elif farm.get_skill() != WorldSim.SKILL_NONE or farm.get_active() != WorldSim.ACTIVE_NONE:
		var on := []
		if farm.get_skill() != WorldSim.SKILL_NONE:
			on.append("Rope: %s" % SKILLS[farm.get_skill()][0])
		if farm.get_active() != WorldSim.ACTIVE_NONE:
			on.append("R2: %s" % ACTIVES[farm.get_active()][0])
		lines.append(["   ".join(on), open_skills, true])
	var owned := _owned()
	if owned.size() < 2:
		return lines  # only the scythe: nothing to choose
	for weapon: int in owned:
		lines.append([func() -> String:
			return ("> Takes the %s along" if farm.get_held_weapon() == weapon else "Take the %s along instead") \
				% WEAPONS[weapon].to_lower(),
			func() -> void: _sound(farm.hold_weapon(weapon), "pickup"), false,
			func() -> bool: return farm.get_held_weapon() != weapon])
	return lines


func skills_title() -> String:
	var points := farm.get_skill_points()
	var text := "%s     %d skill point%s\nOne for each level of experience. Try each skill at the banner in the training room" \
			% [level(), points, "" if points == 1 else "s"]
	if farm.get_skill() != WorldSim.SKILL_NONE or farm.get_active() != WorldSim.ACTIVE_NONE:
		text += "\nDr. Aas can make Ben forget them, for a price"
	return text


## Every skill of both buttons: learned ones can be put on their button, the others learned with a point.
## A learned one stays until Dr. Aas takes it back.
func skills() -> Array:
	var lines := [["Close", func() -> void: pass, true]]
	for skill in range(1, WorldSim.SKILL_COUNT):
		lines.append([
			func() -> String: return _skill_line("Rope", SKILLS[skill], farm.knows_skill(skill), farm.get_skill() == skill),
			_choose_skill.bind(skill), false, func() -> bool: return farm.knows_skill(skill) or farm.get_skill_points() > 0])
	for active in range(1, WorldSim.ACTIVE_COUNT):
		lines.append([
			func() -> String: return _skill_line("R2", ACTIVES[active], farm.knows_active(active), farm.get_active() == active),
			_choose_active.bind(active), false, func() -> bool: return farm.knows_active(active) or farm.get_skill_points() > 0])
	return lines


func _choose_skill(skill: int) -> void:
	if farm.knows_skill(skill):
		_sound(farm.use_skill(skill), "pickup")
	else:
		_sound(farm.learn_skill(skill), "upgrade")


func _choose_active(active: int) -> void:
	if farm.knows_active(active):
		_sound(farm.use_active(active), "pickup")
	else:
		_sound(farm.learn_active(active), "upgrade")


## "> " on the button, learned, or to learn for a point.
func _skill_line(button: String, skill: Array, known: bool, used: bool) -> String:
	if used:
		return "> %s %s: %s" % [button, skill[0], skill[1]]
	if known:
		return "%s %s: %s   (put it on)" % [button, skill[0], skill[1]]
	return "Learn %s %s: %s" % [button, skill[0], skill[1]]


## What to work towards when the story has nothing to do, for the corner of the screen.
func goal() -> String:
	var price := farm.get_upgrade_price()
	return "" if price == Vector2i.ZERO else "Next: %s +%d, %d/%d ore, %d coins" % [weapons().to_lower(),
			farm.get_weapon() + 1, farm.get_count(FarmSim.ORE), price.x, price.y]


func _sound(worked: bool, sound: String) -> void:
	sfx.play(sound if worked else "refuse", 0.0)
