#include <algorithm>
#include <chrono>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "check.h"
#include "music/song_player.h"

namespace {

bfm::SongDesc forest_song() {
    bfm::SongDesc song;
    song.mood = bfm::mood_index("Sunday Morning");
    song.key = bfm::key_index("D");
    song.scale = bfm::scale_index("Dorian");
    song.bars = 8;
    song.chord_seed = 11;
    song.rhythm_seed = 5;
    song.melody_seed = 5;
    return song;
}

std::unique_ptr<lk::Loop> make_loop(const bfm::SongDesc &song, float energy) {
    auto loop = std::make_unique<lk::Loop>();
    lk::generate(*loop, bfm::settings_for(song, energy));
    return loop;
}

std::vector<int> pitches_of(const lk::Loop &loop, lk::Part part) {
    std::vector<int> pitches;
    for (int i = 0; i < loop.numNotes; ++i) {
        if (loop.notes[static_cast<size_t>(i)].part == part) {
            pitches.push_back(loop.notes[static_cast<size_t>(i)].pitch);
        }
    }
    return pitches;
}

std::vector<std::string> chord_names(const lk::Loop &loop) {
    std::vector<std::string> names;
    for (int i = 0; i < loop.numSlots; ++i) {
        names.push_back(lk::toString(loop.chords[static_cast<size_t>(i)].name).toStdString());
    }
    return names;
}

} // namespace

// JUCE's Random, which the seeds of the DustyKeys loops depend on.
TEST(music_random_is_juces) {
    juce::Random r(1);
    CHECK_EQ(r.nextInt(), 384748); // (1 * 0x5deece66d + 11) >> 16: JUCE does not scramble the seed
    CHECK_EQ(r.nextInt(), -1151252339);
    juce::Random a(42), b(42);
    for (int i = 0; i < 100; ++i) {
        CHECK(a.nextFloat() == b.nextFloat());
    }
    juce::Random c(7);
    for (int i = 0; i < 1000; ++i) {
        const float f = c.nextFloat();
        CHECK(f >= 0.0f && f < 1.0f);
    }
}

TEST(music_names) {
    CHECK_EQ(bfm::key_index("C"), 0);
    CHECK_EQ(bfm::key_index("bb"), 10);
    CHECK_EQ(bfm::key_index("F#"), 6);
    CHECK_EQ(bfm::key_index("H"), -1);
    CHECK_EQ(bfm::scale_index("dorian"), 2);
    CHECK_EQ(bfm::scale_index("Minor Pentatonic"), 9);
    CHECK_EQ(bfm::mood_index("Study Session"), 0);
    CHECK(bfm::mood_index("Cinematic") > 0);
    CHECK(bfm::mood_index("Cinematic") < static_cast<int>(lk::getStyles().size()));
    CHECK_EQ(bfm::mood_index("Polka"), -1);
    CHECK_EQ(bfm::playing_index("Arpeggiated"), 3);
}

TEST(music_loops_are_deterministic) {
    const auto a = make_loop(forest_song(), 0.5f);
    const auto b = make_loop(forest_song(), 0.5f);
    CHECK(a->numNotes > 50);
    CHECK_EQ(a->numNotes, b->numNotes);
    CHECK(pitches_of(*a, lk::Part::melody) == pitches_of(*b, lk::Part::melody));
    CHECK_EQ(a->numBars, 8);
    CHECK(a->notes[0].start >= 0.0f);
    for (int i = 1; i < a->numNotes; ++i) {
        CHECK(a->notes[static_cast<size_t>(i)].start >= a->notes[static_cast<size_t>(i) - 1].start);
    }
}

// A room's own melody seed: the same chords, another tune.
TEST(music_melody_seed_keeps_the_chords) {
    auto other = forest_song();
    other.rhythm_seed = 6;
    other.melody_seed = 6;
    const auto a = make_loop(forest_song(), 0.5f);
    const auto b = make_loop(other, 0.5f);
    CHECK(chord_names(*a) == chord_names(*b));
    CHECK(pitches_of(*a, lk::Part::melody) != pitches_of(*b, lk::Part::melody));
    CHECK(forest_song().same_piece(other));

    auto next_area = forest_song();
    next_area.chord_seed = 12;
    CHECK(!forest_song().same_piece(next_area));
}

TEST(music_energy_thins_and_fills) {
    const auto low = make_loop(forest_song(), 0.0f);
    const auto mid = make_loop(forest_song(), 0.5f);
    const auto high = make_loop(forest_song(), 1.0f);
    CHECK(low->numNotes < mid->numNotes);
    CHECK(mid->numNotes < high->numNotes);
    CHECK(chord_names(*low) == chord_names(*high));
}

TEST(music_every_mood_and_scale_makes_a_loop) {
    for (int mood = 0; mood < static_cast<int>(lk::getStyles().size()); ++mood) {
        for (int scale = 0; scale < static_cast<int>(lk::getScales().size()); ++scale) {
            auto song = forest_song();
            song.mood = mood;
            song.scale = scale;
            const auto loop = make_loop(song, 0.5f);
            CHECK(loop->numNotes > 0);
        }
    }
}

namespace {

struct Rendered {
    std::vector<float> left, right;
    float peak = 0;
    double energy = 0;
};

Rendered render(bfm::SongPlayer &player, int frames) {
    Rendered r;
    r.left.assign(static_cast<size_t>(frames), 0.0f);
    r.right.assign(static_cast<size_t>(frames), 0.0f);
    player.render(r.left.data(), r.right.data(), frames);
    for (int i = 0; i < frames; ++i) {
        const float s = r.left[static_cast<size_t>(i)];
        r.peak = std::max(r.peak, std::fabs(s));
        r.energy += static_cast<double>(s) * s;
    }
    return r;
}

} // namespace

