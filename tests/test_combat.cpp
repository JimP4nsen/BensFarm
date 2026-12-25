#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>

#include "bot.h"
#include "check.h"
#include "replay.h"
#include "world.h"

using namespace bf;

namespace {

// 20 x 8 tiles of floor; the player starts in the middle and looks down.
std::string hall(char in_the_hall = ':') {
    std::string text(22, 'H');
    text += '\n';
    for (int y = 0; y < 8; ++y) {
        std::string row = 'H' + std::string(20, ':') + 'H';
        if (y == 4) {
            row[10] = '@';
            row[15] = in_the_hall;
        }
        text += row + '\n';
    }
    return text + std::string(22, 'H') + '\n';
}

World empty_hall(char in_the_hall = ':') {
    World w;
    CHECK(w.load_map(hall(in_the_hall)).empty());
    w.no_crits(); // these count damage exactly
    return w;
}

Setup holding(Weapon weapon) {
    Setup setup;
    setup.held = weapon;
    return setup;
}

World hammer_hall() {
    World w;
    CHECK(w.load_map(hall(), 1, holding(Weapon::Hammer)).empty());
    w.no_crits(); // these count damage exactly
    return w;
}

void steps(World &w, int count, Input input = {}) {
    for (int i = 0; i < count; ++i) w.step(input);
}

// An enemy to the right of the player that has come up and is ready.
int place(World &w, EnemyKind kind, int distance) {
    const int id = w.spawn(kind, w.player().x + px(distance), w.player().y);
    return id;
}

const Enemy *find(const World &w, int id) {
    for (const Enemy &e : w.enemies()) {
        if (e.id == id) return &e;
    }
    return nullptr;
}

bool saw(const World &w, EventType type) {
    return std::any_of(w.events().begin(), w.events().end(), [type](const Event &e) { return e.type == type; });
}

// Steps until something happens; false if it does not within `limit` steps.
bool until(World &w, EventType type, int limit, Input input = {}) {
    for (int i = 0; i < limit; ++i) {
        w.step(input);
        if (saw(w, type)) return true;
    }
    return false;
}

constexpr Input kRight{kAxisMax, 0, 0, 0, 0};
constexpr Input press(int buttons, int aim_x = kAxisMax) { return {0, 0, aim_x, 0, buttons}; }

std::string training_map() {
    std::ifstream file(BF_MAP_DIR "/training.txt");
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

struct BotRun {
    Replay replay;
    World world;
};

BotRun play_bot(std::uint64_t seed, int reaction, int limit, Setup setup = {}, bool rope = false) {
    BotRun run;
    run.replay.seed = seed;
    run.replay.map = training_map();
    run.replay.setup = setup;
    CHECK(run.world.load_map(run.replay.map, seed, setup).empty());
    for (int i = 0; i < limit && run.world.player().state != PlayerState::Dead; ++i) {
        const Input in = bf_test::bot_input(run.world, i, reaction, rope);
        run.replay.inputs.push_back(in);
        run.world.step(in);
    }
    run.replay.expect = run.world.checksum();
    return run;
}

} // namespace

TEST(vectors_keep_length_and_direction) {
    static_assert(int_sqrt(0) == 0 && int_sqrt(99) == 9 && int_sqrt(100) == 10);
    static_assert(with_length({3, 4}, 10) == Vec{6, 8});
    static_assert(with_length({}, 10) == Vec{});
    static_assert(cosine({5, 0}, {7, 0}) == kUnit);
    static_assert(cosine({5, 0}, {0, -7}) == 0);
    static_assert(cosine({5, 0}, {-7, 0}) == -kUnit);
}

TEST(swing_hits_in_front_only_and_once) {
    World w = empty_hall();
    const int front = place(w, EnemyKind::Cask, 30);
    const int behind = place(w, EnemyKind::Cask, -30);
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    steps(w, 14);
    CHECK_EQ(find(w, front)->health, spec(EnemyKind::Cask).health - spec(Weapon::Scythe).swings[0].damage);
    CHECK_EQ(find(w, behind)->health, spec(EnemyKind::Cask).health);
}

TEST(emerging_enemies_cannot_be_hit) {
    World w = empty_hall();
    const int id = place(w, EnemyKind::Turnip, 20);
    w.step(press(kAttack));
    steps(w, 12);
    CHECK_EQ(find(w, id)->health, spec(EnemyKind::Turnip).health);
}

TEST(presses_in_a_row_make_the_combo) {
    World w = empty_hall();
    std::string swings;
    for (int i = 0; i < 70; ++i) {
        w.step(press(i % 2 == 0 ? kAttack : 0));
        for (const Event &e : w.events()) {
            if (e.type == EventType::Swing) swings += static_cast<char>('0' + e.value);
        }
    }
    CHECK(swings.substr(0, 4) == "0120");
}

TEST(a_late_press_starts_the_combo_again) {
    World w = empty_hall();
    w.step(press(kAttack));
    steps(w, 60);
    w.step(press(kAttack));
    CHECK_EQ(w.player().swing, 0);
    CHECK(w.player().state == PlayerState::Swing);
}

TEST(holding_charges_the_heavy_swing) {
    World w = empty_hall();
    const int front = place(w, EnemyKind::Cask, 36);
    const int behind = place(w, EnemyKind::Cask, -36);
    steps(w, kEmergeSteps);
    CHECK(until(w, EventType::ChargeReady, 80, press(kAttack)));
    const int before = find(w, front)->health;
    CHECK(until(w, EventType::Swing, 3));
    CHECK_EQ(w.player().swing, kHeavy);
    CHECK(until(w, EventType::Hit, 10));
    CHECK_EQ(find(w, front)->health, before - spec(Weapon::Scythe).swings[kHeavy].damage);
    CHECK_EQ(find(w, behind)->health, spec(EnemyKind::Cask).health - spec(Weapon::Scythe).swings[kHeavy].damage);
}

TEST(releasing_early_does_not_swing_heavy) {
    World w = empty_hall();
    steps(w, 24, press(kAttack));
    CHECK(w.player().state == PlayerState::Charge);
    steps(w, 2);
    CHECK(w.player().state == PlayerState::Walk);
}

TEST(aim_help_turns_to_the_enemy) {
    World w = empty_hall();
    const int id = w.spawn(EnemyKind::Cask, w.player().x + px(24), w.player().y + px(18));
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    CHECK(w.player().dir.y > 0);
    CHECK(until(w, EventType::Hit, 12));
    CHECK(find(w, id)->health < spec(EnemyKind::Cask).health);
}

TEST(hit_stop_freezes_the_world_but_not_the_buttons) {
    World w = empty_hall();
    place(w, EnemyKind::Cask, 30);
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    CHECK(until(w, EventType::Hit, 12));
    const std::uint64_t frozen = w.checksum();
    w.step(press(kAttack)); // pressed while nothing moves
    CHECK(w.checksum() == frozen);
    CHECK(until(w, EventType::Swing, 12));
    CHECK_EQ(w.player().swing, 1);
}

TEST(roll_passes_through_an_attack) {
    // A turnip that leaps at Ben hurts him, unless he rolls at that moment.
    for (const bool rolls : {false, true}) {
        World w = empty_hall();
        const int id = place(w, EnemyKind::Turnip, 36);
        for (int i = 0; i < 200 && find(w, id)->state != EnemyState::Act; ++i) w.step({});
        CHECK(find(w, id)->state == EnemyState::Act);
        w.step(rolls ? Input{kAxisMax, 0, 0, 0, kDodge} : Input{});
        steps(w, 25);
        CHECK_EQ(w.player().health, rolls ? kPlayerHealth : kPlayerHealth - spec(EnemyKind::Turnip).damage);
    }
}

TEST(roll_has_a_pause) {
    World w = empty_hall();
    int rolls = 0;
    for (int i = 0; i < 2 * (kDodgeSteps + kDodgePause); ++i) {
        w.step({i < 28 ? -kAxisMax : kAxisMax, 0, 0, 0, i % 2 == 0 ? kDodge : 0});
        rolls += saw(w, EventType::Dodge);
    }
    CHECK_EQ(rolls, 2);
}

TEST(ben_is_safe_for_a_moment_after_a_hit) {
    World w = empty_hall();
    for (int i = 0; i < 4; ++i) place(w, EnemyKind::Turnip, 30 + i);
    CHECK(until(w, EventType::PlayerHurt, 300));
    const int health = w.player().health;
    for (int i = 0; i < kHurtSafeSteps - 2; ++i) {
        w.step({});
        CHECK_EQ(w.player().health, health);
    }
}

TEST(cask_stuns_itself_on_the_wall_and_takes_double_damage) {
    World w = empty_hall();
    const int id = place(w, EnemyKind::Cask, 60);
    for (int i = 0; i < 300 && find(w, id)->state != EnemyState::Act; ++i) w.step({});
    // Out of the way: the hall is 8 tiles high, the cask rolls to the left wall.
    bool slammed = false;
    for (int i = 0; i < 90 && !slammed; ++i) {
        w.step({0, kAxisMax, 0, 0, i == 0 ? kDodge : 0});
        slammed = saw(w, EventType::Slam);
    }
    CHECK(slammed);
    CHECK(find(w, id)->state == EnemyState::Stunned);
    CHECK_EQ(w.player().health, kPlayerHealth);
    // Roll up to it and swing.
    const int before = find(w, id)->health;
    for (int i = 0; i < 90 && find(w, id)->health == before; ++i) {
        const Vec to = with_length(find(w, id)->pos() - w.player().pos(), kAxisMax);
        const bool close = length(find(w, id)->pos() - w.player().pos()) < px(34);
        w.step({to.x, to.y, to.x, to.y, i % 2 == 1 ? 0 : close ? kAttack : kDodge});
    }
    CHECK_EQ(find(w, id)->health, before - 2 * spec(Weapon::Scythe).swings[0].damage);
}

TEST(onion_seed_impact_only_fires_when_ben_takes_damage) {
    World w = empty_hall();
    place(w, EnemyKind::Onion, 100);
    int step = 0;
    for (; step < 300 && !saw(w, EventType::ShotImpact); ++step) w.step({});
    const auto impact = std::find_if(w.events().begin(), w.events().end(), [](const Event &e) {
        return e.type == EventType::ShotImpact;
    });
    CHECK(impact != w.events().end());
    if (impact == w.events().end()) return;
    CHECK(saw(w, EventType::PlayerHurt));
    CHECK_EQ(impact->value, 0);
    CHECK(length(Vec{impact->x, impact->y} - w.player().pos()) <= px(kShotRadius + kPlayerRadius));
    CHECK(std::none_of(w.shots().begin(), w.shots().end(), [&](const Shot &s) {
        return s.x == impact->x && s.y == impact->y;
    }));

    World rolling = empty_hall();
    place(rolling, EnemyKind::Onion, 100);
    steps(rolling, step - 1);
    rolling.step({kAxisMax, 0, 0, 0, kDodge});
    CHECK(saw(rolling, EventType::Dodge));
    CHECK(std::any_of(rolling.shots().begin(), rolling.shots().end(), [&](const Shot &s) {
        return length(s.pos() - rolling.player().pos()) <= px(kShotRadius + kPlayerRadius);
    }));
    CHECK(!saw(rolling, EventType::ShotImpact));
    CHECK_EQ(rolling.player().health, kPlayerHealth);
}

TEST(onion_seeds_can_be_batted_back) {
    World w = empty_hall();
    const int id = place(w, EnemyKind::Onion, 100);
    bool reflected = false;
    int health = kPlayerHealth;
    for (int i = 0; i < 500 && !(reflected && saw(w, EventType::Hit)); ++i) {
        const bool close = std::any_of(w.shots().begin(), w.shots().end(), [&w](const Shot &s) {
            return !s.reflected && length(s.pos() - w.player().pos()) < px(40);
        });
        w.step(press(close && i % 2 == 0 ? kAttack : 0));
        reflected = reflected || saw(w, EventType::Reflect);
        health = w.player().health;
    }
    CHECK(reflected);
    CHECK_EQ(health, kPlayerHealth);
    CHECK(!find(w, id) || find(w, id)->health < spec(EnemyKind::Onion).health);
    CHECK(std::any_of(w.events().begin(), w.events().end(), [](const Event &e) {
        return e.type == EventType::ShotImpact && e.value == 1;
    }));
}

TEST(hitch_pulls_a_light_enemy) {
    World w = empty_hall();
    const int id = place(w, EnemyKind::Onion, 100);
    steps(w, kEmergeSteps + 1);
    w.step(press(kHitch));
    CHECK(until(w, EventType::Hook, 30));
    steps(w, 30);
    CHECK(length(find(w, id)->pos() - w.player().pos()) < px(30));
    CHECK(find(w, id)->state == EnemyState::Stagger);
    CHECK(w.player().state == PlayerState::Walk);
    w.step(press(kHitch));
    CHECK(w.player().state == PlayerState::Walk); // has to wait for the rope
}

TEST(hitch_flies_to_a_heavy_enemy_and_interrupts_it) {
    World w = empty_hall();
    const int id = place(w, EnemyKind::Cask, 100);
    for (int i = 0; i < 300 && find(w, id)->state != EnemyState::Windup; ++i) w.step({});
    const int start = w.player().x;
    w.step(press(kHitch));
    CHECK(until(w, EventType::Stagger, 60));
    CHECK(w.player().x > start + px(40));
    CHECK(find(w, id)->state == EnemyState::Stagger);
    CHECK_EQ(w.player().health, kPlayerHealth);
}

TEST(hitch_flies_to_posts_and_fences_but_not_to_walls) {
    for (const char tile : {'P', 'f'}) {
        World w = empty_hall(tile);
        const int start = w.player().x;
        w.step(press(kHitch));
        CHECK(until(w, EventType::Hook, 30));
        steps(w, 40);
        CHECK(w.player().state == PlayerState::Walk);
        CHECK_EQ(w.player().x, px(15 * kTileSize) - kBodyHalfWidth);
        CHECK(w.player().x > start);
    }
    World w = empty_hall();
    for (int i = 0; i < 90; ++i) w.step(kRight);
    const int x = w.player().x;
    w.step(press(kHitch));
    steps(w, 40);
    CHECK_EQ(w.player().x, x);
    CHECK(w.player().state == PlayerState::Walk);
}

TEST(a_puffball_bursts_all_round_and_a_roll_passes_through) {
    for (const bool rolls : {false, true}) {
        World w = empty_hall();
        const int id = place(w, EnemyKind::Puffball, 24);
        while (find(w, id)->state != EnemyState::Windup) w.step({});
        const int friendly = place(w, EnemyKind::Turnip, 50); // has no time to attack before the burst
        steps(w, spec(EnemyKind::Puffball).windup - 5);
        const int before = find(w, friendly)->health;
        CHECK(length(find(w, friendly)->pos() - find(w, id)->pos()) < px(kBurstReach));
        bool burst = false;
        for (int i = 0; i < 12 && !burst; ++i) {
            w.step(rolls && i == 0 ? Input{0, kAxisMax, 0, 0, kDodge} : Input{});
            burst = saw(w, EventType::Burst);
        }
        CHECK(burst);
        CHECK_EQ(find(w, friendly)->health, before - kBurstDamage);
        steps(w, 20);
        CHECK_EQ(w.player().health, rolls ? kPlayerHealth : kPlayerHealth - spec(EnemyKind::Puffball).damage);
    }
}

TEST(the_lid_of_a_spud_stops_light_swings_from_the_front) {
    World w = empty_hall();
    const int id = place(w, EnemyKind::Spud, 30);
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    CHECK(until(w, EventType::Block, 12));
    CHECK_EQ(find(w, id)->health, spec(EnemyKind::Spud).health);
    // The whole combo breaks the guard.
    bool broken = false;
    for (int i = 0; i < 60 && !broken; ++i) {
        w.step(press(i % 2 ? kAttack : 0));
        broken = saw(w, EventType::Stagger);
    }
    CHECK(broken);
}

TEST(heavy_swing_and_rope_get_past_the_lid) {
    World heavy = empty_hall();
    const int id = place(heavy, EnemyKind::Spud, 36);
    CHECK(until(heavy, EventType::ChargeReady, 80, press(kAttack)));
    CHECK(find(heavy, id)->state == EnemyState::Chase || find(heavy, id)->state == EnemyState::Windup);
    CHECK(until(heavy, EventType::Hit, 12));
    CHECK_EQ(find(heavy, id)->health, spec(EnemyKind::Spud).health - spec(Weapon::Scythe).swings[kHeavy].damage);

    World rope = empty_hall();
    const int pulled = place(rope, EnemyKind::Spud, 90);
    steps(rope, kEmergeSteps + 1);
    rope.step(press(kHitch));
    for (int i = 0; i < 60 && find(rope, pulled)->state != EnemyState::Stagger; ++i) rope.step({});
    rope.step(press(kAttack));
    CHECK(until(rope, EventType::Hit, 12));
    CHECK_EQ(find(rope, pulled)->health, spec(EnemyKind::Spud).health - spec(Weapon::Scythe).swings[0].damage);
}

TEST(a_spud_can_be_hit_from_behind) {
    World w = empty_hall();
    const int id = place(w, EnemyKind::Spud, 30);
    while (find(w, id)->state != EnemyState::Windup) w.step({});
    steps(w, spec(EnemyKind::Spud).windup - kAimLockSteps); // from here on it does not turn any more
    w.step({kAxisMax, 0, 0, 0, kDodge});
    for (int i = 0; i < 60 && w.player().x <= find(w, id)->x; ++i) w.step(kRight);
    CHECK(w.player().x > find(w, id)->x);
    const bool hit = [&] {
        for (int i = 0; i < 70; ++i) { // after it
            const Vec to = with_length(find(w, id)->pos() - w.player().pos(), kAxisMax);
            const bool close = length(find(w, id)->pos() - w.player().pos()) < px(34);
            w.step({to.x, to.y, to.x, to.y, close && i % 2 ? kAttack : 0});
            CHECK(!saw(w, EventType::Block));
            if (saw(w, EventType::Hit)) return true;
        }
        return false;
    }();
    CHECK(hit);
}

TEST(new_kinds_come_in_the_later_waves) {
    for (int wave = 1; wave <= 6; ++wave) CHECK(wave_spec(wave).puffballs + wave_spec(wave).spuds == 0);
    CHECK(wave_spec(7).puffballs > 0);
    CHECK(wave_spec(8).spuds > 0);
    const auto total = [](const Wave &w) { return w.turnips + w.casks + w.onions + w.puffballs + w.spuds; };
    for (int wave = 10; wave <= 40; ++wave) {
        CHECK(wave_spec(wave).puffballs > 0 && wave_spec(wave).spuds > 0);
        CHECK(total(wave_spec(wave)) >= total(wave_spec(wave - 1)));
    }
}

TEST(only_a_few_attack_at_the_same_time) {
    World w;
    CHECK(w.load_map(training_map()).empty());
    w.stop_waves();
    w.spawn_crowd(40);
    CHECK_EQ(w.enemies().size(), 40u);
    std::ptrdiff_t most = 0;
    for (int i = 0; i < 600; ++i) {
        w.step({});
        most = std::max(most, std::count_if(w.enemies().begin(), w.enemies().end(), [](const Enemy &e) {
            return e.state == EnemyState::Windup || e.state == EnemyState::Act;
        }));
    }
    CHECK_EQ(most, kMaxAttackers);
}

TEST(nobody_ends_up_inside_a_wall) {
    for (const std::uint64_t seed : {1u, 2u, 3u}) {
        const BotRun run = play_bot(seed, 20, 60 * 60);
        World w;
        w.load_map(run.replay.map, seed);
        bool fine = true;
        for (const Input &in : run.replay.inputs) {
            w.step(in);
            const auto stuck = [&w](Vec at) { return w.map().solid(at.x / px(kTileSize), (at.y - 1) / px(kTileSize)); };
            fine = fine && !stuck(w.player().pos());
            for (const Enemy &e : w.enemies()) fine = fine && !stuck(e.pos());
        }
        CHECK(fine);
    }
}

TEST(replay_ends_in_the_same_world) {
    const BotRun run = play_bot(42, 20, 60 * 60);
    CHECK(run.world.wave() >= 2);
    Replay read;
    const std::string problem = parse_replay(format_replay(run.replay), read);
    CHECK(problem.empty());
    CHECK(read.inputs == run.replay.inputs);
    CHECK(run_replay(read).checksum() == read.expect);
    read.seed = 43;
    CHECK(run_replay(read).checksum() != read.expect);
}

TEST(bad_replays_are_rejected) {
    Replay r;
    CHECK(!parse_replay("", r).empty());
    CHECK(!parse_replay("row #@#\n1 2 3\n", r).empty());
    CHECK(!parse_replay("row #@#\n999999999999 0 0 0 0 0\n", r).empty());
    CHECK(!parse_replay("row #@#\nexpect\n", r).empty());
    CHECK(!parse_replay("setup 1 0 100 0 0 0 0 0 0 7\nrow #@#\n", r).empty()); // no such weapon
    CHECK(parse_replay("seed 5\nrow #@#\n3 0 0 0 0 1\nexpect 1\n", r).empty());
    CHECK_EQ(r.inputs.size(), 3u);
    // Recorded before there was a choice of weapons.
    CHECK(parse_replay("setup 1 2 100 0 0 0 0 0 1\nrow #@#\n", r).empty());
    CHECK(r.setup.held == Weapon::Scythe && r.setup.weapon == 2 && r.setup.depth == 1);
}

// Not exact numbers, but the order must be right: whoever rolls gets further than whoever does
// not, and standing around is deadly.
TEST(the_training_room_rewards_rolling) {
    int rolling = 0;
    int stubborn = 0;
    for (std::uint64_t seed = 1; seed <= 8; ++seed) {
        rolling += play_bot(seed, 12, 60 * 60 * 5).world.wave();
        stubborn += play_bot(seed, 1000, 60 * 60 * 5).world.wave();
    }
    std::printf("  bot: wave %d.%d rolling, %d.%d never rolling\n", rolling / 8, rolling % 8 * 10 / 8, stubborn / 8, stubborn % 8 * 10 / 8);
    CHECK(rolling > stubborn);
    CHECK(stubborn >= 8 * 2);

    World idle;
    idle.load_map(training_map());
    CHECK(until(idle, EventType::PlayerDead, 60 * 60));
}

// --- The hammer ------------------------------------------------------------------------------

TEST(the_hammer_is_slower_but_fells_a_turnip_in_one_blow) {
    const auto first_hit = [](Weapon weapon) {
        World w;
        CHECK(w.load_map(hall(), 1, holding(weapon)).empty());
        w.no_crits(); // these count damage exactly
        const int id = place(w, EnemyKind::Turnip, 26);
        steps(w, kEmergeSteps + 1);
        w.step(press(kAttack));
        int waited = 1;
        while (!saw(w, EventType::Hit) && waited < 40) {
            w.step({});
            ++waited;
        }
        CHECK(waited < 40);
        return std::pair{waited, find(w, id) != nullptr};
    };
    const auto [scythe_steps, scythe_left] = first_hit(Weapon::Scythe);
    const auto [hammer_steps, hammer_left] = first_hit(Weapon::Hammer);
    CHECK(hammer_steps > scythe_steps + 6);
    CHECK(scythe_left);
    CHECK(!hammer_left);
}

TEST(the_hammer_breaks_through_the_lid_of_a_spud) {
    World w = hammer_hall();
    const int id = place(w, EnemyKind::Spud, 30);
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    CHECK(until(w, EventType::Hit, 20));
    CHECK(!saw(w, EventType::Block));
    CHECK_EQ(find(w, id)->health, spec(EnemyKind::Spud).health - spec(Weapon::Hammer).swings[0].damage);
}

TEST(the_hammer_knocks_one_enemy_into_the_next) {
    World w = hammer_hall();
    const int spud = place(w, EnemyKind::Spud, 28);
    const int turnip = place(w, EnemyKind::Turnip, 52);
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    CHECK(until(w, EventType::Crash, 40));
    const Enemy *behind = find(w, turnip);
    CHECK(!behind || behind->health < spec(EnemyKind::Turnip).health);
    CHECK(find(w, spud) && find(w, spud)->flung == 0); // it stops there

    // The scythe pushes it away too, but nothing comes of it.
    World scythe = empty_hall();
    place(scythe, EnemyKind::Onion, 26);
    place(scythe, EnemyKind::Turnip, 48);
    steps(scythe, kEmergeSteps + 1);
    scythe.step(press(kAttack));
    CHECK(!until(scythe, EventType::Crash, 40));
}

TEST(what_the_hammer_sends_into_a_wall_gets_hurt) {
    World w;
    CHECK(w.load_map("HHHHHHH\nH@::::H\nHHHHHHH\n", 1, holding(Weapon::Hammer)).empty());
    w.no_crits(); // these count damage exactly
    w.stop_waves();
    const int id = place(w, EnemyKind::Spud, 28);
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    CHECK(until(w, EventType::Crash, 40));
    CHECK_EQ(find(w, id)->health, spec(EnemyKind::Spud).health - spec(Weapon::Hammer).swings[0].damage - kFlingDamage);
}

TEST(a_roll_still_breaks_off_the_hammer) {
    World w = hammer_hall();
    w.step(press(kAttack));
    steps(w, spec(Weapon::Hammer).swings[0].windup - 2);
    CHECK(w.player().state == PlayerState::Swing);
    w.step({kAxisMax, 0, 0, 0, kDodge});
    CHECK(w.player().state == PlayerState::Dodge);
    CHECK(!until(w, EventType::Impact, 30));
}

TEST(the_hammer_has_two_blows_and_a_slower_heavy_one) {
    World w = hammer_hall();
    for (int i = 0; i < 140; ++i) w.step(press(i % 2 ? 0 : kAttack));
    CHECK(w.player().swing < spec(Weapon::Hammer).combo);
    World heavy = hammer_hall();
    int ready = 0;
    while (!saw(heavy, EventType::ChargeReady) && ready < 100) {
        heavy.step(press(kAttack));
        ++ready;
    }
    CHECK(ready > spec(Weapon::Scythe).charge);
    heavy.step({});
    CHECK_EQ(heavy.player().swing, kHeavy);
}

// --- The sword and the spear ---------------------------------------------------------------------

namespace {

// Ben in the hall with this weapon, an enemy of this kind `distance` px to his right, come up and ready.
std::pair<World, int> facing(Weapon weapon, EnemyKind kind, int distance) {
    World w;
    CHECK(w.load_map(hall(), 1, holding(weapon)).empty());
    w.no_crits(); // these count damage exactly
    w.stop_waves();
    const int id = place(w, kind, distance);
    steps(w, kEmergeSteps + 1);
    return {std::move(w), id};
}

// Steps until the enemy is `left` steps from the end of its windup; false if that does not come within `limit` steps.
bool until_windup(World &w, int id, int limit, int left = kAimLockSteps / 2) {
    for (int i = 0; i < limit; ++i) {
        const Enemy *e = find(w, id);
        if (e && e->state == EnemyState::Windup && e->timer >= spec(e->kind).windup - left) return true;
        w.step({});
    }
    return false;
}

} // namespace

TEST(the_sword_stops_a_cask_before_it_rolls) {
    auto [w, id] = facing(Weapon::Sword, EnemyKind::Cask, 30);
    CHECK(until_windup(w, id, 200));
    w.step(press(kAttack));
    CHECK(until(w, EventType::Interrupt, 10));
    CHECK(find(w, id)->state == EnemyState::Stagger);
    CHECK(!until(w, EventType::PlayerHurt, 30)); // its roll never came

    // The same blow from the scythe only hurts it: a cask that winds up rolls.
    auto [scythe, other] = facing(Weapon::Scythe, EnemyKind::Cask, 30);
    CHECK(until_windup(scythe, other, 200));
    scythe.step(press(kAttack));
    CHECK(until(scythe, EventType::Hit, 10));
    CHECK(!saw(scythe, EventType::Interrupt));
    bool rolled = false;
    for (int i = 0; i < 80 && !rolled; ++i) {
        scythe.step({});
        rolled = find(scythe, other)->state == EnemyState::Act;
    }
    CHECK(rolled);
}

TEST(the_sword_strikes_through_a_spuds_lid_just_before_it_attacks) {
    auto [w, id] = facing(Weapon::Sword, EnemyKind::Spud, 36);
    CHECK(until_windup(w, id, 200));
    w.step(press(kAttack));
    CHECK(until(w, EventType::Interrupt, 10));
    CHECK(!saw(w, EventType::Block));
    CHECK(find(w, id)->health < spec(EnemyKind::Spud).health);
    CHECK(find(w, id)->state == EnemyState::Stagger);

    // Too early, the lid takes the blow.
    auto [early, other] = facing(Weapon::Sword, EnemyKind::Spud, 36);
    CHECK(until_windup(early, other, 200, spec(EnemyKind::Spud).windup));
    early.step(press(kAttack));
    CHECK(until(early, EventType::Block, 10));
    CHECK(!saw(early, EventType::Interrupt));
    CHECK_EQ(find(early, other)->health, spec(EnemyKind::Spud).health);
}

TEST(the_sword_does_not_break_what_is_not_winding_up) {
    auto [w, id] = facing(Weapon::Sword, EnemyKind::Puffball, 37); // just outside its own reach: it walks up
    CHECK(find(w, id)->state == EnemyState::Chase);
    w.step(press(kAttack));
    CHECK(until(w, EventType::Hit, 10));
    CHECK(!saw(w, EventType::Interrupt));
    CHECK(find(w, id)->state != EnemyState::Stagger);
}

TEST(the_spear_reaches_further_and_its_tip_hits_harder) {
    const Swing &thrust = spec(Weapon::Spear).swings[0];
    CHECK(thrust.damage * (100 + thrust.tip) / 100 >= spec(EnemyKind::Turnip).health); // a turnip at the tip falls

    // At 50 px the scythe swings at the air, the spear's tip hits half as hard again.
    auto [scythe, a] = facing(Weapon::Scythe, EnemyKind::Cask, 50);
    scythe.step(press(kAttack));
    CHECK(!until(scythe, EventType::Hit, 12));
    auto [far, b] = facing(Weapon::Spear, EnemyKind::Cask, 50);
    far.step(press(kAttack));
    CHECK(until(far, EventType::Hit, 12));
    CHECK_EQ(find(far, b)->health, spec(EnemyKind::Cask).health - thrust.damage * (100 + thrust.tip) / 100);

    // Close up it is an ordinary thrust.
    auto [close, c] = facing(Weapon::Spear, EnemyKind::Cask, 22);
    close.step(press(kAttack));
    CHECK(until(close, EventType::Hit, 12));
    CHECK_EQ(find(close, c)->health, spec(EnemyKind::Cask).health - thrust.damage);
}

TEST(the_spear_is_narrow_but_hits_everything_along_its_line) {
    World w;
    CHECK(w.load_map(hall(), 1, holding(Weapon::Spear)).empty());
    w.no_crits(); // these count damage exactly
    w.stop_waves();
    const int near = place(w, EnemyKind::Cask, 24);
    const int far = place(w, EnemyKind::Cask, 48);
    const int beside = w.spawn(EnemyKind::Cask, w.player().x + px(16), w.player().y + px(26));
    steps(w, kEmergeSteps + 1);
    w.step(press(kAttack));
    steps(w, 20);
    CHECK(find(w, near)->health < spec(EnemyKind::Cask).health);
    CHECK(find(w, far)->health < spec(EnemyKind::Cask).health);
    CHECK_EQ(find(w, beside)->health, spec(EnemyKind::Cask).health);
}

// Every weapon must carry the same bot about as far: none may simply win. Printed for M4's comparison.
TEST(every_weapon_carries_the_bot_through_the_training) {
    for (const int reaction : {12, 1000}) {
        int waves[kWeaponCount]{};
        for (std::uint64_t seed = 1; seed <= 8; ++seed) {
            for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
                waves[weapon] += play_bot(seed, reaction, 60 * 60 * 5, holding(static_cast<Weapon>(weapon))).world.wave();
            }
        }
        std::printf("  bot, %s: wave", reaction < 100 ? "rolling" : "never rolling");
        for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
            std::printf(" %d.%d with the %s%s", waves[weapon] / 8, waves[weapon] % 8 * 10 / 8, bf_test::weapon_name(weapon),
                        weapon + 1 < kWeaponCount ? "," : "\n");
        }
        for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
            for (int other = 0; other < kWeaponCount; ++other) CHECK(waves[weapon] * 3 >= waves[other] * 2);
        }
    }
    for (const Weapon weapon : {Weapon::Hammer, Weapon::Spear}) {
        const BotRun run = play_bot(3, 12, 60 * 60, holding(weapon));
        Replay read;
        CHECK(parse_replay(format_replay(run.replay), read).empty());
        CHECK(read.setup.held == weapon);
        CHECK(run_replay(read).checksum() == read.expect);
    }
}

