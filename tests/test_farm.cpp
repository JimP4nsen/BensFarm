#include <algorithm>
#include <fstream>
#include <sstream>
#include <set>
#include <string>
#include <vector>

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

std::string map_named(const std::string &name) { return read_file(BF_MAP_DIR "/" + name + ".txt"); }
// The map of the room setup is in as the game loads it: its layout (shuffled by setup.layout), the door shaped.
std::string room_text(const Setup &setup) { return shape_room(map_named(room_map(setup)), setup); }
std::string room_text(int depth, int room, std::uint32_t layout = 0) {
    Setup setup;
    setup.depth = depth;
    setup.room = room;
    setup.layout = layout;
    return room_text(setup);
}
std::string room_text(int room) { return room_text(0, room); }

struct Run {
    int rooms = 0; // cleared
    Setup left;
    int steps = 0;
};

// The bot goes down through the rooms of one floor; it eats a carrot when it is hurt, and a pepper in the
// last room. Where roots wait, it baits them through the braziers.
Run bot_run(std::uint64_t seed, Setup setup, int reaction) {
    Run run;
    run.left = setup;
    const int rooms = floor_spec(setup.depth).rooms;
    for (int room = 1; room <= rooms; ++room) {
        run.left.room = room;
        World w;
        CHECK(w.load_map(room_text(run.left), seed * 10 + static_cast<std::uint64_t>(room), run.left).empty());
        int step = 0;
        while (!w.room_clear() && w.player().state != PlayerState::Dead && step < 60 * 180) {
            const bool roots = bf_test::root_owner(w) != nullptr;
            Input in = roots ? bf_test::root_input(w, step) : bf_test::bot_input(w, step, reaction);
            if (!roots && step % 480 < 24) in = {step % 960 < 24 ? 180 : -180, 180}; // gets past a post it walks against
            if (step % 2 == 0 && w.player().health <= kPlayerHealth - kCarrotHeal) in.buttons |= kEatCarrot;
            if (step % 2 == 0 && room == rooms) in.buttons |= kEatPepper;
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

TEST(reclaimed_meadow_keeps_resources_crops_and_partial_work_after_reload) {
    const std::string text = "#######\r\n#@?0\\.#\r\n#######\r\n";
    TileMap map;
    CHECK(map.load(text).empty());
    Farm farm;
    farm.start(map);
    CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::None);
    for (int i = 0; i < 3; ++i) CHECK(farm.work(2, 1, Item::CarrotSeed) == Work::Chop);
    CHECK_EQ(farm.count(Item::Wood), 3);
    CHECK(farm.work(2, 1, Item::CarrotSeed, Work::Chop) == Work::None);
    CHECK(farm.work(2, 1, Item::CarrotSeed) == Work::Till);
    CHECK(farm.work(2, 1, Item::CarrotSeed) == Work::Plant);
    CHECK(farm.work(2, 1, Item::CarrotSeed) == Work::Water);
    CHECK(farm.work(4, 1, Item::CarrotSeed) == Work::Till);
    CHECK(farm.work(3, 1, Item::CarrotSeed) == Work::BreakRock);
    farm.sleep();
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
    CHECK(loaded.work_at(4, 1, Item::CarrotSeed) == Work::Plant);
    CHECK(loaded.work(3, 1, Item::CarrotSeed) == Work::BreakRock);
    CHECK_EQ(loaded.count(Item::Stone), 2);
    TileMap shaped;
    CHECK(shaped.load(shape_farm(loaded, text)).empty());
    CHECK(shaped.soil(2, 1) && shaped.soil(4, 1) && !shaped.solid(3, 1));
}

TEST(buildings_use_clear_meadow_and_refund_their_cost_on_removal) {
    const std::string text = "########\n#@\\?\\\\.#\n########\n";
    TileMap map;
    CHECK(map.load(text).empty());
    Farm farm;
    farm.start(map);
    CHECK(!farm.build(2, 1, Build::Fence));
    farm.add(Item::Wood, 3);
    farm.add(Item::Stone, 1);
    CHECK(!farm.build(3, 1, Build::Fence));
    CHECK(farm.work(4, 1, Item::CarrotSeed) == Work::Till);
    CHECK(!farm.build(4, 1, Build::Path));
    CHECK(farm.build(2, 1, Build::Fence));
    CHECK(!farm.build(2, 1, Build::Gate));
    CHECK(farm.build(5, 1, Build::Path));
    CHECK_EQ(farm.count(Item::Stone), 0);
    CHECK(farm.build(2, 1, Build::Remove));
    CHECK(farm.build(2, 1, Build::Gate));
    CHECK_EQ(farm.count(Item::Wood), 1);
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
    CHECK(loaded.work_at(2, 1, Item::CarrotSeed) == Work::None);
    CHECK(map.load(shape_farm(loaded, text)).empty());
    CHECK_EQ(map.at(2, 1), '\'');
    CHECK(!map.solid(2, 1));
    CHECK_EQ(map.at(5, 1), ',');
    CHECK(loaded.build(5, 1, Build::Remove));
    CHECK_EQ(loaded.count(Item::Stone), 1);
}

TEST(fences_preserve_a_walkable_route_through_the_meadow) {
    TileMap map;
    CHECK(map.load("#######\n#..#..#\n#@.\\..#\n#..#..#\n#######\n").empty());
    CHECK(!map.fence_preserves_access(3, 2));
    CHECK(!map.fence_preserves_access(2, 2));
    CHECK(map.fence_preserves_access(2, 1));
    CHECK(map.change_meadow(3, 2, '\''));
    CHECK(!map.solid(3, 2));
}

TEST(the_coop_lays_eggs_in_the_morning_and_keeps_them_when_moved) {
    const std::string text = "#######\n#@\\\\\\.#\n#######\n";
    TileMap map;
    CHECK(map.load(text).empty());
    Farm farm;
    farm.start(map);
    farm.add(Item::Wood, 18);
    CHECK(farm.build(2, 1, Build::Coop));
    CHECK(!farm.build(3, 1, Build::Coop));
    CHECK_EQ(farm.count(Item::Wood), 9);
    CHECK_EQ(farm.collect_eggs(), 0);
    farm.sleep();
    CHECK_EQ(farm.coop_eggs(), 2);
    CHECK(farm.build(2, 1, Build::Remove));
    farm.sleep();
    CHECK_EQ(farm.coop_eggs(), 2);
    CHECK_EQ(farm.collect_eggs(), 0);
    CHECK(farm.build(3, 1, Build::Coop));
    for (int day = 0; day < 4; ++day) farm.sleep();
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
    CHECK_EQ(loaded.collect_eggs(), kEggBasket);
    CHECK_EQ(loaded.collect_eggs(), 0);
    CHECK(loaded.sell(Item::Egg, 2));
    CHECK_EQ(loaded.count(Item::Egg), kEggBasket - 2);
    CHECK_EQ(loaded.money(), kStartMoney + 12);
}

TEST(rain_waters_existing_and_new_crops_without_spending_the_can) {
    Farm farm = small_farm();
    for (int day = 1; day < 5; ++day) {
        CHECK(!farm.raining());
        farm.sleep();
    }
    CHECK(farm.raining());
    CHECK(!farm.thirsty(4, 1));
    CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::Plant);
    CHECK(!farm.thirsty(1, 1));
    CHECK_EQ(farm.water(), kCan);
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded == farm);
    loaded.sleep();
    CHECK(!loaded.raining());
    CHECK_EQ(plot_at(loaded, 1).grown, 1);
    CHECK(plot_at(loaded, 4).ripe());
}

TEST(apple_trees_age_and_replenish_fruit_after_reload) {
    const std::string text = "#####\n#@\\.#\n#####\n";
    TileMap map;
    CHECK(map.load(text).empty());
    Farm farm;
    farm.start(map);
    CHECK(farm.buy(Item::Sapling, 1));
    CHECK(farm.build(2, 1, Build::AppleTree));
    CHECK_EQ(farm.count(Item::Sapling), 0);
    CHECK_EQ(farm.apple_stage(2, 1), 0);
    for (int day = 0; day < 3; ++day) farm.sleep();
    CHECK_EQ(farm.apple_stage(2, 1), 1);
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
    loaded.sleep();
    CHECK_EQ(loaded.apple_stage(2, 1), 2);
    CHECK(loaded.work(2, 1, Item::CarrotSeed) == Work::PickApples);
    CHECK_EQ(loaded.count(Item::Apple), kAppleYield);
    CHECK(loaded.work(2, 1, Item::CarrotSeed) == Work::None);
    loaded.sleep();
    loaded.sleep();
    CHECK_EQ(loaded.apple_stage(2, 1), 2);
    CHECK(loaded.sell(Item::Apple, 1));
    CHECK_EQ(loaded.money(), 9);
    CHECK(loaded.build(2, 1, Build::Remove));
    CHECK_EQ(loaded.count(Item::Sapling), 1);
    CHECK(loaded.build(2, 1, Build::AppleTree));
    CHECK_EQ(loaded.apple_stage(2, 1), 0);
}

