#pragma once

#include <memory>

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include "music/song_player.h"

namespace godot {

// Godot-facing wrapper around the song player (core/music): generates the songs and renders them
// into frames for an AudioStreamGenerator (see scripts/music.gd).
class MusicSynth : public RefCounted {
    GDCLASS(MusicSynth, RefCounted)

public:
    // Call first: the generator's mix rate.
    void set_mix_rate(int rate);

    // song: {mood, key, scale, playing, bars, octave, bpm, complexity, chords, rhythm, melody}; names
    // as in DustyKeys ("Sunday Morning", "D", "Dorian", "Arpeggiated"), the last three seeds. Missing
    // keys take their defaults. Returns the problems (unknown names), empty if none.
    PackedStringArray play(const Dictionary &song);
    void stop();
    void set_energy(float energy); // 0 breakdown, 0.5 groove, 1 peak
    // Loads the Grand from a folder: index.txt (`note <file> <key> <layer> <tune in cents>`,
    // `release <file> <key> 0 0`, as DustyKeys' cutting script writes it) and its FLAC files. The
    // layers are taken in the order of their numbers, softest first. Returns the problems, empty if
    // none; with any, the chiptune voices play.
    PackedStringArray load_piano(const String &folder);
    float get_energy() const;
    bool is_playing() const;

    PackedVector2Array render(int frames);

    // For sound effects that join the music (scripts/music.gd sting): lag is the seconds of sound made but not yet heard.
    PackedInt32Array get_chord_tones(float lag) const; // pitch classes of the chord heard, root first; empty if none
    PackedInt32Array get_scale_tones() const;          // the song's scale, the key first
    float get_step_seconds() const;                     // one 16th
    float get_time_to_grid(int steps, float lag) const; // seconds to the next multiple of steps 16ths, as heard
    bool is_piano_ready() const;
    float get_sustain() const; // the song's: pass it to render_note
    // One piano key as 16-bit stereo frames at the mix rate (AudioStreamWAV data); empty without the piano. May run
    // on a worker thread while render() runs on another.
    PackedByteArray render_note(int pitch, float velocity, float held, float sustain) const;

    String get_chord() const; // the chord playing now
    int get_bar() const;      // the bar of the loop playing now, from 0
    static PackedStringArray get_moods();
    static PackedStringArray get_scales();

protected:
    static void _bind_methods();

private:
    bfm::SongPlayer &player();

    int rate_ = 32000;
    std::unique_ptr<bfm::SongPlayer> player_;
};

} // namespace godot
