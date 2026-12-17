#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "combat.h"
#include "rng.h"
#include "tile_map.h"
#include "vec.h"

namespace bf {

// The simulation advances in fixed steps of 1/60 s and uses integers only, so the same input
// and seed give the same result on Windows and Android.
inline constexpr int kAxisMax = kUnit; // a stick pushed all the way

// The part of the player that collides with walls: a box around the feet.
inline constexpr int kBodyHalfWidth = px(5);
inline constexpr int kBodyHeight = px(6); // upwards from the feet

enum class Facing : std::uint8_t { Down, Up, Left, Right };

// Buttons that are held down.
inline constexpr int kAttack = 1;
inline constexpr int kDodge = 2;
inline constexpr int kHitch = 4;

struct Input {
    int x = 0; // -kAxisMax..kAxisMax, right is positive
    int y = 0; // down is positive
    int aim_x = 0; // right stick or mouse; 0, 0: aim where Ben walks or looks
    int aim_y = 0;
    int buttons = 0;

    bool operator==(const Input &) const = default;
};

enum class PlayerState : std::uint8_t { Walk, Swing, Charge, Dodge, Hurt, Hitch, Fly, Dead };

struct Player {
    int x = 0; // feet, in sub-pixels
    int y = 0;
    Facing facing = Facing::Down;
    bool moving = false;
    PlayerState state = PlayerState::Walk;
    int timer = 0;     // steps in this state
    Vec dir{0, kUnit}; // where he aims, swings, rolls
    int health = kPlayerHealth;
    int swing = 0;     // index into kSwings
    int combo_window = 0;
    int safe = 0;      // steps in which he cannot be hit
    int dodge_pause = 0;
    int hitch_pause = 0;
    Vec knock;
    Vec hook;          // end of the rope, while state is Hitch or Fly
    int hooked = 0;    // enemy id, 0: nobody

    bool operator==(const Player &) const = default;
    Vec pos() const { return {x, y}; }
};

enum class EnemyState : std::uint8_t { Emerge, Chase, Windup, Act, Recover, Stagger, Stunned, Hooked };

struct Enemy {
    int id = 0;
    EnemyKind kind = EnemyKind::Turnip;
    int x = 0; // feet
    int y = 0;
    EnemyState state = EnemyState::Emerge;
    int timer = 0; // steps in this state
    Vec dir{0, kUnit};
    Vec knock;
    int health = 0;
    int poise_lost = 0;
    int pause = 0;      // until the next attack
    int last_swing = 0; // the swing that hit it last: one swing hits once
    int shoved = 0;     // steps until a rolling cask can hit it again

    Vec pos() const { return {x, y}; }
};

struct Shot {
    int id = 0;
    int x = 0;
    int y = 0;
    Vec velocity;
    int steps = 0;
    bool reflected = false; // now flies for Ben

    Vec pos() const { return {x, y}; }
};

// What happened in a step, for pictures, sounds and vibration.
enum class EventType : std::uint8_t {
    Swing,      // value: index into kSwings
    Hit,        // value: damage
    Kill,       // value: kind
    PlayerHurt, // value: damage
    PlayerDead,
    Dodge,
    ChargeReady,
    Shoot,
    Reflect,
    Slam,       // a cask ran into a wall
    Throw,      // the rope flies
    Hook,       // and has caught something
    Stagger,
    WaveStart,  // value: number
    WaveClear,  // value: number
};

struct Event {
    EventType type;
    int x;
    int y;
    int value = 0;
};

class World {
public:
    // Returns an empty string or the problem in the map text. On success everything starts
    // over: the player stands on the map's start tile. A map with gates ('e') sends waves.
    std::string load_map(std::string_view text, std::uint64_t seed = 1);
    void step(Input input);

    const TileMap &map() const { return map_; }
    const Player &player() const { return player_; }
    const std::vector<Enemy> &enemies() const { return enemies_; }
    const std::vector<Shot> &shots() const { return shots_; }
    const std::vector<Event> &events() const { return events_; } // of the last step
    int wave() const { return wave_; }
    int enemies_left() const { return static_cast<int>(enemies_.size() + to_spawn_.size()); }
    // True if a tile of this kind is at most `pixels` away from the player's feet.
    bool near_tile(char tile, int pixels) const;
    // A number that differs when anything in the world differs.
    std::uint64_t checksum() const;

    int spawn(EnemyKind kind, int x, int y); // sub-pixels; returns the id
    void spawn_crowd(int count);             // for measuring: at the gates, all kinds
    void stop_waves() { waves_ = false; }

private:
    // player.cpp
    void step_player(const Input &input);
    void walk(Vec move, int speed);
    bool try_dodge(Vec move);
    bool try_swing(const Input &input, Vec move);
    bool try_hitch(const Input &input, Vec move);
    void start_swing(int index, const Input &input, Vec move);
    void step_swing(const Input &input, Vec move);
    void apply_swing(const Swing &swing);
    void step_hook();
    void step_fly();
    void end_hitch();
    void set_player_state(PlayerState state);
    Vec aim(const Input &input, Vec move) const;
    Vec aim_help(Vec dir, int range, int cos_limit) const;
    void hurt_player(int damage, Vec push);

    // enemy.cpp
    void step_enemies();
    void step_enemy(Enemy &enemy);
    void chase(Enemy &enemy, Vec to_player, int distance);
    void act(Enemy &enemy, Vec to_player, int distance);
    void separate();
    void hit_enemy(Enemy &enemy, int damage, int poise, Vec knock);
    void set_enemy_state(Enemy &enemy, EnemyState state);
    void remove_dead();
    Enemy *find_enemy(int id);
    void shoot(const Enemy &enemy);
    void step_shots();
    void step_waves();

    // world.cpp
    // All return false if a wall stopped the movement.
    bool move_x(int &x, int y, int dx, int half_width, int height) const;
    bool move_y(int x, int &y, int dy, int half_width, int height) const;
    bool move_player(Vec by);
    bool move_enemy(Enemy &enemy, Vec by) const;
    void event(EventType type, Vec at, int value = 0) { events_.push_back({type, at.x, at.y, value}); }
    void freeze(int steps);

    TileMap map_;
    Player player_;
    std::vector<Enemy> enemies_;
    std::vector<Shot> shots_;
    std::vector<Event> events_;
    Rng rng_;
    int next_id_ = 1;
    int swings_ = 0; // counts swings, so each hits an enemy once
    int freeze_ = 0; // hit stop: the world stands still
    int held_ = 0;   // buttons of the step before
    int attack_buffer_ = 0;
    int dodge_buffer_ = 0;
    int hitch_buffer_ = 0;

    bool waves_ = false;
    int wave_ = 0;
    int wave_timer_ = 0;
    bool wave_cleared_ = true;
    std::vector<Vec> gates_;
    std::vector<EnemyKind> to_spawn_;
};

} // namespace bf