TEST(preserving_shed_processes_one_batch_overnight_and_keeps_it_in_the_save) {
    const std::string text = "#######\n#@\\\\\\.#\n#######\n";
    TileMap map;
    CHECK(map.load(text).empty());
    Farm farm;
    farm.start(map);
    farm.add(Item::Wood, 24);
    farm.add(Item::Apple, 2);
    farm.add(Item::Cabbage, 2);
    CHECK(!farm.start_preserves(Preserve::Jam));
    CHECK(farm.build(2, 1, Build::PreservingShed));
    CHECK(!farm.build(3, 1, Build::PreservingShed));
    CHECK_EQ(farm.count(Item::Wood), 12);
    CHECK(farm.start_preserves(Preserve::Jam));
    CHECK_EQ(farm.count(Item::Apple), 0);
    CHECK(!farm.start_preserves(Preserve::Pickles));
    CHECK(!farm.build(2, 1, Build::Remove));
    CHECK(!farm.collect_preserves());
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
    loaded.sleep();
    CHECK(loaded.preserves_ready());
    CHECK(loaded.collect_preserves() == Item::AppleJam);
    CHECK(!loaded.collect_preserves());
    CHECK(loaded.start_preserves(Preserve::Pickles));
    loaded.sleep();
    CHECK(loaded.collect_preserves() == Item::PickledCabbage);
    CHECK(loaded.sell(Item::AppleJam, 1));
    CHECK(loaded.sell(Item::PickledCabbage, 1));
    CHECK_EQ(loaded.money(), kStartMoney + 29 + 54);
    CHECK(loaded.build(2, 1, Build::Remove));
    CHECK_EQ(loaded.count(Item::Wood), 24);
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
    for (int day = 1; day < 5; ++day) {
        CHECK(!farm.raining());
        farm.sleep();
    }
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

TEST(work_tires_ben_until_he_collapses_and_sleep_makes_him_fresh) {
    TileMap map;
    CHECK(map.load("#############\n#@??????????#\n#############\n").empty()); // eleven trees
    Farm farm;
    farm.start(map);
    farm.add_money(100 - kStartMoney);
    CHECK_EQ(farm.stamina(), kStamina);
    int chops = 0;
    for (int x = 2; x <= 12; ++x) {
        while (farm.work(x, 1, Item::CarrotSeed, Work::Chop) == Work::Chop) ++chops;
    }
    CHECK_EQ(chops, kStamina / kWorkCost[static_cast<std::size_t>(Work::Chop)]);
    CHECK(farm.exhausted());
    CHECK(farm.work_at(10, 1, Item::CarrotSeed) == Work::None); // not even the next blow
    CHECK(farm.work_at(2, 1, Item::CarrotSeed) == Work::None);  // nor the cleared ground
    CHECK_EQ(farm.count(Item::Wood), chops / 3 * 3);

    // A save in the middle of the day keeps how tired he is.
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);

    CHECK_EQ(farm.collapse(), 20); // a fifth of his 100 coins
    CHECK_EQ(farm.money(), 80);
    CHECK_EQ(farm.day(), 2);
    CHECK_EQ(farm.minute(), kMorning);
    CHECK_EQ(farm.stamina(), kStamina);
    CHECK(farm.flag("today_collapsed")); // the story tells who carried him home
    CHECK(farm.work_at(10, 1, Item::CarrotSeed) == Work::Chop);
    farm.sleep();
    CHECK(!farm.flag("today_collapsed"));

    farm.add_money(1000);
    CHECK_EQ(farm.collapse(), kCollapseMost);
    farm.work(10, 1, Item::CarrotSeed);
    CHECK(farm.stamina() < kStamina);
    farm.sleep();
    CHECK_EQ(farm.stamina(), kStamina);
}

TEST(food_eaten_at_home_gives_stamina_back) {
    Farm farm = small_farm();
    farm.add(Item::Carrot, 2);
    CHECK(!farm.can_eat(Item::Carrot)); // rested: nothing to gain
    CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::Plant);
    CHECK(farm.work(4, 1, Item::CarrotSeed) == Work::Water);
    CHECK_EQ(farm.stamina(), kStamina - 2);
    CHECK(farm.eat(Item::Carrot));
    CHECK_EQ(farm.stamina(), kStamina); // never more than full
    CHECK_EQ(farm.count(Item::Carrot), 1);
    CHECK(!farm.eat(Item::Carrot));

    TileMap trees;
    CHECK(trees.load("########\n#@?????#\n########\n").empty());
    Farm tired;
    tired.start(trees);
    for (int x = 2; x <= 6; ++x) {
        while (tired.work(x, 1, Item::CarrotSeed, Work::Chop) == Work::Chop) {}
    }
    const int left = tired.stamina();
    tired.add(Item::AppleJam, 1);
    tired.add(Item::Pepper, 1);
    tired.add(Item::Ore, 1);
    CHECK(!tired.eat(Item::Pepper) && !tired.eat(Item::Ore)); // not food for the table
    CHECK(tired.eat(Item::AppleJam));
    CHECK_EQ(tired.stamina(), left + kFoodStamina[static_cast<std::size_t>(Item::AppleJam)]);
    CHECK_EQ(tired.count(Item::AppleJam), 0);
}

// Planting, watering and harvesting a can's worth of plots: the field alone never tires him out.
static_assert(kStamina - kCan * (kWorkCost[static_cast<std::size_t>(Work::Plant)] +
                                 kWorkCost[static_cast<std::size_t>(Work::Water)] +
                                 kWorkCost[static_cast<std::size_t>(Work::Harvest)]) > kTired);

TEST(the_cellar_opens_floor_by_floor) {
    Farm farm = small_farm();
    CHECK_EQ(farm.begin_run(2).depth, 0); // not open yet
    Setup left;
    left.room = floor_spec(0).rooms;
    left.cleared = left.room;
    farm.end_run(left, true);
    CHECK_EQ(farm.depth(), 0); // fell in the last room
    left.room = 2;
    farm.end_run(left, false);
    CHECK_EQ(farm.depth(), 0); // came back too early
    for (int floor = 0; floor <= kLastTeachingFloor; ++floor) {
        left = farm.begin_run(floor);
        CHECK_EQ(left.depth, floor);
        left.room = floor_spec(floor).rooms;
        farm.end_run(left, false);
        CHECK_EQ(farm.depth(), floor + 1);
    }
    left.depth = 0;
    left.room = floor_spec(0).rooms;
    farm.end_run(left, false);
    CHECK_EQ(farm.depth(), kLastTeachingFloor + 1); // an old floor opens nothing

    // Floor 4: home after its first room, then a defeat after its last.
    left = farm.begin_run(3);
    left.room = 1;
    left.cleared = 1;
    farm.end_run(left, false);
    CHECK_EQ(farm.depth(), 3);
    left = farm.begin_run(3);
    left.room = left.cleared = floor_spec(3).rooms;
    farm.end_run(left, true);
    CHECK_EQ(farm.depth(), kBossFloor); // she waits now, also on later days
    CHECK(!farm.flag("beat_rootmother"));
    CHECK_EQ(farm.begin_run(kFloorCount + 3).depth, kBossFloor);

    // Down to her, beaten, and beaten again.
    left = next_room(left);
    CHECK_EQ(left.depth, kBossFloor);
    CHECK_EQ(left.room, 1);
    farm.end_run(left, true);
    CHECK(!farm.flag("beat_rootmother"));
    left.cleared = 1;
    farm.end_run(left, false);
    CHECK(farm.flag("beat_rootmother"));
    CHECK_EQ(farm.depth(), kBossFloor);
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK_EQ(loaded.depth(), kBossFloor);
}

