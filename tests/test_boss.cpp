// The Rootmother: her roots lash, lie there, sweep back and grow back unless they burned.

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <tuple>

#include "bot.h"
#include "check.h"
#include "farm.h"
#include "replay.h"
#include "world.h"

using namespace bf;

namespace {

std::string boss_map() {
    std::ifstream file(BF_MAP_DIR "/rootmother.txt");
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

// A room, her room by default, with Ben starting on another tile.
std::string starting_at(int x, int y, std::string text = boss_map()) {
    text[text.find('@')] = ':';
    std::size_t row = 0;
    for (int i = 0; i < y; ++i) row = text.find('\n', row) + 1;
    text[row + static_cast<std::size_t>(x)] = '@';
    return text;
}

World arena(const std::string &map, Setup setup = {}) {
    World w;
    CHECK(w.load_map(map, 3, setup).empty());
    w.no_crits(); // these count damage exactly
    return w;
}

void steps(World &w, int count, Input input = {}) {
    for (int i = 0; i < count; ++i) w.step(input);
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

std::vector<const Enemy *> roots(const World &w) {
    std::vector<const Enemy *> out;
    for (const Enemy &e : w.enemies()) {
        if (e.kind == EnemyKind::Root) out.push_back(&e);
    }
    return out;
}

const Enemy *root_in(const World &w, EnemyState state) {
    for (const Enemy *r : roots(w)) {
        if (r->state == state) return r;
    }
    return nullptr;
}

Input towards(Vec from, Vec to, int buttons = 0) {
    const Vec d = with_length(to - from, kAxisMax);
    return {d.x, d.y, d.x, d.y, buttons};
}

// Behind the left brazier, as seen from the root that is closest there: its lash goes through the coals.
constexpr int kBaitX = 6;
constexpr int kBaitY = 10;
// Close to the basket, but out of reach of the shove; and far below her, out of reach of all roots.
constexpr int kNearX = 11;
constexpr int kNearY = 8;

// Waits until a root lies on the floor, stepping out of its line once it no longer follows Ben.
const Enemy *dodge_a_lash(World &w) {
    for (int i = 0; i < 600; ++i) {
        const Enemy *r = root_in(w, EnemyState::Windup);
        Input in;
        if (r && r->timer > w.state_steps(*r) - kLashAim) { // across its line, the short way
            in = {-r->dir.y * kAxisMax / kUnit, r->dir.x * kAxisMax / kUnit, 0, 0, 0};
        }
        w.step(in);
        if (const Enemy *lying = root_in(w, EnemyState::Recover)) return lying;
    }
    return nullptr;
}

// Cuts at the root until it is cut or it stops lying there; true if it was cut.
bool cut(World &w, int id) {
    for (int i = 0; i < 400; ++i) {
        const Enemy *r = nullptr;
        for (const Enemy *e : roots(w)) r = e->id == id ? e : r;
        if (!r) return true; // burned away
        if (r->state == EnemyState::Regrow) return true;
        if (!w.vulnerable(*r)) return false;
        const Vec at = w.body_point(*r, w.player().pos());
        Input in = towards(w.player().pos(), at, i % 2 == 0 ? kAttack : 0);
        if (length(at - w.player().pos()) < px(20)) in.x = in.y = 0;
        w.step(in);
        if (saw(w, EventType::Sever)) return true;
    }
    return false;
}

} // namespace

TEST(the_rootmother_stands_on_her_tiles_with_four_roots) {
    World w = arena(boss_map());
    const Enemy *mother = w.rootmother();
    CHECK(mother != nullptr);
    CHECK_EQ(mother->x, px(248));
    CHECK_EQ(mother->y, px(96));
    CHECK_EQ(mother->health, kRootCount);
    CHECK_EQ(static_cast<int>(roots(w).size()), kRootCount);
    for (const Enemy *r : roots(w)) {
        CHECK_EQ(r->owner, mother->id);
        CHECK(r->dir.y > 0); // they rest pointing away from the basket, downwards
    }
    CHECK(w.map().solid(15, 4));
    CHECK(!w.room_clear());
}

TEST(she_waits_until_ben_comes_within_reach) {
    World w = arena(boss_map());
    CHECK(!until(w, EventType::Rise, 400));
    World near = arena(starting_at(kNearX, kNearY));
    CHECK(until(near, EventType::Rise, 200));
    // The root that is closest to him: the left one of the two in the middle.
    const Enemy *r = root_in(near, EnemyState::Windup);
    CHECK(r && r->x < near.rootmother()->x);
}

TEST(a_lash_follows_ben_hurts_on_its_line_and_misses_who_steps_aside) {
    World w = arena(starting_at(kNearX, kNearY));
    CHECK(until(w, EventType::PlayerHurt, 300));
    CHECK(w.last_hurt_by() == static_cast<int>(EnemyKind::Root));

    World aside = arena(starting_at(kNearX, kNearY));
    const Enemy *lying = dodge_a_lash(aside);
    CHECK(lying != nullptr);
    CHECK_EQ(aside.player().health, kPlayerHealth);
    CHECK(lying && lying->length > px(kRootRest * 3));
}

TEST(only_a_root_that_lies_there_can_be_cut) {
    World w = arena(starting_at(kNearX, kNearY));
    steps(w, kEmergeSteps + 2);
    // Swinging at the resting roots and the basket only thuds.
    const Vec mother = w.rootmother()->pos();
    bool thud = false;
    for (int i = 0; i < 80; ++i) {
        w.step(towards(w.player().pos(), mother, i % 2 == 0 ? kAttack : 0));
        thud = thud || saw(w, EventType::Block, 1);
        CHECK(!saw(w, EventType::Hit));
    }
    CHECK(thud);

    World lying = arena(starting_at(kNearX, kNearY));
    const Enemy *r = dodge_a_lash(lying);
    CHECK(r != nullptr);
    if (!r) return;
    const int id = r->id;
    CHECK(cut(lying, id));
    CHECK(saw(lying, EventType::Sever, 0));
}

TEST(a_root_cut_cold_grows_back) {
    World w = arena(starting_at(kNearX, kNearY));
    const Enemy *r = dodge_a_lash(w);
    CHECK(r && r->fire == 0);
    if (!r) return;
    const int id = r->id;
    CHECK(cut(w, id));
    CHECK_EQ(w.rootmother()->health, kRootCount);
    const auto state = [&w, id] {
        for (const Enemy *e : roots(w)) {
            if (e->id == id) return e->state;
        }
        return EnemyState::Emerge;
    };
    CHECK(state() == EnemyState::Regrow);
    bool heard = false;
    for (int i = 0; i < kRegrowSteps + 20; ++i) { // and the hit stop of the cut
        // Far away, so that no other root comes for him meanwhile.
        w.step(towards(w.player().pos(), Vec{px(100), px(270)}));
        heard = heard || saw(w, EventType::Regrow);
    }
    CHECK(heard);
    CHECK(state() == EnemyState::Chase);
    CHECK_EQ(static_cast<int>(roots(w).size()), kRootCount);
}

TEST(a_lash_through_a_brazier_burns_and_the_burned_root_is_gone_for_good) {
    World w = arena(starting_at(kBaitX, kBaitY));
    const Enemy *r = dodge_a_lash(w);
    CHECK(r && r->fire > 0);
    CHECK_EQ(w.player().health, kPlayerHealth);
    if (!r) return;
    const int id = r->id;
    CHECK(cut(w, id));
    CHECK(saw(w, EventType::Sever, 1));
    steps(w, 2);
    CHECK_EQ(w.rootmother()->health, kRootCount - 1);
    CHECK_EQ(static_cast<int>(roots(w).size()), kRootCount - 1);
}

TEST(a_root_sweeps_back_towards_ben_unless_he_ropes_away) {
    for (const bool rope : {false, true}) {
        // Far below the bait: on the other side of the posts' line, out of reach of the next lash.
        World w = arena(starting_at(kBaitX, kBaitY));
        const Enemy *r = dodge_a_lash(w);
        CHECK(r != nullptr);
        if (!r) return;
        const int id = r->id;
        // Stands beside it until it sweeps.
        bool swept = false;
        for (int i = 0; i < 400 && !swept; ++i) {
            w.step({});
            swept = saw(w, EventType::SweepStart, id);
        }
        CHECK(swept);
        if (rope) { // to the post below him on the left
            const Vec post{px(4 * kTileSize + 8), px(12 * kTileSize + 8)};
            w.step(towards(w.player().pos(), post, kHitch));
        }
        bool hurt = false;
        for (int i = 0; i < kSweepWindup + kSweepSteps + 4; ++i) {
            w.step({});
            hurt = hurt || saw(w, EventType::PlayerHurt);
        }
        CHECK(hurt != rope);
    }
}

// --- A bot that baits the lashes, crosses the braided roots, and harvests the Rootmother. ---

namespace {

Input boss_input(const World &w, int step) { return bf_test::root_input(w, step); }

struct BossRun {
    World world;
    Replay replay;
    int steps = 0;
};

BossRun play_boss(std::uint64_t seed, Setup setup, int limit = 60 * 60 * 5) {
    BossRun run;
    run.replay.map = boss_map();
    run.replay.seed = seed;
    run.replay.setup = setup;
    CHECK(run.world.load_map(run.replay.map, seed, setup).empty());
    for (; run.steps < limit && !run.world.room_clear() && run.world.player().state != PlayerState::Dead; ++run.steps) {
        const Input in = boss_input(run.world, run.steps);
        run.replay.inputs.push_back(in);
        run.world.step(in);
    }
    run.replay.expect = run.world.checksum();
    return run;
}

} // namespace

TEST(the_rootmother_requires_a_burning_knot_then_hitch_to_finish) {
    const BossRun run = play_boss(1, {});
    CHECK(run.world.room_clear());
    CHECK(run.world.rootmother() == nullptr);
    CHECK(roots(run.world).empty());
    Replay read;
    CHECK(parse_replay(format_replay(run.replay), read).empty());
    World again;
    CHECK(again.load_map(read.map, read.seed, read.setup).empty());
    bool fierce = false;
    bool tangled = false;
    bool basket_broken = false;
    bool uprooted = false;
    for (const Input &in : read.inputs) {
        again.step(in);
        if (saw(again, EventType::Fierce)) {
            CHECK_EQ(again.rootmother()->health, 2);
            fierce = true;
        }
        if (const Enemy *pinned = root_in(again, EnemyState::Pinned)) CHECK(!again.vulnerable(*pinned));
        if (saw(again, EventType::Tangle, 1)) {
            CHECK(fierce);
            CHECK_EQ(again.rootmother()->health, 2);
            tangled = true;
        }
        if (saw(again, EventType::BasketBreak)) {
            CHECK(tangled);
            CHECK_EQ(again.rootmother()->health, 1);
            CHECK(!again.room_clear());
            basket_broken = true;
        }
        if (saw(again, EventType::Uproot)) {
            CHECK(basket_broken);
            CHECK(!again.room_clear());
            uprooted = true;
        }
    }
    CHECK(uprooted);
    CHECK(again.checksum() == read.expect);
}

TEST(only_the_burning_knot_is_vulnerable_when_two_roots_tangle) {
    World w = arena(boss_map());
    Enemy root;
    root.kind = EnemyKind::Root;
    root.health = kKnotHealth;
    root.state = EnemyState::Tangled;
    root.knot = {px(195), px(156)};
    CHECK(!w.vulnerable(root));
    root.fire = 1;
    CHECK(w.vulnerable(root));
    root.knot = {};
    CHECK(!w.vulnerable(root));
}

TEST(the_rootmother_ducks_a_blade_until_hitch_pulls_her_out) {
    World w = arena(boss_map());
    int step = 0;
    for (; step < 60 * 120 && w.rootmother()->health > 1 && w.player().state != PlayerState::Dead; ++step) {
        w.step(boss_input(w, step));
    }
    const Enemy *mother = w.rootmother();
    CHECK(mother && mother->health == 1);
    if (!mother || mother->health != 1) return;
    bool ducked = false;
    for (int i = 0; i < 360 && w.player().state != PlayerState::Dead; ++i) {
        const Vec at = w.body_point(*mother, w.player().pos());
        Input in = towards(w.player().pos(), at, i % 2 == 0 ? kAttack : 0);
        if (length(at - w.player().pos()) <= px(24)) in.x = in.y = 0;
        w.step(in);
        ducked = ducked || saw(w, EventType::Block, 1);
        CHECK(!saw(w, EventType::Hit));
    }
    CHECK(ducked);
    CHECK(!w.room_clear());
    CHECK_EQ(mother->exposed_damage, 0);
}

// Both weapons can finish the whole fight with basic gear and an empty pantry.
TEST(the_three_phases_can_be_beaten_with_both_weapons) {
    constexpr int kSeeds = 10;
    for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
        int won = 0;
        int health = 0;
        int seconds = 0;
        for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) {
            Setup setup;
            setup.held = static_cast<Weapon>(weapon);
            const BossRun run = play_boss(seed, setup);
            if (!run.world.room_clear()) continue;
            ++won;
            health += run.world.player().health;
            seconds += run.steps / kStepsPerSecond;
        }
        std::printf("  bot against the Rootmother with the %s: won %d of %d, health left %d, %d s\n",
                    bf_test::weapon_name(weapon), won, kSeeds, won ? health / won : 0, won ? seconds / won : 0);
        CHECK(won * 2 >= kSeeds);
    }
}

