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
## The special attack of each weapon, by WorldSim.WEAPON_*: name, and what it does. Learned by fighting with it.
const SPECIALS := [
	["Whirlwind", "he spins, cutting all round, and can walk with it"],
	["Earthquake", "the floor cracks in a line, and what stands on it is flung"],
	["Flurry", "three quick cuts that break any attack, and any lid"],
	["Vault", "a leap over what is in front, then a thrust at its back"],
]
## By WorldSim.SKILL_*: name, and what happens when the rope lands.
const SKILLS := [
	["No skill", "the rope only pulls"],
	["Blade", "a quick cut follows, at what he caught"],
	["Ward", "he lands braced: shoves back, stops the next blow"],
	["Wild", "roots come up and hold what is near"],
]
## By WorldSim.ACTIVE_*: the moves of each branch, on R2, L1 or L2.
const ACTIVES := [
	["Nothing", ""],
	["Counter", "stand ready: a blow is not taken, and answered with a cut"],
	["Bash", "a shove: what is in front loses its balance, a rolling cask too"],
	["Spores", "a cloud ahead: nothing in it can start an attack"],
	["Bleed", "a quick notch: the wound bleeds for a while"],
	["Thorns", "for a while, whoever strikes him is pricked and shoved off"],
	["Seedling", "plants a sprout that bites what comes near"],
]
## Rank 2, by WorldSim.SKILL_* and ACTIVE_*: variant A, then B, each a name and what it changes.
const SKILL_VARIANTS := [
	[],
	[["Double cut", "a second cut follows"], ["Wide cut", "it cuts all round"]],
	[["Long guard", "the guard holds twice as long"], ["Wide shove", "further, and what it shoves reels"]],
	[["Deep roots", "they hold twice as long"], ["Wide roots", "they come up further out"]],
]
const ACTIVE_VARIANTS := [
	[],
	[["Riposte", "two cuts answer"], ["Patience", "he stands ready twice as long"]],
	[["Charge", "he runs in further, safe, and it hits harder"], ["Ring", "all round him"]],
	[["Thick cloud", "it is wider"], ["Lingering", "it stays twice as long"]],
	[["Deep wound", "it bleeds twice as long"], ["Spreading", "when one falls, those close to it bleed"]],
	[["Bark", "the blows cost him half"], ["Bramble", "it also pricks whoever stands close"]],
	[["Quick", "it bites twice as often"], ["Old growth", "it lives twice as long"]],
]
const SLOT_NAMES := ["R2", "L1", "L2"]
const RANK := ["", " II A", " II B"]  # by WorldSim.VARIANT_*
const MONEY := -1  # for FarmSim.get_need()

var farm: FarmSim
var sfx: Sfx
## Opens a page of lines in the menu: (lines, title). Set by main; the skills' pages go back and forth with it.
var open_menu: Callable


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
	var lines := [money(), weapon_name(farm.get_held_weapon()), special(farm.get_held_weapon()), level()]
	for item in FarmSim.ITEM_COUNT:
		if farm.get_count(item):
			lines.append("%s: %d" % [Items.NAMES[item], farm.get_count(item)])
	return "\n".join(lines)


## The special of a weapon: how to make it once learned, else how far he has come with that weapon.
func special(weapon: int) -> String:
	var named: Array = SPECIALS[weapon]
	if farm.knows_special(weapon):
		return "%s: once the bar is full, hold the heavy attack a moment longer" % named[0]
	var share := mini(99, farm.get_mastery(weapon) * 100 / farm.get_special_mastery())
	return "%s: %d%% learned. Fight with the %s to learn it" % [named[0], share, WEAPONS[weapon].to_lower()]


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
	elif farm.get_skill() != WorldSim.SKILL_NONE or farm.get_slots() != PackedInt32Array([0, 0, 0]):
		var on := []
		if farm.get_skill() != WorldSim.SKILL_NONE:
			on.append("Rope: %s" % SKILLS[farm.get_skill()][0])
		var slots := farm.get_slots()
		for slot in slots.size():
			if slots[slot] != WorldSim.ACTIVE_NONE:
				on.append("%s: %s" % [SLOT_NAMES[slot], ACTIVES[slots[slot]][0]])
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
	var text := "%s     %d skill point%s\nOne for each level of experience. A second point in a skill: rank 2, and a choice of two" \
			% [level(), points, "" if points == 1 else "s"]
	text += "\nTry them at the banner in the training room"
	if farm.get_skill() != WorldSim.SKILL_NONE or farm.get_slots() != PackedInt32Array([0, 0, 0]):
		text += ". Dr. Aas can make Ben forget them"
	return text


## Every skill, the rope's three and the six moves, each with where it is and its rank. Choosing one opens its page.
func skills() -> Array:
	var lines := [["Close", func() -> void: pass, true]]
	for skill in range(1, WorldSim.SKILL_COUNT):
		lines.append([_summary.bind(false, skill), func() -> void: open_menu.call(skill_page(skill), _page_title.bind(false, skill)), false])
	for active in range(1, WorldSim.ACTIVE_COUNT):
		lines.append([_summary.bind(true, active), func() -> void: open_menu.call(move_page(active), _page_title.bind(true, active)), false])
	return lines


## The line of a skill in the list: "R2  Bash II A: Charge", "Learn Bleed: ...", or "Bleed  (in the bag)".
func _summary(move: bool, id: int) -> String:
	var name: String = (ACTIVES if move else SKILLS)[id][0]
	if not _knows(move, id):
		return "Learn %s%s: %s" % ["" if move else "Rope ", name, (ACTIVES if move else SKILLS)[id][1]]
	var variant := _variant(move, id)
	var text: String = name + RANK[variant]
	if variant != WorldSim.VARIANT_NONE:
		text += ": " + (ACTIVE_VARIANTS if move else SKILL_VARIANTS)[id][variant - 1][0]
	var slot := _slot_of(id) if move else (0 if farm.get_skill() == id else -1)
	if slot < 0:
		return text + "   (in the bag)"
	return "> %s  %s" % [SLOT_NAMES[slot] if move else "Rope", text]


