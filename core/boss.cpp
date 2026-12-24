// The Rootmother and her roots, and the snags: stumps in the cellar floor whose roots lash the same way. The
// numbers are in combat.h, under "The Rootmother".

#include <algorithm>
#include <cstdlib>
#include <utility>

#include "world.h"

namespace bf {

namespace {

constexpr int kTile = px(kTileSize);
constexpr int kBasketMiddle = px(24); // above her feet: resting roots point away from it

bool attacking(const Enemy &root) {
    return root.state == EnemyState::Windup || root.state == EnemyState::Act ||
           root.state == EnemyState::Recover || root.state == EnemyState::Sweep;
}

constexpr std::int64_t cross(Vec a, Vec b) {
    return std::int64_t{a.x} * b.y - std::int64_t{a.y} * b.x;
}

// A crossing must be on both limbs and clear of the basket.
Vec crossing(Vec a, Vec b, Vec c, Vec d) {
    const Vec ab = b - a;
    const Vec cd = d - c;
    const auto divisor = cross(ab, cd);
    if (divisor == 0) return {};
    const auto along_ab = cross(c - a, cd);
    const auto along_cd = cross(c - a, ab);
    const auto on_segment = [divisor](std::int64_t n) {
        return divisor > 0 ? n >= 0 && n <= divisor : n <= 0 && n >= divisor;
    };
    if (!on_segment(along_ab) || !on_segment(along_cd)) return {};
    const Vec at = a + Vec{static_cast<int>(ab.x * along_ab / divisor), static_cast<int>(ab.y * along_ab / divisor)};
    return length(at - a) >= px(28) && length(at - c) >= px(28) ? at : Vec{};
}

// Which way a root rests: away from the middle of her basket, or of the snags it is braided with.
Vec rest_dir(const Enemy &root, const Enemy &owner) {
    const Vec middle = owner.kind == EnemyKind::Rootmother ? owner.pos() - Vec{0, kBasketMiddle} : owner.pos();
    const Vec away = root.pos() - middle;
    return length(away) < px(2) ? Vec{0, kUnit} : with_length(away, kUnit);
}

// One step of the sweep further; turn 1 is clockwise on the screen.
Vec turned(Vec dir, int turn) {
    return with_length({(dir.x * kSweepCos - turn * dir.y * kSweepSin) / kUnit,
                        (dir.y * kSweepCos + turn * dir.x * kSweepSin) / kUnit},
                       kUnit);
}

} // namespace

void World::spawn_rootmother(Vec feet) {
    const int mother = spawn(EnemyKind::Rootmother, feet.x, feet.y);
    Enemy *basket = find_enemy(mother);
    basket->pause = kMotherPause;
    basket->health = basket->max_health = kRootCount;
    for (const Vec anchor : kRootAnchors) {
        const int id = spawn(EnemyKind::Root, feet.x + px(anchor.x), feet.y + px(anchor.y));
        Enemy *root = find_enemy(id);
        root->owner = mother;
        root->dir = rest_dir(*root, *find_enemy(mother));
        root->length = px(kRootRest);
    }
}

// One snag on each '^', each with a root; and one for all '=' together, with a root on each.
void World::spawn_snags() {
    const auto foot = [](int x, int y) { return Vec{x * kTile + kTile / 2, (y + 1) * kTile}; };
    std::vector<Vec> braided;
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) == '=') braided.push_back(foot(x, y));
            if (map_.at(x, y) != '^') continue;
            const Vec at = foot(x, y);
            const int snag = spawn(EnemyKind::Snag, at.x, at.y);
            find_enemy(snag)->pause = kMotherPause;
            const int root = spawn(EnemyKind::Root, at.x, at.y);
            find_enemy(root)->owner = snag;
            rest_root(*find_enemy(root), *find_enemy(snag));
            set_enemy_state(*find_enemy(root), EnemyState::Emerge);
        }
    }
    if (braided.empty()) return;
    Vec middle;
    for (const Vec at : braided) middle = middle + at;
    const int count = static_cast<int>(braided.size());
    const int snag = spawn(EnemyKind::Snag, middle.x / count, middle.y / count);
    Enemy *s = find_enemy(snag);
    s->health = s->max_health = count;
    s->pause = kMotherPause;
    for (const Vec at : braided) {
        const int root = spawn(EnemyKind::Root, at.x, at.y);
        find_enemy(root)->owner = snag;
        rest_root(*find_enemy(root), *find_enemy(snag));
        set_enemy_state(*find_enemy(root), EnemyState::Emerge);
    }
}

