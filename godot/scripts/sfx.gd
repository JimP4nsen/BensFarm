class_name Sfx
extends Node
## Sound effects: play("hit"). The files are godot/sounds/<name>.wav (tools/audio/make_sounds.py).
## A few players take turns, so quick sounds overlap. Silent when headless.

const NAMES := ["swing", "swing_heavy", "hit", "hit_heavy", "kill", "hurt", "dead", "dodge", "charged",
	"shoot", "reflect", "slam", "throw", "hook", "wave", "clear", "step_menu",
	"plant", "water", "harvest", "feed", "coin", "refuse", "morning", "pickup", "eat", "door", "upgrade", "crank",
	"slip", "burst", "block", "clonk", "heave", "smash", "crash", "brace", "guard", "root",
	"creak", "lash", "ignite", "sever", "sizzle", "regrow", "rustle", "thud", "rage", "pop"]
const PLAYERS := 10
const VOLUME_DB := -8.0

var enabled := true

var _streams := {}
var _players: Array[AudioStreamPlayer] = []
var _next := 0


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	for sound in NAMES:
		_streams[sound] = load("res://sounds/%s.wav" % sound)
	for i in PLAYERS:
		var player := AudioStreamPlayer.new()
		player.volume_db = VOLUME_DB
		add_child(player)
		_players.append(player)


## `vary` changes the pitch a little each time, so repeated sounds do not tire.
func play(sound: String, vary := 0.08) -> void:
	if not enabled or DisplayServer.get_name() == "headless":
		return
	var player := _players[_next]
	_next = (_next + 1) % PLAYERS
	player.stream = _streams[sound]
	player.pitch_scale = randf_range(1.0 - vary, 1.0 + vary)
	player.play()