// --- Skills: what the rope does when it lands ---------------------------------------------------

namespace {

World skilled_hall(Skill skill, Weapon weapon = Weapon::Scythe, char in_the_hall = ':') {
    Setup setup = holding(weapon);
    setup.skill = skill;
    World w;
    CHECK(w.load_map(hall(in_the_hall), 1, setup).empty());
    w.no_crits(); // these count damage exactly
    return w;
}

// Pulls in a light enemy placed to the right and returns its id; the rope has just landed.
int pull_in(World &w, EnemyKind kind, int distance = 100) {
    const int id = place(w, kind, distance);
    steps(w, kEmergeSteps + 1);
    w.step(press(kHitch));
    for (int i = 0; i < 60 && w.player().state != PlayerState::Walk && w.player().state != PlayerState::Swing; ++i) w.step({});
    return id;
}

} // namespace

TEST(without_a_skill_the_rope_only_pulls) {
    World w = empty_hall();
    const int id = pull_in(w, EnemyKind::Turnip);
    CHECK(w.player().state == PlayerState::Walk);
    CHECK_EQ(find(w, id)->health, spec(EnemyKind::Turnip).health);
    CHECK_EQ(w.player().guard, 0);
}

TEST(blade_follows_a_pull_with_a_cut_whatever_the_weapon) {
    for (const Weapon weapon : {Weapon::Scythe, Weapon::Hammer}) {
        World w = skilled_hall(Skill::Blade, weapon);
        const int id = pull_in(w, EnemyKind::Onion);
        CHECK(w.player().state == PlayerState::Swing);
        CHECK_EQ(w.player().swing, kCut);
        CHECK(until(w, EventType::Hit, 20));
        CHECK_EQ(find(w, id)->health, spec(EnemyKind::Onion).health - kCutSwing.damage);
        steps(w, 30);
        CHECK(w.player().state == PlayerState::Walk);
    }
}