const Enemy *World::owner_of(const Enemy &root) const {
    const auto it = std::find_if(enemies_.begin(), enemies_.end(),
                                 [&root](const Enemy &e) { return e.id == root.owner && e.health > 0; });
    return it == enemies_.end() ? nullptr : &*it;
}

bool World::paired(const Enemy &owner) const {
    return owner.kind == EnemyKind::Rootmother ? fierce(owner) : owner.max_health >= 2;
}

void World::kill_snag(Enemy &snag) {
    snag.health = 0;
    for (Enemy &root : enemies_) {
        if (root.kind == EnemyKind::Root && root.owner == snag.id) root.health = 0;
    }
    event(EventType::Kill, snag.pos(), static_cast<int>(EnemyKind::Snag));
    freeze(12);
    if (setup_.room == 0) return;
    const Drop &loot = kDrops[static_cast<std::size_t>(EnemyKind::Snag)];
    for (int i = 0; i < loot.count; ++i) drop(loot.kind, snag.pos() + Vec{px(i * 8 - loot.count * 4), px(6)});
}

const Enemy *World::rootmother() const {
    const auto it = std::find_if(enemies_.begin(), enemies_.end(),
                                 [](const Enemy &e) { return e.kind == EnemyKind::Rootmother && e.health > 0; });
    return it == enemies_.end() ? nullptr : &*it;
}

Enemy *World::find_rootmother() { return const_cast<Enemy *>(std::as_const(*this).rootmother()); }

bool World::fierce(const Enemy &mother) const { return mother.health == 2; }

int World::state_steps(const Enemy &e) const {
    const EnemySpec &s = spec(e.kind);
    if (e.kind == EnemyKind::Root) {
        const Enemy *owner = owner_of(e);
        const bool hurry = owner && paired(*owner);
        switch (e.state) {
        case EnemyState::Emerge: return kEmergeSteps;
        case EnemyState::Windup: return hurry ? kPairWindup : s.windup;
        case EnemyState::Act: return kLashSteps;
        case EnemyState::Recover: return s.recover;
        case EnemyState::Sweep: return kSweepWindup; // then it swings
        case EnemyState::Regrow: return kRegrowSteps;
        case EnemyState::Pinned: return kPinnedSteps;
        case EnemyState::Tangled: return kTangleSteps;
        default: return 0;
        }
    }
    if (e.kind == EnemyKind::Miller || e.kind == EnemyKind::Stone) {
        const Enemy *m = e.kind == EnemyKind::Miller ? &e : owner_of(e);
        const bool flood = m && flooded(*m);
        if (e.state == EnemyState::Pinned) return flood ? kFloodStrainSteps : kStrainSteps;
        if (e.kind == EnemyKind::Stone && e.state == EnemyState::Windup) return flood ? kFloodWindup : kHeaveWindup;
        if (e.kind == EnemyKind::Stone && e.state == EnemyState::Recover) return kStoneRest;
    }
    if (e.kind == EnemyKind::Rootmother) {
        switch (e.state) {
        case EnemyState::Buried: return kBuriedSteps;
        case EnemyState::Uprooting: return kUprootSteps;
        case EnemyState::Uprooted: return kUprootedSteps;
        default: break;
        }
    }
    switch (e.state) {
    case EnemyState::Emerge: return kEmergeSteps;
    case EnemyState::Windup: return s.windup;
    case EnemyState::Act: return s.act;
    case EnemyState::Recover: return s.recover;
    case EnemyState::Stagger: return kStaggerSteps;
    case EnemyState::Stunned: return kStunSteps;
    case EnemyState::Rooted: return e.hold;
    default: return 0;
    }
}

