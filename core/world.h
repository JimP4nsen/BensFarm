#pragma once

#include <array>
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
inline constexpr int kEatCarrot = 8;
inline constexpr int kEatPepper = 16;
inline constexpr int kOilBlade = 32;
inline constexpr int kActive = 64; // R2
// The buttons of the three slots: R2, L1, L2.
inline constexpr std::array<int, kSlots> kSlotButtons{kActive, 128, 256};
inline constexpr int kDrinkPotion = 512;

struct Input {
    int x = 0; // -kAxisMax..kAxisMax, right is positive
    int y = 0; // down is positive
    int aim_x = 0; // right stick or mouse; 0, 0: aim where Ben walks or looks
    int aim_y = 0;
    int buttons = 0;

    bool operator==(const Input &) const = default;
};

// What Ben brings along when he enters a map.
struct Setup {
    int room = 0;   // from 1: a room of the floor of the cellar (Floor::rooms); 0: anywhere else
    int weapon = 0; // level of the weapon: Marta works on both
    int health = kPlayerHealth;
    std::array<int, kFoodCount> food{};
    bool spiced = false; // ate a pepper in this run
    std::array<int, kLootCount> loot{};
    int depth = 0; // floor of the cellar, 0 to kFloorCount - 1 (saves from before M5b: their level)
    Weapon held = Weapon::Scythe;
    Skill skill = Skill::None; // what the rope does when it lands
    int practice = 0; // training only: 1 + EnemyKind, waves of that kind alone; 0: the usual waves
    int cleared = 0;  // rooms of the cellar cleared in this run
    bool oiled = false; // the blade has pepper oil on it, until it sets a root alight
    std::uint32_t layout = 0; // 0: the rooms in the order of kFloors; otherwise shuffles the layouts (room_map)
    std::array<Active, kSlots> slots{}; // the moves on R2, L1 and L2
    int xp = 0;                   // experience gathered in this run (kXp), counted at home
    Variant skill_variant = Variant::None;          // of the rope's skill: rank 1, or rank 2 with A or B
    std::array<Variant, kActiveCount> variants{};   // of each move, by Active
    bool special = false; // he knows the special attack of the weapon he holds
    int mastery = 0;      // damage of that weapon's blows that landed in this run, counted at home
    bool crate_potion = false; // a crate has already dropped a potion in this run
    bool raid = false;    // a night raid on the field (kRaids by depth), not a room of the cellar
    Dungeon dungeon = Dungeon::Cellar; // whose floors depth and room count
    bool second = false; // a full bar makes the weapon's second special (kSecondSwings)
    bool ember = false;  // the ember rune is on his weapons (kBurnSteps)

    Variant variant(Active move) const { return variants[static_cast<std::size_t>(move)]; }

    bool operator==(const Setup &) const = default;
};

enum class PlayerState : std::uint8_t { Walk, Swing, Charge, Dodge, Hurt, Hitch, Fly, Dead, Counter, Bash, Special };

struct Player {
    int x = 0; // feet, in sub-pixels
    int y = 0;
    Facing facing = Facing::Down;
    bool moving = false;
    PlayerState state = PlayerState::Walk;
    int timer = 0;     // steps in this state
    Vec dir{0, kUnit}; // where he aims, swings, rolls
    int health = kPlayerHealth;
    int swing = 0;     // index into the swings of the weapon
    int combo_window = 0;
    int safe = 0;      // steps in which he cannot be hit
    int dodge_pause = 0;
    int hitch_pause = 0;
    Vec knock;
    Vec hook;          // end of the rope, while state is Hitch or Fly
    int hooked = 0;    // enemy id, 0: nobody
    int guard = 0;     // steps in which the next blow is stopped (Ward)
    std::array<int, kSlots> pauses{}; // until the move on R2, L1 or L2 can be used again
    Variant counter = Variant::None; // while in Counter: its variant
    Variant bash = Variant::None;    // while in Bash: its variant
    int cuts = 0;      // quick cuts still to follow the one he is making (Double cut, Riposte)
    int thorns = 0;    // steps in which whoever strikes him is pricked (Thorns)
    Variant thorn_variant = Variant::None;
    int power = 0;     // the bar of the special attack: damage of the weapon's blows, up to kPowerFull
    Vec leap;          // Vault: how far each step of the leap goes
    int crack = 0;     // Earthquake: how far the crack can run before a wall, in sub-pixels; Hammer throw: how far still
    Vec mark;          // Hammer throw: where the hammer is; Dash cut: where he set off
    bool back = false; // Hammer throw: it is on its way back
    int skewered = 0;  // Skewer: the enemy on the spear, 0: nobody yet
    Vec land;          // swinging on the rope under a beam: where he comes down; zero otherwise
    bool wet = false;  // wades in water

