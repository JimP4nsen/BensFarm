class_name Settings
extends RefCounted
## The player's switches, kept in user://settings.cfg.

const SECTION := "game"

var path := "user://settings.cfg"  ## the smoke test points this elsewhere
var vibration := true
var shake := true
var sound := true
var lights := true  ## light from fire and lamps, and shadows
var nintendo_labels := OS.get_name() == "Android"


func load_file() -> void:
	var config := ConfigFile.new()
	if config.load(path) != OK:
		return
	vibration = config.get_value(SECTION, "vibration", vibration)
	shake = config.get_value(SECTION, "shake", shake)
	sound = config.get_value(SECTION, "sound", sound)
	lights = config.get_value(SECTION, "lights", lights)
	nintendo_labels = config.get_value(SECTION, "nintendo_labels", nintendo_labels)


func save_file() -> void:
	var config := ConfigFile.new()
	for key in ["vibration", "shake", "sound", "lights", "nintendo_labels"]:
		config.set_value(SECTION, key, get(key))
	config.save(path)
