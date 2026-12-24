// The Drowned Mill: the race and its beams, and the Miller with his grindstone.

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "bot.h"
#include "check.h"
#include "farm.h"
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

// --- The floors before him ------------------------------------------------------------------

namespace {

std::string map_named(const std::string &name) {
    std::ifstream file(BF_MAP_DIR "/" + name + ".txt");
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

Setup in_mill(int depth, int room) {
    Setup s;
    s.dungeon = Dungeon::Mill;
    s.depth = depth;
    s.room = room;
    s.weapon = 2; // as somebody who has beaten the Rootmother
    s.food = {3, 1};
    return s;
}

const Enemy *snail(const World &w) {
    for (const Enemy &e : w.enemies()) {
        if (e.kind == EnemyKind::Snail) return &e;
    }
    return nullptr;
}

// A snail in the race of kRace, awake; Ben stands dry below it, or in the water beside it.
World with_snail(bool ben_dry = true) {
    World w = load(starting_at(8, ben_dry ? 6 : 5, kRace));
    if (!ben_dry) {
        for (int i = 0; i < 14; ++i) w.step({0, -kAxisMax});
    }
    w.spawn(EnemyKind::Snail, px(8 * kTileSize + 8), px(3 * kTileSize + 12));
    for (int i = 0; i < kEmergeSteps + 1; ++i) w.step(ben_dry ? Input{} : Input{kAxisMax, 0}); // against the race
    return w;
}

} // namespace

TEST(a_snail_in_the_race_clings_there_and_its_shell_stops_every_blow) {
    World w = with_snail(false);
    CHECK(w.player().wet);
    CHECK(w.shelled(*snail(w)) && !w.vulnerable(*snail(w)));
    int blocked = 0;
    for (int i = 0; i < 240; ++i) {
        const Vec to = with_length(snail(w)->pos() - w.player().pos(), kAxisMax);
        w.step({to.x, to.y, to.x, to.y, i % 2 == 0 ? kAttack : 0});
        blocked += saw(w, EventType::Block);
        CHECK(!saw(w, EventType::Hit));
        CHECK(w.in_water(snail(w)->pos()));
    }
    CHECK(blocked > 0);
    CHECK_EQ(snail(w)->health, snail(w)->max_health);
    CHECK_EQ(w.setup().mastery, 0);
}

TEST(the_rope_flips_a_snail_only_for_somebody_who_stands_dry) {
    World w = with_snail();
    CHECK(!w.player().wet);
    bool flipped = false;
    for (int i = 0; i < 60 && !flipped; ++i) {
        w.step({0, 0, 0, -kAxisMax, i == 0 ? kHitch : 0});
        flipped = saw(w, EventType::Flip);
    }
    CHECK(flipped);
    CHECK(snail(w)->state == EnemyState::Stunned && w.vulnerable(*snail(w)));
    const int before = snail(w)->health;
    CHECK(until(w, EventType::Hit, 30, {0, 0, 0, -kAxisMax, kAttack}));
    CHECK_EQ(before - snail(w)->health, 2 * spec(Weapon::Scythe).swings[0].damage); // on its back: double
    // Left alone it rights itself and is back in the race, closed.
    for (int i = 0; i < kStunSteps + 200 && !w.shelled(*snail(w)); ++i) w.step({0, kAxisMax / 4});
    CHECK(w.shelled(*snail(w)));

    World wet = with_snail(false);
    bool hooked = false;
    for (int i = 0; i < 60; ++i) {
        const Vec to = with_length(snail(wet)->pos() - wet.player().pos(), kAxisMax);
        wet.step({kAxisMax, 0, to.x, to.y, i == 0 ? kHitch : 0});
        hooked = hooked || saw(wet, EventType::Hook);
        CHECK(!saw(wet, EventType::Flip));
    }
    CHECK(hooked);
}

TEST(a_snails_jet_pushes_ben_and_can_be_batted_back_at_its_shell) {
    World w = with_snail();
    CHECK(until(w, EventType::PlayerHurt, 600));
    CHECK_EQ(w.last_hurt_by(), static_cast<int>(EnemyKind::Snail));
    CHECK(length(w.player().knock) >= kJetPush - 16);
    CHECK_EQ(kPlayerHealth - w.player().health, spec(EnemyKind::Snail).damage);
    CHECK_EQ(static_cast<int>(w.shots().size()), 0); // one jet, not three seeds
}

TEST(mill_rooms_have_all_they_need) {
    for (int depth = 0; depth < kMillFloorCount; ++depth) {
        for (int room = 1; room <= floor_spec(depth, Dungeon::Mill).rooms; ++room) {
            const Setup here = in_mill(depth, room);
            const Room &spec = *room_spec(depth, room, Dungeon::Mill);
            CHECK(room_map(here) == spec.map);
            TileMap map;
            const std::string problem = map.load(shape_room(map_named(spec.map), here));
            if (!problem.empty()) std::printf("%s: %s\n", spec.map, problem.c_str());
            CHECK(problem.empty());
            CHECK(map.width() * kTileSize >= 480 && map.height() * kTileSize >= 270);
            int gates = 0, doors = 0, chests = 0, ropes = 0, beams = 0, race = 0;
            for (int y = 0; y < map.height(); ++y) {
                for (int x = 0; x < map.width(); ++x) {
                    const char tile = map.at(x, y);
                    gates += tile == 'e';
                    doors += tile == 'd' && !map.solid(x, y + 1);
                    chests += tile == 'k' && !map.solid(x, y + 1);
                    ropes += tile == 'U';
                    beams += tile == '"' && map.at(x, y - 1) != '"';
                    race += tile == '<' || tile == '>';
                    if (tile == '"') CHECK(map.flow(x, y) != 0);
                }
            }
            CHECK(spec.boss ? gates == 0 : gates >= 3);
            CHECK_EQ(ropes, 1);
            CHECK(beams >= 2 && race >= 20);
            const bool leads_on = next_room(here).room > 0;
            CHECK_EQ(doors, leads_on ? 1 : 0);
            CHECK_EQ(chests, leads_on || spec.boss ? 0 : 1);
        }
    }
}

namespace {

struct FloorRun {
    int rooms = 0;
    int steps = 0;
    int flips = 0;
    Setup left;
    Replay last; // its last room
};

FloorRun play_floor(int depth, std::uint64_t seed, int reaction, bool rope = true, int seconds = 180) {
    FloorRun run;
    run.left = in_mill(depth, 1);
    const int rooms = floor_spec(depth, Dungeon::Mill).rooms;
    for (int room = 1; room <= rooms; ++room) {
        run.left.room = room;
        run.last = {};
        run.last.map = shape_room(map_named(room_map(run.left)), run.left);
        run.last.seed = seed * 10 + static_cast<std::uint64_t>(room);
        run.last.setup = run.left;
        World w;
        CHECK(w.load_map(run.last.map, run.last.seed, run.left).empty());
        for (int i = 0; i < 60 * seconds && !w.room_clear() && w.player().state != PlayerState::Dead; ++i, ++run.steps) {
            Input in = bf_test::mill_floor_input(w, i, reaction, rope);
            if (i % 480 < 24) in = {i % 960 < 24 ? 180 : -180, 180}; // gets past a post it walks against
            if (i % 2 == 0 && w.player().health <= kPlayerHealth - kCarrotHeal) in.buttons |= kEatCarrot;
            if (i % 2 == 0 && room == rooms) in.buttons |= kEatPepper;
            run.last.inputs.push_back(in);
            w.step(in);
            run.flips += saw(w, EventType::Flip);
        }
        run.last.expect = w.checksum();
        run.left = w.setup();
        if (!w.room_clear()) break;
        ++run.rooms;
    }
    return run;
}

} // namespace

TEST(the_floors_of_the_mill_can_be_cleared) {
    constexpr int kRuns = 20;
    for (int depth = 0; depth < kMillFloorCount - 1; ++depth) {
        const int rooms = floor_spec(depth, Dungeon::Mill).rooms;
        for (const int reaction : {18, 1000}) {
            int cleared = 0, health = 0, seconds = 0, flips = 0;
            for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
                const FloorRun run = play_floor(depth, seed, reaction);
                CHECK(run.rooms == rooms || run.left.health == 0 || run.steps < 60 * 180); // nobody gets stuck
                cleared += run.rooms;
                health += run.left.health;
                seconds += run.steps / kStepsPerSecond;
                flips += run.flips;
            }
            std::printf("  bot, floor %d of the mill, %s: rooms %.1f of %d, health %d, %d s, %.1f flips\n", depth + 1,
                        reaction < 1000 ? "rolling" : "never rolling", 1.0 * cleared / kRuns, rooms, health / kRuns,
                        seconds / kRuns, 1.0 * flips / kRuns);
            if (reaction < 1000) CHECK(cleared * 4 >= kRuns * rooms * 3);
        }
    }
}

