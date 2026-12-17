#include <algorithm>
#include <fstream>
#include <sstream>
#include <string>

#include "bot.h"
#include "check.h"
#include "farm.h"
#include "replay.h"
#include "winch.h"

using namespace bf;

namespace {

std::string read_file(const std::string &path) {
    std::ifstream file(path);
    std::stringstream text;
    text << file.rdbuf();
    return text.str();
}

// Tiles 1 to 5 of row 1: bare, ripe carrot, ripe cabbage, young carrot, bare and wet.
TileMap small_map() {
    TileMap map;
    CHECK(map.load("#######\n#sclpm#\n#@....#\n#######\n").empty());
    return map;
}

Farm small_farm() {
    Farm farm;
    farm.start(small_map());
    return farm;
}

const Plot &plot_at(const Farm &farm, int x) {
    return *std::find_if(farm.plots().begin(), farm.plots().end(), [x](const Plot &p) { return p.x == x; });
}

std::string room_map(int room) { return read_file(BF_MAP_DIR "/cellar_" + std::to_string(room) + ".txt"); }

struct Run {
    int rooms = 0; // cleared
    Setup left;
    int steps = 0;
};

// The bot goes down; it eats a carrot when it is hurt, and a pepper in the last room.
Run bot_run(std::uint64_t seed, Setup setup, int reaction) {
    Run run;
    run.left = setup;
    for (int room = 1; room <= kRoomCount; ++room) {
        run.left.room = room;
        World w;
        CHECK(w.load_map(room_map(room), seed * 10 + static_cast<std::uint64_t>(room), run.left).empty());
        int step = 0;
        while (!w.room_clear() && w.player().state != PlayerState::Dead && step < 60 * 180) {
            Input in = bf_test::bot_input(w, step, reaction);
            if (step % 480 < 24) in = {step % 960 < 24 ? 180 : -180, 180}; // gets past a post it walks against
            if (step % 2 == 0 && w.player().health <= kPlayerHealth - kCarrotHeal) in.buttons |= kEatCarrot;
            if (step % 2 == 0 && room == kRoomCount) in.buttons |= kEatPepper;
            w.step(in);
            ++step;
        }
        run.steps += step;
        if (w.room_clear()) {
            for (int i = 0; i < 600 && !w.pickups().empty(); ++i) w.step({});
            CHECK(w.pickups().empty()); // everything came to Ben
        }
        run.left = w.setup();
        if (!w.room_clear()) break;
        ++run.rooms;
    }
    return run;
}

} // namespace

// --- The field ---------------------------------------------------------------------

TEST(a_new_farm_takes_its_field_from_the_map) {
    const Farm farm = small_farm();
    CHECK_EQ(farm.plots().size(), 5u);
    CHECK(!plot_at(farm, 1).planted);
    CHECK(plot_at(farm, 2).ripe() && plot_at(farm, 2).crop == Crop::Carrot);
    CHECK(plot_at(farm, 3).ripe() && plot_at(farm, 3).crop == Crop::Cabbage);
    CHECK(plot_at(farm, 4).planted && !plot_at(farm, 4).ripe());
    CHECK(!plot_at(farm, 5).planted && plot_at(farm, 5).wet);
    CHECK_EQ(farm.day(), 1);
}

TEST(plant_water_harvest) {
    Farm farm = small_farm();
    const int seeds = farm.count(Item::CarrotSeed);
    CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::Plant);
    CHECK_EQ(farm.count(Item::CarrotSeed), seeds - 1);
    for (int day = 0; day < spec(Crop::Carrot).days; ++day) {
        CHECK(!plot_at(farm, 1).ripe());
        CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::Water);
        CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::None); // wet already
        farm.sleep();
    }
    CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::Harvest);
    CHECK_EQ(farm.count(Item::Carrot), 1);
    CHECK(!plot_at(farm, 1).planted);
}

TEST(dry_plants_wait) {
    Farm farm = small_farm();
    for (int day = 0; day < 5; ++day) farm.sleep();
    CHECK(plot_at(farm, 4).planted);
    CHECK_EQ(plot_at(farm, 4).grown, 1);
}

