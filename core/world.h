#pragma once

#include <cstdint>
#include <string>
#include <string_view>

#include "tile_map.h"

namespace bf {

// The simulation advances in fixed steps of 1/60 s and uses integers only, so the
// same input gives the same result on Windows and Android.
inline constexpr int kStepsPerSecond = 60;
inline constexpr int kSub = 256;       // sub-pixel units per pixel
inline constexpr int kAxisMax = 256;   // a stick pushed all the way

inline constexpr int kWalkSpeed = 84 * kSub / kStepsPerSecond; // sub-pixels per step
// The part of the player that collides: a box around the feet.
inline constexpr int kBodyHalfWidth = 5 * kSub;
inline constexpr int kBodyHeight = 6 * kSub; // upwards from the feet

enum class Facing : std::uint8_t { Down, Up, Left, Right };

struct Input {
    int x = 0; // -kAxisMax..kAxisMax, right is positive
    int y = 0; // down is positive
};

struct Player {
    int x = 0; // feet, in sub-pixels
    int y = 0;
    Facing facing = Facing::Down;
    bool moving = false;

    bool operator==(const Player &) const = default;
};

class World {
public:
    // Returns an empty string or the problem in the map text. On success the player
    // stands on the map's start tile.
    std::string load_map(std::string_view text);
    void step(Input input);

    const TileMap &map() const { return map_; }
    const Player &player() const { return player_; }

private:
    void move_x(int dx);
    void move_y(int dy);

    TileMap map_;
    Player player_;
};

} // namespace bf