TEST(blade_cuts_the_cask_it_flew_to_and_nothing_at_an_empty_post) {
    World w = skilled_hall(Skill::Blade);
    const int id = place(w, EnemyKind::Cask, 100);
    steps(w, kEmergeSteps + 1);
    w.step(press(kHitch));
    int hits = 0;
    for (int i = 0; i < 60; ++i) {
        w.step({});
        hits += saw(w, EventType::Hit);
    }
    CHECK_EQ(hits, 2); // the rope's arrival and the cut
    CHECK_EQ(find(w, id)->health, spec(EnemyKind::Cask).health - kHitchDamage - kCutSwing.damage);

    World post = skilled_hall(Skill::Blade, Weapon::Scythe, 'P');
    post.step(press(kHitch));
    CHECK(!until(post, EventType::Swing, 60));
}

TEST(ward_lands_braced_shoves_what_is_close_and_stops_one_blow) {
    World w = skilled_hall(Skill::Ward, Weapon::Scythe, 'P');
    const int near_post = w.spawn(EnemyKind::Turnip, px(16 * kTileSize + 8), w.player().y); // behind the post
    steps(w, kEmergeSteps + 1);
    const Vec before = find(w, near_post)->pos();
    w.step(press(kHitch));
    CHECK(until(w, EventType::Brace, 60));
    CHECK(w.player().guard > 0);
    steps(w, 10);
    CHECK(length(find(w, near_post)->pos() - w.player().pos()) > length(before - w.player().pos()));

    // The next blow is stopped, and the one who struck reels.
    World guarded = skilled_hall(Skill::Ward);
    const int id = pull_in(guarded, EnemyKind::Turnip, 60);
    CHECK(guarded.player().guard > 0);
    const Enemy *turnip = find(guarded, id);
    CHECK(turnip && turnip->state == EnemyState::Stagger);
    bool stopped = false;
    for (int i = 0; i < kGuardSteps && guarded.player().guard > 0; ++i) {
        guarded.step({});
        stopped = stopped || saw(guarded, EventType::Guard);
    }
    CHECK(stopped);
    CHECK_EQ(guarded.player().health, kPlayerHealth);
    CHECK(find(guarded, id)->state == EnemyState::Stagger);
    // Only one: what comes after hurts again.
    CHECK_EQ(guarded.player().guard, 0);
}