TEST(a_door_leads_to_the_next_room_and_from_floor_four_down_to_her) {
    Setup s;
    s.room = 1;
    CHECK_EQ(next_room(s).room, 2);
    CHECK_EQ(next_room(s).depth, 0);
    s.room = floor_spec(0).rooms;
    CHECK_EQ(next_room(s).room, 0);
    s.depth = kLastTeachingFloor;
    s.room = floor_spec(s.depth).rooms;
    CHECK_EQ(next_room(s).room, 0);
    s.depth = kBossFloor - 1;
    s.room = floor_spec(s.depth).rooms;
    s.cleared = s.room;
    const Setup boss = next_room(s);
    CHECK_EQ(boss.depth, kBossFloor);
    CHECK_EQ(boss.room, 1);
    CHECK(room_spec(boss.depth, boss.room)->boss);
    CHECK_EQ(next_room(boss).room, 0);
}

TEST(the_larder_chest_holds_food_for_the_way_down_to_her) {
    const int depth = kBossFloor - 1;
    const int room = floor_spec(depth).rooms;
    const Room &larder = *room_spec(depth, room);
    CHECK(larder.food[0] + larder.food[1] > 0);
    bool cleared = false;
    for (std::uint64_t seed = 1; seed <= 10 && !cleared; ++seed) {
        Setup setup;
        setup.depth = depth;
        setup.room = room;
        setup.weapon = kMaxWeapon;
        World w;
        CHECK(w.load_map(room_text(depth, room), seed, setup).empty());
        for (int step = 0; !w.room_clear() && w.player().state != PlayerState::Dead && step < 60 * 180; ++step) {
            w.step(bf_test::bot_input(w, step, 12));
        }
        if (!w.room_clear()) continue;
        cleared = true;
        const auto food = w.setup().food;
        for (int i = 0; i < 600 && !w.pickups().empty(); ++i) w.step({});
        CHECK(w.pickups().empty());
        CHECK_EQ(w.setup().food[0], food[0] + larder.food[0]);
        CHECK_EQ(w.setup().food[1], food[1] + larder.food[1]);
        CHECK(w.setup().loot[0] >= chest(Loot::Ore, depth));
    }
    CHECK(cleared);
}

TEST(deeper_floors_are_harder_but_not_fuller) {
    const auto enemies = [](const Wave &w) { return w.turnips + w.casks + w.onions + w.puffballs + w.spuds; };
    int before = 1 << 30;
    for (int depth = 0; depth <= kLastTeachingFloor; ++depth) {
        int most = 0;
        const Floor &floor = floor_spec(depth);
        for (int room = 0; room < floor.rooms; ++room) {
            for (int wave = 0; wave < floor.room[static_cast<std::size_t>(room)].waves; ++wave) {
                most = std::max(most, enemies(floor.room[static_cast<std::size_t>(room)].wave[static_cast<std::size_t>(wave)]));
            }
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
                CHECK(run.rooms == floor.rooms || run.left.health == 0);
                rooms += run.rooms;
                ore += run.left.loot[0];
                health += run.left.health;
            }
            score += rooms * 100 + health;
            std::printf("  bot, floor %d of the cellar, %s: rooms %.1f of %d, health %d, ore %.1f\n", depth + 1,
                        reaction < 1000 ? "rolling" : "never rolling", 1.0 * rooms / kRuns, floor.rooms, health / kRuns,
                        1.0 * ore / kRuns);
        }
        CHECK(score < before);
        before = score;
    }
}

TEST(floor_four_can_be_cleared_on_the_way_to_her) {
    const int depth = kBossFloor - 1;
    for (const int reaction : {18, 1000}) {
        int rooms = 0, health = 0;
        constexpr int kRuns = 20;
        for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
            Setup setup;
            setup.depth = depth;
            setup.weapon = 2;
            setup.food = {3, 1};
            const Run run = bot_run(seed, setup, reaction);
            CHECK(run.rooms == floor_spec(depth).rooms || run.left.health == 0); // nobody gets stuck
            rooms += run.rooms;
            health += run.left.health;
        }
        std::printf("  bot, floor %d of the cellar, %s: rooms %.1f of %d, health %d\n", depth + 1,
                    reaction < 1000 ? "rolling" : "never rolling", 1.0 * rooms / kRuns, floor_spec(depth).rooms, health / kRuns);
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

TEST(a_crop_left_ripe_overnight_is_missed_until_it_is_picked) {
    Farm farm = small_farm();
    CHECK(!farm.missed_crop()); // ripe this morning is not missed
    farm.sleep();
    CHECK(farm.missed_crop() && farm.missed_crop()->first == 2);
    CHECK(farm.value("missed") == 2); // the carrot and the cabbage
    farm.sleep();
    CHECK(plot_at(farm, 2).grown == spec(Crop::Carrot).days + 1); // no further
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded == farm);
    farm.work(2, 1, Item::CarrotSeed);
    farm.work(3, 1, Item::CarrotSeed);
    CHECK(!farm.missed_crop());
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

TEST(marta_forges_a_sword_and_a_spear_once_she_has_lent_the_hammer) {
    Farm farm = small_farm();
    farm.add(Item::Ore, 30);
    farm.add_money(200);
    CHECK(!farm.forge_price(Weapon::Sword)); // she does not know yet that he fights
    CHECK(!farm.forge(Weapon::Sword));
    farm.set_flag("hammer", true);
    CHECK(!farm.forge_price(Weapon::Scythe) && !farm.forge_price(Weapon::Hammer)); // his own, and hers
    const Upgrade price = *farm.forge_price(Weapon::Sword);
    const int ore = farm.count(Item::Ore);
    const int money = farm.money();
    CHECK(farm.forge(Weapon::Sword));
    CHECK(farm.has(Weapon::Sword) && !farm.has(Weapon::Spear));
    CHECK_EQ(farm.count(Item::Ore), ore - price.ore);
    CHECK_EQ(farm.money(), money - price.money);
    CHECK(!farm.forge_price(Weapon::Sword) && !farm.forge(Weapon::Sword)); // one is enough
    CHECK(farm.forge(Weapon::Spear));
    CHECK(farm.hold(Weapon::Spear));
    CHECK(farm.begin_run().held == Weapon::Spear);
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded.held() == Weapon::Spear && loaded.has(Weapon::Sword));

    Farm poor = small_farm();
    poor.set_flag("hammer", true);
    CHECK(!poor.forge(Weapon::Spear)); // no ore
    CHECK(!poor.has(Weapon::Spear));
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

TEST(experience_comes_home_also_after_a_defeat_and_every_level_gives_a_point) {
    Farm farm = small_farm();
    CHECK_EQ(farm.level(), 0);
    CHECK(farm.level_progress() == std::pair(0, kLevels[0]));
    Setup left = farm.begin_run();
    left.xp = kLevels[0] - 1;
    farm.end_run(left, true);
    CHECK_EQ(farm.xp(), kLevels[0] - 1);
    CHECK_EQ(farm.level(), 0);
    farm.sleep();
    left = farm.begin_run();
    CHECK_EQ(left.xp, 0); // a run counts its own
    left.xp = 1;
    farm.end_run(left, false);
    CHECK_EQ(farm.level(), 1);
    CHECK_EQ(*farm.value("level"), 1);
    CHECK(farm.level_progress() == std::pair(0, kLevels[1] - kLevels[0]));
    CHECK_EQ(farm.skill_points(), 1); // the level's; the first cleared room's comes on its own

    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK_EQ(loaded.xp(), farm.xp());
}

// The bot on the first floor with each weapon: its special should take a few runs to learn, with any weapon.
TEST(a_special_takes_a_few_runs_on_the_first_floor_with_any_weapon) {
    constexpr int kSeeds = 6;
    for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
        int mastery = 0;
        for (std::uint64_t seed = 1; seed <= kSeeds; ++seed) {
            Setup setup;
            setup.room = 1;
            setup.held = static_cast<Weapon>(weapon);
            setup.food = {3, 1};
            mastery += bot_run(seed, setup, 12).left.mastery;
        }
        const double runs = kSpecialMastery * kSeeds / static_cast<double>(mastery);
        std::printf("  bot, floor 1 with the %s: mastery %d a run, its special after %.1f runs\n", bf_test::weapon_name(weapon),
                    mastery / kSeeds, runs);
        CHECK(runs >= 2.0 && runs <= 5.0);
    }
}

