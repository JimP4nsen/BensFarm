// The Drowned Mill: the race and its beams, and the Miller with his grindstone.

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "bot.h"
#include "check.h"
#include "replay.h"
#include "world.h"

using namespace bf;

namespace {

std::string mill_map() {
    std::ifstream file(BF_MAP_DIR "/miller.txt");
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

// A room with the race across it and a beam over it; Ben starts below the race.
const char *const kRace = "HHHHHHHHHHHH\n"
                          "H::::::::::H\n"
                          "H::::::::::H\n"
                          "H<<<<\"<<<<<H\n"
                          "H<<<<\"<<<<<H\n"
                          "H::::::::::H\n"
                          "H::::@:::::H\n"
                          "HHHHHHHHHHHH\n";

World load(const std::string &map, Setup setup = {}) {
    World w;
    CHECK(w.load_map(map, 3, setup).empty());
    w.no_crits();
    return w;
}

bool saw(const World &w, EventType type, int value = -1) {
    return std::any_of(w.events().begin(), w.events().end(),
                       [&](const Event &e) { return e.type == type && (value < 0 || e.value == value); });
}

bool until(World &w, EventType type, int limit, Input input = {}) {
    for (int i = 0; i < limit; ++i) {
        w.step(input);
        if (saw(w, type)) return true;
    }
    return false;
}

const Enemy *stone(const World &w) {
    for (const Enemy &e : w.enemies()) {
        if (e.kind == EnemyKind::Stone) return &e;
    }
    return nullptr;
}

// Moves Ben's feet to this tile, as the test needs him there.
std::string starting_at(int x, int y, std::string text) {
    text[text.find('@')] = ':';
    std::size_t row = 0;
    for (int i = 0; i < y; ++i) row = text.find('\n', row) + 1;
    text[row + static_cast<std::size_t>(x)] = '@';
    return text;
}

constexpr int kRaceTop = 3 * kTileSize; // pixels
constexpr int kRaceBottom = 5 * kTileSize;

} // namespace

TEST(the_race_carries_ben_along_and_he_wades_across_but_not_up_it) {
    World w = load(starting_at(8, 5, kRace)); // below the race, right of the beam
    for (int i = 0; i < 14; ++i) w.step({0, -kAxisMax}); // into it
    const int x = w.player().x;
    for (int i = 0; i < 30; ++i) w.step({});
    CHECK(w.player().wet);
    CHECK(w.player().x < x); // the water runs left
    CHECK_EQ(w.current_at(w.player().pos()).x, -kRaceSpeed);
    // Upstream: still carried down, more slowly.
    const int before = w.player().x;
    for (int i = 0; i < 30; ++i) w.step({kAxisMax, 0});
    CHECK(w.player().x < before);
    CHECK(w.player().x > before - 30 * kRaceSpeed);
    // Across: he gets out, carried a little way.
    World across = load(starting_at(8, 5, kRace));
    bool splashed = false;
    for (int i = 0; i < 120 && across.player().y > px(kRaceTop - 4); ++i) {
        across.step({0, -kAxisMax});
        splashed = splashed || saw(across, EventType::Splash, 0);
    }
    CHECK(splashed);
    CHECK(across.player().y <= px(kRaceTop - 4));
    CHECK(across.player().x < px(8 * kTileSize + 8) - px(10));
    CHECK(!across.player().wet);
}

TEST(a_beam_swings_ben_across_the_race_without_wetting_him) {
    World w = load(kRace);
    const int start_y = w.player().y;
    w.step({0, -kAxisMax, 0, -kAxisMax, kHitch});
    bool hooked = false;
    bool wet = false;
    for (int i = 0; i < 120; ++i) {
        w.step({});
        hooked = hooked || saw(w, EventType::Hook);
        wet = wet || w.player().wet;
        if (hooked && w.player().state == PlayerState::Walk) break;
    }
    CHECK(hooked);
    CHECK(!wet);
    CHECK(w.player().state == PlayerState::Walk);
    // As far beyond the beam as he started before it, up to the wall.
    CHECK(w.player().y < px(kRaceTop));
    CHECK(start_y - w.player().y > px(kRaceBottom - kRaceTop));
    CHECK(w.player().land.zero());
}

TEST(the_miller_heaves_his_stone_at_ben_and_it_rolls_to_the_wall_leaving_a_furrow) {
    World w = load(mill_map()); // Ben starts off the line of every frame
    const Enemy *m = w.miller();
    CHECK(m != nullptr);
    CHECK(stone(w) != nullptr);
    CHECK(until(w, EventType::Heave, 600));
    CHECK(stone(w)->state == EnemyState::Windup);
    CHECK(until(w, EventType::Roll, 200));
    CHECK_EQ(stone(w)->turn, 0); // nothing in the way: it will not jam
    const int health = w.player().health;
    bool hurt = false;
    for (int i = 0; i < 120 && stone(w)->state == EnemyState::Act; ++i) {
        w.step({});
        hurt = hurt || saw(w, EventType::PlayerHurt);
    }
    CHECK(hurt);
    CHECK(w.player().health < health);
    CHECK(stone(w)->state == EnemyState::Recover);
    CHECK_EQ(static_cast<int>(w.furrows().size()), 1);
    // The furrow runs the way the stone rolled: down the room.
    const Furrow &f = w.furrows().front();
    const Vec middle{(f.from.x + f.to.x) / 2, (f.from.y + f.to.y) / 2};
    CHECK(w.current_at(middle).y > 0);
    // He cannot be hurt now, and then he hauls it back.
    CHECK(!w.vulnerable(*w.miller()));
    CHECK(until(w, EventType::Haul, 120));
    for (int i = 0; i < 400 && stone(w)->state != EnemyState::Chase; ++i) w.step({});
    CHECK(stone(w)->state == EnemyState::Chase);
    const Vec end = w.furrows().front().to;
    for (int i = 0; i < kFurrowSteps; ++i) w.step({});
    CHECK(std::none_of(w.furrows().begin(), w.furrows().end(), [end](const Furrow &f) { return f.to == end; })); // drained
}

TEST(a_frame_jams_the_stone_and_only_then_can_the_miller_be_hurt) {
    World w = load(starting_at(15, 14, mill_map())); // behind the middle frame
    CHECK(!w.vulnerable(*w.miller())); // before the jam he cannot be hurt
    CHECK(until(w, EventType::Roll, 800));
    CHECK_EQ(stone(w)->turn, 1);
    CHECK(until(w, EventType::Jam, 200));
    CHECK(w.player().health == kPlayerHealth); // behind the frame, it never reached him
    CHECK(w.miller()->state == EnemyState::Pinned);
    CHECK(w.vulnerable(*w.miller()));
    // Up beside the furrow, and strike.
    int hits = 0;
    for (int i = 0; i < 2 * kStrainSteps && w.miller()->state == EnemyState::Pinned; ++i) {
        w.step(bf_test::mill_input(w, i));
        hits += saw(w, EventType::Hit) ? 1 : 0;
    }
    CHECK(hits > 0);
    CHECK(w.miller()->health < w.miller()->max_health);
    CHECK(w.miller()->state != EnemyState::Pinned); // the stone came free
    CHECK(stone(w)->state == EnemyState::Sweep);
}

TEST(at_half_his_health_the_sluice_opens_and_furrows_stay) {
    World w = load(starting_at(15, 14, mill_map()));
    CHECK(until(w, EventType::Jam, 1000));
    bool fierce = false;
    for (int i = 0; i < 60 * 60 * 3 && w.miller(); ++i) {
        w.step(bf_test::mill_input(w, i));
        if (saw(w, EventType::Fierce)) {
            fierce = true;
            break;
        }
    }
    CHECK(fierce);
    CHECK(w.flooded(*w.miller()));
    for (const Furrow &f : w.furrows()) CHECK_EQ(f.life, kFloodFurrowSteps);
}

namespace {

struct MillRun {
    World world;
    Replay replay;
    int steps = 0;
    int jams = 0;
};

MillRun play_mill(std::uint64_t seed, Setup setup, bool bait = true, int limit = 60 * 60 * 5) {
    MillRun run;
    run.replay.map = mill_map();
    run.replay.seed = seed;
    run.replay.setup = setup;
    CHECK(run.world.load_map(run.replay.map, seed, setup).empty());
    for (; run.steps < limit && !run.world.room_clear() && run.world.player().state != PlayerState::Dead; ++run.steps) {
        const Input in = bf_test::mill_input(run.world, run.steps, bait);
        run.replay.inputs.push_back(in);
        run.world.step(in);
        run.jams += saw(run.world, EventType::Jam) ? 1 : 0;
    }
    run.replay.expect = run.world.checksum();
    return run;
}

} // namespace

TEST(the_miller_can_be_beaten_with_every_weapon) {
    constexpr int kSeeds = 10;
    for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
        int won = 0;
        int health = 0;
        int seconds = 0;
        int jams = 0;
        for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) {
            Setup setup;
            setup.held = static_cast<Weapon>(weapon);
            const MillRun run = play_mill(seed, setup);
            if (!run.world.room_clear()) continue;
            ++won;
            health += run.world.player().health;
            seconds += run.steps / kStepsPerSecond;
            jams += run.jams;
        }
        std::printf("  bot against the Miller with the %s: won %d of %d, health left %d, %d s, %d jams\n",
                    bf_test::weapon_name(weapon), won, kSeeds, won ? health / won : 0, won ? seconds / won : 0,
                    won ? jams / won : 0);
        CHECK(won * 2 >= kSeeds);
    }
}

TEST(a_bot_that_never_baits_the_stone_cannot_win) {
    for (std::uint64_t seed = 1; seed <= 3; ++seed) {
        const MillRun run = play_mill(seed, {}, false, 60 * 60 * 2);
        CHECK(!run.world.room_clear());
        CHECK_EQ(run.jams, 0);
        CHECK(run.world.miller() != nullptr && run.world.miller()->health == run.world.miller()->max_health);
    }
}

TEST(the_mill_can_be_replayed) {
    const MillRun run = play_mill(5, {});
    Replay read;
    CHECK(parse_replay(format_replay(run.replay), read).empty());
    CHECK_EQ(run_replay(read).checksum(), run.world.checksum());
    CHECK(run.world.room_clear());
    CHECK(run.world.miller() == nullptr);
    CHECK(stone(run.world) == nullptr);
}