TEST(a_bot_that_never_baits_cannot_win) {
    // Cuts what lies there, but never through a brazier: everything grows back.
    World w = arena(starting_at(kNearX, kNearY));
    for (int i = 0; i < 12 && w.player().state != PlayerState::Dead; ++i) {
        const Enemy *r = dodge_a_lash(w);
        if (!r) break;
        cut(w, r->id);
    }
    CHECK(!w.room_clear());
    CHECK(w.rootmother() == nullptr || w.rootmother()->health == kRootCount);
}

// --- Snags: stumps in the cellar floor with roots that lash like hers ----------------------
// No floor has them (the roots are hers alone); their maps are played here as a room without waves.

namespace {

std::string map_file(const std::string &name) {
    std::ifstream file(BF_MAP_DIR "/" + name + ".txt");
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

Setup in_room(int depth, int room) {
    Setup setup;
    setup.depth = depth;
    setup.room = room;
    return setup;
}

const Enemy *snag(const World &w) {
    for (const Enemy &e : w.enemies()) {
        if (e.kind == EnemyKind::Snag) return &e;
    }
    return nullptr;
}

struct RoomRun {
    World world;
    int steps = 0;
    bool snag_killed = false;
};

RoomRun play_room(const std::string &map, std::uint64_t seed, Setup setup, int limit = 60 * 60 * 3) {
    RoomRun run;
    CHECK(run.world.load_map(map, seed, setup).empty());
    for (; run.steps < limit && !run.world.room_clear() && run.world.player().state != PlayerState::Dead; ++run.steps) {
        run.world.step(bf_test::root_input(run.world, run.steps));
        run.snag_killed = run.snag_killed || saw(run.world, EventType::Kill, static_cast<int>(EnemyKind::Snag));
    }
    return run;
}

} // namespace

TEST(a_snag_grows_one_root_from_its_stump_and_waits) {
    World w = arena(map_file("roots_1"), in_room(kBossFloor, 1));
    const Enemy *s = snag(w);
    CHECK(s != nullptr);
    if (!s) return;
    CHECK_EQ(s->health, 1);
    CHECK_EQ(static_cast<int>(roots(w).size()), 1);
    CHECK_EQ(roots(w)[0]->owner, s->id);
    CHECK(roots(w)[0]->pos() == s->pos());
    CHECK_EQ(roots(w)[0]->max_health, spec(EnemyKind::Root).health); // its own numbers on every floor
    CHECK(w.map().solid(19, 4));
    CHECK(!w.vulnerable(*s));
    CHECK(!until(w, EventType::Rise, 300)); // Ben comes in out of its reach
    World near = arena(starting_at(16, 9, map_file("roots_1")), in_room(kBossFloor, 1));
    CHECK(until(near, EventType::Rise, 300));
    CHECK(!near.room_clear());
}

TEST(a_snag_root_cut_cold_grows_back_and_one_cut_burning_takes_the_snag) {
    // Cold: Ben stays where he came in, and the lash does not pass the brazier.
    World cold = arena(starting_at(18, 10, map_file("roots_1")), in_room(kBossFloor, 1));
    const Enemy *r = dodge_a_lash(cold);
    CHECK(r && r->fire == 0);
    if (!r) return;
    CHECK(cut(cold, r->id));
    CHECK(saw(cold, EventType::Sever, 0));
    CHECK(snag(cold) && snag(cold)->health == 1);
    CHECK(!cold.room_clear());

    // Through the coals, by the bot: the snag dies, drops ore, and the quiet room is clear.
    const RoomRun run = play_room(map_file("roots_1"), 5, in_room(kBossFloor, 1));
    CHECK(run.snag_killed);
    CHECK(run.world.room_clear());
    CHECK(snag(run.world) == nullptr);
    CHECK(roots(run.world).empty());
    CHECK(!run.world.pickups().empty() || run.world.setup().loot[static_cast<std::size_t>(Loot::Ore)] > 0);
}

TEST(braided_snags_lash_in_pairs_and_fall_to_a_burning_knot) {
    World w = arena(map_file("roots_2"), in_room(kBossFloor, 1));
    const Enemy *s = snag(w);
    CHECK(s && s->health == 2 && w.paired(*s));
    CHECK_EQ(static_cast<int>(roots(w).size()), 2);
    bool pinned = false, tangled = false;
    RoomRun run;
    CHECK(run.world.load_map(map_file("roots_2"), 2, in_room(kBossFloor, 1)).empty());
    for (; run.steps < 60 * 60 * 3 && !run.world.room_clear() && run.world.player().state != PlayerState::Dead; ++run.steps) {
        run.world.step(bf_test::root_input(run.world, run.steps));
        if (const Enemy *p = root_in(run.world, EnemyState::Pinned)) {
            pinned = true;
            CHECK(!run.world.vulnerable(*p)); // only the knot can be cut
        }
        tangled = tangled || saw(run.world, EventType::Tangle, 1);
    }
    CHECK(pinned && tangled);
    CHECK(run.world.room_clear());
}

// Every room with roots can be cleared with both weapons from a full health bar.
TEST(the_root_rooms_can_be_cleared_with_both_weapons) {
    constexpr int kSeeds = 10;
    for (const char *name : {"roots_1", "roots_2"}) {
        for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
            int won = 0, health = 0, seconds = 0;
            for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) {
                Setup setup = in_room(kBossFloor, 1);
                setup.held = static_cast<Weapon>(weapon);
                const RoomRun run = play_room(map_file(name), seed, setup);
                if (!run.world.room_clear()) continue;
                ++won;
                health += run.world.player().health;
                seconds += run.steps / kStepsPerSecond;
            }
            std::printf("  bot in %s with the %s: cleared %d of %d, health left %d, %d s\n", name,
                        bf_test::weapon_name(weapon), won, kSeeds, won ? health / won : 0, won ? seconds / won : 0);
            CHECK(won * 10 >= kSeeds * 8);
        }
    }
}

