#include "world.h"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <utility>

namespace bf {

namespace {

constexpr int kTile = px(kTileSize);

// Nothing may skip over a tile in one step.
static_assert(std::max({kWalkSpeed, kDodgeSpeed, kHitchSpeed, kHitchPull, kReflectedSpeed}) < kTile);

// Rounds down for negative values too.
int tile_of(int sub) {
    return sub >= 0 ? sub / kTile : -((-sub + kTile - 1) / kTile);
}

// Where somebody stands on a tile.
Vec place_on(int x, int y) {
    return {x * kTile + kTile / 2, y * kTile + kTile * 3 / 4};
}

} // namespace

std::string World::load_map(std::string_view text, std::uint64_t seed, const Setup &setup) {
    TileMap map;
    std::string problem = map.load(text);
    if (!problem.empty()) return problem;
    *this = World{};
    map_ = std::move(map);
    rng_ = Rng(seed);
    setup_ = setup;
    setup_.depth = std::clamp(setup.depth, 0, floor_count(setup.dungeon) - 1);
    setup_.room = std::clamp(setup.room, 0, floor_spec(setup_.depth, setup_.dungeon).rooms);
    setup_.practice = std::clamp(setup.practice, 0, kWaveKinds);
    player_.health = std::clamp(setup.health, 1, kPlayerHealth);
    const Vec start = place_on(map_.spawn_x(), map_.spawn_y());
    player_.x = start.x;
    player_.y = start.y;
    Rng crate_rng(seed ^ 0x4352415445ull);
    Rng stock_rng(seed ^ 0x53544f434bull); // breaking into stores does not reroll the existing supply crates
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            const char tile = map_.at(x, y);
            if (setup_.room > 0 && TileMap::dungeon_supply(tile)) {
                auto &roll = tile == '%' ? crate_rng : stock_rng;
                crates_.push_back({x, y, static_cast<int>(roll.uniform(0, 99)), place_on(x, y)});
            }
            if (tile == 'e') gates_.push_back(place_on(x, y));
            if (tile >= '5' && tile <= '9') {
                Walker walker;
                walker.tile = tile;
                walker.target = place_on(x, y);
                walker.x = walker.target.x;
                walker.y = walker.target.y;
                walker.home_x = x;
                walker.home_y = y;
                walkers_.push_back(walker);
            }
        }
    }
    // A room of the cellar counts its waves, also when it has none: then it is clear once its roots are gone.
    waves_ = !gates_.empty() || setup_.room > 0;
    // The Rootmother stands on her tiles, her feet in the middle of their lower edge.
    int left = map_.width();
    int right = -1;
    int bottom = -1;
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) != '&') continue;
            left = std::min(left, x);
            right = std::max(right, x);
            bottom = std::max(bottom, y);
        }
    }
    if (right >= 0) spawn_rootmother({(left + right + 1) * kTile / 2, (bottom + 1) * kTile});
    // The Miller the same way on his.
    left = map_.width();
    right = -1;
    bottom = -1;
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) != '$') continue;
            left = std::min(left, x);
            right = std::max(right, x);
            bottom = std::max(bottom, y);
        }
    }
    if (right >= 0) spawn_miller({(left + right + 1) * kTile / 2, (bottom + 1) * kTile});
    spawn_snags();
    return {};
}

void World::stand_below(char tile) {
    if (const Walker *walker = find_walker(tile)) {
        player_.x = walker->x;
        player_.y = walker->y;
        move_player({0, px(12)});
        return;
    }
    for (int y = 0; y + 1 < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) != tile || map_.solid(x, y + 1)) continue;
            const Vec at = place_on(x, y + 1);
            player_.x = at.x;
            player_.y = at.y;
            return;
        }
    }
}

void World::come_from(char tile) {
    constexpr std::array<std::pair<Vec, Facing>, 4> kSides{{
        {{-1, 0}, Facing::Left}, {{1, 0}, Facing::Right}, {{0, -1}, Facing::Up}, {{0, 1}, Facing::Down}}};
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) != tile) continue;
            for (const auto &[side, facing] : kSides) {
                if (map_.solid(x + side.x, y + side.y) || map_.at(x + side.x, y + side.y) == tile) continue;
                const Vec at = place_on(x + side.x, y + side.y);
                player_.x = at.x;
                player_.y = at.y;
                player_.facing = facing;
                player_.dir = {side.x * kUnit, side.y * kUnit};
                return;
            }
        }
    }
}

