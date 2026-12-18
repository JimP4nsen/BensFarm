#pragma once

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "loop_generator.h"

namespace bfm {

// A song as the game asks for it: a mood, key and scale of the DustyKeys generator, and its seeds.
// The chords seed makes the progression, the rhythm and melody seeds the tune over it; the same
// song with other rhythm and melody seeds is the same piece going on with a new tune.
struct SongDesc {
    int mood = 0;    // lk::getStyles() index
    int playing = 0; // lk::getPlayings() index (As Written, Sparse, Melodic, Arpeggiated, ...)
    int key = 0;     // pitch class of the key, 0 = C
    int scale = 0;   // lk::getScales() index
    int bars = 8;    // 1, 2, 4, 8, 12 or 16
    int octave = 0;  // -2..2
    float bpm = 0;   // 0: the mood's own
    float complexity = 0.3f; // 0 triads .. 1 the richest chords of the mood; pulse waves like them plain
    int chord_seed = 1, rhythm_seed = 1, melody_seed = 1;

    bool same_piece(const SongDesc &other) const; // all but the rhythm and melody seeds equal
    bool operator==(const SongDesc &other) const = default;
};

// The generator's settings for a song at an energy (0 breakdown .. 0.5 groove .. 1 peak), with the
// mood's own defaults for the knobs the plugin sets when a mood is picked.
lk::Settings settings_for(const SongDesc &song, float energy);

// Indexes by name, case ignored; -1 if unknown. Keys: "C", "C#", "Db", ... "B".
int mood_index(const std::string &name);
int playing_index(const std::string &name);
int scale_index(const std::string &name);
int key_index(const std::string &name);

// Plays songs with a sampled piano (add_piano_note), else with chiptune voices: a pulse lead for the
// melody, thin pulses for the chords and a triangle bass. New seeds or energy take effect on a bar
// line. Energy changes crossfade at the same position; new pieces crossfade from their beginning.
// Not thread-safe: one caller.
class SongPlayer {
public:
    static constexpr int kEnergyLevels = 9; // energy is rounded to steps of 1/8: one loop each

    explicit SongPlayer(int sample_rate);
    ~SongPlayer();

    void play(const SongDesc &song);
    void stop(); // fades out
    void set_energy(float energy);

    // DustyKeys' Grand (a Yamaha C5 from the Salamander Grand Piano, every layer of its dynamics
    // as recorded): a recording every third key in kPianoLayers velocity layers, softest first,
    // and the damper's noise of each. They play the bass, the chords and the melody instead of the
    // chiptune voices once every key has all its layers. flac: a FLAC file's bytes; tune: the
    // library's correction in cents (a sample played 10 cents up is 10 cents flat). False if the
    // file does not decode.
    static constexpr int kPianoLayers = 6;
    bool add_piano_note(int key, int layer, double tune, const uint8_t *flac, size_t size);
    bool add_piano_release(int key, const uint8_t *flac, size_t size);
    bool piano_ready() const;

    // Adds the next frames to left and right (which the caller clears).
    void render(float *left, float *right, int frames);

    bool playing() const { return current_.piece != nullptr; }
    float energy() const { return energy_; }
    const SongDesc &song() const { return song_; }
    const lk::Loop *loop() const { return playing() ? &current_.piece->loop : nullptr; }
    double position() const { return current_.position; } // in 16th steps from the loop's start
    float bpm() const { return playing() ? current_.piece->bpm : 90; }
    std::string chord_name() const; // the chord playing now, "" if none

    // For sound effects that join the music (scripts/sfx.gd). lag: the seconds between what render() has
    // made and what is heard, so that they follow the chord and the beat one hears.
    std::vector<int> chord_tones(double lag) const; // its pitch classes, root first; empty if nothing plays
    std::vector<int> scale_tones() const;           // the song's scale as the melody uses it, the key first
    double step_seconds() const;                     // one 16th
    double seconds_to_grid(int steps, double lag) const; // to the next multiple of steps 16ths; 0 if nothing plays
    float sustain() const; // the mood's: how long a released key rings (0..1)
    // One key of the piano, struck at a velocity and let up after held seconds, ringing as long as sustain says
    // (at most 2.5 s, fading at the end): 16-bit stereo frames at the player's rate, as loud as the melody of the
    // music. Empty without the piano. It reads only the loaded piano, so another thread may call it while render()
    // runs (not while the piano loads).
    std::vector<int16_t> render_note(int pitch, float velocity, double held, float sustain);

private:
    struct Voice;
    struct Prepared {
        SongDesc song;
        int level = 0; // energy level
        lk::Loop loop;
        float bpm = 90, swing = 0;
        float sustain = 0.5f; // the mood's: how long the piano rings after a key comes up
    };
    struct Track {
        std::unique_ptr<Prepared> piece;
        std::vector<Voice> voices;
        double position = 0;
        int next_note = 0;
    };
    // A recording: 16-bit stereo frames after a silent frame and before three, for the interpolation.
    struct Zone {
        std::vector<int16_t> data;
        double rate = 0, root = 60;
        // Where a layer begins like the one below it (DustyKeys' matchEdge): its gain, and the low-pass
        // (Hz, 0 none) that makes it as dull.
        float edge_gain = 1;
        double edge_cutoff = 0;
        size_t frames() const { return data.size() / 2; }
    };
    struct PianoKey {
        int key = 0;
        Zone layers[kPianoLayers];
        Zone release;
    };

    void match_edges();
    void prepare();      // makes pending_ for the wanted song and energy
    void take_pending();
    void clear_track(Track &track);
    void seek_notes(Track &track);
    double next_bar(const Track &track) const;
    int frames_to_bar(const Track &track) const;
    void advance(Track &track, int frames, bool bar_line);
    void start_voice(Track &track, const lk::Note &note, int delay, double steps_per_sample);
    void strike(Voice &voice, int pitch, float velocity, lk::Part part, float sustain) const;
    double heard(double lag) const; // the position one hears, in 16th steps; only while playing
    void render_voices(Track &track, float *left, float *right, int frames);
    void render_piano(Track &track, Voice &v, float *left, float *right, int frames);
    PianoKey &piano_key(int key);
    const PianoKey *nearest_key(int note) const;
    void start_release(Track &track, const Voice &released);

    int rate_;
    SongDesc song_;          // wanted
    bool want_playing_ = false;
    float energy_ = 0.5f;    // wanted
    Track current_, outgoing_;
    std::unique_ptr<Prepared> pending_;
    int fade_frames_ = 0, fade_remaining_ = 0;
    int volume_frames_; // one second from silence to full volume
    std::atomic<unsigned> age_counter_{0}; // render_note may run on another thread
    std::vector<PianoKey> piano_; // by key
    bool piano_ready_ = false;
    bool edges_matched_ = false;
};

} // namespace bfm