func _page_title(move: bool, id: int) -> String:
	var skill: Array = (ACTIVES if move else SKILLS)[id]
	var points := farm.get_skill_points()
	return "%s: %s\n%d skill point%s" % [skill[0], skill[1], points, "" if points == 1 else "s"]


## The page of one of the rope's skills: learn it, put it on the rope, rank 2.
func skill_page(skill: int) -> Array:
	var lines := _page_start(false, skill)
	lines.append([func() -> String: return "> On the rope" if farm.get_skill() == skill else "Put it on the rope",
		func() -> void: _sound(farm.use_skill(skill), "pickup"), false,
		func() -> bool: return farm.knows_skill(skill) and farm.get_skill() != skill])
	return lines + _variant_lines(false, skill)


## The page of a move: learn it, put it on R2, L1 or L2, rank 2.
func move_page(active: int) -> Array:
	var lines := _page_start(true, active)
	for slot in WorldSim.SLOTS:
		lines.append([func() -> String:
			var on := farm.get_slots()[slot]
			if on == active:
				return "> On " + SLOT_NAMES[slot]
			if on == WorldSim.ACTIVE_NONE:
				return "Put it on " + SLOT_NAMES[slot]
			var swaps := _slot_of(active) >= 0  # from another button, they change places
			return "Put it on %s  (%s %s)" % [SLOT_NAMES[slot], "swaps with" if swaps else "instead of", ACTIVES[on][0]],
			func() -> void: _sound(farm.put_active(active, slot), "pickup"), false,
			func() -> bool: return farm.knows_active(active) and farm.get_slots()[slot] != active])
	return lines + _variant_lines(true, active)


func _page_start(move: bool, id: int) -> Array:
	return [
		["Back", func() -> void: open_menu.call(skills(), skills_title), false],
		[func() -> String: return "Learned" if _knows(move, id) else "Learn it  (a point)",
			func() -> void: _sound(farm.learn_active(id) if move else farm.learn_skill(id), "upgrade"), false,
			func() -> bool: return not _knows(move, id) and farm.get_skill_points() > 0],
	]


## Rank 2: the first choice costs a point, then they swap for free.
func _variant_lines(move: bool, id: int) -> Array:
	var lines := []
	for variant in [WorldSim.VARIANT_A, WorldSim.VARIANT_B]:
		var named: Array = (ACTIVE_VARIANTS if move else SKILL_VARIANTS)[id][variant - 1]
		lines.append([func() -> String:
			var now := _variant(move, id)
			var text := "Rank 2 %s: %s, %s" % ["AB"[variant - 1], named[0], named[1]]
			if now == variant:
				return "> " + text
			return text + ("   (swap, free)" if now != WorldSim.VARIANT_NONE else "   (a point)"),
			func() -> void:
				var free := _variant(move, id) != WorldSim.VARIANT_NONE
				var done := farm.choose_active_variant(id, variant) if move else farm.choose_skill_variant(id, variant)
				_sound(done, "pickup" if free else "upgrade"), false,
			func() -> bool:
				var now := _variant(move, id)
				return _knows(move, id) and now != variant and (now != WorldSim.VARIANT_NONE or farm.get_skill_points() > 0)])
	return lines


func _knows(move: bool, id: int) -> bool:
	return farm.knows_active(id) if move else farm.knows_skill(id)


func _variant(move: bool, id: int) -> int:
	return farm.get_active_variant(id) if move else farm.get_skill_variant(id)


func _slot_of(active: int) -> int:
	return farm.get_slots().find(active)


## The banner in the training room: his own skills, or any one skill at rank 1 or a variant, for free.
## choose(skill, active, variant) starts the training with it; with -1 everywhere, with his own.
func tries(choose: Callable) -> Array:
	var lines := [["His own skills", choose.bind(-1, -1, -1), true]]
	for skill in range(1, WorldSim.SKILL_COUNT):
		lines.append(["Rope " + SKILLS[skill][0], func() -> void: open_menu.call(_try_page(choose, skill, 0), "Try " + SKILLS[skill][0]), false])
	for active in range(1, WorldSim.ACTIVE_COUNT):
		lines.append([ACTIVES[active][0], func() -> void: open_menu.call(_try_page(choose, 0, active), "Try " + ACTIVES[active][0]), false])
	return lines


func _try_page(choose: Callable, skill: int, active: int) -> Array:
	var named: Array = ACTIVE_VARIANTS[active] if active else SKILL_VARIANTS[skill]
	var lines := [["Rank 1", choose.bind(skill, active, WorldSim.VARIANT_NONE), true]]
	for variant in [WorldSim.VARIANT_A, WorldSim.VARIANT_B]:
		lines.append(["Rank 2 %s: %s, %s" % ["AB"[variant - 1], named[variant - 1][0], named[variant - 1][1]],
				choose.bind(skill, active, variant), true])
	return lines


## What to work towards when the story has nothing to do, for the corner of the screen.
func goal() -> String:
	var price := farm.get_upgrade_price()
	return "" if price == Vector2i.ZERO else "Next: %s +%d, %d/%d ore, %d coins" % [weapons().to_lower(),
			farm.get_weapon() + 1, farm.get_count(FarmSim.ORE), price.x, price.y]


func _sound(worked: bool, sound: String) -> void:
	sfx.play(sound if worked else "refuse", 0.0)