char World::standing_on() const { return map_.at(tile_of(player_.x), tile_of(player_.y - 1)); }

Setup World::setup() const {
    Setup now = setup_;
    now.health = player_.health;
    return now;
}

void World::step(Input input) {
    events_.clear();
    const int pressed = input.buttons & ~held_;
    held_ = input.buttons;
    // Presses are remembered during the hit stop too, otherwise they would get lost.
    if (pressed & kAttack) attack_buffer_ = kPressBuffer;
    if (pressed & kDodge) dodge_buffer_ = kPressBuffer;
    if (pressed & kHitch) hitch_buffer_ = kPressBuffer;
    for (std::size_t i = 0; i < kSlots; ++i) {
        if (pressed & kSlotButtons[i]) slot_buffers_[i] = kPressBuffer;
    }
    if (freeze_ > 0) {
        --freeze_;
        return;
    }
    eat(pressed);
    step_player(input);
    step_water();
    step_enemies();
    step_furrows();
    step_shots();
    step_pickups();
    step_clouds();
    step_sprouts();
    step_walkers();
    if (waves_) step_waves();
    attack_buffer_ = std::max(0, attack_buffer_ - 1);
    dodge_buffer_ = std::max(0, dodge_buffer_ - 1);
    hitch_buffer_ = std::max(0, hitch_buffer_ - 1);
    for (int &buffer : slot_buffers_) buffer = std::max(0, buffer - 1);
}

void World::event(EventType type, Vec at, int value) {
    events_.push_back({type, at.x, at.y, value});
    // What falls teaches Ben something: a kind's experience when it is killed, a root's when it burns away.
    if (type == EventType::Kill) setup_.xp += kXp[static_cast<std::size_t>(value)];
    if (type == EventType::Sever && value == 1) setup_.xp += kXp[static_cast<std::size_t>(EnemyKind::Root)];
}

void World::freeze(int steps) {
    freeze_ = std::max(freeze_, steps);
}

// A body covers [x - half_width, x + half_width) and [y - height, y).
bool World::player_overlaps_tile(int x, int y) const {
    return x >= tile_of(player_.x - kBodyHalfWidth) && x <= tile_of(player_.x + kBodyHalfWidth - 1) &&
           y >= tile_of(player_.y - kBodyHeight) && y <= tile_of(player_.y - 1);
}

bool World::move_x(int &x, int y, int dx, int half_width, int height) const {
    if (dx == 0) return true;
    x += dx;
    const int column = tile_of(dx > 0 ? x + half_width - 1 : x - half_width);
    for (int row = tile_of(y - height); row <= tile_of(y - 1); ++row) {
        if (map_.solid(column, row)) {
            x = dx > 0 ? column * kTile - half_width : (column + 1) * kTile + half_width;
            return false;
        }
    }
    return true;
}

bool World::move_y(int x, int &y, int dy, int half_width, int height) const {
    if (dy == 0) return true;
    y += dy;
    const int row = tile_of(dy > 0 ? y - 1 : y - height);
    for (int column = tile_of(x - half_width); column <= tile_of(x + half_width - 1); ++column) {
        if (map_.solid(column, row)) {
            y = dy > 0 ? row * kTile : (row + 1) * kTile + height;
            return false;
        }
    }
    return true;
}

// One axis after the other, so bodies slide along walls.
bool World::move_player(Vec by) {
    const bool free_x = move_x(player_.x, player_.y, by.x, kBodyHalfWidth, kBodyHeight);
    const bool free_y = move_y(player_.x, player_.y, by.y, kBodyHalfWidth, kBodyHeight);
    return free_x && free_y;
}

bool World::move_enemy(Enemy &enemy, Vec by) const {
    const EnemySpec &s = spec(enemy.kind);
    const bool free_x = move_x(enemy.x, enemy.y, by.x, px(s.half_width), px(s.height));
    const bool free_y = move_y(enemy.x, enemy.y, by.y, px(s.half_width), px(s.height));
    return free_x && free_y;
}

// --- People who stroll ----------------------------------------------------------

const Walker *World::find_walker(char tile) const {
    const auto it = std::find_if(walkers_.begin(), walkers_.end(), [tile](const Walker &w) { return w.tile == tile; });
    return it == walkers_.end() ? nullptr : &*it;
}

bool World::path(int x, int y) const {
    const char tile = map_.at(x, y);
    return tile == ',' || tile == '@' || (tile >= '5' && tile <= '9');
}

