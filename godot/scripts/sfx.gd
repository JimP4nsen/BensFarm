class_name Sfx
extends Node
## Sound effects: play("hit"). The files are godot/sounds/<name>.wav (tools/audio/make_sounds.py).
## A few players take turns, so quick sounds overlap. Silent when headless.
## The sounds join the music (owner, 2026-12-18): a tune in a sound is played on the music's piano in the chord
## one hears (STINGS), and the steady tones of the files are tuned to the music's key (make_sounds.py, TONAL).

const NAMES := ["swing", "swing_heavy", "hit", "hit_heavy", "kill", "hurt", "dead", "dodge", "charged",
	"shoot", "reflect", "slam", "throw", "hook", "wave", "clear", "step_menu",
	"plant", "water", "harvest", "feed", "coin", "refuse", "morning", "pickup", "eat", "door", "upgrade", "crank",
	"slip", "burst", "block", "clonk", "heave", "smash", "crash", "brace", "guard", "root",
	"creak", "lash", "ignite", "sever", "sizzle", "regrow", "rustle", "thud", "rage", "pop", "lock",
	"spoon", "spoon_far", "grow", "snip", "gate",
	"roll", "jam", "haul", "jet", "flip"]
## The tunes, as Music.sting takes them: [base MIDI note (the root is at most 11 above it), grid in 16ths (0: at once), notes [16ths after the start,
## chord tone from the root, velocity, 16ths held, octave]]. With them only <name>_rest.wav plays, if there is
## one (the noise of the sound, made by make_sounds.py from the voices that are not "tune"); without the piano
## (the first seconds) the whole file.
const STINGS := {
	"wave": [48, 2, [[0, 0, 0.55, 3], [2, 2, 0.6, 6], [2, 0, 0.45, 6, -1]]],
	"clear": [67, 2, [[0, 0, 0.5, 1], [1, 1, 0.55, 1], [2, 2, 0.6, 1], [3, 0, 0.7, 8, 1], [3, 0, 0.5, 8, -1]]],
	"morning": [60, 2, [[0, 0, 0.45, 2], [2, 1, 0.5, 2], [4, 2, 0.5, 2], [6, 0, 0.6, 10, 1], [6, 0, 0.45, 10, -1]]],
	"upgrade": [67, 0, [[3, 0, 0.6, 8], [3, 1, 0.55, 8], [3, 2, 0.55, 8], [4, 0, 0.65, 8, 1]]],
	"coin": [79, 0, [[0, 1, 0.5, 1], [1, 0, 0.55, 3, 1]]],
	"pickup": [74, 0, [[0, 0, 0.45, 2]]], # climbs the chord when one comes after another (_climb)
	"charged": [72, 0, [[0, 0, 0.5, 1], [1, 2, 0.6, 4]]],
	"harvest": [69, 0, [[0, 0, 0.45, 1], [1, 2, 0.5, 2]]],
	"feed": [64, 0, [[0, 0, 0.45, 1], [1, 1, 0.5, 2]]],
	"eat": [69, 0, [[1, 0, 0.45, 1], [2, 2, 0.5, 2]]],
	"door": [55, 0, [[1, 0, 0.4, 2], [2, 2, 0.45, 4]]],
	# The gate in the hedge: the farm's music comes back under it (Main._cut_gate).
	"gate": [53, 2, [[0, 0, 0.45, 2], [2, 1, 0.5, 2], [4, 2, 0.5, 2], [6, 0, 0.6, 12, 1], [6, 2, 0.45, 12], [6, 0, 0.45, 12, -1]]],
}
## Files with a steady pitch, by its pitch class: `vary` moves them only to other notes of the music's scale
## (and not at all when none is near). The rest vary freely: noise has no key.
const TONAL := {
	"block": 3, "brace": 10, "guard": 0, "clonk": 5, "kill": 5, "reflect": 0, "step_menu": 3, "upgrade_rest": 5,
	"wave": 5, "clear": 5, "morning": 0, "upgrade": 5, "coin": 0, "pickup": 5, "charged": 0, "harvest": 5,
	"feed": 8, "eat": 0, "door": 0, "dead": 0, "lock": 0, "spoon": 0, "spoon_far": 5, "gate": 5,
	"jam": 5,
}
const PICKUP_RUN := 0.8 # seconds: a pickup sooner after the last one goes a chord tone higher
const PLAYERS := 10
const VOLUME_DB := -8.0

var enabled := true

var _streams := {}
var _players: Array[AudioStreamPlayer] = []
var _next := 0
var _pickup_at := -10.0
var _pickups := 0


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	for sound in NAMES:
		_streams[sound] = load("res://sounds/%s.wav" % sound)
		var rest := "res://sounds/%s_rest.wav" % sound
		if ResourceLoader.exists(rest):
			_streams[sound + "_rest"] = load(rest)
	for i in PLAYERS:
		var player := AudioStreamPlayer.new()
		player.volume_db = VOLUME_DB
		add_child(player)
		_players.append(player)


## `vary` changes the pitch a little each time, so repeated sounds do not tire. gain_db: quieter for what is far away.
func play(sound: String, vary := 0.08, gain_db := 0.0) -> void:
	if not enabled or DisplayServer.get_name() == "headless":
		return
	var file := sound
	if STINGS.has(sound):
		var sting: Array = STINGS[sound]
		var notes: Array = _climb(sting[2]) if sound == "pickup" else sting[2]
		var music := get_node_or_null(^"/root/Music") # not there in the smoke test
		if music != null and music.sting(sting[0], notes, sting[1]):
			if not _streams.has(sound + "_rest"):
				return
			file = sound + "_rest"
	var player := _players[_next]
	_next = (_next + 1) % PLAYERS
	player.stream = _streams[file]
	player.pitch_scale = _pitch(file, vary)
	player.volume_db = VOLUME_DB + gain_db
	player.play()


func _pitch(file: String, vary: float) -> float:
	if not TONAL.has(file):
		return randf_range(1.0 - vary, 1.0 + vary)
	var reach := floori(12.0 * log(1.0 + vary) / log(2.0) + 0.001)
	var music := get_node_or_null(^"/root/Music")
	var scale: Array = music.scale_tones() if music != null else [5, 8, 10, 0, 3]
	var steps: Array[int] = []
	for step in range(-reach, reach + 1):
		if posmod(TONAL[file] + step, 12) in scale:
			steps.append(step)
	return pow(2.0, steps.pick_random() / 12.0) if not steps.is_empty() else 1.0


## Pickups in a quick run climb the chord, a tone each, up to five.
func _climb(notes: Array) -> Array:
	var now := Time.get_ticks_msec() / 1000.0
	_pickups = mini(_pickups + 1, 5) if now - _pickup_at < PICKUP_RUN else 0
	_pickup_at = now
	var note: Array = notes[0].duplicate()
	note[1] += _pickups
	return [note]
