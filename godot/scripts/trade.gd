class_name Trade
extends RefCounted
## The lines of the menus at the market cart, at the anvil and of the bag, for PauseMenu.open().

const PACK := 5  # seeds bought at once
## By WorldSim.WEAPON_*.
const WEAPONS := ["Scythe", "Hammer"]
## By WorldSim.SKILL_*: name, and what happens when the rope lands.
const SKILLS := [
	["No skill", "the rope only pulls"],
	["Blade", "a quick cut follows, at what he caught"],
	["Ward", "he lands braced: shoves back, stops the next blow"],
	["Wild", "roots come up and hold what is near"],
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
	return [
		["Leave", func() -> void: pass, true],
		[func() -> String:
			var price := farm.get_upgrade_price()
			if price == Vector2i.ZERO:
				return "Scythe and hammer cannot get any better" if weapons() != "Scythe" \
					else "The scythe cannot get any better"
			return "%s +%d   %d ore, %d coins" % [weapons(), farm.get_weapon() + 1, price.x, price.y],
		func() -> void: _sound(farm.upgrade_weapon(), "upgrade"), false, can_upgrade, FarmSim.ORE],
	]


func can_upgrade() -> bool:
	var price := farm.get_upgrade_price()
	return price != Vector2i.ZERO and farm.get_count(FarmSim.ORE) >= price.x and farm.get_money() >= price.y


## What Marta works on: everything Ben has, for the level counts for all of it.
func weapons() -> String:
	return "Scythe and hammer" if farm.has_weapon(WorldSim.WEAPON_HAMMER) else "Scythe"


func weapon_name(weapon: int) -> String:
	return WEAPONS[weapon] + (" +%d" % farm.get_weapon() if farm.get_weapon() else "")


func bag_title() -> String:
	var lines := [money(), weapon_name(farm.get_held_weapon())]
	for item in FarmSim.ITEM_COUNT:
		if farm.get_count(item):
			lines.append("%s: %d" % [Items.NAMES[item], farm.get_count(item)])
	return "\n".join(lines)


## The lines of the bag: once Marta has lent the hammer, which of the two he takes along; the skill point.
func bag(open_skills: Callable) -> Array:
	var lines := [["Close", func() -> void: pass, true]]
	if farm.get_skill_points() > 0:
		lines.append(["Choose a skill  (1 point)", open_skills, true])
	elif farm.get_skill() != WorldSim.SKILL_NONE:
		lines.append(["Rope: %s" % SKILLS[farm.get_skill()][0], open_skills, true])
	if farm.has_weapon(WorldSim.WEAPON_HAMMER):
		lines.append([func() -> String: return "Take the %s along instead" % WEAPONS[1 - farm.get_held_weapon()].to_lower(),
			func() -> void: _sound(farm.hold_weapon(1 - farm.get_held_weapon()), "pickup"), false])
	return lines


func skills_title() -> String:
	var text := "When the rope lands...\nTry each at the banner in the training room"
	if farm.get_skill_points() == 0:
		text += "\nDr. Aas can make Ben forget one, for a price"
	return text


## The three choices for the first point. Chosen, one stays until Dr. Aas takes it back.
func skills() -> Array:
	var lines := [["Close", func() -> void: pass, true]]
	for skill in range(1, WorldSim.SKILL_COUNT):
		lines.append([
			func() -> String: return ("%s: %s" if farm.get_skill() != skill else "> %s: %s") % SKILLS[skill],
			func() -> void: _sound(farm.learn_skill(skill), "upgrade"),
			true, func() -> bool: return farm.get_skill_points() > 0])
	return lines


## What to work towards when the story has nothing to do, for the corner of the screen.
func goal() -> String:
	var price := farm.get_upgrade_price()
	return "" if price == Vector2i.ZERO else "Next: %s +%d, %d/%d ore, %d coins" % [weapons().to_lower(),
			farm.get_weapon() + 1, farm.get_count(FarmSim.ORE), price.x, price.y]


func _sound(worked: bool, sound: String) -> void:
	sfx.play(sound if worked else "refuse", 0.0)
