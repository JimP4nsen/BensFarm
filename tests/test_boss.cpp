// The Rootmother: her roots lash, lie there, sweep back and grow back unless they burned.

#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "check.h"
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

// Her room, with Ben starting on another tile.
std::string starting_at(int x, int y) {
    std::string text = boss_map();
    text[text.find('@')] = ':';
    std::size_t row = 0;
    for (int i = 0; i < y; ++i) row = text.find('\n', row) + 1;
    text[row + static_cast<std::size_t>(x)] = '@';
    return text;
}

World arena(const std::string &map, Setup setup = {}) {
    World w;
    CHECK(w.load_map(map, 3, setup).empty());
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

std::vector<Vec> braziers(const World &w) {
    std::vector<Vec> out;
    for (int y = 0; y < w.map().height(); ++y) {
        for (int x = 0; x < w.map().width(); ++x) {
            if (w.map().at(x, y) == '*') out.push_back({px(x * kTileSize + 8), px(y * kTileSize + 8)});
        }
    }
    return out;
}

Input boss_input(const World &w, int step) {
    const Player &p = w.player();
    const Enemy *mother = w.rootmother();
    if (!mother || p.state == PlayerState::Dead) return {};
    const auto press = [step](int button) { return step % 2 == 0 ? button : 0; };
    const auto across = [&](const Enemy &r, int sign) {
        return Input{-r.dir.y * sign * kAxisMax / kUnit, r.dir.x * sign * kAxisMax / kUnit, 0, 0, 0};
    };
    const auto side_of = [&](const Enemy &r) {
        const Vec to = p.pos() - r.pos();
        return std::int64_t{r.dir.x} * to.y - std::int64_t{r.dir.y} * to.x >= 0 ? 1 : -1;
    };
    // Out of every line that is about to come down, and to the far side of every sweep.
    for (const Enemy *r : roots(w)) {
        const Vec on = closest_on_line(r->pos(), w.tip(*r), p.pos());
        const int off = length(p.pos() - on);
        if (r->state == EnemyState::Windup && r->timer > w.state_steps(*r) - kLashAim && off < px(24)) {
            Input in = across(*r, side_of(*r));
            in.buttons = r->timer > w.state_steps(*r) - 6 ? press(kDodge) : 0;
            return in;
        }
        if (r->state == EnemyState::Act && off < px(24)) {
            Input in = across(*r, side_of(*r));
            in.buttons = press(kDodge);
            return in;
        }
        if (r->state == EnemyState::Sweep && off < px(40) && length(p.pos() - r->pos()) < r->length + px(20)) {
            Input in = across(*r, -r->turn);
            if (r->timer >= w.state_steps(*r) - 4) in.buttons = press(kDodge);
            return in;
        }
    }
    if (mother->health == 1) {
        const Vec at = w.body_point(*mother, p.pos());
        if (mother->state == EnemyState::Chase) {
            if (length(at - p.pos()) > px(95)) return towards(p.pos(), at);
            Input in = towards(p.pos(), at, press(kHitch));
            in.x = in.y = 0;
            return in;
        }
        if (mother->state == EnemyState::Uprooted) {
            if (length(at - p.pos()) > px(22)) return towards(p.pos(), at);
            Input in = towards(p.pos(), at, press(kAttack));
            in.x = in.y = 0;
            return in;
        }
        return {};
    }
    if (mother->health == 2) {
        if (const Enemy *pinned = root_in(w, EnemyState::Pinned)) {
            const auto all = roots(w);
            const Enemy *second = all[0] == pinned ? all[1] : all[0];
            if (second->state != EnemyState::Pinned) {
                if (second->state == EnemyState::Act ||
                    (second->state == EnemyState::Windup && second->timer > w.state_steps(*second) - kLashAim)) return {};
                Vec best;
                int distance = px(500);
                for (int y = 110; y <= 228; y += 6) {
                    for (int x = 70; x <= 425; x += 6) {
                        if (w.map().solid(x / kTileSize, y / kTileSize)) continue;
                        const Vec at{px(x), px(y)};
                        if (length(at - mother->pos()) < px(75)) continue;
                        const int trip = length(at - p.pos());
                        if (trip >= distance) continue;
                        Enemy aim = *second;
                        const Vec to = at - aim.pos();
                        aim.dir = with_length(to, kUnit);
                        aim.length = std::min(px(kLashReach), length(to) + px(kLashPast));
                        const Vec knot = w.root_crossing(aim);
                        if (knot.zero() || length(knot - at) < px(16)) continue;
                        if (!pinned->fire && w.lash_brazier(aim).zero()) continue;
                        best = at;
                        distance = trip;
                    }
                }
                if (!best.zero()) {
                    if (distance <= px(2)) return {};
                    return towards(p.pos(), best);
                }
            }
        }
        if (root_in(w, EnemyState::Tangled) &&
            std::none_of(w.enemies().begin(), w.enemies().end(), [&](const Enemy &r) {
                return r.kind == EnemyKind::Root && r.state == EnemyState::Tangled && w.vulnerable(r);
            })) return {};
    }
    // Too close to the basket, and she shoves.
    if (length(p.pos() - mother->pos()) < px(spec(EnemyKind::Rootmother).attack_range + 10)) {
        return towards(mother->pos(), p.pos());
    }
    // A burning root to cut.
    for (const Enemy *r : roots(w)) {
        if (r->fire == 0 || !w.vulnerable(*r)) continue;
        if (r->state == EnemyState::Sweep && r->timer > w.state_steps(*r) - 8) continue;
        const Vec at = w.body_point(*r, p.pos());
        if (length(at - p.pos()) > px(22)) return towards(p.pos(), at);
        Input in = towards(p.pos(), at, press(kAttack));
        in.x = in.y = 0;
        return in;
    }
    // Waits behind a brazier, as seen from the root that will rise.
    Vec best;
    int closest = 1 << 30;
    for (const Vec brazier : braziers(w)) {
        for (const Enemy *r : roots(w)) {
            if (r->state != EnemyState::Chase) continue;
            const Vec bait = brazier + with_length(brazier - r->pos(), px(24));
            bool first = true; // she sends the resting root closest to him
            for (const Enemy *o : roots(w)) {
                if (o->state == EnemyState::Chase && length(bait - o->pos()) < length(bait - r->pos())) first = false;
            }
            if (!first || length(bait - r->pos()) > px(kLashReach - 10)) continue;
            if (length(bait - p.pos()) < closest) {
                closest = length(bait - p.pos());
                best = bait;
            }
        }
    }
    if (closest == 1 << 30 || closest < px(2)) return {};
    Input in = towards(p.pos(), best);
    if (closest < px(8)) in = {in.x / 3, in.y / 3, 0, 0, 0};
    return in;
}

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
                    weapon == 0 ? "scythe" : "hammer", won, kSeeds, won ? health / won : 0, won ? seconds / won : 0);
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