TEST(without_the_rope_the_mills_first_room_cannot_be_cleared) {
    for (std::uint64_t seed = 1; seed <= 3; ++seed) CHECK_EQ(play_floor(0, seed, 18, false, 90).rooms, 0);
}

TEST(a_mill_room_can_be_replayed) {
    const FloorRun run = play_floor(0, 4, 18);
    Replay read;
    CHECK(parse_replay(format_replay(run.last), read).empty());
    CHECK(read.setup == run.last.setup);
    CHECK_EQ(run_replay(read).checksum(), run.last.expect);
}

// --- At home ----------------------------------------------------------------------------------

TEST(the_mill_opens_floor_by_floor_and_leaves_the_cellar_alone) {
    TileMap map;
    CHECK(map.load(map_named("farm")).empty());
    Farm farm;
    farm.start(map);
    CHECK_EQ(farm.begin_run(2, Dungeon::Mill).depth, 0);
    Setup left = farm.begin_run(0, Dungeon::Mill);
    CHECK(left.dungeon == Dungeon::Mill && left.room == 1 && left.layout == 0u);
    CHECK(farm.descended()); // one run a day, whichever way
    left.room = left.cleared = floor_spec(0, Dungeon::Mill).rooms;
    farm.end_run(left, true);
    CHECK_EQ(farm.mill_depth(), 0);
    farm.end_run(left, false);
    CHECK_EQ(farm.mill_depth(), 1);
    CHECK_EQ(farm.depth(), 0); // the cellar's floors are counted apart
    CHECK_EQ(next_room(left).room, 0);

    left = farm.begin_run(1, Dungeon::Mill);
    CHECK_EQ(left.depth, 1);
    left.room = left.cleared = floor_spec(1, Dungeon::Mill).rooms;
    const Setup boss = next_room(left);
    CHECK(boss.dungeon == Dungeon::Mill && boss.depth == boss_floor(Dungeon::Mill) && boss.room == 1);
    CHECK(room_map(boss) == "miller");
    farm.end_run(left, true); // cleared: his room is open, also after a defeat
    CHECK_EQ(farm.mill_depth(), 2);
    Setup won = boss;
    farm.end_run(won, true);
    CHECK(!farm.flag("beat_miller"));
    won.cleared = 1;
    farm.end_run(won, false);
    CHECK(farm.flag("beat_miller") && !farm.flag("beat_rootmother"));
    CHECK_EQ(farm.depth(), 0);
    farm.sleep(); // the game is saved in the morning only
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
}