TEST(wild_roots_hold_what_is_near_where_he_lands) {
    World w = skilled_hall(Skill::Wild);
    const int far = place(w, EnemyKind::Turnip, -130);
    const int id = pull_in(w, EnemyKind::Spud, 100);
    const Enemy *spud = find(w, id);
    CHECK(spud && spud->state == EnemyState::Rooted);
    CHECK(find(w, far)->state != EnemyState::Rooted);
    const Vec at = spud->pos();
    steps(w, kRootSteps - 2);
    CHECK(find(w, id)->state == EnemyState::Rooted);
    CHECK(find(w, id)->pos() == at);
    steps(w, 4);
    CHECK(find(w, id)->state != EnemyState::Rooted);

    // Held, it does not attack, and its lid does not turn to Ben: hits go in.
    World again = skilled_hall(Skill::Wild);
    const int second = pull_in(again, EnemyKind::Spud, 100);
    again.step(press(kAttack));
    CHECK(until(again, EventType::Hit, 20));
    CHECK(find(again, second)->health < spec(EnemyKind::Spud).health);
    CHECK(!until(again, EventType::PlayerHurt, kRootSteps / 2));
}

TEST(the_last_enemy_to_hurt_ben_is_remembered) {
    World w = empty_hall();
    CHECK_EQ(w.last_hurt_by(), -1);
    place(w, EnemyKind::Turnip, 30);
    CHECK(until(w, EventType::PlayerHurt, 400));
    CHECK_EQ(w.last_hurt_by(), static_cast<int>(EnemyKind::Turnip));
}

TEST(practice_sends_only_the_kind_that_finished_him) {
    Setup setup;
    setup.practice = 1 + static_cast<int>(EnemyKind::Cask);
    World w;
    CHECK(w.load_map(training_map(), 7, setup).empty());
    CHECK(until(w, EventType::WaveStart, 1000));
    steps(w, 200);
    CHECK(!w.enemies().empty());
    for (const Enemy &e : w.enemies()) CHECK(e.kind == EnemyKind::Cask);
}

TEST(replays_carry_the_skill_and_read_older_setups) {
    Setup setup = holding(Weapon::Hammer);
    setup.skill = Skill::Wild;
    setup.practice = 2;
    setup.cleared = 1;
    const BotRun run = play_bot(5, 12, 60 * 30, setup, true);
    Replay read;
    CHECK(parse_replay(format_replay(run.replay), read).empty());
    CHECK(read.setup == setup);
    CHECK(run_replay(read).checksum() == read.expect);

    Replay old;
    CHECK(parse_replay("setup 1 0 100 3 1 0 0 0 0 1\nrow #@#\n", old).empty());
    CHECK(old.setup.held == Weapon::Hammer);
    CHECK(old.setup.skill == Skill::None);
    CHECK_EQ(old.setup.practice, 0);
    CHECK(!parse_replay("setup 1 0 100 3 1 0 0 0 0 1 9\nrow #@#\n", old).empty());
}

// One choice per branch: none may cost a bot that uses the rope anything, none may simply win, and
// each must stay useful with both weapons. The bot does not play to a skill (it never waits for the
// roots or stays in the guard), so it shows little gain: that is for the playtest. Printed for M4.
TEST(every_skill_helps_with_both_weapons) {
    constexpr int kSeeds = 16;
    for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
        int waves[kSkillCount]{};
        for (int skill = 0; skill < kSkillCount; ++skill) {
            Setup setup = holding(static_cast<Weapon>(weapon));
            setup.skill = static_cast<Skill>(skill);
            for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) waves[skill] += play_bot(seed, 12, 60 * 60 * 5, setup, true).world.wave();
        }
        std::printf("  bot with the rope, %s: wave %d.%d without a skill, blade %d.%d, ward %d.%d, wild %d.%d\n",
                    bf_test::weapon_name(weapon), waves[0] / kSeeds, waves[0] % kSeeds * 10 / kSeeds, waves[1] / kSeeds,
                    waves[1] % kSeeds * 10 / kSeeds, waves[2] / kSeeds, waves[2] % kSeeds * 10 / kSeeds, waves[3] / kSeeds,
                    waves[3] % kSeeds * 10 / kSeeds);
        for (int skill = 1; skill < kSkillCount; ++skill) {
            CHECK(waves[skill] * 20 >= waves[0] * 19);
            for (int other = 1; other < kSkillCount; ++other) CHECK(waves[skill] * 3 >= waves[other] * 2);
        }
    }
}

// --- R2: the second skill of each branch -------------------------------------------------------

namespace {

World active_hall(Active active, Weapon weapon = Weapon::Scythe) {
    Setup setup = holding(weapon);
    setup.slots[0] = active;
    World w;
    CHECK(w.load_map(hall(), 1, setup).empty());
    w.no_crits(); // these count damage exactly
    w.stop_waves();
    return w;
}

// Steps until the enemy is `left` steps from the end of its windup.
bool until_late_windup(World &w, int id, int left, int limit = 300) {
    for (int i = 0; i < limit; ++i) {
        const Enemy *e = find(w, id);
        if (e && e->state == EnemyState::Windup && e->timer >= spec(e->kind).windup - left) return true;
        w.step({});
    }
    return false;
}

} // namespace