TEST(the_can_runs_dry_and_can_be_filled) {
    std::string field(static_cast<std::size_t>(kCan) + 2, 'p');
    TileMap map;
    CHECK(map.load(field + "\n@" + std::string(field.size() - 1, '.') + "\n").empty());
    Farm farm;
    farm.start(map);
    for (int x = 0; x < kCan; ++x) CHECK(farm.work(x, 0, Item::CarrotSeed) == Work::Water);
    CHECK_EQ(farm.water(), 0);
    CHECK(farm.work(kCan, 0, Item::CarrotSeed) == Work::None);
    CHECK(farm.thirsty(kCan, 0) && !farm.thirsty(0, 0));
    farm.fill_can();
    CHECK_EQ(farm.water(), kCan);
    CHECK(farm.work(kCan, 0, Item::CarrotSeed) == Work::Water);
}

TEST(the_cellar_opens_level_by_level) {
    Farm farm = small_farm();
    CHECK_EQ(farm.begin_run(2).depth, 0); // not open yet
    Setup left;
    left.room = kRoomCount;
    farm.end_run(left, true);
    CHECK_EQ(farm.depth(), 0);
    left.room = 2;
    farm.end_run(left, false);
    CHECK_EQ(farm.depth(), 0); // came back too early
    left.room = kRoomCount;
    for (int i = 0; i < kDepthCount + 1; ++i) {
        left.depth = farm.begin_run(i).depth;
        farm.end_run(left, false);
    }
    CHECK_EQ(farm.depth(), kDepthCount - 1);
    left.depth = 0;
    farm.end_run(left, false);
    CHECK_EQ(farm.depth(), kDepthCount - 1);
}

TEST(deeper_levels_are_harder_but_not_fuller) {
    const auto enemies = [](const Wave &w) { return w.turnips + w.casks + w.onions + w.puffballs + w.spuds; };
    int before = 1 << 30;
    for (int depth = 0; depth < kDepthCount; ++depth) {
        int most = 0;
        for (const auto &room : kRooms[static_cast<std::size_t>(depth)]) {
            for (const Wave &wave : room) most = std::max(most, enemies(wave));
        }
        CHECK(most <= 9);
        Setup setup;
        setup.depth = depth;
        setup.weapon = 2;
        setup.food = {3, 1};
        int score = 0;
        for (const int reaction : {18, 1000}) { // one that rolls, one that never does
            int rooms = 0, ore = 0, health = 0;
            constexpr int kRuns = 60;
            for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
                const Run run = bot_run(seed, setup, reaction);
                CHECK(run.rooms == kRoomCount || run.left.health == 0);
                rooms += run.rooms;
                ore += run.left.loot[0];
                health += run.left.health;
            }
            score += rooms * 100 + health;
            std::printf("  bot, level %d of the cellar, %s: rooms %.1f of %d, health %d, ore %.1f\n", depth + 1,
                        reaction < 1000 ? "rolling" : "never rolling", 1.0 * rooms / kRuns, kRoomCount, health / kRuns,
                        1.0 * ore / kRuns);
        }
        CHECK(score < before);
        before = score;
    }
}

TEST(no_seeds_no_planting) {
    Farm farm = small_farm();
    CHECK(farm.work(1, 1, Item::PepperSeed) == Work::None);
    CHECK(farm.work(1, 1, Item::Ore) == Work::None);
    CHECK(farm.work(0, 0, Item::CarrotSeed) == Work::None); // no soil
}

TEST(holding_the_button_stays_with_one_job) {
    Farm farm = small_farm();
    CHECK(farm.work(2, 1, Item::CarrotSeed) == Work::Harvest);
    CHECK(farm.work(2, 1, Item::CarrotSeed, Work::Harvest) == Work::None); // would plant again
    CHECK(farm.work(3, 1, Item::CarrotSeed, Work::Harvest) == Work::Harvest);
}

TEST(compost_saves_a_day) {
    Farm farm = small_farm();
    farm.add(Item::Compost, 1);
    CHECK(farm.work(4, 1, Item::Compost) == Work::Feed);
    CHECK(plot_at(farm, 4).ripe());
    CHECK_EQ(farm.count(Item::Compost), 0);
}

TEST(a_day_takes_twelve_minutes) {
    Farm farm = small_farm();
    int steps = 1;
    while (!farm.step()) ++steps;
    CHECK_EQ(steps, 12 * 60 * kStepsPerSecond);
    farm.sleep();
    CHECK_EQ(farm.minute(), kMorning);
    CHECK_EQ(farm.day(), 2);
}