TEST(the_bag_chooses_between_two_specials_once_both_are_learned) {
    Farm farm = small_farm();
    Setup left = farm.begin_run();
    left.mastery = kSecondMastery - 1;
    farm.end_run(left, false);
    CHECK(farm.knows_special(Weapon::Scythe) && !farm.knows_second(Weapon::Scythe));
    CHECK(!farm.choose_special(Weapon::Scythe, true) && !farm.begin_run().second);
    left.mastery = 1;
    farm.end_run(left, false);
    CHECK(farm.knows_second(Weapon::Scythe) && !farm.uses_second(Weapon::Scythe)); // the first stays until he chooses
    CHECK(farm.choose_special(Weapon::Scythe, true));
    CHECK(farm.begin_run().second);
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded.uses_second(Weapon::Scythe) && !loaded.uses_second(Weapon::Hammer));
    CHECK(farm.choose_special(Weapon::Scythe, false) && !farm.begin_run().second);
}

TEST(blows_of_a_weapon_teach_its_special_also_after_a_defeat) {
    Farm farm = small_farm();
    Setup left = farm.begin_run();
    CHECK(!left.special && left.mastery == 0);
    left.mastery = kSpecialMastery - 1;
    farm.end_run(left, true); // counted after a defeat too
    CHECK_EQ(farm.mastery(Weapon::Scythe), kSpecialMastery - 1);
    CHECK(!farm.knows_special(Weapon::Scythe));
    farm.sleep();
    left = farm.begin_run();
    CHECK_EQ(left.mastery, 0); // a run counts its own
    left.mastery = 1;
    farm.end_run(left, false);
    CHECK(farm.knows_special(Weapon::Scythe));
    farm.sleep();
    CHECK(farm.begin_run().special);
    // Each weapon counts its own: the hammer starts at the bottom.
    farm.set_flag("hammer", true);
    CHECK(farm.hold(Weapon::Hammer));
    farm.sleep();
    left = farm.begin_run();
    CHECK(!left.special);
    left.mastery = 5;
    farm.end_run(left, false);
    CHECK_EQ(farm.mastery(Weapon::Hammer), 5);
    CHECK_EQ(farm.mastery(Weapon::Scythe), kSpecialMastery);
    // Dr. Aas makes him forget skills, not what his hands have learned.
    farm.forget_skills();
    CHECK(farm.knows_special(Weapon::Scythe));

    farm.sleep(); // saved in the morning
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded == farm);
}

TEST(points_buy_skills_for_both_buttons_and_the_bag_chooses_which_is_on_them) {
    Farm farm = small_farm();
    farm.set_flag("skill_point", true);
    Setup left = farm.begin_run();
    left.xp = kLevels[2]; // three levels: four points in all
    farm.end_run(left, false);
    CHECK_EQ(farm.skill_points(), 4);
    // The tree: a branch's first move needs its rope skill, its second move the first.
    CHECK(!farm.unlocked(Active::Spores) && !farm.learn(Active::Spores));
    CHECK(farm.learn(Skill::Wild));
    CHECK(farm.unlocked(Active::Spores) && !farm.unlocked(Active::Seedling) && !farm.unlocked(Active::Counter));
    CHECK(farm.needs(Active::Seedling).active == Active::Spores && farm.needs(Active::Bash).skill == Skill::Ward);
    CHECK(farm.learn(Active::Spores));
    CHECK(!farm.learn(Active::Spores)); // known
    CHECK(farm.unlocked(Active::Seedling));
    CHECK(farm.active() == Active::Spores && farm.skill() == Skill::Wild);
    CHECK(farm.learn(Skill::Blade));
    CHECK(farm.learn(Active::Counter));
    CHECK(farm.active() == Active::Spores && farm.slots()[1] == Active::Counter); // onto the first free button
    CHECK(farm.use(Active::Counter));
    CHECK(farm.active() == Active::Counter && farm.slots()[1] == Active::Spores); // they swap
    CHECK(farm.use(Active::Spores));
    CHECK(farm.active() == Active::Spores);
    CHECK(!farm.use(Active::Bash)); // not learned
    CHECK(!farm.use(Skill::Ward));
    CHECK_EQ(farm.skill_points(), 0);
    farm.sleep();
    const Setup run = farm.begin_run();
    CHECK(run.skill == Skill::Blade && run.slots[0] == Active::Spores);
    farm.end_run(run, false);

    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded.active() == Active::Spores && loaded.knows(Active::Counter));
    // Forgotten, the one on the button goes; the others stay where they are.
    loaded.set_flag("skill_spores", false);
    CHECK(loaded.active() == Active::None && loaded.slots()[1] == Active::Counter);
    CHECK_EQ(loaded.skill_points(), 1);
}

TEST(three_buttons_hold_any_moves_and_a_second_point_makes_a_skill_rank_two) {
    Farm farm = small_farm();
    farm.set_flag("skill_point", true);
    Setup left = farm.begin_run();
    left.xp = kLevels[7]; // nine points in all
    farm.end_run(left, false);
    CHECK_EQ(farm.skill_points(), 9);
    for (const Skill s : {Skill::Blade, Skill::Ward, Skill::Wild}) CHECK(farm.learn(s)); // the roots of the tree
    CHECK(farm.skill() == Skill::Wild);
    for (const Active a : {Active::Counter, Active::Bash, Active::Spores, Active::Bleed}) CHECK(farm.learn(a));
    // The first three fill R2, L1, L2; the fourth waits in the bag.
    CHECK(farm.slots() == (std::array<Active, kSlots>{Active::Counter, Active::Bash, Active::Spores}));
    CHECK(farm.put(Active::Bleed, 2));
    CHECK(farm.slots() == (std::array<Active, kSlots>{Active::Counter, Active::Bash, Active::Bleed}));
    CHECK(farm.put(Active::Counter, 1)); // R2 and L1 swap
    CHECK(farm.slots() == (std::array<Active, kSlots>{Active::Bash, Active::Counter, Active::Bleed}));
    CHECK(farm.put(Active::Spores, 0)); // from the bag: Bash is put away
    CHECK(farm.slots() == (std::array<Active, kSlots>{Active::Spores, Active::Counter, Active::Bleed}));
    CHECK(!farm.put(Active::Thorns, 0)); // not learned
    CHECK(!farm.put(Active::Bleed, 3));

    // Rank 2: a point the first time, then the variants swap for free. Only what he knows.
    CHECK_EQ(farm.skill_points(), 2);
    CHECK(!farm.choose(Active::Seedling, Variant::A));
    CHECK(farm.choose(Active::Bash, Variant::B));
    CHECK(farm.variant(Active::Bash) == Variant::B);
    CHECK_EQ(farm.skill_points(), 1);
    CHECK(farm.choose(Active::Bash, Variant::A));
    CHECK(farm.variant(Active::Bash) == Variant::A);
    CHECK_EQ(farm.skill_points(), 1);
    CHECK(farm.choose(Skill::Wild, Variant::B));
    CHECK_EQ(farm.skill_points(), 0);
    CHECK(!farm.choose(Active::Spores, Variant::A)); // no point left
    CHECK(farm.variant(Active::Spores) == Variant::None);

    farm.sleep();
    const Setup run = farm.begin_run();
    CHECK(run.slots == farm.slots());
    CHECK(run.skill == Skill::Wild && run.skill_variant == Variant::B);
    CHECK(run.variant(Active::Bash) == Variant::A && run.variant(Active::Bleed) == Variant::None);
    farm.end_run(run, false);

    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded.slots() == farm.slots() && loaded.variant(Skill::Wild) == Variant::B);
    // Dr. Aas: forgotten, the rank goes with it, and both points are free again.
    loaded.set_flag("skill_bash", false);
    CHECK(loaded.variant(Active::Bash) == Variant::None);
    CHECK_EQ(loaded.skill_points(), 2);
}

