#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "world.h"

namespace bf {

// A recorded fight: the map, the seed and the input of every step. Playing it again must end in
// exactly the same world, on every platform. Text format, one item per line:
//   seed 42
//   setup 1 0 100 3 1 0 0 0 0 1 2 0 0   what Ben brought along, see Setup; from the weapon on they may be
//                                        missing (older replays): scythe, no skill, no practice, nothing cleared, no special
//   row #..@..#          one line per map row
//   12 0 256 0 0 1       12 steps with this x, y, aim_x, aim_y, buttons
//   expect 1234          checksum of the world at the end
// It is valid as long as the rules and numbers it was recorded with do not change.
struct Replay {
    std::uint64_t seed = 1;
    Setup setup;
    std::string map;
    std::vector<Input> inputs;
    std::uint64_t expect = 0;
};

std::string format_replay(const Replay &replay);
// Returns an empty string or the problem ("line 3: ...").
std::string parse_replay(std::string_view text, Replay &out);
// Plays it and returns the world at the end.
World run_replay(const Replay &replay);

} // namespace bf
