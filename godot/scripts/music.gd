extends Node
## Music (autoload "Music"): songs written while they play by the DustyKeys generator in the C++ core
## (core/music, MusicSynth), played on DustyKeys' Grand (sounds/grand).
##   Music.play("cellar", "cellar_2")   the song, and the room whose name seeds the tune over its chords
##   Music.play("")                   fades out
##   Music.play("cellar", "cellar_1", 1.2)   the song now fades out over 1.2 s, a moment of silence, the next fades in
##   Music.set_level(0.0, 2.0)        quiet over 2 s (the farm while Lunch is shut out), 1.0 back again
##   Music.energy = 0.25              0 breakdown .. 0.5 the song as written .. 1 peak
##   Music.sting(72, [[0, 0, 0.6, 1], [1, 2, 0.6, 4]], 2)   a figure on the piano for a sound effect (Sfx)
## Room variations and energy changes go on at the next bar line. New themes and energy levels
## crossfade. Silent when headless (tests, tools).

const MIX_RATE := 32000
const BUFFER := 0.3 # seconds of sound ahead: covers a slow frame
const VOLUME_DB := 0.0
## DustyKeys' Grand: a Yamaha C5 from the Salamander Grand Piano (Alexander Holm, CC BY 3.0), every third key in six
## velocity layers, and the dampers' noise (tools/audio/make_grand.py). FLAC files, exported as they are
## (export_presets.cfg include_filter); MusicSynth decodes them.
const PIANO := "res://sounds/grand"

## The songs: a DustyKeys mood and the seed of its chords, with key and scale; optionally playing (Sparse,
## Melodic, Arpeggiated, Chordal, Improvised, Syncopated), bpm (else the mood's), bars, complexity (0..1).
## All of them are Rising Light in 4/4 in F minor pentatonic (the owner's choice, 2026-12-18): a place is told
## apart by the seed of its chords, and each map's name seeds its own tune over them. Energy builds them.
const MOOD := "Rising Light"
const KEY := "F"
const SCALE := "Minor Pentatonic"
const SONGS := {
	"farm": {"chords": 3},
	"house": {"chords": 5},
	"town": {"chords": 7},
	"cellar": {"chords": 9},
	"training": {"chords": 11},
	"boss": {"chords": 4},
}

## After a fade to another song: silence beyond what the stream still holds, and how long the new one takes to come in.
const SILENCE := 1.2
const FADE_IN := 3.0

var current := ""
var energy := 0.5:
	set(value):
		energy = clampf(value, 0.0, 1.0)
		if _synth != null:
			_synth.set_energy(energy)

## Stings are played as files by players of their own, not in the music's stream: that runs a buffer ahead.
const STING_PLAYERS := 8
## Before the piano is there and when nothing plays: the key's chord.
const STILL_CHORD := [5, 8, 0] # F minor

var _synth: MusicSynth
var _loading: MusicSynth # made on a worker thread: decoding the piano takes a moment
var _load_task := -1
var _playback: AudioStreamGeneratorPlayback
var _room := ""
var _capacity := 0 # frames the music's stream holds
var _notes := {} # "pitch velocity held sustain" -> AudioStreamWAV, rendered once
var _rendering := {} # the same keys -> [worker task, [the frames, once made]]
var _queued: Array = [] # [seconds to wait, key of _notes]
var _sting_players: Array[AudioStreamPlayer] = []
var _next_sting := 0
var _player: AudioStreamPlayer
var _level := 1.0     # where the music should be, 0..1 (set_level)
var _gain := 1.0      # where it is now
var _rate := 1.0      # of _gain, per second
var _next: Array = [] # [song, room] that comes once the fade is down
var _silence := 0.0   # seconds before the song that came after a fade may be heard


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	if DisplayServer.get_name() == "headless":
		return
	_load_task = WorkerThreadPool.add_task(func() -> void: _loading = make_synth(MIX_RATE), false, "music piano")
	var stream := AudioStreamGenerator.new()
	stream.mix_rate = MIX_RATE
	stream.buffer_length = BUFFER
	_player = AudioStreamPlayer.new()
	_player.stream = stream
	_player.volume_db = VOLUME_DB
	add_child(_player)
	_player.play()
	_playback = _player.get_stream_playback()
	_capacity = _playback.get_frames_available()
	for i in STING_PLAYERS:
		var sting_player := AudioStreamPlayer.new()
		sting_player.volume_db = VOLUME_DB
		add_child(sting_player)
		_sting_players.append(sting_player)


## A synth at this mix rate with the piano loaded (also for tools/render_music.gd).
static func make_synth(rate: int) -> MusicSynth:
	var synth := MusicSynth.new()
	synth.set_mix_rate(rate)
	for problem in synth.load_piano(PIANO):
		push_warning("music piano: %s (chiptune voices)" % problem)
	return synth


## fade > 0: what plays now fades out over that many seconds, then after a silence the song fades in. Asking again
## for the same song meanwhile changes nothing; asking for another one switches at once.
func play(song: String, room := "", fade := 0.0) -> void:
	if [song, room] == (_next if not _next.is_empty() else [current, _room]):
		return
	if fade > 0.0 and _synth != null and current != "":
		_next = [song, room]
		_rate = 1.0 / fade
		return
	_next = []
	current = song
	_room = room
	if _synth != null:
		_start()


## How loud the music is, 0..1, reached over `seconds`: the game makes a place quiet for a while.
func set_level(level: float, seconds: float) -> void:
	level = clampf(level, 0.0, 1.0)
	if level == _level:
		return
	_level = level
	if _next.is_empty() and _silence <= 0.0:  # else the fade to the next song keeps its pace
		_rate = 1.0 / maxf(seconds, 0.01)


