// The Drowned Mill: the race and the furrows, whose water carries what stands in it, and the Miller with his
// grindstone. The numbers are in combat.h, under "The Drowned Mill".

#include <algorithm>
#include <vector>

#include "world.h"

namespace bf {

namespace {

constexpr int kTile = px(kTileSize);

int tile_of(int sub) { return sub >= 0 ? sub / kTile : -((-sub + kTile - 1) / kTile); }

// Where the stone rests: at his feet, a little below.
Vec rest_of(const Enemy &miller) { return miller.pos() + Vec{0, px(kStoneAhead)}; }

} // namespace

// --- Water ---------------------------------------------------------------------------

Vec World::current_at(Vec at) const {
    // The newest furrow first: where two cross, the one just made runs.
    for (auto it = furrows_.rbegin(); it != furrows_.rend(); ++it) {
        if (it->from == it->to) continue;
        if (length(closest_on_line(it->from, it->to, at) - at) <= px(kFurrowWidth)) {
            return with_length(it->to - it->from, kFurrowSpeed);
        }
    }
    return {map_.flow(tile_of(at.x), tile_of(at.y - 1)) * kRaceSpeed, 0};
}

bool World::in_water(Vec at) const {
    return !current_at(at).zero() || map_.water(tile_of(at.x), tile_of(at.y - 1));
}

void World::step_water() {
    Player &p = player_;
    const bool in_air = p.state == PlayerState::Fly || p.state == PlayerState::Dead ||
                        special_is(Weapon::Spear, false) || special_is(Weapon::Sword, true);
    const Vec current = current_at(p.pos());
    const bool wet = !in_air && in_water(p.pos());
    if (wet != p.wet) event(EventType::Splash, p.pos(), wet ? 0 : 1);
    p.wet = wet;
    if (wet) move_player(current);
    for (Enemy &e : enemies_) {
        if (spec(e.kind).anchored || e.health <= 0 || e.state == EnemyState::Emerge || e.state == EnemyState::Hooked) continue;
        if (shelled(e)) continue; // it clings to the floor; on its back it drifts like the others
        const Vec drift = current_at(e.pos());
        if (!drift.zero()) move_enemy(e, drift);
    }
}

void World::step_furrows() {
    for (Furrow &f : furrows_) --f.steps;
    std::erase_if(furrows_, [](const Furrow &f) { return f.steps <= 0; });
}

// --- The water snail ------------------------------------------------------------------

bool World::shelled(const Enemy &e) const {
    return e.kind == EnemyKind::Snail && e.state != EnemyState::Stunned && e.state != EnemyState::Hooked &&
           e.state != EnemyState::Emerge && in_water(e.pos());
}

Vec World::race_gate() {
    std::vector<Vec> open; // not right beside Ben, as with the gates
    std::vector<Vec> all;
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) != '<' && map_.at(x, y) != '>') continue;
            const Vec at{x * kTile + kTile / 2, y * kTile + kTile * 3 / 4};
            all.push_back(at);
            if (length(at - player_.pos()) >= px(80)) open.push_back(at);
        }
    }
    const std::vector<Vec> &from = open.empty() ? all : open;
    if (from.empty()) return gates_.front(); // a room without water
    return from[static_cast<std::size_t>(rng_.uniform(0, static_cast<std::int64_t>(from.size()) - 1))];
}

void World::crawl(Enemy &e, Vec to_player, int distance) {
    const int pace = spec(e.kind).speed;
    if (in_water(e.pos())) {
        if (distance <= px(kSnailFar) && distance >= px(kSnailNear)) return;
        const Vec by = with_length(to_player, distance > px(kSnailFar) ? pace : -pace);
        // Along the race if the straight way would leave it.
        for (const Vec way : {by, Vec{by.x, 0}, Vec{0, by.y}}) {
            if (way.zero() || !in_water(e.pos() + way)) continue;
            move_enemy(e, way);
            return;
        }
        return;
    }
    // Back into the closest water.
    Vec closest;
    int best = px(10000);
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (!map_.water(x, y)) continue;
            const Vec to = Vec{x * kTile + kTile / 2, y * kTile + kTile * 3 / 4} - e.pos();
            if (length(to) >= best) continue;
            best = length(to);
            closest = to;
        }
    }
    const Vec by = with_length(closest, pace);
    if (!move_enemy(e, by)) move_enemy(e, {-by.y, by.x}); // past a post
}