// A few tiles straight ahead, as far as the path goes.
void World::choose_way(Walker &walker) {
    constexpr std::array<std::pair<Vec, Facing>, 4> kWays{{
        {{-1, 0}, Facing::Left}, {{1, 0}, Facing::Right}, {{0, -1}, Facing::Up}, {{0, 1}, Facing::Down}}};
    const auto &[way, facing] = kWays[static_cast<std::size_t>(rng_.uniform(0, 3))];
    int x = tile_of(walker.x);
    int y = tile_of(walker.y);
    for (int steps = static_cast<int>(rng_.uniform(1, 6)); steps > 0; --steps) {
        const int next_x = x + way.x;
        const int next_y = y + way.y;
        if (!path(next_x, next_y) || std::abs(next_x - walker.home_x) > kWalkerRange ||
            std::abs(next_y - walker.home_y) > kWalkerRange) {
            break;
        }
        x = next_x;
        y = next_y;
    }
    walker.target = place_on(x, y);
    if (walker.target != walker.pos()) walker.facing = facing;
}

void World::step_walkers() {
    for (Walker &w : walkers_) {
        const Vec to_player = player_.pos() - w.pos();
        w.moving = false;
        if (length(to_player) < px(kWalkerStops)) {
            if (std::abs(to_player.x) > px(3)) w.facing = to_player.x < 0 ? Facing::Left : Facing::Right;
            continue;
        }
        if (w.wait > 0) {
            --w.wait;
            continue;
        }
        const Vec way = w.target - w.pos();
        if (way.zero()) {
            w.wait = static_cast<int>(rng_.uniform(40, 260));
            choose_way(w);
            continue;
        }
        w.moving = true;
        if (way.x != 0) w.facing = way.x < 0 ? Facing::Left : Facing::Right;
        w.x += std::clamp(way.x, -kWalkerSpeed, kWalkerSpeed);
        w.y += std::clamp(way.y, -kWalkerSpeed, kWalkerSpeed);
    }
}

int World::distance_to(char tile, int pixels) const {
    if (const Walker *walker = find_walker(tile)) {
        const int distance = length(walker->pos() - player_.pos());
        return distance <= px(pixels) ? distance / kSub : -1;
    }
    const int reach = pixels / kTileSize + 1;
    const int column = tile_of(player_.x);
    const int row = tile_of(player_.y);
    int nearest = px(pixels) + 1;
    for (int y = row - reach; y <= row + reach; ++y) {
        for (int x = column - reach; x <= column + reach; ++x) {
            if (map_.at(x, y) != tile) continue;
            const Vec closest{std::clamp(player_.x, x * kTile, (x + 1) * kTile),
                              std::clamp(player_.y, y * kTile, (y + 1) * kTile)};
            nearest = std::min(nearest, length(closest - player_.pos()));
        }
    }
    return nearest <= px(pixels) ? nearest / kSub : -1;
}

// --- Loot ------------------------------------------------------------------------

void World::drop(Loot kind, Vec at) {
    pickups_.push_back({next_id_++, kind, -1, at.x, at.y});
}

void World::drop_food(int food, Vec at) {
    pickups_.push_back({next_id_++, Loot::Ore, food, at.x, at.y});
}

void World::break_crate(const Crate &crate) {
    const bool stores = map_.at(crate.x, crate.y) != '%';
    map_.break_crate(crate.x, crate.y);
    event(EventType::CrateBreak, crate.at);
    // Keep crate loot from changing the enemy IDs used for steering around obstacles.
    const int id = -1 - crate.y * map_.width() - crate.x;
    Loot loot = Loot::Ore;
    int food = -1;
    if (stores) {
        if (crate.roll >= 25) return;
        loot = Loot::Compost;
    } else if (crate.roll < 10 && !setup_.crate_potion) {
        setup_.crate_potion = true;
        food = static_cast<int>(Food::HealthPotion);
    } else if (crate.roll >= 45) {
        if (crate.roll >= 65) return;
        loot = Loot::Compost;
    }
    pickups_.push_back({id, loot, food, crate.at.x, crate.at.y});
}

int World::level() const { return floor_spec(setup_.depth, setup_.dungeon).level; }

