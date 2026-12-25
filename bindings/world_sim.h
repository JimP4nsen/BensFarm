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

    // For FarmSim: a map with what Ben brings along.
    String load(const String &text, int64_t seed, const bf::Setup &setup);
    const bf::World &world() const { return world_; }
    bool change_meadow(int x, int y, char tile) { return world_.change_meadow(x, y, tile); }
    // Training with Ben's weapon at this level. held: WEAPON_*, skill: SKILL_*, practice: 0 or 1 + ENEMY_*
    // for waves of that kind alone; oil: charges of pepper oil in the flask (the Rootmother from training).
    // slots: ACTIVE_* on R2, L1, L2; variants: VARIANT_* of the rope's skill, then of each ACTIVE_* from 1.
    // special: the weapon's special attack can be tried (in the training room it always can).
    String load_training(const String &text, int64_t seed, int level, int held, int skill = 0, int practice = 0, int oil = 0,
                         const PackedInt32Array &slots = {}, const PackedInt32Array &variants = {}, bool special = true,
                         bool second = false, bool ember = false);
    int get_weapon() const { return static_cast<int>(world_.setup().held); } // WEAPON_*
    int get_skill() const { return static_cast<int>(world_.setup().skill); }  // SKILL_*
    int get_active() const { return get_slot(0); } // ACTIVE_* on R2
    int get_slot(int slot) const; // ACTIVE_* on R2 (0), L1 (1), L2 (2)
    float get_slot_ready(int slot) const; // 0 to 1: it can be used again at 1
    float get_active_ready() const { return get_slot_ready(0); }
    int get_variant(int active) const; // VARIANT_* of a move
    int get_skill_variant() const { return static_cast<int>(world_.setup().skill_variant); }
    float get_thorns() const; // 0 to 1 of the Thorns' time left
    // The special attack: whether he knows the held weapon's, the bar (0 to 1, full at 1), and whether letting go of
    // the heavy attack now makes it.
    bool has_special() const { return world_.setup().special; }
    bool is_second_special() const { return world_.setup().second; } // a full bar makes the weapon's second one
    bool is_hammer_away() const; // thrown, and not caught yet
    Vector2 get_thrown_hammer() const { return Vector2(world_.player().mark.x, world_.player().mark.y) / bf::kSub; }
    float get_power() const;
    bool is_special_ready() const { return world_.special_held(); }
    int get_run_mastery() const { return world_.setup().mastery; } // damage the held weapon dealt in this run
    // x, y, share grown (1 once it bites), share of its life left, 1 for a step after a bite; per sprout.
    PackedFloat32Array get_sprouts() const;
    int get_run_xp() const { return world_.setup().xp; } // experience gathered in this run
    // x, y, share of its time left, reach, per cloud of spores.
    PackedFloat32Array get_clouds() const;
    int get_spore_reach() const { return bf::kSporeReach; }
    bool is_guarding() const { return world_.player().guard > 0; }            // Ward: braced
    int get_last_hurt_by() const { return world_.last_hurt_by(); }             // ENEMY_*, -1: nobody
    void stand_below(const String &tile);
    void come_from(const String &tile); // a road

    // Once per physics frame. move and aim are at most 1 long; aim zero: where Ben walks or looks.
    void step(const Vector2 &move, const Vector2 &aim, int buttons);

    Vector2i get_map_size() const;       // in tiles
    String get_tile(int x, int y) const; // one character, see core/tile_map.h
    bool near_tile(const String &tile, int pixels) const;
    int distance_to(const String &tile, int pixels) const; // -1: further away
    String get_tile_below() const { return String::chr(world_.standing_on()); } // Ben stands on it
    // Per person who strolls: character of the tile, x, y, facing, 1 if moving.
    PackedInt32Array get_walkers() const;
    Vector2i find_tile(const String &tile) const; // the first one, or (-1, -1)

    Vector2 get_player_position() const; // the feet
    int get_player_facing() const;
    bool is_player_moving() const;
    int get_player_state() const;        // STATE_*
    int get_player_timer() const;        // steps in this state
    Vector2 get_player_direction() const;
    int get_player_health() const;
    int get_player_max_health() const { return bf::kPlayerHealth; }
    bool is_player_safe() const;         // was just hit and cannot be hit again yet
    float get_player_progress() const;   // 0 to 1 through a roll, the Counter stance, the Bash or a special
    float get_charge() const;            // 0 to 1
    float get_hitch_ready() const;       // 0 to 1
    Vector2 get_hook_position() const;

    int get_swing() const;               // 0-2 the combo, 3 heavy
    float get_swing_phase() const;       // 0-1 windup, 1-2 hitting, 2-3 recovering
    int get_swing_reach() const;
    float get_swing_arc() const;         // radians to each side of the direction

    // Per enemy: id, kind, x, y, state, direction x, y, health (0-1), progress of the state (0-1), and for a root
    // of the Rootmother: its length, steps it has been burning (0: not), and in ENEMY_WINDUP 1 once it no longer
    // follows Ben, else which way it sweeps back (1: clockwise). A root's progress in ENEMY_SWEEP is 1 once it swings.
    PackedFloat32Array get_enemies() const;
    // Per shot: id, x, y, direction x, y, 1 if it was batted back, 1 if it is a water snail's jet (else a seed).
    PackedFloat32Array get_shots() const;
    // Per thing on the floor: id, LOOT_* (or LOOT_COUNT + FOOD_* from a chest), x, y, steps it has been there.
    PackedInt32Array get_pickups() const;
    // What happened in the last step. Per event: EVENT_*, x, y, value.
    PackedInt32Array get_events() const;
    int get_enemy_radius(int kind) const;
    int get_burst_reach() const { return bf::kBurstReach; }
    Vector2i get_boss() const;   // the Rootmother's progress marks left and at first; 0, 0: no Rootmother
    // The Miller: health left and at first; 0, 0: no Miller. Whether his sluice is open (the second half).
    Vector2i get_miller() const;
    bool is_flooded() const;
    // x1, y1, x2, y2 (the water runs from 1 to 2), share of its time left; per furrow.
    PackedFloat32Array get_furrows() const;
    Vector2 get_current(const Vector2 &at) const; // pixels per second the water carries what stands there
    bool is_player_wet() const { return world_.player().wet; }
    Vector2 get_landing() const; // swinging under a beam: where he comes down; zero otherwise
    float get_sweep_arc() const; // radians a root turns when it sweeps back
    int get_lash_width() const { return bf::kPlayerRadius + bf::kLashWidth; } // from the line of a lash: what hurts

    int get_room() const { return world_.setup().room; } // 0: no room of the cellar
    bool is_mill() const { return world_.setup().dungeon == bf::Dungeon::Mill; } // a room of the Drowned Mill
    bool is_raid() const { return world_.setup().raid; } // a night raid on the field
    int get_depth() const { return world_.setup().depth; } // floor of the cellar, from 0
    int get_room_count() const { return bf::floor_spec(world_.setup().depth, world_.setup().dungeon).rooms; } // of this floor
    int get_room_waves() const; // of this room; 0: what waits in it, then it is clear
    // The map of a room (from 1) of a floor (from 0) in the fixed order, without ".txt"; empty if there is no such
    // room. A run that shuffles its rooms asks FarmSim.get_first_map and get_next_map.
    static String get_room_map(int depth, int room, bool mill);
    // Behind the door of this room: its map, and what waits there as a count per ENEMY_* kind (roots: those in the
    // floor; the Rootmother: 1). Both empty if there is no door.
    String get_next_map() const;
    PackedInt32Array get_next_room() const;
    bool is_next_chest() const; // the next room has a chest (the last of a floor)
    int get_chest(int kind) const; // LOOT_*: what the chest in the last room holds on this floor
    int get_floor_count() const { return bf::floor_count(world_.setup().dungeon); } // of this dungeon
    bool is_room_clear() const { return world_.room_clear(); }
    int get_food(int kind) const; // FOOD_*
    int get_loot(int kind) const; // LOOT_*
    bool is_spiced() const { return world_.setup().spiced; }
    bool is_oiled() const { return world_.setup().oiled; } // until an oiled strike sets a root alight

    int get_wave() const { return world_.wave(); }
    int get_enemies_left() const { return world_.enemies_left(); }
    void spawn_crowd(int count); // for measuring; ends the waves
    void fill_power();           // debug: the special's bar is full

    String get_replay() const; // everything since load_map

protected:
    static void _bind_methods();

private:
    const bf::Swing &swing() const; // the one he swings now

    bf::World world_;
    bf::Replay recording_;
};

} // namespace godot