TEST(the_rootmother_waits_on_the_last_floor_and_her_room_clears_with_her) {
    const Setup down = in_room(kBossFloor, 1);
    World w = arena(boss_map(), down);
    CHECK(w.rootmother() != nullptr);
    CHECK_EQ(w.level(), 0); // her numbers as tuned
    CHECK_EQ(w.rootmother()->health, kRootCount);
    steps(w, 300);
    CHECK(!w.room_clear()); // no waves come
    const BossRun run = [&] {
        BossRun r;
        CHECK(r.world.load_map(boss_map(), 1, down).empty());
        for (; r.steps < 60 * 60 * 5 && !r.world.room_clear() && r.world.player().state != PlayerState::Dead; ++r.steps) {
            r.world.step(boss_input(r.world, r.steps));
        }
        return r;
    }();
    CHECK(run.world.room_clear());
    CHECK_EQ(run.world.setup().cleared, 1);
}

// --- Iwan's pepper oil (M5a) ---------------------------------------------------------------

namespace {

Setup with_oil(int depth, int room, int charges) {
    Setup setup = in_room(depth, room);
    setup.food[static_cast<std::size_t>(Food::Oil)] = charges;
    return setup;
}

int oil_left(const World &w) { return w.setup().food[static_cast<std::size_t>(Food::Oil)]; }

// Strikes at the root until an oiled strike set it alight or it stops lying there.
bool strike_with_oil(World &w, int id) {
    for (int i = 0; i < 300; ++i) {
        const Enemy *r = nullptr;
        for (const Enemy *e : roots(w)) r = e->id == id ? e : r;
        if (!r) return false;
        const Vec at = w.body_point(*r, w.player().pos());
        Input in = towards(w.player().pos(), at, i % 2 == 0 ? kAttack : 0);
        if (length(at - w.player().pos()) < px(20)) in.x = in.y = 0;
        w.step(in);
        if (saw(w, EventType::Ignite, 1)) return true;
    }
    return false;
}

} // namespace