Vec World::tip(const Enemy &e) const {
    return e.kind == EnemyKind::Root ? e.pos() + with_length(e.dir, e.length) : e.pos();
}

Vec World::body_point(const Enemy &e, Vec from) const {
    if (e.kind == EnemyKind::Rootmother && e.health == 1) {
        int pull = 0;
        if (e.state == EnemyState::Uprooting) pull = 24 * std::min(e.timer, kUprootSteps) / kUprootSteps;
        if (e.state == EnemyState::Uprooted) pull = 24;
        return e.pos() + Vec{0, px(kLeavesOffset + pull)};
    }
    if (e.kind != EnemyKind::Root) return e.pos();
    if (e.state == EnemyState::Tangled && !e.knot.zero()) return e.knot;
    // While it rises, its length is how far it will lash; the root itself is still short.
    const int length = e.state == EnemyState::Windup ? std::min(e.length, px(kRootRest)) : e.length;
    return closest_on_line(e.pos(), e.pos() + with_length(e.dir, length), from);
}

bool World::vulnerable(const Enemy &e) const {
    if (e.state == EnemyState::Emerge || e.health <= 0) return false;
    if (e.kind == EnemyKind::Rootmother) return e.state == EnemyState::Uprooted;
    if (e.kind == EnemyKind::Snag || e.kind == EnemyKind::Stone) return false;
    if (e.kind == EnemyKind::Miller) return e.state == EnemyState::Pinned;
    if (e.kind == EnemyKind::Snail) return !shelled(e);
    if (e.state == EnemyState::Tangled) return !e.knot.zero() && e.fire > 0;
    if (e.kind == EnemyKind::Root) {
        const Enemy *owner = owner_of(e);
        if (owner && paired(*owner)) return false;
    }
    if (e.kind != EnemyKind::Root) return true;
    return e.state == EnemyState::Recover || (e.state == EnemyState::Sweep && e.timer <= state_steps(e));
}

// --- Her ----------------------------------------------------------------------------