// --- Money ---------------------------------------------------------------------------

TEST(trade_needs_money_and_goods) {
    Farm farm = small_farm();
    CHECK(!farm.buy(Item::CabbageSeed, 5)); // 40 coins
    CHECK_EQ(farm.money(), kStartMoney);
    CHECK(farm.buy(Item::CarrotSeed, 5));
    CHECK_EQ(farm.money(), kStartMoney - 15);
    CHECK(!farm.buy(Item::Ore, 1));  // not for sale
    CHECK(!farm.sell(Item::Carrot, 1)); // has none
    farm.add(Item::Carrot, 5);
    CHECK_EQ(farm.sell_offer(Item::Carrot), 5 - kCarry);
    CHECK(farm.sell(Item::Carrot, 2));
    CHECK_EQ(farm.money(), kStartMoney - 15 + 2 * spec(Item::Carrot).sell);
    CHECK_EQ(farm.sell_offer(Item::Carrot), kCarry); // the second time the rest
}

TEST(every_crop_earns_more_than_its_seed) {
    for (const CropSpec &crop : kCrops) CHECK(spec(crop.fruit).sell > spec(crop.seed).buy);
}

TEST(the_well_can_be_repaired_once_and_skill_saves_material) {
    Farm poor = small_farm();
    CHECK(!poor.repair_well(3));
    int before = 1 << 30;
    for (int stars = 3; stars >= 1; --stars) {
        Farm farm = small_farm();
        farm.add_money(200);
        CHECK(!farm.repair_well(stars)); // needs Marta's parts
        farm.set_flag("winch_parts", true);
        CHECK(!farm.can_descend());
        CHECK(farm.repair_well(stars));
        CHECK(farm.can_descend());
        CHECK(farm.money() < before);
        before = farm.money();
        CHECK(!farm.repair_well(3));
    }
}

TEST(the_scythe_gets_better_up_to_its_last_level) {
    Farm farm = small_farm();
    CHECK(!farm.upgrade_weapon());
    farm.add_money(10000);
    CHECK(!farm.upgrade_weapon()); // no ore
    farm.add(Item::Ore, 1000);
    for (int level = 1; level <= kMaxWeapon; ++level) {
        CHECK(farm.upgrade_weapon());
        CHECK_EQ(farm.weapon(), level);
    }
    CHECK(!farm.upgrade_weapon());
}

// --- The run ---------------------------------------------------------------------------

TEST(marta_lends_the_hammer_and_ben_takes_it_along) {
    Farm farm = small_farm();
    CHECK(farm.held() == Weapon::Scythe);
    CHECK(!farm.has(Weapon::Hammer));
    CHECK(!farm.hold(Weapon::Hammer));
    farm.set_flag("hammer", true);
    CHECK(farm.hold(Weapon::Hammer));
    CHECK(farm.begin_run().held == Weapon::Hammer);
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded.held() == Weapon::Hammer);
    CHECK(loaded.hold(Weapon::Scythe));
}

TEST(the_first_cleared_room_gives_a_skill_point_that_a_defeat_keeps) {
    for (const bool died : {false, true}) {
        Farm farm = small_farm();
        CHECK_EQ(farm.skill_points(), 0);
        CHECK(!farm.learn(Skill::Blade));
        Setup left = farm.begin_run();
        farm.end_run(left, died); // nothing cleared
        CHECK_EQ(farm.skill_points(), 0);
        farm.sleep();
        left = farm.begin_run();
        left.cleared = 1;
        left.room = 2;
        farm.end_run(left, died);
        CHECK_EQ(farm.skill_points(), 1);
        CHECK_EQ(*farm.value("skill_points"), 1);
        CHECK(!farm.learn(Skill::None));
        CHECK(farm.learn(Skill::Ward));
        CHECK(farm.skill() == Skill::Ward);
        CHECK_EQ(farm.skill_points(), 0);
        CHECK_EQ(*farm.value("skill"), 1);
        CHECK(!farm.learn(Skill::Wild)); // one point, one skill
        farm.sleep();
        CHECK(farm.begin_run().skill == Skill::Ward);
        farm.end_run({}, false);
        CHECK_EQ(farm.skill_points(), 0); // the point comes once

        Farm loaded;
        CHECK(loaded.load(farm.save(), small_map()).empty());
        CHECK(loaded.skill() == Skill::Ward);
        // Forgotten (Dr. Aas does it in the story): the point is free again.
        loaded.set_flag("skill_ward", false);
        CHECK_EQ(loaded.skill_points(), 1);
        CHECK(loaded.learn(Skill::Wild));
    }
}