void World::step_pickups() {
    std::erase_if(pickups_, [this](Pickup &p) {
        if (++p.steps < kPickupRest || player_.state == PlayerState::Dead) return false;
        const Vec to = player_.pos() - p.pos();
        // Once the room is empty everything comes by itself.
        if (!room_clear_ && length(to) > px(kPickupReach)) return false;
        const Vec by = with_length(to, std::min(kPickupSpeed, length(to)));
        p.x += by.x;
        p.y += by.y;
        if (length(player_.pos() - p.pos()) > px(kPickupTaken)) return false;
        if (p.food >= 0) {
            ++setup_.food[static_cast<std::size_t>(p.food)];
            event(EventType::Pickup, p.pos(), kLootCount + p.food);
            return true;
        }
        ++setup_.loot[static_cast<std::size_t>(p.kind)];
        event(EventType::Pickup, p.pos(), static_cast<int>(p.kind));
        return true;
    });
}

void World::clear_room() {
    room_clear_ = true;
    setup_.cleared = std::max(setup_.cleared, setup_.room);
    waves_ = false;
    event(EventType::RoomClear, player_.pos(), setup_.room);
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) != 'k') continue;
            int place = 0;
            const auto spot = [&] {
                const Vec at = place_on(x, y + 1) + Vec{px(place % 6 * 7 - 17), px(place % 2 * 6 + place / 6 * 5)};
                ++place;
                return at;
            };
            for (std::size_t kind = 0; kind < kChest.size(); ++kind) {
                const int count = chest(static_cast<Loot>(kind), setup_.depth, setup_.dungeon);
                for (int i = 0; i < count; ++i) drop(static_cast<Loot>(kind), spot());
            }
            if (const Room *here = room()) {
                for (std::size_t food = 0; food < here->food.size(); ++food) {
                    for (int i = 0; i < here->food[food]; ++i) drop_food(static_cast<int>(food), spot());
                }
            }
        }
    }
}

std::uint64_t World::checksum() const {
    std::uint64_t hash = 14695981039346656037ull;
    const auto add = [&hash](std::uint64_t value) { hash = (hash ^ value) * 1099511628211ull; };
    const auto add_int = [&add](int value) { add(static_cast<std::uint64_t>(static_cast<std::int64_t>(value))); };
    add_int(player_.x);
    add_int(player_.y);
    add_int(player_.health);
    add_int(static_cast<int>(player_.state));
    add_int(player_.timer);
    add_int(player_.guard);
    for (const int pause : player_.pauses) add_int(pause);
    add_int(player_.thorns);
    add_int(player_.power);
    add_int(setup_.xp);
    add_int(setup_.mastery);
    for (const Cloud &c : clouds_) add_int(c.steps);
    for (const Sprout &s : sprouts_) add_int(s.steps + s.bite * 1000);
    for (const Furrow &f : furrows_) {
        add_int(f.to.x);
        add_int(f.to.y);
        add_int(f.steps);
    }
    add_int(player_.land.x);
    add_int(player_.land.y);
    add_int(wave_);
    for (std::size_t i = 0; i < static_cast<std::size_t>(Food::HealthPotion); ++i) add_int(setup_.food[i]);
    add_int(setup_.oiled);
    // Keep the checksum of replays recorded before potions.
    if (const int potions = setup_.food[static_cast<std::size_t>(Food::HealthPotion)]; potions != 0) add_int(potions);
    for (const int count : setup_.loot) add_int(count);
    if (setup_.crate_potion) add_int(1);
    for (const Crate &crate : crates_) {
        add_int(crate.x);
        add_int(crate.y);
        add_int(crate.roll);
    }
    add_int(static_cast<int>(pickups_.size()));
    for (const Enemy &e : enemies_) {
        add_int(e.id);
        add_int(e.x);
        add_int(e.y);
        add_int(e.health);
        add_int(static_cast<int>(e.state));
        add_int(e.timer);
        add_int(e.length);
        add_int(e.reach);
        add_int(e.fire);
        add_int(e.bleed);
        if (e.burn != 0) add_int(e.burn); // as with the potions: replays from before the ember rune
        if (!e.knot.zero()) {
            add_int(e.knot.x);
            add_int(e.knot.y);
        }
        if (e.kind == EnemyKind::Rootmother && e.health <= 2) {
            add_int(e.pause);
            add_int(e.exposed_damage);
        }
    }
    for (const Shot &s : shots_) {
        add_int(s.x);
        add_int(s.y);
    }
    for (const Walker &w : walkers_) {
        add_int(w.x);
        add_int(w.y);
    }
    for (const std::uint64_t word : rng_.state()) add(word);
    return hash;
}

} // namespace bf