TEST(oil_goes_on_the_blade_one_charge_at_a_time_and_never_twice) {
    World w = arena(map_file("roots_1"), with_oil(kBossFloor, 1, 3));
    w.step({0, 0, 0, 0, kOilBlade});
    CHECK(w.setup().oiled);
    CHECK(saw(w, EventType::Eat, static_cast<int>(Food::Oil)));
    CHECK_EQ(oil_left(w), 2);
    for (int i = 0; i < 100; ++i) w.step({0, 0, 0, 0, i % 2 ? kOilBlade : 0});
    CHECK_EQ(oil_left(w), 2); // oil on oil would be wasted
    World none = arena(map_file("roots_1"), in_room(kBossFloor, 1));
    none.step({0, 0, 0, 0, kOilBlade});
    CHECK(!none.setup().oiled);
    // It stays on the blade into the next room, and in a replay.
    CHECK(next_room(w.setup()).oiled);
    Replay replay;
    replay.setup = w.setup();
    replay.map = "#@#\n";
    Replay read;
    CHECK(parse_replay(format_replay(replay), read).empty());
    CHECK(read.setup == replay.setup);
}

TEST(an_oiled_strike_sets_a_snag_root_alight_without_a_brazier) {
    // Where Ben comes in, the lash does not pass the brazier: cut cold, it would grow back.
    World w = arena(starting_at(18, 10, map_file("roots_1")), with_oil(kBossFloor, 1, 1));
    w.step({0, 0, 0, 0, kOilBlade});
    const Enemy *r = dodge_a_lash(w);
    CHECK(r && r->fire == 0);
    if (!r) return;
    const int id = r->id;
    CHECK(strike_with_oil(w, id));
    CHECK(!w.setup().oiled); // used up on the root
    bool burned = saw(w, EventType::Sever, 1);
    for (int i = 0; i < 300 && !burned && !w.room_clear(); ++i) {
        const Enemy *now = nullptr;
        for (const Enemy *e : roots(w)) now = e->id == id ? e : now;
        if (!now || !w.vulnerable(*now)) break;
        const Vec at = w.body_point(*now, w.player().pos());
        w.step(towards(w.player().pos(), at, i % 2 == 0 ? kAttack : 0));
        burned = saw(w, EventType::Sever, 1);
    }
    CHECK(burned);
    CHECK(snag(w) == nullptr);
    CHECK(w.room_clear());
}