TEST(a_cleared_room_is_counted_in_the_setup) {
    World w;
    Setup setup;
    setup.room = 1;
    CHECK(w.load_map(room_text(1), 3, setup).empty());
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

TEST(health_potions_are_brewed_packed_and_used) {
    Farm farm = small_farm();
    farm.add(Item::Carrot, 2);
    CHECK(!farm.brew_health_potion());
    CHECK_EQ(farm.count(Item::Carrot), 2);
    farm.add(Item::Apple, 2);
    CHECK(farm.brew_health_potion());
    CHECK(farm.brew_health_potion());
    CHECK_EQ(farm.count(Item::Carrot), 0);
    CHECK_EQ(farm.count(Item::Apple), 0);

    constexpr auto potion = static_cast<std::size_t>(Food::HealthPotion);
    const Setup packed = farm.begin_run();
    CHECK_EQ(packed.food[potion], 1);
    CHECK_EQ(farm.count(Item::HealthPotion), 1);
    CHECK_EQ(next_room(packed).food[potion], 1);
    Farm defeated = farm;
    defeated.end_run(packed, true);
    CHECK_EQ(defeated.count(Item::HealthPotion), 2);

    const std::string map = "HHHHH\nH:@:H\nHHHHH\n";
    const Input drink{0, 0, 0, 0, kDrinkPotion};
    World world;
    CHECK(world.load_map(map, 1, packed).empty());
    world.step(drink);
    CHECK_EQ(world.setup().food[potion], 1);

    for (const int health : {20, 75}) {
        Setup wounded = packed;
        wounded.health = health;
        CHECK(world.load_map(map, 1, wounded).empty());
        world.step(drink);
        CHECK_EQ(world.player().health, std::min(kPlayerHealth, health + kPotionHeal));
        CHECK_EQ(world.setup().food[potion], 0);
    }
    farm.end_run(world.setup(), false);
    CHECK_EQ(farm.count(Item::HealthPotion), 1);
}

TEST(cellar_crates_break_once_and_drop_at_most_one_potion_per_run) {
    constexpr auto potion = static_cast<std::size_t>(Food::HealthPotion);
    const std::string map = "HHHHHHH\nH:@%::H\nH::::eH\nHHHHHHH\n";
    Setup setup;
    setup.room = 1;
    const auto swing = [](World &w) {
        int breaks = 0;
        for (int step = 0; step < 45; ++step) {
            w.step({0, 0, kAxisMax, 0, step == 0 ? kAttack : 0});
            for (const Event &e : w.events()) breaks += e.type == EventType::CrateBreak;
        }
        return breaks;
    };
    bool empty = false;
    bool materials = false;
    bool found_potion = false;
    for (std::uint64_t seed = 1; seed <= 100 && !(empty && materials && found_potion); ++seed) {
        World world;
        CHECK(world.load_map(map, seed, setup).empty());
        CHECK_EQ(world.map().at(3, 1), '%');
        CHECK_EQ(swing(world), 1);
        CHECK_EQ(world.map().at(3, 1), ':');
        CHECK_EQ(swing(world), 0);
        const Setup left = world.setup();
        const int loot = left.loot[0] + left.loot[1];
        empty |= loot == 0 && left.food[potion] == 0;
        materials |= loot > 0;
        if (left.food[potion] == 0) continue;
        found_potion = true;
        CHECK(left.crate_potion);
        Setup next = next_room(left);
        next.food[potion] = 0; // the first potion has been drunk
        CHECK(world.load_map(map, seed, next).empty());
        CHECK_EQ(swing(world), 1);
        CHECK_EQ(world.setup().food[potion], 0);
        CHECK_EQ(world.setup().loot[0], left.loot[0] + 1);
    }
    CHECK(empty && materials && found_potion);
}

TEST(dungeon_stores_block_the_way_until_broken_and_only_drop_compost) {
    Setup setup;
    setup.room = 1;
    for (char tile : {';', '_'}) {
        std::string map = "HHHHHHHHH\nH:@::::eH\nHHHHHHHHH\n";
        map[map.find('@') + 1] = tile;
        bool compost = false, empty = false;
        for (std::uint64_t seed = 1; seed <= 100 && !(compost && empty); ++seed) {
            World world;
            CHECK(world.load_map(map, seed, setup).empty());
            CHECK(world.map().solid(3, 1));
            for (int step = 0; step < 15; ++step) world.step({kAxisMax, 0});
            CHECK(world.player().x < px(3 * kTileSize));
            int breaks = 0;
            for (int step = 0; step < 60; ++step) {
                world.step({kAxisMax, 0, kAxisMax, 0, step == 0 || step == 30 ? kAttack : 0});
                for (const Event &e : world.events()) breaks += e.type == EventType::CrateBreak;
            }
            CHECK_EQ(breaks, 1);
            CHECK_EQ(world.map().at(3, 1), ':');
            CHECK(world.player().x > px(4 * kTileSize));
            const Setup left = world.setup();
            CHECK(!left.crate_potion && left.food == setup.food && left.loot[0] == 0);
            compost |= left.loot[1] == 1;
            empty |= left.loot[1] == 0;
        }
        CHECK(compost && empty);
    }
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

TEST(every_late_level_saves_some_weapon_a_hit_on_the_strongest_floors) {
    const auto hits = [](EnemyKind kind, Weapon weapon, int level) {
        const WeaponSpec &w = spec(weapon);
        int health = spec(kind).health * (100 + 2 * kDepthHealth) / 100;
        int count = 0;
        for (; health > 0; ++count) {
            health -= w.swings[static_cast<std::size_t>(count % w.combo)].damage * (100 + level_damage(level)) / 100;
        }
        return count;
    };
    for (int level = kFirstLevels + 1; level <= kMaxWeapon; ++level) {
        int saved = 0;
        for (const EnemyKind kind : {EnemyKind::Turnip, EnemyKind::Cask, EnemyKind::Onion, EnemyKind::Puffball, EnemyKind::Spud, EnemyKind::Snail}) {
            for (int weapon = 0; weapon < kWeaponCount; ++weapon) {
                saved += hits(kind, static_cast<Weapon>(weapon), level) < hits(kind, static_cast<Weapon>(weapon), level - 1);
            }
        }
        CHECK(saved > 0);
        CHECK(level_damage(level) > level_damage(level - 1));
    }
}

TEST(marta_cuts_the_ember_rune_once_the_weapons_are_good_enough) {
    Farm farm = small_farm();
    farm.add_money(10000);
    farm.add(Item::Ore, 1000);
    CHECK(!farm.rune_price() && !farm.carve_rune());
    for (int level = 0; level < kRuneLevel; ++level) CHECK(farm.upgrade_weapon());
    const int money = farm.money();
    CHECK(farm.carve_rune());
    CHECK_EQ(farm.money(), money - kRunePrice.money);
    CHECK(farm.has_ember() && !farm.rune_price() && !farm.carve_rune()); // once is enough
    Farm loaded;
    CHECK(loaded.load(farm.save(), small_map()).empty());
    CHECK(loaded.has_ember() && loaded.begin_run().ember);
}

TEST(the_ember_rune_never_costs_the_bot_anything) {
    for (const int depth : {2, 3}) {
        int score[2]{};
        for (const bool ember : {false, true}) {
            int rooms = 0;
            int health = 0;
            constexpr int kRuns = 30;
            for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
                Setup setup;
                setup.depth = depth;
                setup.weapon = kRuneLevel;
                setup.food = {3, 1};
                setup.ember = ember;
                const Run run = bot_run(seed, setup, 18);
                CHECK(run.rooms == floor_spec(depth).rooms || run.left.health == 0);
                rooms += run.rooms;
                health += run.left.health;
            }
            score[ember] = rooms * 100 + health;
            std::printf("  bot, floor %d with +3%s: rooms %.1f of %d, health %d\n", depth + 1, ember ? " and the ember rune" : "",
                        1.0 * rooms / kRuns, floor_spec(depth).rooms, health / kRuns);
        }
        CHECK(score[1] * 10 >= score[0] * 9);
    }
}

TEST(cellar_rooms_have_all_they_need) {
    // In the fixed order (layout 0) and shuffled.
    for (std::uint32_t layout = 0; layout <= 40; ++layout) {
        for (int depth = 0; depth < kFloorCount; ++depth) {
            for (int room = 1; room <= floor_spec(depth).rooms; ++room) {
                const Room &spec = *room_spec(depth, room);
                TileMap map;
                const std::string problem = map.load(room_text(depth, room, layout));
                if (!problem.empty()) std::printf("%s: %s\n", spec.map, problem.c_str());
                CHECK(problem.empty());
                CHECK(map.width() * kTileSize >= 480 && map.height() * kTileSize >= 270); // fills the screen
                int gates = 0, doors = 0, ropes = 0, chests = 0, snags = 0, braided = 0, basket = 0;
                for (int y = 0; y < map.height(); ++y) {
                    for (int x = 0; x < map.width(); ++x) {
                        const char tile = map.at(x, y);
                        gates += tile == 'e';
                        ropes += tile == 'U';
                        doors += tile == 'd' && !map.solid(x, y + 1);
                        chests += tile == 'k' && !map.solid(x, y + 1);
                        snags += tile == '^';
                        braided += tile == '=';
                        basket += tile == '&';
                    }
                }
                Setup here;
                here.depth = depth;
                here.room = room;
                const bool last = room == floor_spec(depth).rooms;
                CHECK(spec.waves == 0 ? gates == 0 : gates >= 3);
                CHECK_EQ(ropes, 1);
                CHECK_EQ(doors, next_room(here).room > 0 ? 1 : 0);
                CHECK_EQ(chests, last && !spec.boss ? 1 : 0);
                CHECK_EQ(spec.roots, 0);   // roots that lash are the Rootmother's alone
                CHECK_EQ(snags + braided, 0);
                CHECK(spec.waves > 0 || spec.boss); // something waits in every room
                CHECK_EQ(basket > 0, spec.boss);
                CHECK(spec.food[0] + spec.food[1] == 0 || chests == 1);
            }
        }
    }
}

TEST(every_layout_has_room_to_come_up_to_reach_and_to_hitch) {
    std::vector<std::string> layouts(kLayouts.begin(), kLayouts.end());
    layouts.emplace_back("larder");
    for (const auto &floor : kMillFloors) {
        for (int i = 0; i < floor.rooms; ++i) {
            if (!floor.room[i].boss) layouts.emplace_back(floor.room[i].map);
        }
    }
    for (const auto &name : layouts) {
        TileMap map;
        const std::string problem = map.load(map_named(name));
        if (!problem.empty()) std::printf("%s: %s\n", name.c_str(), problem.c_str());
        CHECK(problem.empty());
        CHECK(map.width() * kTileSize >= 480 && map.height() * kTileSize >= 270);
        // Where Ben can walk from the rope.
        std::vector<char> reached(static_cast<std::size_t>(map.width() * map.height()), 0);
        const auto at = [&](int x, int y) -> char & { return reached[static_cast<std::size_t>(y * map.width() + x)]; };
        std::vector<std::pair<int, int>> todo{{map.spawn_x(), map.spawn_y()}};
        at(map.spawn_x(), map.spawn_y()) = 1;
        while (!todo.empty()) {
            const auto [x, y] = todo.back();
            todo.pop_back();
            for (const auto [dx, dy] : {std::pair{1, 0}, {-1, 0}, {0, 1}, {0, -1}}) {
                const int nx = x + dx, ny = y + dy;
                if (map.solid(nx, ny) || at(nx, ny)) continue;
                at(nx, ny) = 1;
                todo.emplace_back(nx, ny);
            }
        }
        const auto open_around = [&](int x, int y) {
            int open = 0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) open += (dx || dy) && !map.solid(x + dx, y + dy);
            }
            return open;
        };
        int gates = 0, doors = 0, ropes = 0, posts = 0, others = 0, stores = 0;
        for (int y = 0; y < map.height(); ++y) {
            for (int x = 0; x < map.width(); ++x) {
                const char tile = map.at(x, y);
                if (!map.solid(x, y)) CHECK(at(x, y)); // even before smashing any stores
                if (std::string_view(";!+J_XRuD").find(tile) != std::string_view::npos) {
                    stores += TileMap::dungeon_supply(tile);
                    CHECK(map.solid(x, y));
                    CHECK_EQ(open_around(x, y), 8); // no inner corners
                    for (int dy = -2; dy <= 2; ++dy) {
                        for (int dx = -2; dx <= 2; ++dx) {
                            const char neighbor = map.at(x + dx, y + dy);
                            CHECK(std::string_view("@UedkP|").find(neighbor) == std::string_view::npos);
                            if (neighbor == '"') CHECK(dx * dx + dy * dy >= 8); // leave beam landings free
                        }
                    }
                }
                if (tile == 'e') {
                    ++gates;
                    CHECK(at(x, y));
                    CHECK(open_around(x, y) >= 5); // room to come up
                    const int dx = x - map.spawn_x(), dy = y - map.spawn_y();
                    CHECK(dx * dx + dy * dy >= 6 * 6); // not on top of Ben
                }
                if (tile == 'U') {
                    ++ropes;
                    CHECK(at(x, y));
                }
                if (tile == 'd') {
                    ++doors;
                    CHECK(at(x, y + 1)); // the door can be reached; shape_room may make it the chest
                }
                if (tile == 'P') {
                    ++posts;
                    CHECK(open_around(x, y) == 8); // free all round: the rope pulls Ben to it from any side
                }
                others += (tile == 'k' && name != "larder") || tile == '^' || tile == '=' || tile == '&' || tile == '*';
            }
        }
        CHECK(gates >= 3);
        CHECK_EQ(ropes, 1);
        CHECK_EQ(doors, 1);
        CHECK(posts >= 2);
        CHECK(stores > 0);
        CHECK_EQ(others, 0); // no chest, roots, braziers or her: those belong to rooms of their own
    }
}