// --- The Miller ----------------------------------------------------------------------

void World::spawn_miller(Vec feet) {
    const int miller = spawn(EnemyKind::Miller, feet.x, feet.y);
    find_enemy(miller)->pause = kMillPause;
    const Vec rest = feet + Vec{0, px(kStoneAhead)};
    const int stone = spawn(EnemyKind::Stone, rest.x, rest.y);
    find_enemy(stone)->owner = miller;
}

const Enemy *World::miller() const {
    const auto it = std::find_if(enemies_.begin(), enemies_.end(),
                                 [](const Enemy &e) { return e.kind == EnemyKind::Miller && e.health > 0; });
    return it == enemies_.end() ? nullptr : &*it;
}

bool World::flooded(const Enemy &m) const { return m.health * 2 <= m.max_health; }

int World::stone_reach(const Enemy &stone, Vec dir, bool *jams) const {
    *jams = false;
    const Enemy *m = owner_of(stone);
    if (!m || dir.zero()) return 0;
    const Vec from = rest_of(*m);
    const int radius = px(spec(EnemyKind::Stone).radius);
    const Vec ahead = with_length(dir, radius);
    const Vec side = with_length({-dir.y, dir.x}, radius / 2); // what it only grazes does not stop it
    const Vec half = with_length(dir, radius / 2);
    for (int d = 2; d <= kStoneReach; d += 2) {
        const Vec at = from + with_length(dir, px(d));
        for (const Vec edge : {at + ahead, at + half + side, at + half - side}) {
            const int column = tile_of(edge.x);
            const int row = tile_of(edge.y);
            if (!map_.solid(column, row)) continue;
            *jams = map_.at(column, row) == '|';
            return px(d - 2);
        }
    }
    return px(kStoneReach);
}

void World::step_miller(Enemy &m) {
    const EnemySpec &s = spec(m.kind);
    const Vec to_player = player_.pos() - m.pos();
    const int distance = length(to_player);
    const bool alive = player_.state != PlayerState::Dead;
    switch (m.state) {
    case EnemyState::Emerge:
        if (m.timer >= kEmergeSteps) set_enemy_state(m, EnemyState::Chase);
        return;
    case EnemyState::Chase: { // too close, and he swats Ben away; else he heaves the stone when it is back
        if (alive && distance <= px(s.attack_range + s.radius)) {
            set_enemy_state(m, EnemyState::Windup);
            break;
        }
        if (m.pause > 0 || !alive) break;
        for (Enemy &stone : enemies_) {
            if (stone.kind != EnemyKind::Stone || stone.owner != m.id || stone.state != EnemyState::Chase) continue;
            set_enemy_state(stone, EnemyState::Windup);
            event(EventType::Heave, stone.pos());
            m.pause = 1000; // until the stone is back
        }
        break;
    }
    case EnemyState::Windup:
        if (m.timer >= s.windup) {
            set_enemy_state(m, EnemyState::Act);
            event(EventType::Lash, m.pos(), 1);
            if (distance <= px(s.attack_range + s.radius + kLashWidth)) {
                hurt_player(s.damage, to_player.zero() ? Vec{0, kUnit} : to_player, m.kind);
            }
        }
        break;
    case EnemyState::Act:
        if (m.timer >= s.act) set_enemy_state(m, EnemyState::Recover);
        break;
    case EnemyState::Recover:
        if (m.timer >= s.recover) set_enemy_state(m, EnemyState::Chase);
        break;
    case EnemyState::Pinned: // straining at the jammed stone: the stone lets him go
        break;
    default:
        set_enemy_state(m, EnemyState::Chase);
        break;
    }
}

void World::stone_hits(const Enemy &stone) {
    const Vec on_line = closest_on_line(stone.pos() - with_length(stone.dir, px(4)), stone.pos() + with_length(stone.dir, px(4)),
                                        player_.pos());
    const Vec away = player_.pos() - on_line;
    if (length(player_.pos() - stone.pos()) > px(spec(stone.kind).radius + kPlayerRadius)) return;
    const Vec side{-stone.dir.y, stone.dir.x};
    hurt_player(spec(stone.kind).damage, with_length(away.zero() ? side : away, kStoneKnock), stone.kind);
}

