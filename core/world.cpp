#include "world.h"

#include <algorithm>
#include <utility>

namespace bf {

namespace {

constexpr int kTile = px(kTileSize);

// Nothing may skip over a tile in one step.
static_assert(std::max({kWalkSpeed, kDodgeSpeed, kHitchSpeed, kHitchPull, kReflectedSpeed}) < kTile);

// Rounds down for negative values too.
int tile_of(int sub) {
    return sub >= 0 ? sub / kTile : -((-sub + kTile - 1) / kTile);
}

// Where somebody stands on a tile.
Vec standing_on(int x, int y) {
    return {x * kTile + kTile / 2, y * kTile + kTile * 3 / 4};
}

} // namespace

std::string World::load_map(std::string_view text, std::uint64_t seed) {
    TileMap map;
    std::string problem = map.load(text);
    if (!problem.empty()) return problem;
    *this = World{};
    map_ = std::move(map);
    rng_ = Rng(seed);
    const Vec start = standing_on(map_.spawn_x(), map_.spawn_y());
    player_.x = start.x;
    player_.y = start.y;
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) == 'e') gates_.push_back(standing_on(x, y));
        }
    }
    waves_ = !gates_.empty();
    return {};
}

void World::step(Input input) {
    events_.clear();
    const int pressed = input.buttons & ~held_;
    held_ = input.buttons;
    // Presses are remembered during the hit stop too, otherwise they would get lost.
    if (pressed & kAttack) attack_buffer_ = kPressBuffer;
    if (pressed & kDodge) dodge_buffer_ = kPressBuffer;
    if (pressed & kHitch) hitch_buffer_ = kPressBuffer;
    if (freeze_ > 0) {
        --freeze_;
        return;
    }
    step_player(input);
    step_enemies();
    step_shots();
    if (waves_) step_waves();
    attack_buffer_ = std::max(0, attack_buffer_ - 1);
    dodge_buffer_ = std::max(0, dodge_buffer_ - 1);
    hitch_buffer_ = std::max(0, hitch_buffer_ - 1);
}

void World::freeze(int steps) {
    freeze_ = std::max(freeze_, steps);
}

// A body covers [x - half_width, x + half_width) and [y - height, y).
bool World::move_x(int &x, int y, int dx, int half_width, int height) const {
    if (dx == 0) return true;
    x += dx;
    const int column = tile_of(dx > 0 ? x + half_width - 1 : x - half_width);
    for (int row = tile_of(y - height); row <= tile_of(y - 1); ++row) {
        if (map_.solid(column, row)) {
            x = dx > 0 ? column * kTile - half_width : (column + 1) * kTile + half_width;
            return false;
        }
    }
    return true;
}

bool World::move_y(int x, int &y, int dy, int half_width, int height) const {
    if (dy == 0) return true;
    y += dy;
    const int row = tile_of(dy > 0 ? y - 1 : y - height);
    for (int column = tile_of(x - half_width); column <= tile_of(x + half_width - 1); ++column) {
        if (map_.solid(column, row)) {
            y = dy > 0 ? row * kTile : (row + 1) * kTile + height;
            return false;
        }
    }
    return true;
}

// One axis after the other, so bodies slide along walls.
bool World::move_player(Vec by) {
    const bool free_x = move_x(player_.x, player_.y, by.x, kBodyHalfWidth, kBodyHeight);
    const bool free_y = move_y(player_.x, player_.y, by.y, kBodyHalfWidth, kBodyHeight);
    return free_x && free_y;
}

bool World::move_enemy(Enemy &enemy, Vec by) const {
    const EnemySpec &s = spec(enemy.kind);
    const bool free_x = move_x(enemy.x, enemy.y, by.x, px(s.half_width), px(s.height));
    const bool free_y = move_y(enemy.x, enemy.y, by.y, px(s.half_width), px(s.height));
    return free_x && free_y;
}

bool World::near_tile(char tile, int pixels) const {
    const int reach = pixels / kTileSize + 1;
    const int column = tile_of(player_.x);
    const int row = tile_of(player_.y);
    for (int y = row - reach; y <= row + reach; ++y) {
        for (int x = column - reach; x <= column + reach; ++x) {
            if (map_.at(x, y) != tile) continue;
            const Vec closest{std::clamp(player_.x, x * kTile, (x + 1) * kTile),
                              std::clamp(player_.y, y * kTile, (y + 1) * kTile)};
            if (length(closest - player_.pos()) <= px(pixels)) return true;
        }
    }
    return false;
}

std::uint64_t World::checksum() const {
    std::uint64_t hash = 14695981039346656037ull;
    const auto add = [&hash](std::uint64_t value) { hash = (hash ^ value) * 1099511628211ull; };
    const auto add_int = [&add](int value) { add(static_cast<std::uint64_t>(static_cast<std::int64_t>(value))); };
    add_int(player_.x);
    add_int(player_.y);
    add_int(player_.health);
    add_int(static_cast<int>(player_.state));
    add_int(player_.timer);
    add_int(wave_);
    for (const Enemy &e : enemies_) {
        add_int(e.id);
        add_int(e.x);
        add_int(e.y);
        add_int(e.health);
        add_int(static_cast<int>(e.state));
        add_int(e.timer);
    }
    for (const Shot &s : shots_) {
        add_int(s.x);
        add_int(s.y);
    }
    for (const std::uint64_t word : rng_.state()) add(word);
    return hash;
}

} // namespace bf