TEST(music_player_plays_and_stops) {
    constexpr int rate = 32000;
    bfm::SongPlayer player(rate);
    CHECK(!player.playing());
    player.play(forest_song());
    CHECK(player.playing());
    const Rendered first = render(player, rate * 4);
    CHECK(first.energy > 1.0);
    CHECK(first.peak < 1.0f);
    CHECK(player.chord_name() != "");

    player.stop();
    render(player, rate * 2); // the fade
    CHECK(!player.playing());
    const Rendered after = render(player, rate);
    CHECK(after.peak == 0.0f);
}

// New seeds and energies for the same piece go on at the next bar line, from where the loop was.
TEST(music_player_changes_on_the_bar_line) {
    constexpr int rate = 32000;
    bfm::SongPlayer player(rate);
    const bfm::SongDesc song = forest_song();
    player.play(song);
    const double bar = player.loop()->barSteps;
    const double steps_per_sample = player.bpm() / 60.0 * 4.0 / rate;
    const int bar_samples = static_cast<int>(bar / steps_per_sample);

    render(player, bar_samples / 2);
    auto next = song;
    next.melody_seed = 99;
    player.play(next);
    player.set_energy(1.0f);
    CHECK(player.loop() != nullptr);
    const int notes_before = player.loop()->numNotes;
    render(player, bar_samples / 4);
    CHECK_EQ(player.loop()->numNotes, notes_before); // still the old loop, mid-bar
    render(player, bar_samples / 2);                 // over the bar line
    CHECK(player.loop()->numNotes != notes_before);
    CHECK(player.position() > bar && player.position() < 2 * bar); // went on in the second bar
}

TEST(music_player_crossfades_into_another_piece) {
    constexpr int rate = 32000;
    bfm::SongPlayer player(rate), outgoing(rate), incoming(rate);
    player.play(forest_song());
    outgoing.play(forest_song());
    render(player, rate);
    render(outgoing, rate);
    auto other = forest_song();
    other.mood = bfm::mood_index("Late Night");
    other.chord_seed = 3;
    incoming.play(other);

    player.play(other);
    const auto blended = render(player, rate * 3 / 2);
    const auto old_piece = render(outgoing, rate * 3 / 2);
    const auto new_piece = render(incoming, rate * 3 / 2);
    CHECK_EQ(player.bpm(), incoming.bpm());
    CHECK(std::fabs(player.position() - incoming.position()) < 1e-6);
    CHECK(std::fabs(blended.left[0] - old_piece.left[0]) < 1e-5f);
    double difference_from_old = 0;
    double difference_from_new = 0;
    for (int i = rate / 2; i < rate; ++i) {
        difference_from_old += std::fabs(blended.left[i] - old_piece.left[i]);
        difference_from_new += std::fabs(blended.left[i] - new_piece.left[i]);
    }
    CHECK(difference_from_old > 1.0);
    CHECK(difference_from_new > 1.0);

    const auto after = render(player, rate / 4);
    const auto expected = render(incoming, rate / 4);
    CHECK(after.left == expected.left);
}

// What a room change costs: one loop generated on the game's thread.
TEST(music_generation_is_quick) {
    const auto start = std::chrono::steady_clock::now();
    for (int seed = 1; seed <= 20; ++seed) {
        auto song = forest_song();
        song.melody_seed = seed;
        make_loop(song, 0.5f);
    }
    const auto ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count() / 20.0;
    std::printf("  music: %.2f ms per loop\n", ms);
    CHECK(ms < 50.0);
}

// Sound effects join the music: the chord one hears (lag seconds behind what was rendered), the scale, the beat.
TEST(music_player_tells_sound_effects_the_chord_and_beat) {
    constexpr int rate = 32000;
    bfm::SongPlayer player(rate);
    CHECK(player.chord_tones(0).empty());
    CHECK(player.seconds_to_grid(4, 0) == 0.0);
    CHECK(player.render_note(60, 0.6f, 0.2, 0.5f).empty()); // no piano loaded

    player.play(forest_song()); // D Dorian
    const std::vector<int> scale = player.scale_tones();
    CHECK_EQ(static_cast<int>(scale.size()), 7);
    CHECK_EQ(scale[0], 2);
    CHECK(std::find(scale.begin(), scale.end(), 11) != scale.end()); // Dorian's major sixth

    render(player, rate * 3 / 2);
    const lk::Loop &loop = *player.loop();
    const int slot = static_cast<int>(player.position()) / loop.stepsPerSlot;
    const std::vector<int> tones = player.chord_tones(0);
    CHECK(tones.size() >= 3);
    CHECK_EQ(tones[0], lk::mod12(loop.chords[static_cast<size_t>(slot)].root));
    for (int tone : tones) {
        CHECK(std::find(scale.begin(), scale.end(), tone) != scale.end());
    }
    // A lag of one slot looks back at the chord before.
    const double slot_seconds = loop.stepsPerSlot * player.step_seconds();
    const int before = (slot + loop.numSlots - 1) % loop.numSlots;
    const double into_slot = (player.position() - slot * loop.stepsPerSlot) * player.step_seconds();
    CHECK_EQ(player.chord_tones(into_slot + slot_seconds * 0.5)[0], lk::mod12(loop.chords[static_cast<size_t>(before)].root));

    const double to_beat = player.seconds_to_grid(4, 0);
    CHECK(to_beat >= 0.0 && to_beat <= 4 * player.step_seconds() + 1e-9);
    const double at = player.position() + to_beat / player.step_seconds();
    CHECK(std::fabs(at / 4 - std::round(at / 4)) < 1e-6);
}
