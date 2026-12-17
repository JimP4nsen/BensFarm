#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "world.h"

namespace godot {

// Godot-facing wrapper around the game core. Positions are in pixels.
class WorldSim : public RefCounted {
    GDCLASS(WorldSim, RefCounted)

public:
    enum { FACING_DOWN = 0, FACING_UP = 1, FACING_LEFT = 2, FACING_RIGHT = 3 };

    String load_map(const String &text); // empty, or what is wrong with the map
    void step(const Vector2 &move);      // once per physics frame; move is at most 1 long

    Vector2i get_map_size() const; // in tiles
    String get_tile(int x, int y) const; // one character, see core/tile_map.h
    Vector2 get_player_position() const; // the feet
    int get_player_facing() const;
    bool is_player_moving() const;

protected:
    static void _bind_methods();

private:
    bf::World world_;
};

} // namespace godot
