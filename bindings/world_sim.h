#pragma once

#include <godot_cpp/classes/ref_counted.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector2i.hpp>

#include "replay.h"
#include "world.h"

namespace godot {

// Godot-facing wrapper around the game core. Positions and lengths are in pixels, times in
// steps of 1/60 s. Lists come as flat arrays with a fixed number of values per entry (*_STRIDE),
// because they are read in every step.
class WorldSim : public RefCounted {
    GDCLASS(WorldSim, RefCounted)

public:
    // Both return an empty string, or what is wrong.
    String load_map(const String &text, int64_t seed);
    String check_replay(const String &text) const; // plays it and compares the end

    // Once per physics frame. move and aim are at most 1 long; aim zero: where Ben walks or looks.
    void step(const Vector2 &move, const Vector2 &aim, int buttons);

    Vector2i get_map_size() const;       // in tiles
    String get_tile(int x, int y) const; // one character, see core/tile_map.h
    bool near_tile(const String &tile, int pixels) const;

    Vector2 get_player_position() const; // the feet
    int get_player_facing() const;
    bool is_player_moving() const;
    int get_player_state() const;        // STATE_*
    int get_player_timer() const;        // steps in this state
    Vector2 get_player_direction() const;
    int get_player_health() const;
    int get_player_max_health() const { return bf::kPlayerHealth; }
    bool is_player_safe() const;         // was just hit and cannot be hit again yet
    float get_player_progress() const;   // 0 to 1 through a roll
    float get_charge() const;            // 0 to 1
    float get_hitch_ready() const;       // 0 to 1
    Vector2 get_hook_position() const;

    int get_swing() const;               // 0-2 the combo, 3 heavy
    float get_swing_phase() const;       // 0-1 windup, 1-2 hitting, 2-3 recovering
    int get_swing_reach() const;
    float get_swing_arc() const;         // radians to each side of the direction

    // Per enemy: id, kind, x, y, state, direction x, y, health (0-1), progress of the state (0-1).
    PackedFloat32Array get_enemies() const;
    // Per shot: id, x, y, direction x, y, 1 if it was batted back.
    PackedFloat32Array get_shots() const;
    // What happened in the last step. Per event: EVENT_*, x, y, value.
    PackedInt32Array get_events() const;
    int get_enemy_radius(int kind) const;

    int get_wave() const { return world_.wave(); }
    int get_enemies_left() const { return world_.enemies_left(); }
    void spawn_crowd(int count); // for measuring; ends the waves

    String get_replay() const; // everything since load_map

protected:
    static void _bind_methods();

private:
    bf::World world_;
    bf::Replay recording_;
};

} // namespace godot
