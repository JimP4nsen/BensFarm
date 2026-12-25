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
## The second one, learned later. The bag chooses which of the two a full bar makes.
const SECONDS := [
	["Reaping arc", "one wide cut that pulls them in, and reaches round a lid"],
	["Hammer throw", "it flies out and back, and flings what it meets"],
	["Dash cut", "straight through them, and the cut opens behind him"],
	["Skewer", "a run that carries one along, and pins it to a wall"],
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
const EMBER := "a combo's last swing sets them alight"
const SLOT_NAMES := ["R2", "L1", "L2"]
const RANK := ["", " II A", " II B"]  # by WorldSim.VARIANT_*
const MONEY := -1  # for FarmSim.get_need()

var farm: FarmSim
var sfx: Sfx
## Opens a page of lines in the menu: (lines, title). Set by main.
var open_menu: Callable
## Shows the skill tree again: "Back" on a skill's page. Set by main.
var open_tree: Callable


func _init(the_farm: FarmSim, sounds: Sfx) -> void:
	farm = the_farm
	sfx = sounds


func money() -> String:
	return "%d coins" % farm.get_money()


func cart_title() -> String:
	return "Grete and Lo's cart     %s" % money()


func cart(open_orchard: Callable, open_season: Callable) -> Array:
	var lines := [["Leave", func() -> void: pass, true]]
	for seed_item: int in [FarmSim.CARROT_SEED, FarmSim.CABBAGE_SEED, FarmSim.PEPPER_SEED]:
		lines.append(_seed_line(seed_item))
	for item: int in [FarmSim.CARROT, FarmSim.CABBAGE, FarmSim.PEPPER, FarmSim.COMPOST, FarmSim.ORE]:
		lines.append(_sell_line(item))
	lines.append(["%s seeds and crops" % Items.SEASONS[farm.get_season()], open_season, false])
	lines.append(["Orchard goods and preserves", open_orchard, false])
	return lines


func _seed_line(seed_item: int) -> Array:
	var price := farm.get_buy_price(seed_item, PACK)
	return [
		func() -> String: return "Buy %d %s   -%d   (have %d)%s" % [PACK, Items.NAMES[seed_item].to_lower(), price,
			farm.get_count(seed_item), warning(MONEY, farm.get_money() - price)],
		func() -> void: _sound(farm.buy(seed_item, PACK), "coin"),
		false, func() -> bool: return farm.get_money() >= price, seed_item]


## What is sown in this season, and its harvest. What was harvested in the others is on a page of its own.
func season(back: Callable, open_others: Callable) -> Array:
	var lines := [["Back to the cart", back, false]]
	var crops := farm.get_season_crops(farm.get_season())
	for i in range(0, crops.size(), 2):
		lines.append(_seed_line(crops[i]))
	for i in range(0, crops.size(), 2):
		lines.append(_sell_line(crops[i + 1]))
	lines.append(["Crops of the other seasons", open_others, false])
	return lines


func other_seasons(back: Callable) -> Array:
	var lines := [["Back", back, false]]
	for season_id in FarmSim.SEASON_COUNT:
		if season_id != farm.get_season():
			var crops := farm.get_season_crops(season_id)
			for i in range(0, crops.size(), 2):
				lines.append(_sell_line(crops[i + 1]))
	return lines


func orchard(back: Callable) -> Array:
	return [
		["Back to the cart", back, false],
		[func() -> String: return "Buy an apple sapling   -%d" % farm.get_buy_price(FarmSim.SAPLING, 1),
			func() -> void: _sound(farm.buy(FarmSim.SAPLING, 1), "coin"),
			false, func() -> bool: return farm.get_money() >= farm.get_buy_price(FarmSim.SAPLING, 1), FarmSim.SAPLING],
		_sell_line(FarmSim.APPLE),
		_sell_line(FarmSim.APPLE_JAM),
		_sell_line(FarmSim.PICKLED_CABBAGE),
		_sell_line(FarmSim.STRAWBERRY_JAM),
		_sell_line(FarmSim.PICKLED_CUCUMBER),
		_sell_line(FarmSim.EGG),
	]


func _sell_line(item: int) -> Array:
	return [_offer.bind(item), func() -> void: _sound(farm.sell(item, farm.get_sell_offer(item)), "coin"),
		false, func() -> bool: return farm.get_sell_offer(item) > 0, item]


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


func anvil_title(at_home := false) -> String:
	return "%s     %s     %d ore" % ["Your forge" if at_home else "Marta's anvil", money(), farm.get_count(FarmSim.ORE)]


## At home he can make his weapons better; forging new ones stays Marta's work.
func anvil(at_home := false) -> Array:
	var lines := [
		["Leave", func() -> void: pass, true],
		[func() -> String:
			var price := farm.get_upgrade_price()
			if price == Vector2i.ZERO:
				return "%s cannot get any better" % weapons() if _owned().size() > 1 \
					else "The scythe cannot get any better"
			return "%s +%d  (+%d%% damage)   %d ore, %d coins" % [weapons(), farm.get_weapon() + 1, farm.get_upgrade_gain(),
				price.x, price.y],
		func() -> void: _sound(farm.upgrade_weapon(), "upgrade"), false, can_upgrade, FarmSim.ORE],
	]
	# Once she has lent the hammer she forges the others; each one only once.
	for weapon in WorldSim.WEAPON_COUNT:
		if at_home or farm.get_forge_price(weapon) == Vector2i.ZERO:
			continue
		lines.append([func() -> String:
			var price := farm.get_forge_price(weapon)
			if price == Vector2i.ZERO:
				return "%s: forged" % WEAPONS[weapon]
			return "Forge a %s   %d ore, %d coins   (%s)" % [WEAPONS[weapon].to_lower(), price.x, price.y,
				WEAPON_HINTS[weapon]],
		func() -> void: _sound(farm.forge_weapon(weapon), "upgrade"), false, can_forge.bind(weapon), FarmSim.ORE])
	if not at_home:
		lines.append([func() -> String:
			var price := farm.get_rune_price()
			if farm.has_ember():
				return "Ember rune: %s" % EMBER
			if price == Vector2i.ZERO:
				return "Ember rune: Marta cuts it into weapons from +3 on"
			return "Cut the ember rune   %d ore, %d coins   (%s)" % [price.x, price.y, EMBER],
		func() -> void: _sound(farm.carve_rune(), "upgrade"), false, can_carve, FarmSim.ORE])
	return lines


func can_upgrade() -> bool:
	var price := farm.get_upgrade_price()
	return price != Vector2i.ZERO and farm.get_count(FarmSim.ORE) >= price.x and farm.get_money() >= price.y


func can_carve() -> bool:
	var price := farm.get_rune_price()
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
	var lines := ["%s     %s     %s" % [money(), weapon_name(farm.get_held_weapon()) + (" with the ember rune" if farm.has_ember() else ""), level()], special(farm.get_held_weapon())]
	var row := PackedStringArray()
	var kinds := range(FarmSim.ITEM_COUNT).filter(func(item: int) -> bool: return farm.get_count(item) > 0).size()
	var full := kinds > 12  # then the lines are longer and the seeds one entry, so the bag fits on the screen
	var columns := 5 if kinds > 24 else 4 if full else 2
	var seeds := 0
	for item in FarmSim.ITEM_COUNT:
		if full and _is_seed(item):
			seeds += farm.get_count(item)
		elif farm.get_count(item):
			row.append("%s: %d" % [Items.NAMES[item], farm.get_count(item)])
			if row.size() == columns:
				lines.append("     ".join(row))
				row.clear()
	if seeds > 0:
		row.append("Seeds: %d" % seeds)
	if not row.is_empty():
		lines.append("     ".join(row))
	return "\n".join(lines)


func _is_seed(item: int) -> bool:
	return item <= FarmSim.PEPPER_SEED or (item >= FarmSim.RADISH_SEED and item < FarmSim.RADISH)


## The special of a weapon: how to make it once learned, else how far he has come with that weapon.
func special(weapon: int) -> String:
	if not farm.knows_special(weapon):
		return _learning(SPECIALS[weapon], weapon, farm.get_special_mastery())
	var text := "%s: once the bar is full, hold the heavy attack a moment longer" % special_of(weapon, farm.uses_second(weapon))[0]
	return text if farm.knows_second(weapon) else text + "\n" + _learning(SECONDS[weapon], weapon, farm.get_second_mastery())


static func special_of(weapon: int, second: bool) -> Array:
	return (SECONDS if second else SPECIALS)[weapon]


func _learning(named: Array, weapon: int, needed: int) -> String:
	return "%s: %d%% learned. Fight with the %s to learn it" % [named[0], mini(99, farm.get_mastery(weapon) * 100 / needed),
			WEAPONS[weapon].to_lower()]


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
	if farm.knows_second(farm.get_held_weapon()):
		lines.append([func() -> String:
			var named := special_of(farm.get_held_weapon(), farm.uses_second(farm.get_held_weapon()))
			return "Special: %s, %s" % named,
			func() -> void:
				var weapon := farm.get_held_weapon()
				_sound(farm.choose_special(weapon, not farm.uses_second(weapon)), "pickup"), false,
			func() -> bool: return farm.knows_second(farm.get_held_weapon())])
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


## The title of a skill's page. The skills themselves are shown as a tree (SkillTree); choosing one opens its page.
func page_title(move: bool, id: int) -> String:
	var skill: Array = (ACTIVES if move else SKILLS)[id]
	var points := farm.get_skill_points()
	var text := "%s: %s\n%d skill point%s" % [skill[0], skill[1], points, "" if points == 1 else "s"]
	if _knows(move, id):
		text += ". Dr. Aas can make Ben forget his skills"
	return text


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
		["Back", open_tree, true],
		[func() -> String:
			if _knows(move, id):
				return "Learned"
			if move and not farm.is_unlocked(id):
				return "Learn %s first: it grows from there" % needs(id)
			return "Learn it  (a point)",
			func() -> void: _sound(farm.learn_active(id) if move else farm.learn_skill(id), "upgrade"), false,
			func() -> bool: return not _knows(move, id) and farm.get_skill_points() > 0 and (not move or farm.is_unlocked(id))],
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


## What a move grows from on the skill tree (bf::Farm::needs): its branch's rope skill, or the branch's first move.
static func needs(active: int) -> String:
	if active <= 3:
		return "Rope " + SKILLS[active][0]
	return ACTIVES[active - 3][0]


func _knows(move: bool, id: int) -> bool:
	return farm.knows_active(id) if move else farm.knows_skill(id)


func _variant(move: bool, id: int) -> int:
	return farm.get_active_variant(id) if move else farm.get_skill_variant(id)


func _slot_of(active: int) -> int:
	return farm.get_slots().find(active)


## The banner in the training room: his own skills, or any one skill at rank 1 or a variant, for free.
## choose(skill, active, variant) starts the training with it; with -1 everywhere, with his own.
## other: the line for the weapon's other special.
func tries(choose: Callable, other: Array) -> Array:
	var lines := [["His own skills", choose.bind(-1, -1, -1), true], other]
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
	if price == Vector2i.ZERO:
		price = farm.get_rune_price()
		return "" if price == Vector2i.ZERO else "Next: the ember rune, %d/%d ore, %d coins" % [farm.get_count(FarmSim.ORE),
				price.x, price.y]
	return "Next: %s +%d, %d/%d ore, %d coins" % [weapons().to_lower(), farm.get_weapon() + 1, farm.get_count(FarmSim.ORE),
			price.x, price.y]


## Shown below the story's goal, so that it does not hide what he can already afford.
func affordable() -> String:
	if can_upgrade():
		return "Enough for +%d at the anvil: +%d%% damage" % [farm.get_weapon() + 1, farm.get_upgrade_gain()]
	return "Enough for the ember rune at Marta's anvil" if can_carve() else ""


func _sound(worked: bool, sound: String) -> void:
	sfx.play(sound if worked else "refuse", 0.0)