TEST(shuffled_rooms_keep_what_waits_in_them_and_change_by_day) {
    std::set<std::string> used;
    int changed = 0;
    for (std::uint32_t layout = 1; layout <= 60; ++layout) {
        for (int depth = 0; depth < kFloorCount; ++depth) {
            std::set<std::string> on_floor;
            for (int room = 1; room <= floor_spec(depth).rooms; ++room) {
                Setup setup;
                setup.depth = depth;
                setup.room = room;
                setup.layout = layout;
                const std::string name = room_map(setup);
                const Room &spec = *room_spec(depth, room);
                CHECK(name == room_map(setup)); // the same day, the same rooms
                if (!shuffles(spec)) {
                    CHECK(name == spec.map); // roots, the larder and her keep their rooms
                    continue;
                }
                CHECK(std::find(kLayouts.begin(), kLayouts.end(), name) != kLayouts.end());
                CHECK(on_floor.insert(name).second); // no layout twice on one floor
                used.insert(name);
                changed += name != spec.map;
            }
        }
    }
    CHECK_EQ(used.size(), kLayouts.size()); // every layout comes up
    CHECK(changed > 60);
    Setup fixed;
    fixed.room = 1;
    CHECK(room_map(fixed) == room_spec(0, 1)->map);
    fixed.room = 0;
    CHECK(room_map(fixed).empty()); // not in the cellar
}

TEST(a_floor_is_in_order_until_it_is_passed_then_shuffled_by_day) {
    Farm farm = small_farm();
    CHECK_EQ(farm.begin_run(0).layout, 0u); // the first time down: the rooms as they were made
    Setup left;
    left.room = left.cleared = floor_spec(0).rooms;
    farm.end_run(left, false); // floor 2 is open
    CHECK_EQ(farm.depth(), 1);
    const Setup first = farm.begin_run(0);
    CHECK(first.layout != 0u);
    CHECK_EQ(farm.begin_run(0).layout, first.layout); // a reload in the morning finds the same rooms
    CHECK_EQ(farm.begin_run(1).layout, 0u);           // the new floor is still in order
    farm.sleep();
    CHECK(farm.begin_run(0).layout != first.layout);
    // Over a fortnight, floor 1 starts in more than one layout.
    std::set<std::string> starts;
    for (int day = 0; day < 14; ++day, farm.sleep()) starts.insert(room_map(farm.begin_run(0)));
    CHECK(starts.size() >= 3);
}

TEST(shuffled_rooms_can_be_replayed) {
    for (std::uint32_t layout = 1; layout <= 6; ++layout) {
        for (int room = 1; room <= floor_spec(1).rooms; ++room) {
            Replay replay;
            replay.seed = layout * 7 + static_cast<std::uint64_t>(room);
            replay.setup.depth = 1;
            replay.setup.room = room;
            replay.setup.weapon = 2;
            replay.setup.layout = layout;
            replay.map = room_text(replay.setup);
            World w;
            CHECK(w.load_map(replay.map, replay.seed, replay.setup).empty());
            for (int i = 0; i < 600; ++i) {
                const Input in = bf_test::bot_input(w, i, 18);
                replay.inputs.push_back(in);
                w.step(in);
            }
            replay.expect = w.checksum();
            Replay read;
            CHECK(parse_replay(format_replay(replay), read).empty());
            CHECK(read.setup == replay.setup);
            CHECK_EQ(run_replay(read).checksum(), read.expect);
        }
    }
}

