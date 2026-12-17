#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace bf {

inline constexpr int kTileSize = 16; // pixels

// A map is drawn as text, one character per tile:
//   . grass   , path    s field soil   ~ water   T tree   r rock   f fence
//   # house wall   R roof   D door   @ where the player starts
//   X solid footprint   C cottage   B barn   W well   u duck (water)
//   c carrots   l cabbage   p sprouts   m watered soil   L Lunch (all on soil)
//   : cellar floor   H cellar wall   P post   e gate where enemies come up (cellar floor)
//   b brazier   h shelf   w roots (all in front of a cellar wall)   o mushrooms (cellar floor)
class TileMap {
public:
    // Replaces the map. Returns an empty string, or what is wrong with the text
    // (the old map is kept then).
    std::string load(std::string_view text);

    int width() const { return width_; }
    int height() const { return static_cast<int>(rows_.size()); }
    char at(int x, int y) const;        // '#' outside the map
    bool solid(int x, int y) const;     // outside the map is solid
    bool hookable(int x, int y) const;  // the rope holds on to it: posts and fences
    int spawn_x() const { return spawn_x_; } // tile
    int spawn_y() const { return spawn_y_; }

private:
    std::vector<std::string> rows_;
    int width_ = 0;
    int spawn_x_ = 0;
    int spawn_y_ = 0;
};

} // namespace bf
