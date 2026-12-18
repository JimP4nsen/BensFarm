#include "music_synth.h"

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <cstring>
#include <string>
#include <vector>

namespace godot {

namespace {

std::string to_std(const String &s) { return s.utf8().get_data(); }

} // namespace

void MusicSynth::set_mix_rate(int rate) {
    if (rate != rate_ || !player_) {
        rate_ = rate;
        player_ = std::make_unique<bfm::SongPlayer>(rate_);
    }
}

bfm::SongPlayer &MusicSynth::player() {
    if (!player_) {
        player_ = std::make_unique<bfm::SongPlayer>(rate_);
    }
    return *player_;
}

PackedStringArray MusicSynth::play(const Dictionary &song) {
    PackedStringArray problems;
    bfm::SongDesc desc;
    auto lookup = [&](const char *field, int (*index)(const std::string &), int &into) {
        if (!song.has(field)) {
            return;
        }
        const String name = song[field];
        const int found = index(to_std(name));
        if (found < 0) {
            problems.push_back(String("unknown ") + field + ": " + name);
        } else {
            into = found;
        }
    };
    lookup("mood", &bfm::mood_index, desc.mood);
    lookup("playing", &bfm::playing_index, desc.playing);
    lookup("key", &bfm::key_index, desc.key);
    lookup("scale", &bfm::scale_index, desc.scale);
    desc.bars = song.get("bars", desc.bars);
    desc.octave = song.get("octave", desc.octave);
    desc.bpm = song.get("bpm", desc.bpm);
    desc.complexity = song.get("complexity", desc.complexity);
    desc.chord_seed = song.get("chords", desc.chord_seed);
    desc.rhythm_seed = song.get("rhythm", desc.rhythm_seed);
    desc.melody_seed = song.get("melody", desc.melody_seed);
    player().play(desc);
    return problems;
}

void MusicSynth::stop() { player().stop(); }
void MusicSynth::set_energy(float energy) { player().set_energy(energy); }
PackedStringArray MusicSynth::load_piano(const String &folder) {
    PackedStringArray problems;
    const String index = FileAccess::get_file_as_string(folder.path_join("index.txt"));
    if (index.is_empty()) {
        problems.push_back("no " + folder.path_join("index.txt"));
        return problems;
    }
    // The layer numbers, softest first: each becomes the next of the player's layers.
    std::vector<int> layers;
    const PackedStringArray lines = index.split("\n", false);
    for (const String &line : lines) {
        const PackedStringArray f = line.strip_edges().split(" ", false);
        if (f.size() == 5 && f[0] == "note" && std::find(layers.begin(), layers.end(), f[3].to_int()) == layers.end()) {
            layers.push_back(static_cast<int>(f[3].to_int()));
        }
    }
    std::sort(layers.begin(), layers.end());
    if (static_cast<int>(layers.size()) != bfm::SongPlayer::kPianoLayers) {
        problems.push_back(String::num_int64(static_cast<int64_t>(layers.size())) + " velocity layers, want "
                           + String::num_int64(bfm::SongPlayer::kPianoLayers));
        return problems;
    }
    for (const String &line : lines) {
        const PackedStringArray f = line.strip_edges().split(" ", false);
        if (f.size() != 5) {
            continue;
        }
        const PackedByteArray bytes = FileAccess::get_file_as_bytes(folder.path_join(f[1]));
        const int key = static_cast<int>(f[2].to_int());
        bool ok;
        if (f[0] == "release") {
            ok = player().add_piano_release(key, bytes.ptr(), static_cast<size_t>(bytes.size()));
        } else {
            const int layer = static_cast<int>(std::find(layers.begin(), layers.end(), f[3].to_int()) - layers.begin());
            ok = player().add_piano_note(key, layer, f[4].to_float(), bytes.ptr(), static_cast<size_t>(bytes.size()));
        }
        if (!ok) {
            problems.push_back("cannot decode " + f[1]);
        }
    }
    if (!player().piano_ready()) {
        problems.push_back("a key is missing a layer");
    }
    return problems;
}

float MusicSynth::get_energy() const { return player_ ? player_->energy() : 0.5f; }
bool MusicSynth::is_playing() const { return player_ && player_->playing(); }

PackedVector2Array MusicSynth::render(int frames) {
    PackedVector2Array out;
    if (frames <= 0) {
        return out;
    }
    std::vector<float> left(static_cast<size_t>(frames), 0.0f), right(static_cast<size_t>(frames), 0.0f);
    player().render(left.data(), right.data(), frames);
    out.resize(frames);
    Vector2 *w = out.ptrw();
    for (int i = 0; i < frames; ++i) {
        w[i] = Vector2(left[static_cast<size_t>(i)], right[static_cast<size_t>(i)]);
    }
    return out;
}

namespace {

PackedInt32Array to_packed(const std::vector<int> &values) {
    PackedInt32Array out;
    for (int v : values) {
        out.push_back(v);
    }
    return out;
}

} // namespace

PackedInt32Array MusicSynth::get_chord_tones(float lag) const {
    return player_ ? to_packed(player_->chord_tones(lag)) : PackedInt32Array();
}

PackedInt32Array MusicSynth::get_scale_tones() const { return player_ ? to_packed(player_->scale_tones()) : PackedInt32Array(); }
float MusicSynth::get_step_seconds() const { return player_ ? static_cast<float>(player_->step_seconds()) : 60.0f / 96.0f / 4.0f; }

float MusicSynth::get_time_to_grid(int steps, float lag) const {
    return player_ ? static_cast<float>(player_->seconds_to_grid(steps, lag)) : 0.0f;
}

bool MusicSynth::is_piano_ready() const { return player_ && player_->piano_ready(); }

float MusicSynth::get_sustain() const { return player_ ? player_->sustain() : 0.5f; }

PackedByteArray MusicSynth::render_note(int pitch, float velocity, float held, float sustain) const {
    if (!player_) {
        return PackedByteArray();
    }
    const std::vector<int16_t> frames = player_->render_note(pitch, velocity, held, sustain);
    PackedByteArray out;
    out.resize(static_cast<int64_t>(frames.size() * sizeof(int16_t)));
    std::memcpy(out.ptrw(), frames.data(), frames.size() * sizeof(int16_t)); // little-endian, as AudioStreamWAV wants
    return out;
}

String MusicSynth::get_chord() const { return player_ ? String::utf8(player_->chord_name().c_str()) : String(); }

int MusicSynth::get_bar() const {
    if (!player_ || !player_->loop()) {
        return 0;
    }
    return static_cast<int>(player_->position()) / player_->loop()->barSteps;
}

PackedStringArray MusicSynth::get_moods() {
    PackedStringArray names;
    for (const lk::Style &style : lk::getStyles()) {
        names.push_back(style.name);
    }
    return names;
}

PackedStringArray MusicSynth::get_scales() {
    PackedStringArray names;
    for (const lk::Scale &scale : lk::getScales()) {
        names.push_back(scale.name);
    }
    return names;
}

void MusicSynth::_bind_methods() {
    ClassDB::bind_method(D_METHOD("set_mix_rate", "rate"), &MusicSynth::set_mix_rate);
    ClassDB::bind_method(D_METHOD("play", "song"), &MusicSynth::play);
    ClassDB::bind_method(D_METHOD("stop"), &MusicSynth::stop);
    ClassDB::bind_method(D_METHOD("set_energy", "energy"), &MusicSynth::set_energy);
    ClassDB::bind_method(D_METHOD("load_piano", "folder"), &MusicSynth::load_piano);
    ClassDB::bind_method(D_METHOD("get_energy"), &MusicSynth::get_energy);
    ClassDB::bind_method(D_METHOD("is_playing"), &MusicSynth::is_playing);
    ClassDB::bind_method(D_METHOD("render", "frames"), &MusicSynth::render);
    ClassDB::bind_method(D_METHOD("get_chord_tones", "lag"), &MusicSynth::get_chord_tones);
    ClassDB::bind_method(D_METHOD("get_scale_tones"), &MusicSynth::get_scale_tones);
    ClassDB::bind_method(D_METHOD("get_step_seconds"), &MusicSynth::get_step_seconds);
    ClassDB::bind_method(D_METHOD("get_time_to_grid", "steps", "lag"), &MusicSynth::get_time_to_grid);
    ClassDB::bind_method(D_METHOD("is_piano_ready"), &MusicSynth::is_piano_ready);
    ClassDB::bind_method(D_METHOD("get_sustain"), &MusicSynth::get_sustain);
    ClassDB::bind_method(D_METHOD("render_note", "pitch", "velocity", "held", "sustain"), &MusicSynth::render_note);
    ClassDB::bind_method(D_METHOD("get_chord"), &MusicSynth::get_chord);
    ClassDB::bind_method(D_METHOD("get_bar"), &MusicSynth::get_bar);
    ClassDB::bind_static_method("MusicSynth", D_METHOD("get_moods"), &MusicSynth::get_moods);
    ClassDB::bind_static_method("MusicSynth", D_METHOD("get_scales"), &MusicSynth::get_scales);
}

} // namespace godot