TEST(counter_takes_no_blow_and_answers_with_a_cut) {
    World w = active_hall(Active::Counter);
    const int id = place(w, EnemyKind::Turnip, 34);
    steps(w, kEmergeSteps + 1);
    CHECK(until_late_windup(w, id, 4));
    w.step(press(kActive));
    CHECK(w.player().state == PlayerState::Counter);
    bool answered = false;
    for (int i = 0; i < 40 && !answered; ++i) {
        w.step({});
        for (const Event &e : w.events()) answered |= e.type == EventType::Counter && e.value == 1;
    }
    CHECK(answered);
    CHECK_EQ(w.player().health, kPlayerHealth);
    CHECK(w.player().state == PlayerState::Swing && w.player().swing == kCut);
    CHECK(until(w, EventType::Hit, 20) || !find(w, id));

    // Too early, the stance is over before the leap, and R2 needs a pause before the next.
    World early = active_hall(Active::Counter);
    const int other = place(early, EnemyKind::Turnip, 34);
    steps(early, kEmergeSteps + 1);
    CHECK(until_late_windup(early, other, spec(EnemyKind::Turnip).windup));
    early.step(press(kActive));
    steps(early, kCounterSteps + 2);
    early.step(press(kActive));
    CHECK(early.player().state != PlayerState::Counter);
}

TEST(bash_stops_a_rolling_cask_and_goes_through_a_lid) {
    World w = active_hall(Active::Bash);
    const int cask = place(w, EnemyKind::Cask, 70);
    steps(w, kEmergeSteps + 1);
    bool rolling = false;
    for (int i = 0; i < 200 && !rolling; ++i) {
        w.step({});
        const Enemy *e = find(w, cask);
        rolling = e->state == EnemyState::Act && length(e->pos() - w.player().pos()) < px(44);
    }
    CHECK(rolling);
    w.step(press(kActive));
    CHECK(until(w, EventType::Bash, 10));
    CHECK(find(w, cask)->state == EnemyState::Stagger);
    CHECK_EQ(w.player().health, kPlayerHealth);

    World lid = active_hall(Active::Bash);
    const int spud = place(lid, EnemyKind::Spud, 34);
    steps(lid, kEmergeSteps + 1);
    lid.step(press(kActive));
    CHECK(until(lid, EventType::Bash, 10));
    CHECK(!saw(lid, EventType::Block));
    CHECK(find(lid, spud)->health < spec(EnemyKind::Spud).health);
    CHECK(find(lid, spud)->state == EnemyState::Stagger);
}

TEST(spores_make_an_attack_come_to_nothing) {
    World w = active_hall(Active::Spores);
    const int puff = place(w, EnemyKind::Puffball, 30);
    steps(w, kEmergeSteps + 1);
    CHECK(until_late_windup(w, puff, spec(EnemyKind::Puffball).windup - 10));
    w.step(press(kActive));
    CHECK(saw(w, EventType::Spores) && saw(w, EventType::Fizzle));
    CHECK(find(w, puff)->state == EnemyState::Chase);
    const Vec cloud = w.clouds().at(0).pos();
    for (int i = 0; i < kSporeSteps - 10; ++i) { // no attack starts in the cloud; it may walk out of it
        w.step({});
        const Enemy *e = find(w, puff);
        if (e && e->state == EnemyState::Windup && e->timer == 0) {
            CHECK(length(e->pos() - cloud) > px(kSporeReach + spec(EnemyKind::Puffball).radius));
        }
    }
    CHECK(w.clouds().size() == 1);
    steps(w, 20);
    CHECK(w.clouds().empty());
}

// --- The third move of each branch, and rank 2 ------------------------------------------------------

namespace {

World move_hall(Active move, Variant variant = Variant::None, char in_the_hall = ':') {
    Setup setup;
    setup.slots[0] = move;
    setup.variants[static_cast<std::size_t>(move)] = variant;
    World w;
    CHECK(w.load_map(hall(in_the_hall), 1, setup).empty());
    w.no_crits(); // these count damage exactly
    w.stop_waves();
    return w;
}

World rope_hall(Skill skill, Variant variant, char in_the_hall = ':') {
    Setup setup;
    setup.skill = skill;
    setup.skill_variant = variant;
    World w;
    CHECK(w.load_map(hall(in_the_hall), 1, setup).empty());
    w.no_crits(); // these count damage exactly
    return w;
}

int count(const World &w, EventType type, int value = -1) {
    return static_cast<int>(std::count_if(w.events().begin(), w.events().end(), [&](const Event &e) {
        return e.type == type && (value < 0 || e.value == value);
    }));
}

} // namespace

TEST(bleed_notches_and_the_wound_finishes_a_turnip) {
    World w = move_hall(Active::Bleed);
    const int id = place(w, EnemyKind::Turnip, 24);
    steps(w, kEmergeSteps - 4);
    w.step(press(kActive));
    CHECK(w.player().state == PlayerState::Swing && w.player().swing == kNotch);
    CHECK(until(w, EventType::Bleed, 20));
    CHECK(find(w, id)->bleed > 0);
    CHECK_EQ(find(w, id)->health, spec(EnemyKind::Turnip).health - kNotchSwing.damage);
    // No more blows: what is left bleeds away (it may still leap at him).
    int ticks = 0;
    for (int i = 0; i < kBleedSteps + 10 && find(w, id); ++i) {
        w.step({});
        ticks += count(w, EventType::Bleed, 1);
    }
    CHECK(!find(w, id));
    CHECK(ticks >= 4);
}

TEST(a_spreading_wound_passes_to_those_close_when_one_falls) {
    World w = move_hall(Active::Bleed, Variant::B);
    const int first = place(w, EnemyKind::Turnip, 24);
    const int second = place(w, EnemyKind::Turnip, 56); // beyond the notch, close to the first
    steps(w, kEmergeSteps - 4);
    w.step(press(kActive));
    CHECK(until(w, EventType::Bleed, 20));
    CHECK_EQ(find(w, second)->bleed, 0);
    for (int i = 0; i < kBleedSteps + 10 && find(w, first); ++i) w.step({});
    CHECK(!find(w, first));
    const Enemy *other = find(w, second);
    CHECK(other && (other->bleed > 0 || other->health < other->max_health));

    // A root does not bleed.
    World deep = move_hall(Active::Bleed, Variant::A);
    const int id = place(deep, EnemyKind::Spud, 24);
    steps(deep, kEmergeSteps + 1);
    deep.step(press(kActive, -kAxisMax)); // from behind its lid does not matter: it is beside him
    for (int i = 0; i < 20; ++i) deep.step({});
    const Enemy *spud = find(deep, id);
    CHECK(spud && (spud->bleed == 0 || spud->bleed > kBleedSteps));
}

TEST(the_last_swing_of_a_combo_sets_them_alight_and_the_fire_jumps_over) {
    for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
        Setup setup;
        setup.held = static_cast<Weapon>(weapon);
        setup.ember = true;
        World w;
        CHECK(w.load_map(hall(':'), 1, setup).empty());
        w.no_crits();
        w.stop_waves();
        const int id = place(w, EnemyKind::Cask, 26);
        const int behind = place(w, EnemyKind::Turnip, 200);
        steps(w, kEmergeSteps + 1);
        const int last = spec(setup.held).combo - 1;
        for (int i = 0; i < 200 && find(w, id)->burn == 0; ++i) {
            w.step(press(i % 2 == 0 ? kAttack : 0));
            if (w.player().swing < last) CHECK_EQ(find(w, id)->burn, 0); // only the last one
        }
        CHECK(find(w, id)->burn > 0);
        CHECK(saw(w, EventType::Burn));
        CHECK_EQ(find(w, behind)->burn, 0);
    }
}

TEST(fire_jumps_to_who_stands_close_burns_out_and_leaves_roots_alone) {
    Setup setup;
    setup.ember = true;
    World w;
    CHECK(w.load_map(hall(':'), 1, setup).empty());
    w.no_crits();
    w.stop_waves();
    const int a = place(w, EnemyKind::Cask, 26);
    const int b = place(w, EnemyKind::Cask, 48); // out of the blade's reach, close to the first
    steps(w, kEmergeSteps + 1);
    bool jumped = false;
    int burned = 0;
    for (int i = 0; i < 600; ++i) {
        w.step(press(i < 60 && i % 2 == 0 ? kAttack : 0));
        jumped = jumped || (find(w, b) && find(w, b)->burn > 0);
        burned += count(w, EventType::Burn, 1);
    }
    CHECK(jumped);
    CHECK(burned > 0);
    for (const int id : {a, b}) CHECK(!find(w, id) || find(w, id)->burn == 0); // not for ever
}

TEST(thorns_prick_whoever_strikes_and_bark_halves_the_blow) {
    for (const Variant v : {Variant::None, Variant::A}) {
        World w = move_hall(Active::Thorns, v);
        const int id = place(w, EnemyKind::Turnip, 30);
        steps(w, kEmergeSteps + 1);
        w.step(press(kActive));
        CHECK(saw(w, EventType::Thorns));
        CHECK(w.player().thorns > 0);
        CHECK(until(w, EventType::PlayerHurt, 200));
        CHECK_EQ(count(w, EventType::Thorns, 1), 1);
        const int blow = spec(EnemyKind::Turnip).damage;
        CHECK_EQ(w.player().health, kPlayerHealth - (v == Variant::A ? blow / 2 : blow));
        CHECK_EQ(find(w, id)->health, spec(EnemyKind::Turnip).health - kThornDamage);
    }
    // Bramble pricks who stands close, without a blow.
    World w = move_hall(Active::Thorns, Variant::B);
    const int id = place(w, EnemyKind::Puffball, 14);
    steps(w, kEmergeSteps + 1);
    w.step(press(kActive));
    steps(w, kBrambleEvery + 1);
    CHECK(find(w, id)->health < spec(EnemyKind::Puffball).health);
}

TEST(a_seedling_sprouts_and_bites_what_comes_near) {
    World w = move_hall(Active::Seedling);
    w.step(press(kActive)); // planted to the right
    CHECK(saw(w, EventType::Sprout));
    CHECK_EQ(static_cast<int>(w.sprouts().size()), 1);
    const int id = place(w, EnemyKind::Turnip, 60);
    CHECK(until(w, EventType::Bite, 120));
    const Enemy *turnip = find(w, id);
    CHECK(!turnip || turnip->health < spec(EnemyKind::Turnip).health);
    steps(w, kSproutSteps);
    CHECK(w.sprouts().empty());

    // Quick bites twice as often; old growth lives twice as long.
    World quick = move_hall(Active::Seedling, Variant::A);
    quick.step(press(kActive));
    const int puff = place(quick, EnemyKind::Puffball, 44);
    steps(quick, kEmergeSteps + 1);
    int bites = 0;
    for (int i = 0; i < kSproutEvery * 2; ++i) {
        quick.step({});
        bites += count(quick, EventType::Bite);
    }
    CHECK(bites >= 3 || !find(quick, puff));
    World old = move_hall(Active::Seedling, Variant::B);
    old.step(press(kActive));
    steps(old, kSproutSteps + 10);
    CHECK_EQ(static_cast<int>(old.sprouts().size()), 1);
}

