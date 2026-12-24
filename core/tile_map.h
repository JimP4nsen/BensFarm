#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace bf {

inline constexpr int kTileSize = 16; // pixels

// A map is drawn as text, one character per tile:
//   . grass   , path    s field soil   ~ water   T tree   { bramble thicket   r rock   f fence
//   # house wall   R roof   D door   @ where the player starts
//   X solid footprint   C cottage   B barn   W well   u duck (water)
//   c carrots   l cabbage   p sprouts   m watered soil   L Lunch (all on soil)
//   : cellar floor   H cellar wall   P post   e gate where enemies come up (cellar floor)
//   b brazier   h shelf   w roots (all in front of a cellar wall)   o mushrooms (cellar floor)
//   d door to the next room   k chest (in front of a cellar wall)   U the rope up to the well (cellar floor)
//   % cellar crate or house rug (walkable)
//   Dungeon floor props reuse solid symbols from the house and outdoors. A swing clears ; barrels and _ grain.
//   ! candle pillar   + pantry shelf   J stump   X cart   R waterwheel   u valve   D millstones
//   S market cart   A anvil   E road to the next map (walkable)   y signpost   N notice board   t street lamp
//   I inn   M smithy   G shop (like C: the middle of the front, the rest of the house is X)
//   1 Marta   2 Iwan   3 Grete   4 Lo (solid, they stand on a path)
//   5 Tobias   6 Dr. Aas   7 Mayor Quill   8 Wick   9 the cat (they start here and stroll along the paths)
//   F wooden floor   _ floor under furniture (solid)   j wall of a room   Z window   a bookshelf (in a wall)
//   V bed   K stove   Q table
//   n banner   i tool rack   x crates and sacks   g braids of garlic (all in front of a cellar wall)
//   Y straw dummy   q straw   v drain   z cracks   O chalk ring (cellar floor; only the dummy is solid)
//   & the Rootmother (all the tiles of her basket, solid)   * a brazier standing on the cellar floor (solid)
//   ^ a snag: a stump with a root that lashes (solid)   = a snag braided with the others on '=' of the map (solid)
//   - a broken stretch of fence (solid); the farm's grows into ) a living hedge (solid, hookable) with
//   / a little gate in its middle (see shape_farm in farm.h)
//   < > the mill race: water that runs left or right, walkable (Ben wades, slowly, and it carries him along)
//   " a beam over the race (the water under it runs as beside it): the rope swings Ben across
//   | a frame of the mill (solid, hookable): the Miller's stone jams on it   $ the Miller (all his tiles, solid)
class TileMap {
public:
    // Replaces the map. Returns an empty string, or what is wrong with the text
    // (the old map is kept then).
    std::string load(std::string_view text);

    int width() const { return width_; }
    int height() const { return static_cast<int>(rows_.size()); }
    char at(int x, int y) const;        // '#' outside the map
    static constexpr bool dungeon_supply(char tile) { return tile == '%' || tile == ';' || tile == '_'; }
    void break_crate(int x, int y);
    // Farm meadow tiles: '?' tree, '0' rock, '\\' grass. Clearing opens the grass for cultivation.
    bool change_meadow(int x, int y, char tile);
    bool fence_preserves_access(int x, int y) const;
    bool solid(int x, int y) const;     // outside the map is solid
    bool soil(int x, int y) const;      // something can be planted here
    bool hookable(int x, int y) const;  // the rope holds on to it: posts, fences, the hedge, frames and beams
    bool water(int x, int y) const;     // the mill race, beams over it included
    int flow(int x, int y) const;       // which way its water runs: -1 left, 1 right, 0 none
    int spawn_x() const { return spawn_x_; } // tile
    int spawn_y() const { return spawn_y_; }

private:
    std::vector<std::string> rows_;
    int width_ = 0;
    int spawn_x_ = 0;
    int spawn_y_ = 0;
};

} // namespace bf
