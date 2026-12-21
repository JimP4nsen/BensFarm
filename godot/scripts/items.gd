class_name Items
extends RefCounted
## Names and pictures of the things Ben owns, by FarmSim.CARROT_SEED and so on.

const ICONS := preload("res://art/items.png")
const EGG_ICON := preload("res://art/egg.png")
const ORCHARD_ICONS := preload("res://art/orchard_items.png")
const PRESERVES_ICONS := preload("res://art/preserves.png")
const POTION_ICON := preload("res://art/health_potion.png")
const ICON := 32
const COIN := 9  ## the column of items.png after the things

const NAMES := ["Carrot seeds", "Cabbage seeds", "Pepper seeds", "Compost", "Carrots", "Cabbages", "Peppers", "Ore",
	"Pepper oil", "Wood", "Stone", "Eggs", "Apple sapling", "Apples", "Apple jam", "Pickled cabbage", "Health potions"]
## What the field tool can have in hand, and what Ben can use in the cellar (by WorldSim.FOOD_*).
const IN_HAND := [FarmSim.CARROT_SEED, FarmSim.CABBAGE_SEED, FarmSim.PEPPER_SEED, FarmSim.COMPOST]
const FOOD := [FarmSim.CARROT, FarmSim.PEPPER, FarmSim.OIL, FarmSim.HEALTH_POTION]
const FOOD_BUTTONS := [WorldSim.BUTTON_EAT_CARROT, WorldSim.BUTTON_EAT_PEPPER, WorldSim.BUTTON_OIL_BLADE,
	WorldSim.BUTTON_DRINK_POTION]
## By WorldSim.LOOT_*.
const LOOT := [FarmSim.ORE, FarmSim.COMPOST]


## What lies on the cellar floor, by what WorldSim.get_pickups says: loot, or food from a chest.
static func found(kind: int) -> int:
	return LOOT[kind] if kind < WorldSim.LOOT_COUNT else FOOD[kind - WorldSim.LOOT_COUNT]


static func region(column: int) -> Rect2:
	return Rect2(column * ICON, 0, ICON, ICON)


static func icon(column: int) -> Texture2D:
	if column == FarmSim.HEALTH_POTION:
		return POTION_ICON
	if column == FarmSim.EGG:
		return EGG_ICON
	var part := AtlasTexture.new()
	if column in [FarmSim.SAPLING, FarmSim.APPLE]:
		part.atlas = ORCHARD_ICONS
		part.region = region(column - FarmSim.SAPLING)
		return part
	if column in [FarmSim.APPLE_JAM, FarmSim.PICKLED_CABBAGE]:
		part.atlas = PRESERVES_ICONS
		part.region = region(column - FarmSim.APPLE_JAM)
		return part
	part.atlas = ICONS
	part.region = region(column)
	return part