TEST(a_cleared_room_is_counted_in_the_setup) {
    World w;
    Setup setup;
    setup.room = 1;
    CHECK(w.load_map(room_map(1), 3, setup).empty());
    CHECK_EQ(w.setup().cleared, 0);
    for (int step = 0; !w.room_clear() && w.player().state != PlayerState::Dead && step < 60 * 180; ++step) {
        w.step(bf_test::bot_input(w, step, 12));
    }
    CHECK(w.room_clear());
    CHECK_EQ(w.setup().cleared, 1);
}

TEST(a_run_takes_food_along_and_brings_loot_back) {
    Farm farm = small_farm();
    farm.add_money(kWellPrice);
    farm.set_flag("winch_parts", true);
    CHECK(farm.repair_well(1));
    farm.add(Item::Carrot, 5);
    farm.add(Item::Pepper, 1);
    Setup setup = farm.begin_run();
    CHECK_EQ(setup.food[0], kCarry);
    CHECK_EQ(setup.food[1], 1);
    CHECK_EQ(farm.count(Item::Carrot), 5 - kCarry);
    CHECK(!farm.can_descend()); // once a day
    setup.food = {1, 0};
    setup.loot = {5, 2};
    Farm dead = farm;
    farm.end_run(setup, false);
    CHECK_EQ(farm.count(Item::Carrot), 5 - kCarry + 1);
    CHECK_EQ(farm.count(Item::Ore), 5);
    CHECK_EQ(farm.count(Item::Compost), 2);
    CHECK_EQ(farm.minute(), kEvening);
    dead.end_run(setup, true); // half, rounded up
    CHECK_EQ(dead.count(Item::Ore), 3);
    CHECK_EQ(dead.count(Item::Compost), 1);
    farm.sleep();
    CHECK(farm.can_descend());
}

TEST(food_works_and_is_not_wasted) {
    Setup setup;
    setup.food = {2, 2};
    World w;
    const std::string map = "HHHHH\nH:@:H\nHHHHH\n";
    CHECK(w.load_map(map, 1, setup).empty());
    w.step({0, 0, 0, 0, kEatCarrot});
    CHECK_EQ(w.setup().food[0], 2); // full health
    setup.health = 50;
    CHECK(w.load_map(map, 1, setup).empty());
    w.step({0, 0, 0, 0, kEatCarrot});
    CHECK_EQ(w.player().health, 50 + kCarrotHeal);
    CHECK_EQ(w.setup().food[0], 1);
    for (int i = 0; i < 100; ++i) w.step({0, 0, 0, 0, i % 2 ? kEatPepper : 0});
    CHECK(w.setup().spiced);
    CHECK_EQ(w.setup().food[1], 1); // the second would do nothing
}

TEST(a_better_scythe_hits_harder) {
    int before = 0;
    for (int level = 0; level <= kMaxWeapon; ++level) {
        Setup setup;
        setup.weapon = level;
        World w;
        CHECK(w.load_map("HHHHHHHH\nH@:::::H\nHHHHHHHH\n", 1, setup).empty());
        w.spawn(EnemyKind::Cask, w.player().x + px(24), w.player().y);
        for (int i = 0; i < kEmergeSteps + 1; ++i) w.step({});
        const int health = w.enemies()[0].health;
        for (int i = 0; i < 12; ++i) w.step({0, 0, kAxisMax, 0, i == 0 ? kAttack : 0});
        const int damage = health - w.enemies()[0].health;
        CHECK(damage > before);
        before = damage;
    }
}