    bool operator==(const Player &) const = default;
    Vec pos() const { return {x, y}; }
};

// A root of the Rootmother uses them so: Chase rests beside her, Windup rises and aims, Act lashes, Recover
// lies on the floor (it can be cut only now and at the start of Sweep), Sweep trembles and swings back, Regrow
// is the stump of a root that was cut cold.
enum class EnemyState : std::uint8_t { Emerge, Chase, Windup, Act, Recover, Stagger, Stunned, Hooked, Rooted, Sweep, Regrow, Pinned, Tangled, Buried, Uprooting, Uprooted };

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
    int max_health = 0;
    int poise_lost = 0;
    int pause = 0;      // until the next attack
    int last_swing = 0; // the swing that hit it last: one swing hits once
    int shoved = 0;     // steps until a rolling cask can hit it again
    int flung = 0;      // steps in which it hurts what it crashes into (the hammer sent it flying)
    // Roots only: x, y is where it grows out of the basket, dir where it reaches.
    int owner = 0;      // the Rootmother's id
    int length = 0;     // sub-pixels from x, y to the tip
    int reach = 0;      // how long it lies once it has come down
    int fire = 0;       // steps it has been burning, 0: it does not
    int turn = 0;       // which way it sweeps back: 1 or -1
    int exposed_damage = 0; // damage to the knot or the uprooted body
    Vec fire_origin;
    Vec knot;          // where two roots crossed; only one root owns the hittable knot
    int bleed = 0;     // steps it still bleeds (Bleed)
    int hold = kRootSteps; // steps the roots hold it, while Rooted
    bool spreads = false; // and passes it on when it falls (Spreading)
    int burn = 0;      // steps it still burns (the ember rune); the roots' own fire is `fire`

    Vec pos() const { return {x, y}; }
};

// Spores (Wild): enemies in it cannot attack.
struct Cloud {
    int x = 0;
    int y = 0;
    int steps = 0; // left
    int reach = kSporeReach;
    int life = kSporeSteps; // all its steps

    Vec pos() const { return {x, y}; }
};

// The furrow a grindstone leaves: it floods, and its water runs from `from` to `to` until it drains.
struct Furrow {
    Vec from;
    Vec to;
    int steps = 0; // left
    int life = kFurrowSteps;
};

// Seedling (Wild): a sprout that bites what comes near.
struct Sprout {
    int x = 0;
    int y = 0;
    int steps = 0; // since it was planted
    int life = kSproutSteps;
    int every = kSproutEvery; // steps between two bites
    int bite = 0; // steps since the last bite

    Vec pos() const { return {x, y}; }
};

struct Shot {
    int id = 0;
    int x = 0;
    int y = 0;
    Vec velocity;
    int steps = 0;
    bool reflected = false; // now flies for Ben
    EnemyKind from = EnemyKind::Onion; // who spat it: an onion's seed, or a water snail's jet

    Vec pos() const { return {x, y}; }
};

// Lies on the floor until Ben comes close.
struct Pickup {
    int id = 0;
    Loot kind = Loot::Ore;
    int food = -1; // Food, from a chest; then kind does not count
    int x = 0;
    int y = 0;
    int steps = 0;

    Vec pos() const { return {x, y}; }
};

// Somebody who strolls along the paths of a map (tiles 5 to 9). Ben can walk through them, so nobody
// is ever in the way; they stop and look at him when he comes close.
struct Walker {
    char tile = 0;
    int x = 0; // feet, in sub-pixels
    int y = 0;
    int home_x = 0; // tile
    int home_y = 0;
    Vec target;
    int wait = 0;
    bool moving = false;
    Facing facing = Facing::Down;

    Vec pos() const { return {x, y}; }
};
// Whether a spud's lid stops a blow of this poise that pushes it this way.
bool blocks(const Enemy &enemy, int poise, Vec push);

inline constexpr int kWalkerSpeed = speed(26);
inline constexpr int kWalkerRange = 7; // tiles from home
inline constexpr int kWalkerStops = 30; // pixels from Ben