void World::step_rootmother(Enemy &m) {
    if (m.health == 1) {
        const Vec at = body_point(m, player_.pos());
        if (m.state == EnemyState::Uprooting && m.timer >= kUprootSteps) {
            set_enemy_state(m, EnemyState::Uprooted);
            event(EventType::Uproot, at);
            freeze(9);
        } else if (m.state == EnemyState::Uprooted && m.timer >= kUprootedSteps) {
            set_enemy_state(m, EnemyState::Buried);
        } else if (m.state == EnemyState::Buried && m.timer >= kBuriedSteps) {
            set_enemy_state(m, EnemyState::Chase);
            event(EventType::Lash, at);
            if (length(player_.pos() - at) <= px(24)) hurt_player(spec(m.kind).damage, player_.pos() - at, m.kind);
        }
        return;
    }
    const EnemySpec &s = spec(m.kind);
    const Vec to_player = player_.pos() - m.pos();
    const int distance = length(to_player);
    const bool alive = player_.state != PlayerState::Dead;
    switch (m.state) {
    case EnemyState::Emerge:
        if (m.timer >= kEmergeSteps) set_enemy_state(m, EnemyState::Chase);
        return;
    case EnemyState::Chase: // too close to her, and she shoves him away
        if (alive && distance <= px(s.attack_range)) set_enemy_state(m, EnemyState::Windup);
        break;
    case EnemyState::Windup:
        if (m.timer >= s.windup) {
            set_enemy_state(m, EnemyState::Act);
            event(EventType::Lash, m.pos(), 1);
            if (distance <= px(s.attack_range + kLashWidth)) {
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
    default:
        set_enemy_state(m, EnemyState::Chase);
        break;
    }
    step_owner(m);
}

void World::step_owner(Enemy &m) {
    if (m.kind == EnemyKind::Snag && m.state == EnemyState::Emerge && m.timer >= kEmergeSteps) {
        set_enemy_state(m, EnemyState::Chase);
    }
    // The first root aims at Ben. Once it is pinned, the other can aim across it.
    if (m.pause > 0 || player_.state == PlayerState::Dead) return;
    const bool pairs = paired(m);
    Enemy *pick = nullptr;
    int pinned = 0;
    int closest = px(kLashReach + kLashWatch) + 1;
    for (Enemy &r : enemies_) {
        if (r.kind != EnemyKind::Root || r.owner != m.id || r.health <= 0) continue;
        if (attacking(r) || r.state == EnemyState::Tangled) return;
        if (r.state == EnemyState::Pinned) ++pinned;
        if (r.state != EnemyState::Chase) continue;
        const int d = length(player_.pos() - r.pos());
        if (d < closest) {
            closest = d;
            pick = &r;
        }
    }
    if (!pick || pinned > 1) return;
    set_enemy_state(*pick, EnemyState::Windup);
    event(EventType::Rise, pick->pos());
    m.pause = (pairs ? kPairPause : kMotherPause) + static_cast<int>(rng_.uniform(0, 30));
}

// --- Her roots ----------------------------------------------------------------------

int World::lash_reach(const Enemy &r) const {
    const Vec step = with_length(r.dir, px(2));
    Vec at = r.pos();
    for (int d = 2; d <= kLashReach; d += 2) {
        at = at + step;
        const int column = at.x / kTile;
        const int row = at.y / kTile;
        const char tile = map_.at(column, row);
        // Over posts, braziers, her own basket and snags; walls stop it.
        if (at.x < 0 || at.y < 0 ||
            (map_.solid(column, row) && tile != 'P' && tile != '*' && tile != '&' && tile != '^' && tile != '=')) {
            return px(std::max(d - 2, kRootRest));
        }
    }
    return px(kLashReach);
}

bool World::through_brazier(const Enemy &r, Vec *brazier) const {
    for (int y = 0; y < map_.height(); ++y) {
        for (int x = 0; x < map_.width(); ++x) {
            if (map_.at(x, y) != '*') continue;
            const Vec middle{x * kTile + kTile / 2, y * kTile + kTile / 2};
            if (length(closest_on_line(r.pos(), tip(r), middle) - middle) > px(kBrazierReach)) continue;
            *brazier = middle;
            return true;
        }
    }
    return false;
}

void World::lash_hits(Enemy &r) {
    const Vec away = player_.pos() - closest_on_line(r.pos(), tip(r), player_.pos());
    if (length(away) > px(kPlayerRadius + kLashWidth)) return;
    hurt_player(spec(r.kind).damage, away.zero() ? Vec{-r.dir.y, r.dir.x} : away, r.kind, &r);
}

Vec World::lash_brazier(const Enemy &r) const {
    Vec brazier;
    through_brazier(r, &brazier);
    return brazier;
}

Vec World::root_crossing(const Enemy &r) const {
    for (const Enemy &other : enemies_) {
        if (other.id == r.id || other.owner != r.owner || other.state != EnemyState::Pinned) continue;
        return crossing(r.pos(), tip(r), other.pos(), tip(other));
    }
    return {};
}

void World::rest_root(Enemy &r, const Enemy &mother) {
    r.fire = 0;
    r.fire_origin = {};
    r.knot = {};
    r.dir = rest_dir(r, mother);
    r.length = px(kRootRest);
    set_enemy_state(r, EnemyState::Chase);
}

void World::step_root(Enemy &r) {
    Enemy *m = find_enemy(r.owner);
    if (!m || m->health <= 0) {
        r.health = 0;
        return;
    }
    const bool pairs = paired(*m);
    switch (r.state) {
    case EnemyState::Emerge:
        if (r.timer >= kEmergeSteps) rest_root(r, *m);
        break;
    case EnemyState::Chase:
        break;
    case EnemyState::Windup: {
        const Vec to = player_.pos() - r.pos();
        if (r.timer <= state_steps(r) - kLashAim && !to.zero()) {
            r.dir = with_length(to, kUnit);
            r.reach = std::min(lash_reach(r), length(to) + px(kLashPast));
        }
        r.length = r.reach; // where it will come down, for the warning on the floor
        if (r.timer >= state_steps(r)) set_enemy_state(r, EnemyState::Act);
        break;
    }
    case EnemyState::Act: {
        r.length = px(kRootRest) + (r.reach - px(kRootRest)) * std::min(r.timer, kLashSteps) / kLashSteps;
        lash_hits(r);
        if (r.timer < kLashSteps) break;
        event(EventType::Lash, tip(r));
        Vec brazier;
        if (through_brazier(r, &brazier)) {
            r.fire = 1;
            r.fire_origin = brazier;
            event(EventType::Ignite, brazier);
        }
        if (!pairs) {
            set_enemy_state(r, EnemyState::Recover);
            break;
        }
        const Vec knot = root_crossing(r);
        if (!knot.zero()) {
            for (Enemy &other : enemies_) {
                if (other.id == r.id || other.owner != r.owner || other.state != EnemyState::Pinned) continue;
                if (other.fire > 0 || r.fire > 0) {
                    if (other.fire == 0) other.fire_origin = knot;
                    if (r.fire == 0) r.fire_origin = knot;
                    other.fire = std::max(other.fire, 1);
                    r.fire = std::max(r.fire, 1);
                }
                set_enemy_state(other, EnemyState::Tangled);
                break;
            }
            r.knot = knot;
            r.max_health = kKnotHealth;
            r.health = kKnotHealth - m->exposed_damage;
            set_enemy_state(r, EnemyState::Tangled);
            event(EventType::Tangle, knot, r.fire > 0 ? 1 : 0);
        } else {
            // When the second lash misses, reset together after a short pause.
            for (Enemy &other : enemies_) {
                if (other.id != r.id && other.owner == r.owner && other.state == EnemyState::Pinned) {
                    other.timer = kPinnedSteps - 48;
                    set_enemy_state(r, EnemyState::Pinned);
                    r.timer = other.timer;
                    break;
                }
            }
            if (r.state != EnemyState::Pinned) {
                set_enemy_state(r, EnemyState::Pinned);
                m->pause = kPairPause;
            }
        }
        break;
    }
    case EnemyState::Pinned:
        if (r.fire > 0) ++r.fire;
        if (r.timer >= kPinnedSteps) rest_root(r, *m);
        break;
    case EnemyState::Tangled:
        if (r.fire > 0) ++r.fire;
        if (r.timer >= kTangleSteps) rest_root(r, *m);
        break;
    case EnemyState::Recover:
        if (r.fire > 0) ++r.fire;
        if (r.timer >= state_steps(r)) {
            // Towards Ben: he has to get across it, or away.
            const Vec to = player_.pos() - r.pos();
            const std::int64_t side = std::int64_t{r.dir.x} * to.y - std::int64_t{r.dir.y} * to.x;
            r.turn = side >= 0 ? 1 : -1;
            set_enemy_state(r, EnemyState::Sweep);
            event(EventType::SweepStart, tip(r), r.id);
        }
        break;
    case EnemyState::Sweep: {
        if (r.fire > 0) ++r.fire;
        const int windup = state_steps(r);
        if (r.timer <= windup) break;
        r.dir = turned(r.dir, r.turn);
        r.length = std::min(r.reach, lash_reach(r));
        lash_hits(r);
        if (r.timer >= windup + kSweepSteps) {
            rest_root(r, *m);
            m->pause = std::max(m->pause, kMotherPause / 2);
        }
        break;
    }
    case EnemyState::Regrow: {
        const int steps = state_steps(r);
        const int grown = r.timer - (steps - kRegrowShow);
        r.dir = rest_dir(r, *m);
        r.length = grown > 0 ? px(kRootRest) * grown / kRegrowShow : 0;
        if (grown == 1) event(EventType::Regrow, r.pos());
        if (r.timer >= steps) rest_root(r, *m);
        break;
    }
    default:
        rest_root(r, *m);
        break;
    }
}

bool World::oil_root(Enemy &r) {
    const bool lying = r.state == EnemyState::Recover || r.state == EnemyState::Pinned || r.state == EnemyState::Tangled ||
                       (r.state == EnemyState::Sweep && r.timer <= state_steps(r));
    if (!lying || r.fire > 0 || r.health <= 0) return false;
    const Vec at = body_point(r, player_.pos());
    if (r.state == EnemyState::Tangled) { // a cold knot: the fire runs through both roots
        for (Enemy &other : enemies_) {
            if (other.kind != EnemyKind::Root || other.owner != r.owner || other.state != EnemyState::Tangled) continue;
            other.fire = 1;
            other.fire_origin = at;
        }
    }
    r.fire = 1;
    r.fire_origin = at;
    event(EventType::Ignite, at, 1);
    return true;
}

void World::hit_root(Enemy &r, int damage) {
    if (damage <= 0) return;
    const Vec at = body_point(r, player_.pos());
    if (!vulnerable(r)) {
        event(EventType::Block, at, 1);
        return;
    }
    Enemy *m = find_enemy(r.owner);
    r.health -= damage;
    if (m && r.state == EnemyState::Tangled) m->exposed_damage += damage;
    event(EventType::Hit, at, damage);
    if (r.health > 0) return;

    if (r.fire == 0) { // cut cold: it grows back
        event(EventType::Sever, at, 0);
        freeze(5);
        r.health = r.max_health;
        r.length = 0;
        set_enemy_state(r, EnemyState::Regrow);
        return;
    }
    event(EventType::Sever, at, 1); // burned: gone for good
    freeze(8);
    if (!m) return;
    if (m->kind == EnemyKind::Snag) {
        if (r.state == EnemyState::Tangled || --m->health <= 0) {
            kill_snag(*m);
        } else {
            r.health = 0;
        }
        return;
    }
    if (r.state == EnemyState::Tangled) {
        m->health = 1;
        m->exposed_damage = 0;
        m->pause = 0;
        set_enemy_state(*m, EnemyState::Buried);
        for (Enemy &other : enemies_) {
            if (other.kind == EnemyKind::Root && other.owner == m->id) other.health = 0;
        }
        event(EventType::BasketBreak, m->pos());
        freeze(16);
    } else if (--m->health == 2) {
        for (Enemy &other : enemies_) {
            if (other.kind != EnemyKind::Root || other.owner != m->id || other.health <= 0) continue;
            other.health = other.max_health;
            rest_root(other, *m);
        }
        m->pause = kMotherPause;
        event(EventType::Fierce, m->pos());
        freeze(12);
    }
}

bool World::hook_rootmother(Enemy &m) {
    if (m.health != 1 || m.state != EnemyState::Chase) return false;
    const Vec stem = body_point(m, player_.pos());
    const Vec leaves = closest_on_line(stem, stem - Vec{0, px(24)}, player_.hook);
    if (length(leaves - player_.hook) > px(13)) return false;
    set_enemy_state(m, EnemyState::Uprooting);
    return true;
}

void World::hit_rootmother(Enemy &m, int damage) {
    if (damage <= 0 || m.health <= 0) return;
    const Vec at = body_point(m, player_.pos());
    if (m.state != EnemyState::Uprooted) {
        event(EventType::Block, at, 1);
        if (m.health == 1 && m.state == EnemyState::Chase) set_enemy_state(m, EnemyState::Buried);
        return;
    }
    m.exposed_damage += damage;
    event(EventType::Hit, at, damage);
    if (m.exposed_damage < kUprootedHealth) return;
    m.health = 0;
    event(EventType::Kill, m.pos(), static_cast<int>(EnemyKind::Rootmother));
    freeze(24);
    clear_room();
}

} // namespace bf