TEST(three_buttons_each_with_its_own_pause) {
    Setup setup;
    setup.slots = {Active::Thorns, Active::Spores, Active::Seedling};
    World w;
    CHECK(w.load_map(hall(), 1, setup).empty());
    w.no_crits(); // these count damage exactly
    w.stop_waves();
    w.step(press(kSlotButtons[1]));
    CHECK(saw(w, EventType::Spores));
    w.step({});
    w.step(press(kSlotButtons[2]));
    CHECK(saw(w, EventType::Sprout));
    w.step({});
    w.step(press(kSlotButtons[0]));
    CHECK(saw(w, EventType::Thorns));
    CHECK(w.player().pauses[1] > 0 && w.player().pauses[2] > w.player().pauses[1]);
    w.step({});
    w.step(press(kSlotButtons[1])); // not ready yet
    CHECK(!saw(w, EventType::Spores));
}

TEST(rank_two_variants_change_the_moves) {
    // Riposte: two cuts answer a blow. Patience: the stance lasts twice as long.
    World riposte = move_hall(Active::Counter, Variant::A);
    const int id = place(riposte, EnemyKind::Turnip, 34);
    steps(riposte, kEmergeSteps + 1);
    CHECK(until_late_windup(riposte, id, 4));
    riposte.step(press(kActive));
    int cuts = 0;
    for (int i = 0; i < 60; ++i) {
        riposte.step({});
        cuts += count(riposte, EventType::Swing, kCut);
    }
    CHECK_EQ(cuts, 2);
    World patience = move_hall(Active::Counter, Variant::B);
    patience.step(press(kActive));
    steps(patience, kCounterSteps + 4);
    CHECK(patience.player().state == PlayerState::Counter);
    steps(patience, kLongCounterSteps - kCounterSteps);
    CHECK(patience.player().state == PlayerState::Walk);

    // Ring: the bash goes all round, also behind him.
    World ring = move_hall(Active::Bash, Variant::B);
    const int behind = place(ring, EnemyKind::Turnip, -24);
    steps(ring, kEmergeSteps + 1);
    ring.step(press(kActive));
    CHECK(until(ring, EventType::Bash, 20));
    CHECK(find(ring, behind)->health < spec(EnemyKind::Turnip).health);
    // Charge: further, and harder.
    World charge = move_hall(Active::Bash, Variant::A);
    const int far = place(charge, EnemyKind::Spud, 56);
    steps(charge, kEmergeSteps + 1);
    charge.step(press(kActive));
    CHECK(until(charge, EventType::Bash, 20));
    CHECK_EQ(find(charge, far)->health, find(charge, far)->max_health - kChargeDamage);

    // Thick spores reach further; lingering ones stay longer.
    World thick = move_hall(Active::Spores, Variant::A);
    thick.step(press(kActive));
    CHECK_EQ(thick.clouds().at(0).reach, kThickSporeReach);
    World linger = move_hall(Active::Spores, Variant::B);
    linger.step(press(kActive));
    steps(linger, kSporeSteps + 10);
    CHECK_EQ(static_cast<int>(linger.clouds().size()), 1);
}

TEST(rank_two_variants_change_what_the_rope_does) {
    // Double cut: two cuts after landing.
    World twice = rope_hall(Skill::Blade, Variant::A);
    const int id = pull_in(twice, EnemyKind::Cask, 100);
    int cuts = 0;
    for (int i = 0; i < 60; ++i) {
        twice.step({});
        cuts += count(twice, EventType::Swing, kCut);
    }
    CHECK_EQ(cuts, 1); // the first started as he landed, in pull_in
    CHECK(find(twice, id)->health <= spec(EnemyKind::Cask).health - kHitchDamage - 2 * kCutSwing.damage);
    // Wide cut: all round, also at an empty post.
    World wide = rope_hall(Skill::Blade, Variant::B, 'P');
    const int behind = place(wide, EnemyKind::Turnip, 20); // will be behind him once he flies to the post
    steps(wide, kEmergeSteps + 1);
    wide.step(press(kHitch));
    bool cut = false;
    for (int i = 0; i < 60 && !cut; ++i) {
        wide.step({});
        cut = count(wide, EventType::Swing, kWideCut) > 0;
    }
    CHECK(cut);
    (void)behind;
    // Long guard, and wide shove.
    World guard = rope_hall(Skill::Ward, Variant::A);
    pull_in(guard, EnemyKind::Onion, 100);
    CHECK(guard.player().guard > kGuardSteps);
    World shove = rope_hall(Skill::Ward, Variant::B, 'P');
    const int near_post = shove.spawn(EnemyKind::Spud, px(16 * kTileSize + 8), shove.player().y + px(40));
    steps(shove, kEmergeSteps + 1);
    shove.step(press(kHitch));
    CHECK(until(shove, EventType::Brace, 60));
    CHECK(find(shove, near_post)->state == EnemyState::Stagger);
    // Deep roots hold twice as long.
    World deep = rope_hall(Skill::Wild, Variant::A);
    const int held = pull_in(deep, EnemyKind::Spud, 100);
    steps(deep, kRootSteps + 10);
    CHECK(find(deep, held)->state == EnemyState::Rooted);
    steps(deep, kDeepRootSteps - kRootSteps);
    CHECK(find(deep, held)->state != EnemyState::Rooted);
}

TEST(slots_and_variants_are_in_the_replay) {
    Setup setup;
    setup.slots = {Active::Seedling, Active::Bash, Active::Bleed};
    setup.skill = Skill::Ward;
    setup.skill_variant = Variant::B;
    setup.variants[static_cast<std::size_t>(Active::Bash)] = Variant::A;
    const BotRun run = play_bot(4, 12, 60 * 40, setup);
    Replay read;
    CHECK(parse_replay(format_replay(run.replay), read).empty());
    CHECK(read.setup == run.replay.setup);
    CHECK(run_replay(read).checksum() == read.expect);
    CHECK(!parse_replay("setup 1 0 100 0 0 0 0 0 0 1 2 0 0 0 0 0 1 0 2 3 4\nrow #@#\n", read).empty()); // variant 4
}

TEST(what_falls_is_experience) {
    World w = active_hall(Active::None);
    place(w, EnemyKind::Turnip, 26);
    steps(w, kEmergeSteps + 1);
    for (int i = 0; i < 120 && !w.enemies().empty(); ++i) w.step(press(i % 2 ? 0 : kAttack));
    CHECK(w.enemies().empty());
    CHECK_EQ(w.setup().xp, kXp[static_cast<std::size_t>(EnemyKind::Turnip)]);
}

TEST(r2_and_experience_are_in_the_replay) {
    Setup setup = holding(Weapon::Sword);
    setup.slots[0] = Active::Bash;
    setup.xp = 17;
    const BotRun run = play_bot(5, 12, 60 * 40, setup);
    Replay read;
    CHECK(parse_replay(format_replay(run.replay), read).empty());
    CHECK(read.setup.slots[0] == Active::Bash && read.setup.xp == 17);
    CHECK(run_replay(read).checksum() == read.expect);
    CHECK(run.world.setup().xp > 17);
    // Recorded before R2: nothing on it.
    Replay old;
    CHECK(parse_replay("setup 1 0 100 0 0 0 0 0 0 1 2 0 0 0 0 0\nrow #@#\n", old).empty());
    CHECK(old.setup.slots[0] == Active::None && old.setup.xp == 0);
    CHECK(!parse_replay("setup 1 0 100 0 0 0 0 0 0 1 2 0 0 0 0 0 9\nrow #@#\n", old).empty());
}

// Rank 2 should never cost the bot anything: each variant against rank 1 of the same move, rolling, on R2.
TEST(no_variant_costs_the_bot_anything) {
    constexpr int kSeeds = 8;
    constexpr const char *kNames[]{"", "counter", "bash", "spores", "bleed", "thorns", "seedling"};
    for (int active = 1; active < kActiveCount; ++active) {
        int waves[kVariantCount]{};
        for (int v = 0; v < kVariantCount; ++v) {
            Setup setup;
            setup.slots[0] = static_cast<Active>(active);
            setup.variants[static_cast<std::size_t>(active)] = static_cast<Variant>(v);
            for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) waves[v] += play_bot(seed, 12, 60 * 60 * 5, setup).world.wave();
        }
        std::printf("  bot, rolling, %s: wave %d.%d at rank 1, A %d.%d, B %d.%d\n", kNames[active], waves[0] / kSeeds,
                    waves[0] % kSeeds * 10 / kSeeds, waves[1] / kSeeds, waves[1] % kSeeds * 10 / kSeeds, waves[2] / kSeeds,
                    waves[2] % kSeeds * 10 / kSeeds);
        for (int v = 1; v < kVariantCount; ++v) CHECK(waves[v] * 10 >= waves[0] * 9);
    }
    constexpr const char *kSkills[]{"", "blade", "ward", "wild"};
    for (int skill = 1; skill < kSkillCount; ++skill) { // the bot that ropes
        int waves[kVariantCount]{};
        for (int v = 0; v < kVariantCount; ++v) {
            Setup setup;
            setup.skill = static_cast<Skill>(skill);
            setup.skill_variant = static_cast<Variant>(v);
            for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) waves[v] += play_bot(seed, 12, 60 * 60 * 5, setup, true).world.wave();
        }
        std::printf("  bot with the rope, %s: wave %d.%d at rank 1, A %d.%d, B %d.%d\n", kSkills[skill], waves[0] / kSeeds,
                    waves[0] % kSeeds * 10 / kSeeds, waves[1] / kSeeds, waves[1] % kSeeds * 10 / kSeeds, waves[2] / kSeeds,
                    waves[2] % kSeeds * 10 / kSeeds);
        for (int v = 1; v < kVariantCount; ++v) CHECK(waves[v] * 10 >= waves[0] * 9);
    }
}