void World::step_stone(Enemy &s) {
    Enemy *m = find_enemy(s.owner);
    if (!m || m->health <= 0) {
        s.health = 0;
        return;
    }
    const Vec rest = rest_of(*m);
    const bool flood = flooded(*m);
    const auto place = [&] {
        const Vec at = rest + with_length(s.dir, s.length);
        s.x = at.x;
        s.y = at.y;
    };
    switch (s.state) {
    case EnemyState::Emerge:
        if (s.timer >= kEmergeSteps) set_enemy_state(s, EnemyState::Chase);
        break;
    case EnemyState::Chase:
        s.length = 0;
        s.x = rest.x;
        s.y = rest.y;
        break;
    case EnemyState::Windup: { // heaved: it follows Ben until the last steps
        const Vec to = player_.pos() - rest;
        if (s.timer <= state_steps(s) - kHeaveAim && !to.zero()) {
            s.dir = with_length(to, kUnit);
            bool jams = false;
            s.reach = stone_reach(s, s.dir, &jams);
            s.turn = jams ? 1 : 0;
        }
        if (s.timer < state_steps(s)) break;
        set_enemy_state(s, EnemyState::Act);
        event(EventType::Roll, s.pos(), s.reach / kSub);
        if (static_cast<int>(furrows_.size()) >= kMaxFurrows) furrows_.erase(furrows_.begin());
        furrows_.push_back({rest, rest, flood ? kFloodFurrowSteps : kFurrowSteps, flood ? kFloodFurrowSteps : kFurrowSteps});
        break;
    }
    case EnemyState::Act: // rolling
        s.length = std::min(s.reach, s.length + (flood ? kFloodStoneSpeed : kStoneSpeed));
        place();
        if (!furrows_.empty()) {
            furrows_.back().to = s.pos();
            furrows_.back().steps = furrows_.back().life;
        }
        stone_hits(s);
        if (s.length < s.reach) break;
        freeze(6);
        if (s.turn == 1) {
            set_enemy_state(s, EnemyState::Pinned);
            set_enemy_state(*m, EnemyState::Pinned);
            event(EventType::Jam, s.pos());
        } else {
            set_enemy_state(s, EnemyState::Recover);
            event(EventType::Slam, s.pos());
        }
        break;
    case EnemyState::Recover: // against a wall
    case EnemyState::Pinned:  // jammed: he strains until it comes free
        if (s.timer < state_steps(s)) break;
        if (m->state == EnemyState::Pinned) set_enemy_state(*m, EnemyState::Chase);
        set_enemy_state(s, EnemyState::Sweep);
        event(EventType::Haul, s.pos());
        break;
    case EnemyState::Sweep: // hauled back up its furrow
        s.length = std::max(0, s.length - kHaulSpeed);
        place();
        stone_hits(s);
        if (s.length > 0) break;
        set_enemy_state(s, EnemyState::Chase);
        m->pause = kMillPause + static_cast<int>(rng_.uniform(0, 30));
        break;
    default:
        set_enemy_state(s, EnemyState::Chase);
        break;
    }
}

void World::hit_miller(Enemy &m, int damage) {
    if (damage <= 0 || m.health <= 0) return;
    if (m.state != EnemyState::Pinned) {
        event(EventType::Block, m.pos(), 1);
        return;
    }
    const bool was_flooded = flooded(m);
    m.health = std::max(0, m.health - damage);
    event(EventType::Hit, m.pos(), damage);
    if (m.health == 0) {
        event(EventType::Kill, m.pos(), static_cast<int>(EnemyKind::Miller));
        freeze(24);
        for (Enemy &stone : enemies_) {
            if (stone.kind == EnemyKind::Stone && stone.owner == m.id) stone.health = 0;
        }
        clear_room();
        return;
    }
    if (!was_flooded && flooded(m)) { // the sluice opens: every furrow fills for longer
        event(EventType::Fierce, m.pos());
        freeze(12);
        for (Furrow &f : furrows_) f.steps = f.life = kFloodFurrowSteps;
    }
}

} // namespace bf