// What happened in a step, for pictures, sounds and vibration.
enum class EventType : std::uint8_t {
    Swing,      // value: index into the swings of the weapon; at the start of the windup
    Impact,     // value: the same; the first step in which the swing hits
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
    RoomClear,  // the way on is open
    Pickup,     // value: kind of loot, or kLootCount + kind of food
    Eat,        // value: kind of food
    Burst,      // a puffball
    Block,      // a spud's lid stopped the blow
    Crash,      // something the hammer sent flying hit another enemy or a wall
    Brace,      // Ward: Ben landed braced
    Guard,      // Ward: and stopped a blow
    Root,       // Wild: roots hold an enemy; value: 1 for the first in this step, which is where Ben is
    Rise,       // a root of the Rootmother rises to lash; at the root
    Lash,       // and comes down; at its tip. value 1: the Rootmother shoves instead, at her feet
    Ignite,     // a lash went through a brazier; at the brazier. value 1: an oiled strike, where it met the root
    Sever,      // a root was cut; value 1: it burned and is gone for good
    Regrow,     // a cut root is coming back
    SweepStart, // a root that lay there begins to sweep back; value: its id
    Fierce,     // the Rootmother has lost half of her roots
    Tangle,     // two roots crossed; value 1 if fire reached the knot
    BasketBreak,
    Uproot,
    ShotImpact, // at the seed, value 1 if it was reflected
    Interrupt,  // the sword struck an enemy that wound up: its attack is broken off
    Counter,    // R2, Blade: Ben stands ready; value 1: a blow fell in it and was answered (at the attacker)
    Bash,       // R2, Ward: the shove lands, in front of Ben
    Spores,     // R2, Wild: a cloud bursts, at its middle
    Fizzle,     // an enemy's attack came to nothing in the spores
    Bleed,      // Blade: a wound opens (value 0) or bleeds (value 1), at the enemy
    Thorns,     // Ward: Ben bristles (value 0, at him); value 1: they prick somebody, at them
    Sprout,     // Wild: a seed is planted, where it will grow
    Bite,       // and the sprout bites, at what it bit
    Crit,       // a blow of Ben's landed as a critical hit, at the enemy; value: its damage. Comes before its Hit
    SpecialReady, // held long enough with the bar full: letting go makes the special; value: Weapon
    Special,    // the special attack begins; value: Weapon
    Quake,      // the hammer's special strikes the floor; at the far end of the crack, value: its length in pixels
    Vault,      // the spear's special: he lands behind what he leapt over (value 1; value 0: he takes off)
    Heave,      // the Miller lifts his stone to send it; at the stone
    Roll,       // and it rolls; at the stone, value: how far it will roll, in pixels
    Jam,        // it jammed on a frame: he strains at the chain and can be hurt; at the stone
    Haul,       // he hauls it back up its furrow; at the stone
    Splash,     // Ben steps into water (value 0) or out of it (value 1); at him
    CrateBreak,
    Flip,       // the rope pulled a water snail out of the race: it lies on its back; at it
    Hurl,       // the hammer leaves his hand (value 0), turns round (1), is caught (2); at it
    Dash,       // the dash cut opens; at the place he set off from, value: how far he came in pixels
    Pin,        // the spear pinned somebody to a wall or a post; at them
    Burn,       // the ember rune: an enemy catches fire (value 0), burns (1), or water puts it out (2); at it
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
    // over: the player stands on the map's start tile. A map with gates ('e') sends waves:
    // without end in the training room, kRoomWaves in a room of the cellar.
    std::string load_map(std::string_view text, std::uint64_t seed = 1, const Setup &setup = {});
    // Puts the player in front of (below) the first tile of this kind, or whoever started there. Not part of a replay.
    void stand_below(char tile);
    // Comes in by a road: stands beside the first tile of this kind and looks away from it.
    void come_from(char tile);
    void step(Input input);