// The bot uses R2 when an attack is coming, instead of rolling. None may cost it anything; none may simply win.
TEST(every_r2_skill_helps_the_bot) {
    constexpr int kSeeds = 16;
    for (const int reaction : {12, 1000}) {
        int waves[kActiveCount]{};
        for (int active = 0; active < kActiveCount; ++active) {
            Setup setup;
            setup.slots[0] = static_cast<Active>(active);
            for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) waves[active] += play_bot(seed, reaction, 60 * 60 * 5, setup).world.wave();
        }
        std::printf("  bot, %s, R2: wave", reaction < 100 ? "rolling" : "never rolling");
        constexpr const char *kNames[]{"without", "counter", "bash", "spores", "bleed", "thorns", "seedling"};
        for (int active = 0; active < kActiveCount; ++active) {
            std::printf(" %s %d.%d", kNames[active], waves[active] / kSeeds, waves[active] % kSeeds * 10 / kSeeds);
        }
        std::printf("\n");
        for (int active = 1; active < kActiveCount; ++active) {
            CHECK(waves[active] * 20 >= waves[0] * 19);
            for (int other = 1; other < kActiveCount; ++other) CHECK(waves[active] * 3 >= waves[other] * 2);
        }
    }
}

// --- Special attacks: one for each weapon -----------------------------------------------------------

namespace {

// Ben with this weapon and its special learned, in the hall without waves.
World special_hall(Weapon weapon, bool known = true, bool second = false) {
    Setup setup = holding(weapon);
    setup.special = known;
    setup.second = second;
    World w;
    CHECK(w.load_map(hall(), 1, setup).empty());
    w.no_crits(); // these count damage exactly
    w.stop_waves();
    return w;
}

// Fills the bar and holds the heavy attack, aimed right, until the special is ready.
void hold_special(World &w) {
    w.fill_power();
    for (int i = 0; i < 200 && !w.special_held(); ++i) w.step(press(kAttack));
    CHECK(w.special_held());
}

// Holds on for a while: enemies placed meanwhile come up.
void hold_on(World &w, int count) {
    for (int i = 0; i < count; ++i) w.step(press(kAttack));
}

// Lets go: the special begins.
bool let_go(World &w) {
    w.step(press(0));
    return saw(w, EventType::Special);
}

} // namespace

TEST(the_weapons_blows_fill_the_bar_and_count_as_mastery) {
    auto [w, id] = facing(Weapon::Scythe, EnemyKind::Cask, 24);
    w.step(press(kAttack));
    CHECK(until(w, EventType::Hit, 12));
    CHECK_EQ(w.setup().mastery, spec(Weapon::Scythe).swings[0].damage);
    CHECK_EQ(w.player().power, 0); // the special is not learned: no bar
    (void)id;

    World known = special_hall(Weapon::Scythe);
    place(known, EnemyKind::Cask, 24);
    steps(known, kEmergeSteps + 1);
    known.step(press(kAttack));
    CHECK(until(known, EventType::Hit, 12));
    CHECK_EQ(known.player().power, spec(Weapon::Scythe).swings[0].damage);
    // The skills' cuts are not the weapon's: neither bar nor mastery.
    Setup notch = holding(Weapon::Scythe);
    notch.special = true;
    notch.slots[0] = Active::Bleed;
    World cut;
    CHECK(cut.load_map(hall(), 1, notch).empty());
    cut.no_crits(); // these count damage exactly
    cut.stop_waves();
    place(cut, EnemyKind::Cask, 24);
    steps(cut, kEmergeSteps + 1);
    cut.step(press(kActive));
    CHECK(until(cut, EventType::Hit, 12));
    CHECK_EQ(cut.setup().mastery, 0);
    CHECK_EQ(cut.player().power, 0);
}

TEST(holding_on_past_the_charge_readies_the_special_only_with_a_full_bar) {
    World w = special_hall(Weapon::Scythe);
    for (int held = 0; held < spec(Weapon::Scythe).charge + kSpecialHold + 20; ++held) {
        w.step(press(kAttack));
        CHECK(!saw(w, EventType::SpecialReady));
    }
    w.step({});
    CHECK(w.player().state == PlayerState::Swing && w.player().swing == kHeavy); // only the heavy swing

    steps(w, 60);
    w.fill_power();
    bool ready = false;
    for (int i = 0; i < 120 && !ready; ++i) {
        w.step(press(kAttack));
        ready = saw(w, EventType::SpecialReady);
    }
    CHECK(ready && w.special_held());
    w.step({});
    CHECK(saw(w, EventType::Special));
    CHECK(w.player().state == PlayerState::Special);
    CHECK_EQ(w.player().power, 0); // the bar empties

    // Let go a little too early, and it is the heavy swing; the bar stays full.
    World early = special_hall(Weapon::Scythe);
    early.fill_power();
    for (int i = 0; i < 200 && early.player().state != PlayerState::Charge; ++i) early.step(press(kAttack));
    hold_on(early, spec(Weapon::Scythe).charge + kSpecialHold - 4);
    early.step({});
    CHECK(early.player().swing == kHeavy && early.special_ready());
    // Not learned: a full bar does not count, and holding on is only the heavy swing.
    World unknown = special_hall(Weapon::Scythe, false);
    unknown.fill_power();
    CHECK(!unknown.special_ready());
}

TEST(the_whirlwind_cuts_all_round_while_ben_walks) {
    World w = special_hall(Weapon::Scythe);
    hold_special(w);
    const int right = place(w, EnemyKind::Turnip, 26);
    const int left = place(w, EnemyKind::Turnip, -26);
    const int below = w.spawn(EnemyKind::Turnip, w.player().x, w.player().y + px(24));
    hold_on(w, kEmergeSteps + 1);
    CHECK(let_go(w));
    int turns = 0;
    for (int i = 0; i < 300 && w.player().state == PlayerState::Special; ++i) {
        w.step({});
        turns += count(w, EventType::Swing, kSpecial);
    }
    CHECK_EQ(turns, kWhirlSteps / kWhirlEvery);
    CHECK(!find(w, right) && !find(w, left) && !find(w, below)); // three turnips all round fell
    CHECK(w.player().state == PlayerState::Walk);
    CHECK(w.setup().mastery >= 3 * spec(EnemyKind::Turnip).health); // the special counts too

    // He walks with it, slowly; a roll ends it at once.
    World roll = special_hall(Weapon::Scythe);
    hold_special(roll);
    CHECK(let_go(roll));
    const int from = roll.player().x;
    steps(roll, 30, kRight);
    CHECK(roll.player().state == PlayerState::Special);
    CHECK(roll.player().x - from >= kWhirlSpeed * 28 && roll.player().x - from <= kWhirlSpeed * 30);
    roll.step(press(kDodge));
    CHECK(roll.player().state == PlayerState::Dodge);
}

TEST(the_earthquake_flings_what_stands_on_its_line) {
    World w = special_hall(Weapon::Hammer);
    hold_special(w);
    const int near = place(w, EnemyKind::Spud, 40); // its lid faces him: the floor does not care
    const int far = place(w, EnemyKind::Cask, 96);
    const int beside = w.spawn(EnemyKind::Spud, w.player().x + px(40), w.player().y + px(44));
    hold_on(w, kEmergeSteps + 1);
    CHECK(let_go(w));
    CHECK(until(w, EventType::Quake, kQuakeWindup + 2));
    bool flung = false;
    for (int i = 0; i < kQuakeSteps && w.player().state == PlayerState::Special; ++i) {
        CHECK(!saw(w, EventType::Block));
        w.step({});
        if (const Enemy *e = find(w, near)) flung = flung || e->flung > 0;
    }
    const Swing &quake = kSpecialSwings[static_cast<std::size_t>(Weapon::Hammer)];
    CHECK(flung);
    CHECK(find(w, near)->health <= spec(EnemyKind::Spud).health - quake.damage);
    CHECK_EQ(find(w, far)->health, spec(EnemyKind::Cask).health - quake.damage);
    CHECK_EQ(find(w, beside)->health, spec(EnemyKind::Spud).health);
}

TEST(the_flurry_cuts_three_times_and_breaks_any_windup) {
    World w = special_hall(Weapon::Sword);
    hold_special(w);
    const int spud = place(w, EnemyKind::Spud, 32);
    // Holding on until it has just begun to wind up, when the sword's plain blow would only meet the lid.
    for (int i = 0; i < 300; ++i) {
        const Enemy *e = find(w, spud);
        if (e->state == EnemyState::Windup && e->timer >= 2) break;
        w.step(press(kAttack));
    }
    CHECK(find(w, spud)->state == EnemyState::Windup);
    CHECK(find(w, spud)->timer < spec(EnemyKind::Spud).windup - kAimLockSteps);
    CHECK(let_go(w));
    int cuts = 0;
    bool broke = false;
    for (int i = 0; i < 60; ++i) {
        cuts += count(w, EventType::Swing, kSpecial);
        broke = broke || saw(w, EventType::Interrupt);
        CHECK(!saw(w, EventType::Block) && !saw(w, EventType::PlayerHurt));
        w.step({});
    }
    const Swing &flurry = kSpecialSwings[static_cast<std::size_t>(Weapon::Sword)];
    CHECK_EQ(cuts, kFlurryCuts);
    CHECK(broke);
    CHECK_EQ(find(w, spud)->health, spec(EnemyKind::Spud).health - kFlurryCuts * flurry.damage);
}

TEST(the_vault_leaps_over_a_cask_and_thrusts_at_it_from_behind) {
    World w = special_hall(Weapon::Spear);
    hold_special(w);
    const int cask = place(w, EnemyKind::Cask, 30);
    hold_on(w, kEmergeSteps + 1);
    CHECK(let_go(w));
    CHECK(saw(w, EventType::Vault));
    for (int i = 0; i < kVaultSteps + 1 && w.player().state == PlayerState::Special; ++i) {
        w.step({});
        CHECK(!saw(w, EventType::PlayerHurt));
    }
    CHECK(w.player().x > find(w, cask)->x + px(20));             // beyond it
    CHECK(w.player().swing == kSpecial && w.player().dir.x < 0); // and thrusts back
    CHECK(until(w, EventType::Hit, 12));
    CHECK(find(w, cask)->health < spec(EnemyKind::Cask).health);

    // Nobody in front: a plain leap.
    World plain = special_hall(Weapon::Spear);
    hold_special(plain);
    const int from = plain.player().x;
    CHECK(let_go(plain));
    steps(plain, kVaultSteps);
    CHECK(plain.player().x - from >= px(kVaultPlain - 4) && plain.player().x - from <= px(kVaultPlain + 4));

    // Nothing hurts him in the air: a cask that has just begun to roll at him.
    World air = special_hall(Weapon::Spear);
    hold_special(air);
    const int roller = place(air, EnemyKind::Cask, 60);
    for (int i = 0; i < 400; ++i) {
        const Enemy *e = find(air, roller);
        if (e->state == EnemyState::Act) break;
        air.step(press(kAttack));
    }
    CHECK(find(air, roller)->state == EnemyState::Act);
    CHECK(let_go(air));
    bool passed = false;
    for (int i = 0; i < kVaultSteps + 30; ++i) {
        CHECK(!saw(air, EventType::PlayerHurt));
        passed = passed || find(air, roller)->x < air.player().x;
        air.step({});
    }
    CHECK(passed);
}