TEST(shuffled_floors_are_about_as_hard_as_the_fixed_order) {
    for (int depth = 0; depth <= kLastTeachingFloor; ++depth) {
        Setup setup;
        setup.depth = depth;
        setup.weapon = 2;
        setup.food = {3, 1};
        for (const int reaction : {18, 1000}) {
            double rooms[2] = {};
            constexpr int kRuns = 40;
            for (int shuffled = 0; shuffled < 2; ++shuffled) {
                int cleared = 0;
                for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
                    setup.layout = shuffled ? static_cast<std::uint32_t>(seed) : 0u;
                    const Run run = bot_run(seed, setup, reaction);
                    CHECK(run.rooms == floor_spec(depth).rooms || run.left.health == 0); // nobody gets stuck
                    cleared += run.rooms;
                }
                rooms[shuffled] = 1.0 * cleared / kRuns;
            }
            std::printf("  bot, floor %d, %s: rooms %.1f in order, %.1f shuffled, of %d\n", depth + 1,
                        reaction < 1000 ? "rolling" : "never rolling", rooms[0], rooms[1], floor_spec(depth).rooms);
            CHECK(rooms[1] >= rooms[0] - 0.5);
        }
    }
}

TEST(upgrades_and_food_carry_the_bot_further) {
    // Health left at the end, over runs of a bot that never rolls; rooms not reached count against it.
    const auto judge = [](Setup setup, const char *name) {
        int rooms = 0, ore = 0, compost = 0, steps = 0, health = 0;
        constexpr int kRuns = 60;
        for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
            const Run run = bot_run(seed, setup, 1000);
            CHECK(run.rooms == floor_spec(0).rooms || run.left.health == 0); // nobody gets stuck
            rooms += run.rooms;
            ore += run.left.loot[0];
            compost += run.left.loot[1];
            steps += run.steps;
            health += run.left.health;
        }
        std::printf("  bot, %s: rooms %.1f of %d, health %d, ore %.1f, compost %.1f, %d s\n", name, 1.0 * rooms / kRuns,
                    floor_spec(0).rooms, health / kRuns, 1.0 * ore / kRuns, 1.0 * compost / kRuns, steps / kRuns / 60);
        return rooms * 1000 + health;
    };
    Setup bare;
    Setup fed;
    fed.food = {3, 1};
    Setup strong;
    strong.weapon = kFirstLevels;
    Setup both = fed;
    both.weapon = kFirstLevels;
    const int first = judge(bare, "bare");
    CHECK(judge(fed, "with food") > first);
    CHECK(judge(strong, "with scythe +3") > first);
    CHECK(judge(both, "with both") > first);
}

