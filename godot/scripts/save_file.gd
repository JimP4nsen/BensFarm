class_name SaveFile
extends RefCounted
## The saved game on the disk, with the one before it as a backup. The text comes from FarmSim.

var path := "user://farm.save"  ## the smoke test points this elsewhere


func write(text: String) -> bool:
	# First beside it: a crash while writing must not cost the old one.
	var file := FileAccess.open(path + ".new", FileAccess.WRITE)
	if file == null:
		push_error("cannot save: %s" % error_string(FileAccess.get_open_error()))
		return false
	file.store_string(text)
	var problem := file.get_error()
	file.close()
	if problem != OK:
		push_error("cannot save: %s" % error_string(problem))
		return false
	if FileAccess.file_exists(path):
		DirAccess.rename_absolute(path, path + ".bak")
	return DirAccess.rename_absolute(path + ".new", path) == OK


## Loads the newest readable save into the farm. Returns false if a new game has to start.
func read(farm: FarmSim, map: String) -> bool:
	for candidate: String in [path, path + ".bak"]:
		if not FileAccess.file_exists(candidate):
			continue
		var problem := farm.load_save(FileAccess.get_file_as_string(candidate), map)
		if problem == "":
			return true
		push_warning("%s: %s" % [candidate, problem])
		# Saving would overwrite it: keep it, perhaps it can be rescued.
		DirAccess.copy_absolute(candidate, candidate + ".broken")
	return false


func remove() -> void:
	for ending in ["", ".bak", ".new", ".broken", ".bak.broken", DebugMenu.ENDING]:
		if FileAccess.file_exists(path + ending):
			DirAccess.remove_absolute(path + ending)
