#include <fstream>
#include <sstream>
#include <string>

#include "check.h"
#include "world.h"

using namespace bf;

namespace {

constexpr int kTile = kTileSize * kSub;

// 3 x 3 tiles of floor, the player in the middle.
constexpr const char *kRoom = "#####\n#...#\n#.@.#\n#...#\n#####\n";

World room() {
    World w;
    CHECK(w.load_map(kRoom).empty());
    return w;
}

void walk(World &w, int x, int y, int steps) {
    for (int i = 0; i < steps; ++i) w.step({x, y});
}

} // namespace

TEST(map_rejects_bad_text_and_keeps_the_old_map) {
    World w = room();
    CHECK(!w.load_map("").empty());
    CHECK(!w.load_map("#@#\n##\n").empty());  // rows of different length
    CHECK(!w.load_map("#@?\n").empty());      // unknown tile
    CHECK(!w.load_map("#.#\n").empty());      // no start
    CHECK(!w.load_map("@.@\n").empty());      // two starts
    CHECK_EQ(w.map().width(), 5);
}

TEST(map_accepts_windows_line_ends) {
    World w;
    CHECK(w.load_map("#@#\r\n#.#\r\n").empty());
    CHECK_EQ(w.map().width(), 3);
    CHECK_EQ(w.map().height(), 2);
}

TEST(outside_the_map_is_solid) {
    const World w = room();
    CHECK(w.map().solid(-1, 2));
    CHECK(w.map().solid(5, 2));
    CHECK(w.map().solid(2, 99));
}

TEST(walls_stop_the_player_flush) {
    World w = room();
    walk(w, kAxisMax, 0, 120);
    CHECK_EQ(w.player().x, 4 * kTile - kBodyHalfWidth);
    walk(w, -kAxisMax, 0, 120);
    CHECK_EQ(w.player().x, kTile + kBodyHalfWidth);
    walk(w, 0, kAxisMax, 120);
    CHECK_EQ(w.player().y, 4 * kTile);
    walk(w, 0, -kAxisMax, 120);
    CHECK_EQ(w.player().y, kTile + kBodyHeight);
}

TEST(player_slides_along_a_wall) {
    World w = room();
    walk(w, kAxisMax, 0, 120);
    const int y = w.player().y;
    walk(w, kAxisMax, kAxisMax, 5);
    CHECK_EQ(w.player().x, 4 * kTile - kBodyHalfWidth);
    CHECK(w.player().y > y);
}

TEST(diagonal_is_not_faster) {
    World w = room();
    const Player before = w.player();
    w.step({kAxisMax, kAxisMax});
    const std::int64_t dx = w.player().x - before.x;
    const std::int64_t dy = w.player().y - before.y;
    CHECK(dx > 0 && dx == dy);
    CHECK(dx * dx + dy * dy <= std::int64_t{kWalkSpeed} * kWalkSpeed);
}

TEST(half_pushed_stick_walks_slower) {
    World w = room();
    const int x = w.player().x;
    w.step({kAxisMax / 2, 0});
    CHECK_EQ(w.player().x - x, kWalkSpeed / 2);
}

TEST(facing_follows_the_stronger_axis) {
    World w = room();
    w.step({-kAxisMax, 10});
    CHECK(w.player().facing == Facing::Left);
    CHECK(w.player().moving);
    w.step({0, 0});
    CHECK(w.player().facing == Facing::Left);
    CHECK(!w.player().moving);
}

TEST(farm_map_is_valid) {
    std::ifstream file(BF_MAP_DIR "/farm.txt");
    std::stringstream text;
    text << file.rdbuf();
    World w;
    const std::string problem = w.load_map(text.str());
    if (!problem.empty()) std::printf("farm.txt: %s\n", problem.c_str());
    CHECK(problem.empty());
    CHECK(!w.map().solid(w.map().spawn_x(), w.map().spawn_y()));
}

TEST(farm_scenery_uses_its_terrain_collision) {
    TileMap map;
    CHECK(map.load("@XCBWuT{\nsclpmL..\n").empty());
    for (int x = 1; x < map.width(); ++x) {
        CHECK(map.solid(x, 0));
        CHECK(!map.solid(x, 1));
    }
}
