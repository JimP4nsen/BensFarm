class_name Items
extends RefCounted
## Names and pictures of the things Ben owns, by FarmSim.CARROT_SEED and so on.

const ICONS := preload("res://art/items.png")
const ICON := 32
const COIN := 9  ## the column of items.png after the things

const NAMES := ["Carrot seeds", "Cabbage seeds", "Pepper seeds", "Compost", "Carrots", "Cabbages", "Peppers", "Ore", "Pepper oil"]
## What the field tool can have in hand, and what Ben eats in the cellar (by WorldSim.FOOD_*); the pepper oil is
## used the same way, on the blade.
const IN_HAND := [FarmSim.CARROT_SEED, FarmSim.CABBAGE_SEED, FarmSim.PEPPER_SEED, FarmSim.COMPOST]
const FOOD := [FarmSim.CARROT, FarmSim.PEPPER, FarmSim.OIL]
const FOOD_BUTTONS := [WorldSim.BUTTON_EAT_CARROT, WorldSim.BUTTON_EAT_PEPPER, WorldSim.BUTTON_OIL_BLADE]
## By WorldSim.LOOT_*.
const LOOT := [FarmSim.ORE, FarmSim.COMPOST]


## What lies on the cellar floor, by what WorldSim.get_pickups says: loot, or food from a chest.
static func found(kind: int) -> int:
	return LOOT[kind] if kind < WorldSim.LOOT_COUNT else FOOD[kind - WorldSim.LOOT_COUNT]


static func region(column: int) -> Rect2:
	return Rect2(column * ICON, 0, ICON, ICON)


static func icon(column: int) -> AtlasTexture:
	var part := AtlasTexture.new()
	part.atlas = ICONS
	part.region = region(column)
	return part