TEST(the_miller_in_a_run_clears_his_room_and_can_be_left) {
    Setup setup = in_mill(boss_floor(Dungeon::Mill), 1);
    const MillRun run = play_mill(2, setup);
    CHECK(run.world.room_clear());
    CHECK_EQ(run.world.setup().cleared, 1);
    CHECK(run.world.map().at(run.world.map().spawn_x() + 2, run.world.map().spawn_y()) == 'U');
}

TEST(the_pump_waters_both_fields_every_morning_but_not_the_meadow) {
    const std::string text = map_named("farm");
    TileMap map;
    CHECK(map.load(text).empty());
    Farm farm;
    farm.start(map);
    farm.set_flag("fixed_fence", true);
    CHECK(farm.load(farm.save(), map).empty()); // with the second field
    farm.add(Item::CarrotSeed, 200);
    // One plot of the meadow, sown as the others are.
    int mx = -1, my = -1;
    for (int y = 0; y < map.height() && mx < 0; ++y) {
        for (int x = 0; x < map.width() && mx < 0; ++x) {
            if (map.at(x, y) == '\\') mx = x, my = y;
        }
    }
    CHECK(farm.work(mx, my, Item::CarrotSeed) == Work::Till);
    farm.set_flag("pump_promised", true);
    CHECK(!farm.irrigated(kSecondField.x, kSecondField.y)); // tomorrow
    farm.sleep(); // day 2, and no rain before day 5
    CHECK(farm.flag("irrigation") && !farm.raining());
    CHECK(farm.irrigated(kSecondField.x, kSecondField.y) && !farm.irrigated(mx, my));
    CHECK(farm.work(kSecondField.x, kSecondField.y, Item::CarrotSeed) == Work::Plant);
    CHECK(!farm.thirsty(kSecondField.x, kSecondField.y)); // sown into wet soil
    CHECK(farm.work(mx, my, Item::CarrotSeed) == Work::Plant);
    CHECK(farm.thirsty(mx, my));
    farm.sleep();
    for (const Plot &p : farm.plots()) {
        if (p.planted && !p.ripe()) CHECK_EQ(p.wet, !(p.x == mx && p.y == my));
    }
    farm.sleep(); // nobody has touched a can
    const auto second = std::find_if(farm.plots().begin(), farm.plots().end(),
                                     [](const Plot &p) { return kSecondField.holds(p.x, p.y) && p.planted; });
    CHECK(second->ripe());
    // The pump stands on the bank, and only there.
    TileMap shaped;
    CHECK(shaped.load(shape_farm(farm, text)).empty());
    CHECK_EQ(shaped.at(kPumpX, kPumpY), '|');
    CHECK_EQ(map.at(kPumpX, kPumpY), '.');
    bool beside_pond = false;
    for (int d = 1; d <= 2; ++d) beside_pond = beside_pond || map.at(kPumpX + d, kPumpY) == '~';
    CHECK(beside_pond);
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
}