TEST(an_oiled_strike_lights_a_pinned_root_but_the_roots_still_have_to_cross) {
    // Left of the stumps, so that no lash passes the braziers between them.
    World w = arena(starting_at(8, 10, map_file("roots_2")), with_oil(kBossFloor, 1, 3));
    w.step({0, 0, 0, 0, kOilBlade});
    const Enemy *pinned = nullptr;
    for (int i = 0; i < 900 && !pinned; ++i) {
        const Enemy *r = root_in(w, EnemyState::Windup);
        Input in;
        if (r && r->timer > w.state_steps(*r) - kLashAim) in = {-r->dir.y * kAxisMax / kUnit, r->dir.x * kAxisMax / kUnit, 0, 0, 0};
        w.step(in);
        pinned = root_in(w, EnemyState::Pinned);
    }
    CHECK(pinned != nullptr);
    if (!pinned) return;
    const int id = pinned->id;
    CHECK(pinned->fire == 0);
    CHECK(strike_with_oil(w, id));
    const Enemy *lit = nullptr;
    for (const Enemy *e : roots(w)) lit = e->id == id ? e : lit;
    CHECK(lit && lit->fire > 0 && lit->state == EnemyState::Pinned);
    CHECK(lit && !w.vulnerable(*lit)); // only a knot can be cut
    CHECK(snag(w) != nullptr);
}
