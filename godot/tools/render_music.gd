extends SceneTree
## Writes each song of scripts/music.gd as the game plays it, to listen to without playing:
## build/music/<song>.wav, 8 bars calm, 8 as written and 8 driven (Music.energy 0.25, 0.5, 0.75),
## then the same song in another room (its own tune). Prints the loudest sample of each.
##
##   godot --headless --path godot --script res://tools/render_music.gd [song]

const MusicScript := preload("res://scripts/music.gd")
const RATE := 32000
const OUT := "res://../build/music/"


func _initialize() -> void:
	var only := OS.get_cmdline_user_args()
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path(OUT))
	for song: String in MusicScript.SONGS:
		if not only.is_empty() and not only.has(song):
			continue
		var loading := Time.get_ticks_msec()
		var synth := MusicScript.make_synth(RATE)
		print("piano loaded in %d ms" % (Time.get_ticks_msec() - loading))
		var desc: Dictionary = MusicScript.SONGS[song].merged({"mood": MusicScript.MOOD, "key": MusicScript.KEY, "scale": MusicScript.SCALE})
		desc["rhythm"] = 1
		desc["melody"] = 1
		var problems := synth.play(desc)
		if not problems.is_empty():
			printerr(song, ": ", problems)
		var samples := PackedVector2Array()
		for part in 4:
			synth.set_energy([0.25, 0.5, 0.75, 0.5][part])
			if part == 3: # another room
				desc["rhythm"] = 2
				desc["melody"] = 2
				synth.play(desc)
			# A bar at a time, so the length follows the song's tempo.
			for bar in 8:
				var start_bar := synth.get_bar()
				while synth.get_bar() == start_bar:
					samples.append_array(synth.render(RATE / 20))
		var peak := 0.0
		var bytes := PackedByteArray()
		bytes.resize(samples.size() * 4)
		for i in samples.size():
			var s := samples[i]
			peak = maxf(peak, maxf(absf(s.x), absf(s.y)))
			bytes.encode_s16(i * 4, int(clampf(s.x, -1.0, 1.0) * 32767.0))
			bytes.encode_s16(i * 4 + 2, int(clampf(s.y, -1.0, 1.0) * 32767.0))
		var stream := AudioStreamWAV.new()
		stream.format = AudioStreamWAV.FORMAT_16_BITS
		stream.mix_rate = RATE
		stream.stereo = true
		stream.data = bytes
		var path := ProjectSettings.globalize_path(OUT + song + ".wav")
		stream.save_to_wav(path)
		print("wrote %s (%.1f s, peak %.2f, %s)" % [path, samples.size() / float(RATE), peak, desc["mood"]])
	quit()