## The volume follows the level, and a fade to the next song (play with fade).
func _fade(delta: float) -> void:
	if not _next.is_empty() and _gain <= 0.0:
		current = _next[0]
		_room = _next[1]
		_next = []
		_start()
		_silence = _lag() + SILENCE  # what the stream still holds of the old song plays unheard
		_rate = 1.0 / FADE_IN
	_silence = maxf(0.0, _silence - delta)
	var target := 0.0 if not _next.is_empty() or _silence > 0.0 else _level
	_gain = move_toward(_gain, target, _rate * delta)
	_player.volume_db = VOLUME_DB + linear_to_db(maxf(_gain * _gain, 0.0001))


## Plays current in _room (once the synth is loaded: then what was asked for meanwhile).
func _start() -> void:
	if not SONGS.has(current):
		if current != "":
			push_warning("music: no song %s" % current)
		_synth.stop()
		return
	var desc: Dictionary = SONGS[current].merged({"mood": MOOD, "key": KEY, "scale": SCALE})
	var seed := (_room.hash() & 0x7fffffff) if _room != "" else 1
	desc["rhythm"] = seed
	desc["melody"] = seed
	for problem in _synth.play(desc):
		push_warning("music %s: %s" % [current, problem])


## Plays a short figure on the music's piano, in the chord one hears now, so that a sound effect becomes part
## of the music. notes: [16th steps after the start, chord tone, velocity 0..1, 16ths held, octave (optional)]. The
## chord tones count from the chord's root at or above the MIDI note base: 0 the root, 1 the next tone up, ...,
## negative ones below. grid > 0 waits for the next multiple of that many 16ths (2: the next eighth). False if the
## piano is not there yet: then the caller plays its own sound.
func sting(base: int, notes: Array, grid := 0) -> bool:
	if _synth == null or not _synth.is_piano_ready():
		return false
	var lag := _lag()
	var tones: Array = Array(_synth.get_chord_tones(lag))
	if tones.is_empty():
		tones = STILL_CHORD
	var step := _synth.get_step_seconds()
	var start := _synth.get_time_to_grid(grid, lag) if grid > 0 else 0.0
	var sustain := _synth.get_sustain()
	for note: Array in notes:
		var pitch: int = chord_pitch(tones, base, note[1]) + 12 * (note[4] if note.size() > 4 else 0)
		_queued.append([start + note[0] * step, _request(pitch, note[2], note[3] * step, sustain)])
	_play_due(0.0)
	return true


## The song's scale as pitch classes, the key first (F minor pentatonic before the piano is there).
func scale_tones() -> Array:
	var tones: Array = Array(_synth.get_scale_tones()) if _synth != null else []
	return tones if not tones.is_empty() else [5, 8, 10, 0, 3]


## The chord tone `degree` steps from the root at or above base (tones: pitch classes, root first).
static func chord_pitch(tones: Array, base: int, degree: int) -> int:
	var pitches: Array[int] = []
	for pitch in range(base - 36, base + 48):
		if posmod(pitch, 12) in tones:
			pitches.append(pitch)
	var root := 0
	while root < pitches.size() and (pitches[root] < base or posmod(pitches[root], 12) != tones[0]):
		root += 1
	return pitches[clampi(root + degree, 0, pitches.size() - 1)]


## Seconds of music made but not heard yet.
func _lag() -> float:
	return float(_capacity - _playback.get_frames_available()) / MIX_RATE


## A note's key in _notes; one not made yet is rendered on a worker thread (a few milliseconds), so that a frame
## never waits for it: the first time it may come that much late.
func _request(pitch: int, velocity: float, held: float, sustain: float) -> String:
	var key := "%d %.2f %.2f %.2f" % [pitch, velocity, held, sustain]
	if not _notes.has(key) and not _rendering.has(key):
		var made := [PackedByteArray()]
		var synth := _synth
		var task := WorkerThreadPool.add_task(func() -> void: made[0] = synth.render_note(pitch, velocity, held, sustain),
				false, "sting note")
		_rendering[key] = [task, made]
	return key


## The note, or null while it is being made.
func _note(key: String) -> AudioStreamWAV:
	if not _notes.has(key):
		var job: Array = _rendering[key]
		if not WorkerThreadPool.is_task_completed(job[0]):
			return null
		WorkerThreadPool.wait_for_task_completion(job[0])
		_rendering.erase(key)
		var stream := AudioStreamWAV.new()
		stream.format = AudioStreamWAV.FORMAT_16_BITS
		stream.stereo = true
		stream.mix_rate = MIX_RATE
		stream.data = job[1][0]
		_notes[key] = stream
	return _notes[key]


func _play_due(delta: float) -> void:
	var waiting: Array = []
	for item: Array in _queued:
		item[0] -= delta
		var stream := _note(item[1]) if item[0] <= 0.0 else null
		if stream == null:
			waiting.append(item)
			continue
		var player := _sting_players[_next_sting]
		_next_sting = (_next_sting + 1) % STING_PLAYERS
		player.stream = stream
		player.play()
	_queued = waiting


func _exit_tree() -> void:
	for job: Array in _rendering.values():
		WorkerThreadPool.wait_for_task_completion(job[0])
	_rendering.clear()


func _process(delta: float) -> void:
	if _playback == null:
		return
	if not _queued.is_empty():
		_play_due(delta)
	if _synth == null:
		if not WorkerThreadPool.is_task_completed(_load_task):
			return
		WorkerThreadPool.wait_for_task_completion(_load_task)
		_synth = _loading
		_loading = null
		_synth.set_energy(energy)
		_start()
	_fade(delta)
	var frames := _playback.get_frames_available()
	if frames > 0:
		_playback.push_buffer(_synth.render(frames))