TEST(the_reaping_arc_pulls_light_enemies_in_and_reaches_round_a_lid) {
    World w = special_hall(Weapon::Scythe, true, true);
    hold_special(w);
    const int turnip = place(w, EnemyKind::Turnip, 58);
    const int spud = w.spawn(EnemyKind::Spud, w.player().x + px(40), w.player().y + px(34));
    const int cask = w.spawn(EnemyKind::Cask, w.player().x + px(40), w.player().y - px(38));
    hold_on(w, kEmergeSteps + 1);
    const Vec from = find(w, turnip)->pos();
    const Vec heavy = find(w, cask)->pos();
    CHECK(let_go(w));
    CHECK(w.player().swing == kSpecial && w.player().state == PlayerState::Swing);
    bool spud_hit = false;
    for (int i = 0; i < 26; ++i) {
        CHECK(!saw(w, EventType::Block));
        w.step({});
        const Enemy *s = find(w, spud);
        spud_hit = spud_hit || !s || s->health < spec(EnemyKind::Spud).health;
    }
    CHECK(spud_hit);
    const Enemy *t = find(w, turnip);
    CHECK(!t || from.x - t->x > px(12)); // dead at once, or a step closer
    if (t) CHECK(t->x - w.player().x >= px(10));
    CHECK(find(w, cask)->health < spec(EnemyKind::Cask).health);
    CHECK(length(find(w, cask)->pos() - heavy) < px(14)); // a heavy one hardly moves
}

TEST(the_thrown_hammer_flies_out_and_back_and_a_roll_calls_it_home) {
    World w = special_hall(Weapon::Hammer, true, true);
    hold_special(w);
    const int cask = place(w, EnemyKind::Cask, 70);
    hold_on(w, kEmergeSteps + 1);
    CHECK(let_go(w));
    CHECK(until(w, EventType::Hurl, kThrowWindup + 2));
    int hits = 0;
    int far = 0;
    bool turned = false;
    bool caught = false;
    for (int i = 0; i < kThrowMost && !caught; ++i) {
        w.step({});
        hits += count(w, EventType::Hit);
        far = std::max(far, w.player().mark.x - w.player().x);
        turned = turned || w.player().back;
        caught = w.player().state == PlayerState::Walk;
    }
    CHECK(turned && caught);
    CHECK_EQ(hits, 2); // once each way
    CHECK(far > px(90) && far <= px(kThrowReach + 8));
    CHECK_EQ(find(w, cask)->health, spec(EnemyKind::Cask).health - 2 * kSecondSwings[1].damage);

    World roll = special_hall(Weapon::Hammer, true, true);
    hold_special(roll);
    CHECK(let_go(roll));
    steps(roll, kThrowWindup + 6);
    roll.step(press(kDodge, -kAxisMax));
    CHECK(roll.player().state == PlayerState::Dodge);
}

TEST(the_dash_cut_goes_through_a_spud_and_strikes_its_back) {
    World w = special_hall(Weapon::Sword, true, true);
    hold_special(w);
    const int spud = place(w, EnemyKind::Spud, 44);
    hold_on(w, kEmergeSteps + 1);
    CHECK(let_go(w));
    bool cut = false;
    for (int i = 0; i < kDashWindup + kDashSteps + 6; ++i) {
        w.step({});
        cut = cut || saw(w, EventType::Dash);
        CHECK(!saw(w, EventType::Block) && !saw(w, EventType::PlayerHurt));
    }
    CHECK(cut);
    const Enemy *e = find(w, spud);
    CHECK(e && w.player().x > e->x + px(10) && w.player().dir.x < 0);
    CHECK_EQ(e->health, spec(EnemyKind::Spud).health - kSecondSwings[2].damage);
}

TEST(the_skewer_carries_a_light_enemy_to_a_wall_and_a_heavy_one_stops_it) {
    World w = special_hall(Weapon::Spear, true, true);
    hold_special(w);
    const int onion = place(w, EnemyKind::Spud, 50); // tough enough to live through it
    hold_on(w, kEmergeSteps + 1);
    const int from = find(w, onion)->x;
    CHECK(let_go(w));
    steps(w, kSkewerWindup + kSkewerSteps + 2);
    const Enemy *e = find(w, onion);
    CHECK(e && e->x - from > px(60)); // carried along
    CHECK(w.player().skewered == onion);

    // The same with a wall close behind it: pinned there.
    World wall = special_hall(Weapon::Spear, true, true);
    steps(wall, 60, {kAxisMax, 0, 0, 0, 0}); // 84 px to the right: the wall is some 70 px on
    hold_special(wall);
    const int pinned = place(wall, EnemyKind::Spud, 34);
    hold_on(wall, kEmergeSteps + 1);
    CHECK(let_go(wall));
    CHECK(until(wall, EventType::Pin, kSkewerWindup + kSkewerSteps + 30));
    CHECK(find(wall, pinned) && find(wall, pinned)->state == EnemyState::Rooted);

    World heavy = special_hall(Weapon::Spear, true, true);
    hold_special(heavy);
    const int cask = place(heavy, EnemyKind::Cask, 40);
    hold_on(heavy, kEmergeSteps + 1);
    CHECK(let_go(heavy));
    steps(heavy, kSkewerWindup + kSkewerSteps);
    CHECK(heavy.player().skewered == 0);
    CHECK(find(heavy, cask)->health < spec(EnemyKind::Cask).health);
    CHECK(heavy.player().x < find(heavy, cask)->x);
}

TEST(specials_are_in_the_replay) {
    Setup setup = holding(Weapon::Hammer);
    setup.special = true;
    setup.second = true;
    setup.mastery = 330;
    const BotRun run = play_bot(6, 12, 60 * 60, setup);
    Replay read;
    CHECK(parse_replay(format_replay(run.replay), read).empty());
    CHECK(read.setup.special && read.setup.second && read.setup.mastery == 330);
    CHECK(run_replay(read).checksum() == read.expect);
    CHECK(run.world.setup().mastery > 330);
    // Recorded before the specials: none.
    Replay old;
    CHECK(parse_replay("setup 1 0 100 0 0 0 0 0 0 1 2 0 0 0 0 0 1 0 2 3 0 0 0 0 0 0 0\nrow #@#\n", old).empty());
    CHECK(!old.setup.special && !old.setup.second && old.setup.mastery == 0);
    CHECK(!parse_replay("setup 1 0 100 0 0 0 0 0 0 1 2 0 0 0 0 0 1 0 2 3 0 0 0 0 0 0 0 2\nrow #@#\n", old).empty());
}

// A learned special must not cost the bot more than a tenth (it does not play to them, as it does not to the variants),
// and none may simply win. Printed for the playtest.
TEST(no_special_costs_the_bot_much) {
    constexpr int kSeeds = 16;
    int with[kWeaponCount]{};
    for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
        int waves[3]{};
        int specials = 0;
        int seconds = 0;
        for (int known = 0; known < 3; ++known) { // without, with the first, with the second
            Setup setup = holding(static_cast<Weapon>(weapon));
            setup.special = known > 0;
            setup.second = known == 2;
            for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) {
                World w;
                CHECK(w.load_map(training_map(), seed, setup).empty());
                for (int i = 0; i < 60 * 60 * 5 && w.player().state != PlayerState::Dead; ++i) {
                    w.step(bf_test::bot_input(w, i, 12));
                    if (known) (known == 1 ? specials : seconds) += saw(w, EventType::Special);
                }
                waves[known] += w.wave();
            }
        }
        with[weapon] = waves[1];
        std::printf("  bot, rolling, %s: wave %d.%d without its special, %d.%d with it (%.1f specials a run)\n",
                    bf_test::weapon_name(weapon), waves[0] / kSeeds, waves[0] % kSeeds * 10 / kSeeds, waves[1] / kSeeds,
                    waves[1] % kSeeds * 10 / kSeeds, specials / static_cast<double>(kSeeds));
        std::printf("    and %d.%d with its second (%.1f a run)\n", waves[2] / kSeeds, waves[2] % kSeeds * 10 / kSeeds,
                    seconds / static_cast<double>(kSeeds));
        CHECK(specials > 0 && seconds > 0);
        CHECK(waves[2] * 10 >= waves[0] * 9);
        CHECK(waves[1] * 10 >= waves[0] * 9);
    }
    for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
        for (int other = 0; other < kWeaponCount; ++other) CHECK(with[weapon] * 3 >= with[other] * 2);
    }
}

// --- Critical hits -------------------------------------------------------------------------------------

TEST(some_blows_are_critical_and_land_half_as_hard_again) {
    World w;
    CHECK(w.load_map(hall()).empty()); // crits as in the game
    w.stop_waves();
    int crits = 0;
    int blows = 0;
    for (int round = 0; round < 200; ++round) {
        const int id = place(w, EnemyKind::Turnip, 24);
        steps(w, kEmergeSteps + 1);
        for (int i = 0; i < 400 && find(w, id); ++i) {
            w.step(press(i % 2 ? 0 : kAttack));
            int crit = -1;
            for (const Event &e : w.events()) {
                if (e.type == EventType::Crit) crit = e.value;
                if (e.type != EventType::Hit) continue;
                ++blows;
                if (crit < 0) continue;
                ++crits;
                CHECK(e.value == crit || e.value == 2 * crit); // the Crit comes with its Hit (doubled when stunned)
                CHECK(crit == swing_of(Weapon::Scythe, 0).damage * (100 + kCritDamage) / 100 ||
                      crit == swing_of(Weapon::Scythe, 2).damage * (100 + kCritDamage) / 100);
                crit = -1;
            }
        }
    }
    std::printf("  critical hits: %d of %d blows\n", crits, blows);
    CHECK(blows > 300);
    CHECK(crits * 100 >= blows * 5 && crits * 100 <= blows * 15); // about one in ten

    // A lid that stops the blow, or a stump, is never critical.
    World lid;
    CHECK(lid.load_map(hall()).empty());
    lid.stop_waves();
    place(lid, EnemyKind::Spud, 30);
    steps(lid, kEmergeSteps + 1);
    for (int i = 0; i < 600; ++i) {
        lid.step(press(i % 2 ? 0 : kAttack));
        if (saw(lid, EventType::Block)) CHECK(!saw(lid, EventType::Crit));
    }
}