    const TileMap &map() const { return map_; }
    bool change_meadow(int x, int y, char tile) { return map_.change_meadow(x, y, tile); }
    bool player_overlaps_tile(int x, int y) const;
    const Player &player() const { return player_; }
    const std::vector<Enemy> &enemies() const { return enemies_; }
    const std::vector<Shot> &shots() const { return shots_; }
    const std::vector<Event> &events() const { return events_; } // of the last step
    const std::vector<Pickup> &pickups() const { return pickups_; }
    const std::vector<Walker> &walkers() const { return walkers_; }
    const std::vector<Cloud> &clouds() const { return clouds_; }
    const std::vector<Sprout> &sprouts() const { return sprouts_; }
    const std::vector<Furrow> &furrows() const { return furrows_; }
    // How the water carries what stands here: the race and the furrows, sub-pixels per step; zero on dry floor.
    Vec current_at(Vec at) const;
    bool in_water(Vec at) const; // the race, also under a beam, or a furrow
    // A water snail in the water, closed up: nothing hurts it, but the rope catches it.
    bool shelled(const Enemy &enemy) const;
    // The Miller, or nullptr; and whether his sluice is open (half his health is gone).
    const Enemy *miller() const;
    bool flooded(const Enemy &miller) const;
    // Where a stone sent this way from its place stops, in sub-pixels from there, and whether a frame jams it.
    int stone_reach(const Enemy &stone, Vec dir, bool *jams) const;
    // A swing of Ben's: of his weapon, or one of the skills' cuts.
    const Swing &swing_spec(int index) const { return swing_of(setup_.held, index, setup_.second); }
    int counter_steps() const; // how long the Counter stance lasts
    bool room_clear() const { return room_clear_; }
    // The special attack: whether the bar is full and he knows it, and whether holding on now makes it.
    bool special_ready() const;
    bool special_held() const;
    bool special_is(Weapon weapon, bool second) const; // the one he is making
    int special_steps() const; // how long the state Special lasts with the weapon he holds; 0 for the flurry
    // What he has now; also what he enters the next room with.
    Setup setup() const;
    int wave() const { return wave_; }
    int enemies_left() const { return static_cast<int>(enemies_.size() + to_spawn_.size()); }
    // The kind of enemy that hurt Ben last, -1 if nobody has: after a defeat, what finished him.
    int last_hurt_by() const { return last_hurt_by_; }
    // From the player's feet to the closest tile of this kind (or whoever started there) in pixels, or -1 if it is further than `pixels`.
    int distance_to(char tile, int pixels) const;
    bool near_tile(char tile, int pixels) const { return distance_to(tile, pixels) >= 0; }
    char standing_on() const; // the tile under the player
    // A number that differs when anything in the world differs.
    std::uint64_t checksum() const;
    Vec lash_brazier(const Enemy &root) const;
    Vec root_crossing(const Enemy &root) const;

    // How many steps the state it is in lasts, 0 if that is not fixed.
    int state_steps(const Enemy &enemy) const;
    // Where a root ends; anyone else's position.
    Vec tip(const Enemy &enemy) const;
    // The point of it that is closest to `from`: on the line of a root, else its position.
    Vec body_point(const Enemy &enemy, Vec from) const;
    // Whether Ben's blows hurt it now.
    bool vulnerable(const Enemy &enemy) const;
    // The Rootmother, or nullptr.
    const Enemy *rootmother() const;
    // In her final phase.
    bool fierce(const Enemy &mother) const;
    // What a root grows from: the Rootmother or a snag; nullptr once that is gone.
    const Enemy *owner_of(const Enemy &root) const;
    // Its roots lash in pairs that must cross: the Rootmother when she is fierce, and braided snags.
    bool paired(const Enemy &owner) const;
    // Strength of the enemies on this floor (Floor::level).
    int level() const;
    // The room of the cellar Ben is in, or nullptr.
    const Room *room() const {
        if (setup_.raid) return setup_.room > 0 ? &kRaids[static_cast<std::size_t>(std::min(setup_.depth, kRaidCount - 1))] : nullptr;
        return room_spec(setup_.depth, setup_.room, setup_.dungeon);
    }

    int spawn(EnemyKind kind, int x, int y); // sub-pixels; returns the id
    void spawn_crowd(int count);             // for measuring: at the gates, all kinds
    void stop_waves() { waves_ = false; }
    void fill_power() { player_.power = kPowerFull; } // for tests and debugging: the special's bar is full. Not part of a replay
    void no_crits() { crit_chance_ = 0; } // for tests that count damage exactly; the dice are not rolled then
    void drop(Loot kind, Vec at);
    void drop_food(int food, Vec at);
    struct Crate { int x, y, roll; Vec at; };
    void break_crate(const Crate &crate);

private:
    // player.cpp
    void step_player(const Input &input);
    void walk(Vec move, int speed);
    bool try_dodge(Vec move);
    bool try_swing(const Input &input, Vec move);
    bool try_hitch(const Input &input, Vec move);
    bool try_active(const Input &input, Vec move); // R2, L1, L2
    void use_move(Active move, Vec at);
    void step_bash();
    void start_special(const Input &input, Vec move);
    void step_special(Vec move);
    void step_quake();
    void step_throw(Vec move);
    void step_dash();
    void step_skewer();
    void smash_crates(Vec from, Vec to, int width); // all along a line
    // A special's blow on whoever stands on the line, once for each number of a swing.
    void strike_line(Vec from, Vec to, int width, Vec knock);
    void step_water(); // the water carries Ben and the enemies along, and Ben wades slowly
    void landed(int swing, int damage); // a blow of Ben's landed (swing: its index): mastery and the bar
    void step_clouds();
    void step_sprouts();
    void step_thorns();
    void bleed(Enemy &enemy, int steps, bool spreads);
    void ignite(Enemy &enemy, int steps);
    void step_burn(Enemy &enemy);
    Vec ahead(int pixels) const; // a point in front of Ben, up to a wall
    bool in_cloud(const Enemy &enemy) const;
    void start_swing(int index, const Input &input, Vec move);
    void step_swing(const Input &input, Vec move);
    void apply_swing(const Swing &swing);
    const WeaponSpec &weapon() const { return spec(setup_.held); }
    void start_cut(int index = kCut);
    void step_hook();
    void step_fly();
    void end_hitch(bool landed = false); // landed: the rope brought Ben and something together
    void land();                         // what the skill does then
    void set_player_state(PlayerState state);
    Vec aim(const Input &input, Vec move) const;
    // rope: only what the rope can catch.
    Vec aim_help(Vec dir, int range, int cos_limit, bool *found = nullptr, bool rope = false) const;
    // by: the kind of enemy; who: the one that struck in close combat, if any.
    void hurt_player(int damage, Vec push, EnemyKind by, Enemy *who = nullptr);
    void eat(int pressed);
    int strength(int damage) const; // with the level of the scythe and the pepper
    // By chance half as much again; rolls the dice unless nothing would be hurt (wood, a lid in the way).
    int critical(int damage, const Enemy &enemy, int poise, Vec knock);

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
    void burst(const Enemy &enemy);
    void crash(Enemy &enemy, bool free); // after it was knocked away; free: no wall stopped it
    void step_shots();
    void step_waves();
    void step_pickups();
    void clear_room();