TEST(every_level_of_the_scythe_saves_hits) {
    // How many of the three swings of a combo it takes.
    const auto swings = [](EnemyKind kind, int level) {
        int health = spec(kind).health;
        for (int i = 0; i < kHeavy; ++i) {
            health -= spec(Weapon::Scythe).swings[static_cast<std::size_t>(i)].damage * (100 + kLevelDamage * level) / 100;
            if (health <= 0) return i + 1;
        }
        return 99;
    };
    CHECK(swings(EnemyKind::Onion, 1) < swings(EnemyKind::Onion, 0));
    CHECK(swings(EnemyKind::Turnip, 2) < swings(EnemyKind::Turnip, 1));
    CHECK(swings(EnemyKind::Cask, 3) < swings(EnemyKind::Cask, 2));
}

TEST(cellar_rooms_have_all_they_need) {
    for (int room = 1; room <= kRoomCount; ++room) {
        TileMap map;
        const std::string problem = map.load(room_map(room));
        if (!problem.empty()) std::printf("room %d: %s\n", room, problem.c_str());
        CHECK(problem.empty());
        CHECK(map.width() * kTileSize >= 480 && map.height() * kTileSize >= 270); // fills the screen
        int gates = 0, doors = 0, ropes = 0, chests = 0;
        for (int y = 0; y < map.height(); ++y) {
            for (int x = 0; x < map.width(); ++x) {
                const char tile = map.at(x, y);
                gates += tile == 'e';
                ropes += tile == 'U';
                doors += tile == 'd' && !map.solid(x, y + 1);
                chests += tile == 'k' && !map.solid(x, y + 1);
            }
        }
        CHECK(gates >= 3);
        CHECK_EQ(ropes, 1);
        CHECK_EQ(doors, room < kRoomCount ? 1 : 0);
        CHECK_EQ(chests, room == kRoomCount ? 1 : 0);
    }
}

TEST(upgrades_and_food_carry_the_bot_further) {
    // Health left at the end, over runs of a bot that never rolls; rooms not reached count against it.
    const auto judge = [](Setup setup, const char *name) {
        int rooms = 0, ore = 0, compost = 0, steps = 0, health = 0;
        constexpr int kRuns = 60;
        for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
            const Run run = bot_run(seed, setup, 1000);
            CHECK(run.rooms == kRoomCount || run.left.health == 0); // nobody gets stuck
            rooms += run.rooms;
            ore += run.left.loot[0];
            compost += run.left.loot[1];
            steps += run.steps;
            health += run.left.health;
        }
        std::printf("  bot, %s: rooms %.1f of %d, health %d, ore %.1f, compost %.1f, %d s\n", name, 1.0 * rooms / kRuns,
                    kRoomCount, health / kRuns, 1.0 * ore / kRuns, 1.0 * compost / kRuns, steps / kRuns / 60);
        return rooms * 1000 + health;
    };
    Setup bare;
    Setup fed;
    fed.food = {3, 1};
    Setup strong;
    strong.weapon = kMaxWeapon;
    Setup both = fed;
    both.weapon = kMaxWeapon;
    const int first = judge(bare, "bare");
    CHECK(judge(fed, "with food") > first);
    CHECK(judge(strong, "with scythe +3") > first);
    CHECK(judge(both, "with both") > first);
}

TEST(a_run_can_be_replayed) {
    Replay replay;
    replay.seed = 5;
    replay.map = room_map(1);
    replay.setup = {1, 2, 80, {2, 1}, false, {3, 1}};
    World w;
    CHECK(w.load_map(replay.map, replay.seed, replay.setup).empty());
    for (int i = 0; i < 900; ++i) {
        Input in = bf_test::bot_input(w, i, 18);
        if (i == 300) in.buttons |= kEatPepper;
        replay.inputs.push_back(in);
        w.step(in);
    }
    replay.expect = w.checksum();
    Replay read;
    CHECK(parse_replay(format_replay(replay), read).empty());
    CHECK(read.setup == replay.setup);
    CHECK_EQ(run_replay(read).checksum(), read.expect);
}

// --- Saving ------------------------------------------------------------------------------

TEST(a_save_brings_everything_back) {
    Farm farm = small_farm();
    farm.add_money(500);
    farm.add(Item::Ore, 50);
    farm.set_flag("winch_parts", true);
    farm.befriend(Person::Marta, 7);
    CHECK(farm.repair_well(2));
    CHECK(farm.upgrade_weapon());
    farm.work(1, 1, Item::CarrotSeed);
    farm.sleep();
    farm.work(4, 1, Item::CarrotSeed); // water
    Farm copy;
    CHECK(copy.load(farm.save(), small_map()).empty());
    CHECK(copy == farm);
}

