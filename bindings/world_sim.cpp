#include "world_sim.h"

#include <godot_cpp/core/class_db.hpp>

#include <algorithm>
#include <cmath>

#include "convert.h"
#include "farm.h"

namespace godot {

namespace {

constexpr int kEnemyStride = 17;
constexpr int kShotStride = 7;
constexpr int kEventStride = 4;
constexpr int kPickupStride = 5;
constexpr std::size_t kMaxRecording = 60 * 60 * 30; // half an hour

float pixels(int sub) { return static_cast<float>(sub) / bf::kSub; }
Vector2 pixels(bf::Vec v) { return {pixels(v.x), pixels(v.y)}; }
int axis(real_t value) { return static_cast<int>(std::lround(value * bf::kAxisMax)); }

float share(int part, int whole) {
    return whole <= 0 ? 1.0f : std::clamp(static_cast<float>(part) / static_cast<float>(whole), 0.0f, 1.0f);
}

} // namespace

String WorldSim::load_map(const String &text, int64_t seed) { return load(text, seed, {}); }

String WorldSim::load_training(const String &text, int64_t seed, int level, int held, int skill, int practice, int oil,
                               const PackedInt32Array &slots, const PackedInt32Array &variants, bool special, bool second,
                               bool ember) {
    bf::Setup setup;
    setup.weapon = level;
    setup.held = static_cast<bf::Weapon>(std::clamp(held, 0, bf::kWeaponCount - 1));
    setup.skill = static_cast<bf::Skill>(std::clamp(skill, 0, bf::kSkillCount - 1));
    setup.practice = std::clamp(practice, 0, bf::kWaveKinds);
    setup.food[static_cast<std::size_t>(bf::Food::Oil)] = std::clamp(oil, 0, bf::kOilCharges);
    for (int64_t i = 0; i < std::min<int64_t>(slots.size(), bf::kSlots); ++i) {
        setup.slots[static_cast<std::size_t>(i)] = static_cast<bf::Active>(std::clamp(slots[i], 0, bf::kActiveCount - 1));
    }
    const auto variant = [&variants](int64_t i) {
        return i < variants.size() ? static_cast<bf::Variant>(std::clamp(variants[i], 0, bf::kVariantCount - 1)) : bf::Variant::None;
    };
    setup.skill_variant = variant(0);
    for (int i = 1; i < bf::kActiveCount; ++i) setup.variants[static_cast<std::size_t>(i)] = variant(i);
    setup.special = special;
    setup.second = second;
    setup.ember = ember;
    return load(text, seed, setup);
}

bool WorldSim::is_hammer_away() const {
    return world_.special_is(bf::Weapon::Hammer, true) && world_.player().timer >= bf::kThrowWindup;
}

int WorldSim::get_slot(int slot) const {
    return slot < 0 || slot >= bf::kSlots ? 0 : static_cast<int>(world_.setup().slots[static_cast<std::size_t>(slot)]);
}

float WorldSim::get_slot_ready(int slot) const {
    const int move = get_slot(slot);
    if (move == 0) return 0.0f;
    return 1.0f - share(world_.player().pauses[static_cast<std::size_t>(slot)], bf::kActivePauses[static_cast<std::size_t>(move)]);
}

int WorldSim::get_variant(int active) const {
    return active <= 0 || active >= bf::kActiveCount ? 0 : static_cast<int>(world_.setup().variant(static_cast<bf::Active>(active)));
}

float WorldSim::get_thorns() const { return share(world_.player().thorns, bf::kThornSteps); }

float WorldSim::get_power() const { return has_special() ? share(world_.player().power, bf::kPowerFull) : 0.0f; }

PackedFloat32Array WorldSim::get_sprouts() const {
    PackedFloat32Array out;
    for (const bf::Sprout &s : world_.sprouts()) {
        out.push_back(pixels(s.x));
        out.push_back(pixels(s.y));
        out.push_back(share(s.steps, bf::kSproutGrow));
        out.push_back(1.0f - share(s.steps, s.life));
        out.push_back(s.bite == 0 && s.steps >= bf::kSproutGrow ? 1.0f : 0.0f);
    }
    return out;
}

PackedFloat32Array WorldSim::get_clouds() const {
    PackedFloat32Array out;
    for (const bf::Cloud &c : world_.clouds()) {
        out.push_back(pixels(c.x));
        out.push_back(pixels(c.y));
        out.push_back(share(c.steps, c.life));
        out.push_back(static_cast<float>(c.reach));
    }
    return out;
}

int WorldSim::get_chest(int kind) const {
    if (kind < 0 || kind >= bf::kLootCount) return 0;
    return bf::chest(static_cast<bf::Loot>(kind), world_.setup().depth, world_.setup().dungeon);
}

int WorldSim::get_room_waves() const {
    const bf::Room *room = world_.room();
    return room ? room->waves : 0;
}

String WorldSim::get_room_map(int depth, int room, bool mill) {
    const bf::Room *spec = bf::room_spec(depth, room, mill ? bf::Dungeon::Mill : bf::Dungeon::Cellar);
    return spec ? String(spec->map) : String();
}

String WorldSim::get_next_map() const {
    const bf::Setup setup = world_.setup();
    if (setup.room < 1) return {};
    return to_godot(bf::room_map(bf::next_room(setup)));
}

bool WorldSim::is_next_chest() const {
    const bf::Setup next = bf::next_room(world_.setup());
    const bf::Room *room = world_.setup().room > 0 ? bf::room_spec(next.depth, next.room, next.dungeon) : nullptr;
    return room && next.room == bf::floor_spec(next.depth, next.dungeon).rooms && !room->boss;
}

PackedInt32Array WorldSim::get_next_room() const {
    const bf::Setup setup = world_.setup();
    PackedInt32Array out;
    const bf::Setup next = bf::next_room(setup);
    const bf::Room *room = setup.room > 0 ? bf::room_spec(next.depth, next.room, next.dungeon) : nullptr;
    if (!room) return out;
    out.resize(bf::kEnemyKindCount);
    out.fill(0);
    out[static_cast<int64_t>(bf::EnemyKind::Root)] = room->roots;
    const bool mill = next.dungeon == bf::Dungeon::Mill;
    out[static_cast<int64_t>(mill ? bf::EnemyKind::Miller : bf::EnemyKind::Rootmother)] = room->boss ? 1 : 0;
    for (int i = 0; i < room->waves; ++i) {
        const bf::Wave &w = room->wave[static_cast<std::size_t>(i)];
        out[static_cast<int64_t>(bf::EnemyKind::Turnip)] += w.turnips;
        out[static_cast<int64_t>(bf::EnemyKind::Cask)] += w.casks;
        out[static_cast<int64_t>(bf::EnemyKind::Onion)] += w.onions;
        out[static_cast<int64_t>(bf::EnemyKind::Puffball)] += w.puffballs;
        out[static_cast<int64_t>(bf::EnemyKind::Spud)] += w.spuds;
        out[static_cast<int64_t>(bf::EnemyKind::Snail)] += w.snails;
    }
    return out;
}

void WorldSim::stand_below(const String &tile) {
    if (tile.length() == 1) world_.stand_below(static_cast<char>(tile[0]));
}

void WorldSim::come_from(const String &tile) {
    if (tile.length() == 1) world_.come_from(static_cast<char>(tile[0]));
}

String WorldSim::load(const String &text, int64_t seed, const bf::Setup &setup) {
    bf::Replay recording;
    recording.map = to_std(text);
    recording.seed = static_cast<std::uint64_t>(seed);
    recording.setup = setup;
    const std::string problem = world_.load_map(recording.map, recording.seed, setup);
    if (problem.empty()) recording_ = std::move(recording);
    return to_godot(problem);
}

String WorldSim::check_replay(const String &text) const {
    bf::Replay replay;
    const std::string problem = bf::parse_replay(to_std(text), replay);
    if (!problem.empty()) return to_godot(problem);
    return bf::run_replay(replay).checksum() == replay.expect ? String() : String("ends differently");
}

void WorldSim::step(const Vector2 &move, const Vector2 &aim, int buttons) {
    const bf::Input input{axis(move.x), axis(move.y), axis(aim.x), axis(aim.y), buttons};
    world_.step(input);
    if (recording_.inputs.size() < kMaxRecording) {
        recording_.inputs.push_back(input);
        recording_.expect = 0;
        if (recording_.inputs.size() == kMaxRecording) recording_.expect = world_.checksum();
    }
}

String WorldSim::get_replay() const {
    bf::Replay replay = recording_;
    if (replay.inputs.size() < kMaxRecording) replay.expect = world_.checksum();
    return to_godot(bf::format_replay(replay));
}

Vector2i WorldSim::get_map_size() const { return {world_.map().width(), world_.map().height()}; }

String WorldSim::get_tile(int x, int y) const { return String::chr(world_.map().at(x, y)); }

int WorldSim::distance_to(const String &tile, int pixels) const {
    return tile.length() == 1 ? world_.distance_to(static_cast<char>(tile[0]), pixels) : -1;
}

bool WorldSim::near_tile(const String &tile, int pixels) const { return distance_to(tile, pixels) >= 0; }

PackedInt32Array WorldSim::get_walkers() const {
    PackedInt32Array out;
    for (const bf::Walker &w : world_.walkers()) {
        for (const int value : {static_cast<int>(w.tile), w.x / bf::kSub, w.y / bf::kSub, static_cast<int>(w.facing),
                                static_cast<int>(w.moving)}) {
            out.push_back(value);
        }
    }
    return out;
}

Vector2i WorldSim::find_tile(const String &tile) const {
    for (int y = 0; y < world_.map().height(); ++y) {
        for (int x = 0; x < world_.map().width(); ++x) {
            if (get_tile(x, y) == tile) return {x, y};
        }
    }
    return {-1, -1};
}

// --- Ben -----------------------------------------------------------------------

Vector2 WorldSim::get_player_position() const { return pixels(world_.player().pos()); }
int WorldSim::get_player_facing() const { return static_cast<int>(world_.player().facing); }
bool WorldSim::is_player_moving() const { return world_.player().moving; }
int WorldSim::get_player_state() const { return static_cast<int>(world_.player().state); }
int WorldSim::get_player_timer() const { return world_.player().timer; }
Vector2 WorldSim::get_player_direction() const { return pixels(world_.player().dir); }
int WorldSim::get_player_health() const { return world_.player().health; }
bool WorldSim::is_player_safe() const { return world_.player().safe > 0; }
Vector2 WorldSim::get_hook_position() const { return pixels(world_.player().hook); }

float WorldSim::get_player_progress() const {
    const bf::Player &p = world_.player();
    const int steps = p.state == bf::PlayerState::Counter   ? world_.counter_steps()
                    : p.state == bf::PlayerState::Bash      ? bf::kBashSteps
                    : p.state == bf::PlayerState::Special   ? world_.special_steps()
                                                            : bf::kDodgeSteps;
    return share(p.timer, steps);
}

float WorldSim::get_charge() const {
    const bf::Player &p = world_.player();
    return p.state == bf::PlayerState::Charge ? share(p.timer, bf::spec(world_.setup().held).charge) : 0.0f;
}

float WorldSim::get_hitch_ready() const {
    const bf::Player &p = world_.player();
    if (p.state == bf::PlayerState::Hitch || p.state == bf::PlayerState::Fly) return 0.0f;
    return 1.0f - share(p.hitch_pause, bf::kHitchPause);
}

int WorldSim::get_swing() const { return world_.player().swing; }

const bf::Swing &WorldSim::swing() const {
    return world_.swing_spec(world_.player().swing);
}

float WorldSim::get_swing_phase() const {
    const bf::Swing &s = swing();
    const int timer = world_.player().timer;
    if (timer <= s.windup) return share(timer, s.windup);
    if (timer <= s.windup + s.active) return 1.0f + share(timer - s.windup, s.active);
    return 2.0f + share(timer - s.windup - s.active, s.recover);
}

int WorldSim::get_swing_reach() const { return swing().reach; }

float WorldSim::get_swing_arc() const { return std::acos(static_cast<float>(swing().cos_arc) / bf::kUnit); }

// --- Others --------------------------------------------------------------------

PackedFloat32Array WorldSim::get_enemies() const {
    PackedFloat32Array out;
    out.resize(static_cast<int64_t>(world_.enemies().size()) * kEnemyStride);
    float *at = out.ptrw();
    for (const bf::Enemy &e : world_.enemies()) {
        const Vector2 dir = pixels(e.dir);
        *at++ = static_cast<float>(e.id);
        *at++ = static_cast<float>(e.kind);
        *at++ = pixels(e.x);
        *at++ = pixels(e.y);
        *at++ = static_cast<float>(e.state);
        *at++ = dir.x;
        *at++ = dir.y;
        *at++ = share(e.health, e.max_health);
        *at++ = share(e.timer, world_.state_steps(e));
        *at++ = pixels(e.length);
        *at++ = static_cast<float>(e.kind == bf::EnemyKind::Stone ? e.turn : e.fire); // a stone: 1 if a frame will jam it
        // The last steps of a windup, when it no longer turns after Ben: a root's lash, or any other attack (then
        // the sword's blow breaks it off, and a roll is due).
        const int aim = e.kind == bf::EnemyKind::Stone ? bf::kHeaveAim : bf::spec(e.kind).anchored ? bf::kLashAim : bf::kAimLockSteps;
        const bool locked = e.state == bf::EnemyState::Windup && world_.state_steps(e) - e.timer < aim;
        *at++ = static_cast<float>(e.state == bf::EnemyState::Windup ? (locked ? 1 : 0) : e.turn);
        const bool aiming_root = e.kind == bf::EnemyKind::Root && e.state == bf::EnemyState::Windup;
        // A grindstone: the Miller's feet, where its chain is held, and where it will stop (or has stopped).
        const bf::Enemy *owner = e.kind == bf::EnemyKind::Stone ? world_.owner_of(e) : nullptr;
        const bf::Vec fire = owner ? owner->pos() : aiming_root ? world_.lash_brazier(e) : e.fire_origin;
        const bf::Vec point = e.kind == bf::EnemyKind::Rootmother ? world_.body_point(e, {}) :
                              owner ? owner->pos() + bf::Vec{0, bf::px(bf::kStoneAhead)} + bf::with_length(e.dir, e.reach) :
                              aiming_root ? world_.root_crossing(e) : e.knot;
        *at++ = pixels(fire.x);
        *at++ = pixels(fire.y);
        *at++ = pixels(point.x);
        *at++ = pixels(point.y);
        *at++ = share(e.bleed, bf::kBleedSteps); // more than one with a deep wound
    }
    return out;
}

PackedFloat32Array WorldSim::get_shots() const {
    PackedFloat32Array out;
    out.resize(static_cast<int64_t>(world_.shots().size()) * kShotStride);
    float *at = out.ptrw();
    for (const bf::Shot &s : world_.shots()) {
        const Vector2 dir = pixels(bf::with_length(s.velocity, bf::kUnit));
        *at++ = static_cast<float>(s.id);
        *at++ = pixels(s.x);
        *at++ = pixels(s.y);
        *at++ = dir.x;
        *at++ = dir.y;
        *at++ = s.reflected ? 1.0f : 0.0f;
        *at++ = s.from == bf::EnemyKind::Snail ? 1.0f : 0.0f;
    }
    return out;
}

PackedInt32Array WorldSim::get_pickups() const {
    PackedInt32Array out;
    out.resize(static_cast<int64_t>(world_.pickups().size()) * kPickupStride);
    int32_t *at = out.ptrw();
    for (const bf::Pickup &p : world_.pickups()) {
        *at++ = p.id;
        *at++ = p.food >= 0 ? bf::kLootCount + p.food : static_cast<int32_t>(p.kind);
        *at++ = p.x / bf::kSub;
        *at++ = p.y / bf::kSub;
        *at++ = p.steps;
    }
    return out;
}

int WorldSim::get_food(int kind) const {
    return kind >= 0 && kind < bf::kFoodCount ? world_.setup().food[static_cast<std::size_t>(kind)] : 0;
}

int WorldSim::get_loot(int kind) const {
    return kind >= 0 && kind < bf::kLootCount ? world_.setup().loot[static_cast<std::size_t>(kind)] : 0;
}

PackedInt32Array WorldSim::get_events() const {
    PackedInt32Array out;
    out.resize(static_cast<int64_t>(world_.events().size()) * kEventStride);
    int32_t *at = out.ptrw();
    for (const bf::Event &e : world_.events()) {
        *at++ = static_cast<int32_t>(e.type);
        *at++ = e.x / bf::kSub;
        *at++ = e.y / bf::kSub;
        *at++ = e.value;
    }
    return out;
}

Vector2i WorldSim::get_boss() const {
    const bf::Enemy *mother = world_.rootmother();
    return mother ? Vector2i(mother->health, mother->max_health) : Vector2i();
}

Vector2i WorldSim::get_miller() const {
    const bf::Enemy *m = world_.miller();
    return m ? Vector2i(m->health, m->max_health) : Vector2i();
}

bool WorldSim::is_flooded() const {
    const bf::Enemy *m = world_.miller();
    return m && world_.flooded(*m);
}

PackedFloat32Array WorldSim::get_furrows() const {
    PackedFloat32Array out;
    for (const bf::Furrow &f : world_.furrows()) {
        const Vector2 from = pixels(f.from);
        const Vector2 to = pixels(f.to);
        for (const float value : {from.x, from.y, to.x, to.y, share(f.steps, f.life)}) out.push_back(value);
    }
    return out;
}

Vector2 WorldSim::get_current(const Vector2 &at) const {
    const bf::Vec c = world_.current_at({static_cast<int>(at.x * bf::kSub), static_cast<int>(at.y * bf::kSub)});
    return pixels(c) * static_cast<float>(bf::kStepsPerSecond);
}

Vector2 WorldSim::get_landing() const { return pixels(world_.player().land); }

float WorldSim::get_sweep_arc() const {
    return static_cast<float>(bf::kSweepSteps) * std::atan2(static_cast<float>(bf::kSweepSin), static_cast<float>(bf::kSweepCos));
}

int WorldSim::get_enemy_radius(int kind) const {
    return kind >= 0 && kind < bf::kEnemyKindCount ? bf::spec(static_cast<bf::EnemyKind>(kind)).radius : 0;
}

void WorldSim::spawn_crowd(int count) {
    world_.stop_waves();
    world_.spawn_crowd(std::clamp(count, 0, 200));
    // This is not an input, so a replay cannot repeat it.
    recording_.inputs.clear();
}

void WorldSim::fill_power() {
    world_.fill_power();
    recording_.inputs.clear(); // not an input either
}

#define BIND(method, ...) ClassDB::bind_method(D_METHOD(#method, ##__VA_ARGS__), &WorldSim::method)
#define BIND_NUMBER(name, value) ClassDB::bind_integer_constant(get_class_static(), StringName(), #name, static_cast<int64_t>(value))

void WorldSim::_bind_methods() {
    BIND(load_map, "text", "seed");
    ClassDB::bind_method(D_METHOD("load_training", "text", "seed", "level", "held", "skill", "practice", "oil", "slots", "variants",
                                  "special", "second", "ember"),
                         &WorldSim::load_training, DEFVAL(0), DEFVAL(0), DEFVAL(0), DEFVAL(PackedInt32Array()),
                         DEFVAL(PackedInt32Array()), DEFVAL(true), DEFVAL(false), DEFVAL(false));
    BIND(get_weapon);
    BIND(get_skill);
    BIND(get_active);
    BIND(get_active_ready);
    BIND(get_slot, "slot");
    BIND(get_slot_ready, "slot");
    BIND(get_variant, "active");
    BIND(get_skill_variant);
    BIND(get_thorns);
    BIND(has_special);
    BIND(is_second_special);
    BIND(is_hammer_away);
    BIND(get_thrown_hammer);
    BIND(get_power);
    BIND(is_special_ready);
    BIND(get_run_mastery);
    BIND(get_sprouts);
    BIND(get_run_xp);
    BIND(get_clouds);
    BIND(get_spore_reach);
    BIND(is_guarding);
    BIND(get_last_hurt_by);
    BIND(get_next_room);
    BIND(get_next_map);
    BIND(is_next_chest);
    BIND(get_floor_count);
    ClassDB::bind_static_method(get_class_static(), D_METHOD("get_room_map", "depth", "room", "mill"),
                                &WorldSim::get_room_map, DEFVAL(false));
    BIND(is_mill);
    BIND(get_chest, "kind");
    BIND(stand_below, "tile");
    BIND(come_from, "tile");
    BIND(distance_to, "tile", "pixels");
    BIND(get_tile_below);
    BIND(get_walkers);
    BIND(get_depth);
    BIND(is_raid);
    BIND(find_tile, "tile");
    BIND(get_pickups);
    BIND(get_room);
    BIND(get_room_count);
    BIND(get_room_waves);
    BIND(is_room_clear);
    BIND(get_food, "kind");
    BIND(get_loot, "kind");
    BIND(is_spiced);
    BIND(is_oiled);
    BIND(check_replay, "text");
    BIND(step, "move", "aim", "buttons");
    BIND(get_map_size);
    BIND(get_tile, "x", "y");
    BIND(near_tile, "tile", "pixels");
    BIND(get_player_position);
    BIND(get_player_facing);
    BIND(is_player_moving);
    BIND(get_player_state);
    BIND(get_player_timer);
    BIND(get_player_direction);
    BIND(get_player_health);
    BIND(get_player_max_health);
    BIND(is_player_safe);
    BIND(get_player_progress);
    BIND(get_charge);
    BIND(get_hitch_ready);
    BIND(get_hook_position);
    BIND(get_swing);
    BIND(get_swing_phase);
    BIND(get_swing_reach);
    BIND(get_swing_arc);
    BIND(get_enemies);
    BIND(get_shots);
    BIND(get_events);
    BIND(get_enemy_radius, "kind");
    BIND(get_burst_reach);
    BIND(get_boss);
    BIND(get_miller);
    BIND(is_flooded);
    BIND(get_furrows);
    BIND(get_current, "at");
    BIND(is_player_wet);
    BIND(get_landing);
    BIND(get_sweep_arc);
    BIND(get_lash_width);
    BIND(get_wave);
    BIND(get_enemies_left);
    BIND(spawn_crowd, "count");
    BIND(fill_power);
    BIND(get_replay);

    BIND_NUMBER(ENEMY_STRIDE, kEnemyStride);
    BIND_NUMBER(SHOT_STRIDE, kShotStride);
    BIND_NUMBER(EVENT_STRIDE, kEventStride);

    BIND_NUMBER(PICKUP_STRIDE, kPickupStride);
    BIND_NUMBER(LOOT_ORE, bf::Loot::Ore);
    BIND_NUMBER(LOOT_COMPOST, bf::Loot::Compost);
    BIND_NUMBER(LOOT_COUNT, bf::kLootCount);
    BIND_NUMBER(FOOD_CARROT, bf::Food::Carrot);
    BIND_NUMBER(FOOD_PEPPER, bf::Food::Pepper);
    BIND_NUMBER(FOOD_OIL, bf::Food::Oil);
    BIND_NUMBER(FOOD_HEALTH_POTION, bf::Food::HealthPotion);
    BIND_NUMBER(POTION_HEAL, bf::kPotionHeal);
    BIND_NUMBER(BUTTON_EAT_CARROT, bf::kEatCarrot);
    BIND_NUMBER(BUTTON_EAT_PEPPER, bf::kEatPepper);
    BIND_NUMBER(BUTTON_OIL_BLADE, bf::kOilBlade);
    BIND_NUMBER(BUTTON_DRINK_POTION, bf::kDrinkPotion);

    BIND_NUMBER(BUTTON_ATTACK, bf::kAttack);
    BIND_NUMBER(BUTTON_DODGE, bf::kDodge);
    BIND_NUMBER(BUTTON_HITCH, bf::kHitch);

    BIND_NUMBER(FACING_DOWN, bf::Facing::Down);
    BIND_NUMBER(FACING_UP, bf::Facing::Up);
    BIND_NUMBER(FACING_LEFT, bf::Facing::Left);
    BIND_NUMBER(FACING_RIGHT, bf::Facing::Right);

    BIND_NUMBER(STATE_WALK, bf::PlayerState::Walk);
    BIND_NUMBER(STATE_SWING, bf::PlayerState::Swing);
    BIND_NUMBER(STATE_CHARGE, bf::PlayerState::Charge);
    BIND_NUMBER(STATE_DODGE, bf::PlayerState::Dodge);
    BIND_NUMBER(STATE_HURT, bf::PlayerState::Hurt);
    BIND_NUMBER(STATE_HITCH, bf::PlayerState::Hitch);
    BIND_NUMBER(STATE_FLY, bf::PlayerState::Fly);
    BIND_NUMBER(STATE_DEAD, bf::PlayerState::Dead);
    BIND_NUMBER(STATE_COUNTER, bf::PlayerState::Counter);
    BIND_NUMBER(STATE_BASH, bf::PlayerState::Bash);
    BIND_NUMBER(STATE_SPECIAL, bf::PlayerState::Special);
    BIND_NUMBER(BUTTON_ACTIVE, bf::kActive);
    BIND_NUMBER(ACTIVE_NONE, bf::Active::None);
    BIND_NUMBER(ACTIVE_COUNTER, bf::Active::Counter);
    BIND_NUMBER(ACTIVE_BASH, bf::Active::Bash);
    BIND_NUMBER(ACTIVE_SPORES, bf::Active::Spores);
    BIND_NUMBER(ACTIVE_BLEED, bf::Active::Bleed);
    BIND_NUMBER(ACTIVE_THORNS, bf::Active::Thorns);
    BIND_NUMBER(ACTIVE_SEEDLING, bf::Active::Seedling);
    BIND_NUMBER(SLOTS, bf::kSlots);
    BIND_NUMBER(BUTTON_L1, bf::kSlotButtons[1]);
    BIND_NUMBER(BUTTON_L2, bf::kSlotButtons[2]);
    BIND_NUMBER(VARIANT_NONE, bf::Variant::None);
    BIND_NUMBER(VARIANT_A, bf::Variant::A);
    BIND_NUMBER(VARIANT_B, bf::Variant::B);
    BIND_NUMBER(SPROUT_STRIDE, 5);
    BIND_NUMBER(CLOUD_STRIDE, 4);
    BIND_NUMBER(ACTIVE_COUNT, bf::kActiveCount);

    BIND_NUMBER(ENEMY_TURNIP, bf::EnemyKind::Turnip);
    BIND_NUMBER(ENEMY_CASK, bf::EnemyKind::Cask);
    BIND_NUMBER(ENEMY_ONION, bf::EnemyKind::Onion);
    BIND_NUMBER(ENEMY_PUFFBALL, bf::EnemyKind::Puffball);
    BIND_NUMBER(ENEMY_SPUD, bf::EnemyKind::Spud);
    BIND_NUMBER(ENEMY_ROOT, bf::EnemyKind::Root);
    BIND_NUMBER(ENEMY_ROOTMOTHER, bf::EnemyKind::Rootmother);
    BIND_NUMBER(ENEMY_SNAG, bf::EnemyKind::Snag);
    BIND_NUMBER(ENEMY_MILLER, bf::EnemyKind::Miller);
    BIND_NUMBER(ENEMY_STONE, bf::EnemyKind::Stone);
    BIND_NUMBER(ENEMY_SNAIL, bf::EnemyKind::Snail);
    BIND_NUMBER(WAVE_KINDS, bf::kWaveKinds);

    BIND_NUMBER(ENEMY_EMERGE, bf::EnemyState::Emerge);
    BIND_NUMBER(ENEMY_CHASE, bf::EnemyState::Chase);
    BIND_NUMBER(ENEMY_WINDUP, bf::EnemyState::Windup);
    BIND_NUMBER(ENEMY_ACT, bf::EnemyState::Act);
    BIND_NUMBER(ENEMY_RECOVER, bf::EnemyState::Recover);
    BIND_NUMBER(ENEMY_STAGGER, bf::EnemyState::Stagger);
    BIND_NUMBER(ENEMY_STUNNED, bf::EnemyState::Stunned);
    BIND_NUMBER(ENEMY_HOOKED, bf::EnemyState::Hooked);
    BIND_NUMBER(ENEMY_ROOTED, bf::EnemyState::Rooted);
    BIND_NUMBER(ENEMY_SWEEP, bf::EnemyState::Sweep);
    BIND_NUMBER(ENEMY_REGROW, bf::EnemyState::Regrow);
    BIND_NUMBER(ENEMY_PINNED, bf::EnemyState::Pinned);
    BIND_NUMBER(ENEMY_TANGLED, bf::EnemyState::Tangled);
    BIND_NUMBER(ENEMY_BURIED, bf::EnemyState::Buried);
    BIND_NUMBER(ENEMY_UPROOTING, bf::EnemyState::Uprooting);
    BIND_NUMBER(ENEMY_UPROOTED, bf::EnemyState::Uprooted);

    BIND_NUMBER(EVENT_SWING, bf::EventType::Swing);
    BIND_NUMBER(EVENT_HIT, bf::EventType::Hit);
    BIND_NUMBER(EVENT_KILL, bf::EventType::Kill);
    BIND_NUMBER(EVENT_PLAYER_HURT, bf::EventType::PlayerHurt);
    BIND_NUMBER(EVENT_PLAYER_DEAD, bf::EventType::PlayerDead);
    BIND_NUMBER(EVENT_DODGE, bf::EventType::Dodge);
    BIND_NUMBER(EVENT_CHARGE_READY, bf::EventType::ChargeReady);
    BIND_NUMBER(EVENT_SHOOT, bf::EventType::Shoot);
    BIND_NUMBER(EVENT_REFLECT, bf::EventType::Reflect);
    BIND_NUMBER(EVENT_SLAM, bf::EventType::Slam);
    BIND_NUMBER(EVENT_THROW, bf::EventType::Throw);
    BIND_NUMBER(EVENT_HOOK, bf::EventType::Hook);
    BIND_NUMBER(EVENT_STAGGER, bf::EventType::Stagger);
    BIND_NUMBER(EVENT_WAVE_START, bf::EventType::WaveStart);
    BIND_NUMBER(EVENT_WAVE_CLEAR, bf::EventType::WaveClear);
    BIND_NUMBER(EVENT_ROOM_CLEAR, bf::EventType::RoomClear);
    BIND_NUMBER(EVENT_PICKUP, bf::EventType::Pickup);
    BIND_NUMBER(EVENT_EAT, bf::EventType::Eat);
    BIND_NUMBER(EVENT_BURST, bf::EventType::Burst);
    BIND_NUMBER(EVENT_BLOCK, bf::EventType::Block);
    BIND_NUMBER(EVENT_IMPACT, bf::EventType::Impact);
    BIND_NUMBER(EVENT_CRASH, bf::EventType::Crash);
    BIND_NUMBER(EVENT_BRACE, bf::EventType::Brace);
    BIND_NUMBER(EVENT_GUARD, bf::EventType::Guard);
    BIND_NUMBER(EVENT_ROOT, bf::EventType::Root);
    BIND_NUMBER(EVENT_RISE, bf::EventType::Rise);
    BIND_NUMBER(EVENT_LASH, bf::EventType::Lash);
    BIND_NUMBER(EVENT_IGNITE, bf::EventType::Ignite);
    BIND_NUMBER(EVENT_SEVER, bf::EventType::Sever);
    BIND_NUMBER(EVENT_REGROW, bf::EventType::Regrow);
    BIND_NUMBER(EVENT_SWEEP_START, bf::EventType::SweepStart);
    BIND_NUMBER(EVENT_FIERCE, bf::EventType::Fierce);
    BIND_NUMBER(EVENT_TANGLE, bf::EventType::Tangle);
    BIND_NUMBER(EVENT_BASKET_BREAK, bf::EventType::BasketBreak);
    BIND_NUMBER(EVENT_CRATE_BREAK, bf::EventType::CrateBreak);
    BIND_NUMBER(EVENT_FLIP, bf::EventType::Flip);
    BIND_NUMBER(EVENT_HURL, bf::EventType::Hurl);
    BIND_NUMBER(EVENT_DASH, bf::EventType::Dash);
    BIND_NUMBER(EVENT_PIN, bf::EventType::Pin);
    BIND_NUMBER(EVENT_BURN, bf::EventType::Burn);
    BIND_NUMBER(HEAVY, bf::kHeavy);
    BIND_NUMBER(EVENT_UPROOT, bf::EventType::Uproot);
    BIND_NUMBER(EVENT_SHOT_IMPACT, bf::EventType::ShotImpact);
    BIND_NUMBER(EVENT_INTERRUPT, bf::EventType::Interrupt);
    BIND_NUMBER(EVENT_COUNTER, bf::EventType::Counter);
    BIND_NUMBER(EVENT_BASH, bf::EventType::Bash);
    BIND_NUMBER(EVENT_SPORES, bf::EventType::Spores);
    BIND_NUMBER(EVENT_FIZZLE, bf::EventType::Fizzle);
    BIND_NUMBER(EVENT_BLEED, bf::EventType::Bleed);
    BIND_NUMBER(EVENT_THORNS, bf::EventType::Thorns);
    BIND_NUMBER(EVENT_SPROUT, bf::EventType::Sprout);
    BIND_NUMBER(EVENT_BITE, bf::EventType::Bite);
    BIND_NUMBER(EVENT_SPECIAL_READY, bf::EventType::SpecialReady);
    BIND_NUMBER(EVENT_SPECIAL, bf::EventType::Special);
    BIND_NUMBER(EVENT_QUAKE, bf::EventType::Quake);
    BIND_NUMBER(EVENT_VAULT, bf::EventType::Vault);
    BIND_NUMBER(EVENT_CRIT, bf::EventType::Crit);
    BIND_NUMBER(EVENT_HEAVE, bf::EventType::Heave);
    BIND_NUMBER(EVENT_ROLL, bf::EventType::Roll);
    BIND_NUMBER(EVENT_JAM, bf::EventType::Jam);
    BIND_NUMBER(EVENT_HAUL, bf::EventType::Haul);
    BIND_NUMBER(EVENT_SPLASH, bf::EventType::Splash);

    BIND_NUMBER(SKILL_NONE, bf::Skill::None);
    BIND_NUMBER(SKILL_BLADE, bf::Skill::Blade);
    BIND_NUMBER(SKILL_WARD, bf::Skill::Ward);
    BIND_NUMBER(SKILL_WILD, bf::Skill::Wild);
    BIND_NUMBER(SKILL_COUNT, bf::kSkillCount);
    BIND_NUMBER(CUT, bf::kCut);
    BIND_NUMBER(NOTCH, bf::kNotch);
    BIND_NUMBER(WIDE_CUT, bf::kWideCut);
    BIND_NUMBER(SPECIAL, bf::kSpecial);

    BIND_NUMBER(WEAPON_SCYTHE, bf::Weapon::Scythe);
    BIND_NUMBER(WEAPON_HAMMER, bf::Weapon::Hammer);
    BIND_NUMBER(WEAPON_SWORD, bf::Weapon::Sword);
    BIND_NUMBER(WEAPON_SPEAR, bf::Weapon::Spear);
    BIND_NUMBER(WEAPON_COUNT, bf::kWeaponCount);
}

} // namespace godot