    // boss.cpp
    void spawn_rootmother(Vec feet);
    void spawn_snags();
    void step_owner(Enemy &owner); // sends its roots, one after the other or in pairs
    void kill_snag(Enemy &snag);
    void step_rootmother(Enemy &mother);
    void step_root(Enemy &root);
    void hit_root(Enemy &root, int damage);
    bool oil_root(Enemy &root); // an oiled strike; true if it set the root alight
    void hit_rootmother(Enemy &mother, int damage);
    bool hook_rootmother(Enemy &mother);
    void rest_root(Enemy &root, const Enemy &mother);
    void lash_hits(Enemy &root);    // hurts Ben if he is on its line
    int lash_reach(const Enemy &root) const; // how far it can reach in its direction, in sub-pixels
    bool through_brazier(const Enemy &root, Vec *brazier) const;
    Enemy *find_rootmother();

    // mill.cpp
    void spawn_miller(Vec feet);
    void step_miller(Enemy &miller);
    void step_stone(Enemy &stone);
    void hit_miller(Enemy &miller, int damage);
    void stone_hits(const Enemy &stone); // hurts Ben if it rolls over him
    void step_furrows();
    void crawl(Enemy &snail, Vec to_player, int distance); // in its water, or back to it
    Vec race_gate(); // where a water snail comes up

    // world.cpp
    void step_walkers();
    void choose_way(Walker &walker);
    bool path(int x, int y) const;
    const Walker *find_walker(char tile) const;
    // All return false if a wall stopped the movement.
    bool move_x(int &x, int y, int dx, int half_width, int height) const;
    bool move_y(int x, int &y, int dy, int half_width, int height) const;
    bool move_player(Vec by);
    bool move_enemy(Enemy &enemy, Vec by) const;
    void event(EventType type, Vec at, int value = 0); // world.cpp; counts the experience of what fell
    void freeze(int steps);

    TileMap map_;
    Player player_;
    std::vector<Enemy> enemies_;
    std::vector<Shot> shots_;
    std::vector<Event> events_;
    std::vector<Pickup> pickups_;
    std::vector<Crate> crates_;
    std::vector<Walker> walkers_;
    Setup setup_; // health is in player_
    Rng rng_;
    int next_id_ = 1;
    int swings_ = 0; // counts swings, so each hits an enemy once
    int freeze_ = 0; // hit stop: the world stands still
    int held_ = 0;   // buttons of the step before
    int attack_buffer_ = 0;
    int dodge_buffer_ = 0;
    int hitch_buffer_ = 0;
    std::array<int, kSlots> slot_buffers_{};
    std::vector<Cloud> clouds_;
    std::vector<Sprout> sprouts_;
    std::vector<Furrow> furrows_;

    int crit_chance_ = kCritChance;
    int eat_pause_ = 0;
    int last_hurt_by_ = -1;
    bool room_clear_ = false;

    bool waves_ = false;
    int wave_ = 0;
    int wave_timer_ = 0;
    bool wave_cleared_ = true;
    std::vector<Vec> gates_;
    std::vector<EnemyKind> to_spawn_;
};

} // namespace bf