TEST(a_run_can_be_replayed) {
    Replay replay;
    replay.seed = 5;
    replay.map = room_text(1);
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

TEST(a_save_in_the_middle_of_a_day_goes_on_from_there) {
    Farm farm = small_farm();
    farm.add_money(200);
    farm.set_flag("winch_parts", true);
    CHECK(farm.repair_well(3));
    while (farm.minute() < 14 * 60) farm.step();
    Farm copy;
    CHECK(copy.load(farm.save(), small_map()).empty());
    CHECK_EQ(copy.minute(), 14 * 60);
    CHECK(copy.can_descend());
    farm.end_run(farm.begin_run(), false);
    CHECK(copy.load(farm.save(), small_map()).empty());
    CHECK_EQ(copy.minute(), kEvening);
    CHECK(!copy.can_descend()); // one run a day, also after closing the game
    copy.sleep();
    CHECK(copy.minute() == kMorning && copy.can_descend());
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
    CHECK(!farm.load("bensfarm 16\nminute 90\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 1\nitem spaceship 1\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 1\nplot 1 1 melon 1 0\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 2\nflag\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 2\nfriend nobody 1\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 6\nmastery bow 10\nend\n", map).empty());
    CHECK(!farm.load("bensfarm 6\nmastery scythe -1\nend\n", map).empty());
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
        CHECK_EQ(farm.count(Item::HealthPotion), version < 12 ? 0 : 2);
        CHECK(farm.flag("arrived") && farm.flag("well_done")); // the story does not start again
        CHECK_EQ(farm.friendship(Person::Marta), version < 2 ? 0 : 7);
        CHECK_EQ(farm.water(), version < 3 ? kCan : 5);
        CHECK_EQ(farm.stamina(), version < 13 ? kStamina : 60);
        CHECK_EQ(farm.minute(), version < 16 ? kMorning : 870); // before, only the morning was saved
        CHECK(farm.can_descend() == (version < 16));
        CHECK_EQ(farm.depth(), version < 3 ? 0 : 1);
        CHECK(farm.held() == (version < 4 ? Weapon::Scythe : Weapon::Hammer)); // the scythe, before there was a choice
        CHECK_EQ(farm.weapon(), 1);
        // Level 2 is open in the later saves: those rooms were cleared before there were skill points. Version 5
        // has 90 experience (a level, so a second point) and has spent both, on Ward and Bash.
        CHECK_EQ(farm.xp(), version < 5 ? 0 : 90);
        CHECK_EQ(farm.skill_points(), version < 3 ? 0 : version < 5 ? 1 : 0);
        CHECK(farm.skill() == (version < 5 ? Skill::None : Skill::Ward));
        CHECK(farm.active() == (version < 5 ? Active::None : Active::Bash));
        // Version 6 counts the blows of each weapon: the hammer's special is known, the scythe's not yet.
        CHECK_EQ(farm.mastery(Weapon::Scythe), version < 6 ? 0 : 400);
        CHECK(farm.knows_special(Weapon::Hammer) == (version >= 6));
        CHECK(!farm.knows_special(Weapon::Scythe));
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

// --- Renovation ----------------------------------------------------------------

namespace {

TileMap tile_map(const std::string &text) {
    TileMap map;
    CHECK(map.load(text).empty());
    return map;
}

// Plays a renovation as somebody would who reacts in time; `late` steps after the right moment.
int play(Renovation &game, int late = 0) {
    int steps = 0;
    bool hot = false;
    while (!game.done() && steps < 60 * 240) {
        bool button = false;
        int steer = 0;
        switch (game.project()) {
        case Project::Roof: button = game.cursor() == game.target() + late; break;
        case Project::Fence: button = !game.resting() && std::abs(game.cursor() - game.target()) <= 20; break;
        case Project::Barn:
            if (!game.resting() && game.cursor() >= game.target() + late) steer = game.side();
            break;
        case Project::Forge:
            if (game.cursor() < game.target() - 40) hot = true;
            if (game.cursor() > game.target() + 40) hot = false;
            button = hot;
            break;
        }
        game.step(steer, button);
        ++steps;
    }
    return steps;
}

} // namespace

TEST(every_renovation_takes_about_half_a_minute_and_a_steady_hand_gets_three_stars) {
    for (int i = 0; i < kProjectCount; ++i) {
        for (std::uint64_t seed = 1; seed <= 8; ++seed) {
            Renovation game(static_cast<Project>(i), seed);
            const int steps = play(game);
            if (!game.done() || game.stars() != 3 || steps < 60 * 15 || steps > 60 * 60) {
                std::printf("project %d seed %d: %d steps, %d mistakes\n", i, static_cast<int>(seed), steps, game.mistakes());
            }
            CHECK(game.done() && game.stars() == 3);
            CHECK(steps >= 60 * 15 && steps <= 60 * 60);
        }
    }
}

TEST(a_slip_costs_stars_but_never_the_work) {
    for (const Project project : {Project::Roof, Project::Fence, Project::Barn, Project::Forge}) {
        Renovation game(project, 3);
        // Hammering blindly: in the end it is done, or at least nothing is lost that was made.
        int best = 0;
        for (int step = 0; step < 60 * 60; ++step) {
            game.step((step / 7) % 3 - 1, (step / 11) % 2 == 0);
            CHECK(game.progress() >= best);
            best = game.progress();
        }
        CHECK(game.stars() < 3);
    }
    Renovation late(Project::Roof, 1);
    for (int step = 0; step < kBeat * 10; ++step) late.step(0, late.cursor() == kBeatHit + kBeatWindow + 3);
    CHECK(late.progress() == 0 && late.mistakes() > 5 && late.stars() == 1);
}

TEST(renovating_costs_material_or_coins_and_brings_what_it_promises) {
    const TileMap map = tile_map(map_named("farm"));
    Farm farm;
    farm.start(map);
    CHECK(!farm.can_renovate(Project::Roof) && !farm.can_hire(Project::Roof));
    farm.add(Item::Wood, 10);
    farm.add(Item::Stone, 4);
    CHECK(farm.renovate(Project::Roof, 3)); // three stars save two fifths
    CHECK(farm.count(Item::Wood) == 4 && farm.count(Item::Stone) == 0);
    CHECK(farm.renovated(Project::Roof) && !farm.renovate(Project::Roof, 3));
    CHECK(farm.egg_basket() == kBigBasket);

    farm.add_money(1000);
    CHECK(!farm.can_hire(Project::Barn)); // nobody has met Tobias
    farm.set_flag("met_tobias", true);
    const int money = farm.money();
    CHECK(farm.brew_yield() == 1 && farm.hire(Project::Barn) && farm.brew_yield() == 2);
    CHECK(farm.money() == money - spec(Project::Barn).money);

    // Meals: the eggs make more of themselves cooked.
    CHECK(!farm.can_cook(0)); // no eggs, and he is rested
    farm.add(Item::Egg, 2);
    CHECK(!farm.can_cook(0));
    for (const Plot &plot : std::vector<Plot>(farm.plots())) farm.work(plot.x, plot.y, Item::CarrotSeed, Work::Harvest);
    const int tired = farm.stamina();
    CHECK(tired < kStamina && farm.cook(0));
    CHECK(farm.stamina() > tired && farm.count(Item::Egg) == 0);
}

TEST(the_mended_fence_opens_a_second_field_that_the_save_keeps) {
    const std::string text = map_named("farm");
    const TileMap map = tile_map(text);
    Farm farm;
    farm.start(map);
    const std::size_t before = farm.plots().size();
    CHECK(shape_farm(farm, text) == text || !farm.renovated(Project::Fence));
    farm.add(Item::Wood, 14);
    CHECK(farm.renovate(Project::Fence, 1));
    CHECK(farm.plots().size() == before + static_cast<std::size_t>(kSecondField.width * kSecondField.height));
    const TileMap shaped = tile_map(shape_farm(farm, text));
    CHECK(shaped.soil(kSecondField.x, kSecondField.y) && shaped.solid(kSecondField.x - 1, kSecondField.y));
    CHECK(!shaped.solid(kSecondField.x, kSecondField.y - 1) && !shaped.solid(kSecondField.x, kSecondField.y + kSecondField.height));

    farm.add(Item::CarrotSeed, 1);
    CHECK(farm.work(kSecondField.x, kSecondField.y, Item::CarrotSeed) == Work::Plant);
    Farm loaded;
    CHECK(loaded.load(farm.save(), map).empty());
    CHECK(loaded == farm);
    // Without the flag the save has no such plots.
    Farm old;
    CHECK(old.load("bensfarm 13\nplot 10 20 carrot 1 0\nend\n", map).empty());
    CHECK(old.plots().size() == before);
}

// --- Seasons and night raids ---------------------------------------------------

TEST(every_season_sells_its_own_seeds_and_what_is_planted_grows_on) {
    CHECK(season_of(1) == Season::Spring && season_of(14) == Season::Spring && season_of(15) == Season::Summer);
    CHECK(season_of(42) == Season::Autumn && season_of(43) == Season::Spring); // no winter
    Farm farm = small_farm();
    farm.add_money(1000);
    CHECK(farm.buy(Item::RadishSeed, 1) && farm.buy(Item::CarrotSeed, 1));
    CHECK(!farm.buy(Item::TomatoSeed, 1) && !farm.buy(Item::PumpkinSeed, 1));
    CHECK(farm.buy(Item::StrawberrySeed, 1));
    while (farm.day() < 14) farm.sleep();
    CHECK(farm.work(1, 1, Item::StrawberrySeed) == Work::Plant);
    for (int i = 0; i < spec(Crop::Strawberry).days; ++i) {
        farm.work(1, 1, Item::StrawberrySeed);
        farm.sleep();
    }
    CHECK(farm.season() == Season::Summer && !farm.buy(Item::RadishSeed, 1) && farm.buy(Item::TomatoSeed, 1));
    CHECK(farm.work(1, 1, Item::CarrotSeed) == Work::Harvest && farm.count(Item::Strawberry) == 1);
}

TEST(every_crop_pays_and_is_good_for_something) {
    for (int i = 0; i < kCropCount; ++i) {
        const CropSpec &crop = spec(static_cast<Crop>(i));
        const double a_day = 1.0 * (spec(crop.fruit).sell - spec(crop.seed).buy) / crop.days;
        CHECK(a_day >= 2.5 && a_day <= 6.0);
    }
    for (std::size_t i = 1; i < kPreserves.size(); ++i) { // a jar is worth more than what went in
        CHECK(spec(kPreserves[i].result).sell > spec(kPreserves[i].ingredient).sell * kPreserves[i].amount);
    }
    Farm farm = small_farm();
    farm.add(Item::Beetroot, 2);
    CHECK(!farm.can_brew_health_potion(0) && farm.brew_health_potion(1));
    CHECK(farm.count(Item::Beetroot) == 0 && farm.count(Item::HealthPotion) == 1);
}

TEST(the_bell_calls_a_raid_once_an_evening_and_only_the_reward_is_at_stake) {
    Farm farm = small_farm();
    const auto until_dusk = [&farm] { while (farm.minute() < kDusk) farm.step(); };
    until_dusk();
    CHECK(!farm.can_raid()); // he has never fought
    farm.set_flag("skill_point", true);
    CHECK(farm.can_raid());
    farm.add(Item::Carrot, 5);
    const auto plots = farm.plots();
    const int money = farm.money();
    Setup left = farm.begin_raid();
    CHECK(left.raid && left.room == 1 && farm.count(Item::Carrot) == 5 - kCarry);
    left.loot = {3, 2};
    left.xp = 10;
    Farm lost = farm;
    CHECK(farm.end_raid(left, true) == kRaidCoins[0]);
    CHECK(farm.money() == money + kRaidCoins[0] && farm.count(Item::Ore) == 3 && farm.count(Item::Carrot) == 5);
    CHECK(!farm.can_raid() && !farm.descended());
    CHECK(lost.end_raid(left, false) == 0);
    CHECK(lost.money() == money && lost.count(Item::Ore) == 0 && lost.plots() == plots && lost.xp() == 10);
    lost.sleep();
    CHECK(!lost.can_raid());
    while (lost.minute() < kDusk) lost.step();
    CHECK(lost.can_raid());
}

TEST(night_raids_can_be_won_and_replayed) {
    constexpr int kRuns = 12;
    for (int level = 0; level < kRaidCount; ++level) {
        for (const bool fence : {false, true}) for (const int reaction : {14, 1000}) {
            int won = 0;
            int health = 0;
            int steps = 0;
            for (std::uint64_t seed = 1; seed <= kRuns; ++seed) {
                Farm farm;
                farm.set_flag("fixed_fence", fence);
                Setup setup;
                setup.room = 1;
                setup.raid = true;
                setup.depth = level;
                setup.weapon = level;
                setup.food = {3, 0};
                const std::string map = shape_raid(farm, map_named("raid"));
                World w;
                CHECK(w.load_map(map, seed, setup).empty());
                Replay replay;
                replay.seed = seed;
                replay.setup = setup;
                replay.map = map;
                int step = 0;
                for (; !w.room_clear() && w.player().state != PlayerState::Dead && step < 60 * 240; ++step) {
                    Input in = bf_test::bot_input(w, step, reaction);
                    if (step % 480 < 24) in = {step % 960 < 24 ? 180 : -180, 180}; // gets past a rail
                    if (step % 2 == 0 && w.player().health <= kPlayerHealth - kCarrotHeal) in.buttons |= kEatCarrot;
                    w.step(in);
                    replay.inputs.push_back(in);
                }
                CHECK(w.room_clear() || w.player().state == PlayerState::Dead); // nobody gets stuck
                CHECK(next_room(w.setup()).room == 0);
                won += w.room_clear();
                health += w.player().health;
                steps += step;
                if (seed == 1) {
                    replay.expect = w.checksum();
                    Replay again;
                    CHECK(parse_replay(format_replay(replay), again).empty());
                    CHECK(again.setup == replay.setup && run_replay(again).checksum() == again.expect);
                }
            }
            std::printf("raid %d, fence %d, %s: won %d of %d, health %d, %d s\n", level, fence, reaction < 1000 ? "rolling" : "never rolling", won, kRuns, health / kRuns, steps / kRuns / 60);
            CHECK(reaction == 1000 || won >= kRuns / 3);
        }
    }
}