TEST(bad_saves_are_rejected_and_change_nothing) {
    Farm farm = small_farm();
    const Farm before = farm;
    const std::string good = farm.save();
    const TileMap map = small_map();
    CHECK(!farm.load("", map).empty());
    CHECK(!farm.load("hello\n", map).empty());
    CHECK(!farm.load("bensfarm 999\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 1\nmoney -5\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 1\nmoney many\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 1\nitem spaceship 1\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 1\nplot 1 1 melon 1 0\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 2\nflag\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 2\nfriend nobody 1\nend\n", map).empty());
    for (std::size_t length = 0; length + 1 < good.size(); length += 7) {
        CHECK(!farm.load(good.substr(0, length), map).empty()); // cut off
    }
    CHECK(farm == before);
}

TEST(plots_follow_a_changed_map) {
    const Farm farm = small_farm();
    TileMap changed;
    CHECK(changed.load("#######\n#s.lpms\n#@....#\n#######\n").empty());
    Farm loaded;
    CHECK(loaded.load(farm.save(), changed).empty());
    CHECK_EQ(loaded.plots().size(), 5u); // one is gone, one is new
    CHECK(plot_at(loaded, 3).ripe());
    CHECK(!plot_at(loaded, 6).planted);
}

TEST(old_saves_can_still_be_read) {
    TileMap map;
    CHECK(map.load(read_file(BF_MAP_DIR "/farm.txt")).empty());
    for (int version = 1; version <= Farm::kSaveVersion; ++version) {
        Farm farm;
        const std::string path = BF_SAVE_DIR "/v" + std::to_string(version) + ".txt";
        const std::string problem = farm.load(read_file(path), map);
        if (!problem.empty()) std::printf("%s: %s\n", path.c_str(), problem.c_str());
        CHECK(problem.empty());
        CHECK_EQ(farm.day(), 7);
        CHECK_EQ(farm.money(), 123);
        CHECK_EQ(farm.count(Item::Ore), 4);
        CHECK(farm.flag("arrived") && farm.flag("well_done")); // the story does not start again
        CHECK_EQ(farm.friendship(Person::Marta), version < 2 ? 0 : 7);
        CHECK_EQ(farm.water(), version < 3 ? kCan : 5);
        CHECK_EQ(farm.depth(), version < 3 ? 0 : 1);
        CHECK(farm.held() == (version < 4 ? Weapon::Scythe : Weapon::Hammer)); // the scythe, before there was a choice
        CHECK_EQ(farm.weapon(), 1);
        // Level 2 is open in the later saves: those rooms were cleared before there were skill points.
        CHECK_EQ(farm.skill_points(), version < 3 ? 0 : 1);
        CHECK(farm.skill() == Skill::None);
        CHECK(std::any_of(farm.plots().begin(), farm.plots().end(), [](const Plot &p) { return p.planted; }));
    }
}

// --- The winch -----------------------------------------------------------------------------

TEST(the_winch_rewards_steering_and_always_ends) {
    int slowest = 0;
    for (std::uint64_t seed = 1; seed <= 20; ++seed) {
        Winch steady(seed);
        int steps = 0;
        int before = 0;
        for (; !steady.done() && steps < 100'000; ++steps) { // reacts to where it swings
            const int speed = steady.swing() - before;
            before = steady.swing();
            const int lean = steady.swing() + speed * 40;
            steady.step(lean > 4000 ? -kWinchSteer : lean < -4000 ? kWinchSteer : 0, true);
        }
        CHECK_EQ(steady.stars(), 3);
        CHECK(steps >= 30 * kStepsPerSecond && steps < 45 * kStepsPerSecond);

        Winch careless(seed);
        for (steps = 0; !careless.done() && steps < 100'000; ++steps) careless.step(0, true);
        CHECK(careless.done());
        CHECK_EQ(careless.stars(), 1);
        slowest = std::max(slowest, steps);
    }
    std::printf("  winch without steering: at most %d s\n", slowest / kStepsPerSecond);
    CHECK(slowest < 180 * kStepsPerSecond);
}
