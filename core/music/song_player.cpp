#include "song_player.h"

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <limits>

#define DR_FLAC_IMPLEMENTATION
#define DR_FLAC_NO_STDIO
#define DR_FLAC_NO_OGG
#include "dr_flac.h"

namespace bfm {

namespace {

constexpr double kThemeFadeSeconds = 1.5;
constexpr double kEnergyFadeSeconds = 0.6;
constexpr int kMaxVoices = 32;
constexpr int kChunk = 256;
constexpr float kMaster = 0.8f;
constexpr double kStingSeconds = 2.5; // the longest note render_note makes // the busiest songs at peak energy stay under the limiter's knee most of the time

bool same_name(const std::string &a, const char *b) {
    const std::string other(b);
    return a.size() == other.size() && std::equal(a.begin(), a.end(), other.begin(), [](char x, char y) {
        return std::tolower(static_cast<unsigned char>(x)) == std::tolower(static_cast<unsigned char>(y));
    });
}

// Swing as a time warp, as DustyKeys plays it (LoopPlayer::swingWarp): the odd 16ths come late.
double swing_warp(double step, double swing) {
    const double pair_start = std::floor(step * 0.5) * 2.0;
    const double f = step - pair_start;
    const double mid = 1.0 + swing;
    return f < 1.0 ? pair_start + f * mid : pair_start + mid + (f - 1.0) * (2.0 - mid);
}

enum class Wave { pulse, triangle };

// The voices, after tools/make_sounds.gd: vol is the level at velocity 0.6.
struct Timbre {
    Wave wave;
    float duty, vol, attack, decay, sustain, release;
    float vibrato_rate = 0, vibrato_depth = 0, vibrato_delay = 0; // Hz, semitones, seconds
};

const Timbre &timbre_for(lk::Part part) {
    static const Timbre melody{Wave::pulse, 0.25f, 0.11f, 0.005f, 0.15f, 0.5f, 0.03f};
    static const Timbre chords{Wave::pulse, 0.125f, 0.038f, 0.005f, 0.12f, 0.35f, 0.04f};
    static const Timbre bass{Wave::triangle, 0.5f, 0.26f, 0.005f, 0.3f, 0.5f, 0.03f};
    static const Timbre lane{Wave::pulse, 0.5f, 0.06f, 0.005f, 0.15f, 0.45f, 0.03f};
    static const Timbre violin{Wave::triangle, 0.5f, 0.14f, 0.04f, 0.3f, 0.8f, 0.08f, 5.0f, 0.12f, 0.2f};
    static const Timbre accordion{Wave::pulse, 0.5f, 0.03f, 0.02f, 0.2f, 0.8f, 0.05f};
    switch (part) {
    case lk::Part::melody: return melody;
    case lk::Part::chords: return chords;
    case lk::Part::bass: return bass;
    case lk::Part::violin: return violin;
    case lk::Part::accordion: return accordion;
    default: return lane;
    }
}

// Takes the step out of a pulse's edges (PolyBLEP), so high notes don't alias into noise.
float poly_blep(float t, float dt) {
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}

// The Grand, as DustyKeys plays it (LofiPiano.cpp, multisampled[0]): gain 1, no low-pass, the dampers' noise
// at 0.02. The plugin's level of a zone times the gain, and 6 dB more: the game has no tape and room after
// it, and the music sits about where the chiptune voices did.
constexpr float kPianoGain = 2.0f * 0.3f * 1.0f;
constexpr float kReleaseLevel = 2.0f * 1.0f * 0.02f;

// Each part's share: the tune on top, the chords under it.
float piano_level(lk::Part part) {
    switch (part) {
    case lk::Part::melody: return 1.0f;
    case lk::Part::chords: return 0.5f;
    case lk::Part::bass: return 0.8f;
    default: return 0.6f;
    }
}

bool on_piano(lk::Part part) { return part != lk::Part::violin && part != lk::Part::accordion; }

constexpr int kHighestDamper = 88; // the keys above have no dampers and ring on

// A 16-bit frame of a zone as a float, channel 0 or 1.
inline float frame(const int16_t *data, size_t at, int channel) { return data[at * 2 + static_cast<size_t>(channel)] / 32768.0f; }

// Four-point cubic (Hermite) interpolation between x[1] and x[2].
float cubic(const float *x, float t) {
    const float c1 = 0.5f * (x[2] - x[0]);
    const float c2 = x[0] - 2.5f * x[1] + 2.0f * x[2] - 0.5f * x[3];
    const float c3 = 0.5f * (x[3] - x[0]) + 1.5f * (x[1] - x[2]);
    return ((c3 * t + c2) * t + c1) * t + x[1];
}

// Leaves the signal alone up to the knee and bends the peaks above it softly under 1.
float soft_clip(float x) {
    constexpr float knee = 0.6f;
    const float a = std::fabs(x);
    if (a <= knee) {
        return x;
    }
    return std::copysign(knee + (1.0f - knee) * std::tanh((a - knee) / (1.0f - knee)), x);
}

} // namespace

bool SongDesc::same_piece(const SongDesc &other) const {
    return mood == other.mood && playing == other.playing && key == other.key && scale == other.scale && bars == other.bars
           && octave == other.octave && bpm == other.bpm && complexity == other.complexity && chord_seed == other.chord_seed;
}

lk::Settings settings_for(const SongDesc &song, float energy) {
    const auto &styles = lk::getStyles();
    const int mood = std::clamp(song.mood, 0, static_cast<int>(styles.size()) - 1);
    const lk::Style &style = styles[static_cast<size_t>(mood)];

    lk::Settings s;
    s.style = mood;
    s.playing = std::clamp(song.playing, 0, static_cast<int>(lk::getPlayings().size()) - 1);
    s.key = lk::mod12(song.key);
    s.scale = std::clamp(song.scale, 0, static_cast<int>(lk::getScales().size()) - 1);
    s.bars = std::clamp(song.bars, 1, lk::maxBars);
    s.meter = 0; // 4/4
    s.octave = std::clamp(song.octave, -2, 2);
    // What the plugin sets when a mood is picked.
    s.changes = style.changes;
    s.bass = style.bass;
    s.roll = style.roll;
    s.sustain = style.sustain;
    s.complexity = std::clamp(song.complexity, 0.0f, 1.0f);
    // One knob, as on the plugin's Perform page.
    s.energy = s.songEnergy = std::clamp(energy, 0.0f, 1.0f);
    s.seeds = {song.chord_seed, song.rhythm_seed, song.melody_seed, song.melody_seed, song.melody_seed,
               song.melody_seed, song.melody_seed, song.melody_seed};
    return s;
}

int mood_index(const std::string &name) {
    const auto &styles = lk::getStyles();
    for (size_t i = 0; i < styles.size(); ++i) {
        if (same_name(name, styles[i].name)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int playing_index(const std::string &name) {
    const auto &playings = lk::getPlayings();
    for (size_t i = 0; i < playings.size(); ++i) {
        if (same_name(name, playings[i].name)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int scale_index(const std::string &name) {
    const auto &scales = lk::getScales();
    for (size_t i = 0; i < scales.size(); ++i) {
        if (same_name(name, scales[i].name)) {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int key_index(const std::string &name) {
    static const char *sharps[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    static const char *flats[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
    for (int i = 0; i < 12; ++i) {
        if (same_name(name, sharps[i]) || same_name(name, flats[i])) {
            return i;
        }
    }
    return -1;
}

// --- SongPlayer --------------------------------------------------------------------------------

struct SongPlayer::Voice {
    bool active = false;
    lk::Part part = lk::Part::melody;
    const Timbre *timbre = nullptr;
    int delay = 0; // samples before it starts
    int age = 0;   // samples since it started
    int gate = 0;  // samples until its release
    float phase = 0, increment = 0, amplitude = 0, left = 1, right = 1;
    float release_from = 0; // the level when the release began
    unsigned order = 0;     // which started first, for stealing
    // The piano: which recording, where it reads it, how fast, and a low-pass that a harder key opens.
    const SongPlayer::Zone *zone = nullptr;
    bool damped = true;     // has a damper that stops it when the key comes up
    bool release = false;   // the damper's noise itself
    int pitch = 60;
    float velocity = 0;
    double read = 0, step = 0;
    float damper = 1;       // the level the damper leaves, falling after the key comes up
    float damper_fall = 1;  // its fall per sample
    float lowpass = 1, low_left = 0, low_right = 0;
};

namespace {

// Decodes a FLAC file into a zone: 16-bit stereo (a mono file on both sides), with a silent frame
// before it and three after it for the interpolation.
template <typename Zone> bool decode_flac(const uint8_t *flac, size_t size, Zone &zone) {
    unsigned channels = 0, rate = 0;
    drflac_uint64 count = 0;
    drflac_int16 *pcm = drflac_open_memory_and_read_pcm_frames_s16(flac, size, &channels, &rate, &count, nullptr);
    if (pcm == nullptr || channels == 0 || count < 4) {
        drflac_free(pcm, nullptr);
        return false;
    }
    zone.data.assign((static_cast<size_t>(count) + 4) * 2, 0);
    for (size_t i = 0; i < count; ++i) {
        zone.data[(i + 1) * 2] = pcm[i * channels];
        zone.data[(i + 1) * 2 + 1] = pcm[i * channels + (channels > 1 ? 1 : 0)];
    }
    zone.rate = rate;
    drflac_free(pcm, nullptr);
    return true;
}

} // namespace

SongPlayer::PianoKey &SongPlayer::piano_key(int key) {
    for (Track *track : {&current_, &outgoing_}) {
        for (Voice &v : track->voices) {
            if (v.zone != nullptr) {
                v.active = false; // the zones may move
                v.zone = nullptr;
            }
        }
    }
    for (PianoKey &k : piano_) {
        if (k.key == key) {
            return k;
        }
    }
    piano_.emplace_back().key = key;
    return piano_.back();
}

bool SongPlayer::add_piano_note(int key, int layer, double tune, const uint8_t *flac, size_t size) {
    if (layer < 0 || layer >= kPianoLayers) {
        return false;
    }
    Zone zone;
    if (!decode_flac(flac, size, zone)) {
        return false;
    }
    zone.root = key - tune / 100.0;
    piano_key(key).layers[layer] = std::move(zone);
    piano_ready_ = std::all_of(piano_.begin(), piano_.end(), [](const PianoKey &k) {
        return std::all_of(std::begin(k.layers), std::end(k.layers), [](const Zone &z) { return !z.data.empty(); });
    });
    if (piano_ready_ && !edges_matched_) {
        match_edges();
        edges_matched_ = true;
    }
    return true;
}

bool SongPlayer::add_piano_release(int key, const uint8_t *flac, size_t size) {
    Zone zone;
    if (!decode_flac(flac, size, zone)) {
        return false;
    }
    zone.root = key;
    piano_key(key).release = std::move(zone);
    return true;
}

namespace {

struct Strike {
    double level = 0, brightness = 0;
};

// The level of a recording's first half second through a low-pass (0 none), and how bright it is: the level
// of its slope against its own (DustyKeys' LofiPiano measure).
Strike measure(const std::vector<int16_t> &data, size_t frames_in_zone, double rate, double cutoff) {
    const double coefficient = cutoff > 0 ? 1.0 - std::exp(-6.283185307 * std::min(rate * 0.45, cutoff) / rate) : 1.0;
    const size_t frames = std::min(frames_in_zone, static_cast<size_t>(rate * 0.5));
    double sum = 0, slope = 0;
    for (size_t channel = 0; channel < 2; ++channel) {
        double low = 0;
        for (size_t i = 0; i < frames; ++i) {
            const double before = low;
            low += coefficient * (data[(i + 1) * 2 + channel] / 32768.0 - low);
            sum += low * low;
            slope += (low - before) * (low - before);
        }
    }
    return {std::sqrt(sum / static_cast<double>(std::max<size_t>(1, frames))),
            std::sqrt(slope / std::max(1.0, sum)) * rate};
}

} // namespace

// Each layer above the softest begins where the one below it ends: the gain, and a low-pass if it is brighter.
void SongPlayer::match_edges() {
    for (PianoKey &key : piano_) {
        for (int layer = 1; layer < kPianoLayers; ++layer) {
            Zone &zone = key.layers[layer];
            const Zone &below = key.layers[layer - 1];
            const Strike target = measure(below.data, below.frames() - 4, below.rate, 0);
            Strike strike = measure(zone.data, zone.frames() - 4, zone.rate, 0);
            if (target.level <= 0 || strike.level <= 0) {
                continue;
            }
            if (strike.brightness > target.brightness) {
                double low = 100, high = 20000;
                for (int i = 0; i < 10; ++i) {
                    const double middle = std::sqrt(low * high);
                    (measure(zone.data, zone.frames() - 4, zone.rate, middle).brightness > target.brightness ? high : low) = middle;
                }
                zone.edge_cutoff = std::sqrt(low * high);
                strike = measure(zone.data, zone.frames() - 4, zone.rate, zone.edge_cutoff);
            }
            zone.edge_gain = static_cast<float>(std::clamp(target.level / std::max(strike.level, 1e-9), 0.1, 4.0));
        }
    }
}

bool SongPlayer::piano_ready() const { return piano_ready_; }

const SongPlayer::PianoKey *SongPlayer::nearest_key(int note) const {
    const PianoKey *best = nullptr;
    for (const PianoKey &k : piano_) {
        if (best == nullptr || std::abs(k.key - note) < std::abs(best->key - note)) {
            best = &k;
        }
    }
    return best;
}

SongPlayer::SongPlayer(int sample_rate)
    : rate_(std::max(8000, sample_rate)), volume_frames_(rate_) {
    current_.voices.resize(kMaxVoices);
    outgoing_.voices.resize(kMaxVoices);
}

SongPlayer::~SongPlayer() = default;

void SongPlayer::play(const SongDesc &song) {
    song_ = song;
    want_playing_ = true;
    prepare();
    if (!playing()) {
        volume_frames_ = rate_;
        take_pending();
    }
}

void SongPlayer::stop() {
    want_playing_ = false;
    pending_.reset();
}

void SongPlayer::set_energy(float energy) {
    energy_ = std::clamp(energy, 0.0f, 1.0f);
    if (want_playing_) {
        prepare();
    }
}

void SongPlayer::prepare() {
    const int level = static_cast<int>(std::lround(energy_ * static_cast<float>(kEnergyLevels - 1)));
    if (playing() && current_.piece->song == song_ && current_.piece->level == level) {
        pending_.reset();
        return;
    }
    if (pending_ && pending_->song == song_ && pending_->level == level) {
        return;
    }

    auto prepared = std::make_unique<Prepared>();
    prepared->song = song_;
    prepared->level = level;
    lk::generate(prepared->loop, settings_for(song_, static_cast<float>(level) / static_cast<float>(kEnergyLevels - 1)));
    const lk::Style &style = lk::getStyles()[static_cast<size_t>(std::clamp(song_.mood, 0, static_cast<int>(lk::getStyles().size()) - 1))];
    prepared->bpm = song_.bpm > 0 ? song_.bpm : style.bpm;
    prepared->swing = style.swing * 0.5f;
    prepared->sustain = style.sustain;

    pending_ = std::move(prepared);
}

void SongPlayer::take_pending() {
    const bool new_piece = !playing() || !current_.piece->song.same_piece(pending_->song);
    const double position = new_piece ? 0 : current_.position;
    if (playing() && (new_piece || current_.piece->level != pending_->level)) {
        std::swap(current_, outgoing_);
        const double seconds = new_piece ? kThemeFadeSeconds : kEnergyFadeSeconds;
        fade_frames_ = fade_remaining_ = static_cast<int>(seconds * rate_);
    }
    current_.piece = std::move(pending_);
    current_.position = std::fmod(position, current_.piece->loop.totalSteps());
    seek_notes(current_);
}

void SongPlayer::clear_track(Track &track) {
    track.piece.reset();
    for (Voice &v : track.voices) {
        v.active = false;
    }
}

void SongPlayer::seek_notes(Track &track) {
    const lk::Loop &loop = track.piece->loop;
    track.next_note = 0;
    while (track.next_note < loop.numNotes
           && swing_warp(loop.notes[static_cast<size_t>(track.next_note)].start, track.piece->swing) < track.position - 1e-6) {
        ++track.next_note;
    }
}

double SongPlayer::next_bar(const Track &track) const {
    const double bar = track.piece->loop.barSteps;
    return (std::floor(track.position / bar + 1e-9) + 1.0) * bar;
}

int SongPlayer::frames_to_bar(const Track &track) const {
    if (!track.piece) {
        return std::numeric_limits<int>::max();
    }
    const double steps_per_sample = track.piece->bpm / 60.0 * 4.0 / rate_;
    return std::max(1, static_cast<int>(std::ceil((next_bar(track) - track.position) / steps_per_sample - 1e-9)));
}

void SongPlayer::advance(Track &track, int frames, bool bar_line) {
    const lk::Loop &loop = track.piece->loop;
    const double steps_per_sample = track.piece->bpm / 60.0 * 4.0 / rate_;
    const double end = bar_line ? next_bar(track) : track.position + frames * steps_per_sample;
    while (track.next_note < loop.numNotes) {
        const lk::Note &note = loop.notes[static_cast<size_t>(track.next_note)];
        const double at = swing_warp(note.start, track.piece->swing);
        if (at >= end) {
            break;
        }
        const int delay = std::max(0, static_cast<int>((at - track.position) / steps_per_sample));
        start_voice(track, note, delay, steps_per_sample);
        ++track.next_note;
    }
    track.position = end;
    if (track.position >= loop.totalSteps() - 1e-9) {
        track.position = 0;
        seek_notes(track);
    }
}

void SongPlayer::start_voice(Track &track, const lk::Note &note, int delay, double steps_per_sample) {
    // A free voice, else the one that started first.
    Voice *voice = &track.voices[0];
    for (Voice &v : track.voices) {
        if (!v.active) {
            voice = &v;
            break;
        }
        if (v.order < voice->order) {
            voice = &v;
        }
    }

    const Timbre &timbre = timbre_for(note.part);
    const double swing = track.piece->swing;
    const double length = swing_warp(note.start + note.length, swing) - swing_warp(note.start, swing);
    const double hz = 440.0 * std::pow(2.0, (note.pitch - 69) / 12.0);
    // The chords spread a little by pitch; the bass and the tune stay in the middle.
    const float pan = note.part == lk::Part::chords ? std::clamp(static_cast<float>(note.pitch - 64) / 40.0f, -0.3f, 0.3f) : 0.0f;

    *voice = Voice{};
    voice->active = true;
    voice->part = note.part;
    voice->timbre = &timbre;
    voice->delay = delay;
    voice->gate = std::max(1, static_cast<int>(length / steps_per_sample));
    voice->increment = static_cast<float>(hz / rate_);
    voice->amplitude = timbre.vol * note.velocity / 0.6f;
    voice->left = std::min(1.0f, 1.0f - pan);
    voice->right = std::min(1.0f, 1.0f + pan);
    voice->order = ++age_counter_;

    if (piano_ready_ && on_piano(note.part)) {
        strike(*voice, note.pitch, note.velocity, note.part, track.piece->sustain);
    }
}

// Sets a voice up to play a key of the piano: the nearest recorded key (at most a semitone and a half away)
// in the layer of the velocity; within a layer the level follows the velocity a little, as in DustyKeys.
void SongPlayer::strike(Voice &voice, int pitch, float velocity, lk::Part part, float sustain) const {
    const float vel = std::clamp(velocity, 0.0f, 1.0f);
    const float position = vel * kPianoLayers;
    const int layer = std::clamp(static_cast<int>(position), 0, kPianoLayers - 1);
    const Zone &zone = nearest_key(pitch)->layers[layer];
    // The softest layer fades towards silence; the others start at the level and the brightness of the layer
    // below, so a line that crosses an edge keeps its tone.
    const float within = std::clamp(position - static_cast<float>(layer), 0.0f, 1.0f);
    const float level = layer == 0 ? std::pow(within, 1.2f) : std::pow(zone.edge_gain, 1.0f - within);
    voice.zone = &zone;
    voice.pitch = pitch;
    voice.velocity = vel;
    voice.read = 1; // the recording's first frame
    voice.damped = pitch <= kHighestDamper;
    voice.step = std::exp2((pitch - zone.root) / 12.0) * zone.rate / rate_;
    voice.amplitude = kPianoGain * piano_level(part) * level;
    // The Grand has no filter of its own; only an edge that is brighter than the layer below closes it a little.
    voice.lowpass = 1.0f;
    if (zone.edge_cutoff > 0 && within < 0.5f) {
        const double open = 20000.0;
        const double cutoff = std::min(open, zone.edge_cutoff * std::pow(open / zone.edge_cutoff, 2.0 * within));
        voice.lowpass = static_cast<float>(1.0 - std::exp(-6.283185307 * std::min(rate_ * 0.45, cutoff) / rate_));
    }
    // A half pedal, as DustyKeys plays it: the mood's Sustain sets how long a released note
    // rings, from a fraction of a second (0) through about one (0.5) to several (1).
    const float ring = 0.12f * std::pow(30.0f, std::clamp(sustain, 0.0f, 1.0f)); // seconds to -60 dB
    voice.damper_fall = std::pow(0.001f, 1.0f / (ring * static_cast<float>(rate_)));
}

void SongPlayer::render_voices(Track &track, float *left, float *right, int frames) {
    const float dt = 1.0f / static_cast<float>(rate_);
    for (Voice &v : track.voices) {
        if (!v.active) {
            continue;
        }
        if (v.zone != nullptr) {
            render_piano(track, v, left, right, frames);
            continue;
        }
        const Timbre &t = *v.timbre;
        for (int i = 0; i < frames; ++i) {
            if (v.delay > 0) {
                --v.delay;
                continue;
            }
            const float time = static_cast<float>(v.age) * dt;
            float level;
            if (v.age < v.gate) {
                level = time < t.attack ? time / t.attack
                                        : 1.0f + (t.sustain - 1.0f) * std::min(1.0f, (time - t.attack) / t.decay);
                v.release_from = level;
            } else {
                const float k = 1.0f - static_cast<float>(v.age - v.gate) * dt / t.release;
                if (k <= 0.0f) {
                    v.active = false;
                    break;
                }
                level = v.release_from * k;
            }

            float increment = v.increment;
            if (t.vibrato_depth > 0 && time > t.vibrato_delay) {
                increment *= std::exp2(std::sin(6.2831853f * t.vibrato_rate * time) * t.vibrato_depth / 12.0f);
            }

            float s;
            if (t.wave == Wave::pulse) {
                s = v.phase < t.duty ? 1.0f : -1.0f;
                s += poly_blep(v.phase, increment);
                float falling = v.phase - t.duty;
                if (falling < 0) {
                    falling += 1.0f;
                }
                s -= poly_blep(falling, increment);
            } else {
                s = 4.0f * std::fabs(v.phase - 0.5f) - 1.0f;
            }
            v.phase += increment;
            if (v.phase >= 1.0f) {
                v.phase -= 1.0f;
            }

            const float out = s * v.amplitude * level;
            left[i] += out * v.left;
            right[i] += out * v.right;
            ++v.age;
        }
    }
}

// The damper falling back on the strings of a released key: a soft thud of felt, as loud as the key
// was struck. Takes a free voice only; never cuts a note for it.
void SongPlayer::start_release(Track &track, const Voice &released) {
    const PianoKey *key = nearest_key(released.pitch);
    if (key == nullptr || key->release.data.empty()) {
        return;
    }
    for (Voice &v : track.voices) {
        if (v.active) {
            continue;
        }
        v = Voice{};
        v.active = true;
        v.part = released.part;
        v.zone = &key->release;
        v.release = true;
        v.damped = false;
        v.read = 1;
        v.step = key->release.rate / rate_;
        v.gate = std::numeric_limits<int>::max();
        v.amplitude = kReleaseLevel * piano_level(released.part) * (0.2f + 0.8f * released.velocity);
        v.lowpass = released.lowpass;
        v.left = released.left;
        v.right = released.right;
        v.order = ++age_counter_;
        return;
    }
}

void SongPlayer::render_piano(Track &track, Voice &v, float *left, float *right, int frames) {
    const int16_t *data = v.zone->data.data();
    const double end = static_cast<double>(v.zone->frames()) - 2.0; // the interpolation reads two frames on
    for (int i = 0; i < frames; ++i) {
        if (v.delay > 0) {
            --v.delay;
            continue;
        }
        if (v.read >= end || v.damper < 0.001f) {
            v.active = false;
            return;
        }
        if (v.age == v.gate && v.damped) {
            start_release(track, v);
        }
        if (v.age >= v.gate && v.damped) {
            v.damper *= v.damper_fall;
        }
        // A few milliseconds in at the start, so a stolen voice's next note doesn't click.
        const float in = std::min(1.0f, static_cast<float>(v.age) / (0.002f * static_cast<float>(rate_)));
        const size_t at = static_cast<size_t>(v.read);
        const float t = static_cast<float>(v.read - static_cast<double>(at));
        const float xl[4] = {frame(data, at - 1, 0), frame(data, at, 0), frame(data, at + 1, 0), frame(data, at + 2, 0)};
        const float xr[4] = {frame(data, at - 1, 1), frame(data, at, 1), frame(data, at + 1, 1), frame(data, at + 2, 1)};
        const float sl = cubic(xl, t);
        const float sr = cubic(xr, t);
        v.low_left += v.lowpass * (sl - v.low_left);
        v.low_right += v.lowpass * (sr - v.low_right);
        const float gain = v.amplitude * v.damper * in;
        left[i] += v.low_left * gain * v.left;
        right[i] += v.low_right * gain * v.right;
        v.read += v.step;
        ++v.age;
    }
}

void SongPlayer::render(float *left, float *right, int frames) {
    std::array<float, kChunk> chunk_left{}, chunk_right{}, old_left{}, old_right{};
    const float volume_step = 1.0f / static_cast<float>(rate_);
    const int volume_step_frames = want_playing_ ? 1 : -1;
    int done = 0;

    while (done < frames && playing()) {
        // Keep only the latest request if the player crosses another room during a fade.
        if (pending_ && !outgoing_.piece && !current_.piece->song.same_piece(pending_->song)) {
            take_pending();
        }

        const int current_bar = frames_to_bar(current_);
        const int outgoing_bar = frames_to_bar(outgoing_);
        int count = std::min({frames - done, kChunk, current_bar, outgoing_bar});
        if (outgoing_.piece) {
            count = std::min(count, fade_remaining_);
        }

        chunk_left.fill(0.0f);
        chunk_right.fill(0.0f);
        advance(current_, count, count == current_bar);
        render_voices(current_, chunk_left.data(), chunk_right.data(), count);
        if (outgoing_.piece) {
            old_left.fill(0.0f);
            old_right.fill(0.0f);
            advance(outgoing_, count, count == outgoing_bar);
            render_voices(outgoing_, old_left.data(), old_right.data(), count);
            for (int i = 0; i < count; ++i) {
                const float t = 1.0f - static_cast<float>(fade_remaining_--) / static_cast<float>(fade_frames_);
                const float mix = t * t * (3.0f - 2.0f * t);
                chunk_left[i] = std::lerp(old_left[i], chunk_left[i], mix);
                chunk_right[i] = std::lerp(old_right[i], chunk_right[i], mix);
            }
            if (fade_remaining_ == 0) {
                clear_track(outgoing_);
            }
        }

        for (int i = 0; i < count; ++i) {
            volume_frames_ = std::clamp(volume_frames_ + volume_step_frames, 0, rate_);
            const float gain = static_cast<float>(volume_frames_) * volume_step * kMaster;
            left[done + i] += soft_clip(chunk_left[i] * gain);
            right[done + i] += soft_clip(chunk_right[i] * gain);
        }
        done += count;

        if (volume_frames_ == 0 && !want_playing_) {
            clear_track(current_);
            clear_track(outgoing_);
        } else if (count == current_bar && pending_ && !outgoing_.piece && current_.piece->song.same_piece(pending_->song)) {
            take_pending();
        }
    }
}

double SongPlayer::heard(double lag) const {
    const double steps = current_.position - lag * current_.piece->bpm / 60.0 * 4.0;
    const double total = current_.piece->loop.totalSteps();
    return std::fmod(std::fmod(steps, total) + total, total);
}

std::vector<int> SongPlayer::chord_tones(double lag) const {
    std::vector<int> tones;
    if (!playing()) {
        return tones;
    }
    const lk::Loop &loop = current_.piece->loop;
    const int slot = std::clamp(static_cast<int>(heard(lag)) / std::max(1, loop.stepsPerSlot), 0, loop.numSlots - 1);
    const lk::LoopChord &chord = loop.chords[static_cast<size_t>(slot)];
    auto add = [&](int pitch) {
        const int pc = lk::mod12(pitch);
        if (std::find(tones.begin(), tones.end(), pc) == tones.end()) {
            tones.push_back(pc);
        }
    };
    add(chord.root);
    for (int i = 0; i < chord.numNotes; ++i) {
        add(chord.notes[static_cast<size_t>(i)]);
    }
    for (int i = 0; i < chord.numBass; ++i) {
        add(chord.bass[static_cast<size_t>(i)]);
    }
    return tones;
}

std::vector<int> SongPlayer::scale_tones() const {
    std::vector<int> tones;
    const auto &scales = lk::getScales();
    const lk::Scale &scale = scales[static_cast<size_t>(std::clamp(song_.scale, 0, static_cast<int>(scales.size()) - 1))];
    for (int degree = 0; degree < lk::numDegrees; ++degree) {
        if (scale.melodyDegrees & (1 << degree)) {
            tones.push_back(lk::mod12(song_.key + scale.steps[static_cast<size_t>(degree)]));
        }
    }
    return tones;
}

double SongPlayer::step_seconds() const { return 60.0 / bpm() / 4.0; }

double SongPlayer::seconds_to_grid(int steps, double lag) const {
    if (!playing() || steps <= 0) {
        return 0;
    }
    const double at = heard(lag);
    const double next = std::ceil(at / steps - 1e-6) * steps;
    return (next - at) * step_seconds();
}

float SongPlayer::sustain() const { return playing() ? current_.piece->sustain : 0.5f; }

std::vector<int16_t> SongPlayer::render_note(int pitch, float velocity, double held, float sustain) {
    std::vector<int16_t> out;
    if (!piano_ready_) {
        return out;
    }
    Track track; // the note and its damper's noise
    track.voices.resize(2);
    Voice &voice = track.voices[0];
    voice.active = true;
    voice.part = lk::Part::melody;
    voice.gate = std::max(1, static_cast<int>(held * rate_));
    voice.order = ++age_counter_;
    strike(voice, pitch, velocity, lk::Part::melody, sustain);

    // At most kStingSeconds, the last tenth of it fading out: a sound effect need not ring as long as the music.
    std::array<float, kChunk> left{}, right{};
    const int most = static_cast<int>(kStingSeconds * rate_);
    const int fade = most / 10;
    out.reserve(static_cast<size_t>(most) * 2);
    int made = 0;
    while (made < most && std::any_of(track.voices.begin(), track.voices.end(), [](const Voice &v) { return v.active; })) {
        left.fill(0.0f);
        right.fill(0.0f);
        render_voices(track, left.data(), right.data(), kChunk);
        for (int i = 0; i < kChunk && made < most; ++i, ++made) {
            const float gain = kMaster * std::min(1.0f, static_cast<float>(most - made) / static_cast<float>(fade));
            out.push_back(static_cast<int16_t>(soft_clip(left[static_cast<size_t>(i)] * gain) * 32767.0f));
            out.push_back(static_cast<int16_t>(soft_clip(right[static_cast<size_t>(i)] * gain) * 32767.0f));
        }
    }
    return out;
}

std::string SongPlayer::chord_name() const {
    if (!playing()) {
        return "";
    }
    const lk::Loop &loop = current_.piece->loop;
    const int slot = std::clamp(static_cast<int>(current_.position) / std::max(1, loop.stepsPerSlot), 0, loop.numSlots - 1);
    return lk::toString(loop.chords[static_cast<size_t>(slot)].name).toStdString();
}

} // namespace bfm
