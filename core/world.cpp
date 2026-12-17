#include "world.h"

#include <algorithm>
#include <cstdlib>

namespace bf {

namespace {

constexpr int kTile = kTileSize * kSub;

// One step may never skip over a tile.
static_assert(kWalkSpeed < kTile);

// Rounds down for negative values too.
int tile_of(int sub) {
    return sub >= 0 ? sub / kTile : -((-sub + kTile - 1) / kTile);
}

int int_sqrt(int v) {
    int r = 0;
    while ((r + 1) * (r + 1) <= v) ++r;
    return r;
}

} // namespace

std::string World::load_map(std::string_view text) {
    std::string problem = map_.load(text);
    if (problem.empty()) {
        player_ = {};
        player_.x = map_.spawn_x() * kTile + kTile / 2;
        player_.y = map_.spawn_y() * kTile + kTile * 3 / 4;
    }
    return problem;
}

void World::step(Input input) {
    int x = std::clamp(input.x, -kAxisMax, kAxisMax);
    int y = std::clamp(input.y, -kAxisMax, kAxisMax);
    // Diagonals are not faster.
    const int length_squared = x * x + y * y;
    if (length_squared > kAxisMax * kAxisMax) {
        const int length = int_sqrt(length_squared);
        x = x * kAxisMax / length;
        y = y * kAxisMax / length;
    }

    player_.moving = x != 0 || y != 0;
    if (!player_.moving) return;
    if (std::abs(x) > std::abs(y)) {
        player_.facing = x > 0 ? Facing::Right : Facing::Left;
    } else if (std::abs(y) > std::abs(x)) {
        player_.facing = y > 0 ? Facing::Down : Facing::Up;
    } // an exact diagonal keeps the facing

    // One axis after the other, so the player slides along walls.
    move_x(x * kWalkSpeed / kAxisMax);
    move_y(y * kWalkSpeed / kAxisMax);
}

// The body covers [x - half, x + half) and [y - height, y).
void World::move_x(int dx) {
    if (dx == 0) return;
    player_.x += dx;
    const int edge = dx > 0 ? player_.x + kBodyHalfWidth - 1 : player_.x - kBodyHalfWidth;
    const int column = tile_of(edge);
    for (int row = tile_of(player_.y - kBodyHeight); row <= tile_of(player_.y - 1); ++row) {
        if (map_.solid(column, row)) {
            player_.x = dx > 0 ? column * kTile - kBodyHalfWidth : (column + 1) * kTile + kBodyHalfWidth;
            return;
        }
    }
}

void World::move_y(int dy) {
    if (dy == 0) return;
    player_.y += dy;
    const int edge = dy > 0 ? player_.y - 1 : player_.y - kBodyHeight;
    const int row = tile_of(edge);
    for (int column = tile_of(player_.x - kBodyHalfWidth); column <= tile_of(player_.x + kBodyHalfWidth - 1); ++column) {
        if (map_.solid(column, row)) {
            player_.y = dy > 0 ? row * kTile : (row + 1) * kTile + kBodyHeight;
            return;
        }
    }
}

} // namespace bf
