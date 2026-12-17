class_name Items
extends RefCounted
## Names and pictures of the things Ben owns, by FarmSim.CARROT_SEED and so on.

const ICONS := preload("res://art/items.png")
const ICON := 32
const COIN := 8  ## the column of items.png after the things

const NAMES := ["Carrot seeds", "Cabbage seeds", "Pepper seeds", "Compost", "Carrots", "Cabbages", "Peppers", "Ore"]
## What the field tool can have in hand, and what Ben eats in the cellar (by WorldSim.FOOD_*).
const IN_HAND := [FarmSim.CARROT_SEED, FarmSim.CABBAGE_SEED, FarmSim.PEPPER_SEED, FarmSim.COMPOST]
const FOOD := [FarmSim.CARROT, FarmSim.PEPPER]
const FOOD_BUTTONS := [WorldSim.BUTTON_EAT_CARROT, WorldSim.BUTTON_EAT_PEPPER]
## By WorldSim.LOOT_*.
const LOOT := [FarmSim.ORE, FarmSim.COMPOST]


static func region(column: int) -> Rect2:
	return Rect2(column * ICON, 0, ICON, ICON)


static func icon(column: int) -> AtlasTexture:
	var part := AtlasTexture.new()
	part.atlas = ICONS
	part.region = region(column)
	return part
